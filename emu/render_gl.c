/* OpenGL 4.3 renderer for the Hikaru GPU output, on the program's context: the same algorithm as render_vk.c with
 * the same shaders (shaders/gl_shaders.h). The picture is drawn in its own framebuffer (32-bit reversed depth,
 * MSAA) and copied to the program's. Clip space is used as in Vulkan (y down): row 0 of the textures is the top of
 * the picture, so gl_FragCoord and the scissor rectangles are the same as there. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "render.h"
#include "shaders/gl_shaders.h"
#ifdef _WIN32
#define GLAPI __stdcall
#else
#define GLAPI
#endif
typedef unsigned int GLenum, GLuint, GLbitfield; typedef int GLint, GLsizei; typedef float GLfloat; typedef unsigned char GLboolean; typedef ptrdiff_t GLptr;
#define GL_FNS(X) \
    X(void, glGenTextures, (GLsizei, GLuint *)) X(void, glBindTexture, (GLenum, GLuint)) X(void, glDeleteTextures, (GLsizei, const GLuint *)) \
    X(void, glTexStorage2D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei)) X(void, glTexStorage3D, (GLenum, GLsizei, GLenum, GLsizei, GLsizei, GLsizei)) \
    X(void, glTexSubImage2D, (GLenum, GLint, GLint, GLint, GLsizei, GLsizei, GLenum, GLenum, const void *)) \
    X(void, glTexSubImage3D, (GLenum, GLint, GLint, GLint, GLint, GLsizei, GLsizei, GLsizei, GLenum, GLenum, const void *)) \
    X(void, glTexParameteri, (GLenum, GLenum, GLint)) X(void, glActiveTexture, (GLenum)) X(void, glPixelStorei, (GLenum, GLint)) \
    X(void, glGenFramebuffers, (GLsizei, GLuint *)) X(void, glBindFramebuffer, (GLenum, GLuint)) X(void, glDeleteFramebuffers, (GLsizei, const GLuint *)) \
    X(void, glFramebufferTexture2D, (GLenum, GLenum, GLenum, GLuint, GLint)) X(void, glFramebufferRenderbuffer, (GLenum, GLenum, GLenum, GLuint)) \
    X(GLenum, glCheckFramebufferStatus, (GLenum)) X(void, glBlitFramebuffer, (GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLint, GLbitfield, GLenum)) \
    X(void, glGenRenderbuffers, (GLsizei, GLuint *)) X(void, glBindRenderbuffer, (GLenum, GLuint)) X(void, glDeleteRenderbuffers, (GLsizei, const GLuint *)) \
    X(void, glRenderbufferStorageMultisample, (GLenum, GLsizei, GLenum, GLsizei, GLsizei)) X(void, glGetIntegerv, (GLenum, GLint *)) \
    X(GLuint, glCreateShader, (GLenum)) X(void, glShaderSource, (GLuint, GLsizei, const char *const *, const GLint *)) X(void, glCompileShader, (GLuint)) \
    X(void, glGetShaderiv, (GLuint, GLenum, GLint *)) X(void, glGetShaderInfoLog, (GLuint, GLsizei, GLsizei *, char *)) X(void, glDeleteShader, (GLuint)) \
    X(GLuint, glCreateProgram, (void)) X(void, glAttachShader, (GLuint, GLuint)) X(void, glLinkProgram, (GLuint)) X(void, glUseProgram, (GLuint)) X(void, glDeleteProgram, (GLuint)) \
    X(void, glGetProgramiv, (GLuint, GLenum, GLint *)) X(GLint, glGetUniformLocation, (GLuint, const char *)) X(void, glUniform1f, (GLint, GLfloat)) X(void, glUniform1ui, (GLint, GLuint)) \
    X(void, glGenVertexArrays, (GLsizei, GLuint *)) X(void, glBindVertexArray, (GLuint)) X(void, glDeleteVertexArrays, (GLsizei, const GLuint *)) \
    X(void, glGenBuffers, (GLsizei, GLuint *)) X(void, glBindBuffer, (GLenum, GLuint)) X(void, glDeleteBuffers, (GLsizei, const GLuint *)) X(void, glBufferData, (GLenum, GLptr, const void *, GLenum)) \
    X(void, glVertexAttribPointer, (GLuint, GLint, GLenum, GLboolean, GLsizei, const void *)) X(void, glVertexAttribIPointer, (GLuint, GLint, GLenum, GLsizei, const void *)) \
    X(void, glEnableVertexAttribArray, (GLuint)) X(void, glDrawArrays, (GLenum, GLint, GLsizei)) \
    X(void, glEnable, (GLenum)) X(void, glDisable, (GLenum)) X(void, glDepthFunc, (GLenum)) X(void, glDepthMask, (GLboolean)) X(void, glClearDepthf, (GLfloat)) \
    X(void, glClearColor, (GLfloat, GLfloat, GLfloat, GLfloat)) X(void, glClear, (GLbitfield)) X(void, glViewport, (GLint, GLint, GLsizei, GLsizei)) X(void, glScissor, (GLint, GLint, GLsizei, GLsizei)) \
    X(void, glColorMask, (GLboolean, GLboolean, GLboolean, GLboolean)) X(void, glBlendFuncSeparate, (GLenum, GLenum, GLenum, GLenum)) X(void, glBlendEquation, (GLenum))
#define X(r, n, a) static r (GLAPI *hk_##n) a;
GL_FNS(X)
#undef X
static void (GLAPI *hk_glClipControl)(GLenum, GLenum);   /* OpenGL 4.5 or ARB_clip_control; without it depth is less precise */
#define G(n) hk_##n
enum { TEX2D = 0x0DE1, TEXARR = 0x8C1A, FB = 0x8D40, RFB = 0x8CA8, DFB = 0x8CA9, RB = 0x8D41, COLOR0 = 0x8CE0, DEPTHATT = 0x8D00, R16UI = 0x8234, RGBA8 = 0x8058, DEPTH32F = 0x8CAC,
       RED_INT = 0x8D94, USHORT = 0x1403, FLOAT_ = 0x1406, UBYTE = 0x1401, UINT_ = 0x1405, NEAREST = 0x2600, ARRAYBUF = 0x8892, STREAM = 0x88E0,
       BLEND = 0x0BE2, DEPTH = 0x0B71, STENCIL = 0x0B90, CULL = 0x0B44, SCISSOR = 0x0C11, MSAA = 0x809D, GEQUAL = 0x0206, COLORBIT = 0x4000, DEPTHBIT = 0x100, TRIS = 4,
       ZERO_ = 0, ONE_ = 1, SRC_A = 0x0302, INV_SRC_A = 0x0303, DST_A = 0x0304, INV_DST_A = 0x0305 };

