/* Modal menu stack, 3D-beveled panel rendering, render options, quit confirm and title menus. */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "game_globals.h"
#include "core/game_loop.h"
#include "app/win_main.h"
#include "vfs/pak_loader.h"
#include "input/dinput_joy.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_surface.h"
#include "player/player_anim.h"
#include "player/player_magic.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_stage.h"
#include "actors/actor_ai.h"
#include "actors/npc_dialogue.h"
#include "actors/spell_effects.h"
#include "ui/gdi_text.h"
#include "ui/hud_panels.h"
#include "ui/title_char_create.h"

#define MENU_MAX_DEPTH              10
#define MENU_EVT_CONFIRM            1
#define MENU_EVT_CANCEL             2
#define MENU_EVT_CLOSE              3
#define MENU_EVT_UP                 4
#define MENU_EVT_DOWN               5
#define MENU_EVT_LEFT               6
#define MENU_EVT_RIGHT              7
#define MENU_EVT_SELECTION_CHANGED  8
#define MENU_PRIM_TRISTRIP          5
#define MENU_PRIM_TRIFAN            6
#define MENU_JOY_DEADZONE           500

static void GameUi_SetQuadVertex(
    M_SCREEN_QUAD_VERTEX *v, s32 x, s32 y, u32 base_color, s32 alpha_scale)
{
    v->x = (f32)x;
    v->y = (f32)y;
    v->z = 0.0f;
    v->rhw = 1.0f;
    v->color = App_ScaleColorAlpha(base_color, alpha_scale);
    v->specular = 0U;
    v->u = 0.0f;
    v->v = 0.0f;
}

static M_COLORREF GameUi_ComputeRowTextColor(u32 argb_base, s32 is_selected)
{
    u32 r = (argb_base >> 16) & 0xFFU;
    u32 g = (argb_base >> 8) & 0xFFU;
    u32 b = argb_base & 0xFFU;

    if (is_selected != 0) {
        return ((r + 0xFFU) >> 1) |
               (((g + 0xFFU) >> 1) << 8) |
               (((b + 0xFFU) >> 1) << 16);
    }

    {
        u32 scale = (argb_base >> 24) * 3U / 2U;
        if (scale > 0xFFU) {
            scale = 0xFFU;
        }
        return (((r * scale) / 0xFFU) & 0xFFU) |
               ((((g * scale) / 0xFFU) & 0xFFU) << 8) |
               ((((b * scale) / 0xFFU) & 0xFFU) << 16);
    }
}

