/* Item database loading, affix generation, effective player stat calculation and 3D equipment visuals. */

#include <stdlib.h>
#include <string.h>

#include "game_globals.h"
#include "gameplay/item_system.h"
#include "gameplay/equip_menu.h"
#include "core/game_loop.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "combat/combat_core.h"
#include "dungeon/dungeon_loader.h"
#include "actors/spell_effects.h"
#include "ui/gdi_text.h"
#include "ui/hud_panels.h"

static void Item_SortIndexListDescendingByPrice(s32 *indices, s32 count)
{
    s32 i;
    s32 j;

    for (i = 0; i < count - 1; i++) {
        for (j = i + 1; j < count; j++) {
            if (g_shop_state.loaded_item_defs[indices[i]].price <
                g_shop_state.loaded_item_defs[indices[j]].price) {
                s32 tmp = indices[i];
                indices[i] = indices[j];
                indices[j] = tmp;
            }
        }
    }
}

s32 Item_BuildDisplayName(u32 tier, MidgardItemSlot *item)
{
    s32 candidate_indices[MIDGARD_MAX_INVENTORY_SLOTS];
    s32 candidate_count = 0;
    u32 roll;
    u32 tier_divisor;
    u32 base_category_byte;
    s32 i;

    if (tier == 0U) {
        tier = 1U;
    }
    tier_divisor = 10000U / tier;
    if (tier_divisor == 0U) {
        tier_divisor = 1U;
    }
    roll = (u32)Util_NextRandomRange((s32)tier_divisor);
    base_category_byte = item->flags & 0xFFU;

    for (i = 0; i < g_item_def_count; i++) {
        const MidgardItemDef *def = &g_shop_state.loaded_item_defs[i];

        if (def->drop_weight != 0 &&
            (def->flags & MIDGARD_ITEM_FLAG_AFFIX) != 0U &&
            (def->flags & base_category_byte) == base_category_byte) {
            u32 chance = (100U / (u32)def->drop_weight) * 10000U / tier_divisor;

            if (chance > 10000U) {
                chance = 10000U;
            }
            if (roll <= chance) {
                if (candidate_count == MIDGARD_MAX_INVENTORY_SLOTS) {
                    Item_SortIndexListDescendingByPrice(candidate_indices, candidate_count);
                    candidate_count--;
                }
                candidate_indices[candidate_count] = i;
                candidate_count++;
            }
        }
    }

    if (candidate_count > 0) {
        s32 picked = Util_NextRandomRange(candidate_count);
        const MidgardItemDef *affix = &g_shop_state.loaded_item_defs[candidate_indices[picked]];
        char base_mod[32];

        if (affix->modifier_name[0] != '@') {
            lstrcpyA(item->modifier_name, affix->modifier_name);
        }
        if (affix->model_name[0] != '@') {
            lstrcpyA(item->model_name, affix->model_name);
        }
        if (affix->ground_mesh[0] != '@') {
            lstrcpyA(item->ground_mesh, affix->ground_mesh);
        }
        item->hp_effect += affix->hp_effect;
        item->hp_bonus += affix->hp_bonus;
        item->mp_effect += affix->mp_effect;
        item->mp_bonus += affix->mp_bonus;
        item->str_bonus += affix->str_bonus;
        item->int_bonus += affix->int_bonus;
        item->agi_bonus += affix->agi_bonus;
        item->res_bonus += affix->res_bonus;
        item->price = (item->price * affix->price) / 100;

        lstrcpyA(base_mod, item->modifier_name);
        if ((affix->flags >> 16) == 0U) {
            wsprintfA(item->name, "%s %s", affix->name, base_mod);
        } else {
            wsprintfA(item->name, "%s of %s", base_mod, affix->name);
        }
    }

    return candidate_count > 0;
}

