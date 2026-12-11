#ifndef MIDGARD_DUNGEON_DUNGEON_PROPS_H
#define MIDGARD_DUNGEON_DUNGEON_PROPS_H

/* =========================================================================
 * Room Props, Floor/Ceiling Quads, Monster Spawning & Actor Clone Cache
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/player.h"
#include "types/dungeon.h"

void DungeonProps_PopulateRoomObjects(MidgardDungeonIdxState *idx, s32 room_idx);
void DungeonProps_AddFloorOrCeilingQuad(
    M_IDirect3DRMMeshBuilder *mb, const MidgardDungeonIdxState *idx,
    s32 grid_x, s32 height_y, s32 grid_z);
void DungeonProps_PlanFloorMonsters(void);
void DungeonProps_CreateCachedActor(MidgardPlayerActor *actor, const char *anm_path);
void DungeonProps_UpdateActiveRoomMonsters(s32 room_idx);
s32 DungeonProps_CountLivingMonsters(void);
void DungeonProps_SetMonsterTransform(
    s32 mob_idx, const MidgardVec3f *pos, const MidgardVec3f *dir, const MidgardVec3f *up);
void DungeonProps_GetMonsterTransform(
    s32 mob_idx, MidgardVec3f *out_pos, MidgardVec3f *out_dir, MidgardVec3f *out_up);
void DungeonProps_LoadFloorMonstersAndLoot(void);
void DungeonProps_SpawnBossEncounter(void);
void Dungeon_ClearFloorProps(void);

#endif /* MIDGARD_DUNGEON_DUNGEON_PROPS_H */
