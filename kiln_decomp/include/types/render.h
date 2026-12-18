#ifndef MIDGARD_TYPES_RENDER_H
#define MIDGARD_TYPES_RENDER_H

/* =========================================================================
 * DirectDraw / Direct3DRM Rendering Context & Surface Types
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef struct MidgardD3dDriverInfo {
    M_GUID guid;
    char driver_name[128];
    char driver_desc[128];
    u32 flags;
    u32 shade_caps;
    u32 texture_caps;
    u32 depth_bits;
    s32 is_hardware;
    s32 supports_dither;
    s32 supports_filter;
    s32 supports_alpha;
    s32 supports_fog;
    u8 extra[92];
} MidgardD3dDriverInfo;

typedef struct MidgardDisplayMode {
    s32 width;
    s32 height;
    s32 bpp;
    s32 supported;
} MidgardDisplayMode;

typedef struct MidgardTexCacheEntry {
    M_IDirect3DRMTexture *texture;
    char file_path[260];
} MidgardTexCacheEntry;

typedef struct MidgardRenderContext {
    M_HWND hwnd;
    M_HINSTANCE hinst;
    M_IDirect3DRM *d3drm1;
    M_IDirect3DRM *d3drm;
    M_IDirect3DRMDevice *d3drm_device;
    M_IDirect3DRMViewport *viewport;
    M_IDirectDraw *ddraw;
    M_IDirect3D2 *d3d2;
    M_IDirect3DDevice2 *d3d_device;
    void *reserved_slot;
    M_IDirectDrawSurface *front_surface;
    M_IDirectDrawSurface *back_surface;
    M_IDirectDrawSurface *z_surface;
    M_IDirectDrawSurface *work_surface;
    M_IDirectDrawClipper *clipper;
    M_IDirectDrawPalette *palette;
    M_IDirect3DRMDevice *active_device;
    M_IDirect3DRMFrame *scene_frame;
    M_IDirect3DRMFrame *camera_frame;
    M_IDirect3DRMViewport *active_viewport;
    s32 driver_count;
    s32 selected_driver;
    MidgardD3dDriverInfo drivers[5];
    MidgardD3dDriverInfo active_driver;
    s32 mode_count;
    s32 selected_mode;
    MidgardDisplayMode modes[80];
    s32 window_width;
    s32 window_height;
    s32 desktop_width;
    s32 desktop_height;
    s32 desktop_bpp;
    s32 window_bpp;
    MidgardDisplayMode current_mode;
    s32 screen_width;
    s32 screen_height;
    s32 is_fullscreen;
    s32 can_windowed;
    s32 fullscreen_zbuf_ok;
    s32 software_only_flag;
    s32 initialized;
    s32 back_in_vidmem;
    s32 dither_enable;
    s32 render_quality;
    s32 filter_mode;
    s32 texture_quality;
    s32 no_alpha;
    s32 fog_enabled;
    s32 buffer_count;
    s32 dirty_frames;
    s32 active_render_ok;
    f32 saved_front_clip;
    f32 saved_back_clip;
    f32 saved_field;
    void *user_ctx;
    s32 (*on_init_cb)(void);
    void (*on_destroy_cb)(void);
    M_HLOCAL tex_cache_handle;
    u32 tex_cache_count;
    u32 tex_formats[10][8];
    s32 tex_format_count;
    s32 selected_tex_format;
    M_IDirectDraw *surf_dd;
    M_HWND surf_hwnd;
    M_IDirectDrawSurface *surf_front;
    M_IDirectDrawSurface *surf_back;
    M_IDirectDrawClipper *surf_clipper;
    s32 surf_width;
    s32 surf_height;
    s32 surf_fullscreen;
} MidgardRenderContext;

typedef struct MidgardSurfaceEntry {
    M_IDirectDrawSurface *surface;
    M_RECT src_rect;
    s32 width;
    s32 height;
    s32 has_colorkey;
    u32 colorkey_value;
    s32 in_system_mem;
    s32 valid;
} MidgardSurfaceEntry;

typedef struct MidgardAlphaDib {
    M_HBITMAP bitmap;
    void *rgb_bits;
    u8 *alpha_bits;
    s32 width;
    s32 height;
    s32 pitch;
    s32 has_alpha;
} MidgardAlphaDib;

typedef struct MidgardD3dTextureHolder {
    M_IDirectDrawSurface *vid_surface;
    M_IDirectDrawSurface *sys_surface;
    M_IDirectDrawPalette *palette;
    u32 tex_handle;
} MidgardD3dTextureHolder;

typedef struct MidgardD3dPixelFormat {
    u32 size;
    u32 flags;
    u32 fourcc;
    u32 rgb_bit_count;
    u32 r_bit_mask;
    u32 g_bit_mask;
    u32 b_bit_mask;
    u32 rgb_alpha_bit_mask;
} MidgardD3dPixelFormat;

typedef struct MidgardD3dDeviceDesc {
    u32 size;
    u32 flags;
    u32 color_model;
    u32 dev_caps;
    u32 raw_words[59];
} MidgardD3dDeviceDesc;

#endif /* MIDGARD_TYPES_RENDER_H */
