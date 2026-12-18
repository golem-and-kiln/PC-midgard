/* DirectDraw / D3D2 device initialization, mode switching, driver enumeration and viewport presentation. */

#include <string.h>

#include "game_globals.h"
#include "render/ddraw_device.h"
#include "render/ddraw_surface.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"

M_HRESULT Render_RenderFrameAndPresent(
    f32 delta_time, void (*pre_render_cb)(void *, f32), void *cb_ctx)
{
    M_HRESULT hr = 0;

    if (g_render_ctx.initialized == 0) {
        return 0;
    }

    if (g_render_ctx.dirty_frames > 0) {
        g_render_ctx.viewport->lpVtbl->Configure(
            g_render_ctx.viewport, 0, 0,
            (u32)g_render_ctx.screen_width, (u32)g_render_ctx.screen_height);
        g_render_ctx.dirty_frames--;
    }

    g_render_ctx.active_render_ok = (s32)delta_time;
    hr = g_render_ctx.scene_frame->lpVtbl->Move(g_render_ctx.scene_frame, delta_time);
    if (hr == 0) {
        hr = g_render_ctx.scene_frame->lpVtbl->Move(g_render_ctx.scene_frame, 0.0f);
    }
    if (hr == 0) {
        hr = g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);
    }
    if (hr == 0) {
        if (pre_render_cb != NULL) {
            pre_render_cb(cb_ctx, delta_time);
        }
        hr = g_render_ctx.viewport->lpVtbl->Render(g_render_ctx.viewport, g_render_ctx.scene_frame);
        if (hr == 0) {
            hr = g_render_ctx.d3drm_device->lpVtbl->Update(g_render_ctx.d3drm_device);
        }
    }
    return hr;
}

u32 Render_ForceUpdateViewportRect(f32 x1, f32 y1, f32 x2, f32 y2)
{
    f32 cx1 = x1;
    f32 cy1 = y1;
    f32 cx2 = x2;
    f32 cy2 = y2;

    if (g_render_ctx.initialized == 0 || g_render_ctx.dirty_frames > 0) {
        return 0;
    }

    if (cx2 <= 0.0f || cy2 <= 0.0f ||
        cx1 >= (f32)g_render_ctx.screen_width || cy1 >= (f32)g_render_ctx.screen_height) {
        return 0;
    }

    if (cy2 >= (f32)g_render_ctx.screen_height) {
        cy2 = (f32)g_render_ctx.screen_height;
    }
    if (cx2 >= (f32)g_render_ctx.screen_width) {
        cx2 = (f32)g_render_ctx.screen_width;
    }
    if (cy1 < 0.0f) {
        cy1 = 0.0f;
    }
    if (cx1 < 0.0f) {
        cx1 = 0.0f;
    }

    return (u32)g_render_ctx.viewport->lpVtbl->ForceUpdate(
        g_render_ctx.viewport, (u32)cx1, (u32)cy1, (u32)cx2, (u32)cy2);
}

s32 Render_SwitchDisplayMode(s32 mode_index, s32 fullscreen)
{
    s32 ok = 0;

    Render_UpdateSupportedModeFlags(g_render_ctx.selected_driver);
    if (fullscreen != 0 &&
        (mode_index < 0 || mode_index >= g_render_ctx.mode_count ||
         g_render_ctx.modes[mode_index].supported == 0)) {
        return 0;
    }

    g_render_ctx.dither_enable = g_render_ctx.d3drm_device->lpVtbl->GetDither(g_render_ctx.d3drm_device);
    g_render_ctx.render_quality = (s32)g_render_ctx.d3drm_device->lpVtbl->GetQuality(g_render_ctx.d3drm_device);
    g_render_ctx.texture_quality = (s32)g_render_ctx.d3drm_device->lpVtbl->GetTextureQuality(g_render_ctx.d3drm_device);
    g_render_ctx.saved_front_clip = g_render_ctx.viewport->lpVtbl->GetFront(g_render_ctx.viewport);
    g_render_ctx.saved_back_clip = g_render_ctx.viewport->lpVtbl->GetBack(g_render_ctx.viewport);
    g_render_ctx.saved_field = g_render_ctx.viewport->lpVtbl->GetField(g_render_ctx.viewport);
    g_render_ctx.initialized = 0;

    if (g_render_ctx.is_fullscreen != 0) {
        g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(g_render_ctx.ddraw, g_render_ctx.hwnd, 8U);
        g_render_ctx.ddraw->lpVtbl->RestoreDisplayMode(g_render_ctx.ddraw);
    }

    Render_ReleaseDeviceResources();
    if (fullscreen == 0) {
        ok = (s32)Render_AdjustWindowedBounds();
    } else {
        ok = (s32)Render_EnterFullscreenMode(mode_index);
    }

    if (ok == 0) {
        if (g_render_ctx.is_fullscreen == 0) {
            Render_AdjustWindowedBounds();
        } else {
            Render_EnterFullscreenMode(g_render_ctx.selected_mode);
        }
    }

    g_render_ctx.viewport->lpVtbl->Configure(
        g_render_ctx.viewport, 0, 0,
        (u32)g_render_ctx.screen_width, (u32)g_render_ctx.screen_height);
    g_render_ctx.initialized = 1;
    return ok;
}

