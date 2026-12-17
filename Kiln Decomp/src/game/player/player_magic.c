/* Player movement, camera orbit, combat/magic action dispatch, character initialization and save I/O. */

#include <string.h>

#include "game_globals.h"
#include "player/player_magic.h"
#include "player/player_anim.h"
#include "core/game_loop.h"
#include "vfs/pak_loader.h"
#include "input/dinput_joy.h"
#include "render/d3drm_scene.h"
#include "combat/combat_core.h"
#include "gameplay/item_system.h"
#include "gameplay/shop_town.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_stage.h"
#include "actors/spell_effects.h"
#include "ui/hud_panels.h"

#define PLAYER_SAVE_MAGIC_SIZE 0x3510U

static const char *g_field_pause_labels[4] = {
    "#Status", "#Drop Item", "#Option", "#Main Menu"
};

static u32 Player_ReadJoystickButtonMask(void)
{
    M_DIJOYSTATE *joy = NULL;
    u32 mask = 0U;
    u32 btn;

    Input_GetJoystickStatePtr(g_input_state.active_joystick, &joy);
    if (joy == NULL) {
        return 0U;
    }
    for (btn = 0U; btn < 32U; btn++) {
        if (joy->buttons[btn] != '\0') {
            mask |= (1U << btn);
        }
    }
    return mask;
}

static s32 Player_EdgeTriggerAction(s32 prev_hold, s32 key_code, u32 joy_now, u32 joy_mask)
{
    if (prev_hold != 0 && (g_input_state.key_state[key_code] & 0x80U) == 0U) {
        return 1;
    }
    if (((g_input_state.prev_joy_buttons ^ joy_now) & ~joy_now & joy_mask) != 0U) {
        return 1;
    }
    return 0;
}

s32 Player_UpdateControlsAndActions(f32 delta_s)
{
    (void)delta_s;
    return Player_CastEquippedMagic();
}

