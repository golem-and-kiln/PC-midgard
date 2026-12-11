#ifndef MIDGARD_COMBAT_COMBAT_DROPS_H
#define MIDGARD_COMBAT_COMBAT_DROPS_H

/* =========================================================================
 * Actor Animation Frame Callback, Attack Trail Windows & Track Audio Follow
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

void Combat_ProcessDropsAndVictory(void *frame, void *actor_slot, f32 delta_s);
void CombatDrop_TrackSoundFollowCallback(M_IDirect3DRMFrame *frame, void *ctx);
void CombatDrop_NoOp(void);

#endif /* MIDGARD_COMBAT_COMBAT_DROPS_H */
