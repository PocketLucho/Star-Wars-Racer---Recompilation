/* The renderers of the Hikaru GPU output (GfxFrame): OpenGL 4.3, Vulkan and Direct3D 11, all three on the
 * program's own window and device. Each leaves the finished picture where the program takes it from (the base's
 * presentation draws it in the window, with FXAA and the menus on top). Row 0 is the top of the picture. */
#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
#include "hikaru_gfx.h"
typedef struct {
    float scale;            /* internal resolution: 640 * scale x 480 * scale, 1 .. 8 */
    int wide;               /* 16:9: the 3D widened (854 columns), the 2D layers centred */
    int msaa;               /* antialiasing samples: 1 off, 2, 4, 8 (lowered to what the GPU supports) */
} RenderCfg;
typedef struct {
    int  (*start)(const RenderCfg *c);                    /* 0 = ok */
    int  (*configure)(const RenderCfg *c);                /* resolution / aspect / MSAA changed */
    void (*texram)(const uint8_t *t);                     /* 8 MB: 2 banks of 2048x1024 16-bit texels */
    void (*layers)(const uint16_t *lay640x960, uint32_t ena, uint32_t direct);   /* 2D layers (ABGR1555), ena bits 0/1 */
    void (*draw)(const GfxFrame *f);
    void (*size)(int *w, int *h);
    void (*stop)(void);
} Renderer;
static inline int render_w(const RenderCfg *c) { return (int)((c->wide ? 854 : 640) * c->scale + 0.5f); }
static inline int render_h(const RenderCfg *c) { return (int)(480 * c->scale + 0.5f); }
/* the scissor rectangle of a range (640x480, y down) on a w x h target */
static inline void render_clip(const RenderCfg *c, const int16_t clip[4], int w, int h, int r[4]) {
    float xs = c->wide ? 0.75f : 1.0f, half = w * 0.5f;
    if (clip[0] <= 0 && clip[2] >= 640) { r[0] = 0; r[2] = w; }      /* whole width: the widened 3D too */
    else { r[0] = (int)(((clip[0] / 320.0f - 1.0f) * xs + 1.0f) * half); r[2] = (int)(((clip[2] / 320.0f - 1.0f) * xs + 1.0f) * half + 0.999f); }
    r[1] = (int)(clip[1] * c->scale); r[3] = (int)(clip[3] * c->scale + 0.999f);
    if (r[0] < 0) r[0] = 0; if (r[1] < 0) r[1] = 0; if (r[2] > w) r[2] = w; if (r[3] > h) r[3] = h;
    if (r[2] < r[0]) r[2] = r[0]; if (r[3] < r[1]) r[3] = r[1];
}

extern const Renderer render_gl, render_vk;
/* OpenGL: function loader and the framebuffer the picture is copied to (row 0 = top) */
void render_gl_host(void *(*get_proc)(const char *), uintptr_t (*get_fb)(void));
/* Vulkan: the program's device (the PFN_vkGetInstanceProcAddr as a plain pointer); view: the picture (VkImageView) */
void render_vk_host(void *gipa, void *instance, void *gpu, void *device, void *queue, uint32_t family);
void *render_vk_view(void);
#ifdef _WIN32
extern const Renderer render_d3d11;
/* Direct3D 11: the program's device, context and D3DCompile; view: ID3D11ShaderResourceView */
void render_d3d11_host(void *device, void *context, void *compile);
int  render_d3d11_prepare(char *err, int n);     /* compiles the shaders: 0 = ok */
void *render_d3d11_view(void);
#endif
#ifdef __cplusplus
}
#endif