static void *(*h_proc)(const char *); static uintptr_t (*h_fb)(void);
void render_gl_host(void *(*get_proc)(const char *), uintptr_t (*get_fb)(void)) { h_proc = get_proc; h_fb = get_fb; }

static struct {
    RenderCfg cfg; int w, h, wide, msaa;
    GLuint tex, lay; int lay_init; uint32_t lay_ena, lay_direct;
    GLuint color, kept, fb, fbk, msfb, mscolor, depth; int kept_init; uint64_t frame_no, kept_frame;
    GLuint vao, vao0, vb; GLuint p_scene, p_overlay, p_kept; GLint u_ena, u_scale, u_xoff, u_k;
} R;

static GLuint shader(GLenum type, const char *src) {
    GLuint s = G(glCreateShader)(type); GLint ok = 0;
    G(glShaderSource)(s, 1, &src, 0); G(glCompileShader)(s); G(glGetShaderiv)(s, 0x8B81, &ok);
    if (!ok) { char log[1024] = ""; G(glGetShaderInfoLog)(s, sizeof log, 0, log); fprintf(stderr, "opengl: %s\n", log); }
    return s;
}
static GLuint program(const char *vs, const char *fs) {
    GLuint p = G(glCreateProgram)(), v = shader(0x8B31, vs), f = shader(0x8B30, fs); GLint ok = 0;
    G(glAttachShader)(p, v); G(glAttachShader)(p, f); G(glLinkProgram)(p); G(glGetProgramiv)(p, 0x8B82, &ok);
    G(glDeleteShader)(v); G(glDeleteShader)(f);
    return ok ? p : 0;
}
static GLuint texture(GLenum target) {
    GLuint t; G(glGenTextures)(1, &t); G(glActiveTexture)(0x84C0); G(glBindTexture)(target, t);
    G(glTexParameteri)(target, 0x2801, NEAREST); G(glTexParameteri)(target, 0x2800, NEAREST);
    return t;
}
static int complete(void) { return G(glCheckFramebufferStatus)(FB) == 0x8CD5 ? 0 : -1; }
static void destroy_targets(void) {
    G(glDeleteFramebuffers)(1, &R.fb); G(glDeleteFramebuffers)(1, &R.fbk); if (R.msfb) G(glDeleteFramebuffers)(1, &R.msfb);
    G(glDeleteTextures)(1, &R.color); G(glDeleteTextures)(1, &R.kept);
    if (R.mscolor) G(glDeleteRenderbuffers)(1, &R.mscolor); G(glDeleteRenderbuffers)(1, &R.depth);
    R.msfb = R.mscolor = 0;
}
static int make_targets(void) {
    GLint max = 1; G(glGetIntegerv)(0x8D57, &max);
    int m = 1; for (int c = 2; c <= 8; c *= 2) if (c <= R.cfg.msaa && c <= max) m = c;
    R.msaa = m; R.w = render_w(&R.cfg); R.h = render_h(&R.cfg);
    R.color = texture(TEX2D); G(glTexStorage2D)(TEX2D, 1, RGBA8, R.w, R.h);
    R.kept = texture(TEX2D); G(glTexStorage2D)(TEX2D, 1, RGBA8, R.w, R.h);
    R.kept_init = 0; R.kept_frame = 0;
    G(glGenRenderbuffers)(1, &R.depth); G(glBindRenderbuffer)(RB, R.depth); G(glRenderbufferStorageMultisample)(RB, m > 1 ? m : 0, DEPTH32F, R.w, R.h);
    G(glGenFramebuffers)(1, &R.fb); G(glBindFramebuffer)(FB, R.fb); G(glFramebufferTexture2D)(FB, COLOR0, TEX2D, R.color, 0);
    if (m == 1) G(glFramebufferRenderbuffer)(FB, DEPTHATT, RB, R.depth);
    if (complete()) return -1;
    G(glGenFramebuffers)(1, &R.fbk); G(glBindFramebuffer)(FB, R.fbk); G(glFramebufferTexture2D)(FB, COLOR0, TEX2D, R.kept, 0);
    if (complete()) return -1;
    if (m > 1) {
        G(glGenRenderbuffers)(1, &R.mscolor); G(glBindRenderbuffer)(RB, R.mscolor); G(glRenderbufferStorageMultisample)(RB, m, RGBA8, R.w, R.h);
        G(glGenFramebuffers)(1, &R.msfb); G(glBindFramebuffer)(FB, R.msfb);
        G(glFramebufferRenderbuffer)(FB, COLOR0, RB, R.mscolor); G(glFramebufferRenderbuffer)(FB, DEPTHATT, RB, R.depth);
        if (complete()) return -1;
    }
    return 0;
}
static void gl_state_out(void) {   /* what the program expects */
    G(glBindFramebuffer)(FB, 0); G(glBindVertexArray)(0); G(glBindBuffer)(ARRAYBUF, 0); G(glUseProgram)(0);
    G(glDisable)(DEPTH); G(glDisable)(BLEND); G(glDisable)(SCISSOR); G(glDepthMask)(1); G(glColorMask)(1, 1, 1, 1);
    for (int i = 2; i >= 0; i--) { G(glActiveTexture)(0x84C0 + i); G(glBindTexture)(TEXARR, 0); G(glBindTexture)(TEX2D, 0); }
    if (hk_glClipControl) hk_glClipControl(0x8CA1, 0x935E);
}
static int gl_start(const RenderCfg *cfg) {
    memset(&R, 0, sizeof R);
    if (!h_proc) return -1;
#define X(r, n, a) *(void **)&hk_##n = h_proc(#n); if (!hk_##n) { fprintf(stderr, "opengl: %s missing (OpenGL 4.3 is needed)\n", #n); return -1; }
    GL_FNS(X)
#undef X
    { GLint a = 0, b = 0; G(glGetIntegerv)(0x821B, &a); G(glGetIntegerv)(0x821C, &b);   /* a loader may return a stub on older versions */
      *(void **)&hk_glClipControl = a * 10 + b >= 45 ? h_proc("glClipControl") : 0; }
    static char vs[sizeof gl_hikaru_vert + 160];
    snprintf(vs, sizeof vs, "%s", gl_hikaru_vert);
    if (!hk_glClipControl) {   /* clip z -w .. w: z' = 2z - w */
        char *e = strrchr(vs, '}'); snprintf(e, sizeof vs - (e - vs), "gl_Position.z = 2.0 * gl_Position.z - gl_Position.w; }\n");
    }
    R.p_scene = program(vs, gl_hikaru_frag); R.p_overlay = program(gl_overlay_vert, gl_overlay_frag); R.p_kept = program(gl_overlay_vert, gl_kept_frag);
    if (!R.p_scene || !R.p_overlay || !R.p_kept) return -1;
    R.u_ena = G(glGetUniformLocation)(R.p_overlay, "pc_ena"); R.u_scale = G(glGetUniformLocation)(R.p_overlay, "pc_scale"); R.u_xoff = G(glGetUniformLocation)(R.p_overlay, "pc_xoff");
    R.u_k = G(glGetUniformLocation)(R.p_kept, "pc_k");
    R.tex = texture(TEXARR); G(glTexStorage3D)(TEXARR, 1, R16UI, 2048, 1024, 2);
    R.lay = texture(TEX2D); G(glTexStorage2D)(TEX2D, 1, R16UI, 640, 960);
    G(glGenVertexArrays)(1, &R.vao0); G(glGenVertexArrays)(1, &R.vao); G(glGenBuffers)(1, &R.vb);
    G(glBindVertexArray)(R.vao); G(glBindBuffer)(ARRAYBUF, R.vb);
    const GLsizei st = sizeof(GfxVertex);
    G(glVertexAttribPointer)(0, 4, FLOAT_, 0, st, (void *)offsetof(GfxVertex, clip));
    G(glVertexAttribPointer)(1, 2, FLOAT_, 0, st, (void *)offsetof(GfxVertex, uv));
    G(glVertexAttribPointer)(2, 4, UBYTE, 1, st, (void *)offsetof(GfxVertex, color));
    G(glVertexAttribIPointer)(3, 4, UINT_, st, (void *)offsetof(GfxVertex, tex));
    G(glVertexAttribPointer)(4, 4, UBYTE, 1, st, (void *)offsetof(GfxVertex, fog));
    for (int i = 0; i < 5; i++) G(glEnableVertexAttribArray)(i);
    R.cfg = *cfg; R.wide = !!cfg->wide;
    int r = make_targets(); gl_state_out();
    return r;
}
static int gl_configure(const RenderCfg *cfg) {
    if (cfg->scale == R.cfg.scale && !!cfg->wide == R.wide && cfg->msaa == R.cfg.msaa) return 0;
    destroy_targets(); R.cfg = *cfg; R.wide = !!cfg->wide;
    int r = make_targets(); gl_state_out();
    return r;
}
static void unpack(void) { G(glPixelStorei)(0x0CF5, 2); G(glPixelStorei)(0x0CF2, 0); G(glActiveTexture)(0x84C0); }
static void gl_texram(const uint8_t *t) {
    unpack(); G(glBindTexture)(TEXARR, R.tex); G(glTexSubImage3D)(TEXARR, 0, 0, 0, 0, 2048, 1024, 2, RED_INT, USHORT, t);
    G(glBindTexture)(TEXARR, 0); G(glPixelStorei)(0x0CF5, 4);
}
static void gl_layers(const uint16_t *lay, uint32_t ena, uint32_t direct) {
    R.lay_ena = ena; R.lay_direct = direct;
    if (!(ena & 3)) return;
    unpack(); G(glBindTexture)(TEX2D, R.lay); G(glTexSubImage2D)(TEX2D, 0, 0, 0, 640, 960, RED_INT, USHORT, lay);
    G(glBindTexture)(TEX2D, 0); G(glPixelStorei)(0x0CF5, 4); R.lay_init = 1;
}
static void blit(GLuint from, GLuint to) {
    G(glDisable)(SCISSOR); G(glBindFramebuffer)(RFB, from); G(glBindFramebuffer)(DFB, to);
    G(glBlitFramebuffer)(0, 0, R.w, R.h, 0, 0, R.w, R.h, COLORBIT, NEAREST);
}
static void gl_draw(const GfxFrame *f) {
    const GLuint target = R.msaa > 1 ? R.msfb : R.fb;
    G(glBindFramebuffer)(FB, target); G(glViewport)(0, 0, R.w, R.h);
    G(glDisable)(CULL); G(glDisable)(STENCIL); G(glDisable)(SCISSOR); if (R.msaa > 1) G(glEnable)(MSAA);
    if (hk_glClipControl) hk_glClipControl(0x8CA1, 0x935F);   /* depth 0 .. 1 */
    G(glColorMask)(1, 1, 1, 1); G(glDepthMask)(1); G(glDepthFunc)(GEQUAL); G(glClearDepthf)(0.0f);   /* reversed depth */
    G(glClearColor)(f->clear[0], f->clear[1], f->clear[2], 0);                                       /* alpha = coverage */
    G(glClear)(COLORBIT | DEPTHBIT);
    G(glActiveTexture)(0x84C1); G(glBindTexture)(TEX2D, R.lay); G(glActiveTexture)(0x84C2); G(glBindTexture)(TEX2D, R.kept);
    G(glActiveTexture)(0x84C0); G(glBindTexture)(TEXARR, R.tex);
    G(glBlendEquation)(0x8006);
    if (f->nv) {
        G(glBindVertexArray)(R.vao); G(glBindBuffer)(ARRAYBUF, R.vb);
        G(glBufferData)(ARRAYBUF, (GLptr)f->nv * (GLptr)sizeof(GfxVertex), f->v, STREAM);
        G(glUseProgram)(R.p_scene);
        int cur = -1; int16_t clip[4] = { -1, -1, -1, -1 };
        for (int i = 0; i < f->nr; i++) {
            const GfxRange *g = &f->r[i];
            if (g->clear_depth) { G(glDisable)(SCISSOR); G(glDepthMask)(1); G(glClear)(DEPTHBIT); cur = -1; clip[2] = -1; }   /* next viewport number */
            if (memcmp(clip, g->clip, sizeof clip)) {
                int r[4]; memcpy(clip, g->clip, sizeof clip); render_clip(&R.cfg, clip, R.w, R.h, r);
                G(glEnable)(SCISSOR); G(glScissor)(r[0], r[1], r[2] - r[0], r[3] - r[1]);
            }
            if (g->kind != cur) {
                cur = g->kind; int top = cur == GFX_TOP_BLEND || cur == GFX_TOP_ADD, add = cur == GFX_ADD || cur == GFX_TOP_ADD;
                if (top) G(glDisable)(DEPTH); else G(glEnable)(DEPTH);
                G(glDepthMask)(cur == GFX_OPAQUE);
                if (cur == GFX_OPAQUE) G(glDisable)(BLEND);
                else { G(glEnable)(BLEND); G(glBlendFuncSeparate)(SRC_A, add ? ONE_ : INV_SRC_A, ONE_, INV_SRC_A); }
            }
            G(glDrawArrays)(TRIS, g->first, g->count);
        }
    }
    G(glDisable)(DEPTH); G(glDepthMask)(0); G(glDisable)(SCISSOR); G(glBindVertexArray)(R.vao0);
    R.frame_no++;
    if (f->blend_rate > 0) {   /* framebuffer blender: the 3D of the frame before over this one, kept before the 2D layers go on */
        if (R.kept_init && R.kept_frame + 1 == R.frame_no) {
            G(glEnable)(BLEND); G(glBlendFuncSeparate)(SRC_A, INV_SRC_A, ONE_, ZERO_); G(glColorMask)(1, 1, 1, 0);
            G(glUseProgram)(R.p_kept); G(glUniform1f)(R.u_k, (float)(f->blend_rate + (f->blend_rate >> 7)) / 256.0f);
            G(glDrawArrays)(TRIS, 0, 3); G(glColorMask)(1, 1, 1, 1);
        }
        blit(target, R.fbk); G(glBindFramebuffer)(FB, target);
        R.kept_init = 1; R.kept_frame = R.frame_no;
    }
    if ((R.lay_ena & 3) && R.lay_init) {   /* layers behind the 3D first (blend on coverage), then the direct ones on top */
        G(glUseProgram)(R.p_overlay); G(glUniform1f)(R.u_scale, R.cfg.scale); G(glUniform1f)(R.u_xoff, (R.w - 640 * R.cfg.scale) * 0.5f);
        for (int pass = 0; pass < 2; pass++) {
            uint32_t ena = (R.lay_ena & (pass ? R.lay_direct : ~R.lay_direct) & 3) | (R.lay_ena & 4);
            if (!(ena & 3)) continue;
            if (pass) { G(glDisable)(BLEND); G(glColorMask)(1, 1, 1, 1); }
            else { G(glEnable)(BLEND); G(glBlendFuncSeparate)(INV_DST_A, DST_A, ONE_, ZERO_); G(glColorMask)(1, 1, 1, 0); }
            G(glUniform1ui)(R.u_ena, ena); G(glDrawArrays)(TRIS, 0, 3);
        }
    }
    G(glColorMask)(1, 1, 1, 1);
    /* MSAA is resolved with its own copy: some drivers refuse to resolve into a framebuffer of another format */
    if (R.msaa > 1) blit(R.msfb, R.fb);
    blit(R.fb, (GLuint)h_fb());
    gl_state_out();
}
static void gl_size(int *w, int *h) { *w = R.w; *h = R.h; }
static void gl_stop(void) {
    if (!R.vao) return;
    destroy_targets(); G(glDeleteTextures)(1, &R.tex); G(glDeleteTextures)(1, &R.lay); G(glDeleteBuffers)(1, &R.vb);
    G(glDeleteVertexArrays)(1, &R.vao); G(glDeleteVertexArrays)(1, &R.vao0);
    G(glDeleteProgram)(R.p_scene); G(glDeleteProgram)(R.p_overlay); G(glDeleteProgram)(R.p_kept);
    R.vao = 0;
}
const Renderer render_gl = { gl_start, gl_configure, gl_texram, gl_layers, gl_draw, gl_size, gl_stop };