u32 Item_GenerateDrop(u32 unused_arg, u32 tier, s32 roll_affix, MidgardItemSlot *out_item)
{
    s32 candidate_indices[MIDGARD_MAX_INVENTORY_SLOTS];
    s32 candidate_count = 0;
    u32 tier_divisor;
    u32 result = 0U;
    s32 i;

    (void)unused_arg;
    if (tier == 0U) {
        tier = 1U;
    }
    tier_divisor = 10000U / tier;
    if (tier_divisor == 0U) {
        tier_divisor = 1U;
    }

    for (i = 0; i < g_item_def_count; i++) {
        const MidgardItemDef *def = &g_shop_state.loaded_item_defs[i];

        if (def->drop_weight != 0 &&
            (def->flags & MIDGARD_ITEM_FLAG_AFFIX) == 0U &&
            (def->flags & MIDGARD_ITEM_FLAG_SPECIAL_DROP) == 0U &&
            (roll_affix != 0 || (def->flags & MIDGARD_ITEM_FLAG_UNIQUE) == 0U)) {
            u32 chance = (10000U / (u32)def->drop_weight) * 10000U / tier_divisor;
            u32 roll;

            if (chance > 10000U) {
                chance = 10000U;
            }
            roll = (u32)Util_NextRandomRange((s32)tier_divisor);
            if (roll <= chance) {
                if (candidate_count == MIDGARD_MAX_INVENTORY_SLOTS) {
                    Item_SortIndexListDescendingByPrice(candidate_indices, candidate_count);
                    candidate_count--;
                }
                candidate_indices[candidate_count] = i;
                candidate_count++;
            }
        }
    }

    if (candidate_count > 0) {
        s32 picked = Util_NextRandomRange(candidate_count);
        memcpy(out_item, &g_shop_state.loaded_item_defs[candidate_indices[picked]], sizeof(MidgardItemSlot));
        if (roll_affix != 0) {
            if ((out_item->flags & MIDGARD_ITEM_FLAG_UNIQUE) == 0U) {
                result = (u32)Item_BuildDisplayName(tier, out_item);
            } else {
                result = 1U;
            }
        }
    }

    return result;
}

void Item_ComputeEffectiveStats(
    const MidgardPlayerStats *stats, MidgardComputedStats *out_stats,
    s32 *out_damage, s32 *out_ac)
{
    s32 total_damage = 0;
    s32 total_ac = 0;
    s32 slot_idx;

    if (out_stats != NULL) {
        out_stats->hp = stats->hp;
        out_stats->max_hp = stats->max_hp;
        out_stats->mp = stats->mp_f;
        out_stats->max_mp = stats->max_mp_f;
        out_stats->profession = stats->profession;
        out_stats->exp = stats->exp;
        out_stats->level = stats->level;
        out_stats->gold = stats->gold;
        out_stats->str = stats->str;
        out_stats->intl = stats->intl;
        out_stats->agi = stats->dex;
        out_stats->res = stats->vit;
    }

    for (slot_idx = 0; slot_idx < 6; slot_idx++) {
        const MidgardItemSlot *item = &g_inventory_slots[stats->equipped_slots[slot_idx]];

        total_ac += (s32)(item->damage_ac >> 16);
        total_damage += (s32)(item->damage_ac & 0xFFFFU);
        if (out_stats != NULL) {
            out_stats->max_hp += item->hp_bonus;
            out_stats->max_mp += item->mp_bonus;
            out_stats->str += item->str_bonus;
            out_stats->intl += item->int_bonus;
            out_stats->agi += item->agi_bonus;
            out_stats->res += item->res_bonus;
        }
    }

    if (out_damage != NULL) {
        *out_damage = total_damage;
    }
    if (out_ac != NULL) {
        *out_ac = total_ac;
    }
}

const MidgardItemDef *Item_FindDefByName(const char *name)
{
    s32 i;

    for (i = 0; i < g_item_def_count; i++) {
        if (strcmp(g_shop_state.loaded_item_defs[i].name, name) == 0) {
            return &g_shop_state.loaded_item_defs[i];
        }
    }
    return &g_shop_state.empty_item_def;
}

const char *Item_GetDisplayLabel(const MidgardItemSlot *item)
{
    if ((item->flags >> 16) == MIDGARD_ITEM_CATEGORY_GOLD) {
        wsprintfA(g_shop_state.item_label_buf, "%d %s", item->price, item->name);
    } else if (item->name[0] == '\0' || (item->flags & MIDGARD_ITEM_FLAG_IDENTIFIED) != 0U) {
        lstrcpyA(g_shop_state.item_label_buf, item->name);
    } else {
        wsprintfA(g_shop_state.item_label_buf, "%s?", item->modifier_name);
    }
    return g_shop_state.item_label_buf;
}

