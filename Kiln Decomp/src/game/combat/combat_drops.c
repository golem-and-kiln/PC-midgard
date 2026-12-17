/* Per-frame actor animation state machine, SFX track triggers and weapon/spell trail evaluation. */

#include <string.h>

#include "game_globals.h"
#include "combat/combat_drops.h"
#include "combat/combat_core.h"
#include "gameplay/item_system.h"
#include "player/player_magic.h"
#include "render/d3drm_scene.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_mesh.h"
#include "actors/actor_ai.h"
#include "actors/spell_effects.h"
#include "ui/hud_panels.h"
#include "audio/dsound_sfx.h"
#include "app/win_main.h"

static void CombatDrop_AwardSkillXp(s32 skill_idx, s32 bonus_prof)
{
    s32 step;

    step = 20 / (g_player_stats.skill_xp[skill_idx] / 100 + 1);
    g_player_stats.skill_xp[skill_idx] += (step == 0) ? 1 : step;
    if (g_player_stats.profession == bonus_prof) {
        step = 20 / (g_player_stats.skill_xp[skill_idx] / 100 + 1);
        g_player_stats.skill_xp[skill_idx] += (step == 0) ? 1 : step;
    }
}

static void CombatDrop_UpdateSfxTracks(
    MidgardPlayerActor *actor, f32 prev_phase, f32 end_phase, f32 loop_start, f32 cur_phase)
{
    u32 i;

    for (i = 0U; i < actor->track_count; i++) {
        MidgardAnimTrackEntry *tr = &actor->anim_tracks[i];
        f32 trig;

        if (tr->bone_frame == NULL) {
            continue;
        }
        trig = (f32)tr->track_def->anim_key;
        if ((prev_phase <= trig && trig < end_phase) ||
            (loop_start <= trig && trig < cur_phase)) {
            if (tr->active_flag == 0) {
                if (tr->sfx_buf != NULL && tr->sfx_3d_buf == NULL) {
                    void *ppv = NULL;
                    f32 min_d = (tr->track_def->min_dist >= 0.1f) ? tr->track_def->min_dist : 0.1f;

                    tr->sfx_buf->lpVtbl->QueryInterface(
                        tr->sfx_buf, &M_IID_IDirectSound3DBuffer, &ppv);
                    tr->sfx_3d_buf = ppv;
                    tr->sfx_3d_buf->lpVtbl->SetMinDistance(tr->sfx_3d_buf, min_d, 0U);
                    if (tr->track_def->max_dist > 0.0f) {
                        tr->sfx_3d_buf->lpVtbl->SetMaxDistance(
                            tr->sfx_3d_buf, tr->track_def->max_dist, 0U);
                    }
                    Audio_Update3DBufferFromFrame(tr->sfx_3d_buf, tr->bone_frame, 0U);
                    tr->bone_frame->lpVtbl->AddMoveCallback(
                        tr->bone_frame, (void *)CombatDrop_TrackSoundFollowCallback, tr);
                    App_QueueSfxPlayback(tr->sfx_buf, &tr->sfx_playing_flag);
                }
                tr->active_flag = 1;
            }
        } else {
            tr->active_flag = 0;
        }
    }
}

static void CombatDrop_EvaluateWeaponTrailHitWindow(
    MidgardPlayerActor *actor, MidgardWeaponTrailEntry *trail, f32 win_start, f32 win_end)
{
    const MidgardAnmTrailDef *tdef = trail->trail_def;
    f32 t_start = (f32)tdef->start_frame;
    f32 t_end = (f32)tdef->end_frame;
    f32 saved_phase;
    f32 scan;
    f32 stop_at;

    if (trail->hit_registered != 0 ||
        tdef->damage_pct == 0 ||
        (tdef->zone_and_flags >> 16) == 0U) {
        return;
    }

    saved_phase = actor->anim_phase;
    scan = (win_start <= t_start) ? t_start : win_start;
    stop_at = (t_end <= win_end) ? t_end : win_end;
    actor->anim_phase = scan;

    while (actor->anim_phase <= stop_at) {
        actor->anim_set->lpVtbl->SetTime(actor->anim_set, actor->anim_phase);
        if (actor->weapon_attach_frame != NULL) {
            actor->weapon_attach_frame->lpVtbl->Move(actor->weapon_attach_frame, 0.0f);
        }
        Combat_ProcessHitTarget(actor, trail, NULL);
        if (trail->hit_registered != 0) {
            break;
        }
        actor->anim_phase += 1.0f;
    }
    actor->anim_phase = saved_phase;
}