void Render_UpdateSupportedModeFlags(s32 driver_index)
{
    s32 i;

    for (i = 0; i < g_render_ctx.mode_count; i++) {
        u32 flag = D3drm_BppToDdbdFlag(g_render_ctx.modes[i].bpp);
        g_render_ctx.modes[i].supported =
            ((flag & g_render_ctx.drivers[driver_index].depth_bits) != 0) ? 1 : 0;
    }
}

void Render_ReleaseDeviceResources(void)
{
    if (g_render_ctx.on_destroy_cb != NULL) {
        g_render_ctx.on_destroy_cb();
    }
    if (g_render_ctx.viewport != NULL &&
        g_render_ctx.viewport->lpVtbl->Release(g_render_ctx.viewport) == 0) {
        g_render_ctx.viewport = NULL;
    }
    if (g_render_ctx.d3drm_device != NULL &&
        g_render_ctx.d3drm_device->lpVtbl->Release(g_render_ctx.d3drm_device) == 0) {
        g_render_ctx.d3drm_device = NULL;
    }
    if (g_render_ctx.d3d_device != NULL &&
        g_render_ctx.d3d_device->lpVtbl->Release(g_render_ctx.d3d_device) == 0) {
        g_render_ctx.d3d_device = NULL;
    }
    if (g_render_ctx.clipper != NULL &&
        g_render_ctx.clipper->lpVtbl->Release(g_render_ctx.clipper) == 0) {
        g_render_ctx.clipper = NULL;
    }
    if (g_render_ctx.back_surface != NULL &&
        g_render_ctx.back_surface->lpVtbl->Release(g_render_ctx.back_surface) == 0) {
        g_render_ctx.back_surface = NULL;
    }
    if (g_render_ctx.front_surface != NULL &&
        g_render_ctx.front_surface->lpVtbl->Release(g_render_ctx.front_surface) == 0) {
        g_render_ctx.front_surface = NULL;
    }
    if (g_render_ctx.z_surface != NULL) {
        g_render_ctx.z_surface->lpVtbl->Release(g_render_ctx.z_surface);
    }
    g_render_ctx.z_surface = NULL;
    g_render_ctx.back_surface = NULL;
    g_render_ctx.front_surface = NULL;
}

u32 Render_EnterFullscreenMode(s32 mode_index)
{
    M_RECT rc;
    u32 w = (u32)g_render_ctx.modes[mode_index].width;
    u32 h = (u32)g_render_ctx.modes[mode_index].height;
    u32 bpp = (u32)g_render_ctx.modes[mode_index].bpp;

    if (g_render_ctx.is_fullscreen == 0) {
        GetClientRect(g_render_ctx.hwnd, &rc);
        g_render_ctx.window_width = rc.right;
        g_render_ctx.window_height = rc.bottom;
    }

    if (g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(g_render_ctx.ddraw, g_render_ctx.hwnd, 0x51U) == 0 &&
        g_render_ctx.ddraw->lpVtbl->SetDisplayMode(g_render_ctx.ddraw, w, h, bpp) == 0 &&
        Render_CreatePrimaryAndBackBuffers(g_render_ctx.hwnd, w, h, bpp, 1) != 0 &&
        Render_CreateZBufferSurface(w, h) != 0 &&
        Render_CreateD3D2DeviceAndEnumFormats((s32)bpp) != 0 &&
        Render_ValidateDeviceNoOp() != 0) {
        g_render_ctx.selected_mode = mode_index;
        g_render_ctx.current_mode = g_render_ctx.modes[mode_index];
        g_render_ctx.screen_width = (s32)w;
        g_render_ctx.screen_height = (s32)h;
        g_render_ctx.is_fullscreen = 1;

        if ((g_render_ctx.on_init_cb == NULL || g_render_ctx.on_init_cb() != 0) &&
            Render_ConfigureD3DRMDeviceState() != 0) {
            u32 dev_w = g_render_ctx.d3drm_device->lpVtbl->GetWidth(g_render_ctx.d3drm_device);
            u32 dev_h = g_render_ctx.d3drm_device->lpVtbl->GetHeight(g_render_ctx.d3drm_device);
            if (g_render_ctx.d3drm->lpVtbl->CreateViewport(
                    g_render_ctx.d3drm, g_render_ctx.d3drm_device, g_render_ctx.camera_frame,
                    0, 0, dev_w, dev_h, &g_render_ctx.viewport) == 0 &&
                g_render_ctx.viewport->lpVtbl->SetFront(g_render_ctx.viewport, g_render_ctx.saved_front_clip) == 0 &&
                g_render_ctx.viewport->lpVtbl->SetBack(g_render_ctx.viewport, g_render_ctx.saved_back_clip) == 0 &&
                g_render_ctx.viewport->lpVtbl->SetField(g_render_ctx.viewport, g_render_ctx.saved_field) == 0) {
                return 1;
            }
        }
    }

    Render_ReleaseDeviceResources();
    if (g_render_ctx.is_fullscreen != 0) {
        g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(g_render_ctx.ddraw, g_render_ctx.hwnd, 8U);
        g_render_ctx.ddraw->lpVtbl->RestoreDisplayMode(g_render_ctx.ddraw);
    }
    return 0;
}

