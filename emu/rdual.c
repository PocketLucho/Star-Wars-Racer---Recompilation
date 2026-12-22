/* Windows: Vulkan (vkrender.c, compiled as vkv_*) or Direct3D 11 (d3drender.c, d3v_*) behind vkr_*. */
#include <stdio.h>
#include "vkrender.h"

#define DECL(p) \
    int  p##_init(const VkrConfig *cfg); void p##_texram_upload(const uint8_t *t); \
    void p##_layers_upload(const uint16_t *l, uint32_t e, uint32_t d); void p##_draw(const GfxFrame *f); \
    int  p##_readback(uint8_t *rgba); void p##_size(int *w, int *h); void p##_resize(int w, int h); \
    int  p##_reconfigure(int s, int w, int m); int p##_msaa(void); int p##_is_wide(void); \
    void p##_request_screenshot(void); int p##_screenshot_ready(void); int p##_take_screenshot(uint8_t *rgba); \
    const char *p##_device_name(void); void p##_shutdown(void);
DECL(vkv)
DECL(d3v)

static int d3d;                 /* the renderer in use: 0 Vulkan, 1 Direct3D 11 */
static int win_w, win_h;        /* window size given before vkr_init */

int vkr_init(const VkrConfig *cfg) {
    int first = cfg->backend == VKR_D3D11;
    for (int k = 0; k < 2; k++) {
        d3d = k ? !first : first;
        if (win_w) { if (d3d) d3v_resize(win_w, win_h); else vkv_resize(win_w, win_h); }
        if ((d3d ? d3v_init(cfg) : vkv_init(cfg)) == 0) {
            if (win_w) { if (d3d) d3v_resize(win_w, win_h); else vkv_resize(win_w, win_h); }
            return 0;
        }
        fprintf(stderr, "%s could not start%s\n", d3d ? "Direct3D 11" : "Vulkan", k ? "" : ", trying the other renderer");
        if (d3d) d3v_shutdown(); else vkv_shutdown();
    }
    return -1;
}
int vkr_backend(void) { return d3d ? VKR_D3D11 : VKR_VULKAN; }
#define FWD(r, call) return d3d ? d3v_##call : vkv_##call
void vkr_texram_upload(const uint8_t *t) { if (d3d) d3v_texram_upload(t); else vkv_texram_upload(t); }
void vkr_layers_upload(const uint16_t *l, uint32_t e, uint32_t d) { if (d3d) d3v_layers_upload(l, e, d); else vkv_layers_upload(l, e, d); }
void vkr_draw(const GfxFrame *f) { if (d3d) d3v_draw(f); else vkv_draw(f); }
int  vkr_readback(uint8_t *rgba) { FWD(int, readback(rgba)); }
void vkr_size(int *w, int *h) { if (d3d) d3v_size(w, h); else vkv_size(w, h); }
void vkr_resize(int w, int h) { win_w = w; win_h = h; if (d3d) d3v_resize(w, h); else vkv_resize(w, h); }
int  vkr_reconfigure(int s, int w, int m) { FWD(int, reconfigure(s, w, m)); }
int  vkr_msaa(void) { FWD(int, msaa()); }
int  vkr_is_wide(void) { FWD(int, is_wide()); }
void vkr_request_screenshot(void) { if (d3d) d3v_request_screenshot(); else vkv_request_screenshot(); }
int  vkr_screenshot_ready(void) { FWD(int, screenshot_ready()); }
int  vkr_take_screenshot(uint8_t *rgba) { FWD(int, take_screenshot(rgba)); }
const char *vkr_device_name(void) { FWD(const char *, device_name()); }
void vkr_shutdown(void) { if (d3d) d3v_shutdown(); else vkv_shutdown(); }