s32 Player_CastEquippedMagic(void)
{
    M_DIJOYSTATE *joy = NULL;
    u32 joy_buttons = 0U;
    s32 dash_now;
    s32 move_x;
    s32 move_z;
    s32 menu_trig;
    s32 map_trig;
    s32 item_trig;
    s32 guard_trig;
    u32 anim_mode;
    f32 turn_speed = 0.0f;
    u32 i;

    if (g_player_actor.input_block_flag != 0) {
        return 1;
    }

    Input_GetJoystickStatePtr(g_input_state.active_joystick, &joy);
    for (i = 0U; i < 32U; i++) {
        if (joy != NULL && joy->buttons[i] != '\0') {
            joy_buttons |= (1U << i);
        }
    }

    dash_now = ((g_input_state.key_state[g_input_state.action_keys[0]] & 0x80U) != 0U ||
                (g_input_state.key_state[g_input_state.action_keys[1]] & 0x80U) != 0U ||
                (joy_buttons & g_input_state.action_joy_masks[0]) != 0U) ? 1 : 0;

    g_input_state.guard_hold =
        ((g_input_state.key_state[g_input_state.action_keys[2]] & 0x80U) != 0U ||
         (joy_buttons & g_input_state.action_joy_masks[1]) != 0U) ? 1 : 0;

    g_input_state.dash_hold =
        ((g_input_state.key_state[g_input_state.action_keys[3]] & 0x80U) != 0U ||
         (joy_buttons & g_input_state.action_joy_masks[2]) != 0U) ? 1 : 0;

    if ((g_input_state.key_state[0xD1] & 0x80U) != 0U) {
        f32 next_z = g_app_state.camera_offset.z - 4.0f;
        g_app_state.camera_offset.z = (next_z <= -6000.0f) ? -6000.0f : next_z;
    }
    if ((g_input_state.key_state[0xC9] & 0x80U) != 0U) {
        f32 next_z = g_app_state.camera_offset.z + 4.0f;
        g_app_state.camera_offset.z = (next_z >= -10.0f) ? -10.0f : next_z;
    }
    if ((g_input_state.key_state[0x4C] & 0x80U) != 0U && g_app_state.player_cam_frame != NULL) {
        g_app_state.camera_smooth_frames = 30;
        g_app_state.camera_offset.z = -50.0f;
        D3drm_SetFrameOrientation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        D3drm_GetFrameOrientation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            &g_app_state.camera_dir, &g_app_state.camera_up);
    }

    if (g_dungeon_state.current_floor != 0 && g_app_state.player_cam_frame != NULL) {
        if ((g_input_state.key_state[0x48] & 0x80U) != 0U) {
            g_app_state.player_cam_frame->lpVtbl->AddRotation(
                g_app_state.player_cam_frame, 1U, 1.0f, 0.0f, 0.0f, 0.06981317f);
            D3drm_GetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                &g_app_state.camera_dir, &g_app_state.camera_up);
        }
        if ((g_input_state.key_state[0x50] & 0x80U) != 0U) {
            g_app_state.player_cam_frame->lpVtbl->AddRotation(
                g_app_state.player_cam_frame, 1U, 1.0f, 0.0f, 0.0f, -0.06981317f);
            D3drm_GetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                &g_app_state.camera_dir, &g_app_state.camera_up);
        }
        if ((g_input_state.key_state[0x4B] & 0x80U) != 0U) {
            g_app_state.player_cam_frame->lpVtbl->AddRotation(
                g_app_state.player_cam_frame, 1U, 0.0f, 1.0f, 0.0f, 0.06981317f);
            D3drm_GetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                &g_app_state.camera_dir, &g_app_state.camera_up);
        }
        if ((g_input_state.key_state[0x4D] & 0x80U) != 0U) {
            g_app_state.player_cam_frame->lpVtbl->AddRotation(
                g_app_state.player_cam_frame, 1U, 0.0f, 1.0f, 0.0f, -0.06981317f);
            D3drm_GetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                &g_app_state.camera_dir, &g_app_state.camera_up);
        }
    }

    move_x = 0;
    if (joy != NULL) {
        if (joy->x < -500) {
            move_x = -1;
        } else if (joy->x > 500) {
            move_x = 1;
        }
    }
    move_z = 0;
    if (joy != NULL) {
        if (joy->y < -500) {
            move_z = -1;
        } else if (joy->y > 500) {
            move_z = 1;
        }
    }

    if ((g_input_state.key_state[M_DIK_RIGHT] & 0x80U) != 0U) {
        move_x = 1;
    }
    if ((g_input_state.key_state[M_DIK_LEFT] & 0x80U) != 0U) {
        move_x = -1;
    }
    if ((g_input_state.key_state[M_DIK_DOWN] & 0x80U) != 0U) {
        move_z = 1;
    }
    if ((g_input_state.key_state[M_DIK_UP] & 0x80U) != 0U) {
        move_z = -1;
    }

    menu_trig = Player_EdgeTriggerAction(
        g_input_state.prev_menu_key, g_input_state.action_keys[5],
        joy_buttons, g_input_state.action_joy_masks[4]);
    map_trig = Player_EdgeTriggerAction(
        g_input_state.prev_map_key, g_input_state.action_keys[6],
        joy_buttons, g_input_state.action_joy_masks[5]);
    item_trig = Player_EdgeTriggerAction(
        g_input_state.prev_item_key, g_input_state.action_keys[4],
        joy_buttons, g_input_state.action_joy_masks[3]);

    g_input_state.prev_joy_buttons = joy_buttons;
    g_input_state.prev_menu_key =
        ((g_input_state.key_state[g_input_state.action_keys[5]] & 0x80U) != 0U) ? 1 : 0;
    g_input_state.prev_map_key =
        ((g_input_state.key_state[g_input_state.action_keys[6]] & 0x80U) != 0U) ? 1 : 0;
    g_input_state.prev_item_key =
        ((g_input_state.key_state[g_input_state.action_keys[4]] & 0x80U) != 0U) ? 1 : 0;

    if (GameMenu_GetDepth() == 0 && menu_trig != 0 && g_player_stats.hp > 0) {
        MidgardMenuWindow pause_menu;

        memset(&pause_menu, 0, sizeof(pause_menu));
        pause_menu.style = 1;
        pause_menu.x = g_render_ctx.screen_width / 4;
        pause_menu.y = g_render_ctx.screen_height / 2;
        pause_menu.width = g_render_ctx.screen_width / 5;
        pause_menu.row_height = g_render_ctx.screen_height / 20;
        pause_menu.item_count = 4;
        pause_menu.visible_rows = 4;
        pause_menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
        pause_menu.labels = g_field_pause_labels;
        pause_menu.event_cb = Player_HandleFieldMenuEvent;
        GameMenu_Push(&pause_menu, &g_shop_state.shop_submenu_open, &g_player_pause_menu_result);
        return 0;
    }

    if (g_dungeon_state.current_floor > 0 && map_trig != 0) {
        g_hud_state.show_minimap = (g_hud_state.show_minimap == 0) ? 1 : 0;
    }

    anim_mode = g_player_actor.body_anim_flags & 0xFU;
    if (g_player_actor.root_frame == NULL) {
        return 1;
    }

    if (anim_mode == 8U) {
        turn_speed = (f32)g_player_actor.anm_data->spin_speed_ms / 1000.0f;
        D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
        if (move_x != 0 && g_app_state.player_cam_frame != NULL) {
            D3drm_SetFrameRotation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                0.0f, 0.0f, 0.0f, 0.0f);
            D3drm_SetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                g_app_state.camera_dir.x, g_app_state.camera_dir.y, g_app_state.camera_dir.z,
                g_app_state.camera_up.x, g_app_state.camera_up.y, g_app_state.camera_up.z);
        }
        if (move_x < 0) {
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -turn_speed);
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFF0FFFFU) | 0x00020000U;
        } else if (move_x > 0) {
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, turn_speed);
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFF0FFFFU) | 0x00010000U;
        } else if ((g_player_actor.body_anim_flags & 0x000F0000U) != 0U) {
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            g_player_actor.body_anim_flags &= 0xFFF0FFFFU;
        }
    }

    if (g_player_actor.action_locked_flag != 0) {
        return 1;
    }

    D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);

    if (item_trig != 0) {
        if (g_player_stats.quick_item_slot == 0) {
            if (Shop_OpenUseItemSelectMenu(&g_shop_state.shop_submenu_open) != 0U) {
                return 0;
            }
        } else {
            MidgardItemSlot *quick = &g_inventory_slots[g_player_stats.quick_item_slot];
            if ((quick->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) != 0U) {
                s32 next_slot = 0;
                s32 idx;
                for (idx = 1; idx < MIDGARD_MAX_INVENTORY_SLOTS; idx++) {
                    if (&g_inventory_slots[idx] != quick &&
                        strcmp(quick->name, g_inventory_slots[idx].name) == 0) {
                        next_slot = idx;
                        break;
                    }
                }
                g_player_stats.quick_item_slot = next_slot;
            }
            Item_ApplyConsumableEffect(quick);
        }
    }

    if (g_dungeon_state.current_floor == 0 && g_town_state.active_building != 0 &&
        (g_input_state.guard_hold != 0 || g_input_state.prev_guard_hold != 0)) {
        if (Town_TryInteractWithMerchantNpc(g_input_state.guard_hold) == 0U) {
            g_player_actor.body_anim_flags &= 0xFFFFFFF0U;
            Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
            g_player_actor.action_locked_flag = 1;
        }
        g_input_state.prev_guard_hold = g_input_state.guard_hold;
        return 1;
    }

    guard_trig = g_input_state.prev_guard_hold;
    g_input_state.prev_guard_hold = g_input_state.guard_hold;
    (void)guard_trig;

    if (g_input_state.guard_hold != 0) {
        if (g_dungeon_state.current_floor == 0) {
            return 1;
        }
        if ((g_player_actor.slime_transform_active != 0 || g_player_stats.equipped_slots[0] == 0) ||
            Combat_TriggerPlayerAttack(&g_player_actor) == 0U) {
            MidgardItemSlot drop_item;
            MidgardVec3f drop_pos;
            if (g_player_actor.slime_transform_active == 0) {
                s32 drop_idx = DungeonMesh_FindNearestGroundDrop(&drop_item, &drop_pos);
                if (drop_idx >= 0 &&
                    Combat_CalcVectorDistance(g_player_actor.root_frame, &drop_pos) < 8.0f) {
                    if (Item_GiveToPlayer(&g_player_stats, &drop_item) == 0) {
                        Hud_ShowToastMessage(4, g_town_dialogue_strs[10]);
                    } else {
                        g_player_actor.body_anim_flags &= 0xFFFFFFF0U;
                        Combat_InitEncounterState(&g_player_actor, 83, 0.0f);
                        g_player_actor.action_locked_flag = 1;
                        g_player_actor.lock_target_idx = drop_idx;
                        g_pending_pickup_item = drop_item;
                    }
                }
            }
            return 1;
        }
        return 1;
    }

    if (g_dungeon_state.current_floor != 0 &&
        (g_player_actor.slime_transform_active != 0 || g_player_stats.equipped_slots[0] != 0) &&
        g_input_state.dash_hold != 0) {
        s32 skill_id = (g_player_stats.active_skill_id < 0) ? 0 : g_player_stats.active_skill_id;
        g_player_stats.active_skill_id = skill_id;
        if ((f32)g_skill_mp_costs[skill_id] <= g_player_stats.mp_f) {
            g_player_stats.mp_f -= (f32)g_skill_mp_costs[skill_id];
            g_player_stats.mp = (s32)g_player_stats.mp_f;
            if (skill_id == 0) {
                Combat_InitEncounterState(&g_player_actor, 68, 0.0f);
            } else if (skill_id == 1) {
                Combat_InitEncounterState(&g_player_actor, 72, 0.0f);
            } else {
                Combat_InitEncounterState(&g_player_actor, 76, 0.0f);
            }
            g_player_actor.queued_spell_id = skill_id;
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | 10U;
            g_player_actor.action_locked_flag = 1;
            return 1;
        }
        Hud_ShowToastMessage(4, g_town_dialogue_strs[41]);
        return 1;
    }

    if (anim_mode <= 4U && anim_mode != 3U) {
        turn_speed = (f32)g_player_actor.anm_data->move_speeds_ms[anim_mode] / 1000.0f;
    } else {
        turn_speed = 0.0f;
    }

    if (move_x < 0) {
        if (move_z == 0 && dash_now != 0 && anim_mode == 0U) {
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | 3U;
            Combat_InitEncounterState(&g_player_actor, 42, 0.0f);
            g_player_actor.action_locked_flag = 1;
            return 1;
        }
        D3drm_SetFrameRotation(
            g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -turn_speed);
        g_player_actor.body_anim_flags =
            (g_player_actor.body_anim_flags & 0xFFF0FFFFU) | 0x00020000U;
    } else if (move_x > 0) {
        if (move_z == 0 && dash_now != 0 && anim_mode == 0U) {
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | 3U;
            Combat_InitEncounterState(&g_player_actor, 39, 0.0f);
            g_player_actor.action_locked_flag = 1;
            return 1;
        }
        D3drm_SetFrameRotation(
            g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, turn_speed);
        g_player_actor.body_anim_flags =
            (g_player_actor.body_anim_flags & 0xFFF0FFFFU) | 0x00010000U;
    } else if ((g_player_actor.body_anim_flags & 0x000F0000U) != 0U) {
        D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0.0f);
        g_player_actor.body_anim_flags &= 0xFFF0FFFFU;
    }

    if (move_z < 0) {
        u32 next_mode = (dash_now != 0) ? 2U : 1U;
        if (anim_mode != next_mode) {
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | next_mode;
            if (anim_mode == 0U) {
                Combat_InitEncounterState(&g_player_actor, (dash_now != 0) ? 4 : 1, 0.0f);
            } else {
                if (dash_now != 0) {
                    Combat_InitEncounterState(&g_player_actor, 4, 0.0f);
                }
                g_player_actor.next_idle_anim = (dash_now != 0) ? 5 : 2;
            }
        }
    } else if (move_z > 0) {
        if (anim_mode == 0U) {
            if (dash_now != 0 && move_x == 0) {
                g_player_actor.body_anim_flags =
                    (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | 3U;
                Combat_InitEncounterState(&g_player_actor, 45, 0.0f);
                g_player_actor.action_locked_flag = 1;
                return 1;
            }
            g_player_actor.body_anim_flags =
                (g_player_actor.body_anim_flags & 0xFFFFFFF0U) | 4U;
            Combat_InitEncounterState(&g_player_actor, 7, 0.0f);
        }
        if (anim_mode == 4U && dash_now != 0 && move_x == 0) {
            g_player_actor.root_frame->lpVtbl->AddRotation(
                g_player_actor.root_frame, 1U, 0.0f, 1.0f, 0.0f, M_D3DRM_PI_F);
            g_app_state.camera_smooth_frames *= 4;
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            g_player_actor.action_locked_flag = 1;
            return 1;
        }
    } else if (anim_mode == 1U || anim_mode == 2U || anim_mode == 4U) {
        g_player_actor.body_anim_flags &= 0xFFFFFFF0U;
        if (anim_mode == 1U) {
            g_player_actor.next_idle_anim = 3;
        } else if (anim_mode == 2U) {
            g_player_actor.next_idle_anim = 6;
        } else {
            g_player_actor.next_idle_anim = 9;
        }
    }

    (void)Player_ReadJoystickButtonMask;
    return 1;
}

