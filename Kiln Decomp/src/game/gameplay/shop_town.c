/* Village merchant buy/sell/identify shop, item use/drop prompts, class change and dungeon portal menus. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "gameplay/shop_town.h"
#include "gameplay/item_system.h"
#include "gameplay/equip_menu.h"
#include "core/game_loop.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "combat/combat_core.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_mesh.h"
#include "player/player_magic.h"
#include "actors/actor_ai.h"
#include "town/town_scene.h"
#include "ui/gdi_text.h"
#include "ui/hud_panels.h"

#define UI_ARROW_UP   "\x81\xa3"
#define UI_ARROW_DOWN "\x81\xa5"

static const char *g_drop_confirm_labels[2] = { " Cancel", " Drop" };
static const char *g_shop_main_labels[4] = { " Buy", " Sell", " Identify", " Special Sale" };
static const char *g_shop_sell_labels[2] = { " Sell", " Cancel" };
static const char *g_shop_buy_labels[2] = { " Buy", " Cancel" };
static const char *g_shop_identify_labels[2] = { " Identify", " Cancel" };
static const char *g_class_confirm_labels[2] = { " Ok", " Cancel" };
static const char *g_love_potion_labels[2] = { " No", " Yes" };

static s32 Shop_GetSellPrice(const MidgardItemSlot *item)
{
    s32 divisor = ((item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) != 0U) ? 10 : 20;
    s32 price = item->price / divisor;

    if (item->price != 0 && price < 1) {
        return 1;
    }
    return price;
}

static s32 Shop_GetIdentifyPrice(const MidgardItemSlot *item)
{
    s32 price = item->price / 50;
    return (price < 1) ? 1 : price;
}

static void Shop_SortItemPtrsBySellPrice(MidgardItemSlot **items, s32 count)
{
    s32 i;
    s32 j;

    for (i = 0; i < count - 1; i++) {
        for (j = i; j < count; j++) {
            s32 price_i = Shop_GetSellPrice(items[i]);
            s32 price_j = Shop_GetSellPrice(items[j]);

            if (price_i == 0 || price_j < price_i) {
                MidgardItemSlot *tmp = items[i];
                items[i] = items[j];
                items[j] = tmp;
            }
        }
    }
}

static s32 Shop_IsInventoryIndexEquipped(s32 inv_idx)
{
    s32 slot_idx;

    for (slot_idx = 0; slot_idx < MIDGARD_EQUIP_SLOT_COUNT; slot_idx++) {
        if (slot_idx != 6 && g_player_stats.equipped_slots[slot_idx] == inv_idx) {
            return 1;
        }
    }
    return 0;
}

u32 Shop_OpenUseItemSelectMenu(s32 *active_flag_out)
{
    MidgardMenuWindow menu;
    s32 count = 0;
    s32 inv_idx;

    memset(&menu, 0, sizeof(menu));
    menu.style = 1;
    menu.row_height = g_render_ctx.screen_height / 24;
    menu.visible_rows = 12;
    menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    menu.render_cb = (s32 (*)(MidgardMenuWindow *, f32))Shop_RenderMerchantMenu;
    menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_UseItemSelectEvent;
    menu.list_data = g_shop_state.list_ptrs;
    menu.user_tag = 4;

    for (inv_idx = 1; inv_idx < MIDGARD_MAX_INVENTORY_SLOTS; inv_idx++) {
        MidgardItemSlot *slot = &g_inventory_slots[inv_idx];
        if (slot->name[0] != '\0' && (slot->flags & MIDGARD_ITEM_FLAG_USABLE_IN_DUN) != 0U) {
            g_shop_state.list_ptrs[count++] = slot;
        }
    }
    if (count == 0) {
        return 0U;
    }

    menu.item_count = count;
    Shop_SortItemPtrsBySellPrice(g_shop_state.list_ptrs, count);
    Hud_ShowToastMessage(0, g_town_dialogue_strs[5]);
    GameMenu_Push(&menu, active_flag_out, &g_shop_state.menu_results[1]);
    return 1U;
}

u32 Shop_RenderMerchantMenu(MidgardMenuWindow *menu, f32 delta_time)
{
    MidgardItemSlot **item_ptrs = menu->list_data;
    s32 visible = (menu->item_count < menu->visible_rows) ? menu->item_count : menu->visible_rows;
    s32 border = g_render_ctx.screen_height / 120;
    s32 mode = menu->user_tag;
    M_RECT panel_rc;
    M_RECT row_clip;
    M_RECT desc_base;
    s32 list_left;
    s32 list_top;
    s32 desc_top;
    f32 pulse_s;
    u32 hl_color;
    M_HFONT font_main;
    M_HFONT font_arrow;
    M_HFONT font_desc;
    M_HDC hdc = NULL;
    M_TEXTMETRIC_SIZE sz;
    char text_buf[64];
    s32 row;

    (void)delta_time;
    g_render_ctx.d3d_device->lpVtbl->BeginScene(g_render_ctx.d3d_device);

    SetRect(
        &panel_rc, 0, 0,
        (g_render_ctx.screen_width * 360) / 640,
        (g_render_ctx.screen_height * 320) / 480);
    OffsetRect(
        &panel_rc,
        (g_render_ctx.screen_width - panel_rc.right) / 2,
        (g_render_ctx.screen_height - panel_rc.bottom) / 2);
    GameUi_DrawShadedPanelRect(
        panel_rc.left, panel_rc.top, panel_rc.right, panel_rc.bottom,
        border, M_COLOR_UI_PANEL_ALPHA);

    panel_rc.left += menu->row_height;
    panel_rc.right -= menu->row_height;
    panel_rc.top += menu->row_height * 2;
    panel_rc.bottom = panel_rc.top + menu->row_height * menu->visible_rows;
    GameUi_DrawShadedPanelRect(
        panel_rc.left - border / 2, panel_rc.top - border / 2,
        panel_rc.right + border / 2, panel_rc.bottom + border / 2,
        -border / 2, M_COLOR_UI_PANEL_ALPHA);

    panel_rc.bottom = panel_rc.top + menu->row_height;
    CopyRect(&desc_base, &panel_rc);
    OffsetRect(&desc_base, -desc_base.left, -desc_base.top);
    list_left = panel_rc.left;
    list_top = panel_rc.top;
    OffsetRect(&panel_rc, 0, (s32)((f32)menu->row_height * 12.6f));
    desc_top = panel_rc.top;
    GameUi_DrawShadedPanelRect(
        panel_rc.left - border / 2, panel_rc.top - border / 2,
        panel_rc.right + border / 2, panel_rc.bottom + border / 2,
        -border / 2, M_COLOR_UI_PANEL_ALPHA);

    panel_rc.top = list_top;
    panel_rc.bottom = list_top + menu->row_height;
    OffsetRect(&panel_rc, 0, (menu->selected_index - menu->scroll_offset) * menu->row_height);

    pulse_s = (f32)sin((double)menu->highlight_pulse_deg * (double)M_D3DRM_PI_F / 180.0);
    if (g_render_ctx.no_alpha == 0) {
        hl_color = ((u32)(s32)(pulse_s * 128.0f + 127.0f) << 24) | M_COLOR_UI_WHITE;
    } else {
        hl_color = Actor_BlendColorChannels(
            0U, M_COLOR_UI_ROW_HL_GRAY, (f32)fabs((double)pulse_s));
    }
    GameUi_DrawShadedPanelRect(
        panel_rc.left, panel_rc.top, panel_rc.right, panel_rc.bottom, 0, hl_color);
    g_render_ctx.d3d_device->lpVtbl->EndScene(g_render_ctx.d3d_device);

    font_main = Gdi_CreateFontSized(&g_logfont_times, menu->row_height);
    font_arrow = Gdi_CreateFontSized(&g_logfont_gothic, menu->row_height / 3);
    font_desc = Gdi_CreateFontSized(&g_logfont_times, (menu->row_height * 4) / 5);

    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SetBkMode(hdc, M_TRANSPARENT);

    if (mode < 4) {
        const char *gold_hdr = "Your gold";
        s32 gold_y = list_top - (menu->row_height * 3) / 2;

        SelectObject(hdc, font_main);
        SetTextColor(hdc, 0U);
        ExtTextOutA(
            hdc, list_left + 1 + desc_base.right / 2, gold_y + 1,
            0U, NULL, gold_hdr, (M_UINT)lstrlenA(gold_hdr), NULL);
        SetTextColor(hdc, 0x0060FFFFU);
        ExtTextOutA(
            hdc, list_left + desc_base.right / 2, gold_y,
            0U, NULL, gold_hdr, (M_UINT)lstrlenA(gold_hdr), NULL);

        wsprintfA(text_buf, "%d", g_player_stats.gold);
        GetTextExtentPoint32A(hdc, text_buf, lstrlenA(text_buf), &sz);
        SetTextColor(hdc, 0U);
        ExtTextOutA(
            hdc, ((list_left + desc_base.right) - menu->row_height) - sz.cx + 1, gold_y + 1,
            0U, NULL, text_buf, (M_UINT)lstrlenA(text_buf), NULL);
        SetTextColor(hdc, 0x0000E0E0U);
        ExtTextOutA(
            hdc, ((list_left + desc_base.right) - menu->row_height) - sz.cx, gold_y,
            0U, NULL, text_buf, (M_UINT)lstrlenA(text_buf), NULL);
    }

    for (row = 0; row < visible; row++) {
        s32 abs_idx = menu->scroll_offset + row;
        const MidgardItemSlot *item = item_ptrs[abs_idx];
        s32 is_sel = (abs_idx == menu->selected_index);
        s32 row_y = list_top + row * menu->row_height;

        SelectObject(hdc, font_main);
        if (item == NULL) {
            SetTextColor(hdc, is_sel ? 0x006080FFU : 0x000000C0U);
            lstrcpyA(text_buf, "Sold out");
            CopyRect(&row_clip, &desc_base);
            OffsetRect(&row_clip, list_left, row_y);
            ExtTextOutA(
                hdc, list_left + menu->row_height, row_y, 4U, &row_clip,
                text_buf, (M_UINT)lstrlenA(text_buf), NULL);
            lstrcpyA(text_buf, "-------");
            GetTextExtentPoint32A(hdc, text_buf, lstrlenA(text_buf), &sz);
            ExtTextOutA(
                hdc, ((list_left + desc_base.right) - menu->row_height) - sz.cx, row_y,
                0U, NULL, text_buf, (M_UINT)lstrlenA(text_buf), NULL);
        } else {
            s32 price_val = 0;
            const char *disp_name;

            switch (mode) {
            case 0:
            case 3:
                price_val = item->price;
                break;
            case 1:
                price_val = Shop_GetSellPrice(item);
                break;
            case 2:
                price_val = ((item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) == 0U)
                    ? Shop_GetIdentifyPrice(item) : 0;
                break;
            default:
                break;
            }

            disp_name = (mode == 0 || mode == 3)
                ? item->name : Item_GetDisplayLabel(item);
            SetTextColor(hdc, is_sel ? 0x00FFE0A0U : 0x00FF8040U);
            if (mode < 4 && mode != 1 && g_player_stats.gold < price_val) {
                SetTextColor(hdc, is_sel ? 0x006080FFU : 0x000000C0U);
            }

            CopyRect(&row_clip, &desc_base);
            OffsetRect(&row_clip, list_left, row_y);
            ExtTextOutA(
                hdc, list_left + menu->row_height, row_y, 4U, &row_clip,
                disp_name, (M_UINT)lstrlenA(disp_name), NULL);

            if (mode < 4) {
                if (mode == 1 || price_val <= g_player_stats.gold) {
                    SetTextColor(hdc, is_sel ? 0x0080FFFFU : 0x0000E0E0U);
                }
                wsprintfA(text_buf, "%d", price_val);
                if (mode == 2 && (item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) != 0U) {
                    lstrcpyA(text_buf, "-------");
                }
                GetTextExtentPoint32A(hdc, text_buf, lstrlenA(text_buf), &sz);
                ExtTextOutA(
                    hdc, ((list_left + desc_base.right) - menu->row_height) - sz.cx, row_y,
                    0U, NULL, text_buf, (M_UINT)lstrlenA(text_buf), NULL);
            }
        }

        SelectObject(hdc, font_arrow);
        SetTextColor(hdc, is_sel ? 0x00FFE0A0U : 0x00FF8040U);
        if (menu->scroll_offset > 0 && row == 0) {
            GetTextExtentPoint32A(hdc, UI_ARROW_UP, lstrlenA(UI_ARROW_UP), &sz);
            ExtTextOutA(
                hdc, list_left + desc_base.right - sz.cx * 2, row_y + sz.cy / 6,
                0U, NULL, UI_ARROW_UP, (M_UINT)lstrlenA(UI_ARROW_UP), NULL);
        }
        if (menu->scroll_offset + visible < menu->item_count && row == visible - 1) {
            GetTextExtentPoint32A(hdc, UI_ARROW_DOWN, lstrlenA(UI_ARROW_DOWN), &sz);
            ExtTextOutA(
                hdc, list_left + desc_base.right - sz.cx * 2,
                ((list_top + (row + 1) * menu->row_height) - sz.cy) - sz.cy / 6,
                0U, NULL, UI_ARROW_DOWN, (M_UINT)lstrlenA(UI_ARROW_DOWN), NULL);
        }
    }

    if (item_ptrs[menu->selected_index] != NULL) {
        MidgardItemSlot preview;
        s32 text_x = list_left + menu->row_height;
        s32 class_len;

        SelectObject(hdc, font_desc);
        desc_top += menu->row_height / 10;
        memcpy(&preview, item_ptrs[menu->selected_index], sizeof(MidgardItemSlot));
        if (mode == 0 || mode == 3) {
            preview.flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
        }
        Equip_BuildItemTraitText(&preview);

        SetTextColor(hdc, M_COLOR_UI_WHITE);
        SetRect(&row_clip, list_left, desc_top, list_left + desc_base.right, desc_top + desc_base.bottom);
        ExtTextOutA(
            hdc, text_x, desc_top, 0U, &row_clip,
            g_shop_state.item_trait_text, (M_UINT)lstrlenA(g_shop_state.item_trait_text), NULL);

        class_len = lstrlenA(g_shop_state.item_class_text);
        if (class_len > 0) {
            SetTextColor(hdc, 0x00FFFF40U);
            GetTextExtentPoint32A(hdc, g_shop_state.item_class_text, class_len, &sz);
            ExtTextOutA(
                hdc, (row_clip.right - sz.cx) - (sz.cy / 4), desc_top,
                4U, &row_clip, g_shop_state.item_class_text, (M_UINT)class_len, NULL);
        }
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font_arrow);
    DeleteObject(font_main);
    DeleteObject(font_desc);
    return 1U;
}

u32 Shop_UseItemSelectEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **item_ptrs = menu->list_data;

    if (event_code == 3) {
        Hud_ShowToastMessage(0, "");
        if (menu->result_out != NULL && *menu->result_out != -1) {
            Item_ApplyConsumableEffect(item_ptrs[*menu->result_out]);
        }
    }
    return 0U;
}

u32 Shop_OpenDropItemSelectMenu(s32 *active_flag_out)
{
    MidgardMenuWindow menu;
    s32 count = 0;
    s32 inv_idx;

    memset(&menu, 0, sizeof(menu));
    menu.style = 1;
    menu.row_height = g_render_ctx.screen_height / 24;
    menu.visible_rows = 12;
    menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    menu.render_cb = (s32 (*)(MidgardMenuWindow *, f32))Shop_RenderMerchantMenu;
    menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_DropItemSelectEvent;
    menu.list_data = g_shop_state.list_ptrs;
    menu.user_tag = 5;

    if (g_dungeon_state.current_floor == 0) {
        Hud_ShowToastMessage(4, g_town_dialogue_strs[55]);
        return 0U;
    }

    for (inv_idx = 1; inv_idx < MIDGARD_MAX_INVENTORY_SLOTS; inv_idx++) {
        MidgardItemSlot *slot = &g_inventory_slots[inv_idx];
        if (slot->name[0] != '\0' && slot->price > 0 && Shop_IsInventoryIndexEquipped(inv_idx) == 0) {
            g_shop_state.list_ptrs[count++] = slot;
        }
    }
    if (count == 0) {
        return 0U;
    }

    menu.item_count = count;
    Shop_SortItemPtrsBySellPrice(g_shop_state.list_ptrs, count);
    Hud_ShowToastMessage(0, g_town_dialogue_strs[6]);
    GameMenu_Push(&menu, active_flag_out, &g_shop_state.menu_results[2]);
    return 1U;
}

u32 Shop_DropItemSelectEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **item_ptrs = menu->list_data;

    if (event_code == 2) {
        Hud_ShowToastMessage(0, "");
    }
    if (event_code == 1 && menu->result_out != NULL) {
        MidgardMenuWindow confirm;

        memset(&confirm, 0, sizeof(confirm));
        confirm.style = 1;
        confirm.x = g_render_ctx.screen_width / 2;
        confirm.y = g_render_ctx.screen_height / 2;
        confirm.width = g_render_ctx.screen_width / 8;
        confirm.row_height = g_render_ctx.screen_height / 24;
        confirm.item_count = 2;
        confirm.visible_rows = 2;
        confirm.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        confirm.labels = g_drop_confirm_labels;
        confirm.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_DropConfirmEvent;
        confirm.user_data = item_ptrs[*menu->result_out];
        Hud_ShowToastMessage(0, g_town_dialogue_strs[7]);
        GameMenu_Push(&confirm, &menu->hidden, &g_shop_state.menu_results[3]);
        return 1U;
    }
    return 0U;
}

u32 Shop_DropConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot *item = menu->user_data;

    if (event_code == 2) {
        Hud_ShowToastMessage(0, g_town_dialogue_strs[6]);
    }
    if (event_code == 1 && menu->result_out != NULL) {
        if (*menu->result_out == 0) {
            Hud_ShowToastMessage(0, g_town_dialogue_strs[6]);
            return 0U;
        }
        {
            MidgardVec3f pos;
            D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
            DungeonMesh_SpawnGroundDrop(NULL, &pos, item);
            Hud_ShowToastMessage(4, g_town_dialogue_strs[8], Item_GetDisplayLabel(item));
            memset(item, 0, sizeof(MidgardItemSlot));
            GameMenu_CloseAll();
            return 1U;
        }
    }
    return 0U;
}

u32 Town_TryInteractWithMerchantNpc(s32 skip_prompt_flag)
{
    MidgardVec3f delta;
    f32 dist;
    f32 angle_deg;
    s32 turn_dir;
    s32 step_div;

    if ((g_dungeon_state.current_floor != 0 && g_town_state.active_building == 0) ||
        g_town_npc_actor.root_frame == NULL) {
        return 1U;
    }

    D3drm_GetFramePosition(g_town_npc_actor.root_frame, g_player_actor.root_frame, &delta);
    dist = D3DRMVectorModulus(&delta);
    if (dist > 40.0f) {
        return 1U;
    }

    angle_deg = (f32)(atan2((double)delta.x, (double)delta.z) * 180.0 / (double)M_D3DRM_PI_F);
    if (angle_deg > 10.0f || angle_deg < -10.0f) {
        step_div = (angle_deg >= 0.0f) ? 1000 : -1000;
        D3drm_SetFrameRotation(
            g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f,
            (f32)g_app_state.delta_ms / (f32)step_div);
        turn_dir = (angle_deg >= 0.0f) ? 2 : 1;
        g_player_actor.body_anim_flags =
            (g_player_actor.body_anim_flags & 0xFFF0FFFFU) | ((u32)turn_dir << 16);
        return 1U;
    }

    if (skip_prompt_flag == 0 && g_town_state.menu_open == 0) {
        Combat_InitEncounterState(&g_player_actor, 59, 0.0f);
        if (g_town_state.active_building == 1) {
            Town_OpenClassChangePrompt(NULL);
        } else if (g_town_state.active_building == 2) {
            Shop_OpenMerchantMainMenu(NULL);
        } else if (g_town_state.active_building == 3) {
            Town_OpenDungeonEntryPrompt(NULL);
        }
        return 0U;
    }
    return 1U;
}

void Shop_OpenMerchantMainMenu(s32 *active_flag_out)
{
    MidgardMenuWindow menu;

    memset(&menu, 0, sizeof(menu));
    menu.style = 1;
    menu.x = g_render_ctx.screen_width / 20;
    menu.y = g_render_ctx.screen_height / 30;
    menu.width = g_render_ctx.screen_width / 5;
    menu.row_height = g_render_ctx.screen_height / 24;
    menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    menu.labels = g_shop_main_labels;
    menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_HandleBuySellMenu;

    Shop_GenerateMerchantStock(g_player_stats.level * 2);
    menu.item_count = (g_shop_state.special_stock_count > 0) ? 4 : 3;
    menu.visible_rows = menu.item_count;

    GameMenu_Push(&menu, active_flag_out, &g_shop_state.menu_results[4]);
    Hud_ShowToastMessage(0, g_town_dialogue_strs[16]);
}

u32 Shop_HandleBuySellMenu(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardMenuWindow sub;

    memset(&sub, 0, sizeof(sub));
    sub.style = 1;
    sub.row_height = g_render_ctx.screen_height / 24;
    sub.visible_rows = 12;
    sub.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    sub.render_cb = (s32 (*)(MidgardMenuWindow *, f32))Shop_RenderMerchantMenu;
    sub.list_data = g_shop_state.list_ptrs;

    if (event_code == 3) {
        Hud_ShowToastMessage(4, g_town_dialogue_strs[17]);
        g_shop_state.shop_submenu_open = 0;
        g_player_actor.interaction_lock = 0;
        Combat_InitEncounterState(&g_player_actor, 61, 0.0f);
        return 0U;
    }

    if (event_code == 8 && menu->result_out != NULL) {
        switch (*menu->result_out) {
        case 0:
            Hud_ShowToastMessage(0, g_town_dialogue_strs[30]);
            break;
        case 1:
            Hud_ShowToastMessage(0, g_town_dialogue_strs[31]);
            break;
        case 2:
            Hud_ShowToastMessage(0, g_town_dialogue_strs[32]);
            break;
        case 3:
            Hud_ShowToastMessage(0, g_town_dialogue_strs[33]);
            break;
        default:
            break;
        }
        return 0U;
    }

    if (event_code == 2) {
        Hud_ShowToastMessage(0, "");
    }

    if (event_code == 1 && menu->result_out != NULL) {
        s32 choice = *menu->result_out;
        s32 count = 0;
        s32 inv_idx;

        sub.user_tag = choice;
        switch (choice) {
        case 0:
            for (count = 0; count < 30; count++) {
                g_shop_state.list_ptrs[count] =
                    &g_shop_state.loaded_item_defs[g_shop_state.regular_stock_ids[count]];
            }
            sub.item_count = count;
            sub.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_BuyItemListEvent;
            GameMenu_Push(&sub, &menu->hidden, &g_shop_state.menu_results[5]);
            Hud_ShowToastMessage(0, g_town_dialogue_strs[18]);
            break;
        case 1:
            for (inv_idx = 0; inv_idx < MIDGARD_MAX_INVENTORY_SLOTS; inv_idx++) {
                MidgardItemSlot *slot = &g_inventory_slots[inv_idx];
                if (slot->price != 0 && slot->name[0] != '\0' &&
                    Shop_IsInventoryIndexEquipped(inv_idx) == 0) {
                    g_shop_state.list_ptrs[count++] = slot;
                }
            }
            sub.item_count = count;
            Shop_SortItemPtrsBySellPrice(g_shop_state.list_ptrs, count);
            sub.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_SellItemListEvent;
            if (count < 1) {
                Hud_ShowToastMessage(4, g_town_dialogue_strs[21]);
            } else {
                GameMenu_Push(&sub, &menu->hidden, &g_shop_state.menu_results[5]);
                Hud_ShowToastMessage(0, g_town_dialogue_strs[19]);
            }
            break;
        case 2:
            for (inv_idx = 0; inv_idx < MIDGARD_MAX_INVENTORY_SLOTS; inv_idx++) {
                MidgardItemSlot *slot = &g_inventory_slots[inv_idx];
                if (slot->name[0] != '\0' && (slot->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) == 0U) {
                    g_shop_state.list_ptrs[count++] = slot;
                }
            }
            sub.item_count = count;
            sub.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_IdentifyItemListEvent;
            if (count < 1) {
                Hud_ShowToastMessage(4, g_town_dialogue_strs[23]);
            } else {
                GameMenu_Push(&sub, &menu->hidden, &g_shop_state.menu_results[5]);
                Hud_ShowToastMessage(0, g_town_dialogue_strs[22]);
            }
            break;
        case 3:
            for (count = 0; count < g_shop_state.special_stock_count; count++) {
                g_shop_state.list_ptrs[count] = &g_shop_state.special_stock[count];
            }
            sub.item_count = count;
            sub.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_BuyItemListEvent;
            GameMenu_Push(&sub, &menu->hidden, &g_shop_state.menu_results[5]);
            Hud_ShowToastMessage(0, g_town_dialogue_strs[18]);
            break;
        default:
            break;
        }
        return 1U;
    }
    return 0U;
}

u32 Shop_SellItemListEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **item_ptrs = menu->list_data;

    if (event_code == 0) {
        g_shop_state.shop_submenu_open = 1;
    }
    if (event_code == 3) {
        g_shop_state.shop_submenu_open = 0;
    }
    if (event_code == 2) {
        Hud_ShowToastMessage(0, "");
    }
    if (event_code == 1 && menu->result_out != NULL) {
        s32 sel = *menu->result_out;
        MidgardItemSlot *item = item_ptrs[sel];
        MidgardMenuWindow confirm;

        if (item == NULL) {
            return 1U;
        }
        memset(&confirm, 0, sizeof(confirm));
        confirm.style = 1;
        confirm.x = g_render_ctx.screen_width / 2;
        confirm.y = g_render_ctx.screen_height / 2;
        confirm.width = g_render_ctx.screen_width / 8;
        confirm.row_height = g_render_ctx.screen_height / 24;
        confirm.item_count = 2;
        confirm.visible_rows = 2;
        confirm.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        confirm.labels = g_shop_sell_labels;
        confirm.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_SellConfirmEvent;
        confirm.user_data = &item_ptrs[sel];
        GameMenu_Push(&confirm, &menu->hidden, &g_shop_state.menu_results[6]);
        Hud_ShowToastMessage(0, g_town_dialogue_strs[20], Shop_GetSellPrice(item));
        return 1U;
    }
    return 0U;
}

u32 Shop_SellConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **slot_ptr = menu->user_data;

    if (event_code == 2) {
        Hud_ShowToastMessage(0, g_town_dialogue_strs[19]);
    }
    if (event_code == 1 && menu->result_out != NULL) {
        if (*menu->result_out == 0 && *slot_ptr != NULL) {
            g_player_stats.gold += Shop_GetSellPrice(*slot_ptr);
            memset(*slot_ptr, 0, sizeof(MidgardItemSlot));
            *slot_ptr = NULL;
            Hud_ShowToastMessage(4, g_town_dialogue_strs[17]);
        } else {
            Hud_ShowToastMessage(0, g_town_dialogue_strs[19]);
        }
    }
    return 0U;
}

u32 Shop_BuyItemListEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **item_ptrs = menu->list_data;

    if (event_code == 0) {
        g_shop_state.shop_submenu_open = 1;
    }
    if (event_code == 3) {
        g_shop_state.shop_submenu_open = 0;
    }
    if (event_code == 2) {
        Hud_ShowToastMessage(0, "");
    }
    if (event_code == 1 && menu->result_out != NULL) {
        s32 sel = *menu->result_out;
        MidgardItemSlot *item = item_ptrs[sel];
        MidgardMenuWindow confirm;

        if (item == NULL) {
            return 1U;
        }
        if (g_player_stats.gold < item->price) {
            Hud_ShowToastMessage(4, g_town_dialogue_strs[25]);
            return 1U;
        }
        memset(&confirm, 0, sizeof(confirm));
        confirm.style = 1;
        confirm.x = g_render_ctx.screen_width / 2;
        confirm.y = g_render_ctx.screen_height / 2;
        confirm.width = g_render_ctx.screen_width / 8;
        confirm.row_height = g_render_ctx.screen_height / 24;
        confirm.item_count = 2;
        confirm.visible_rows = 2;
        confirm.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        confirm.labels = g_shop_buy_labels;
        confirm.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_BuyConfirmEvent;
        confirm.user_data = &item_ptrs[sel];
        GameMenu_Push(&confirm, &menu->hidden, &g_shop_state.menu_results[7]);
        Hud_ShowToastMessage(0, g_town_dialogue_strs[20], item->price);
        return 1U;
    }
    return 0U;
}

u32 Shop_BuyConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **slot_ptr = menu->user_data;

    if (event_code == 2) {
        Hud_ShowToastMessage(0, g_town_dialogue_strs[18]);
    }
    if (event_code == 1 && menu->result_out != NULL) {
        if (*menu->result_out == 0 && *slot_ptr != NULL) {
            MidgardItemSlot *item = *slot_ptr;
            item->flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
            if (Item_GiveToPlayer(&g_player_stats, item) == 0) {
                Hud_ShowToastMessage(4, "Um... I'm afraid I can't let you take any more.");
            } else {
                g_player_stats.gold -= item->price;
                *slot_ptr = NULL;
                Hud_ShowToastMessage(4, g_town_dialogue_strs[17]);
                Player_SaveProfileDat();
            }
        } else {
            Hud_ShowToastMessage(0, g_town_dialogue_strs[18]);
        }
    }
    return 0U;
}

u32 Shop_IdentifyItemListEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot **item_ptrs = menu->list_data;

    if (event_code == 0) {
        g_shop_state.shop_submenu_open = 1;
    }
    if (event_code == 3) {
        g_shop_state.shop_submenu_open = 0;
    }
    if (event_code == 2) {
        Hud_ShowToastMessage(4, g_town_dialogue_strs[23]);
    }
    if (event_code == 1 && menu->result_out != NULL) {
        MidgardItemSlot *item = item_ptrs[*menu->result_out];
        s32 price;
        MidgardMenuWindow confirm;

        if ((item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) != 0U) {
            return 1U;
        }
        price = Shop_GetIdentifyPrice(item);
        if (g_player_stats.gold < price) {
            Hud_ShowToastMessage(4, g_town_dialogue_strs[25]);
            return 1U;
        }
        memset(&confirm, 0, sizeof(confirm));
        confirm.style = 1;
        confirm.x = g_render_ctx.screen_width / 2;
        confirm.y = g_render_ctx.screen_height / 2;
        confirm.width = g_render_ctx.screen_width / 5;
        confirm.row_height = g_render_ctx.screen_height / 24;
        confirm.item_count = 2;
        confirm.visible_rows = 2;
        confirm.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        confirm.labels = g_shop_identify_labels;
        confirm.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Shop_IdentifyConfirmEvent;
        confirm.user_data = item;
        GameMenu_Push(&confirm, &menu->hidden, &g_shop_state.menu_results[8]);
        Hud_ShowToastMessage(0, g_town_dialogue_strs[20], price);
        return 1U;
    }
    return 0U;
}

u32 Shop_IdentifyConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot *item = menu->user_data;

    if (event_code == 1 && menu->result_out != NULL) {
        s32 price = Shop_GetIdentifyPrice(item);
        if (g_player_stats.gold < price) {
            Hud_ShowToastMessage(4, g_town_dialogue_strs[25]);
            return 1U;
        }
        if (*menu->result_out == 0) {
            g_player_stats.gold -= price;
            item->flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
            Hud_ShowToastMessage(4, g_town_dialogue_strs[24]);
            Player_SaveProfileDat();
        }
    }
    return 0U;
}

void Town_OpenClassChangePrompt(s32 *active_flag_out)
{
    MidgardMenuWindow menu;
    s32 i;

    memset(&menu, 0, sizeof(menu));
    menu.style = 1;
    menu.x = g_render_ctx.screen_width / 30;
    menu.y = g_render_ctx.screen_height / 30;
    menu.width = g_render_ctx.screen_width / 5;
    menu.row_height = g_render_ctx.screen_height / 24;
    menu.item_count = 5;
    menu.visible_rows = 5;
    menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    menu.labels = g_shop_state.prof_menu_ptrs;
    menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Town_ClassChangeSelectEvent;

    for (i = 0; i < 5; i++) {
        wsprintfA(g_shop_state.prof_menu_labels[i], "#%s", g_profession_names[i]);
        g_shop_state.prof_menu_ptrs[i] = g_shop_state.prof_menu_labels[i];
    }
    GameMenu_Push(&menu, active_flag_out, &g_shop_state.menu_results[9]);
    Hud_ShowToastMessage(0, g_town_dialogue_strs[26]);
}

u32 Town_ClassChangeSelectEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        menu->selected_index = g_player_stats.profession;
        if (menu->result_out != NULL) {
            *menu->result_out = g_player_stats.profession;
        }
    }
    if (event_code == 8) {
        Hud_ShowToastMessage(0, g_town_dialogue_strs[35 + menu->selected_index]);
    }
    if (event_code == 2) {
        g_shop_state.shop_submenu_open = 0;
        g_player_actor.interaction_lock = 0;
        Combat_InitEncounterState(&g_player_actor, 61, 0.0f);
    }
    if (event_code == 1 && menu->result_out != NULL && *menu->result_out == g_player_stats.profession) {
        Hud_ShowToastMessage(4, g_town_dialogue_strs[34]);
        return 1U;
    }
    if (event_code == 3) {
        if (menu->result_out == NULL || *menu->result_out == -1) {
            Hud_ShowToastMessage(4, g_town_dialogue_strs[29]);
        } else {
            MidgardMenuWindow confirm;

            memset(&confirm, 0, sizeof(confirm));
            confirm.style = 1;
            confirm.x = g_render_ctx.screen_width / 2;
            confirm.y = g_render_ctx.screen_height / 2;
            confirm.width = g_render_ctx.screen_width / 8;
            confirm.row_height = g_render_ctx.screen_height / 24;
            confirm.item_count = 2;
            confirm.visible_rows = 2;
            confirm.highlight_color = M_COLOR_UI_PANEL_ALPHA;
            confirm.labels = g_class_confirm_labels;
            confirm.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Town_ClassChangeConfirmEvent;
            confirm.user_tag = *menu->result_out;
            Hud_ShowToastMessage(0, g_town_dialogue_strs[40]);
            GameMenu_Push(&confirm, menu->active_flag_out, &g_shop_state.menu_results[10]);
        }
    }
    return 0U;
}

u32 Town_ClassChangeConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    s32 target_prof = menu->user_tag;

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out == 0) {
            s32 inv_idx;

            g_player_stats.profession = target_prof;
            lstrcpyA(g_player_stats.profession_title, g_profession_names[target_prof]);
            for (inv_idx = 0; inv_idx < MIDGARD_MAX_INVENTORY_SLOTS; inv_idx++) {
                if (lstrcmpiA(g_inventory_slots[inv_idx].name, "Love Potion") == 0) {
                    MidgardMenuWindow potion_menu;

                    memset(&potion_menu, 0, sizeof(potion_menu));
                    potion_menu.style = 1;
                    potion_menu.x = g_render_ctx.screen_width / 2;
                    potion_menu.y = g_render_ctx.screen_height / 2;
                    potion_menu.width = g_render_ctx.screen_width / 8;
                    potion_menu.row_height = g_render_ctx.screen_height / 24;
                    potion_menu.item_count = 2;
                    potion_menu.visible_rows = 2;
                    potion_menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
                    potion_menu.labels = g_love_potion_labels;
                    potion_menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Town_LovePotionConfirmEvent;
                    potion_menu.user_data = &g_inventory_slots[inv_idx];
                    Hud_ShowToastMessage(
                        0, g_town_dialogue_strs[42], g_inventory_slots[inv_idx].name);
                    GameMenu_Push(&potion_menu, menu->active_flag_out, &g_shop_state.menu_results[11]);
                    return 0U;
                }
            }
            Town_ApplyProfessionChange(0);
        } else {
            Hud_ShowToastMessage(0, "");
            g_shop_state.shop_submenu_open = 0;
            g_player_actor.interaction_lock = 0;
            Combat_InitEncounterState(&g_player_actor, 61, 0.0f);
            Hud_ShowToastMessage(4, g_town_dialogue_strs[29]);
        }
    }
    return 0U;
}

void Town_ApplyProfessionChange(s32 used_love_potion)
{
    MidgardVec3f pos;
    MidgardVec3f dir;
    MidgardVec3f up;
    s32 timer_slot;
    s32 msg_idx;

    g_player_actor.armor_model_state = 0;
    Ui_DrawShadowedGdiText(0U, "Dress", 0, "Now Loading...");
    g_player_stats.equipped_slots[0] = 0;
    g_player_stats.equipped_slots[1] = 0;
    g_player_stats.equipped_slots[2] = 0;
    Player_ReloadBodyModel(0);
    Ui_DrawShadowedGdiText(0U, "Dress", 0, "Now Loading...");

    g_shop_state.shop_submenu_open = 0;
    g_player_actor.interaction_lock = 0;
    Combat_InitEncounterState(&g_player_actor, 61, 0.0f);
    D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
    D3drm_GetFrameOrientation(g_player_actor.root_frame, NULL, &dir, &up);
    Town_InteractWithInteriorNpc();
    D3drm_SetFramePosition(g_player_actor.root_frame, NULL, pos.x, pos.y, pos.z);
    D3drm_SetFrameOrientation(
        g_player_actor.root_frame, NULL, dir.x, dir.y, dir.z, up.x, up.y, up.z);

    if (used_love_potion == 0) {
        timer_slot = (g_player_stats.gender == 0) + g_player_stats.profession * 2;
        msg_idx = (g_play_timer_slots[timer_slot] > 9999) ? 43 : 57;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[msg_idx]);
        Player_SaveProfileDat();
    } else {
        s32 react_idx = (g_player_stats.dress_egg_count < 3) ? g_player_stats.dress_egg_count : 2;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[44 + react_idx], g_player_stats.name);
        g_player_stats.dress_egg_count++;
    }
}

u32 Town_LovePotionConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardItemSlot *potion_slot = menu->user_data;

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out == 1) {
            g_player_stats.gender = (g_player_stats.gender == 0) ? 1 : 0;
            memset(potion_slot, 0, sizeof(MidgardItemSlot));
        }
        Town_ApplyProfessionChange(*menu->result_out == 0);
    }
    return 0U;
}

void Town_OpenDungeonEntryPrompt(s32 *active_flag_out)
{
    MidgardMenuWindow menu;
    s32 unlocked = g_player_stats.max_floor_reached + 1;
    s32 i;

    if (unlocked > 6) {
        unlocked = 6;
    }

    memset(&menu, 0, sizeof(menu));
    menu.style = 1;
    menu.x = (g_render_ctx.screen_width * 3) / 8;
    menu.y = g_render_ctx.screen_height / 3;
    menu.width = g_render_ctx.screen_width / 4;
    menu.row_height = g_render_ctx.screen_height / 24;
    menu.item_count = unlocked;
    menu.visible_rows = 11;
    menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    menu.labels = g_shop_state.floor_menu_ptrs;
    menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Town_DungeonEntrySelectEvent;

    for (i = 0; i < unlocked; i++) {
        const char *fmt = (i < 3) ? "#Dungeon B%d" : "#Sanctuary %dF";
        wsprintfA(g_shop_state.floor_menu_labels[i], fmt, (i % 3) * 5 + 1);
        g_shop_state.floor_menu_ptrs[i] = g_shop_state.floor_menu_labels[i];
    }

    GameMenu_Push(&menu, active_flag_out, &g_shop_state.menu_results[12]);
    Hud_ShowToastMessage(0, g_town_dialogue_strs[28]);
}

u32 Town_DungeonEntrySelectEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 3 && menu->result_out != NULL) {
        Hud_ShowToastMessage(0, "");
        g_shop_state.shop_submenu_open = 0;
        g_player_actor.interaction_lock = 0;
        Combat_InitEncounterState(&g_player_actor, 61, 0.0f);
        if (*menu->result_out >= 0) {
            const char *bg = (*menu->result_out < 3) ? "c2d" : "tower";
            s32 stage_idx;
            Ui_DrawShadowedGdiText(0U, bg, 0, "Now Loading...");
            stage_idx = Dungeon_GetStageFloorIndex(*menu->result_out, 1);
            Dungeon_LoadStage(stage_idx);
        }
    }
    return 0U;
}
