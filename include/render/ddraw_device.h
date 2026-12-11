#ifndef MIDGARD_RENDER_DDRAW_DEVICE_H
#define MIDGARD_RENDER_DDRAW_DEVICE_H

/* =========================================================================
 * DirectDraw / D3D2 Device Lifecycle, Mode Switching & Viewport Rendering
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/render.h"

M_HRESULT Render_RenderFrameAndPresent(
    f32 delta_time, void (*pre_render_cb)(void *, f32), void *cb_ctx);
u32 Render_ForceUpdateViewportRect(f32 x1, f32 y1, f32 x2, f32 y2);
s32 Render_SwitchDisplayMode(s32 mode_index, s32 fullscreen);
void Render_UpdateSupportedModeFlags(s32 driver_index);
void Render_ReleaseDeviceResources(void);
u32 Render_EnterFullscreenMode(s32 mode_index);
u32 Render_CreatePrimaryAndBackBuffers(M_HWND hwnd, u32 width, u32 height, u32 bpp, s32 fullscreen);
u32 Render_CreateZBufferSurface(u32 width, u32 height);
u32 Render_CreateD3D2DeviceAndEnumFormats(s32 wanted_bpp);
u32 Render_EnumTextureFormatsCallback(const M_DDSURFACEDESC *surf_desc, s32 wanted_bpp);
u32 Render_ValidateDeviceNoOp(void);
u32 Render_ConfigureD3DRMDeviceState(void);
u32 Render_AdjustWindowedBounds(void);
s32 Render_SwitchD3DDriver(s32 driver_index);
u32 Render_InitializeDirect3DRM(
    M_HWND hwnd, s32 fullscreen, s32 software_only, s32 (*on_init)(void), void (*on_destroy)(void));
u32 Render_CreateDirectDrawPrimary(
    M_GUID *guid, const char *driver_desc, const char *driver_name, M_IDirectDraw **out_dd);
s32 Render_EnumDisplayModesCallback(const M_DDSURFACEDESC *desc, void *ctx);
u32 Render_EnumD3DDevicesCallback(
    const M_GUID *guid, const char *dev_desc, const char *dev_name,
    const MidgardD3dDeviceDesc *hw_desc, const MidgardD3dDeviceDesc *hel_desc);
void Render_ShutdownDirect3DRM(void);
u32 Render_GetRefCountAndRelease(M_IUnknown *obj);

#endif /* MIDGARD_RENDER_DDRAW_DEVICE_H */
