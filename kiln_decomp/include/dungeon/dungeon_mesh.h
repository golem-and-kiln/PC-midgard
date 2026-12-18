#ifndef MIDGARD_DUNGEON_DUNGEON_MESH_H
#define MIDGARD_DUNGEON_DUNGEON_MESH_H

/* =========================================================================
 * Procedural Room/Maze Grid Layout, Wall Box Meshes & Ground Item Drops
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/item.h"
#include "types/dungeon.h"

s32 DungeonMesh_CellIndex(const MidgardDungeonIdxState *idx, s32 gx, s32 gz);
u32 DungeonMesh_CanExpandRoomSide(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, u32 dir);
s32 DungeonMesh_MeasureSideExpansion(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, u32 dir);
u32 DungeonMesh_RotateDirection(u32 dir, s32 delta);
u32 DungeonMesh_CarveRoomCells(
    MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, s32 narrow_flag);
s32 DungeonMesh_PickExpandDirection(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh,
    const s32 blocked[4]);
void DungeonMesh_GenerateMazeRooms(MidgardDungeonIdxState *idx, s32 start_x, s32 start_z);
u32 DungeonMesh_BuildFloorLayout(MidgardDungeonIdxState *idx);
void DungeonMesh_FreeLayoutCells(MidgardDungeonIdxState *idx);
u32 DungeonMesh_BuildWallBlock(
    M_IDirect3DRMMeshBuilder *mb, const MidgardDungeonIdxState *idx,
    u32 neighbor_mask, s32 wx, s32 wy, s32 wz);
void DungeonMesh_SpawnGroundDrop(
    M_IDirect3DRMFrame *parent_frame, const MidgardVec3f *pos, const MidgardItemSlot *item);
void DungeonMesh_DropTextureCallback(
    const char *tex_name, void *ctx_arg, M_IDirect3DRMTexture **out_tex);
s32 DungeonMesh_FindNearestGroundDrop(MidgardItemSlot *out_item, MidgardVec3f *out_pos);
void DungeonMesh_RemoveGroundDrop(s32 drop_index);

#endif /* MIDGARD_DUNGEON_DUNGEON_MESH_H */