void GameUi_DrawShadedPanelRect(
    s32 left, s32 top, s32 right, s32 bottom, s32 border, u32 base_color)
{
    M_SCREEN_QUAD_VERTEX verts[6];
    s32 b = abs(border);
    s32 il = left + b;
    s32 it = top + b;
    s32 ir = right - b;
    s32 ib = bottom - b;

    if (border < 0) {
        GameUi_SetQuadVertex(&verts[0], il, ib, base_color, 0x60);
        GameUi_SetQuadVertex(&verts[1], left, bottom, base_color, 0x60);
        GameUi_SetQuadVertex(&verts[2], il, it, base_color, 0x30);
        GameUi_SetQuadVertex(&verts[3], left, top, base_color, 0x38);
        GameUi_SetQuadVertex(&verts[4], ir, it, base_color, 0x40);
        GameUi_SetQuadVertex(&verts[5], right, top, base_color, 0x40);
        Actor_SubmitScreenQuadStrip(verts, 6, MENU_PRIM_TRISTRIP, 0, 0, 0);

        GameUi_SetQuadVertex(&verts[0], left, bottom, base_color, 0xA0);
        GameUi_SetQuadVertex(&verts[1], il, ib, base_color, 0x80);
        GameUi_SetQuadVertex(&verts[2], right, bottom, base_color, 0xD0);
        GameUi_SetQuadVertex(&verts[3], ir, ib, base_color, 0xFF);
        GameUi_SetQuadVertex(&verts[4], right, top, base_color, 0xA0);
        GameUi_SetQuadVertex(&verts[5], ir, it, base_color, 0x80);
        Actor_SubmitScreenQuadStrip(verts, 6, MENU_PRIM_TRISTRIP, 0, 0, 0);
    } else if (border > 0) {
        GameUi_SetQuadVertex(&verts[0], il, ib, base_color, 0xA0);
        GameUi_SetQuadVertex(&verts[1], left, bottom, base_color, 0x80);
        GameUi_SetQuadVertex(&verts[2], il, it, base_color, 0xD0);
        GameUi_SetQuadVertex(&verts[3], left, top, base_color, 0xFF);
        GameUi_SetQuadVertex(&verts[4], ir, it, base_color, 0xA0);
        GameUi_SetQuadVertex(&verts[5], right, top, base_color, 0x80);
        Actor_SubmitScreenQuadStrip(verts, 6, MENU_PRIM_TRISTRIP, 0, 0, 0);

        GameUi_SetQuadVertex(&verts[0], left, bottom, base_color, 0x60);
        GameUi_SetQuadVertex(&verts[1], il, ib, base_color, 0x60);
        GameUi_SetQuadVertex(&verts[2], right, bottom, base_color, 0x18);
        GameUi_SetQuadVertex(&verts[3], ir, ib, base_color, 0x30);
        GameUi_SetQuadVertex(&verts[4], right, top, base_color, 0x40);
        GameUi_SetQuadVertex(&verts[5], ir, it, base_color, 0x40);
        Actor_SubmitScreenQuadStrip(verts, 6, MENU_PRIM_TRISTRIP, 0, 0, 0);
    }

    GameUi_SetQuadVertex(&verts[0], ir, ib, base_color, 0x60);
    GameUi_SetQuadVertex(&verts[1], il, ib, base_color, 0x80);
    GameUi_SetQuadVertex(&verts[2], il, it, base_color, 0xA0);
    GameUi_SetQuadVertex(&verts[3], ir, it, base_color, 0x80);
    Actor_SubmitScreenQuadStrip(verts, 4, MENU_PRIM_TRIFAN, (border == 0) ? 1 : 0, 0, 0);
}

s32 GameMenu_Push(
    const MidgardMenuWindow *template_cfg, s32 *active_flag_out, s32 *result_out)
{
    MidgardMenuWindow *slot;
    M_DIJOYSTATE *joy = NULL;
    s32 i;

    if (g_menu_depth >= MENU_MAX_DEPTH) {
        return 0;
    }

    slot = &g_menu_stack[g_menu_depth];
    memset(slot, 0, sizeof(*slot));
    memcpy(slot, template_cfg, 0x30U);
    slot->selected_index = 0;
    slot->active_flag_out = active_flag_out;
    slot->result_out = result_out;

    Input_GetJoystickStatePtr(g_input_state.active_joystick, &joy);
    slot->joy_btn_mask = 0U;
    if (joy != NULL) {
        for (i = 0; i < 32; i++) {
            if (joy->buttons[i] != 0) {
                slot->joy_btn_mask |= (1U << ((u32)i & 31U));
            }
        }
    }

    slot->confirm_hold = (u32)(((g_input_state.key_state[M_DIK_Z] & 0x80U) != 0U) ||
                               ((g_input_state.key_state[M_DIK_RETURN] & 0x80U) != 0U) ||
                               ((g_input_state.key_state[M_DIK_NUMPADENTER] & 0x80U) != 0U));
    slot->cancel_hold = (u32)(((g_input_state.key_state[M_DIK_X] & 0x80U) != 0U) ||
                              ((g_input_state.key_state[M_DIK_ESCAPE] & 0x80U) != 0U));

    if (result_out != NULL) {
        slot->hidden = 0;
        *result_out = 0;
    }
    if (active_flag_out != NULL) {
        *active_flag_out = 1;
    }
    if (slot->event_cb != NULL && slot->event_cb(slot, 0) != 0) {
        return 0;
    }

    g_menu_depth++;
    return 1;
}

void GameMenu_UpdateAndDrawAll(f32 delta_time)
{
    s32 i;

    if (g_menu_depth > 0) {
        GameMenu_UpdateTop(&g_menu_stack[g_menu_depth - 1], delta_time);
    }
    for (i = 0; i < g_menu_depth; i++) {
        GameMenu_DrawBox(&g_menu_stack[i], delta_time);
    }
}