static void CombatDrop_HandleTrailVisualTransition(
    MidgardPlayerActor *actor, MidgardWeaponTrailEntry *trail,
    s32 in_window, s32 barrier_maxed, s32 *out_magic_bonus_done)
{
    const MidgardAnmTrailDef *tdef = trail->trail_def;
    MidgardPlayerStats *stats = actor->anim_header;
    u32 preset_mod = (u32)tdef->effect_kind % 10U;
    MidgardComputedStats unused_eff;
    M_IDirect3DRMFrame *fx_frame = NULL;

    if (trail->trail_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&trail->trail_frame);
        trail->trail_frame = NULL;
    }

    if (in_window == 0) {
        trail->hit_registered = 0;
        trail->active_state = 0;
        return;
    }

    Item_ComputeEffectiveStats(stats, &unused_eff, NULL, NULL);
    switch (tdef->effect_kind) {
    case 1:
    case 2:
    {
        M_IDirect3DRMFrame *edge = NULL;
        if (trail->attach_frame == actor->foot_right) {
            edge = actor->knee_right;
        }
        if (trail->attach_frame == actor->foot_left) {
            edge = actor->knee_left;
        }
        if (trail->attach_frame == actor->weapon_trail_frame) {
            edge = actor->edge01_frame;
        }
        if (edge != NULL) {
            ActorAi_SpawnTrailRibbonSegment(actor, trail, tdef->effect_kind - 1);
        }
        break;
    }
    case 100:
        if (actor == &g_player_actor) {
            CombatDrop_AwardSkillXp(0, 1);
        }
        /* fall through */
    case 0x65:
    case 0x66:
    case 0x68:
    case 0x69:
    case 0x6A:
    case 0x6B:
    {
        MidgardVec3f probe = { 0.0f, 0.0f, 10.0f };
        MidgardVec3f dir_v;
        MidgardVec3f pos_v;
        MidgardPlayerActor *target;

        actor->root_frame->lpVtbl->Transform(actor->root_frame, &dir_v, &probe);
        D3drm_GetFramePosition(actor->root_frame, NULL, &pos_v);
        D3DRMVectorSubtract(&dir_v, &dir_v, &pos_v);
        D3drm_GetFramePosition(trail->attach_frame, NULL, &pos_v);
        target = Combat_FindLineOfSightTarget(actor, 45.0f, 600.0f);
        Hud_SpawnProjectileFx(actor, target, trail, &pos_v, &dir_v, (s32)preset_mod);
        break;
    }
    case 0x67:
    {
        MidgardVec3f probe = { 0.0f, 0.0f, 10.0f };
        MidgardVec3f dir_v;
        MidgardVec3f pos_v;
        MidgardPlayerActor *target;

        trail->attach_frame->lpVtbl->Transform(trail->attach_frame, &dir_v, &probe);
        D3drm_GetFramePosition(trail->attach_frame, NULL, &pos_v);
        D3DRMVectorSubtract(&dir_v, &dir_v, &pos_v);
        target = Combat_FindLineOfSightTarget(actor, 60.0f, 800.0f);
        Hud_SpawnProjectileFx(actor, target, trail, &pos_v, &dir_v, (s32)preset_mod);
        break;
    }
    case 200:
    case 0xCA:
    case 0xCB:
    case 0xCC:
        if (barrier_maxed == 0) {
            SpellFx_SpawnParticleEmitter(&trail->trail_frame, trail->attach_frame, (s32)preset_mod);
            if (tdef->effect_kind == 0xCC) {
                D3drm_SetFrameRotation(trail->trail_frame, NULL, 0.0f, 1.0f, 0.0f, 0.017453292f);
            }
        } else {
            SpellFx_SpawnBarrierAura(&trail->trail_frame, trail->attach_frame, (s32)preset_mod);
        }
        D3drm_SetFramePosition(trail->trail_frame, trail->attach_frame, 0.0f, 0.0f, 0.0f);
        break;
    case 0xC9:
        D3drm_CreateFrame(&trail->trail_frame, trail->attach_frame);
        D3drm_SetFramePosition(trail->trail_frame, trail->attach_frame, 0.0f, -3.5f, 3.0f);
        SpellFx_SpawnParticleEmitter(&trail->trail_frame, trail->attach_frame, (s32)preset_mod);
        break;
    case 0xD2:
        D3drm_CreateFrame(&fx_frame, trail->attach_frame);
        SpellFx_AttachRibbonTrail(fx_frame, trail->attach_frame, 0U, 0.0f, 0.0f, 0.0f, 0.0f, 0);
        break;
    case 0xD3:
        Hud_ProjectileImpactCallback(actor, trail);
        break;
    case 0xDC:
        switch (actor->barrier_type) {
        case 2:
        {
            s32 heal_amt = (s32)tdef->hit_radius;
            s32 cap;
            if (actor == &g_player_actor) {
                CombatDrop_AwardSkillXp(2, 2);
            }
            {
                void *fx_void = NULL;
                SpellFx_SpawnOrUpdateProjectile(&fx_void, (s32)preset_mod);
                fx_frame = fx_void;
            }
            D3drm_SetFramePosition(fx_frame, actor->root_frame, 0.0f, 0.0f, 0.0f);
            cap = stats->max_hp + (s32)(stats->skill_xp[actor->barrier_type] / 100) * 4;
            if (cap < heal_amt) {
                heal_amt = cap;
            }
            if (*out_magic_bonus_done == 0 && heal_amt < stats->hp + cap) {
                *out_magic_bonus_done = 1;
            }
            stats->hp = (stats->hp + cap < heal_amt) ? (stats->hp + cap) : heal_amt;
            break;
        }
        case 3:
            if (actor == &g_player_actor) {
                CombatDrop_AwardSkillXp(3, 2);
            }
            SpellFx_SpawnShockwaveRing(&fx_frame, 1);
            D3drm_SetFramePosition(fx_frame, actor->root_frame, 0.0f, 10.0f, 4.0f);
            D3drm_SetFrameOrientation(fx_frame, actor->root_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            {
                s32 charges = ((stats->skill_xp[actor->barrier_type] / 100 + 1) >> 2) + 1;
                actor->spell_power_level = (charges < 4) ? charges : 3;
            }
            break;
        case 4:
            if (actor == &g_player_actor) {
                CombatDrop_AwardSkillXp(4, 2);
            }
            SpellFx_SpawnShockwaveRing(&fx_frame, 2);
            D3drm_SetFramePosition(fx_frame, actor->root_frame, 0.0f, 10.0f, 4.0f);
            D3drm_SetFrameOrientation(fx_frame, actor->root_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            {
                s32 charges = ((stats->skill_xp[actor->barrier_type] / 100 + 1) >> 2) + 1;
                actor->spell_power_level = (charges < 4) ? charges : 3;
            }
            break;
        case 5:
        {
            s32 dur_ms = (stats->skill_xp[actor->barrier_type] / 100 + 1) * 6000 + 30000;
            f32 decay = 0.001f / (f32)(stats->skill_xp[actor->barrier_type] / 100 + 1);
            M_IDirect3DRMFrame *aura_parent =
                (actor->weapon_trail_frame != NULL) ? actor->weapon_trail_frame : actor->body_frame;

            if (actor == &g_player_actor) {
                CombatDrop_AwardSkillXp(5, 1);
            }
            if (actor->shadow_attach_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&actor->shadow_attach_frame);
            }
            if (aura_parent != NULL) {
                SpellFx_AttachWeaponAura(&actor->shadow_attach_frame, aura_parent, dur_ms, decay);
            }
            break;
        }
        case 6:
        {
            MidgardPlayerActor *target = Combat_FindLineOfSightTarget(actor, 80.0f, 400.0f);
            MidgardVec3f beam_pos;

            if (actor == &g_player_actor) {
                CombatDrop_AwardSkillXp(6, 1);
            }
            if (target == NULL) {
                MidgardVec3f far_probe = { 0.0f, 0.0f, 1000.0f };
                MidgardVec3f far_world;
                MidgardVec3f p_world;

                if (trail != &actor->trail_entries[0]) {
                    break;
                }
                actor->root_frame->lpVtbl->Transform(actor->root_frame, &far_world, &far_probe);
                D3drm_GetFramePosition(actor->root_frame, NULL, &p_world);
                Dungeon_ResolveCameraCollision(&beam_pos, &p_world, &far_world);
                beam_pos.x = (beam_pos.x + p_world.x) * 0.5f;
                beam_pos.y = (beam_pos.y + p_world.y) * 0.5f;
                beam_pos.z = (beam_pos.z + p_world.z) * 0.5f;
            } else {
                D3drm_GetFramePosition(target->root_frame, NULL, &beam_pos);
            }
            Hud_CreateTrailBeamVisual(actor, target, &beam_pos, trail, 0.0f);
            break;
        }
        default:
            break;
        }
        break;
    default:
        break;
    }

    if (actor == &g_player_actor && tdef->damage_pct == 0) {
        D3drm_SetFrameRotation(
            g_app_state.player_cam_frame, NULL,
            0.0f, 1.0f, 0.0f,
            (((f32)tdef->cam_turn_cdeg / 100.0f) * 3.1415927f) / 180.0f);
        g_app_state.camera_smooth_frames <<= 1;
    }
    trail->active_state = in_window;
}