u32 Render_CreatePrimaryAndBackBuffers(M_HWND hwnd, u32 width, u32 height, u32 bpp, s32 fullscreen)
{
    M_DDSURFACEDESC desc;
    s32 created_ok = 0;

    (void)bpp;
    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);

    if (fullscreen == 0) {
        desc.flags = 1U;
        desc.dds_caps = 0x0200U;
        if (g_render_ctx.ddraw->lpVtbl->CreateSurface(g_render_ctx.ddraw, &desc, &g_render_ctx.front_surface, NULL) == 0) {
            g_render_ctx.back_surface = Gfx_CreateOffscreenSurface(width, height, 0x2040U);
            if (g_render_ctx.back_surface != NULL) {
                g_render_ctx.back_in_vidmem = ((desc.dds_caps & 0x4000U) != 0) ? 1 : 0;
                if (g_render_ctx.ddraw->lpVtbl->CreateClipper(g_render_ctx.ddraw, 0, &g_render_ctx.clipper, NULL) == 0 &&
                    g_render_ctx.clipper->lpVtbl->SetHWnd(g_render_ctx.clipper, 0, hwnd) == 0 &&
                    g_render_ctx.front_surface->lpVtbl->SetClipper(g_render_ctx.front_surface, g_render_ctx.clipper) == 0) {
                    if (g_render_ctx.clipper->lpVtbl->Release(g_render_ctx.clipper) == 0) {
                        g_render_ctx.clipper = NULL;
                    }
                    created_ok = 1;
                }
            }
        }
    } else {
        desc.flags = 0x21U;
        desc.back_buffer_count = 1U;
        desc.dds_caps = (g_render_ctx.fullscreen_zbuf_ok == 0) ? 0x2218U : 0x2A18U;
        if (g_render_ctx.ddraw->lpVtbl->CreateSurface(g_render_ctx.ddraw, &desc, &g_render_ctx.front_surface, NULL) == 0) {
            u32 back_caps = 4U;
            if (g_render_ctx.front_surface->lpVtbl->GetAttachedSurface(
                    g_render_ctx.front_surface, &back_caps, &g_render_ctx.back_surface) == 0 &&
                g_render_ctx.back_surface->lpVtbl->GetSurfaceDesc(g_render_ctx.back_surface, &desc) == 0) {
                g_render_ctx.back_in_vidmem = ((desc.dds_caps & 0x4000U) != 0) ? 1 : 0;
                created_ok = 1;
            }
        }
    }

    if (created_ok != 0) {
        Gfx_ClearSurfaceRect(g_render_ctx.front_surface, NULL, 0);
        Gfx_ClearSurfaceRect(g_render_ctx.back_surface, NULL, 0);
        return 1;
    }
    return 0;
}

