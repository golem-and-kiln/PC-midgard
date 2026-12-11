#ifndef MIDGARD_COMBAT_COMBAT_CORE_H
#define MIDGARD_COMBAT_COMBAT_CORE_H

/* =========================================================================
 * Combat Encounter State, Melee/Spell Hit Resolution, Evade & AI Targeting
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/player.h"
#include "combat/combat_drops.h"

void Combat_InitEncounterState(void *actor_slot, s32 anim_id, f32 blend_or_time);
s32 Combat_GetPlayerMaxHp(void);
void Combat_ClearSlimeTransform(void);
u32 Combat_ProcessHitTarget(void *target_actor, void *hit_ctx, void *hit_pos);
u32 Combat_UpdateActiveBattle(
    MidgardPlayerActor *attacker, MidgardPlayerActor *defender,
    MidgardWeaponTrailEntry *trail, const MidgardVec3f *override_pos);
u32 Combat_FindEvadeDirection(MidgardPlayerActor *actor, s32 allow_back);
f32 Combat_CalcVectorDistance(M_IDirect3DRMFrame *frame, const MidgardVec3f *target_pos);
void Combat_HitSoundFollowMoveCallback(M_IDirect3DRMFrame *frame, void *ctx);
u32 Combat_TriggerPlayerAttack(void *actor_slot);
u32 Combat_TriggerCounterAttack(MidgardPlayerActor *actor);
MidgardPlayerActor *Combat_FindLineOfSightTarget(
    MidgardPlayerActor *actor, f32 max_angle_deg, f32 max_dist);

#endif /* MIDGARD_COMBAT_COMBAT_CORE_H */
