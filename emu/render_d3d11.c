/* Direct3D 11 renderer for the Hikaru GPU output: the same algorithm as render_vk.c, on the
 * program's device and immediate context. TEXRAM is bound as it is (R16_UINT array) and decoded in the pixel shader,
 * reversed depth, 2D layers composed over or under the 3D by coverage, framebuffer blender (181).
 * Feature level 11_0; the HLSL is compiled at start with the program's D3DCompile (d3dcompiler_47.dll).
 * Vulkan's clip space has y down, Direct3D's y up: the vertex shader negates y, everything else (pixel centres,
 * SV_Position origin top-left, depth 0..1) is the same. */
#define COBJMACROS
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "render.h"

static const char *kHlsl =
"Texture2DArray<uint> texram : register(t0);\n"
"Texture2D<uint> layers : register(t1);\n"
"Texture2D<float4> kept : register(t2);\n"
"cbuffer PC : register(b0) { uint pc_ena; float pc_scale; float pc_xoff; float pc_k; };\n"
"struct VSIn { float4 clip : POSITION; float2 uv : TEXCOORD0; float4 color : COLOR0; uint4 tex : TEXCOORD1; float4 fog : COLOR1; };\n"
"struct PSIn { float4 pos : SV_Position; float4 color : COLOR0; float2 uv : TEXCOORD0; nointerpolation uint4 tex : TEXCOORD1; float4 fog : COLOR1; };\n"
"PSIn vsScene(VSIn i) {\n"
"    PSIn o; o.pos = float4(i.clip.x, -i.clip.y, i.clip.z, i.clip.w);\n"
"    o.color = i.color; o.uv = i.uv; o.tex = i.tex; o.fog = i.fog; return o;\n"
"}\n"
"int wrapc(int c, int n, bool wrap, bool mirror) {   // power-of-two sizes: masks, no division of negatives\n"
"    if (!wrap) return clamp(c, 0, n - 1);\n"
"    int m = c & (n - 1);\n"
"    if (mirror && ((c >> firstbithigh(n)) & 1) != 0) m = n - 1 - m;\n"
"    return m;\n"
"}\n"
"float4 decode(uint fmt, uint p) {\n"
"    if (fmt == 0u) return float4(float(p & 31u), float((p >> 5) & 31u), float((p >> 10) & 31u), 0.0) / 31.0 + float4(0, 0, 0, float(p >> 15));\n"
"    if (fmt == 1u) return float4(float(p & 15u), float((p >> 4) & 15u), float((p >> 8) & 15u), float((p >> 12) & 15u)) / 15.0;\n"
"    if (fmt == 4u) { float l = float(p & 255u) / 255.0; return float4(l, l, l, float(p >> 8) / 255.0); }\n"
"    return float4(1.0, 0.0, 1.0, 1.0);\n"
"}\n"
"float4 texel(uint tx, int2 c, int w, int h, int2 base, int bank) {\n"
"    bool wu = (tx & 0x100u) != 0u, wv = (tx & 0x200u) != 0u;\n"
"    bool mu = (tx & 0x400u) != 0u, mv = (tx & 0x800u) != 0u;\n"
"    if ((tx & 15u) == 2u) {\n"
"        int2 q = int2(wrapc(c.x, 2 * w, wu, mu), wrapc(c.y, 2 * h, wv, mv));\n"
"        uint raw = texram.Load(int4((base.x / 2 + q.x / 2) & 2047, (base.y + q.y / 2) & 1023, bank, 0));\n"
"        uint n = (raw >> uint(12 - 4 * ((q.x & 1) + 2 * (q.y & 1)))) & 15u;\n"
"        return float4(float((n >> 3) & 1u), float((n >> 2) & 1u), float((n >> 1) & 1u), float(n & 1u));\n"
"    }\n"
"    int2 p = int2(wrapc(c.x, w, wu, mu), wrapc(c.y, h, wv, mv)) + base;\n"
"    uint raw = texram.Load(int4(p.x & 2047, p.y & 1023, bank, 0));\n"
"    return decode(tx & 15u, raw);\n"
"}\n"
"static const int bayer[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };\n"
"bool pattern_kill(uint pat, float2 fc) {\n"
"    if (pat == 0u) return false;\n"
"    int2 p = int2(fc) & 3;\n"
"    if ((pat & 16u) != 0u) p.x = 3 - p.x;\n"
"    int b = bayer[p.y * 4 + p.x], n = int(pat & 15u);\n"
"    return n <= 8 ? b < 2 * n : b >= 2 * (n - 8);\n"
"}\n"
"float4 psScene(PSIn i) : SV_Target {\n"
"    float2 dx = ddx(i.uv), dy = ddy(i.uv);\n"
"    if (pattern_kill((i.tex.x >> 20) & 31u, i.pos.xy)) discard;\n"
"    float4 c = i.color;\n"
"    if ((i.tex.x & 0x10000u) != 0u) {\n"
"        int w0 = 16 << int(i.tex.z & 255u), h0 = 16 << int((i.tex.z >> 8) & 255u);\n"
"        float rho = max(length(dx), length(dy));\n"
"        int maxlvl = min(int(i.tex.z & 255u), int((i.tex.z >> 8) & 255u)) + 3;\n"
"        int lvl = clamp(int(floor(log2(max(rho, 1e-6)))), 0, maxlvl);\n"
"        if ((i.tex.x & 15u) == 2u) lvl = 0;\n"
"        int2 base = int2(int(i.tex.y & 0xffffu), int(i.tex.y >> 16));\n"
"        int bank = int((i.tex.x >> 4) & 1u);\n"
"        int w = w0, h = h0;\n"
"        [loop] for (int k = 0; k < lvl; k++) { base += (int2(2048, 1024) - base) / 2; bank ^= 1; w >>= 1; h >>= 1; }\n"
"        float2 uv = i.uv / float(1 << lvl) - 0.5;\n"
"        int2 i0 = int2(floor(uv)); float2 f = uv - float2(i0);\n"
"        float4 t00 = texel(i.tex.x, i0, w, h, base, bank), t10 = texel(i.tex.x, i0 + int2(1, 0), w, h, base, bank);\n"
"        float4 t01 = texel(i.tex.x, i0 + int2(0, 1), w, h, base, bank), t11 = texel(i.tex.x, i0 + int2(1, 1), w, h, base, bank);\n"
"        float4 t = lerp(lerp(t00, t10, f.x), lerp(t01, t11, f.x), f.y);\n"
"        if ((i.tex.x & 0x20000u) != 0u && t.a < ((i.tex.x & 0x40000u) != 0u ? 1.0 / 512.0 : 0.5)) discard;\n"
"        c *= float4(t.rgb, (i.tex.x & 0x20000u) != 0u ? t.a : 1.0);\n"
"    }\n"
"    c.rgb = lerp(c.rgb, i.fog.rgb, i.fog.a);\n"
"    return c;\n"
"}\n"
"float4 vsFull(uint id : SV_VertexID) : SV_Position {\n"
"    float2 p = float2((id << 1) & 2, id & 2);\n"
"    return float4(p * 2.0 - 1.0, 0.0, 1.0);\n"
"}\n"
"float3 c1555(uint p) { return float3(float(p & 31u), float((p >> 5) & 31u), float((p >> 10) & 31u)) / 31.0; }\n"
"float4 psOverlay(float4 pos : SV_Position) : SV_Target {\n"
"    float2 fc = float2(pos.x - pc_xoff, pos.y);\n"
"    int2 q = clamp(int2(floor(fc / pc_scale)), int2(0, 0), int2(639, 479));\n"
"    bool l1top = (pc_ena & 4u) != 0u;\n"
"    [unroll] for (int k = 0; k < 2; k++) {\n"
"        int l = l1top ? k : 1 - k;\n"
"        if ((pc_ena & (1u << l)) == 0u) continue;\n"
"        uint p = layers.Load(int3(q + int2(0, 480 * l), 0));\n"
"        if ((p & 0x8000u) != 0u) return float4(c1555(p), 1.0);\n"
"    }\n"
"    discard;\n"
"    return float4(0, 0, 0, 0);\n"
"}\n"
"float4 psKept(float4 pos : SV_Position) : SV_Target { return float4(kept.Load(int3(int2(pos.xy), 0)).rgb, pc_k); }\n";

