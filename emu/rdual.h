/* Windows: two renderers behind the vkr_* interface (vkrender.h). vkrender.c is compiled with its functions
 * renamed to vkv_*, d3drender.c defines d3v_*, rdual.c picks one at vkr_init (VkrConfig.backend) and falls
 * back to the other when it cannot start. */
#pragma once
#ifdef RDUAL_VK
#define vkr_init vkv_init
#define vkr_texram_upload vkv_texram_upload
#define vkr_layers_upload vkv_layers_upload
#define vkr_draw vkv_draw
#define vkr_readback vkv_readback
#define vkr_size vkv_size
#define vkr_resize vkv_resize
#define vkr_reconfigure vkv_reconfigure
#define vkr_msaa vkv_msaa
#define vkr_is_wide vkv_is_wide
#define vkr_request_screenshot vkv_request_screenshot
#define vkr_screenshot_ready vkv_screenshot_ready
#define vkr_take_screenshot vkv_take_screenshot
#define vkr_device_name vkv_device_name
#define vkr_shutdown vkv_shutdown
#endif