s32 Player_HandleFieldMenuEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 3 && menu->result_out != NULL) {
        switch (*menu->result_out) {
        case 0:
            Item_OpenInventoryMenu(menu->active_flag_out);
            break;
        case 1:
            Shop_OpenDropItemSelectMenu(menu->active_flag_out);
            break;
        case 2:
            GameMenu_OpenRenderOptions(menu->active_flag_out);
            break;
        case 3:
            Player_SaveProfileDat();
            Player_ReleaseActorParts(&g_player_actor);
            Dungeon_FreeFloorData();
            Dungeon_ClearStageActors();
            GameMenu_OpenTitleMenu(menu->active_flag_out);
            break;
        default:
            break;
        }
    }
    return 0;
}

u32 Player_ApplyClassStats(
    const char *class_name, MidgardPlayerStats *stats, s32 level, s32 reset_all)
{
    const char *lookup = (class_name != NULL) ? class_name : stats->profession_title;
    s32 idx;
    s32 lv;

    for (idx = 0; idx < g_character_class_count; idx++) {
        if (lstrcmpiA(lookup, g_character_classes[idx].name) == 0) {
            break;
        }
    }
    if (idx == g_character_class_count) {
        return 0U;
    }

    if (reset_all != 0) {
        const MidgardCharClassDef *cls = &g_character_classes[idx];
        s32 luck_mod = Util_NextRandomRange(40);

        stats->max_hp = cls->base_hp;
        stats->hp = stats->max_hp;
        stats->max_mp_f = (f32)cls->base_mp;
        stats->mp_f = stats->max_mp_f;
        stats->max_mp = cls->base_mp;
        stats->mp = cls->base_mp;
        stats->str = cls->base_str;
        stats->intl = cls->base_int;
        stats->dex = cls->base_agi;
        stats->vit = cls->base_res;
        stats->exp = cls->start_exp_base + luck_mod;
        stats->level = 1;

        if (cls->start_weapon[0] != '@') {
            stats->equipped_slots[0] =
                Item_GiveToPlayer(stats, Item_FindDefByName(cls->start_weapon));
        }
        if (cls->start_shield[0] != '@') {
            stats->equipped_slots[1] =
                Item_GiveToPlayer(stats, Item_FindDefByName(cls->start_shield));
        }
        if (cls->start_armor[0] != '@') {
            stats->equipped_slots[2] =
                Item_GiveToPlayer(stats, Item_FindDefByName(cls->start_armor));
        }
        level--;

        if (stats == &g_player_stats) {
            if (g_player_stats.profession == 1) {
                g_player_stats.skill_xp[1] = 1;
            }
            if (g_player_stats.profession == 2) {
                g_player_stats.skill_xp[2] = 1;
            }
            if (g_player_stats.profession == 3) {
                g_player_stats.skill_xp[5] = 1;
            }
        }
    }

    for (lv = 1; lv <= level; lv++) {
        const MidgardCharClassDef *cls = &g_character_classes[idx];
        stats->max_hp += cls->hp_per_lv;
        stats->hp = stats->max_hp;
        stats->max_mp_f += (f32)cls->mp_per_lv;
        stats->mp_f = stats->max_mp_f;
        stats->max_mp = (s32)stats->max_mp_f;
        stats->mp = (s32)stats->mp_f;
        stats->str += cls->str_per_lv;
        stats->intl += cls->int_per_lv;
        stats->dex += cls->agi_per_lv;
        stats->vit += cls->res_per_lv;
        stats->level++;
    }
    return 1U;
}