typedef HRESULT (WINAPI *PFN_D3DCompile)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO *, ID3DInclude *, LPCSTR, LPCSTR,
                                         UINT, UINT, ID3DBlob **, ID3DBlob **);
enum { DS_WRITE, DS_TEST, DS_NONE, DS_N };
enum { BS_OPAQUE, BS_BLEND, BS_ADD, BS_BEHIND, BS_KEPT, BS_N };

static struct {
    RenderCfg cfg;
    ID3D11Device *dev; ID3D11DeviceContext *ctx;
    /* TEXRAM: 2 slices of 2048x1024 R16_UINT */
    ID3D11Texture2D *tex; ID3D11ShaderResourceView *texsrv; uint8_t *texcpu; int tex_dirty;
    /* 2D layers 640x960 R16_UINT */
    ID3D11Texture2D *lay; ID3D11ShaderResourceView *laysrv; uint16_t *laycpu; int lay_dirty, lay_init; uint32_t lay_ena, lay_direct;
    /* targets */
    int w, h, wide, msaa;
    ID3D11Texture2D *color; ID3D11RenderTargetView *colorrtv; ID3D11ShaderResourceView *colorsrv;
    ID3D11Texture2D *mscolor; ID3D11RenderTargetView *msrtv;
    ID3D11Texture2D *depth; ID3D11DepthStencilView *dsv;
    ID3D11Texture2D *kept; ID3D11ShaderResourceView *keptsrv; int kept_init; uint64_t frame_no, kept_frame;
    int drawn;
    /* pipeline */
    ID3D11Buffer *vb; size_t vbcap; ID3D11Buffer *cb;
    ID3D11VertexShader *vs_scene, *vs_full; ID3D11PixelShader *ps_scene, *ps_overlay, *ps_kept;
    ID3D11InputLayout *il;
    ID3D11RasterizerState *rs; ID3D11DepthStencilState *ds[DS_N]; ID3D11BlendState *bs[BS_N];
} D;

