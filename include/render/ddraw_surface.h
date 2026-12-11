#ifndef MIDGARD_RENDER_DDRAW_SURFACE_H
#define MIDGARD_RENDER_DDRAW_SURFACE_H

/* =========================================================================
 * DirectDraw Surface Management, Locking, Blitting & Helper Context
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/render.h"

u32 Gfx_ClearSurfaceRect(M_IDirectDrawSurface *surface, M_RECT *rect, u32 fill_color);
M_HRESULT Gfx_ClearSurfaceDirectLock(M_IDirectDrawSurface *surface);
M_HRESULT Gfx_BltSurfaceRegion(
    M_IDirectDrawSurface *dst_surf, s32 dst_x, s32 dst_y,
    M_IDirectDrawSurface *src_surf, M_RECT *src_rect, s32 use_colorkey);
u32 Gfx_ClipSurfaceBltRect(const M_DDSURFACEDESC *dst_desc, s32 *dst_x, s32 *dst_y, M_RECT *src_rect);
u32 Gfx_PresentHelperBackBuffer(void);
u32 Gfx_FlipToGdiSurfaceIfFullscreen(void);
M_HRESULT Gfx_SetSurfaceSrcColorKey(M_IDirectDrawSurface *surface, u32 colorkey);
u32 Gfx_ConvertRgbToSurfaceColor(M_IDirectDrawSurface *surface, u32 rgb);
M_IDirectDrawSurface *Gfx_CreateOffscreenSurface(u32 width, u32 height, u32 mem_caps);
M_HBITMAP Gfx_LoadBitmapResOrFile(const char *path, M_RECT *out_bounds);
s32 Gfx_CopyBitmapToSurface(
    M_IDirectDrawSurface *surface, M_HBITMAP bitmap, M_RECT *src_rect, M_RECT *dst_rect);
M_IDirectDrawSurface *Gfx_CreateSurfaceFromBitmap(
    const char *path, M_IDirectDrawSurface *dst_surf, M_RECT *out_rect, u32 mem_caps);
M_HRESULT Gfx_SetHelperClipperWindow(M_HWND hwnd);
void Gfx_EnumHelperDisplayModes(M_IDirectDraw *dd, void *callback);
void Gfx_AttachHelperToRenderCtx(const MidgardRenderContext *ctx);
M_IDirectDraw *Render_CreateOffscreenSurface(
    M_HWND hwnd, s32 width, s32 height, u32 bpp, s32 fullscreen);
u32 Gfx_ReleaseHelperDirectDraw(void);

#endif /* MIDGARD_RENDER_DDRAW_SURFACE_H */