void GameMenu_UpdateTop(MidgardMenuWindow *menu, f32 delta_time)
{
    M_DIJOYSTATE *joy = NULL;
    u32 joy_mask = 0U;
    u32 released_mask;
    u32 confirm_now;
    u32 cancel_now;
    s32 dx;
    s32 dy;
    s32 vis_rows;
    s32 i;

    vis_rows = (menu->item_count < menu->visible_rows)
               ? menu->item_count : menu->visible_rows;
    if (menu->hidden != 0) {
        return;
    }

    menu->highlight_pulse_deg += delta_time;
    menu->text_fade_timer += delta_time;

    Input_GetJoystickStatePtr(g_input_state.active_joystick, &joy);
    if (joy != NULL) {
        for (i = 0; i < 32; i++) {
            if (joy->buttons[i] != 0) {
                joy_mask |= (1U << ((u32)i & 31U));
            }
        }
    }
    released_mask = (menu->joy_btn_mask ^ joy_mask) & menu->joy_btn_mask;
    menu->joy_btn_mask = joy_mask;

    confirm_now = (u32)(((menu->style != 0 && (g_input_state.key_state[M_DIK_Z] & 0x80U) != 0U) ? 1 : 0) |
                        (((g_input_state.key_state[M_DIK_RETURN] & 0x80U) != 0U) ? 1 : 0) |
                        (((g_input_state.key_state[M_DIK_NUMPADENTER] & 0x80U) != 0U) ? 1 : 0));
    cancel_now = (u32)(((menu->style != 0 && (g_input_state.key_state[M_DIK_X] & 0x80U) != 0U) ? 1 : 0) |
                       (((g_input_state.key_state[M_DIK_ESCAPE] & 0x80U) != 0U) ? 1 : 0));

    if ((released_mask & g_joy_button_masks[2]) != 0U ||
        (menu->cancel_hold != cancel_now && cancel_now == 0U)) {
        menu->cancel_hold = cancel_now;
        if (menu->event_cb == NULL || menu->event_cb(menu, MENU_EVT_CANCEL) == 0) {
            if (menu->active_flag_out != NULL) {
                *menu->active_flag_out = 0;
            }
            if (menu->result_out != NULL) {
                *menu->result_out = -1;
            }
            g_menu_depth--;
            if (menu->event_cb != NULL) {
                menu->event_cb(menu, MENU_EVT_CLOSE);
            }
        }
        return;
    }
    menu->cancel_hold = cancel_now;

    if ((released_mask & g_joy_button_masks[1]) != 0U ||
        (menu->confirm_hold != confirm_now && confirm_now == 0U)) {
        menu->confirm_hold = confirm_now;
        menu->text_fade_timer = 0.0f;
        if (menu->event_cb == NULL || menu->event_cb(menu, MENU_EVT_CONFIRM) == 0) {
            if (menu->active_flag_out != NULL) {
                *menu->active_flag_out = 0;
            }
            if (menu->result_out != NULL) {
                *menu->result_out = menu->selected_index;
            }
            g_menu_depth--;
            if (menu->event_cb != NULL) {
                menu->event_cb(menu, MENU_EVT_CLOSE);
            }
        }
        return;
    }
    menu->confirm_hold = confirm_now;

    dx = 0;
    dy = 0;
    if (joy != NULL) {
        if (joy->x < -MENU_JOY_DEADZONE) {
            dx = -1;
        } else if (joy->x > MENU_JOY_DEADZONE) {
            dx = 1;
        }
        if (joy->y < -MENU_JOY_DEADZONE) {
            dy = -1;
        } else if (joy->y > MENU_JOY_DEADZONE) {
            dy = 1;
        }
        if (dy != 0) {
            dx = 0;
        }
    }
    if ((g_input_state.key_state[M_DIK_DOWN] & 0x80U) != 0U) {
        dy = 1;
    }
    if ((g_input_state.key_state[M_DIK_UP] & 0x80U) != 0U) {
        dy = -1;
    }
    if (dy == 0) {
        if ((g_input_state.key_state[M_DIK_RIGHT] & 0x80U) != 0U) {
            dx = 1;
        }
        if ((g_input_state.key_state[M_DIK_LEFT] & 0x80U) != 0U) {
            dx = -1;
        }
    }

    if ((dy == 0 || menu->prev_left_hold != dy) && (dx == 0 || menu->prev_right_hold != dx)) {
        menu->highlight_pulse_deg = 0.0f;
        menu->repeat_started = 0;
        menu->prev_right_hold = dx;
        menu->prev_left_hold = dy;
    } else {
        f32 threshold = (menu->repeat_started != 0) ? 5.0f : 40.0f;
        if (menu->highlight_pulse_deg >= threshold) {
            menu->highlight_pulse_deg -= threshold;
            menu->repeat_started = 1;
        } else {
            dx = 0;
            dy = 0;
        }
    }

    if (dx != 0 || dy != 0) {
        s32 handled = 0;
        if (menu->event_cb != NULL && dy > 0) {
            handled = menu->event_cb(menu, MENU_EVT_UP);
        }
        if (menu->event_cb != NULL && dy < 0) {
            handled |= menu->event_cb(menu, MENU_EVT_DOWN);
        }
        if (menu->event_cb != NULL && dx > 0) {
            handled |= menu->event_cb(menu, MENU_EVT_LEFT);
        }
        if (menu->event_cb != NULL && dx < 0) {
            handled |= menu->event_cb(menu, MENU_EVT_RIGHT);
        }
        if (handled == 0) {
            s32 max_idx = menu->item_count - 1;
            s32 step_y = menu->selected_index + dy;
            s32 page_step = (vis_rows > 1) ? (vis_rows - 1) : 1;
            s32 step_x;

            if (step_y < 0) {
                step_y = 0;
            } else if (step_y > max_idx) {
                step_y = max_idx;
            }
            menu->selected_index = step_y;

            step_x = menu->selected_index + dx * page_step;
            if (step_x < 0) {
                step_x = 0;
            } else if (step_x > max_idx) {
                step_x = max_idx;
            }
            menu->selected_index = step_x;
        }

        while (menu->selected_index < menu->scroll_offset) {
            menu->scroll_offset--;
        }
        {
            s32 page_cap = (menu->item_count < vis_rows) ? menu->item_count : vis_rows;
            while (menu->selected_index - menu->scroll_offset >= page_cap) {
                menu->scroll_offset++;
            }
        }
        menu->text_fade_timer = 0.0f;
        if (menu->result_out != NULL) {
            *menu->result_out = menu->selected_index;
        }
        if (menu->event_cb != NULL) {
            menu->event_cb(menu, MENU_EVT_SELECTION_CHANGED);
        }
    }
}