s32 Item_GiveToPlayer(MidgardPlayerStats *stats, const MidgardItemSlot *item)
{
    s32 slot_idx;

    if ((item->flags >> 16) == MIDGARD_ITEM_CATEGORY_GOLD) {
        s32 next_gold = stats->gold + item->price;
        stats->gold = (next_gold < 9999999) ? next_gold : 9999999;
        return -1;
    }

    for (slot_idx = 1; slot_idx < MIDGARD_MAX_INVENTORY_SLOTS; slot_idx++) {
        if (g_inventory_slots[slot_idx].name[0] == '\0') {
            memcpy(&g_inventory_slots[slot_idx], item, sizeof(MidgardItemSlot));
            return slot_idx;
        }
    }
    return 0;
}

u32 Item_ApplyConsumableEffect(MidgardItemSlot *item)
{
    static const char *medallion_choices[2] = { "#Cancel", "#Yes" };
    MidgardComputedStats eff;
    char book_name[80];
    s32 effect_applied = 0;
    s32 i;

    if (lstrcmpiA(item->name, "Drug of Slime") == 0 && g_dungeon_state.current_floor != 0) {
        void *fx_handle = NULL;
        Combat_ClearSlimeTransform();
        SpellFx_SpawnOrUpdateProjectile(&fx_handle, 0);
        D3drm_SetFramePosition(fx_handle, g_player_actor.root_frame, 0.0f, 0.0f, 0.0f);
        effect_applied = 1;
    }

    if (lstrcmpiA(item->name, "Medallion") == 0) {
        if ((g_dungeon_state.current_floor == 0 || g_player_actor.armor_model_state != 2) &&
            g_dungeon_state.current_floor != Dungeon_GetStageFloorIndex(99, 1) &&
            g_dungeon_state.current_floor != Dungeon_GetStageFloorIndex(99, 2) &&
            g_dungeon_state.current_floor != Dungeon_GetStageFloorIndex(11, 1)) {
            MidgardMenuWindow confirm_menu;

            if (g_dungeon_state.current_floor == 0 && g_player_stats.portal_return_floor == 0) {
                Hud_ShowToastMessage(4, g_town_dialogue_strs[49]);
                return 0U;
            }
            memset(&confirm_menu, 0, sizeof(confirm_menu));
            confirm_menu.style = 1;
            confirm_menu.x = g_render_ctx.screen_width / 2;
            confirm_menu.y = g_render_ctx.screen_height / 2;
            confirm_menu.width = g_render_ctx.screen_width / 8;
            confirm_menu.row_height = g_render_ctx.screen_height / 24;
            confirm_menu.item_count = 2;
            confirm_menu.visible_rows = 2;
            confirm_menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
            confirm_menu.labels = medallion_choices;
            confirm_menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Item_OpenUseItemMenu;
            GameMenu_Push(&confirm_menu, &g_shop_state.shop_submenu_open, &g_shop_state.menu_results[0]);
            Hud_ShowToastMessage(
                0,
                (g_dungeon_state.current_floor == 0)
                    ? "Would you like to return back to a previous level with the medallion's power?"
                    : "Would you like to return to the surface with the medallion's power?");
            return 0U;
        }
        Hud_ShowToastMessage(4, g_town_dialogue_strs[49]);
        return 0U;
    }

    Item_ComputeEffectiveStats(&g_player_stats, &eff, NULL, NULL);

    if (item->mp_bonus != 0.0f) {
        f32 next_mp = (f32)g_player_stats.mp + item->mp_bonus;
        f32 clamped = (next_mp < eff.max_mp) ? next_mp : eff.max_mp;
        if (clamped < 1.0f) {
            clamped = 1.0f;
        }
        g_player_stats.mp = (s32)clamped;
        g_player_stats.mp_f = clamped;
        Hud_ShowToastMessage(
            4, g_town_dialogue_strs[(clamped == eff.max_mp) ? 13 : 14]);
        effect_applied = 1;
    }

    if (item->hp_effect != 0) {
        s32 next_hp = g_player_stats.hp + item->hp_effect;
        s32 clamped_hp = (next_hp < eff.max_hp) ? next_hp : eff.max_hp;
        if (clamped_hp < 1) {
            clamped_hp = 1;
        }
        g_player_stats.hp = clamped_hp;
        if (item->hp_effect < 0) {
            Hud_ShowToastMessage(4, "Poison!");
        } else {
            s32 msg_idx = (item->mp_bonus > 0.0f) ? 4 : ((g_player_stats.hp != eff.max_hp) + 11);
            Hud_ShowToastMessage(4, g_town_dialogue_strs[msg_idx]);
        }
        effect_applied = 1;
    }

    if (item->str_bonus > 0) {
        g_player_stats.str += item->str_bonus;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[15], "Strength");
        effect_applied = 1;
    }
    if (item->int_bonus > 0) {
        g_player_stats.intl += item->int_bonus;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[15], "Intelligence");
        effect_applied = 1;
    }
    if (item->agi_bonus > 0) {
        g_player_stats.dex += item->agi_bonus;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[15], "Agility");
        effect_applied = 1;
    }
    if (item->res_bonus > 0) {
        g_player_stats.vit += item->res_bonus;
        Hud_ShowToastMessage(4, g_town_dialogue_strs[15], "Resist");
        effect_applied = 1;
    }

    for (i = 0; i < MIDGARD_SKILL_COUNT; i++) {
        wsprintfA(book_name, "Book of %s", g_skill_names[i]);
        if (lstrcmpiA(item->name, book_name) == 0) {
            s32 req_int = (g_player_stats.skill_xp[i] / 100) * 8 + 8;
            if (g_player_stats.intl < req_int) {
                Hud_ShowToastMessage(4, g_town_dialogue_strs[58], req_int);
                return 0U;
            }
            g_player_stats.skill_xp[i] += 100;
            Hud_ShowToastMessage(4, g_town_dialogue_strs[47], g_skill_names[i]);
            effect_applied = 1;
        }
    }

    if (effect_applied == 0) {
        Hud_ShowToastMessage(4, g_town_dialogue_strs[48]);
        return 0U;
    }
    if ((item->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) != 0U) {
        memset(item, 0, sizeof(MidgardItemSlot));
    }
    return 1U;
}