s32 Player_InitNewCharacter(s32 profession, s32 gender)
{
    s32 i;

    memset(&g_player_stats, 0, sizeof(g_player_stats));
    memset(g_inventory_slots, 0, sizeof(g_inventory_slots));
    memset(g_play_timer_slots, 0, sizeof(g_play_timer_slots));

    lstrcpyA(g_player_stats.profession_title, g_profession_names[profession]);
    g_player_stats.gender = gender;
    g_player_stats.profession = profession;

    Player_ApplyClassStats(g_player_stats.profession_title, &g_player_stats, 1, 1);

    g_player_stats.gold = 100;
    Item_GiveToPlayer(&g_player_stats, Item_FindDefByName("Medallion"));
    for (i = 0; i < 5; i++) {
        Item_GiveToPlayer(&g_player_stats, Item_FindDefByName("Heal Potion"));
    }
    for (i = 0; i < MIDGARD_MAX_INVENTORY_SLOTS; i++) {
        g_inventory_slots[i].flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
    }
    return 1;
}

s32 Player_FormatSaveStatusError(s32 armor_model_state)
{
    char anm_name[32];
    s32 gender_char = (g_player_stats.gender == 0) ? 'b' : 'a';

    g_player_actor.armor_model_state = armor_model_state;
    wsprintfA(
        anm_name, "%02d%c%d",
        g_class_model_ids[g_player_stats.profession], gender_char, armor_model_state);

    if (g_player_actor.root_frame != NULL) {
        Player_ReleaseActorParts(&g_player_actor);
    }
    if (Player_CreateCompanionActor(
            &g_player_actor, Vfs_FormatAssetPath(MIDGARD_ASSET_CREATURE_ANM, anm_name)) == 0) {
        MessageBoxA(NULL, "Failed to load ANM file.", "Error", 0x30U);
        return 0;
    }

    g_player_actor.anim_header = &g_player_stats;
    D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 0.1f, 0.0f);
    D3drm_SetFrameOrientation(
        g_player_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);

    if (g_companion_actor.root_frame != NULL) {
        Player_ReleaseActorParts(&g_companion_actor);
    }
    wsprintfA(anm_name, "00%c0", (armor_model_state == 3) ? 'd' : gender_char);
    if (Player_CreateCompanionActor(
            &g_companion_actor, Vfs_FormatAssetPath(MIDGARD_ASSET_CREATURE_ANM, anm_name)) == 0) {
        MessageBoxA(NULL, "Failed to load ANM file.", "Error", 0x30U);
        return 0;
    }

    g_companion_actor.anim_header = &g_player_stats;
    g_companion_actor.anim_state = 0;
    g_companion_actor.root_frame->lpVtbl->AddScale(
        g_companion_actor.root_frame, 0U, 0.0f, 0.0f, 0.0f);

    if (g_app_state.player_cam_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_app_state.player_cam_frame);
    }
    D3drm_CreateFrame(&g_app_state.player_cam_frame, g_player_actor.root_frame);
    D3drm_SetFramePosition(
        g_app_state.player_cam_frame, g_player_actor.body_frame,
        0.0f, 0.0f, (f32)((armor_model_state > 1) ? 0 : -4));
    D3drm_GetFrameOrientation(
        g_app_state.player_cam_frame, g_player_actor.root_frame,
        &g_app_state.camera_dir, &g_app_state.camera_up);
    g_app_state.player_cam_frame->lpVtbl->AddRotation(
        g_app_state.player_cam_frame, 1U, 1.0f, 0.0f, 0.0f, 0.08726646f);
    D3drm_GetFrameOrientation(
        g_app_state.player_cam_frame, g_player_actor.root_frame,
        &g_app_state.camera_dir, &g_app_state.camera_up);

    if (g_player_actor.armor_model_state < 2) {
        if (g_player_stats.equipped_slots[0] != 0) {
            Item_AttachEquipmentVisual(
                &g_player_actor, &g_inventory_slots[g_player_stats.equipped_slots[0]], 0);
        }
        if (g_player_stats.equipped_slots[1] != 0) {
            Item_AttachEquipmentVisual(
                &g_player_actor, &g_inventory_slots[g_player_stats.equipped_slots[1]], 1);
        }
    }
    return 1;
}

