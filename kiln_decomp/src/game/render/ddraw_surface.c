/* DirectDraw surface creation, clearing, clipping, GDI bitmap blitting and helper context wrappers. */

#include <string.h>

#include "game_globals.h"
#include "render/ddraw_surface.h"

u32 Gfx_ClearSurfaceRect(M_IDirectDrawSurface *surface, M_RECT *rect, u32 fill_color)
{
    M_DDSURFACEDESC desc;
    M_DDBLTFX bltfx;
    M_RECT clear_rect;

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    surface->lpVtbl->GetSurfaceDesc(surface, &desc);

    if (rect == NULL) {
        SetRect(&clear_rect, 0, 0, (s32)desc.width, (s32)desc.height);
    } else {
        CopyRect(&clear_rect, rect);
        if (clear_rect.left < 0) {
            clear_rect.left = 0;
        }
        if (clear_rect.top < 0) {
            clear_rect.top = 0;
        }
        if (clear_rect.right > (s32)desc.width) {
            clear_rect.right = (s32)desc.width;
        }
        if (clear_rect.bottom > (s32)desc.height) {
            clear_rect.bottom = (s32)desc.height;
        }
    }

    bltfx.size = (u32)sizeof(bltfx);
    bltfx.fill_color_or_pad[19] = fill_color;
    return (u32)surface->lpVtbl->Blt(
        surface, &clear_rect, NULL, NULL, M_DDBLT_WAIT | M_DDBLT_COLORFILL, &bltfx);
}

M_HRESULT Gfx_ClearSurfaceDirectLock(M_IDirectDrawSurface *surface)
{
    M_DDSURFACEDESC desc;
    M_HRESULT hr;

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    hr = surface->lpVtbl->Lock(surface, NULL, &desc, 1U, NULL);
    if (hr == 0) {
        hr = surface->lpVtbl->Unlock(surface, NULL);
    }
    return hr;
}

M_HRESULT Gfx_BltSurfaceRegion(
    M_IDirectDrawSurface *dst_surf, s32 dst_x, s32 dst_y,
    M_IDirectDrawSurface *src_surf, M_RECT *src_rect, s32 use_colorkey)
{
    M_DDSURFACEDESC desc;
    M_RECT clip_src;
    M_RECT dst_rect;
    M_HRESULT hr;

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    if (src_rect == NULL) {
        hr = src_surf->lpVtbl->GetSurfaceDesc(src_surf, &desc);
        if (hr != 0) {
            return hr;
        }
        SetRect(&clip_src, 0, 0, (s32)desc.width, (s32)desc.height);
    } else {
        CopyRect(&clip_src, src_rect);
    }

    hr = dst_surf->lpVtbl->GetSurfaceDesc(dst_surf, &desc);
    if (hr == 0) {
        if (Gfx_ClipSurfaceBltRect(&desc, &dst_x, &dst_y, &clip_src) == 0) {
            hr = 0;
        } else if (g_render_ctx.surf_fullscreen == 0 && dst_surf == g_render_ctx.surf_front) {
            u32 blt_flags = M_DDBLT_WAIT | ((use_colorkey != 0) ? M_DDBLT_KEYSRC : 0);
            CopyRect(&dst_rect, &clip_src);
            OffsetRect(&dst_rect, dst_x - dst_rect.left, dst_y - dst_rect.top);
            hr = dst_surf->lpVtbl->Blt(dst_surf, &dst_rect, src_surf, &clip_src, blt_flags, NULL);
        } else {
            u32 fast_flags = 0x10U | ((use_colorkey != 0) ? 1U : 0);
            hr = dst_surf->lpVtbl->BltFast(dst_surf, (u32)dst_x, (u32)dst_y, src_surf, &clip_src, fast_flags);
        }
    }
    return hr;
}