u32 Item_OpenUseItemMenu(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardVec3f pos;

    (void)menu;
    if (event_code == 3) {
        Hud_ShowToastMessage(0, "");
        if (menu->result_out != NULL && *menu->result_out == 1) {
            if (g_dungeon_state.current_floor == 0) {
                Ui_DrawShadowedGdiText(0U, "c2d", 0, "Now Loading...");
                Dungeon_LoadStage(g_player_stats.portal_return_floor);
            } else {
                if (g_dungeon_state.current_area == 11 || g_dungeon_state.current_area == 99) {
                    Hud_ShowToastMessage(4, "Nothing happened!?");
                    return 0U;
                }
                g_player_stats.portal_return_floor = g_dungeon_state.current_floor;
                D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
                while (pos.y >= 1000.0f) {
                    pos.y -= 1000.0f;
                }
                D3drm_SetFramePosition(g_player_actor.root_frame, NULL, pos.x, pos.y, pos.z);
                Ui_DrawShadowedGdiText(0U, "d2c", 0, "Now Loading...");
                g_town_state.active_building = 0;
                Dungeon_LoadStage(0);
            }
            return 1U;
        }
    }
    return 0U;
}

u32 Item_CanEquipItem(u32 unused_arg, const MidgardComputedStats *stats, const MidgardItemSlot *item)
{
    s32 player_stat = 0;
    s32 req_val;
    u32 category;

    (void)unused_arg;
    if (item->name[0] == '\0') {
        return 1U;
    }
    if (g_player_actor.slime_transform_active != 0 &&
        (item->flags & MIDGARD_ITEM_FLAG_CONSUMABLE) == 0U) {
        return 0U;
    }

    switch (item->req_packed & 0xFFFFU) {
    case 0:
        player_stat = stats->str;
        break;
    case 1:
        player_stat = stats->intl;
        break;
    case 2:
        player_stat = stats->agi;
        break;
    case 3:
        player_stat = stats->res;
        break;
    default:
        break;
    }

    req_val = (s32)(item->req_packed >> 16);
    if (player_stat < req_val) {
        return 0U;
    }

    category = item->flags >> 16;
    if (category < 17U) {
        if (g_class_equip_masks[category] != 0U &&
            ((u32)g_class_equip_masks[category] & (1U << (u32)(stats->profession & 0x1F))) == 0U) {
            return 0U;
        }
    }
    return 1U;
}

u32 Item_LoadItemDat(void)
{
    size_t byte_size = 0U;
    char *raw = Vfs_LoadPackedAsset(Vfs_FormatAssetPath(MIDGARD_ASSET_DIRECT_NAME, "item.dat"), &byte_size);

    g_shop_state.loaded_item_defs = (MidgardItemDef *)raw;
    if (g_shop_state.loaded_item_defs == NULL) {
        return 0U;
    }
    if ((byte_size % sizeof(MidgardItemDef)) != 0U) {
        return 0U;
    }
    g_item_def_count = (s32)(byte_size / sizeof(MidgardItemDef));
    return 1U;
}

