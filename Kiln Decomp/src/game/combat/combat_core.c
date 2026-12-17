/* Combat encounter animation state, melee/spell hit evaluation, guard/evade and targeting. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "combat/combat_core.h"
#include "render/d3drm_scene.h"
#include "player/player_magic.h"
#include "core/game_loop.h"
#include "gameplay/item_system.h"
#include "vfs/pak_loader.h"
#include "dungeon/dungeon_loader.h"
#include "actors/spell_effects.h"
#include "actors/actor_ai.h"
#include "ui/hud_panels.h"
#include "ui/title_char_create.h"
#include "core/story_events.h"
#include "audio/dsound_sfx.h"
#include "app/win_main.h"

void Combat_InitEncounterState(void *actor_slot, s32 anim_id, f32 blend_or_time)
{
    MidgardPlayerActor *actor = actor_slot;
    const MidgardAnmAnimDef *anim;
    f32 move_speed;

    if (g_app_state.player_cam_frame != NULL &&
        actor == &g_player_actor &&
        anim_id == 0 &&
        actor->input_block_flag == 0) {
        g_app_state.camera_smooth_frames = 30;
        D3drm_SetFrameRotation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            0.0f, 0.0f, 0.0f, 0.0f);
        D3drm_SetFrameOrientation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            g_app_state.camera_dir.x, g_app_state.camera_dir.y, g_app_state.camera_dir.z,
            g_app_state.camera_up.x, g_app_state.camera_up.y, g_app_state.camera_up.z);
    }

    anim = &actor->anm_data->anim_defs[anim_id];
    if (anim->start_frame == 0U && anim->end_frame == 0U) {
        anim_id = 0;
        anim = &actor->anm_data->anim_defs[0];
    }

    if (anim_id == 0) {
        actor->last_hit_ctx = NULL;
        actor->action_locked_flag = 0;
        actor->combo_step = 0;
        actor->combo_window_flags = 0U;
        actor->body_anim_flags &= ~0xFU;
    }

    actor->anim_phase = (f32)anim->start_frame + blend_or_time;
    actor->current_anim_id = anim_id;
    actor->next_idle_anim = anim_id;

    switch (anim_id) {
    case 0x3C:
    case 0x3D:
    case 0x3F:
    case 0x40:
    case 0x42:
    case 0x43:
        break;
    case 0x50:
    case 0x52:
        if (actor == &g_player_actor) {
            D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFrameOrientation(
                g_app_state.player_cam_frame, g_player_actor.root_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            g_app_state.player_cam_frame->lpVtbl->AddRotation(
                g_app_state.player_cam_frame, 1U, 1.0f, 0.0f, 0.0f, 1.4835298f);
            g_app_state.camera_offset.z = -50.0f;
            g_app_state.camera_smooth_frames = 600;
            Player_SaveProfileDat();
            GameMenu_OpenRestoreMenu(NULL);
        }
        /* fall through to apply knock/death velocity when not overriding NPC motion */
        move_speed = (f32)anim->move_speed_cm / 100.0f;
        D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        D3drm_SetFrameVelocity(actor->root_frame, actor->root_frame, 0.0f, 0.0f, move_speed, 0);
        break;
    default:
        move_speed = (f32)anim->move_speed_cm / 100.0f;
        D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        D3drm_SetFrameVelocity(actor->root_frame, actor->root_frame, 0.0f, 0.0f, move_speed, 0);
        break;
    }
}

s32 Combat_GetPlayerMaxHp(void)
{
    s32 total = 0;
    s32 lv = 0;

    while (lv < g_player_stats.level) {
        lv++;
        total += 100 + lv * 10;
    }
    return total;
}

