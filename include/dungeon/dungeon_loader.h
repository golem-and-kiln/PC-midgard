#ifndef MIDGARD_DUNGEON_DUNGEON_LOADER_H
#define MIDGARD_DUNGEON_DUNGEON_LOADER_H

/* =========================================================================
 * Floor Model Generation, Fog/Lighting, Stage Switching & Dynamic Colliders
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/dungeon.h"

u32 Dungeon_LoadFloorModels(s32 zone_id, s32 subzone_id, MidgardDungeonIdxState *idx);
s32 DungeonLoad_FindRoomAtCell(const MidgardDungeonIdxState *idx, s32 gx, s32 gz);
u32 Dungeon_FormatFloorDataPaths(void);
u32 Dungeon_LoadIndexAndStructure(void);
void Dungeon_SetupFloorLighting(s32 floor_id);
s32 DungeonLoad_RegisterDynamicCollider(
    M_IDirect3DRMFrame *frame, s32 collider_radius, s32 is_player, u32 mob_idx);
void DungeonLoad_UpdateColliderFrame(s32 collider_handle, M_IDirect3DRMFrame *frame);
void DungeonLoad_UnregisterDynamicCollider(s32 collider_handle);
u32 Dungeon_CheckWallCollision(s32 collider_handle);
void Dungeon_SetupFloorFogAndLight(s32 floor_delta);
void Dungeon_LoadStage(s32 stage_index);
s32 Dungeon_GetStageFloorIndex(s32 zone, s32 subzone);
u32 Dungeon_ResolveCameraCollision(
    MidgardVec3f *out_pos, const MidgardVec3f *from_pos, const MidgardVec3f *target_pos);

#endif /* MIDGARD_DUNGEON_DUNGEON_LOADER_H */