void GameMenu_DrawBox(MidgardMenuWindow *menu, f32 delta_time)
{
    s32 vis_rows = (menu->item_count < menu->visible_rows)
                   ? menu->item_count : menu->visible_rows;
    s32 pad = 0;
    M_RECT box_rect;
    M_RECT row_rect;
    f32 pulse_s;
    u32 hl_color;
    M_HFONT font_en;
    M_HFONT font_mincho;
    M_HFONT font_gothic;
    M_HDC hdc = NULL;
    s32 i;

    if (menu->render_cb != NULL && menu->render_cb(menu, delta_time) != 0) {
        return;
    }

    if (menu->style < 2) {
        pad = g_render_ctx.screen_height / 120;
    }
    SetRect(&box_rect, 0, 0, menu->width, menu->row_height * vis_rows);
    box_rect.right += pad * 2;
    box_rect.bottom += pad * 2;
    OffsetRect(&box_rect, menu->x, menu->y);

    g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);
    GameUi_DrawShadedPanelRect(
        box_rect.left, box_rect.top, box_rect.right, box_rect.bottom,
        pad, menu->highlight_color);

    SetRect(&row_rect, 0, 0, menu->width, menu->row_height);
    OffsetRect(
        &row_rect, menu->x + pad,
        menu->y + pad + (menu->selected_index - menu->scroll_offset) * menu->row_height);

    pulse_s = (f32)sin((double)menu->text_fade_timer * (double)M_D3DRM_PI_F / 180.0);
    if (g_render_ctx.no_alpha == 0) {
        hl_color = ((u32)(s32)(pulse_s * 128.0f + 127.0f) << 24) | M_COLOR_UI_WHITE;
    } else {
        hl_color = Actor_BlendColorChannels(
            0U, M_COLOR_UI_ROW_HL_GRAY, (f32)fabs((double)pulse_s));
    }
    GameUi_DrawShadedPanelRect(
        row_rect.left, row_rect.top, row_rect.right, row_rect.bottom, 0, hl_color);
    g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);

    font_en = Gdi_CreateFontSized(&g_logfont_times, menu->row_height);
    font_mincho = Gdi_CreateFontSized(&g_logfont_mincho, menu->row_height);
    font_gothic = Gdi_CreateFontSized(&g_logfont_gothic, menu->row_height / 3);
    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SetBkMode(hdc, M_TRANSPARENT);

    for (i = 0; i < vis_rows; i++) {
        const char *raw_label = menu->labels[menu->scroll_offset + i];
        const char *draw_label = raw_label;
        const char *first_non_space = raw_label;
        M_HGDIOBJ active_font;
        M_TEXTMETRIC_SIZE sz;

        while (*first_non_space == ' ') {
            first_non_space = CharNextA(first_non_space);
        }
        active_font = ((CharNextA(first_non_space) - first_non_space) < 2)
                      ? font_en : font_mincho;
        SelectObject(hdc, active_font);
        SetTextColor(
            hdc, GameUi_ComputeRowTextColor(
                menu->highlight_color,
                (menu->scroll_offset + i) == menu->selected_index));

        SetRect(&row_rect, 0, 0, menu->width, menu->row_height);
        OffsetRect(&row_rect, menu->x + pad, menu->y + pad + i * menu->row_height);

        if (*draw_label == '#') {
            draw_label++;
            GetTextExtentPoint32A(hdc, draw_label, lstrlenA(draw_label), &sz);
            ExtTextOutA(
                hdc,
                row_rect.left + ((row_rect.right - row_rect.left) - sz.cx) / 2,
                menu->y + pad + i * menu->row_height,
                M_ETO_CLIPPED, &row_rect, draw_label, (M_UINT)lstrlenA(draw_label), NULL);
        } else {
            ExtTextOutA(
                hdc, menu->x + pad, menu->y + pad + i * menu->row_height,
                M_ETO_CLIPPED, &row_rect, draw_label, (M_UINT)lstrlenA(draw_label), NULL);
        }

        SelectObject(hdc, font_gothic);
        if (menu->scroll_offset > 0 && i == 0) {
            const char *up_arrow = "\x81\xA3";
            GetTextExtentPoint32A(hdc, up_arrow, lstrlenA(up_arrow), &sz);
            ExtTextOutA(
                hdc, menu->x + menu->width + pad - sz.cx * 2,
                menu->y + pad + i * menu->row_height + sz.cy / 6,
                0U, NULL, up_arrow, (M_UINT)lstrlenA(up_arrow), NULL);
        }
        if (menu->scroll_offset + vis_rows < menu->item_count && i == vis_rows - 1) {
            const char *dn_arrow = "\x81\xA5";
            GetTextExtentPoint32A(hdc, dn_arrow, lstrlenA(dn_arrow), &sz);
            ExtTextOutA(
                hdc, menu->x + menu->width + pad - sz.cx * 2,
                menu->y + pad + (i + 1) * menu->row_height - sz.cy - sz.cy / 6,
                0U, NULL, dn_arrow, (M_UINT)lstrlenA(dn_arrow), NULL);
        }
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font_gothic);
    DeleteObject(font_mincho);
    DeleteObject(font_en);
}