void Item_WeaponFrameResetCallback(M_IDirect3DRMFrame *frame, void *parent_frame)
{
    D3drm_SetFramePosition(frame, parent_frame, 0.0f, 0.0f, 0.0f);
    D3drm_SetFrameOrientation(frame, parent_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
}

void Item_WeaponLoadTextureCallback(const char *tex_name, void *context_arg, M_IDirect3DRMTexture **out_tex)
{
    const char *path = Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, tex_name);
    (void)context_arg;
    D3drm_LoadCachedTexture(out_tex, path);
}

s32 Item_BindWeaponEdgeHiltFrameCallback(M_IDirect3DRMFrame *frame, void *ctx)
{
    MidgardPlayerActor *actor = ctx;
    char full_name[80];
    const char *suffix;
    u32 remaining;
    s32 prefix_len;

    wsprintfA(full_name, "%d_", actor->actor_anim_slot);
    prefix_len = lstrlenA(full_name);
    remaining = (u32)(80 - prefix_len);
    frame->lpVtbl->GetName(frame, &remaining, full_name + prefix_len);

    suffix = full_name + prefix_len;
    while (*suffix != '\0' && *suffix != '_') {
        suffix = CharNextA(suffix);
    }
    if (*suffix != '\0') {
        suffix++;
    }

    if (lstrcmpiA(suffix, "Edge01") == 0) {
        actor->edge01_frame = frame;
    }
    if (lstrcmpiA(suffix, "Hilt01") == 0) {
        actor->hilt01_frame = frame;
    }
    if (lstrcmpiA(suffix, "Edge02") == 0) {
        actor->edge02_frame = frame;
    }
    if (lstrcmpiA(suffix, "Hilt02") == 0) {
        actor->hilt02_frame = frame;
    }
    frame->lpVtbl->SetAppData(frame, (M_DWORD)prefix_len);
    return 1;
}

s32 Item_BindShieldFrameCallback(M_IDirect3DRMFrame *unused_frame, void *visual, void *ctx)
{
    MidgardPlayerActor *actor = ctx;
    M_IDirect3DRMFrame *vis_frame = visual;
    char full_name[80];
    u32 remaining;
    s32 prefix_len;

    (void)unused_frame;
    wsprintfA(full_name, "%d_", actor->actor_anim_slot);
    prefix_len = lstrlenA(full_name);
    remaining = (u32)(80 - prefix_len);
    vis_frame->lpVtbl->GetName(vis_frame, &remaining, full_name + prefix_len);
    vis_frame->lpVtbl->SetAppData(vis_frame, (M_DWORD)prefix_len);
    return 1;
}

