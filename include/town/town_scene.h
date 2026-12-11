#ifndef MIDGARD_TOWN_TOWN_SCENE_H
#define MIDGARD_TOWN_TOWN_SCENE_H

/* =========================================================================
 * Village World Geometry, Tree Placement, Building Interiors & Collision
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/player.h"

void Town_LoadSceneAndNpcs(
    M_IDirect3DRMFrame *parent_frame, const u8 *tree_map,
    s32 map_w, s32 map_h, s32 origin_x, s32 origin_z);
void Town_LoadTextureCallback(const char *tex_name, void *context_arg, M_IDirect3DRMTexture **out_tex);
u32 Town_InitVillageScene(M_IDirect3DRMFrame *parent_frame, s32 skip_music_flag);
s32 Town_UpdateInteriorAndCollision(MidgardPlayerActor *player);
void Town_InteractWithInteriorNpc(void);
void Town_CheckWorldBoundsCollision(MidgardPlayerActor *player);
u32 Town_ClipCameraRayAgainstBuildings(
    const MidgardVec3f *from_pos, const MidgardVec3f *to_pos, MidgardVec3f *out_hit);
void Town_CleanupScene(void);
s32 Town_GetActiveBuildingZone(void);

#endif /* MIDGARD_TOWN_TOWN_SCENE_H */