s32 GameMenu_GetDepth(void)
{
    return g_menu_depth;
}

void GameMenu_CloseAll(void)
{
    s32 i;
    s32 top = g_menu_depth - 1;

    g_menu_depth = 0;
    for (i = top; i >= 0; i--) {
        MidgardMenuWindow *menu = &g_menu_stack[i];
        if (menu->active_flag_out != NULL) {
            *menu->active_flag_out = 0;
        }
        if (menu->result_out != NULL) {
            *menu->result_out = -1;
        }
        if (menu->event_cb != NULL) {
            menu->event_cb(menu, MENU_EVT_CLOSE);
        }
    }
}

void GameMenu_OpenRenderOptions(s32 *active_flag_out)
{
    static const char *option_labels[4] = {
        "Dither", "Filter", "AlphaBlend", "Fog"
    };
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 4;
    cfg.visible_rows = 4;
    cfg.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    cfg.labels = option_labels;
    cfg.render_cb = GameMenu_RenderOptionsDraw;
    cfg.event_cb = GameMenu_RenderOptionsEvent;
    GameMenu_Push(&cfg, active_flag_out, &g_app_state.options_menu_result);
}

s32 GameMenu_RenderOptionsEvent(MidgardMenuWindow *menu, s32 event_code)
{
    s32 enabled;

    if (event_code != MENU_EVT_LEFT && event_code != MENU_EVT_RIGHT) {
        return 0;
    }

    switch (menu->selected_index) {
    case 0:
        enabled = (g_render_ctx.d3drm_device->lpVtbl->GetDither(g_render_ctx.d3drm_device) == 0);
        g_render_ctx.d3drm_device->lpVtbl->SetDither(g_render_ctx.d3drm_device, enabled);
        Config_WriteRegistryDword(
            "Main", "NoDither",
            (u32)(g_render_ctx.d3drm_device->lpVtbl->GetDither(g_render_ctx.d3drm_device) == 0));
        break;
    case 1:
        enabled = (g_render_ctx.d3drm_device->lpVtbl->GetTextureQuality(g_render_ctx.d3drm_device) == 0U);
        g_render_ctx.d3drm_device->lpVtbl->SetTextureQuality(g_render_ctx.d3drm_device, (u32)enabled);
        Config_WriteRegistryDword(
            "Main", "NoFilter",
            (u32)(g_render_ctx.d3drm_device->lpVtbl->GetTextureQuality(g_render_ctx.d3drm_device) == 0U));
        break;
    case 2:
        g_render_ctx.no_alpha = (g_render_ctx.no_alpha == 0) ? 1 : 0;
        Config_WriteRegistryDword("Main", "NoAlpha", (u32)(g_render_ctx.no_alpha == 1));
        break;
    case 3:
        enabled = (g_render_ctx.scene_frame->lpVtbl->GetSceneFogEnable(g_render_ctx.scene_frame) == 0);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(g_render_ctx.scene_frame, enabled);
        Config_WriteRegistryDword(
            "Main", "NoFog",
            (u32)(g_render_ctx.scene_frame->lpVtbl->GetSceneFogEnable(g_render_ctx.scene_frame) == 0));
        break;
    default:
        break;
    }
    return 1;
}

