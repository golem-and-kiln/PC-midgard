#ifndef MIDGARD_DUNGEON_DUNGEON_MAP_H
#define MIDGARD_DUNGEON_DUNGEON_MAP_H

/* =========================================================================
 * Collision Probing, Movement Ray Clipping, Sector Meshes & 2D Geometry
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"

u32 DungeonMap_PointNearSegment2D(
    s32 x0, s32 z0, s32 x1, s32 z1, s32 px, s32 pz, s32 max_dist);
u32 DungeonMap_CheckFrameCollision(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame,
    void *idx_ptr, s32 margin, s32 is_player);
u32 DungeonMap_CheckDoorTileTrigger(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame,
    void *idx_ptr, u32 unused_radius,
    s32 check_north, s32 check_east, s32 check_south, s32 check_west);
void DungeonMap_InitColliderBinding(
    void *collider, M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame, void *idx_ptr);
u32 DungeonMap_ClipMovementRay(
    void *idx_ptr, const MidgardVec3f *from_pos, const MidgardVec3f *to_pos,
    MidgardVec3f *out_pos, s32 mode);
u32 DungeonMap_BuildSectorGeometry(void *actor_slot, f32 *spawn_pos);
void Math_AppendBasename(const char *path, void *context_arg, M_IDirect3DRMTexture **out_tex);
u32 Math_CheckBoxIntersection(
    void *collider_a, void *collider_b, MidgardVec3f *out_pos_a, MidgardVec3f *out_pos_b);
void DungeonMap_SyncActiveSectorVisibility(void *collider);
s32 Math_PointInQuad2D(
    f32 px, f32 pz,
    f32 x0, f32 z0, f32 x1, f32 z1,
    f32 x2, f32 z2, f32 x3, f32 z3);

#endif /* MIDGARD_DUNGEON_DUNGEON_MAP_H */
