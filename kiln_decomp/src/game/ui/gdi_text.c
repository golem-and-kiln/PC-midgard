/* GDI shadowed text overlay and progress gauge renderer on the DirectDraw back surface. */

#include <string.h>

#include "game_globals.h"
#include "ui/gdi_text.h"
#include "vfs/pak_loader.h"
#include "render/ddraw_surface.h"
#include "actors/spell_effects.h"

void Ui_DrawShadowedGdiText(u32 unused_mode, const char *bg_name, s32 progress_percent, const char *label_fmt)
{
    M_IDirect3DDevice2 *fx_dev = (M_IDirect3DDevice2 *)g_d3d_fx_device;
    const char *active_name;
    char bmp_rel[260];
    char text_buf[128];
    const char *bmp_full;
    M_HBITMAP bg_bmp;
    M_HFONT font;
    M_HDC back_dc = NULL;
    M_TEXTMETRIC_SIZE text_size;
    M_RECT text_rect;
    M_RECT src_rect;
    M_RECT dst_rect;
    M_POINT pt;
    s32 len;
    s32 text_x;
    s32 text_y;

    (void)unused_mode;
    if (bg_name == NULL || bg_name[0] == '\0') {
        active_name = g_font_cache.cached_overlay_label;
    } else {
        lstrcpyA(g_font_cache.cached_overlay_label, bg_name);
        active_name = bg_name;
    }

    Gfx_ClearSurfaceRect(g_render_ctx.back_surface, NULL, 0);
    if (active_name != NULL) {
        Gfx_BltSurfaceRegion(g_render_ctx.back_surface, 0, 0, g_render_ctx.work_surface, NULL, 0);
        wsprintfA(bmp_rel, "%s%d", active_name, g_render_ctx.screen_width);
        bmp_full = Vfs_FormatAssetPath(MIDGARD_ASSET_BITMAP, bmp_rel, 0);
        bg_bmp = Gfx_LoadBitmapResOrFile(bmp_full, NULL);
        if (bg_bmp != NULL) {
            Gfx_CopyBitmapToSurface(g_render_ctx.back_surface, bg_bmp, NULL, NULL);
            DeleteObject(bg_bmp);
        }
    }

    if (g_render_ctx.back_surface != NULL) {
        if (g_font_cache.heading_logfont.face_name[0] == '\0') {
            memset(&g_font_cache.heading_logfont, 0, sizeof(g_font_cache.heading_logfont));
            g_font_cache.heading_logfont.weight = 400;
            lstrcpyA(g_font_cache.heading_logfont.face_name, "Arial black");
        }

        font = Gdi_CreateFontSized(&g_font_cache.heading_logfont, g_render_ctx.screen_width / 16);
        wsprintfA(text_buf, "%s", label_fmt);

        g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &back_dc);
        SelectObject(back_dc, font);
        SetBkMode(back_dc, M_TRANSPARENT);
        len = lstrlenA(text_buf);
        GetTextExtentPoint32A(back_dc, text_buf, len, &text_size);

        SetRect(&text_rect, 0, 0, g_render_ctx.screen_width, g_render_ctx.screen_height);
        text_x = g_render_ctx.screen_width - len * (g_render_ctx.screen_width / 32);
        text_y = (g_render_ctx.screen_height * 17) / 20;

        SetTextColor(back_dc, 0);
        ExtTextOutA(back_dc, text_x + 2, text_y + 2, 4U, &text_rect, text_buf, (u32)len, NULL);
        SetTextColor(back_dc, 0x00FFFFFFU);
        ExtTextOutA(back_dc, text_x, text_y, 4U, &text_rect, text_buf, (u32)len, NULL);

        g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, back_dc);
        DeleteObject(font);

        g_render_ctx.viewport->lpVtbl->Configure(g_render_ctx.viewport, 0, 0, (u32)text_size.cx, (u32)text_size.cy);
        fx_dev->lpVtbl->BeginScene(fx_dev);
        Fx_DrawGradientBar(
            g_render_ctx.back_surface,
            0,
            (g_render_ctx.screen_height * 19) / 20,
            g_render_ctx.screen_width,
            g_render_ctx.screen_height,
            0x80FF0000U,
            0x80000000U,
            progress_percent);
        fx_dev->lpVtbl->EndScene(fx_dev);

        SetRect(&src_rect, 0, 0, g_render_ctx.screen_width, g_render_ctx.screen_height);
        CopyRect(&dst_rect, &src_rect);
        if (g_render_ctx.is_fullscreen == 0) {
            pt.x = 0;
            pt.y = 0;
            ClientToScreen(g_app_state.main_hwnd, &pt);
            OffsetRect(&dst_rect, pt.x, pt.y);
        }

        if (g_render_ctx.front_surface->lpVtbl->Blt(
                g_render_ctx.front_surface, &dst_rect, g_render_ctx.back_surface, &src_rect, 0x01000000U, NULL) ==
            (M_HRESULT)0x887601C2U) {
            g_render_ctx.front_surface->lpVtbl->Restore(g_render_ctx.front_surface);
            g_render_ctx.back_surface->lpVtbl->Restore(g_render_ctx.back_surface);
        }
    }
}