s32 GameMenu_RenderOptionsDraw(MidgardMenuWindow *menu, f32 delta_time)
{
    M_RECT panel_rc;
    s32 row_h = g_render_ctx.screen_height / 20;
    s32 gap = ((g_render_ctx.screen_height / 2) - row_h * menu->item_count) /
              (menu->item_count + 1);
    s32 pad = g_render_ctx.screen_height / 120;
    s32 cur_x;
    s32 cur_y;
    f32 pulse_s;
    u32 hl_color;
    M_HFONT font;
    M_HDC hdc = NULL;
    char state_str[80];
    s32 i;

    (void)delta_time;
    SetRect(&panel_rc, 0, 0, g_render_ctx.screen_width / 2, g_render_ctx.screen_height / 2);
    OffsetRect(&panel_rc, g_render_ctx.screen_width / 4, g_render_ctx.screen_height / 4);

    g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);
    GameUi_DrawShadedPanelRect(
        panel_rc.left, panel_rc.top, panel_rc.right, panel_rc.bottom, pad,
        (g_render_ctx.no_alpha == 0) ? M_COLOR_UI_PANEL_ALPHA : M_COLOR_UI_PANEL_OPAQUE);

    cur_x = panel_rc.left + pad;
    cur_y = panel_rc.top + gap * (menu->selected_index + 1) + row_h * menu->selected_index;
    pulse_s = (f32)sin((double)menu->text_fade_timer * (double)M_D3DRM_PI_F / 180.0);
    if (g_render_ctx.no_alpha == 0) {
        hl_color = ((u32)(s32)(pulse_s * 128.0f + 127.0f) << 24) | M_COLOR_UI_WHITE;
    } else {
        hl_color = Actor_BlendColorChannels(
            0U, M_COLOR_UI_ROW_HL_GRAY, (f32)fabs((double)pulse_s));
    }
    GameUi_DrawShadedPanelRect(
        cur_x, cur_y, panel_rc.right - pad, cur_y + row_h, 0, hl_color);
    g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);

    font = Gdi_CreateFontSized(&g_logfont_times, row_h);
    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SelectObject(hdc, font);
    SetBkMode(hdc, M_TRANSPARENT);

    for (i = 0; i < menu->item_count; i++) {
        const char *label = menu->labels[i];
        cur_x = panel_rc.left + row_h;
        cur_y = panel_rc.top + gap * (i + 1) + row_h * i;
        SetTextColor(
            hdc, GameUi_ComputeRowTextColor(
                menu->highlight_color,
                (menu->scroll_offset + i) == menu->selected_index));
        ExtTextOutA(hdc, cur_x, cur_y, 0U, NULL, label, (M_UINT)lstrlenA(label), NULL);

        state_str[0] = '\0';
        switch (i) {
        case 0:
            lstrcpyA(state_str, g_render_ctx.d3drm_device->lpVtbl->GetDither(g_render_ctx.d3drm_device) != 0 ? "On" : "Off");
            break;
        case 1:
            lstrcpyA(state_str, g_render_ctx.d3drm_device->lpVtbl->GetTextureQuality(g_render_ctx.d3drm_device) != 0U ? "On" : "Off");
            break;
        case 2:
            lstrcpyA(state_str, g_render_ctx.no_alpha == 0 ? "On" : "Off");
            break;
        case 3:
            lstrcpyA(state_str, g_render_ctx.scene_frame->lpVtbl->GetSceneFogEnable(g_render_ctx.scene_frame) != 0 ? "On" : "Off");
            break;
        default:
            break;
        }
        if (state_str[0] != '\0') {
            ExtTextOutA(
                hdc, g_render_ctx.screen_width / 2, cur_y, 0U, NULL,
                state_str, (M_UINT)lstrlenA(state_str), NULL);
        }
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font);
    return 1;
}

