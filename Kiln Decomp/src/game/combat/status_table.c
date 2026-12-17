/* Character class status table loader (status.dat) and HUD Life/Magic/Enemy bar overlay. */

#include <string.h>

#include "game_globals.h"
#include "combat/status_table.h"
#include "gameplay/item_system.h"
#include "vfs/pak_loader.h"
#include "app/win_main.h"
#include "actors/actor_ai.h"

s32 Status_LoadDataFile(void)
{
    size_t byte_size = 0U;
    void *raw_data = Vfs_LoadPackedAsset(
        Vfs_FormatAssetPath(MIDGARD_ASSET_DIRECT_NAME, "status.dat"), &byte_size);

    g_character_classes = raw_data;
    if (g_character_classes == NULL) {
        return 0;
    }
    if ((byte_size % sizeof(MidgardCharClassDef)) != 0U) {
        return 0;
    }

    g_character_class_count = (s32)(byte_size / sizeof(MidgardCharClassDef));
    return 1;
}

void Status_DrawHudLabels(f32 delta_s)
{
    s32 row_h = g_render_ctx.screen_height / 30;
    M_HFONT font = Gdi_CreateFontSized(&g_logfont_times, row_h);
    M_HDC hdc = NULL;
    MidgardComputedStats eff;
    s32 text_x = row_h >> 2;
    s32 life_y = g_render_ctx.screen_height - row_h * 2;
    s32 magic_y = g_render_ctx.screen_height - row_h;
    s32 enemy_y = g_render_ctx.screen_height - row_h * 3;
    s32 bar_x = row_h * 3;

    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SelectObject(hdc, font);
    SetBkMode(hdc, 1);
    SetTextColor(hdc, 0x00FFFFFFU);
    ExtTextOutA(hdc, text_x, life_y, 0U, NULL, "Life", (M_UINT)lstrlenA("Life"), NULL);
    ExtTextOutA(hdc, text_x, magic_y, 0U, NULL, "Magic", (M_UINT)lstrlenA("Magic"), NULL);

    if (g_enemy_hud_timer > 0.25f) {
        f32 fade = (g_enemy_hud_timer < 1.0f) ? g_enemy_hud_timer : 1.0f;
        u32 shade = (u32)(s32)(fade * 255.0f) & 0xFFU;
        SetTextColor(hdc, shade | (shade << 8) | (shade << 16));
        ExtTextOutA(hdc, text_x, enemy_y, 0U, NULL, "Enemy", (M_UINT)lstrlenA("Enemy"), NULL);
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font);

    memset(&eff, 0, sizeof(eff));
    Item_ComputeEffectiveStats(&g_player_stats, &eff, NULL, NULL);

    g_render_ctx.d3d_device->lpVtbl->BeginScene(g_render_ctx.d3d_device);
    Combat_UpdateUiLayoutRects(bar_x, life_y, eff.max_hp, 0xC0000000U, 0);
    Combat_UpdateUiLayoutRects(bar_x, life_y, g_player_stats.hp, 0xC0FF0000U, 1);
    Combat_UpdateUiLayoutRects(bar_x, magic_y, (s32)eff.max_mp, 0xC0000000U, 0);
    Combat_UpdateUiLayoutRects(bar_x, magic_y, (s32)g_player_stats.mp_f, 0xC00000FFU, 1);

    if (g_enemy_hud_timer > 0.0f) {
        f32 fade = (g_enemy_hud_timer < 1.0f) ? g_enemy_hud_timer : 1.0f;
        u32 alpha = (u32)(s32)(fade * 192.0f) & 0xFFU;

        Combat_UpdateUiLayoutRects(bar_x, enemy_y, g_enemy_hud_max_hp, alpha << 24, 0);
        Combat_UpdateUiLayoutRects(
            bar_x, enemy_y, g_enemy_hud_hp, (alpha << 24) | 0x00FF0000U, 1);
        g_enemy_hud_timer -= delta_s / 100.0f;
    }
    g_render_ctx.d3d_device->lpVtbl->EndScene(g_render_ctx.d3d_device);
}

void Combat_UpdateUiLayoutRects(s32 x, s32 y, s32 width_units, u32 color, s32 layer)
{
    s32 saved_no_alpha = g_render_ctx.no_alpha;
    s32 is_black_bar = (saved_no_alpha == 1 && (color & 0x00FFFFFFU) == 0U) ? 1 : 0;
    M_RECT rc;
    M_SCREEN_QUAD_VERTEX verts[4];

    if (width_units == 0) {
        return;
    }

    if (is_black_bar != 0) {
        g_render_ctx.no_alpha = 0;
    }

    SetRect(&rc, 0, 0, (width_units * g_render_ctx.screen_width) / 640, g_render_ctx.screen_height / 40);
    OffsetRect(&rc, x, y + rc.bottom / 6);

    verts[0].x = (f32)rc.left;
    verts[0].y = (f32)rc.top;
    verts[0].z = 0.0f;
    verts[0].rhw = 1.0f;
    verts[0].color = App_ScaleColorAlpha(color, 0xFF);
    verts[0].specular = 0U;
    verts[0].u = 0.0f;
    verts[0].v = 0.0f;

    verts[1].x = (f32)rc.right;
    verts[1].y = (f32)rc.top;
    verts[1].z = 0.0f;
    verts[1].rhw = 1.0f;
    verts[1].color = App_ScaleColorAlpha(color, (is_black_bar != 0) ? 0xFF : 0xC0);
    verts[1].specular = 0U;
    verts[1].u = 0.0f;
    verts[1].v = 0.0f;

    verts[2].x = (f32)rc.right;
    verts[2].y = (f32)rc.bottom;
    verts[2].z = 0.0f;
    verts[2].rhw = 1.0f;
    verts[2].color = App_ScaleColorAlpha(color, (is_black_bar != 0) ? 0xFF : 0x60);
    verts[2].specular = 0U;
    verts[2].u = 0.0f;
    verts[2].v = 0.0f;

    verts[3].x = (f32)rc.left;
    verts[3].y = (f32)rc.bottom;
    verts[3].z = 0.0f;
    verts[3].rhw = 1.0f;
    verts[3].color = App_ScaleColorAlpha(color, (is_black_bar != 0) ? 0xFF : 0x80);
    verts[3].specular = 0U;
    verts[3].u = 0.0f;
    verts[3].v = 0.0f;

    Actor_SubmitScreenQuadStrip(verts, 4, 6, layer, 0, 0);
    g_render_ctx.no_alpha = saved_no_alpha;
}

void Status_DrawColoredText(const char *text)
{
    s32 row_h = g_render_ctx.screen_height >> 4;
    M_HFONT font = Gdi_CreateFontSized(&g_logfont_arial_black, row_h);
    M_HDC hdc = NULL;

    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SelectObject(hdc, font);
    SetBkMode(hdc, 1);
    SetTextColor(hdc, 0x00FFFFFFU);
    ExtTextOutA(hdc, row_h >> 2, 0, 0U, NULL, text, (M_UINT)lstrlenA(text), NULL);
    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font);
}