void Combat_ClearSlimeTransform(void)
{
    MidgardPlayerActor tmp_actor;
    MidgardVec3f pos;
    MidgardVec3f dir;
    MidgardVec3f up;
    s32 slot;

    if (g_companion_actor.root_frame == NULL) {
        return;
    }

    if (g_player_actor.shadow_attach_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_player_actor.shadow_attach_frame);
    }

    g_player_actor.slime_transform_active = (g_player_actor.slime_transform_active == 0) ? 1 : 0;
    Item_AttachEquipmentVisual(&g_player_actor, &g_inventory_slots[0], 0);
    Item_AttachEquipmentVisual(&g_player_actor, &g_inventory_slots[0], 1);

    D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &pos);
    D3drm_GetFrameOrientation(g_player_actor.root_frame, NULL, &dir, &up);

    tmp_actor = g_player_actor;
    g_player_actor = g_companion_actor;
    g_companion_actor = tmp_actor;

    D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFrameVelocity(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFramePosition(g_player_actor.root_frame, NULL, pos.x, pos.y, pos.z);
    D3drm_SetFrameOrientation(
        g_player_actor.root_frame, NULL,
        dir.x, dir.y, dir.z, up.x, up.y, up.z);

    g_player_actor.active_flag = 1;
    g_companion_actor.active_flag = 0;
    DungeonLoad_UpdateColliderFrame(g_player_actor.collider_handle, g_player_actor.root_frame);

    if (g_player_actor.slime_transform_active != 0) {
        Item_DetachEquipmentVisual(&g_player_actor, 0);
        Item_DetachEquipmentVisual(&g_player_actor, 1);
        for (slot = 0; slot < 6; slot++) {
            g_player_stats.equipped_slots[slot] = 0;
        }
    }

    if (g_app_state.player_cam_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_app_state.player_cam_frame);
    }
    D3drm_CreateFrame(&g_app_state.player_cam_frame, g_player_actor.root_frame);
    D3drm_SetFramePosition(g_app_state.player_cam_frame, g_player_actor.head_frame, 0.0f, 0.0f, -4.0f);
    D3drm_SetFrameOrientation(
        g_app_state.player_cam_frame, g_player_actor.root_frame,
        g_app_state.camera_dir.x, g_app_state.camera_dir.y, g_app_state.camera_dir.z,
        g_app_state.camera_up.x, g_app_state.camera_up.y, g_app_state.camera_up.z);
}

u32 Combat_ProcessHitTarget(void *target_actor, void *hit_ctx, void *hit_pos)
{
    MidgardPlayerActor *attacker = target_actor;
    MidgardWeaponTrailEntry *trail = hit_ctx;
    const MidgardVec3f *override_pos = hit_pos;
    u32 any_hit = 0U;
    s32 i;

    if (g_player_actor.input_block_flag != 0) {
        return 0U;
    }

    if (attacker != &g_player_actor) {
        any_hit = Combat_UpdateActiveBattle(attacker, &g_player_actor, trail, override_pos);
        if (trail->hit_registered != 0) {
            return 1U;
        }
    }

    for (i = 0; i < MIDGARD_ANM_CACHE_COUNT; i++) {
        MidgardPlayerActor *npc_actor = &g_town_npcs[i].actor;
        if (npc_actor->active_flag != 0 &&
            npc_actor->root_frame != NULL &&
            npc_actor != attacker) {
            any_hit |= Combat_UpdateActiveBattle(attacker, npc_actor, trail, override_pos);
            if (trail->hit_registered != 0) {
                return 1U;
            }
        }
    }
    return any_hit;
}

static M_IDirect3DRMFrame *Combat_SelectNearestHitZone(
    MidgardPlayerActor *defender, const MidgardAnmTrailDef *trail_def,
    const MidgardVec3f *strike_pos, u32 *out_zone)
{
    M_IDirect3DRMFrame *hit_frame = NULL;
    f32 best_dist = (f32)trail_def->hit_radius;
    u32 skip_zone = trail_def->zone_and_flags >> 16;
    u32 hit_zone = 0xFFFFFFFFU;
    f32 d;

    if (skip_zone != 0xFFFFFFFFU) {
        d = Combat_CalcVectorDistance(defender->head_frame, strike_pos);
        if (d < best_dist) {
            hit_frame = defender->head_frame;
            hit_zone = 1U;
            best_dist = d;
        }
    }
    if (skip_zone != hit_zone) {
        d = Combat_CalcVectorDistance(defender->body_frame, strike_pos);
        if (d < best_dist) {
            hit_frame = defender->body_frame;
            hit_zone = 2U;
            best_dist = d;
        }
    }
    if (skip_zone != hit_zone) {
        d = Combat_CalcVectorDistance(defender->bust_frame, strike_pos);
        if (d < best_dist) {
            hit_frame = defender->bust_frame;
            hit_zone = 2U;
            best_dist = d;
        }
    }
    if (skip_zone != hit_zone) {
        d = Combat_CalcVectorDistance(defender->foot_right, strike_pos);
        if (d < best_dist) {
            hit_frame = defender->knee_right;
            hit_zone = 3U;
            best_dist = d;
        }
    }
    if (skip_zone != hit_zone) {
        d = Combat_CalcVectorDistance(defender->foot_left, strike_pos);
        if (d < best_dist) {
            hit_frame = defender->knee_left;
            hit_zone = 3U;
        }
    }

    *out_zone = hit_zone;
    return hit_frame;
}

static s32 Combat_AngleToStrikeSector(f32 rel_angle)
{
    if (rel_angle >= -0.7853982f && rel_angle <= 0.7853982f) {
        return 3; /* front */
    }
    if (rel_angle > 0.7853982f && rel_angle < 2.3561945f) {
        return 1; /* left */
    }
    if (rel_angle < -0.7853982f && rel_angle > -2.3561945f) {
        return 2; /* right */
    }
    return 4;     /* rear */
}