void GameMenu_OpenQuitConfirm(s32 *active_flag_out)
{
    static const char *yes_no_labels[2] = {"#NO", "#YES"};
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = g_render_ctx.screen_width / 3;
    cfg.y = g_render_ctx.screen_height / 3;
    cfg.width = g_render_ctx.screen_width / 3;
    cfg.row_height = g_render_ctx.screen_height / 12;
    cfg.item_count = 2;
    cfg.visible_rows = 2;
    cfg.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    cfg.labels = yes_no_labels;
    cfg.event_cb = GameMenu_QuitConfirmEvent;

    if (GameMenu_Push(&cfg, active_flag_out, &g_app_state.quit_confirm_result) != 0) {
        Gfx_BltSurfaceRegion(
            (M_IDirectDrawSurface *)g_render_ctx.work_surface, 0, 0,
            g_render_ctx.back_surface, NULL, 0);
        Hud_ShowToastMessage(0, g_system_status_strs[0] != NULL ? g_system_status_strs[0] : "Current data will be lost. Quit anyway?");
    }
}

s32 GameMenu_QuitConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        if (g_app_state.menu_close_guard != 0) {
            return 1;
        }
        g_app_state.menu_close_guard = 1;
    }
    if (event_code == MENU_EVT_CLOSE && menu->result_out != NULL) {
        if (*menu->result_out == 1) {
            SendMessageA(g_app_state.main_hwnd, M_WM_DESTROY, 0, 0);
        }
        Hud_ShowToastMessage(0, "");
        g_app_state.menu_close_guard = 0;
    }
    return 0;
}