void Combat_ProcessDropsAndVictory(void *frame, void *actor_slot, f32 delta_s)
{
    MidgardPlayerActor *actor = actor_slot;
    f32 prev_phase = actor->anim_phase;
    f32 end_phase;
    f32 loop_start = 0.0f;
    f32 cur_phase = 0.0f;
    MidgardPlayerStats *stats = actor->anim_header;
    s32 barrier_maxed = 0;
    s32 magic_bonus_done = 0;
    s32 step_done = 0;
    u32 i;

    (void)frame;
    if (actor->active_flag == 0 || delta_s == 0.0f) {
        return;
    }

    if (actor == &g_player_actor) {
        MidgardComputedStats eff;
        Item_ComputeEffectiveStats(&g_player_stats, &eff, NULL, NULL);
        if (g_player_stats.profession == 1) {
            g_player_stats.mp_f += (eff.max_mp * delta_s) / 2000.0f;
        } else if (g_player_stats.profession == 2) {
            g_player_stats.mp_f += (eff.max_mp * delta_s) / 5000.0f;
        } else {
            if (g_player_stats.profession == 4) {
                g_player_stats.hp += (s32)((eff.max_mp * delta_s) / 10000.0f);
            }
            g_player_stats.mp_f += (eff.max_mp * delta_s) / 10000.0f;
        }
        if (g_player_stats.hp > eff.max_hp) {
            g_player_stats.hp = eff.max_hp;
        }
        if (g_player_stats.mp_f > eff.max_mp) {
            g_player_stats.mp_f = eff.max_mp;
        }
    }

    actor->anim_phase += delta_s;
    end_phase = actor->anim_phase;

    while (step_done == 0) {
        const MidgardAnmAnimDef *anim = &actor->anm_data->anim_defs[actor->current_anim_id];

        if ((f32)anim->end_frame < actor->anim_phase &&
            actor->next_idle_anim != actor->current_anim_id) {
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            end_phase = (f32)anim->end_frame;
            Combat_InitEncounterState(
                actor, actor->next_idle_anim, actor->anim_phase - (f32)anim->end_frame);
            anim = &actor->anm_data->anim_defs[actor->current_anim_id];
            loop_start = (f32)anim->start_frame;
            cur_phase = actor->anim_phase;
        }

        switch (actor->current_anim_id) {
        case 0:
        case 2:
        case 5:
        case 8:
            actor->combo_window_flags = 0U;
            if (g_dungeon_state.current_floor != 0 && actor->current_anim_id == 0) {
                actor->action_locked_flag = 0;
            }
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFrameVelocity(
                actor->root_frame, actor->root_frame, 0.0f, 0.0f,
                (f32)anim->move_speed_cm / 100.0f, 0);
            while ((f32)anim->end_frame < actor->anim_phase) {
                if (anim->start_frame == anim->end_frame) {
                    actor->anim_phase = (f32)anim->start_frame;
                } else {
                    actor->anim_phase -= (f32)(anim->end_frame - anim->start_frame);
                }
                end_phase = (f32)anim->end_frame;
                loop_start = (f32)anim->start_frame;
                cur_phase = actor->anim_phase;
            }
            step_done = 1;
            break;

        case 0x45:
            if (actor != &g_player_actor) {
                Combat_InitEncounterState(
                    actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                step_done = 1;
                break;
            }
            if (g_player_stats.mp_f < delta_s / 10.0f) {
                delta_s = g_player_stats.mp_f * 10.0f;
            }
            g_player_stats.mp_f -= delta_s / 10.0f;
            if (g_player_actor.barrier_timer < 300.0f) {
                f32 next_b = (delta_s + g_player_actor.barrier_timer >= 300.0f)
                             ? 300.0f : (delta_s + g_player_actor.barrier_timer);
                g_player_actor.barrier_timer = next_b;
                if (next_b == 300.0f) {
                    barrier_maxed = 1;
                }
            }
            g_player_actor.body_anim_flags = (g_player_actor.body_anim_flags & ~0xFU) | 8U;
            if (g_input_state.guard_hold == 0 || g_player_stats.mp_f == 0.0f) {
                g_player_actor.next_idle_anim = g_player_actor.current_anim_id + 1;
                g_player_actor.body_anim_flags = (g_player_actor.body_anim_flags & ~0xFU) | 5U;
            }
            /* Loop current hold anim phase cleanly */
            actor->combo_window_flags = 0U;
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFrameVelocity(
                actor->root_frame, actor->root_frame, 0.0f, 0.0f,
                (f32)anim->move_speed_cm / 100.0f, 0);
            while ((f32)anim->end_frame < actor->anim_phase) {
                if (anim->start_frame == anim->end_frame) {
                    actor->anim_phase = (f32)anim->start_frame;
                } else {
                    actor->anim_phase -= (f32)(anim->end_frame - anim->start_frame);
                }
                end_phase = (f32)anim->end_frame;
                loop_start = (f32)anim->start_frame;
                cur_phase = actor->anim_phase;
            }
            step_done = 1;
            break;

        default:
            if (actor->anim_phase <= (f32)anim->end_frame) {
                step_done = 1;
                break;
            }
            end_phase = (f32)anim->end_frame;
            switch (actor->current_anim_id) {
            case 1:
            case 4:
            case 7:
                Combat_InitEncounterState(
                    actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                break;
            case 0x17: case 0x18: case 0x19: case 0x1A:
            case 0x1B: case 0x1C: case 0x1D: case 0x1E:
            case 0x1F: case 0x20: case 0x21: case 0x22:
                actor->combo_window_flags = 0U;
                actor->body_anim_flags = (actor->body_anim_flags & ~0xFU) | 0xBU;
                Combat_InitEncounterState(actor, 0x23, actor->anim_phase - (f32)anim->end_frame);
                break;
            case 0x23:
            case 0x25:
                Combat_InitEncounterState(
                    actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                break;
            case 0x27:
            case 0x28:
            case 0x2A:
            case 0x2B:
            case 0x59:
            case 0x5A:
            case 0x5C:
            case 0x5D:
                Combat_InitEncounterState(
                    actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
                D3drm_SetFrameVelocity(
                    actor->root_frame, actor->root_frame,
                    (f32)actor->anm_data->anim_defs[actor->current_anim_id].move_speed_cm / 100.0f,
                    0.0f, 0.0f, 0);
                break;
            case 0x2D: case 0x2E:
            case 0x3B: case 0x3E: case 0x41:
            case 0x44: case 0x46: case 0x48:
            case 0x49: case 0x4A: case 0x4C:
            case 0x4D: case 0x4E: case 0x50:
            case 0x5F: case 0x60:
                Combat_InitEncounterState(
                    actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                break;
            case 0x30:
            case 0x32:
                if (actor == &g_player_actor &&
                    g_player_actor.combo_step != 0 &&
                    g_input_state.dash_hold != 0) {
                    Combat_InitEncounterState(
                        &g_player_actor, g_player_actor.current_anim_id + 2,
                        g_player_actor.anim_phase - (f32)anim->end_frame);
                    actor->combo_step = 0;
                    break;
                }
                if (g_dungeon_state.current_floor != 0 && g_player_actor.input_block_flag == 0) {
                    Combat_InitEncounterState(
                        actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                } else {
                    Combat_InitEncounterState(
                        actor, actor->current_anim_id, actor->anim_phase - (f32)anim->end_frame);
                }
                break;
            case 0x3C:
            case 0x3F:
            case 0x42:
                if (g_dungeon_state.current_floor != 0 && g_player_actor.input_block_flag == 0) {
                    Combat_InitEncounterState(
                        actor, actor->current_anim_id + 1, actor->anim_phase - (f32)anim->end_frame);
                } else {
                    Combat_InitEncounterState(
                        actor, actor->current_anim_id, actor->anim_phase - (f32)anim->end_frame);
                }
                break;
            case 0x51:
            case 0x52:
                if (actor == &g_player_actor) {
                    g_player_actor.anim_phase = (f32)anim->end_frame;
                    return;
                }
                actor->active_flag = 0;
                {
                    M_IDirect3DRMFrame *fx_frame = NULL;
                    void *fx_void = NULL;
                    MidgardVec3f pos_v;
                    SpellFx_SpawnOrUpdateProjectile(&fx_void, 1);
                    fx_frame = fx_void;
                    D3drm_GetFramePosition(actor->root_frame, NULL, &pos_v);
                    D3drm_SetFramePosition(fx_frame, NULL, pos_v.x, pos_v.y, pos_v.z);
                    D3drm_SetFramePosition(actor->root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -2000.0f);
                    stats->death_fx_done = 1;
                }
                return;
            case 0x53:
                if (Item_GiveToPlayer(&g_player_stats, &g_pending_pickup_item) == 0) {
                    Hud_ShowToastMessage(4, g_town_dialogue_strs[10]);
                    Combat_InitEncounterState(actor, 0x55, actor->anim_phase - (f32)anim->end_frame);
                } else {
                    Hud_ShowToastMessage(
                        4, g_town_dialogue_strs[9],
                        Item_GetDisplayLabel(&g_pending_pickup_item));
                    Combat_InitEncounterState(actor, 0x54, actor->anim_phase - (f32)anim->end_frame);
                    DungeonMesh_RemoveGroundDrop(g_player_actor.lock_target_idx);
                    Player_SaveProfileDat();
                }
                break;
            case 0x54:
            case 0x55:
                Combat_InitEncounterState(actor, 0x56, actor->anim_phase - (f32)anim->end_frame);
                break;
            default:
                if (actor->current_anim_id == 0x4B &&
                    lstrcmpiA(stats->profession_title, "dragon") == 0) {
                    D3drm_SetFrameRotation(actor->root_frame, actor->root_frame, 0.0f, 1.0f, 0.0f, 3.1415927f);
                }
                actor->body_anim_flags &= ~0xFU;
                Combat_InitEncounterState(actor, 0, actor->anim_phase - (f32)anim->end_frame);
                break;
            }
            loop_start = (f32)actor->anm_data->anim_defs[actor->current_anim_id].start_frame;
            cur_phase = actor->anim_phase;
            break;
        }
    }

    CombatDrop_UpdateSfxTracks(actor, prev_phase, end_phase, loop_start, cur_phase);

    for (i = 0U; i < actor->trail_count; i++) {
        MidgardWeaponTrailEntry *trail = &actor->trail_entries[i];
        const MidgardAnmTrailDef *tdef = trail->trail_def;
        s32 in_window = 0;

        if (trail->attach_frame == NULL) {
            continue;
        }

        if (prev_phase <= (f32)tdef->end_frame && (f32)tdef->start_frame < end_phase) {
            in_window = 1;
            CombatDrop_EvaluateWeaponTrailHitWindow(actor, trail, prev_phase, end_phase);
        }
        if (loop_start <= (f32)tdef->end_frame && (f32)tdef->start_frame < cur_phase) {
            in_window = 1;
            CombatDrop_EvaluateWeaponTrailHitWindow(actor, trail, loop_start, cur_phase);
        }

        if (in_window != trail->active_state || barrier_maxed != 0) {
            CombatDrop_HandleTrailVisualTransition(
                actor, trail, in_window, barrier_maxed, &magic_bonus_done);
        }
    }

    actor->anim_set->lpVtbl->SetTime(actor->anim_set, actor->anim_phase);
    (void)magic_bonus_done;
}

void CombatDrop_TrackSoundFollowCallback(M_IDirect3DRMFrame *frame, void *ctx)
{
    MidgardAnimTrackEntry *tr = ctx;

    if (tr->sfx_playing_flag == 0 && tr->sfx_buf != NULL) {
        if ((Audio_GetBufferStatus(tr->sfx_buf) & 1U) == 0U && tr->sfx_3d_buf != NULL) {
            if (tr->sfx_3d_buf->lpVtbl->Release(tr->sfx_3d_buf) == 0U) {
                tr->sfx_3d_buf = NULL;
            }
            frame->lpVtbl->DeleteMoveCallback(frame, (void *)CombatDrop_TrackSoundFollowCallback, tr);
        }
    }
    if (tr->sfx_3d_buf != NULL) {
        Audio_Update3DBufferFromFrame(tr->sfx_3d_buf, frame, 1U);
    }
}

void CombatDrop_NoOp(void)
{
}