void Player_ReloadBodyModel(s32 show_loading_flag)
{
    s32 target_state = 2;

    if (g_dungeon_state.current_floor != 0 &&
        g_dungeon_state.current_floor != Dungeon_GetStageFloorIndex(11, 1)) {
        target_state = Item_HasWeaponEquipped();
    }

    if (g_player_actor.root_frame == NULL) {
        Player_FormatSaveStatusError(target_state);
        show_loading_flag = 1;
    }
    if (g_player_actor.weapon_trail_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_player_actor.weapon_trail_frame);
    }
    if (g_player_stats.active_skill_id == 5) {
        g_player_actor.active_buff_flag = 0;
    }
    if (g_player_actor.slime_transform_active != 0) {
        Combat_ClearSlimeTransform();
    }

    if (g_player_actor.armor_model_state != target_state) {
        MidgardVec3f pos;
        MidgardVec3f dir;
        MidgardVec3f up;

        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
        D3drm_GetFrameOrientation(g_player_actor.root_frame, NULL, &dir, &up);
        Player_ReleaseActorParts(&g_player_actor);
        Player_ReleaseActorParts(&g_companion_actor);
        Player_FormatSaveStatusError(target_state);
        D3drm_SetFramePosition(g_player_actor.root_frame, NULL, pos.x, pos.y, pos.z);
        D3drm_SetFrameOrientation(
            g_player_actor.root_frame, NULL, dir.x, dir.y, dir.z, up.x, up.y, up.z);

        if ((g_player_actor.armor_model_state != 2 && target_state != 2) ||
            (g_player_actor.armor_model_state == 2 && target_state == 2)) {
            DungeonLoad_UpdateColliderFrame(
                g_player_actor.collider_handle, g_player_actor.root_frame);
        }
    }

    if (show_loading_flag != 0) {
        g_player_actor.collider_handle = DungeonLoad_RegisterDynamicCollider(
            g_player_actor.root_frame, (s32)g_player_actor.anm_data->collider_radius, 1, 0xFFFFFFFFU);
    }

    if (g_dungeon_state.current_floor == 0) {
        g_player_stats.hp = g_player_stats.max_hp;
        g_player_stats.mp_f = g_player_stats.max_mp_f;
        g_player_stats.mp = g_player_stats.max_mp;
        g_app_state.camera_offset.x = 0.0f;
        g_app_state.camera_offset.y = 0.0f;
        g_app_state.camera_offset.z = -50.0f;
        g_app_state.camera_smooth_frames = 30;
        D3drm_GetFrameOrientation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            &g_app_state.camera_dir, &g_app_state.camera_up);
    }
}