void GameMenu_OpenRestoreMenu(s32 *active_flag_out)
{
    static const char *restore_labels[2] = {"#RESTORE TOWN", "#MAIN MENU"};
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = g_render_ctx.screen_width / 4;
    cfg.y = (g_render_ctx.screen_height * 2) / 3;
    cfg.width = g_render_ctx.screen_width / 2;
    cfg.row_height = g_render_ctx.screen_height / 12;
    cfg.item_count = 2;
    cfg.visible_rows = 2;
    cfg.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    cfg.labels = restore_labels;
    cfg.render_cb = GameMenu_RestoreWaitDraw;
    cfg.event_cb = GameMenu_RestoreMenuEvent;
    GameMenu_Push(&cfg, active_flag_out, &g_app_state.restore_menu_result);
}

s32 GameMenu_RestoreWaitDraw(MidgardMenuWindow *menu, f32 delta_time)
{
    (void)menu;
    (void)delta_time;
    return (timeGetTime() - g_app_state.restore_prompt_start_ms) < 8000U;
}

s32 GameMenu_RestoreMenuEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardVec3f pos;

    if (event_code == 0) {
        g_app_state.restore_prompt_start_ms = timeGetTime();
        return 0;
    }
    if ((timeGetTime() - g_app_state.restore_prompt_start_ms) < 8000U) {
        if (event_code == MENU_EVT_CONFIRM || event_code == MENU_EVT_CANCEL) {
            g_app_state.restore_prompt_start_ms = timeGetTime() - 8000U;
        }
        return 1;
    }
    if (event_code == MENU_EVT_CANCEL) {
        return 1;
    }
    if (event_code == MENU_EVT_CLOSE && menu->result_out != NULL) {
        if (*menu->result_out == 0) {
            D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
            while (pos.y >= 1000.0f) {
                pos.y -= 1000.0f;
            }
            D3drm_SetFramePosition(g_player_actor.root_frame, NULL, pos.x, pos.y, pos.z);
            Ui_DrawShadowedGdiText(0, "Now Loading...", 0, "d2c");
            g_app_state.game_menu_open = 0;
            Dungeon_LoadStage(0);
        } else if (*menu->result_out == 1) {
            Player_ReleaseActorParts(&g_player_actor);
            Dungeon_FreeFloorData();
            Dungeon_ClearStageActors();
            GameMenu_OpenTitleMenu(&g_app_state.title_menu_active);
        }
    }
    return 0;
}

void GameMenu_OpenTitleMenu(s32 *active_flag_out)
{
    static const char *title_labels[3] = {"#NEW GAME", "#LOAD GAME", "#QUIT GAME"};
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = g_render_ctx.screen_width / 4;
    cfg.y = (g_render_ctx.screen_height * 14) / 24;
    cfg.width = g_render_ctx.screen_width / 2;
    cfg.row_height = g_render_ctx.screen_height / 12;
    cfg.item_count = 3;
    cfg.visible_rows = 3;
    cfg.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    cfg.labels = title_labels;
    cfg.render_cb = GameMenu_TitleScreenRender;
    cfg.event_cb = Title_MainMenuEvent;
    g_app_state.game_menu_open = 0;
    GameMenu_Push(&cfg, active_flag_out, &g_app_state.title_menu_result);
}

s32 GameMenu_TitleScreenRender(MidgardMenuWindow *menu, f32 delta_time)
{
    (void)menu;
    (void)delta_time;
    if (g_app_state.title_sprite_flag != 0 && g_app_state.title_sprite_ready == 0) {
        g_app_state.title_menu_sprite = Npc_LoadPortraitSurface(
            &g_app_state.title_sprite_ready, 0, 11);
    }
    if (g_app_state.title_sprite_ready != 0) {
        g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);
        SpellFx_DrawSpriteQuad(NULL, g_app_state.title_menu_sprite, 1, NULL, NULL);
        g_render_ctx.viewport->lpVtbl->Clear(g_render_ctx.viewport);
    }
    return (g_app_state.title_sprite_flag == 0);
}
