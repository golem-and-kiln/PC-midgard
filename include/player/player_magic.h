#ifndef MIDGARD_PLAYER_PLAYER_MAGIC_H
#define MIDGARD_PLAYER_PLAYER_MAGIC_H

/* =========================================================================
 * Player Movement/Combat Input, Class Stats, Save I/O & Model Reloading
 * ========================================================================= */

#include "common.h"
#include "types/player.h"
#include "types/actor.h"
#include "types/ui.h"

s32 Player_UpdateControlsAndActions(f32 delta_s);
s32 Player_CastEquippedMagic(void);
s32 Player_HandleFieldMenuEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Player_ApplyClassStats(
    const char *class_name, MidgardPlayerStats *stats, s32 level, s32 reset_all);
s32 Player_InitNewCharacter(s32 profession, s32 gender);
s32 Player_FormatSaveStatusError(s32 armor_model_state);
void Player_ReloadBodyModel(s32 show_loading_flag);
u32 Player_LoadProfileDat(void);
u32 Player_SaveProfileDat(void);
void Player_AttachWeaponEffects(void);
MidgardNpcActor *Player_AllocateNpcActor(const char *anm_asset_path);

#endif /* MIDGARD_PLAYER_PLAYER_MAGIC_H */