u32 Player_LoadProfileDat(void)
{
    size_t raw_size = 0U;
    void *raw_mem = Vfs_LoadPackedAsset(
        Vfs_FormatAssetPath(MIDGARD_ASSET_DIRECT_NAME, "player.dat"), &raw_size);
    u8 *buf;
    size_t payload_len;
    size_t i;

    if (raw_mem == NULL || raw_size <= 8U) {
        return 0U;
    }

    buf = raw_mem;
    for (i = raw_size - 1U; i >= 8U; i--) {
        buf[i] = (u8)((buf[i] ^ buf[i - 1U]) - buf[6]);
    }

    memset(&g_player_stats, 0, sizeof(g_player_stats));
    memset(g_inventory_slots, 0, sizeof(g_inventory_slots));
    payload_len = raw_size - 8U;
    if (payload_len > sizeof(g_player_stats)) {
        size_t copy_stats = sizeof(g_player_stats);
        size_t rem = payload_len - copy_stats;
        memcpy(&g_player_stats, buf + 8, copy_stats);
        if (rem > sizeof(g_inventory_slots)) {
            rem = sizeof(g_inventory_slots);
        }
        memcpy(g_inventory_slots, buf + 8 + copy_stats, rem);
    } else {
        memcpy(&g_player_stats, buf + 8, payload_len);
    }

    LocalFree(raw_mem);
    return 1U;
}