#define REL(p) do { if (p) { IUnknown_Release((IUnknown *)(p)); (p) = 0; } } while (0)
#define CK(x) do { HRESULT hr_ = (x); if (FAILED(hr_)) { fprintf(stderr, "d3d11: %s failed (0x%08lx) at line %d\n", #x, (unsigned long)hr_, __LINE__); return -1; } } while (0)

static PFN_D3DCompile g_compile; static ID3DBlob *g_code[5]; static char g_err[600];
enum { SH_VSCENE, SH_VFULL, SH_PSCENE, SH_POVERLAY, SH_PKEPT, SH_N };
static int compile(PFN_D3DCompile fn, const char *entry, const char *target, ID3DBlob **out) {
    ID3DBlob *err = 0;
    HRESULT hr = fn(kHlsl, strlen(kHlsl), "hikaru.hlsl", 0, 0, entry, target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, out, &err);
    if (FAILED(hr)) {
        snprintf(g_err, sizeof g_err, "shader %s: %s", entry, err ? (const char *)ID3D10Blob_GetBufferPointer(err) : "?");
        REL(err); return -1;
    }
    REL(err); return 0;
}

/* the shaders are compiled before the game is loaded, so the program can fall back to OpenGL */
int render_d3d11_prepare(char *err, int n) {
    static const struct { const char *e, *t; } sh[SH_N] = { { "vsScene", "vs_5_0" }, { "vsFull", "vs_5_0" }, { "psScene", "ps_5_0" }, { "psOverlay", "ps_5_0" }, { "psKept", "ps_5_0" } };
    if (!g_compile) { snprintf(err, n, "no D3DCompile"); return -1; }
    for (int i = 0; i < SH_N; i++) if (!g_code[i] && compile(g_compile, sh[i].e, sh[i].t, &g_code[i])) { snprintf(err, n, "%s", g_err); return -1; }
    return 0;
}
#define CODE_P(i) ID3D10Blob_GetBufferPointer(g_code[i])
#define CODE_N(i) ID3D10Blob_GetBufferSize(g_code[i])
static int make_shaders(void) {
    char e[600]; if (render_d3d11_prepare(e, sizeof e)) { fprintf(stderr, "d3d11: %s\n", e); return -1; }
    CK(ID3D11Device_CreateVertexShader(D.dev, CODE_P(SH_VSCENE), CODE_N(SH_VSCENE), 0, &D.vs_scene));
    CK(ID3D11Device_CreateVertexShader(D.dev, CODE_P(SH_VFULL), CODE_N(SH_VFULL), 0, &D.vs_full));
    CK(ID3D11Device_CreatePixelShader(D.dev, CODE_P(SH_PSCENE), CODE_N(SH_PSCENE), 0, &D.ps_scene));
    CK(ID3D11Device_CreatePixelShader(D.dev, CODE_P(SH_POVERLAY), CODE_N(SH_POVERLAY), 0, &D.ps_overlay));
    CK(ID3D11Device_CreatePixelShader(D.dev, CODE_P(SH_PKEPT), CODE_N(SH_PKEPT), 0, &D.ps_kept));
    D3D11_INPUT_ELEMENT_DESC el[5] = {
        { "POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(GfxVertex, clip), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, offsetof(GfxVertex, uv), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(GfxVertex, color), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 1, DXGI_FORMAT_R32G32B32A32_UINT, 0, offsetof(GfxVertex, tex), D3D11_INPUT_PER_VERTEX_DATA, 0 },
        { "COLOR", 1, DXGI_FORMAT_R8G8B8A8_UNORM, 0, offsetof(GfxVertex, fog), D3D11_INPUT_PER_VERTEX_DATA, 0 } };
    CK(ID3D11Device_CreateInputLayout(D.dev, el, 5, CODE_P(SH_VSCENE), CODE_N(SH_VSCENE), &D.il));
    return 0;
}

static int make_states(void) {
    D3D11_RASTERIZER_DESC r = { 0 };
    r.FillMode = D3D11_FILL_SOLID; r.CullMode = D3D11_CULL_NONE; r.DepthClipEnable = TRUE; r.ScissorEnable = TRUE; r.MultisampleEnable = TRUE;
    CK(ID3D11Device_CreateRasterizerState(D.dev, &r, &D.rs));
    D3D11_DEPTH_STENCIL_DESC d = { 0 };
    d.DepthEnable = TRUE; d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL; d.DepthFunc = D3D11_COMPARISON_GREATER_EQUAL;   /* reversed depth */
    CK(ID3D11Device_CreateDepthStencilState(D.dev, &d, &D.ds[DS_WRITE]));
    d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    CK(ID3D11Device_CreateDepthStencilState(D.dev, &d, &D.ds[DS_TEST]));
    d.DepthEnable = FALSE;
    CK(ID3D11Device_CreateDepthStencilState(D.dev, &d, &D.ds[DS_NONE]));
    for (int i = 0; i < BS_N; i++) {
        D3D11_BLEND_DESC b = { 0 }; D3D11_RENDER_TARGET_BLEND_DESC *t = &b.RenderTarget[0];
        t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        t->SrcBlend = t->SrcBlendAlpha = D3D11_BLEND_ONE; t->DestBlend = t->DestBlendAlpha = D3D11_BLEND_ZERO;
        t->BlendOp = t->BlendOpAlpha = D3D11_BLEND_OP_ADD;
        if (i == BS_BLEND || i == BS_ADD) {   /* alpha = 3D coverage */
            t->BlendEnable = TRUE; t->SrcBlend = D3D11_BLEND_SRC_ALPHA; t->DestBlend = i == BS_ADD ? D3D11_BLEND_ONE : D3D11_BLEND_INV_SRC_ALPHA;
            t->SrcBlendAlpha = D3D11_BLEND_ONE; t->DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
        }
        if (i == BS_BEHIND) {   /* 2D layer under the 3D: layer * (1 - coverage) + 3D * coverage */
            t->BlendEnable = TRUE; t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
            t->SrcBlend = D3D11_BLEND_INV_DEST_ALPHA; t->DestBlend = D3D11_BLEND_DEST_ALPHA;
        }
        if (i == BS_KEPT) {     /* new = kept * k + drawn * (1 - k), coverage unchanged */
            t->BlendEnable = TRUE; t->RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
            t->SrcBlend = D3D11_BLEND_SRC_ALPHA; t->DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        }
        CK(ID3D11Device_CreateBlendState(D.dev, &b, &D.bs[i]));
    }
    D3D11_BUFFER_DESC bd = { 16, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0 };
    CK(ID3D11Device_CreateBuffer(D.dev, &bd, 0, &D.cb));
    return 0;
}

static int tex2d(UINT w, UINT h, UINT layers, DXGI_FORMAT f, UINT samples, UINT bind, D3D11_USAGE use, UINT cpu, ID3D11Texture2D **out) {
    D3D11_TEXTURE2D_DESC t = { 0 };
    t.Width = w; t.Height = h; t.MipLevels = 1; t.ArraySize = layers; t.Format = f; t.SampleDesc.Count = samples;
    t.Usage = use; t.BindFlags = bind; t.CPUAccessFlags = cpu;
    CK(ID3D11Device_CreateTexture2D(D.dev, &t, 0, out));
    return 0;
}

static int clamp_msaa(int n) {
    int s = 1;
    for (int c = 2; c <= 8; c *= 2) {
        UINT q1 = 0, q2 = 0;
        ID3D11Device_CheckMultisampleQualityLevels(D.dev, DXGI_FORMAT_R8G8B8A8_UNORM, c, &q1);
        ID3D11Device_CheckMultisampleQualityLevels(D.dev, DXGI_FORMAT_D32_FLOAT, c, &q2);
        if (c <= n && q1 && q2) s = c;
    }
    return s;
}

static void destroy_targets(void) {
    REL(D.colorrtv); REL(D.colorsrv); REL(D.color); REL(D.msrtv); REL(D.mscolor); REL(D.dsv); REL(D.depth);
    REL(D.keptsrv); REL(D.kept); D.drawn = 0;
}
static int make_targets(void) {
    D.w = render_w(&D.cfg); D.h = render_h(&D.cfg);
    if (tex2d(D.w, D.h, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 1, D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, &D.color)) return -1;
    CK(ID3D11Device_CreateRenderTargetView(D.dev, (ID3D11Resource *)D.color, 0, &D.colorrtv));
    CK(ID3D11Device_CreateShaderResourceView(D.dev, (ID3D11Resource *)D.color, 0, &D.colorsrv));
    if (D.msaa > 1) {
        if (tex2d(D.w, D.h, 1, DXGI_FORMAT_R8G8B8A8_UNORM, D.msaa, D3D11_BIND_RENDER_TARGET, D3D11_USAGE_DEFAULT, 0, &D.mscolor)) return -1;
        CK(ID3D11Device_CreateRenderTargetView(D.dev, (ID3D11Resource *)D.mscolor, 0, &D.msrtv));
    }
    if (tex2d(D.w, D.h, 1, DXGI_FORMAT_D32_FLOAT, D.msaa, D3D11_BIND_DEPTH_STENCIL, D3D11_USAGE_DEFAULT, 0, &D.depth)) return -1;
    CK(ID3D11Device_CreateDepthStencilView(D.dev, (ID3D11Resource *)D.depth, 0, &D.dsv));
    if (tex2d(D.w, D.h, 1, DXGI_FORMAT_R8G8B8A8_UNORM, 1, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, &D.kept)) return -1;
    CK(ID3D11Device_CreateShaderResourceView(D.dev, (ID3D11Resource *)D.kept, 0, &D.keptsrv));
    D.kept_init = 0; D.kept_frame = 0;
    return 0;
}

static ID3D11Device *h_dev; static ID3D11DeviceContext *h_ctx;
void render_d3d11_host(void *device, void *context, void *compile_fn) { h_dev = device; h_ctx = context; g_compile = (PFN_D3DCompile)compile_fn; }
static int d3_start(const RenderCfg *cfg) {
    memset(&D, 0, sizeof D);
    if (!h_dev || !h_ctx) return -1;
    D.cfg = *cfg; D.wide = !!cfg->wide; D.dev = h_dev; D.ctx = h_ctx;
    if (make_shaders() || make_states()) return -1;
    D.texcpu = calloc(0x800000, 1); D.laycpu = calloc(640 * 960, 2);
    if (!D.texcpu || !D.laycpu) return -1;
    if (tex2d(2048, 1024, 2, DXGI_FORMAT_R16_UINT, 1, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, &D.tex)) return -1;
    CK(ID3D11Device_CreateShaderResourceView(D.dev, (ID3D11Resource *)D.tex, 0, &D.texsrv));
    if (tex2d(640, 960, 1, DXGI_FORMAT_R16_UINT, 1, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, &D.lay)) return -1;
    CK(ID3D11Device_CreateShaderResourceView(D.dev, (ID3D11Resource *)D.lay, 0, &D.laysrv));
    D.tex_dirty = 1; D.lay_dirty = 1;
    D.msaa = clamp_msaa(cfg->msaa);
    if (make_targets()) return -1;
    return 0;
}

static void d3_texram(const uint8_t *hw) { if (D.texcpu) { memcpy(D.texcpu, hw, 0x800000); D.tex_dirty = 1; } }
static void d3_layers(const uint16_t *lay, uint32_t ena, uint32_t direct) {
    D.lay_ena = ena; D.lay_direct = direct;
    if (ena && D.laycpu) { memcpy(D.laycpu, lay, 640 * 960 * 2); D.lay_dirty = 1; }
}

static void set_cb(uint32_t ena, float scale, float xoff, float k) {
    struct { uint32_t ena; float scale, xoff, k; } c = { ena, scale, xoff, k };
    ID3D11DeviceContext_UpdateSubresource(D.ctx, (ID3D11Resource *)D.cb, 0, 0, &c, 0, 0);
}
static void scissor(int x0, int y0, int x1, int y1) {
    D3D11_RECT r = { x0, y0, x1, y1 }; ID3D11DeviceContext_RSSetScissorRects(D.ctx, 1, &r);
}
static void full_pass(ID3D11PixelShader *ps, ID3D11BlendState *bs) {   /* fullscreen triangle over the target */
    ID3D11DeviceContext_IASetInputLayout(D.ctx, 0);
    ID3D11DeviceContext_VSSetShader(D.ctx, D.vs_full, 0, 0);
    ID3D11DeviceContext_PSSetShader(D.ctx, ps, 0, 0);
    ID3D11DeviceContext_OMSetBlendState(D.ctx, bs, 0, 0xffffffff);
    ID3D11DeviceContext_OMSetDepthStencilState(D.ctx, D.ds[DS_NONE], 0);
    ID3D11DeviceContext_Draw(D.ctx, 3, 0);
}
static void resolve(void) {
    if (D.msaa > 1) ID3D11DeviceContext_ResolveSubresource(D.ctx, (ID3D11Resource *)D.color, 0, (ID3D11Resource *)D.mscolor, 0, DXGI_FORMAT_R8G8B8A8_UNORM);
}

static void d3_draw(const GfxFrame *f) {
    if (!D.ctx) return;
    ID3D11DeviceContext *c = D.ctx;
    if (D.tex_dirty) {
        for (UINT s = 0; s < 2; s++)
            ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)D.tex, s, 0, D.texcpu + (size_t)s * 0x400000, 4096, 0x400000);
        D.tex_dirty = 0;
    }
    if (D.lay_dirty) { ID3D11DeviceContext_UpdateSubresource(c, (ID3D11Resource *)D.lay, 0, 0, D.laycpu, 1280, 0); D.lay_dirty = 0; D.lay_init = 1; }
    size_t need = (size_t)(f->nv ? f->nv : 1) * sizeof(GfxVertex);
    if (need > D.vbcap) {
        REL(D.vb); D.vbcap = need * 2;
        D3D11_BUFFER_DESC bd = { (UINT)D.vbcap, D3D11_USAGE_DYNAMIC, D3D11_BIND_VERTEX_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0 };
        if (FAILED(ID3D11Device_CreateBuffer(D.dev, &bd, 0, &D.vb))) { D.vbcap = 0; return; }
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (f->nv && SUCCEEDED(ID3D11DeviceContext_Map(c, (ID3D11Resource *)D.vb, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
        memcpy(m.pData, f->v, (size_t)f->nv * sizeof(GfxVertex));
        ID3D11DeviceContext_Unmap(c, (ID3D11Resource *)D.vb, 0);
    }
    ID3D11RenderTargetView *rt = D.msaa > 1 ? D.msrtv : D.colorrtv;
    float clr[4] = { f->clear[0], f->clear[1], f->clear[2], 0 };   /* alpha = coverage */
    ID3D11DeviceContext_ClearRenderTargetView(c, rt, clr);
    ID3D11DeviceContext_ClearDepthStencilView(c, D.dsv, D3D11_CLEAR_DEPTH, 0.0f, 0);   /* reversed depth */
    ID3D11ShaderResourceView *srv0[3] = { 0, 0, 0 };
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 3, srv0);   /* the program had the picture bound to show it */
    ID3D11DeviceContext_OMSetRenderTargets(c, 1, &rt, D.dsv);
    ID3D11DeviceContext_GSSetShader(c, 0, 0, 0);
    D3D11_VIEWPORT vp = { 0, 0, (float)D.w, (float)D.h, 0, 1 };
    ID3D11DeviceContext_RSSetViewports(c, 1, &vp);
    ID3D11DeviceContext_RSSetState(c, D.rs);
    scissor(0, 0, D.w, D.h);
    ID3D11ShaderResourceView *srv[3] = { D.texsrv, D.laysrv, D.keptsrv };
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 3, srv);
    ID3D11DeviceContext_PSSetConstantBuffers(c, 0, 1, &D.cb);
    ID3D11DeviceContext_IASetPrimitiveTopology(c, D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D11DeviceContext_IASetInputLayout(c, D.il);
    UINT stride = sizeof(GfxVertex), off = 0;
    ID3D11DeviceContext_IASetVertexBuffers(c, 0, 1, &D.vb, &stride, &off);
    ID3D11DeviceContext_VSSetShader(c, D.vs_scene, 0, 0);
    ID3D11DeviceContext_PSSetShader(c, D.ps_scene, 0, 0);
    {   static const int kbs[5] = { BS_OPAQUE, BS_BLEND, BS_ADD, BS_BLEND, BS_ADD }, kds[5] = { DS_WRITE, DS_TEST, DS_TEST, DS_NONE, DS_NONE };
        int cur = -1; int16_t cur_clip[4] = { -1, -1, -1, -1 };
        for (int i = 0; i < f->nr; i++) {
            const GfxRange *g = &f->r[i];
            if (g->clear_depth) ID3D11DeviceContext_ClearDepthStencilView(c, D.dsv, D3D11_CLEAR_DEPTH, 0.0f, 0);
            if (memcmp(cur_clip, g->clip, sizeof cur_clip)) {
                memcpy(cur_clip, g->clip, sizeof cur_clip);
                int r[4]; render_clip(&D.cfg, g->clip, D.w, D.h, r); scissor(r[0], r[1], r[2], r[3]);
            }
            int k = g->kind >= 0 && g->kind < 5 ? g->kind : 0;
            if (k != cur) {
                cur = k;
                ID3D11DeviceContext_OMSetBlendState(c, D.bs[kbs[k]], 0, 0xffffffff);
                ID3D11DeviceContext_OMSetDepthStencilState(c, D.ds[kds[k]], 0);
            }
            ID3D11DeviceContext_Draw(c, g->count, g->first);
        }
        scissor(0, 0, D.w, D.h);
    }
    D.frame_no++;
    if (f->blend_rate > 0) {
        /* framebuffer blender: the 3D of the frame before mixed over this one, kept before the 2D layers go on */
        if (D.kept_init && D.kept_frame + 1 == D.frame_no) {
            set_cb(0, 1, 0, (float)(f->blend_rate + (f->blend_rate >> 7)) / 256.0f);
            full_pass(D.ps_kept, D.bs[BS_KEPT]);
        }
        resolve();
        ID3D11ShaderResourceView *none = 0;
        ID3D11DeviceContext_PSSetShaderResources(c, 2, 1, &none);
        ID3D11DeviceContext_CopyResource(c, (ID3D11Resource *)D.kept, (ID3D11Resource *)D.color);
        ID3D11DeviceContext_PSSetShaderResources(c, 2, 1, &D.keptsrv);
        D.kept_init = 1; D.kept_frame = D.frame_no;
    }
    if (D.lay_ena && D.lay_init) {   /* layers behind the 3D first (blend on coverage), then the direct ones on top */
        for (int pass = 0; pass < 2; pass++) {
            uint32_t ena = (D.lay_ena & (pass ? D.lay_direct : ~D.lay_direct) & 3) | (D.lay_ena & 4);
            if (!(ena & 3)) continue;
            set_cb(ena, D.cfg.scale, (float)(D.w - 640 * D.cfg.scale) * 0.5f, 0);
            full_pass(D.ps_overlay, D.bs[pass ? BS_OPAQUE : BS_BEHIND]);
        }
    }
    resolve();
    /* let go of the picture: the program samples it next */
    ID3D11DeviceContext_OMSetRenderTargets(c, 0, 0, 0);
    ID3D11DeviceContext_PSSetShaderResources(c, 0, 3, srv0);
    D.drawn = 1;
}

static int d3_configure(const RenderCfg *cfg) {
    int msaa = clamp_msaa(cfg->msaa);
    if (cfg->scale == D.cfg.scale && !!cfg->wide == D.wide && msaa == D.msaa) return 0;
    ID3D11DeviceContext_OMSetRenderTargets(D.ctx, 0, 0, 0);
    ID3D11ShaderResourceView *none[3] = { 0, 0, 0 };
    ID3D11DeviceContext_PSSetShaderResources(D.ctx, 0, 3, none);
    destroy_targets();
    D.cfg = *cfg; D.wide = !!cfg->wide; D.msaa = msaa;
    return make_targets();
}
static void d3_size(int *w, int *h) { *w = D.w; *h = D.h; }
void *render_d3d11_view(void) { return D.drawn ? D.colorsrv : 0; }
static void d3_stop(void) {
    if (!D.dev) return;
    destroy_targets(); REL(D.texsrv); REL(D.tex); REL(D.laysrv); REL(D.lay); REL(D.vb); REL(D.cb); REL(D.il);
    REL(D.vs_scene); REL(D.vs_full); REL(D.ps_scene); REL(D.ps_overlay); REL(D.ps_kept); REL(D.rs);
    for (int i = 0; i < DS_N; i++) REL(D.ds[i]);
    for (int i = 0; i < BS_N; i++) REL(D.bs[i]);
    for (int i = 0; i < SH_N; i++) REL(g_code[i]);
    free(D.texcpu); free(D.laycpu); D.dev = 0; D.ctx = 0;
}
const Renderer render_d3d11 = { d3_start, d3_configure, d3_texram, d3_layers, d3_draw, d3_size, d3_stop };