u32 Gfx_ClipSurfaceBltRect(const M_DDSURFACEDESC *dst_desc, s32 *dst_x, s32 *dst_y, M_RECT *src_rect)
{
    s32 w;
    s32 h;

    if (*dst_x < 0) {
        src_rect->left -= *dst_x;
        *dst_x = 0;
        if (src_rect->right < src_rect->left) {
            return 0;
        }
    }
    if (*dst_y < 0) {
        src_rect->top -= *dst_y;
        *dst_y = 0;
        if (src_rect->bottom < src_rect->top) {
            return 0;
        }
    }

    w = src_rect->right - src_rect->left;
    h = src_rect->bottom - src_rect->top;
    if (*dst_x >= (s32)dst_desc->width) {
        return 0;
    }
    if (*dst_x + w > (s32)dst_desc->width) {
        w = (s32)dst_desc->width - *dst_x;
    }
    if (*dst_y >= (s32)dst_desc->height) {
        return 0;
    }
    if (*dst_y + h > (s32)dst_desc->height) {
        h = (s32)dst_desc->height - *dst_y;
    }
    if (w == 0 || h == 0) {
        return 0;
    }

    src_rect->right = src_rect->left + w;
    src_rect->bottom = src_rect->top + h;
    return 1;
}

u32 Gfx_PresentHelperBackBuffer(void)
{
    M_RECT client_rc;
    M_RECT dst_rc;
    M_POINT pt;

    if (g_render_ctx.surf_fullscreen == 0) {
        Gfx_SetHelperClipperWindow(g_render_ctx.surf_hwnd);
        GetClientRect(g_render_ctx.surf_hwnd, &client_rc);
        CopyRect(&dst_rc, &client_rc);
        pt.x = 0;
        pt.y = 0;
        ClientToScreen(g_render_ctx.surf_hwnd, &pt);
        OffsetRect(&dst_rc, pt.x, pt.y);
        return (u32)g_render_ctx.surf_front->lpVtbl->Blt(
            g_render_ctx.surf_front, &dst_rc, g_render_ctx.surf_back, &client_rc, M_DDBLT_WAIT, NULL);
    }
    return (u32)g_render_ctx.surf_front->lpVtbl->Flip(g_render_ctx.surf_front, NULL, 1U);
}

u32 Gfx_FlipToGdiSurfaceIfFullscreen(void)
{
    if (g_render_ctx.surf_fullscreen == 0) {
        return 0;
    }
    return (u32)g_render_ctx.surf_dd->lpVtbl->FlipToGDISurface(g_render_ctx.surf_dd);
}

M_HRESULT Gfx_SetSurfaceSrcColorKey(M_IDirectDrawSurface *surface, u32 colorkey)
{
    u32 ck[2];

    ck[0] = colorkey;
    ck[1] = colorkey;
    return surface->lpVtbl->SetColorKey(surface, 8U, ck);
}

u32 Gfx_ConvertRgbToSurfaceColor(M_IDirectDrawSurface *surface, u32 rgb)
{
    MidgardD3dPixelFormat pf;

    pf.size = (u32)sizeof(pf);
    surface->lpVtbl->GetPixelFormat(surface, &pf);
    return ((((rgb >> 16) & 0xFFU) != 0) ? pf.r_bit_mask : 0) |
           ((((rgb >> 8) & 0xFFU) != 0) ? pf.g_bit_mask : 0) |
           (((rgb & 0xFFU) != 0) ? pf.b_bit_mask : 0);
}

M_IDirectDrawSurface *Gfx_CreateOffscreenSurface(u32 width, u32 height, u32 mem_caps)
{
    M_DDSURFACEDESC desc;
    M_IDirectDrawSurface *surface = NULL;

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    desc.flags = 7U;
    desc.width = width;
    desc.height = height;
    desc.dds_caps = mem_caps;

    if (g_render_ctx.surf_dd->lpVtbl->CreateSurface(g_render_ctx.surf_dd, &desc, &surface, NULL) == 0) {
        Gfx_ClearSurfaceRect(surface, NULL, 0);
    }
    return surface;
}

