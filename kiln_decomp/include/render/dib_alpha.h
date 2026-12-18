#ifndef MIDGARD_RENDER_DIB_ALPHA_H
#define MIDGARD_RENDER_DIB_ALPHA_H

/* =========================================================================
 * D3D2 Texture Resource Loading, Palette Upload & Billboard Quad Helpers
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/render.h"

u32 Dib_ParseAlphaHeader(const M_DDSURFACEDESC *surf_desc, u32 *out_ctx);
void Dib_FindTextureFormat(M_IDirect3DDevice2 *d3d_dev, u32 wanted_bpp, MidgardD3dPixelFormat *out_pf);
u32 Dib_LoadBitmapResource(MidgardD3dTextureHolder *holder, M_IDirect3DDevice2 *d3d_dev, const char *res_name);
M_IDirectDrawPalette *Dib_CreatePaletteFromBitmap(M_IDirectDraw *dd, M_HBITMAP bitmap);
M_IDirectDraw *Dib_GetDirectDrawFromDevice(M_IDirect3DDevice2 *d3d_dev);
u32 Dib_LoadAlphaBitmapResource(
    MidgardD3dTextureHolder *holder, M_IDirect3DDevice2 *d3d_dev, const char **res_names, s32 mip_count);
s32 Dib_SetTextureColorKey(MidgardD3dTextureHolder *holder, u32 colorkey);
u32 Dib_CopyBitmapToHolder(MidgardD3dTextureHolder *holder, M_HBITMAP bitmap);
u32 Dib_CopyBitmapToMipSurface(u32 unused_flag, M_HBITMAP bitmap, M_IDirectDrawSurface *mip_surf);
s32 Dib_UploadTextureHolder(MidgardD3dTextureHolder *holder);
void Dib_ReleaseTextureHolder(MidgardD3dTextureHolder *holder);
void Dib_CreateBillboardQuad(s32 index_arg, s32 pos_x, s32 pos_y, s32 pos_z, s32 tex_slot);
void Dib_OrientBillboardToCamera(M_IDirect3DRMFrame *frame);

#endif /* MIDGARD_RENDER_DIB_ALPHA_H */