u32 Player_SaveProfileDat(void)
{
    u32 payload_size = PLAYER_SAVE_MAGIC_SIZE;
    u32 total_size = payload_size + 8U;
    void *raw_buf = LocalAlloc(0x40U, total_size);
    u8 *buf;
    size_t copy_stats;
    size_t copy_inv;
    u32 i;

    if (raw_buf == NULL) {
        return 0U;
    }

    buf = raw_buf;
    buf[0] = 'M';
    buf[1] = 'G';
    buf[2] = '1';
    buf[3] = '\0';
    buf[4] = 'y';
    buf[5] = '\0';
    buf[6] = (u8)(Util_NextRandomRange(0xFF) + 1);
    buf[7] = (u8)(Util_NextRandomRange(0xFF) + 1);

    copy_stats = sizeof(g_player_stats);
    if (copy_stats > payload_size) {
        copy_stats = payload_size;
    }
    memcpy(buf + 8, &g_player_stats, copy_stats);
    if (copy_stats < payload_size) {
        copy_inv = payload_size - copy_stats;
        if (copy_inv > sizeof(g_inventory_slots)) {
            copy_inv = sizeof(g_inventory_slots);
        }
        memcpy(buf + 8 + copy_stats, g_inventory_slots, copy_inv);
    }

    for (i = 0U; i < payload_size; i++) {
        buf[8U + i] = (u8)((u8)(buf[8U + i] + buf[6]) ^ buf[7U + i]);
    }

    Vfs_WriteRawFile(
        Vfs_FormatAssetPath(MIDGARD_ASSET_DIRECT_NAME, "player.dat", buf, total_size),
        buf, total_size);
    LocalFree(raw_buf);
    return 1U;
}

void Player_AttachWeaponEffects(void)
{
    if (g_shadow_quality_mode < 2) {
        if (g_player_actor.shadow_attach_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&g_player_actor.shadow_attach_frame);
        }
        SpellFx_CreateActorShadowVisual(&g_player_actor.shadow_attach_frame, &g_player_actor);
    }
}

MidgardNpcActor *Player_AllocateNpcActor(const char *anm_asset_path)
{
    s32 i;

    for (i = 0; i < MIDGARD_ANM_CACHE_COUNT && g_town_npcs[i].actor.active_flag != 0; i++) {
    }
    if (i == MIDGARD_ANM_CACHE_COUNT) {
        return NULL;
    }

    memset(&g_town_npcs[i], 0, sizeof(MidgardNpcActor));
    g_town_npcs[i].struct_size = 0x4D8;
    Player_CreateCompanionActor(&g_town_npcs[i].actor, anm_asset_path);
    g_town_npcs[i].actor.anim_header = &g_town_npcs[i].stats;
    return &g_town_npcs[i];
}