M_HBITMAP Gfx_LoadBitmapResOrFile(const char *path, M_RECT *out_bounds)
{
    M_HINSTANCE inst;
    M_HBITMAP bmp;
    M_BITMAP bm;

    inst = GetModuleHandleA(NULL);
    bmp = (M_HBITMAP)LoadImageA(inst, path, M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION);
    if (bmp == NULL) {
        bmp = (M_HBITMAP)LoadImageA(NULL, path, M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION | M_LR_LOADFROMFILE);
    }
    if (bmp == NULL) {
        return NULL;
    }

    if (out_bounds != NULL) {
        GetObjectA(bmp, sizeof(bm), &bm);
        SetRect(out_bounds, 0, 0, bm.bm_width, bm.bm_height);
    }
    return bmp;
}

s32 Gfx_CopyBitmapToSurface(
    M_IDirectDrawSurface *surface, M_HBITMAP bitmap, M_RECT *src_rect, M_RECT *dst_rect)
{
    M_HDC mem_dc;
    M_HDC surf_dc = NULL;
    M_BITMAP bm;
    M_DDSURFACEDESC desc;
    M_RECT s_rc;
    M_RECT d_rc;
    M_HRESULT hr;

    surface->lpVtbl->Restore(surface);
    mem_dc = CreateCompatibleDC(NULL);
    if (mem_dc == NULL) {
        return 0;
    }

    SelectObject(mem_dc, bitmap);
    GetObjectA(bitmap, sizeof(bm), &bm);
    if (src_rect == NULL) {
        SetRect(&s_rc, 0, 0, bm.bm_width, bm.bm_height);
    } else {
        CopyRect(&s_rc, src_rect);
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    desc.flags = 6U;
    surface->lpVtbl->GetSurfaceDesc(surface, &desc);
    if (dst_rect == NULL) {
        SetRect(&d_rc, 0, 0, (s32)desc.width, (s32)desc.height);
    } else {
        CopyRect(&d_rc, dst_rect);
    }

    hr = surface->lpVtbl->GetDC(surface, &surf_dc);
    if (hr == 0) {
        StretchBlt(
            surf_dc,
            d_rc.left, d_rc.top, d_rc.right - d_rc.left, d_rc.bottom - d_rc.top,
            mem_dc,
            s_rc.left, s_rc.top, s_rc.right - s_rc.left, s_rc.bottom - s_rc.top,
            M_SRCCOPY);
        surface->lpVtbl->ReleaseDC(surface, surf_dc);
    }
    DeleteDC(mem_dc);
    return (hr == 0) ? 1 : 0;
}

M_IDirectDrawSurface *Gfx_CreateSurfaceFromBitmap(
    const char *path, M_IDirectDrawSurface *dst_surf, M_RECT *out_rect, u32 mem_caps)
{
    M_HBITMAP bmp;
    M_RECT bmp_rc;
    M_IDirectDrawSurface *surf = dst_surf;

    bmp = Gfx_LoadBitmapResOrFile(path, &bmp_rc);
    if (bmp == NULL) {
        return NULL;
    }

    if (out_rect != NULL) {
        CopyRect(out_rect, &bmp_rc);
    }
    if (dst_surf == NULL) {
        surf = Gfx_CreateOffscreenSurface((u32)bmp_rc.right, (u32)bmp_rc.bottom, mem_caps);
        if (surf == NULL) {
            DeleteObject(bmp);
            return NULL;
        }
    }

    if (Gfx_CopyBitmapToSurface(surf, bmp, NULL, NULL) == 0 && dst_surf == NULL && surf != NULL) {
        if (surf->lpVtbl->Release(surf) == 0) {
            surf = NULL;
        }
    }
    DeleteObject(bmp);
    return surf;
}

M_HRESULT Gfx_SetHelperClipperWindow(M_HWND hwnd)
{
    if (g_render_ctx.surf_fullscreen != 0) {
        return 0;
    }
    return g_render_ctx.surf_clipper->lpVtbl->SetHWnd(g_render_ctx.surf_clipper, 0, hwnd);
}

void Gfx_EnumHelperDisplayModes(M_IDirectDraw *dd, void *callback)
{
    if (dd == NULL) {
        dd = g_render_ctx.surf_dd;
    }
    dd->lpVtbl->EnumDisplayModes(dd, 0, NULL, NULL, callback);
}

void Gfx_AttachHelperToRenderCtx(const MidgardRenderContext *ctx)
{
    g_render_ctx.surf_dd = ctx->ddraw;
    g_render_ctx.surf_front = ctx->front_surface;
    g_render_ctx.surf_back = ctx->back_surface;
    g_render_ctx.surf_clipper = ctx->clipper;
    g_render_ctx.surf_fullscreen = ctx->is_fullscreen;
}

M_IDirectDraw *Render_CreateOffscreenSurface(
    M_HWND hwnd, s32 width, s32 height, u32 bpp, s32 fullscreen)
{
    M_IDirectDraw *dd = NULL;
    M_DDSURFACEDESC desc;
    u32 back_caps;

    if (g_render_ctx.surf_dd != NULL &&
        g_render_ctx.surf_dd->lpVtbl->Release(g_render_ctx.surf_dd) == 0) {
        g_render_ctx.surf_dd = NULL;
    }

    g_render_ctx.surf_width = width;
    g_render_ctx.surf_height = height;
    g_render_ctx.surf_fullscreen = fullscreen;

    if (DirectDrawCreate(NULL, &dd, NULL) != 0) {
        Gfx_ReleaseHelperDirectDraw();
        return NULL;
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);

    if (fullscreen == 0) {
        if (dd->lpVtbl->SetCooperativeLevel(dd, hwnd, 8U) != 0) {
            Gfx_ReleaseHelperDirectDraw();
            return NULL;
        }
        desc.flags = 1U;
        desc.dds_caps = 0x2200U;
        if (dd->lpVtbl->CreateSurface(dd, &desc, &g_render_ctx.surf_front, NULL) != 0 ||
            dd->lpVtbl->CreateClipper(dd, 0, &g_render_ctx.surf_clipper, NULL) != 0 ||
            g_render_ctx.surf_clipper->lpVtbl->SetHWnd(g_render_ctx.surf_clipper, 0, hwnd) != 0 ||
            g_render_ctx.surf_front->lpVtbl->SetClipper(g_render_ctx.surf_front, g_render_ctx.surf_clipper) != 0) {
            Gfx_ReleaseHelperDirectDraw();
            return NULL;
        }
        g_render_ctx.surf_dd = dd;
        if (width != 0 && height != 0) {
            g_render_ctx.surf_back = Gfx_CreateOffscreenSurface((u32)width, (u32)height, 0x2040U);
            if (g_render_ctx.surf_back == NULL) {
                Gfx_ReleaseHelperDirectDraw();
                return NULL;
            }
        }
        g_render_ctx.surf_hwnd = hwnd;
    } else {
        if (dd->lpVtbl->SetCooperativeLevel(dd, hwnd, 0x51U) != 0 ||
            dd->lpVtbl->SetDisplayMode(dd, (u32)g_render_ctx.surf_width, (u32)g_render_ctx.surf_height, bpp) != 0) {
            Gfx_ReleaseHelperDirectDraw();
            return NULL;
        }
        desc.flags = 0x21U;
        desc.back_buffer_count = 1U;
        desc.dds_caps = 0x2218U;
        back_caps = 4U;
        if (dd->lpVtbl->CreateSurface(dd, &desc, &g_render_ctx.surf_front, NULL) != 0 ||
            g_render_ctx.surf_front->lpVtbl->GetAttachedSurface(
                g_render_ctx.surf_front, &back_caps, &g_render_ctx.surf_back) != 0) {
            Gfx_ReleaseHelperDirectDraw();
            return NULL;
        }
    }

    g_render_ctx.surf_dd = dd;
    return dd;
}

u32 Gfx_ReleaseHelperDirectDraw(void)
{
    if (g_render_ctx.surf_dd != NULL &&
        g_render_ctx.surf_dd->lpVtbl->Release(g_render_ctx.surf_dd) == 0) {
        g_render_ctx.surf_dd = NULL;
    }
    return 0;
}