u32 Render_CreateZBufferSurface(u32 width, u32 height)
{
    M_DDSURFACEDESC desc;
    u32 z_flags;

    if (g_render_ctx.active_driver.supports_alpha == 0) {
        return 1;
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    desc.flags = 0x47U;
    desc.width = width;
    desc.height = height;
    desc.dds_caps = ((g_render_ctx.active_driver.is_hardware != 0) ? 0x4000U : 0x0800U) | 0x20000U;

    z_flags = g_render_ctx.active_driver.depth_bits;
    if ((z_flags & 0x0100U) != 0) {
        desc.mipmap_count_or_refresh = 32U;
    } else if ((z_flags & 0x0200U) != 0) {
        desc.mipmap_count_or_refresh = 24U;
    } else if ((z_flags & 0x0400U) != 0) {
        desc.mipmap_count_or_refresh = 16U;
    } else if ((z_flags & 0x0800U) != 0) {
        desc.mipmap_count_or_refresh = 8U;
    } else {
        return 0;
    }

    if (g_render_ctx.ddraw->lpVtbl->CreateSurface(g_render_ctx.ddraw, &desc, &g_render_ctx.z_surface, NULL) == 0 &&
        g_render_ctx.back_surface->lpVtbl->AddAttachedSurface(g_render_ctx.back_surface, g_render_ctx.z_surface) == 0) {
        return 1;
    }
    return 0;
}

u32 Render_CreateD3D2DeviceAndEnumFormats(s32 wanted_bpp)
{
    if (g_render_ctx.d3d_device != NULL &&
        g_render_ctx.d3d_device->lpVtbl->Release(g_render_ctx.d3d_device) == 0) {
        g_render_ctx.d3d_device = NULL;
    }

    if (g_render_ctx.d3d2->lpVtbl->CreateDevice(
            g_render_ctx.d3d2, &g_render_ctx.active_driver.guid, g_render_ctx.back_surface, &g_render_ctx.d3d_device) == 0) {
        g_render_ctx.tex_format_count = 0;
        memset(g_render_ctx.tex_formats, 0, sizeof(g_render_ctx.tex_formats));
        if (g_render_ctx.d3d_device->lpVtbl->EnumTextureFormats(
                g_render_ctx.d3d_device, (void *)Render_EnumTextureFormatsCallback, (void *)(uintptr_t)wanted_bpp) == 0) {
            return 1;
        }
    }
    return 0;
}

u32 Render_EnumTextureFormatsCallback(const M_DDSURFACEDESC *surf_desc, s32 wanted_bpp)
{
    MidgardD3dPixelFormat pf;
    s32 idx = g_render_ctx.tex_format_count;

    g_render_ctx.tex_format_count++;
    memcpy(g_render_ctx.tex_formats[idx], surf_desc->pixel_format, 32U);
    memcpy(&pf, surf_desc->pixel_format, sizeof(pf));

    if ((pf.flags & 3U) == 0 &&
        (pf.rgb_bit_count > 8U || (pf.flags & 0x28U) != 0) &&
        (pf.rgb_bit_count < 9U || (pf.flags & 0x40U) != 0) &&
        pf.rgb_bit_count >= 8U) {
        if (g_render_ctx.tex_format_count == 1 ||
            ((u32)wanted_bpp < pf.rgb_bit_count &&
             (s32)(pf.rgb_bit_count - (u32)wanted_bpp) <
                 (s32)(g_render_ctx.tex_formats[g_render_ctx.selected_tex_format][3] - (u32)wanted_bpp))) {
            g_render_ctx.selected_tex_format = idx;
        }
    }
    return 1;
}

u32 Render_ValidateDeviceNoOp(void)
{
    return 1;
}

u32 Render_ConfigureD3DRMDeviceState(void)
{
    M_HRESULT hr;
    u32 buf_count;

    hr = g_render_ctx.d3drm->lpVtbl->CreateDeviceFromD3D(
        g_render_ctx.d3drm, g_render_ctx.d3d2, g_render_ctx.d3d_device, &g_render_ctx.d3drm_device);
    if (hr != 0) {
        return 0;
    }

    buf_count = (g_render_ctx.is_fullscreen != 0 && g_render_ctx.back_in_vidmem != 0) ? 2U : 1U;
    g_render_ctx.buffer_count = (s32)buf_count;

    if (g_render_ctx.d3drm_device->lpVtbl->SetBufferCount(g_render_ctx.d3drm_device, buf_count) != 0 ||
        g_render_ctx.d3drm_device->lpVtbl->SetDither(g_render_ctx.d3drm_device, g_render_ctx.dither_enable) != 0 ||
        g_render_ctx.d3drm_device->lpVtbl->SetQuality(g_render_ctx.d3drm_device, (u32)g_render_ctx.render_quality) != 0 ||
        g_render_ctx.d3drm_device->lpVtbl->SetTextureQuality(g_render_ctx.d3drm_device, (u32)g_render_ctx.texture_quality) != 0) {
        return 0;
    }

    switch (g_render_ctx.current_mode.bpp) {
    case 1:
        hr = g_render_ctx.d3drm_device->lpVtbl->SetShades(g_render_ctx.d3drm_device, 4U);
        if (hr == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->SetDefaultTextureShades(g_render_ctx.d3drm, 4U);
        }
        break;
    case 16:
        hr = g_render_ctx.d3drm_device->lpVtbl->SetShades(g_render_ctx.d3drm_device, 32U);
        if (hr == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->SetDefaultTextureColors(g_render_ctx.d3drm, 64U);
        }
        if (hr == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->SetDefaultTextureShades(g_render_ctx.d3drm, 64U);
        }
        break;
    case 24:
    case 32:
        hr = g_render_ctx.d3drm_device->lpVtbl->SetShades(g_render_ctx.d3drm_device, 256U);
        if (hr == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->SetDefaultTextureColors(g_render_ctx.d3drm, 64U);
        }
        if (hr == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->SetDefaultTextureShades(g_render_ctx.d3drm, 256U);
        }
        break;
    default:
        hr = 0;
        break;
    }

    return (hr == 0) ? 1U : 0U;
}

u32 Render_AdjustWindowedBounds(void)
{
    M_RECT rc;
    u32 ex_style;
    u32 style;
    s32 has_menu;
    s32 w;
    s32 h;
    u32 bpp;

    if (g_render_ctx.is_fullscreen == 0 ||
        (g_render_ctx.ddraw->lpVtbl->RestoreDisplayMode(g_render_ctx.ddraw) == 0 &&
         g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(g_render_ctx.ddraw, g_render_ctx.hwnd, 8U) == 0)) {
        w = g_render_ctx.window_width;
        h = g_render_ctx.window_height;
        SetRect(&rc, 0, 0, w, h);
        ex_style = (u32)GetWindowLongA(g_render_ctx.hwnd, -20);
        has_menu = (GetMenu(g_render_ctx.hwnd) != NULL) ? 1 : 0;
        style = (u32)GetWindowLongA(g_render_ctx.hwnd, -16);
        AdjustWindowRectEx(&rc, style, has_menu, ex_style);

        SetWindowPos(
            g_render_ctx.hwnd, NULL, 0, 0,
            rc.right - rc.left, rc.bottom - rc.top, 0x16U);
        SetWindowPos(
            g_render_ctx.hwnd, (M_HWND)(intptr_t)-2, 0, 0, 0, 0, 0x13U);

        bpp = (u32)g_render_ctx.desktop_bpp;
        if (Render_CreatePrimaryAndBackBuffers(g_render_ctx.hwnd, (u32)w, (u32)h, bpp, 0) != 0 &&
            Render_CreateZBufferSurface((u32)w, (u32)h) != 0 &&
            Render_CreateD3D2DeviceAndEnumFormats((s32)bpp) != 0 &&
            Render_ValidateDeviceNoOp() != 0) {
            g_render_ctx.current_mode.width = g_render_ctx.desktop_width;
            g_render_ctx.current_mode.height = g_render_ctx.desktop_height;
            g_render_ctx.current_mode.bpp = g_render_ctx.desktop_bpp;
            g_render_ctx.current_mode.supported = 1;
            g_render_ctx.screen_width = w;
            g_render_ctx.screen_height = h;
            g_render_ctx.is_fullscreen = 0;

            if ((g_render_ctx.on_init_cb == NULL || g_render_ctx.on_init_cb() != 0) &&
                Render_ConfigureD3DRMDeviceState() != 0) {
                u32 dev_w = g_render_ctx.d3drm_device->lpVtbl->GetWidth(g_render_ctx.d3drm_device);
                u32 dev_h = g_render_ctx.d3drm_device->lpVtbl->GetHeight(g_render_ctx.d3drm_device);
                if (g_render_ctx.d3drm->lpVtbl->CreateViewport(
                        g_render_ctx.d3drm, g_render_ctx.d3drm_device, g_render_ctx.camera_frame,
                        0, 0, dev_w, dev_h, &g_render_ctx.viewport) == 0 &&
                    g_render_ctx.viewport->lpVtbl->SetFront(g_render_ctx.viewport, g_render_ctx.saved_front_clip) == 0 &&
                    g_render_ctx.viewport->lpVtbl->SetBack(g_render_ctx.viewport, g_render_ctx.saved_back_clip) == 0 &&
                    g_render_ctx.viewport->lpVtbl->SetField(g_render_ctx.viewport, g_render_ctx.saved_field) == 0) {
                    return 1;
                }
            }
        }
    }

    Render_ReleaseDeviceResources();
    return 0;
}

s32 Render_SwitchD3DDriver(s32 driver_index)
{
    s32 prev_driver = g_render_ctx.selected_driver;
    s32 switched;

    g_render_ctx.selected_driver = driver_index;
    Render_UpdateSupportedModeFlags(driver_index);
    if (g_render_ctx.is_fullscreen != 0 &&
        g_render_ctx.modes[g_render_ctx.selected_mode].supported == 0) {
        g_render_ctx.selected_driver = prev_driver;
        Render_UpdateSupportedModeFlags(prev_driver);
        return 0;
    }

    g_render_ctx.active_driver = g_render_ctx.drivers[g_render_ctx.selected_driver];
    switched = Render_SwitchDisplayMode(g_render_ctx.selected_mode, g_render_ctx.is_fullscreen);
    if (switched == 0) {
        g_render_ctx.selected_driver = prev_driver;
        Render_UpdateSupportedModeFlags(prev_driver);
        g_render_ctx.active_driver = g_render_ctx.drivers[g_render_ctx.selected_driver];
        Render_SwitchDisplayMode(g_render_ctx.selected_mode, g_render_ctx.is_fullscreen);
    }
    return switched;
}

u32 Render_InitializeDirect3DRM(
    M_HWND hwnd, s32 fullscreen, s32 software_only, s32 (*on_init)(void), void (*on_destroy)(void))
{
    M_IDirectDraw *dd = NULL;
    M_HDC screen_dc;
    M_RECT client_rc;
    s32 i;
    s32 j;
    s32 best_idx;
    s32 want_w;
    s32 want_h;
    s32 want_bpp;
    u32 coop_ok;

    memset(&g_render_ctx, 0, sizeof(g_render_ctx));
    g_render_ctx.hwnd = hwnd;
    g_render_ctx.render_quality = 0x88;

    if (Direct3DRMCreate(&g_render_ctx.d3drm1) == 0 &&
        g_render_ctx.d3drm1->lpVtbl->QueryInterface(
            g_render_ctx.d3drm1, &M_IID_IDirect3DRM3, (void **)&g_render_ctx.d3drm) == 0) {
        g_render_ctx.software_only_flag = software_only;
        if (software_only != 0 ||
            DirectDrawEnumerateA((void *)Render_CreateDirectDrawPrimary, &dd) == 0) {
            if (dd == NULL) {
                g_render_ctx.can_windowed = 1;
                if (DirectDrawCreate(NULL, &dd, NULL) != 0) {
                    Render_ShutdownDirect3DRM();
                    return 0;
                }
            }
            g_render_ctx.ddraw = dd;
            Gfx_AttachHelperToRenderCtx(&g_render_ctx);
            Gfx_EnumHelperDisplayModes(dd, (void *)Render_EnumDisplayModesCallback);

            for (i = 0; i < g_render_ctx.mode_count; i++) {
                for (j = i + 1; j < g_render_ctx.mode_count; j++) {
                    s32 score_i = g_render_ctx.modes[i].bpp * 1000 +
                        g_render_ctx.modes[i].width + g_render_ctx.modes[i].height;
                    s32 score_j = g_render_ctx.modes[j].bpp * 1000 +
                        g_render_ctx.modes[j].width + g_render_ctx.modes[j].height;
                    if (score_i < score_j) {
                        MidgardDisplayMode tmp = g_render_ctx.modes[i];
                        g_render_ctx.modes[i] = g_render_ctx.modes[j];
                        g_render_ctx.modes[j] = tmp;
                    }
                }
            }

            g_render_ctx.desktop_width = GetSystemMetrics(0);
            g_render_ctx.desktop_height = GetSystemMetrics(1);
            screen_dc = GetDC(NULL);
            g_render_ctx.desktop_bpp = GetDeviceCaps(screen_dc, 12);
            ReleaseDC(NULL, screen_dc);

            GetClientRect(hwnd, &client_rc);
            g_render_ctx.window_width = client_rc.right;
            g_render_ctx.window_height = client_rc.bottom;

            if (g_render_ctx.ddraw->lpVtbl->QueryInterface(
                    g_render_ctx.ddraw, &M_IID_IDirect3D2, (void **)&g_render_ctx.d3d2) == 0) {
                g_render_ctx.d3d2->lpVtbl->EnumDevices(
                    g_render_ctx.d3d2, (void *)Render_EnumD3DDevicesCallback, NULL);

                best_idx = -1;
                for (i = 0; i < g_render_ctx.driver_count; i++) {
                    if (best_idx < 0) {
                        best_idx = i;
                    }
                    if (g_render_ctx.drivers[i].is_hardware != 0) {
                        best_idx = i;
                        break;
                    }
                    if ((g_render_ctx.drivers[i].shade_caps & 2U) != 0) {
                        best_idx = i;
                    }
                }

                if (best_idx >= 0 && best_idx != g_render_ctx.driver_count) {
                    g_render_ctx.selected_driver = best_idx;
                    Render_UpdateSupportedModeFlags(best_idx);
                    g_render_ctx.active_driver = g_render_ctx.drivers[g_render_ctx.selected_driver];

                    want_w = (s32)Config_ReadRegistryDword("Main", "ScreenWidth");
                    want_h = (s32)Config_ReadRegistryDword("Main", "ScreenHeight");
                    want_bpp = (s32)Config_ReadRegistryDword("Main", "ScreenBpp");

                    best_idx = -1;
                    for (i = 0; i < g_render_ctx.mode_count; i++) {
                        if (g_render_ctx.modes[i].supported == 0) {
                            continue;
                        }
                        if (g_render_ctx.modes[i].width == want_w &&
                            g_render_ctx.modes[i].height == want_h &&
                            g_render_ctx.modes[i].bpp == want_bpp) {
                            best_idx = i;
                            break;
                        }
                        if (g_render_ctx.modes[i].width == 640 &&
                            g_render_ctx.modes[i].height == 480 &&
                            (best_idx < 0 || g_render_ctx.modes[i].bpp == want_bpp)) {
                            best_idx = i;
                        }
                    }

                    if (best_idx >= 0 && best_idx != g_render_ctx.mode_count) {
                        g_render_ctx.selected_mode = best_idx;
                        g_render_ctx.is_fullscreen = fullscreen;
                        if (g_render_ctx.modes[best_idx].bpp != want_bpp || g_render_ctx.can_windowed == 0) {
                            g_render_ctx.is_fullscreen = 1;
                        }
                        g_render_ctx.on_destroy_cb = on_destroy;
                        g_render_ctx.current_mode = g_render_ctx.modes[best_idx];

                        want_w = g_render_ctx.modes[g_render_ctx.selected_mode].width;
                        want_h = g_render_ctx.modes[g_render_ctx.selected_mode].height;
                        want_bpp = g_render_ctx.modes[g_render_ctx.selected_mode].bpp;

                        if (g_render_ctx.is_fullscreen == 0) {
                            coop_ok = (g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(
                                g_render_ctx.ddraw, hwnd, 8U) == 0);
                            if (coop_ok != 0) {
                                GetClientRect(hwnd, &client_rc);
                                want_w = client_rc.right;
                                want_h = client_rc.bottom;
                            }
                        } else {
                            coop_ok = (g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(
                                    g_render_ctx.ddraw, hwnd, 0x51U) == 0 &&
                                g_render_ctx.ddraw->lpVtbl->SetDisplayMode(
                                    g_render_ctx.ddraw, (u32)want_w, (u32)want_h, (u32)want_bpp) == 0);
                        }

                        if (coop_ok != 0) {
                            g_render_ctx.screen_width = want_w;
                            g_render_ctx.screen_height = want_h;
                            if (Render_CreatePrimaryAndBackBuffers(
                                    hwnd, (u32)want_w, (u32)want_h, (u32)want_bpp, g_render_ctx.is_fullscreen) != 0 &&
                                Render_CreateZBufferSurface((u32)want_w, (u32)want_h) != 0 &&
                                Render_CreateD3D2DeviceAndEnumFormats(want_bpp) != 0 &&
                                Render_ValidateDeviceNoOp() != 0) {
                                g_render_ctx.on_init_cb = on_init;
                                if (on_init == NULL || on_init() != 0) {
                                    g_render_ctx.on_destroy_cb = on_destroy;
                                    g_render_ctx.dither_enable = 1;
                                    g_render_ctx.render_quality = 0x89;
                                    g_render_ctx.texture_quality = 0;
                                    if (Render_ConfigureD3DRMDeviceState() != 0 &&
                                        D3drm_CreateFrame(&g_render_ctx.scene_frame, NULL) == 0 &&
                                        D3drm_ResetCameraAndViewport(NULL) == 0) {
                                        Render_UpdateSupportedModeFlags(g_render_ctx.selected_driver);
                                        Gfx_AttachHelperToRenderCtx(&g_render_ctx);
                                        g_render_ctx.initialized = 1;
                                        return 1;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    Render_ShutdownDirect3DRM();
    return 0;
}

u32 Render_CreateDirectDrawPrimary(
    M_GUID *guid, const char *driver_desc, const char *driver_name, M_IDirectDraw **out_dd)
{
    M_DDDEVICEIDENTIFIER ident;
    M_IDirectDraw *dd = NULL;
    M_IDirectDraw4 *dd4 = NULL;
    char preferred_dd[256];
    u32 hw_caps[95];
    u32 hel_caps[95];

    (void)driver_desc;
    (void)driver_name;
    preferred_dd[0] = '\0';
    Config_ReadRegistryValue("Main", "DirectDraw", (u8 *)preferred_dd);
    if (DirectDrawCreate(guid, &dd, NULL) != 0) {
        return 1;
    }

    dd->lpVtbl->QueryInterface(dd, &M_IID_IDirectDraw4, (void **)&dd4);
    dd4->lpVtbl->GetDeviceIdentifier(dd4, &ident, 0);
    if (dd4 != NULL && dd4->lpVtbl->Release(dd4) == 0) {
        dd4 = NULL;
    }

    if ((preferred_dd[0] != '\0' || guid == NULL) && strcmp(preferred_dd, ident.description) != 0) {
        if (dd != NULL) {
            dd->lpVtbl->Release(dd);
        }
        return 1;
    }

    memset(hw_caps, 0, sizeof(hw_caps));
    hw_caps[0] = 0x17CU;
    memset(hel_caps, 0, sizeof(hel_caps));
    hel_caps[0] = 0x17CU;
    if (dd->lpVtbl->GetCaps(dd, hw_caps, hel_caps) == 0) {
        g_render_ctx.can_windowed = ((hw_caps[2] & 0x40U) != 0) ? 1 : 0;
        *out_dd = dd;
        return 0;
    }

    dd->lpVtbl->Release(dd);
    return 1;
}

s32 Render_EnumDisplayModesCallback(const M_DDSURFACEDESC *desc, void *ctx)
{
    s32 idx = g_render_ctx.mode_count;

    (void)ctx;
    g_render_ctx.modes[idx].width = (s32)desc->width;
    g_render_ctx.modes[idx].height = (s32)desc->height;
    g_render_ctx.modes[idx].bpp = (s32)desc->pixel_format[3];
    g_render_ctx.mode_count++;
    return (g_render_ctx.mode_count != 80) ? 1 : 0;
}

u32 Render_EnumD3DDevicesCallback(
    const M_GUID *guid, const char *dev_desc, const char *dev_name,
    const MidgardD3dDeviceDesc *hw_desc, const MidgardD3dDeviceDesc *hel_desc)
{
    s32 idx = g_render_ctx.driver_count;
    const MidgardD3dDeviceDesc *chosen_caps;
    MidgardD3dDriverInfo *drv = &g_render_ctx.drivers[idx];

    if (g_render_ctx.software_only_flag != 0 && hw_desc->color_model != 0) {
        return 1;
    }

    drv->guid = *guid;
    lstrcpyA(drv->driver_name, dev_name);
    lstrcpyA(drv->driver_desc, dev_desc);
    if (hw_desc->color_model == 0) {
        drv->is_hardware = 0;
        chosen_caps = hel_desc;
    } else {
        drv->is_hardware = 1;
        chosen_caps = hw_desc;
    }

    drv->shade_caps = chosen_caps->dev_caps;
    drv->depth_bits = chosen_caps->raw_words[35];
    drv->supports_dither = ((chosen_caps->raw_words[29] & 1U) != 0) ? 1 : 0;
    drv->supports_alpha = (chosen_caps->raw_words[36] != 0) ? 1 : 0;
    drv->supports_filter = ((drv->depth_bits & D3drm_BppToDdbdFlag(g_render_ctx.desktop_bpp)) != 0) ? 1 : 0;

    g_render_ctx.driver_count++;
    return (g_render_ctx.driver_count == 5) ? 0 : 1;
}

void Render_ShutdownDirect3DRM(void)
{
    g_render_ctx.initialized = 0;
    if (g_render_ctx.is_fullscreen != 0) {
        g_render_ctx.ddraw->lpVtbl->SetCooperativeLevel(g_render_ctx.ddraw, g_render_ctx.hwnd, 8U);
        g_render_ctx.ddraw->lpVtbl->RestoreDisplayMode(g_render_ctx.ddraw);
    }

    Render_ReleaseDeviceResources();
    if (g_render_ctx.d3d2 != NULL &&
        g_render_ctx.d3d2->lpVtbl->Release(g_render_ctx.d3d2) == 0) {
        g_render_ctx.d3d2 = NULL;
    }
    D3drm_ReleaseCameraFrame();
    if (g_render_ctx.scene_frame != NULL &&
        g_render_ctx.scene_frame->lpVtbl->Release(g_render_ctx.scene_frame) == 0) {
        g_render_ctx.scene_frame = NULL;
    }
    if (g_render_ctx.d3drm != NULL &&
        g_render_ctx.d3drm->lpVtbl->Release(g_render_ctx.d3drm) == 0) {
        g_render_ctx.d3drm = NULL;
    }
    if (g_render_ctx.d3drm1 != NULL &&
        g_render_ctx.d3drm1->lpVtbl->Release(g_render_ctx.d3drm1) == 0) {
        g_render_ctx.d3drm1 = NULL;
    }
    if (g_render_ctx.ddraw != NULL &&
        g_render_ctx.ddraw->lpVtbl->Release(g_render_ctx.ddraw) == 0) {
        g_render_ctx.ddraw = NULL;
    }
    memset(&g_render_ctx, 0, sizeof(g_render_ctx));
}

u32 Render_GetRefCountAndRelease(M_IUnknown *obj)
{
    u32 ref = obj->lpVtbl->AddRef(obj);
    obj->lpVtbl->Release(obj);
    return ref;
}