u32 Item_AttachEquipmentVisual(MidgardPlayerActor *actor, const MidgardItemSlot *item, s32 slot_kind)
{
    M_IDirect3DRMFrame **slot_frame_ref = NULL;
    M_IDirect3DRMFrame **left_frame_ref = NULL;
    M_IDirect3DRMFrame *hand_frame;
    MidgardPlayerStats *owner_stats = actor->anim_header;
    char mesh_name[64];
    u32 i;
    u32 category = item->flags >> 16;

    if (slot_kind == 0) {
        slot_frame_ref = &actor->weapon_attach_frame;
        hand_frame = actor->palm_left;
    } else if (slot_kind == 1) {
        slot_frame_ref = &actor->shield_attach_frame;
        hand_frame = actor->palm_right;
    } else {
        return 0U;
    }

    if (actor->dual_weapon_flag != 0 && actor->shield_attach_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->shield_attach_frame);
    }
    if (*slot_frame_ref != NULL) {
        D3drm_DetachAndReleaseFrame(slot_frame_ref);
    }
    if (actor->weapon_trail_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->weapon_trail_frame);
    }
    if (owner_stats != NULL && owner_stats->profession == 5) {
        actor->dual_weapon_flag = 0;
    }

    if (slot_kind == 0) {
        actor->edge02_frame = NULL;
        actor->edge01_frame = NULL;
        actor->hilt02_frame = NULL;
        actor->hilt01_frame = NULL;
        for (i = 0U; i < actor->trail_count; i++) {
            MidgardWeaponTrailEntry *entry = &actor->trail_entries[i];
            if (entry->trail_def->bone_idx < 0) {
                if ((entry->sfx_bufs[0] != NULL || entry->sfx_bufs[1] != NULL) &&
                    entry->attach_frame != NULL) {
                    entry->attach_frame = NULL;
                }
            }
        }
    }

    if (item->name[0] == '\0' || item->model_name[0] == '@') {
        return 1U;
    }

    lstrcpyA(mesh_name, item->model_name);
    if ((item->flags & MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U && (category == 0U || category == 1U)) {
        lstrcatA(mesh_name, "r");
    }

    if (D3drm_LoadFrameHierarchy(
            slot_frame_ref,
            Vfs_FormatAssetPath(MIDGARD_ASSET_ITEM_MESH, mesh_name),
            Item_WeaponLoadTextureCallback, NULL) != 0) {
        return 0U;
    }
    if ((*slot_frame_ref)->lpVtbl->AddMoveCallback(
            *slot_frame_ref, (void *)Item_WeaponFrameResetCallback, hand_frame) != 0) {
        return 0U;
    }

    actor->dual_weapon_flag = 0;
    if ((item->flags & MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U && (category == 0U || category == 1U)) {
        s32 len = lstrlenA(mesh_name);
        left_frame_ref = &actor->shield_attach_frame;
        if (len > 0) {
            mesh_name[len - 1] = 'l';
        }
        if (D3drm_LoadFrameHierarchy(
                left_frame_ref,
                Vfs_FormatAssetPath(MIDGARD_ASSET_ITEM_MESH, mesh_name),
                Item_WeaponLoadTextureCallback, NULL) != 0) {
            return 0U;
        }
        if ((*left_frame_ref)->lpVtbl->AddMoveCallback(
                *left_frame_ref, (void *)Item_WeaponFrameResetCallback, actor->palm_right) != 0) {
            return 0U;
        }
        actor->dual_weapon_flag = 1;
    }

    if (slot_kind == 0) {
        D3drm_WalkFrameHierarchy(
            *slot_frame_ref, actor,
            Item_BindWeaponEdgeHiltFrameCallback,
            Item_BindShieldFrameCallback);
        if (left_frame_ref != NULL && *left_frame_ref != NULL) {
            D3drm_WalkFrameHierarchy(
                *left_frame_ref, actor,
                Item_BindWeaponEdgeHiltFrameCallback,
                Item_BindShieldFrameCallback);
        }
        for (i = 0U; i < actor->trail_count; i++) {
            MidgardWeaponTrailEntry *entry = &actor->trail_entries[i];
            if (entry->trail_def->bone_idx < 0) {
                entry->attach_frame = (entry->trail_def->bone_idx == -1)
                    ? actor->edge01_frame
                    : actor->edge02_frame;
            }
        }
    }
    return 1U;
}

void Item_DetachEquipmentVisual(MidgardPlayerActor *actor, s32 slot_kind)
{
    MidgardItemSlot empty;

    memset(&empty, 0, sizeof(empty));
    Item_AttachEquipmentVisual(actor, &empty, slot_kind);
}

s32 Item_HasWeaponEquipped(void)
{
    s32 weapon_slot = g_player_stats.equipped_slots[0];

    if (weapon_slot == 0) {
        return 0;
    }
    if (g_player_stats.profession < 0) {
        return 0;
    }
    if (g_player_stats.profession < 4) {
        return ((g_inventory_slots[weapon_slot].flags & MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U) ? 1 : 0;
    }
    if (g_player_stats.profession == 4) {
        return ((g_inventory_slots[weapon_slot].flags >> 16) != 0U) ? 1 : 0;
    }
    return 0;
}

void Item_OpenInventoryMenu(s32 *active_flag_out)
{
    MidgardMenuWindow equip_menu;

    memset(&equip_menu, 0, sizeof(equip_menu));
    equip_menu.style = 1;
    equip_menu.item_count = 8;
    equip_menu.visible_rows = 8;
    equip_menu.highlight_color = M_COLOR_UI_PANEL_ALPHA;
    equip_menu.render_cb = (s32 (*)(MidgardMenuWindow *, f32))Equip_RenderInventoryMenu;
    equip_menu.event_cb = (s32 (*)(MidgardMenuWindow *, s32))Equip_HandleMainMenuEvent;
    equip_menu.user_tag = -1;
    GameMenu_Push(&equip_menu, active_flag_out, &g_shop_state.item_menu_open);
}
