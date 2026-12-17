/* Inventory/equipment inspection menu, attribute comparison overlay, and merchant stock generator. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "gameplay/equip_menu.h"
#include "gameplay/item_system.h"
#include "core/game_loop.h"
#include "vfs/pak_loader.h"
#include "combat/combat_core.h"
#include "player/player_magic.h"
#include "actors/actor_ai.h"
#include "ui/gdi_text.h"

#define UI_ARROW_UP   "\x81\xa3"
#define UI_ARROW_DOWN "\x81\xa5"

static void Equip_DrawShadedPanel(s32 left, s32 top, s32 right, s32 bottom, s32 border)
{
    s32 signed_border = (g_render_ctx.no_alpha == 0) ? border : -border;

    GameUi_DrawShadedPanelRect(
        left, top, right, bottom, signed_border,
        (g_render_ctx.no_alpha == 0) ? M_COLOR_UI_PANEL_ALPHA : M_COLOR_UI_PANEL_OPAQUE);
}

static u32 Equip_ComputeCursorHighlightColor(f32 pulse_deg)
{
    f32 s = (f32)sin((double)pulse_deg * (double)M_D3DRM_PI_F / 180.0);

    if (g_render_ctx.no_alpha == 0) {
        return ((u32)(s32)(s * 128.0f + 127.0f) << 24) | M_COLOR_UI_WHITE;
    }
    return Actor_BlendColorChannels(0U, M_COLOR_UI_ROW_HL_GRAY, (f32)fabs((double)s));
}

static M_HFONT Equip_SelectTextFont(const char *text, M_HFONT ascii_font, M_HFONT dbcs_font)
{
    const char *next = CharNextA(text);
    return ((next - text) < 2) ? ascii_font : dbcs_font;
}

static void Equip_SetComparisonTextColor(M_HDC hdc, s32 cur_val, s32 base_val)
{
    if (cur_val > base_val) {
        SetTextColor(hdc, 0x00FFD0A0U);
    } else if (cur_val < base_val) {
        SetTextColor(hdc, 0x002060E0U);
    }
}

static void Equip_AppendSignedStatText(const char *label, s32 value)
{
    s32 len = lstrlenA(g_shop_state.item_trait_text);
    s32 abs_val = (value < 0) ? -value : value;
    s32 sign_ch = (value >= 0) ? '+' : '-';

    wsprintfA(g_shop_state.item_trait_text + len, "%s %c%d, ", label, sign_ch, abs_val);
}

static u32 Equip_ScaleColorDim(u32 argb_color)
{
    u32 r = (argb_color >> 16) & 0xFFU;
    u32 g = (argb_color >> 8) & 0xFFU;
    u32 b = argb_color & 0xFFU;

    if (g_render_ctx.no_alpha == 0) {
        r >>= 1;
        g >>= 1;
        b >>= 1;
    }
    return r | (g << 8) | (b << 16);
}

u32 Equip_RenderInventoryMenu(MidgardMenuWindow *menu, f32 delta_time)
{
    MidgardComputedStats cur_stats;
    s32 active_slot = menu->user_tag;
    s32 border_w = g_render_ctx.screen_width / 320;
    s32 font_h = g_render_ctx.screen_height / 24;
    s32 damage = 0;
    s32 ac = 0;
    M_HFONT font_normal;
    M_HFONT font_dbcs;
    M_HFONT font_arrow;
    M_HFONT font_small;
    M_HDC hdc = NULL;
    M_RECT rc;
    M_TEXTMETRIC_SIZE sz;
    char text_buf[128];
    s32 row;

    (void)delta_time;
    if (menu->hidden != 0) {
        return 1U;
    }

    g_render_ctx.d3d_device->lpVtbl->BeginScene(g_render_ctx.d3d_device);
    Equip_DrawShadedPanel(
        g_render_ctx.screen_width / 2, 0,
        g_render_ctx.screen_width, g_render_ctx.screen_height,
        g_render_ctx.screen_height / 120);

    for (row = 0; g_equip_ui_slots[row].label != NULL; row++) {
        const MidgardEquipUiSlot *ui = &g_equip_ui_slots[row];

        if (active_slot < 0 || row > 7) {
            SetRect(
                &rc,
                (ui->box.left * g_render_ctx.screen_width) / 640,
                (ui->box.top * g_render_ctx.screen_height) / 480,
                (ui->box.right * g_render_ctx.screen_width) / 640,
                (ui->box.bottom * g_render_ctx.screen_height) / 480);
            OffsetRect(&rc, g_render_ctx.screen_width / 2, 0);
            Equip_DrawShadedPanel(rc.left, rc.top, rc.right, rc.bottom, border_w);

            if (active_slot < 0 && row == menu->selected_index) {
                u32 hl_color = Equip_ComputeCursorHighlightColor(menu->highlight_pulse_deg);
                s32 hl_border = (g_render_ctx.no_alpha == 0) ? -border_w : 0;

                GameUi_DrawShadedPanelRect(
                    rc.left, rc.top, rc.right, rc.bottom, hl_border, hl_color);
            }
        }
    }

    if (active_slot >= 0) {
        u32 hl_color;

        SetRect(
            &rc, 0, 0,
            menu->width, menu->row_height * menu->visible_rows + border_w * 2);
        OffsetRect(&rc, menu->x, menu->y);
        Equip_DrawShadedPanel(rc.left, rc.top, rc.right, rc.bottom, border_w);

        SetRect(&rc, 0, 0, menu->width - border_w * 2, menu->row_height);
        OffsetRect(
            &rc,
            menu->x + border_w,
            menu->y + (menu->selected_index - menu->scroll_offset) * menu->row_height + border_w);
        hl_color = Equip_ComputeCursorHighlightColor(menu->highlight_pulse_deg);
        GameUi_DrawShadedPanelRect(rc.left, rc.top, rc.right, rc.bottom, 0, hl_color);
    }

    g_render_ctx.d3d_device->lpVtbl->EndScene(g_render_ctx.d3d_device);

    Item_ComputeEffectiveStats(&g_player_stats, &cur_stats, &damage, &ac);
    font_normal = Gdi_CreateFontSized(&g_logfont_times, font_h);
    font_dbcs = Gdi_CreateFontSized(&g_logfont_gothic, menu->row_height);
    font_arrow = Gdi_CreateFontSized(&g_logfont_gothic, menu->row_height / 3);
    font_small = Gdi_CreateFontSized(&g_logfont_times, (font_h * 4) / 5);

    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SetBkMode(hdc, M_TRANSPARENT);

    for (row = 0; g_equip_ui_slots[row].label != NULL; row++) {
        const MidgardEquipUiSlot *ui = &g_equip_ui_slots[row];
        s32 lbl_x = (ui->label_x * g_render_ctx.screen_width) / 640 + g_render_ctx.screen_width / 2;
        s32 lbl_y = (ui->label_y * g_render_ctx.screen_height) / 480;
        const char *slot_lbl = ui->label;

        SelectObject(hdc, Equip_SelectTextFont(slot_lbl, font_normal, font_dbcs));
        SetTextColor(hdc, 0U);
        ExtTextOutA(hdc, lbl_x + 1, lbl_y + 1, 0U, NULL, slot_lbl, (M_UINT)lstrlenA(slot_lbl), NULL);
        SetTextColor(hdc, M_COLOR_UI_WHITE);

        if (active_slot >= 0 && row < 8 && active_slot != row) {
            SetTextColor(hdc, Equip_ScaleColorDim(menu->highlight_color));
        }
        ExtTextOutA(hdc, lbl_x, lbl_y, 0U, NULL, slot_lbl, (M_UINT)lstrlenA(slot_lbl), NULL);

        lbl_x = (ui->box.left * g_render_ctx.screen_width) / 640 +
                g_render_ctx.screen_width / 2 + (font_h / 4);
        lbl_y = (ui->box.top * g_render_ctx.screen_height) / 480;
        SetRect(
            &rc,
            (ui->box.left * g_render_ctx.screen_width) / 640,
            (ui->box.top * g_render_ctx.screen_height) / 480,
            (ui->box.right * g_render_ctx.screen_width) / 640,
            (ui->box.bottom * g_render_ctx.screen_height) / 480);
        OffsetRect(&rc, g_render_ctx.screen_width / 2, 0);
        SetTextColor(hdc, M_COLOR_UI_WHITE);
        SelectObject(hdc, font_normal);
        text_buf[0] = '\0';

        if (row <= 7 && active_slot >= 0) {
            continue;
        }

        switch (row) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
            {
                s32 equipped_idx = g_player_stats.equipped_slots[row];
                const MidgardItemSlot *slot_item = &g_inventory_slots[equipped_idx];
                const char *disp_name;

                if (equipped_idx > 0 && row == 6) {
                    M_COLORREF saved_c = GetTextColor(hdc);
                    char lv_buf[16];

                    SetTextColor(hdc, 0x0080FFFFU);
                    wsprintfA(
                        lv_buf, "Lv%d",
                        (g_player_stats.skill_xp[g_player_stats.active_skill_id] / 100) + 1);
                    GetTextExtentPoint32A(hdc, lv_buf, lstrlenA(lv_buf), &sz);
                    ExtTextOutA(
                        hdc, (rc.right - font_h / 2) - sz.cx, lbl_y, 4U, &rc,
                        lv_buf, (M_UINT)lstrlenA(lv_buf), NULL);
                    SetTextColor(hdc, saved_c);
                }

                disp_name = (row == 6)
                    ? g_skill_names[g_player_stats.active_skill_id]
                    : Item_GetDisplayLabel(slot_item);
                lstrcpyA(text_buf, disp_name);
                if (text_buf[0] == '\0') {
                    SetTextColor(
                        hdc,
                        ((menu->scroll_offset + row) == menu->selected_index)
                            ? 0x0080C0FFU : 0x00004080U);
                    lstrcpyA(text_buf, "----------------");
                }
                if (row == 1 &&
                    (g_inventory_slots[g_player_stats.equipped_slots[0]].flags &
                     MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U) {
                    SelectObject(hdc, font_normal);
                    lstrcpyA(text_buf, "Can't use");
                    SetTextColor(hdc, 0x000000C0U);
                }
            }
            break;
        case 8:
            lstrcpyA(text_buf, g_player_stats.name);
            break;
        case 9:
            lstrcpyA(text_buf, g_player_stats.profession_title);
            break;
        case 10:
            wsprintfA(text_buf, "#%d / %d", g_player_stats.exp, Combat_GetPlayerMaxHp());
            break;
        case 11:
            SetTextColor(hdc, (g_player_stats.gender != 0) ? 0x00FFF080U : 0x00E8C0FFU);
            lstrcpyA(text_buf, (g_player_stats.gender != 0) ? "#MALE" : "#FEMALE");
            break;
        case 12:
            wsprintfA(text_buf, "#%d", g_player_stats.level);
            break;
        case 13:
            wsprintfA(text_buf, "#%d", g_player_stats.gold);
            break;
        case 14:
            wsprintfA(text_buf, "#%d", cur_stats.hp);
            break;
        case 15:
            Equip_SetComparisonTextColor(hdc, cur_stats.max_hp, g_shop_state.baseline_stats.max_hp);
            wsprintfA(text_buf, "#%d", cur_stats.max_hp);
            break;
        case 16:
            wsprintfA(text_buf, "#%d", (s32)cur_stats.mp);
            break;
        case 17:
            Equip_SetComparisonTextColor(
                hdc, (s32)cur_stats.max_mp, (s32)g_shop_state.baseline_stats.max_mp);
            wsprintfA(text_buf, "#%d", (s32)cur_stats.max_mp);
            break;
        case 18:
            Equip_SetComparisonTextColor(hdc, damage, g_shop_state.baseline_damage);
            wsprintfA(text_buf, "#%d", damage);
            break;
        case 19:
            Equip_SetComparisonTextColor(hdc, ac, g_shop_state.baseline_ac);
            wsprintfA(text_buf, "#%d", ac);
            break;
        case 20:
            Equip_SetComparisonTextColor(hdc, cur_stats.str, g_shop_state.baseline_stats.str);
            wsprintfA(text_buf, "#%d", cur_stats.str);
            break;
        case 21:
            Equip_SetComparisonTextColor(hdc, cur_stats.intl, g_shop_state.baseline_stats.intl);
            wsprintfA(text_buf, "#%d", cur_stats.intl);
            break;
        case 22:
            Equip_SetComparisonTextColor(hdc, cur_stats.agi, g_shop_state.baseline_stats.agi);
            wsprintfA(text_buf, "#%d", cur_stats.agi);
            break;
        case 23:
            Equip_SetComparisonTextColor(hdc, cur_stats.res, g_shop_state.baseline_stats.res);
            wsprintfA(text_buf, "#%d", cur_stats.res);
            break;
        case 24:
            lstrcpyA(text_buf, g_shop_state.item_trait_text);
            break;
        default:
            break;
        }

        SelectObject(hdc, Equip_SelectTextFont(text_buf, font_normal, font_dbcs));
        if (text_buf[0] == '#') {
            char centered[128];
            lstrcpyA(centered, text_buf + 1);
            lstrcpyA(text_buf, centered);
            SelectObject(hdc, Equip_SelectTextFont(text_buf, font_normal, font_dbcs));
            GetTextExtentPoint32A(hdc, text_buf, lstrlenA(text_buf), &sz);
            lbl_x = rc.left + ((rc.right - rc.left) - sz.cx) / 2;
        }
        if (row == 24) {
            SelectObject(hdc, font_small);
            lbl_y += font_h / 10;
        }
        ExtTextOutA(hdc, lbl_x, lbl_y, 4U, &rc, text_buf, (M_UINT)lstrlenA(text_buf), NULL);

        if (row == 24 && lstrlenA(g_shop_state.item_class_text) > 0) {
            s32 class_len = lstrlenA(g_shop_state.item_class_text);
            SetTextColor(hdc, 0x00FFFF40U);
            GetTextExtentPoint32A(hdc, g_shop_state.item_class_text, class_len, &sz);
            lbl_x = (rc.right - sz.cx) - (font_h / 4);
            ExtTextOutA(
                hdc, lbl_x, lbl_y, 4U, &rc,
                g_shop_state.item_class_text, (M_UINT)class_len, NULL);
        }
    }

    if (active_slot >= 0) {
        s32 *candidates = menu->list_data;
        s32 visible = (menu->item_count < menu->visible_rows) ? menu->item_count : menu->visible_rows;

        for (row = 0; row < visible; row++) {
            s32 abs_idx = menu->scroll_offset + row;
            s32 cand_id = candidates[abs_idx];
            s32 is_sel = (abs_idx == menu->selected_index);
            MidgardItemSlot *cand_item = &g_inventory_slots[cand_id];
            const char *cand_label = (active_slot == 6)
                ? g_skill_names[cand_id]
                : Item_GetDisplayLabel(cand_item);
            M_COLORREF row_color = is_sel ? 0x00FFE0A0U : 0x00FF8040U;

            SelectObject(hdc, font_normal);
            SetRect(&rc, 0, 0, menu->width, menu->row_height);
            OffsetRect(
                &rc,
                menu->x + (font_h / 4),
                menu->y + row * menu->row_height + border_w);

            if (active_slot == 6 && cand_id > 0) {
                char lv_buf[16];
                SetTextColor(hdc, is_sel ? 0x0080FFFFU : 0x004040C0U);
                wsprintfA(lv_buf, "Lv%d", (g_player_stats.skill_xp[cand_id] / 100) + 1);
                GetTextExtentPoint32A(hdc, lv_buf, lstrlenA(lv_buf), &sz);
                ExtTextOutA(
                    hdc, (rc.right - font_h) - sz.cx, rc.top, 4U, &rc,
                    lv_buf, (M_UINT)lstrlenA(lv_buf), NULL);
            }

            SetTextColor(hdc, row_color);
            if (active_slot != 6 &&
                Item_CanEquipItem(0U, &g_shop_state.baseline_stats, cand_item) == 0U) {
                SetTextColor(hdc, is_sel ? 0x008080C0U : 0x00000080U);
            }
            if (cand_label[0] == '\0') {
                cand_label = "Remove";
                SetTextColor(hdc, is_sel ? 0x0080C0FFU : 0x00004080U);
            }

            SelectObject(hdc, Equip_SelectTextFont(cand_label, font_normal, font_dbcs));
            ExtTextOutA(hdc, rc.left, rc.top, 4U, &rc, cand_label, (M_UINT)lstrlenA(cand_label), NULL);

            SelectObject(hdc, font_arrow);
            SetTextColor(hdc, row_color);
            if (menu->scroll_offset > 0 && row == 0) {
                GetTextExtentPoint32A(hdc, UI_ARROW_UP, lstrlenA(UI_ARROW_UP), &sz);
                ExtTextOutA(
                    hdc, menu->x + menu->width - sz.cx * 2,
                    menu->y + row * menu->row_height + border_w + sz.cy / 6,
                    0U, NULL, UI_ARROW_UP, (M_UINT)lstrlenA(UI_ARROW_UP), NULL);
            }
            if (menu->scroll_offset + menu->visible_rows < menu->item_count &&
                row == menu->visible_rows - 1) {
                GetTextExtentPoint32A(hdc, UI_ARROW_DOWN, lstrlenA(UI_ARROW_DOWN), &sz);
                ExtTextOutA(
                    hdc, menu->x + menu->width - sz.cx * 2,
                    ((menu->y + (row + 1) * menu->row_height + border_w) - sz.cy) - sz.cy / 6,
                    0U, NULL, UI_ARROW_DOWN, (M_UINT)lstrlenA(UI_ARROW_DOWN), NULL);
            }
        }
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font_normal);
    DeleteObject(font_dbcs);
    DeleteObject(font_arrow);
    DeleteObject(font_small);
    return 1U;
}

u32 Equip_HandleMainMenuEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (menu->hidden != 0) {
        return 1U;
    }

    if (event_code == 0) {
        Item_ComputeEffectiveStats(
            &g_player_stats, &g_shop_state.baseline_stats,
            &g_shop_state.baseline_damage, &g_shop_state.baseline_ac);
        g_shop_state.orig_weapon_slot = g_player_stats.equipped_slots[0];
        g_shop_state.orig_shield_slot = g_player_stats.equipped_slots[1];
        g_shop_state.orig_skill_id = g_player_stats.active_skill_id;
    }

    if (event_code == 8 || event_code == 0) {
        g_shop_state.item_class_text[0] = '\0';
        g_shop_state.item_trait_text[0] = '\0';
        if (menu->selected_index != 6) {
            Equip_BuildItemTraitText(&g_inventory_slots[g_player_stats.equipped_slots[menu->selected_index]]);
        }
        return 0U;
    }

    if (event_code == 3) {
        if (g_shop_state.orig_skill_id != g_player_stats.active_skill_id) {
            g_player_actor.active_buff_flag = 0;
        }
        if (g_player_actor.armor_model_state != 2) {
            if (g_shop_state.orig_shield_slot != g_player_stats.equipped_slots[1]) {
                Item_AttachEquipmentVisual(
                    &g_player_actor, &g_inventory_slots[g_player_stats.equipped_slots[1]], 1);
            }
            if (g_shop_state.orig_weapon_slot != g_player_stats.equipped_slots[0]) {
                Item_AttachEquipmentVisual(
                    &g_player_actor, &g_inventory_slots[g_player_stats.equipped_slots[0]], 0);
                if (g_player_actor.armor_model_state != Item_HasWeaponEquipped()) {
                    Ui_DrawShadowedGdiText(0U, "", 0, "Now Loading...");
                    Player_ReloadBodyModel(0);
                    Ui_DrawShadowedGdiText(0U, "", 0, "Now Loading...");
                }
            }
        }
        return 0U;
    }

    if (event_code == 1 && menu->result_out != NULL) {
        MidgardMenuWindow slot_menu;
        s32 slot_type = *menu->result_out;
        s32 count = 0;
        s32 i;
        s32 j;

        if (slot_type == 1 &&
            (g_inventory_slots[g_player_stats.equipped_slots[0]].flags &
             MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U) {
            return 1U;
        }

        if (slot_type == 6) {
            for (i = 0; i < MIDGARD_SKILL_COUNT; i++) {
                if (i == 0 || g_player_stats.skill_xp[i] != 0) {
                    g_shop_state.equip_candidates[count++] = i;
                }
            }
        } else {
            for (i = 0; i < MIDGARD_MAX_INVENTORY_SLOTS; i++) {
                if (i == 0 && g_player_stats.equipped_slots[slot_type] != 0) {
                    g_shop_state.equip_candidates[count++] = 0;
                } else if ((g_inventory_slots[i].flags & (1U << (u32)(menu->selected_index & 0x1F))) != 0U) {
                    s32 conflict = 0;
                    for (j = 0; j < MIDGARD_EQUIP_SLOT_COUNT; j++) {
                        if (j != 6 && j != menu->selected_index &&
                            g_player_stats.equipped_slots[j] == i) {
                            conflict = 1;
                            break;
                        }
                    }
                    if (conflict == 0) {
                        g_shop_state.equip_candidates[count++] = i;
                    }
                }
            }
            if (count == 0) {
                return 1U;
            }
            for (i = 0; i < count - 1; i++) {
                for (j = i; j < count; j++) {
                    if (g_inventory_slots[g_shop_state.equip_candidates[j]].price <
                        g_inventory_slots[g_shop_state.equip_candidates[i]].price) {
                        s32 tmp = g_shop_state.equip_candidates[i];
                        g_shop_state.equip_candidates[i] = g_shop_state.equip_candidates[j];
                        g_shop_state.equip_candidates[j] = tmp;
                    }
                }
            }
        }

        memset(&slot_menu, 0, sizeof(slot_menu));
        slot_menu.style = 1;
        slot_menu.x = (g_render_ctx.screen_width * 408) / 640;
        slot_menu.y = (g_render_ctx.screen_height * 216) / 480;
        slot_menu.width = (g_render_ctx.screen_width * 216) / 640;
        slot_menu.row_height = (g_render_ctx.screen_height * 24) / 480;
        slot_menu.item_count = count;
        slot_menu.visible_rows = 9;
        slot_menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        slot_menu.list_data = g_shop_state.equip_candidates;
        slot_menu.render_cb = (s32 (*)(MidgardMenuWindow *, f32))Equip_RenderInventoryMenu;
        slot_menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Equip_HandleSlotSelectEvent;
        slot_menu.user_tag = slot_type;
        GameMenu_Push(&slot_menu, &menu->hidden, &g_shop_state.menu_results[13]);
        return 1U;
    }

    return 0U;
}

void Equip_BuildItemTraitText(const MidgardItemSlot *item)
{
    static const char *req_fmts[4] = {
        "need %d Str, ", "need %d Int, ", "need %d Agr, ", "need %d Res, "
    };
    static const char class_chars[6] = "FMPTO";
    s32 prof;
    s32 len;

    g_shop_state.item_trait_text[0] = '\0';
    memset(g_shop_state.item_class_text, 0, 6);

    if (item->name[0] == '\0' || (item->flags & MIDGARD_ITEM_FLAG_SPECIAL_DROP) != 0U) {
        return;
    }
    if ((item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) == 0U) {
        lstrcpyA(g_shop_state.item_trait_text, "Not Identify");
        return;
    }

    if (item->hp_effect != 0) {
        lstrcatA(
            g_shop_state.item_trait_text,
            ((item->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) != 0U) ? "Recover Life, " : "Steal Life, ");
    }
    if (item->hp_bonus != 0) {
        Equip_AppendSignedStatText("Life", item->hp_bonus);
    }
    if (item->mp_effect != 0.0f) {
        lstrcatA(
            g_shop_state.item_trait_text,
            ((item->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) != 0U) ? "Recover Magic, " : "Steal Magic, ");
    }
    if (item->mp_bonus != 0.0f) {
        Equip_AppendSignedStatText("Magic", (s32)item->mp_bonus);
    }
    if ((item->damage_ac & 0xFFFFU) != 0U) {
        Equip_AppendSignedStatText("Damage", (s32)(item->damage_ac & 0xFFFFU));
    }
    if (((s32)item->damage_ac >> 16) != 0) {
        Equip_AppendSignedStatText("AC", (s32)item->damage_ac >> 16);
    }
    if (item->str_bonus != 0) {
        Equip_AppendSignedStatText("Str", item->str_bonus);
    }
    if (item->int_bonus != 0) {
        Equip_AppendSignedStatText("Int", item->int_bonus);
    }
    if (item->agi_bonus != 0) {
        Equip_AppendSignedStatText("Agr", item->agi_bonus);
    }
    if (item->res_bonus != 0) {
        Equip_AppendSignedStatText("Res", item->res_bonus);
    }

    if ((item->req_packed >> 16) != 0U) {
        u32 stat_idx = item->req_packed & 0xFFFFU;
        if (stat_idx < 4U) {
            len = lstrlenA(g_shop_state.item_trait_text);
            wsprintfA(
                g_shop_state.item_trait_text + len, req_fmts[stat_idx],
                (s32)(item->req_packed >> 16));
        }
    }

    len = lstrlenA(g_shop_state.item_trait_text);
    if (len >= 2) {
        g_shop_state.item_trait_text[len - 2] = '\0';
    }

    for (prof = 0; prof < 5; prof++) {
        MidgardComputedStats probe_stats;
        memset(&probe_stats, 0, sizeof(probe_stats));
        probe_stats.str = 9999;
        probe_stats.intl = 9999;
        probe_stats.agi = 9999;
        probe_stats.res = 9999;
        probe_stats.profession = prof;
        if (Item_CanEquipItem(0U, &probe_stats, item) != 0U) {
            s32 clen = lstrlenA(g_shop_state.item_class_text);
            g_shop_state.item_class_text[clen] = class_chars[prof];
            g_shop_state.item_class_text[clen + 1] = '\0';
        }
    }
    if (lstrlenA(g_shop_state.item_class_text) == 5) {
        lstrcpyA(g_shop_state.item_class_text, "All");
    }
}

u32 Equip_HandleSlotSelectEvent(MidgardMenuWindow *menu, s32 event_code)
{
    s32 slot_type = menu->user_tag;
    s32 *candidates = menu->list_data;
    s32 selected_cand;

    if (menu->hidden != 0) {
        return 1U;
    }

    if (event_code == 0) {
        memcpy(
            g_shop_state.saved_equipped_slots, g_player_stats.equipped_slots,
            sizeof(g_shop_state.saved_equipped_slots));
        menu->selected_index = 0;
        while (menu->selected_index < menu->item_count &&
               candidates[menu->selected_index] != g_player_stats.equipped_slots[slot_type]) {
            menu->selected_index++;
        }
        if (menu->selected_index == menu->item_count) {
            menu->selected_index = 0;
        }
        while (menu->visible_rows <= menu->selected_index - menu->scroll_offset) {
            menu->scroll_offset++;
        }
    }

    selected_cand = candidates[menu->selected_index];
    if (event_code == 8 || event_code == 0) {
        memcpy(
            g_player_stats.equipped_slots, g_shop_state.saved_equipped_slots,
            sizeof(g_player_stats.equipped_slots));
        if (slot_type == 6 ||
            Item_CanEquipItem(0U, &g_shop_state.baseline_stats, &g_inventory_slots[selected_cand]) != 0U) {
            if (slot_type == 6) {
                g_player_stats.active_skill_id = selected_cand;
            } else {
                g_player_stats.equipped_slots[slot_type] = selected_cand;
                if (slot_type == 0 &&
                    (g_inventory_slots[selected_cand].flags & MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U) {
                    g_player_stats.equipped_slots[1] = 0;
                }
            }
        }
        g_shop_state.item_class_text[0] = '\0';
        if (slot_type == 6) {
            g_shop_state.item_trait_text[0] = '\0';
        } else if (selected_cand == 0) {
            lstrcpyA(g_shop_state.item_trait_text, "Remove currentry equipment.");
        } else {
            Equip_BuildItemTraitText(&g_inventory_slots[selected_cand]);
        }
        return 0U;
    }

    if (event_code == 2) {
        memcpy(
            g_player_stats.equipped_slots, g_shop_state.saved_equipped_slots,
            sizeof(g_player_stats.equipped_slots));
        g_shop_state.item_trait_text[0] = '\0';
        return 0U;
    }

    if (event_code != 1) {
        return 0U;
    }

    if (slot_type == 6 ||
        Item_CanEquipItem(0U, &g_shop_state.baseline_stats, &g_inventory_slots[selected_cand]) != 0U) {
        if (slot_type == 6) {
            g_player_stats.active_skill_id = selected_cand;
        } else {
            g_player_stats.equipped_slots[slot_type] = selected_cand;
        }
        Item_ComputeEffectiveStats(
            &g_player_stats, &g_shop_state.baseline_stats,
            &g_shop_state.baseline_damage, &g_shop_state.baseline_ac);
        g_shop_state.item_trait_text[0] = '\0';
        return 0U;
    }

    return 1U;
}

void Shop_GenerateMerchantStock(s32 player_level)
{
    s32 candidates[30];
    s32 i;
    s32 j;
    s32 slot_idx;
    s32 tier_divisor = 10000 / ((player_level != 0) ? player_level : 1);
    s32 player_lv_div = 10000 / ((g_player_stats.level != 0) ? g_player_stats.level : 1);

    g_shop_state.regular_stock_count = 0;
    for (slot_idx = 0; slot_idx < 30; slot_idx++) {
        s32 count = 0;

        for (i = 0; i < g_item_def_count; i++) {
            const MidgardItemDef *def = &g_shop_state.loaded_item_defs[i];
            f32 net_sum = (f32)def->hp_bonus + def->mp_bonus +
                          (f32)def->str_bonus + (f32)def->int_bonus +
                          (f32)def->agi_bonus + (f32)def->res_bonus;

            if (def->drop_weight != 0 && net_sum >= 0.0f &&
                (def->flags & MIDGARD_ITEM_FLAG_AFFIX) == 0U &&
                (def->flags & MIDGARD_ITEM_FLAG_SPECIAL_DROP) == 0U) {
                u32 chance = (10000U / (u32)def->drop_weight) * 10000U / (u32)tier_divisor;
                if (chance > 10000U) {
                    chance = 10000U;
                }
                if ((u32)Util_NextRandomRange(player_lv_div) <= chance) {
                    s32 duplicate = 0;

                    if (g_shop_state.regular_stock_count > 0 &&
                        (def->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) == 0U) {
                        for (j = 0; j < g_shop_state.regular_stock_count; j++) {
                            if (g_shop_state.regular_stock_ids[j] == i) {
                                duplicate = 1;
                                break;
                            }
                        }
                    }
                    if (duplicate == 0) {
                        if (count == 30) {
                            for (j = 0; j < count - 1; j++) {
                                s32 k;
                                for (k = j + 1; k < count; k++) {
                                    if ((g_shop_state.loaded_item_defs[candidates[j]].flags &
                                         MIDGARD_ITEM_FLAG_CONSUMABLE) == 0U &&
                                        g_shop_state.loaded_item_defs[candidates[j]].price <
                                        g_shop_state.loaded_item_defs[candidates[k]].price) {
                                        s32 tmp = candidates[j];
                                        candidates[j] = candidates[k];
                                        candidates[k] = tmp;
                                    }
                                }
                            }
                            count--;
                        }
                        candidates[count++] = i;
                    }
                }
            }
        }

        if (count > 0) {
            s32 pick = Util_NextRandomRange(count);
            g_shop_state.regular_stock_ids[g_shop_state.regular_stock_count++] = candidates[pick];
        }
    }

    for (i = 0; i < 29; i++) {
        for (j = i; j < 30; j++) {
            if (g_shop_state.regular_stock_ids[j] < g_shop_state.regular_stock_ids[i]) {
                s32 tmp = g_shop_state.regular_stock_ids[i];
                g_shop_state.regular_stock_ids[i] = g_shop_state.regular_stock_ids[j];
                g_shop_state.regular_stock_ids[j] = tmp;
            }
        }
    }

    g_shop_state.special_stock_count = 0;
    for (i = 0; i < 10; i++) {
        MidgardItemSlot *sp = &g_shop_state.special_stock[g_shop_state.special_stock_count];
        if (Item_GenerateDrop(0U, (u32)(player_level / 2 + 1), 1, sp) != 0U &&
            (sp->flags & MIDGARD_ITEM_FLAG_UNIQUE) == 0U) {
            f32 net_sum = (f32)sp->hp_bonus + sp->mp_bonus +
                          (f32)sp->str_bonus + (f32)sp->int_bonus +
                          (f32)sp->agi_bonus + (f32)sp->res_bonus;
            if (net_sum >= 0.0f) {
                sp->flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
                g_shop_state.special_stock_count++;
            }
        }
    }
}