static void Combat_TriggerNpcBossDeathEvents(MidgardPlayerStats *defender_stats)
{
    if (lstrcmpiA(defender_stats->profession_title, "knight") == 0) {
        s32 i;
        if (g_player_actor.slime_transform_active != 0) {
            Combat_ClearSlimeTransform();
        }
        D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
        for (i = 0; i < MIDGARD_ANM_CACHE_COUNT; i++) {
            if (g_town_npcs[i].actor.root_frame != NULL) {
                D3drm_SetFrameVelocity(
                    g_town_npcs[i].actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
                D3drm_SetFrameRotation(
                    g_town_npcs[i].actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
                Combat_InitEncounterState(&g_town_npcs[i].actor, 0, 0.0f);
            }
        }
        defender_stats->hp = 1;
        g_town_npcs[0].actor.body_anim_flags &= ~0xFU;
        g_app_state.camera_smooth_frames = 30;
        D3drm_SetFrameRotation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            0.0f, 0.0f, 0.0f, 0.0f);
        D3drm_SetFrameOrientation(
            g_app_state.player_cam_frame, g_player_actor.root_frame,
            g_app_state.camera_dir.x, g_app_state.camera_dir.y, g_app_state.camera_dir.z,
            g_app_state.camera_up.x, g_app_state.camera_up.y, g_app_state.camera_up.z);
        g_player_actor.next_idle_anim = 0x2D;
        g_player_actor.input_block_flag = 1;
        Combat_InitEncounterState(&g_player_actor, 0x17, 0.0f);
        Title_OpenBossDialogSequence(NULL, NULL);
    }

    if (lstrcmpiA(defender_stats->profession_title, "dragon") == 0) {
        if (g_player_actor.slime_transform_active != 0) {
            Combat_ClearSlimeTransform();
        }
        Title_OpenGameOverSequence(NULL);
    }

    if (lstrcmpiA(defender_stats->profession_title, "LastBoss") == 0) {
        if (g_player_actor.slime_transform_active != 0) {
            Combat_ClearSlimeTransform();
        }
        Story_StartFinalBossIntro(NULL);
    }
}

u32 Combat_UpdateActiveBattle(
    MidgardPlayerActor *attacker, MidgardPlayerActor *defender,
    MidgardWeaponTrailEntry *trail, const MidgardVec3f *override_pos)
{
    static const s32 hit_dir_table[16] = {
        4, 3, 1, 2,
        3, 4, 2, 1,
        1, 2, 3, 4,
        2, 1, 4, 3
    };
    const MidgardAnmTrailDef *trail_def = trail->trail_def;
    u32 is_magic = ((trail_def->zone_and_flags >> 16) == 0U) ? 1U : 0U;
    MidgardVec3f strike_pos;
    M_IDirect3DRMFrame *hit_frame;
    u32 hit_zone = 0U;
    u32 defender_state;
    MidgardVec3f def_pos;
    MidgardVec3f strike_vec;
    MidgardComputedStats atk_eff;
    MidgardComputedStats def_eff;
    s32 atk_dmg = 0;
    s32 def_ac = 0;
    MidgardPlayerStats *defender_stats = defender->anim_header;
    MidgardPlayerStats *attacker_stats = attacker->anim_header;
    s32 strike_sector;
    s32 hit_chance;
    s32 block_chance;
    s32 damage = 0;
    s32 hit_anim = 0;
    M_IDirect3DRMFrame *fx_frame = NULL;
    s32 sfx_slot;

    if (defender->last_hit_ctx == trail) {
        return 0U;
    }
    defender_state = defender->body_anim_flags & 0xFU;
    if (defender_state == 9U || defender_state == 0xBU) {
        return 0U;
    }
    if (attacker != &g_player_actor && defender != &g_player_actor) {
        return 0U;
    }

    if (override_pos == NULL) {
        D3drm_GetFramePosition(trail->attach_frame, NULL, &strike_pos);
    } else {
        strike_pos = *override_pos;
    }

    hit_frame = Combat_SelectNearestHitZone(defender, trail_def, &strike_pos, &hit_zone);
    if (hit_frame == NULL) {
        return 0U;
    }

    D3drm_GetFramePosition(trail->attach_frame, NULL, &strike_pos);
    D3drm_SetFrameRotation(defender->root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    D3drm_GetFramePosition(trail->attach_frame, defender->root_frame, &strike_vec);
    strike_sector = Combat_AngleToStrikeSector((f32)atan2((double)strike_vec.x, (double)strike_vec.z));

    Item_ComputeEffectiveStats(attacker_stats, &atk_eff, &atk_dmg, NULL);
    Item_ComputeEffectiveStats(defender_stats, &def_eff, NULL, &def_ac);

    if (defender->action_locked_flag == 0) {
        s32 roll;
        s32 crit_cap;

        if (is_magic == 0U) {
            s32 val = ((((atk_eff.agi + 1) * 50) / (def_eff.agi + 1)) * 3) /
                      ((strike_sector == 3) + 2);
            hit_chance = (val < 101) ? val : 100;
        } else {
            s32 val = ((((atk_eff.intl + 1) * 50) / (def_eff.res + 1)) * 6) /
                      ((strike_sector == 3) + 2);
            hit_chance = (val < 101) ? val : 100;
        }
        crit_cap = ((hit_chance * 3) / 2 < 101) ? ((hit_chance * 3) / 2) : 100;
        block_chance = ((100 - hit_chance) * crit_cap) / 100;
        roll = Util_NextRandomRange(100);

        if (g_combat_cheat_mode == 1) {
            hit_chance = 100;
            block_chance = 0;
        } else if (g_combat_cheat_mode == 2) {
            hit_chance = 0;
            block_chance = 100;
        }

        if (attacker->barrier_timer == 300.0f) {
            hit_chance = 100;
            block_chance = 0;
        }

        if (defender == &g_player_actor &&
            strike_sector == 3 &&
            roll >= hit_chance + block_chance) {
            u32 evade_dir = Combat_FindEvadeDirection(&g_player_actor, 1);
            if (evade_dir != 0U) {
                s32 evade_anim = 0;
                if (evade_dir == 1U) {
                    evade_anim = 0x59;
                } else if (evade_dir == 2U) {
                    evade_anim = 0x5C;
                } else if (evade_dir == 4U) {
                    evade_anim = 0x5F;
                }
                Combat_InitEncounterState(defender, evade_anim, 0.0f);
                g_player_actor.body_anim_flags = (g_player_actor.body_anim_flags & ~0xFU) | 7U;
                g_player_actor.action_locked_flag = 1;
                g_player_actor.last_hit_ctx = trail;
                return 0U;
            }
        }

        if (strike_sector == 4 || roll < hit_chance) {
            damage = 1;
        }
    } else {
        damage = 1;
    }

    if (is_magic == 0U &&
        defender == &g_player_actor &&
        strike_sector != 4 &&
        g_player_actor.barrier_type == 3 &&
        g_player_actor.spell_power_level != 0) {
        g_player_actor.spell_power_level--;
        if (g_player_actor.spell_power_level == 0) {
            SpellFx_SpawnRadialBurst(&fx_frame, 0);
        } else {
            SpellFx_SpawnShockwaveRing(&fx_frame, 0);
        }
        damage = 0;
    }

    if (is_magic != 0U &&
        defender == &g_player_actor &&
        strike_sector != 4 &&
        g_player_actor.barrier_type == 4 &&
        g_player_actor.spell_power_level != 0) {
        g_player_actor.spell_power_level--;
        if (g_player_actor.spell_power_level == 0) {
            SpellFx_SpawnRadialBurst(&fx_frame, 0);
        } else {
            SpellFx_SpawnShockwaveRing(&fx_frame, 0);
        }
        damage = 0;
    }

    if (fx_frame != NULL) {
        MidgardVec3f atk_pos;
        MidgardVec3f delta_vec;
        f32 inv_dist;
        D3drm_GetFramePosition(hit_frame, NULL, &def_pos);
        D3drm_GetFramePosition(attacker->root_frame, NULL, &atk_pos);
        D3DRMVectorSubtract(&delta_vec, &atk_pos, &def_pos);
        D3drm_SetFrameOrientation(fx_frame, NULL, delta_vec.x, 0.0f, delta_vec.z, 0.0f, 1.0f, 0.0f);
        if (defender->spell_power_level == 0) {
            D3drm_SetFrameVelocity(fx_frame, fx_frame, 0.0f, 0.0f, -0.2f, 0);
        }
        inv_dist = D3DRMVectorModulus(&delta_vec);
        D3drm_SetFramePosition(
            fx_frame, NULL,
            (delta_vec.x * 4.0f) / inv_dist + def_pos.x,
            (delta_vec.y * 4.0f) / inv_dist + def_pos.y,
            (delta_vec.z * 4.0f) / inv_dist + def_pos.z);
    }

    if (damage > 0) {
        u32 knockdown_bit = ((trail_def->zone_and_flags & 4U) != 0U) ? 1U : 0U;
        s32 base_row;
        s32 scaled_atk;
        s32 net;

        defender->combo_window_flags |= knockdown_bit;
        if (hit_zone == 1U) {
            base_row = (defender->combo_window_flags != 0U) ? 0x17 : 0x0B;
        } else if (hit_zone == 2U) {
            base_row = (defender->combo_window_flags != 0U) ? 0x1B : 0x0F;
        } else {
            base_row = (defender->combo_window_flags != 0U) ? 0x1F : 0x13;
        }
        hit_anim = (base_row - 1) + hit_dir_table[(trail_def->zone_and_flags % 4U) * 4U + (u32)strike_sector];

        scaled_atk = (atk_dmg * trail_def->damage_pct) / 100;
        if (attacker->barrier_timer > 0.0f) {
            s32 pct = (s32)attacker->barrier_timer;
            scaled_atk += (pct * scaled_atk) / 200;
        }

        if (is_magic == 0U) {
            net = (scaled_atk + (atk_eff.str >> 2)) * 2 - (def_ac + (def_eff.agi >> 2));
            damage = (net < 0) ? 0 : (net >> 2);
        } else {
            net = (scaled_atk + (atk_eff.intl >> 2)) * 2 - (def_ac + (def_eff.res >> 2));
            damage = (net < 0) ? 0 : (net >> 2);
        }

        if (damage == 0 && strike_sector == 4) {
            damage = 1;
        }
    }

    if (defender == &g_player_actor &&
        g_player_actor.slime_transform_active == 0 &&
        trail_def->effect_kind == 0x69 &&
        Util_NextRandomRange(100) < 20) {
        if (hit_zone == 1U) {
            hit_anim = 0x17;
        } else if (hit_zone == 2U) {
            hit_anim = 0x1B;
        } else if (hit_zone == 3U) {
            hit_anim = 0x1F;
        }
        Combat_ClearSlimeTransform();
    }

    if (damage > 0) {
        Combat_InitEncounterState(defender, hit_anim, 0.0f);
    } else {
        if (strike_sector == 1) {
            hit_anim = 0x3E;
        } else if (strike_sector == 2) {
            hit_anim = 0x41;
        } else if (strike_sector == 3) {
            hit_anim = 0x3B;
        }
        Combat_InitEncounterState(defender, hit_anim, 0.0f);
        D3drm_GetFramePosition(defender->root_frame, NULL, &def_pos);
        D3drm_GetFramePosition(attacker->root_frame, NULL, &strike_vec);
        D3DRMVectorSubtract(&strike_vec, &strike_vec, &def_pos);
        D3drm_SetFrameOrientation(
            defender->root_frame, NULL, strike_vec.x, 0.0f, strike_vec.z, 0.0f, 1.0f, 0.0f);
        defender->body_anim_flags = (defender->body_anim_flags & ~0xFU) | 6U;
    }

    defender_stats->hp = (defender_stats->hp - damage < 0) ? 0 : (defender_stats->hp - damage);
    if (defender != &g_player_actor) {
        g_enemy_hud_max_hp = defender_stats->max_hp;
        g_enemy_hud_hp = defender_stats->hp;
        g_enemy_hud_timer = 4.0f;
    }

    if (defender_stats->hp == 0) {
        defender->body_anim_flags = (defender->body_anim_flags & ~0xFU) | 9U;
        defender->next_idle_anim = (defender->combo_window_flags != 0U) ? 0x52 : 0x50;

        if (attacker == &g_player_actor) {
            s32 exp_gain = defender_stats->exp;
            if (defender_stats->level < g_player_stats.level) {
                exp_gain = exp_gain / (g_player_stats.level - defender_stats->level) + 1;
            }
            if (g_player_stats.level < defender_stats->level) {
                exp_gain = (((defender_stats->level - g_player_stats.level) * 2 + 10) * exp_gain) / 10;
            }
            g_player_stats.exp += exp_gain;
            if (Combat_GetPlayerMaxHp() <= g_player_stats.exp) {
                Player_ApplyClassStats(NULL, &g_player_stats, 1, 0);
                Hud_ShowToastMessage(4, g_town_dialogue_strs[27]);
            }
        }

        if (lstrcmpiA(defender_stats->profession_title, "knight") == 0) {
            Combat_TriggerNpcBossDeathEvents(defender_stats);
            Combat_InitEncounterState(defender, 0x16 + hit_zone * 4, 0.0f);
            /* Preserve exact anim index per hit_zone */
            if (hit_zone == 1U) {
                hit_anim = 0x17;
            } else if (hit_zone == 2U) {
                hit_anim = 0x1B;
            } else if (hit_zone == 3U) {
                hit_anim = 0x1F;
            }
            Combat_InitEncounterState(defender, hit_anim, 0.0f);
        } else if (lstrcmpiA(defender_stats->profession_title, "dragon") == 0 ||
                   lstrcmpiA(defender_stats->profession_title, "LastBoss") == 0) {
            Combat_TriggerNpcBossDeathEvents(defender_stats);
        }
    }

    /* Apply knockback + attacker follow-through impulse */
    {
        f32 def_spd = (f32)defender->anm_data->anim_defs[hit_anim].move_speed_cm / 100.0f;
        MidgardVec3f cur_atk;
        MidgardVec3f cur_def;
        MidgardVec3f kb;
        MidgardVec3f kb_rot;
        MidgardVec3f extra_vel = { 0.0f, 0.0f, 0.0f };
        f32 dist;

        D3drm_GetFramePosition(attacker->root_frame, NULL, &cur_atk);
        D3drm_GetFramePosition(defender->root_frame, NULL, &cur_def);
        D3DRMVectorSubtract(&kb, &cur_def, &cur_atk);
        kb.y = 0.0f;
        dist = D3DRMVectorModulus(&kb);
        kb.x = (kb.x / dist) * def_spd;
        kb.z = (kb.z / dist) * def_spd;

        switch (trail_def->zone_and_flags % 4U) {
        case 0U:
            kb_rot.x = kb.z;
            kb_rot.y = kb.y;
            kb_rot.z = -kb.x;
            break;
        case 1U:
            kb_rot.x = -kb.z;
            kb_rot.y = kb.y;
            kb_rot.z = kb.x;
            break;
        default:
            kb_rot = kb;
            break;
        }

        if (is_magic == 0U) {
            u32 idx = 0U;
            f32 atk_spd = 0.0f;
            while (idx < attacker->anm_data->anim_count &&
                   (attacker->anim_phase < (f32)attacker->anm_data->anim_defs[idx].start_frame ||
                    (f32)attacker->anm_data->anim_defs[idx].end_frame < attacker->anim_phase)) {
                idx++;
            }
            if (idx < attacker->anm_data->anim_count) {
                atk_spd = (f32)attacker->anm_data->anim_defs[idx].move_speed_cm / 100.0f;
            }
            D3drm_GetFrameOrientation(attacker->root_frame, NULL, &extra_vel, NULL);
            extra_vel.x *= atk_spd;
            extra_vel.y = 0.0f;
            extra_vel.z *= atk_spd;
        } else {
            D3drm_GetFrameVelocity(trail->attach_frame, NULL, &extra_vel, 0);
        }

        D3DRMVectorAdd(&kb, &kb_rot, &extra_vel);
        D3drm_SetFrameVelocity(defender->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        D3drm_SetFrameVelocity(defender->root_frame, NULL, kb.x, kb.y, kb.z, 0);

        sfx_slot = (damage < 1) ? 1 : 0;
        if (g_sfx_volume_enabled != 0 &&
            is_magic == 0U &&
            trail->sfx_bufs[sfx_slot] != NULL &&
            trail->attach_frame != NULL) {
            void *ppv = NULL;
            f32 min_d = (trail_def->sfx_min_dist >= 0.1f) ? trail_def->sfx_min_dist : 0.1f;

            trail->sfx_bufs[sfx_slot]->lpVtbl->QueryInterface(
                trail->sfx_bufs[sfx_slot], &M_IID_IDirectSound3DBuffer, &ppv);
            trail->sfx_3d_bufs[sfx_slot] = ppv;
            trail->sfx_3d_bufs[sfx_slot]->lpVtbl->SetMinDistance(
                trail->sfx_3d_bufs[sfx_slot], min_d, 0U);
            if (trail_def->sfx_max_dist > 0.0f) {
                trail->sfx_3d_bufs[sfx_slot]->lpVtbl->SetMaxDistance(
                    trail->sfx_3d_bufs[sfx_slot], trail_def->sfx_max_dist, 0U);
            }
            if ((trail_def->zone_and_flags >> 16) != 0U) {
                trail->attach_frame->lpVtbl->AddMoveCallback(
                    trail->attach_frame, (void *)Combat_HitSoundFollowMoveCallback, trail);
                Audio_Update3DBufferFromFrame(trail->sfx_3d_bufs[sfx_slot], trail->attach_frame, 0U);
            }
            App_QueueSfxPlayback(trail->sfx_bufs[sfx_slot], &trail->sfx_playing_flags[sfx_slot]);
        }

        fx_frame = NULL;
        if (Actor_SpawnParticleBurst(&fx_frame, trail_def->particle_presets[sfx_slot]) != 0U) {
            D3drm_SetFramePosition(fx_frame, NULL, kb_rot.x, kb_rot.y, kb_rot.z);
            D3drm_SetFrameVelocity(fx_frame, NULL, kb.x / 2.0f, kb.y / 2.0f, kb.z / 2.0f, 0);
        }

        if (trail_def->effect_kind == 10) {
            MidgardVec3f dir_v;
            MidgardVec3f up_v;
            MidgardVec3f vel_v;
            M_IDirect3DRMFrame *src_f = (is_magic == 0U) ? attacker->root_frame : trail->attach_frame;

            fx_frame = NULL;
            SpellFx_SpawnShockwaveRing(&fx_frame, 0);
            D3drm_SetFramePosition(fx_frame, NULL, kb_rot.x, kb_rot.y, kb_rot.z);
            D3drm_GetFrameOrientation(src_f, NULL, &dir_v, &up_v);
            D3drm_SetFrameOrientation(
                fx_frame, NULL, dir_v.x, dir_v.y, dir_v.z, up_v.x, up_v.y, up_v.z);
            D3drm_GetFrameVelocity(trail->attach_frame, NULL, &vel_v, 0);
            D3drm_SetFrameVelocity(fx_frame, NULL, vel_v.x / 8.0f, vel_v.y / 8.0f, vel_v.z / 8.0f, 0);
        }
    }

    defender->action_locked_flag = 1;
    defender->last_hit_ctx = trail;
    attacker->combo_step = 1;
    if ((trail_def->zone_and_flags & 4U) == 0U) {
        trail->hit_registered = 1;
    }

    if (attacker == &g_player_actor &&
        g_player_actor.input_block_flag == 0 &&
        trail_def->cam_turn_cdeg != 0) {
        D3drm_SetFrameRotation(
            g_app_state.player_cam_frame, NULL,
            0.0f, 1.0f, 0.0f,
            (((f32)trail_def->cam_turn_cdeg / 100.0f) * 3.1415927f) / 180.0f);
        g_app_state.camera_smooth_frames >>= 1;
    }
    return 1U;
}

u32 Combat_FindEvadeDirection(MidgardPlayerActor *actor, s32 allow_back)
{
    u32 chosen = 0U;
    u32 dir_idx;

    for (dir_idx = 1U; dir_idx <= 4U; dir_idx++) {
        MidgardVec3f local_probe = { 0.0f, 0.0f, 0.0f };
        MidgardVec3f world_target;
        MidgardVec3f from_pos;
        MidgardVec3f hit_pos_out;

        if (allow_back == 0 && dir_idx == 4U) {
            continue;
        }
        if (dir_idx == 1U) {
            local_probe.x = 20.0f;
        } else if (dir_idx == 2U) {
            local_probe.x = -20.0f;
        } else if (dir_idx == 4U) {
            local_probe.z = -20.0f;
        } else {
            continue;
        }

        actor->root_frame->lpVtbl->Transform(actor->root_frame, &world_target, &local_probe);
        D3drm_GetFramePosition(actor->root_frame, NULL, &from_pos);
        if (Dungeon_ResolveCameraCollision(&hit_pos_out, &from_pos, &world_target) == 0 &&
            (chosen == 0U || Util_NextRandomRange(10) < 5)) {
            chosen = dir_idx;
        }
    }
    return chosen;
}

f32 Combat_CalcVectorDistance(M_IDirect3DRMFrame *frame, const MidgardVec3f *target_pos)
{
    MidgardVec3f frame_pos;
    MidgardVec3f delta;

    if (frame == NULL) {
        return 99999.0f;
    }
    D3drm_GetFramePosition(frame, NULL, &frame_pos);
    D3DRMVectorSubtract(&delta, &frame_pos, target_pos);
    return D3DRMVectorModulus(&delta);
}

void Combat_HitSoundFollowMoveCallback(M_IDirect3DRMFrame *frame, void *ctx)
{
    MidgardWeaponTrailEntry *trail = ctx;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (trail->sfx_playing_flags[i] == 0 && trail->sfx_bufs[i] != NULL) {
            if ((Audio_GetBufferStatus(trail->sfx_bufs[i]) & 1U) == 0U &&
                trail->sfx_3d_bufs[i] != NULL) {
                if (trail->sfx_3d_bufs[i]->lpVtbl->Release(trail->sfx_3d_bufs[i]) == 0U) {
                    trail->sfx_3d_bufs[i] = NULL;
                }
                frame->lpVtbl->DeleteMoveCallback(frame, (void *)Combat_HitSoundFollowMoveCallback, trail);
            }
        }
        if (trail->sfx_3d_bufs[i] != NULL) {
            Audio_Update3DBufferFromFrame(trail->sfx_3d_bufs[i], frame, 1U);
        }
    }
}

u32 Combat_TriggerPlayerAttack(void *actor_slot)
{
    MidgardPlayerActor *actor = actor_slot;
    MidgardPlayerActor *best_target = NULL;
    f32 best_dist = 0.0f;
    MidgardVec3f self_pos;
    s32 i;

    D3drm_GetFramePosition(actor->root_frame, NULL, &self_pos);
    for (i = 0; i < MIDGARD_ANM_CACHE_COUNT; i++) {
        MidgardPlayerActor *npc = &g_town_npcs[i].actor;
        MidgardPlayerStats *npc_stats = &g_town_npcs[i].stats;

        if (npc->root_frame != NULL &&
            npc_stats->hp > 0 &&
            (best_target == NULL || (npc->body_anim_flags & 0xFU) != 0xBU)) {
            MidgardVec3f npc_pos;
            MidgardVec3f hit_out;

            D3drm_GetFramePosition(npc->root_frame, NULL, &npc_pos);
            if (g_dungeon_state.current_floor < 1 ||
                Dungeon_ResolveCameraCollision(&hit_out, &self_pos, &npc_pos) == 0) {
                f32 dist = Combat_CalcVectorDistance(npc->root_frame, &self_pos);
                if (dist <= 100.0f && (best_target == NULL || dist <= best_dist)) {
                    best_target = npc;
                    best_dist = dist;
                }
            }
        }
    }

    if (best_target == NULL) {
        return 0U;
    }

    {
        MidgardVec3f rel_pos;
        f32 angle;
        s32 sector;

        D3drm_GetFramePosition(best_target->root_frame, actor->root_frame, &rel_pos);
        angle = (f32)atan2((double)rel_pos.x, (double)rel_pos.z);
        sector = Combat_AngleToStrikeSector(angle);

        D3drm_SetFrameRotation(actor->root_frame, actor->root_frame, 0.0f, 1.0f, 0.0f, angle);
        if (actor == &g_player_actor && sector != 3) {
            D3drm_SetFrameRotation(g_app_state.player_cam_frame, NULL, 0.0f, 1.0f, 0.0f, -angle);
            g_app_state.camera_smooth_frames++;
        }
    }

    actor->body_anim_flags = (actor->body_anim_flags & ~0xFU) | 5U;
    Combat_InitEncounterState(actor, 0x30, 0.0f);
    actor->action_locked_flag = 1;
    return 1U;
}

u32 Combat_TriggerCounterAttack(MidgardPlayerActor *actor)
{
    MidgardVec3f target_rel;
    f32 angle;
    s32 sector;
    s32 anim_id = 0x30;

    D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &target_rel);
    angle = (f32)atan2((double)target_rel.x, (double)target_rel.z);
    sector = Combat_AngleToStrikeSector(angle);

    switch (sector) {
    case 1:
        anim_id = 0x35;
        break;
    case 2:
        anim_id = 0x37;
        break;
    case 3:
        anim_id = 0x30;
        break;
    case 4:
        anim_id = 0x39;
        break;
    default:
        break;
    }

    D3drm_SetFrameRotation(actor->root_frame, actor->root_frame, 0.0f, 1.0f, 0.0f, angle);
    actor->body_anim_flags = (actor->body_anim_flags & ~0xFU) | 5U;
    Combat_InitEncounterState(actor, anim_id, 0.0f);
    actor->action_locked_flag = 1;
    return 1U;
}

MidgardPlayerActor *Combat_FindLineOfSightTarget(
    MidgardPlayerActor *actor, f32 max_angle_deg, f32 max_dist)
{
    MidgardPlayerActor *best = NULL;

    if (actor == &g_player_actor) {
        s32 i;
        for (i = 0; i < MIDGARD_ANM_CACHE_COUNT; i++) {
            MidgardPlayerActor *npc = &g_town_npcs[i].actor;
            MidgardPlayerStats *npc_stats = &g_town_npcs[i].stats;

            if (npc->root_frame != NULL &&
                npc_stats->hp > 0 &&
                (best == NULL || npc->action_locked_flag == 0)) {
                MidgardVec3f p_pos;
                MidgardVec3f n_pos;
                MidgardVec3f hit_out;
                MidgardVec3f rel;

                D3drm_GetFramePosition(actor->root_frame, NULL, &p_pos);
                D3drm_GetFramePosition(npc->root_frame, NULL, &n_pos);
                if (g_dungeon_state.current_floor < 1 ||
                    Dungeon_ResolveCameraCollision(&hit_out, &p_pos, &n_pos) == 0) {
                    D3drm_GetFramePosition(npc->root_frame, actor->root_frame, &rel);
                    if (D3DRMVectorModulus(&rel) <= max_dist) {
                        f32 angle_deg = (f32)(atan2((double)rel.x, (double)rel.z) * 180.0 / 3.14159265);
                        if (angle_deg <= max_angle_deg && -max_angle_deg <= angle_deg) {
                            best = npc;
                        }
                    }
                }
            }
        }
        return best;
    }

    {
        MidgardVec3f self_pos;
        MidgardVec3f player_pos;
        MidgardVec3f hit_out;
        MidgardVec3f rel;

        D3drm_GetFramePosition(actor->root_frame, NULL, &self_pos);
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
        if (g_dungeon_state.current_floor < 1 ||
            Dungeon_ResolveCameraCollision(&hit_out, &self_pos, &player_pos) == 0) {
            f32 angle_deg;
            D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &rel);
            angle_deg = (f32)(atan2((double)rel.x, (double)rel.z) * 180.0 / 3.14159265);
            if (angle_deg <= max_angle_deg && -max_angle_deg <= angle_deg) {
                return &g_player_actor;
            }
        }
    }
    return NULL;
}
