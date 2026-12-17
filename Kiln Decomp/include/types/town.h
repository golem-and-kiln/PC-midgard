#ifndef MIDGARD_TYPES_TOWN_H
#define MIDGARD_TYPES_TOWN_H

/* =========================================================================
 * Village Buildings, Tree Map, Interior Scenes & Collision Quad Types
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"

#define MIDGARD_TOWN_OBJECT_COUNT   29
#define MIDGARD_TOWN_MAP_DIM        100
#define MIDGARD_TOWN_INTERIOR_COUNT 3

typedef struct MidgardTownCollisionQuad {
    s32 zone_type; /* 0 = blocked, 1 = walkable, 2 = exit, -1 = sentinel end */
    MidgardVec2f corners[4];
} MidgardTownCollisionQuad;

typedef struct MidgardTownObjectDef {
    const char *model_name;
    s32 building_type; /* 0 = static prop, 1 = inn, 2 = tool shop, 3 = church */
    f32 pos_x;
    f32 pos_z;
    f32 yaw_deg;
    MidgardVec2f local_quad[4];
} MidgardTownObjectDef;

typedef struct MidgardInteriorBillboard {
    f32 width;
    f32 height;
    MidgardVec3f pos;
} MidgardInteriorBillboard;

typedef struct MidgardTownInterior {
    const char *name;
    const char *hires_images[2];
    const char *lores_images[2];
    MidgardInteriorBillboard hires_billboards[2];
    MidgardInteriorBillboard lores_billboards[2];
    const char *prop_name;
    MidgardVec3f npc_pos;
    MidgardVec3f npc_dir;
    s32 prop_kind;
    MidgardVec3f prop_pos;
    MidgardVec3f cam_pos;
    MidgardVec3f cam_dir;
    MidgardVec3f cam_up;
    s32 light_count;
    MidgardVec3f light_pos[2];
    MidgardVec3f light_rgb[2];
    MidgardVec3f ambient_rgb;
    s32 bgm_track;
} MidgardTownInterior;

typedef struct MidgardTownSceneState {
    s32 active_building;
    s32 entering_from_obj;
    s32 can_interact;
    s32 menu_open;
    s32 interior_active;
    s32 *pending_init_arg;
    f32 saved_player_x;
    f32 saved_player_z;
    s32 sky_fog_saved;
    M_IDirect3DRMFrame *pending_cleanup_frame;
    M_IDirect3DRMFrame *outdoor_light_frame;
    M_IDirect3DRMFrame *interior_root_frame;
    M_IDirect3DRMFrame *interior_prop_frame;
    M_IDirect3DRMFrame *obj_root_frames[MIDGARD_TOWN_OBJECT_COUNT];
    M_IDirect3DRMFrame *obj_subframes[MIDGARD_TOWN_OBJECT_COUNT];
    M_IDirect3DRMFrame *obj_leaf_frames[MIDGARD_TOWN_OBJECT_COUNT];
    M_IDirect3DRMFrameArray *obj_child_arrays[MIDGARD_TOWN_OBJECT_COUNT];
    M_IDirect3DRMFrameArray *obj_subchild_arrays[MIDGARD_TOWN_OBJECT_COUNT];
    M_IDirect3DRMTexture *tree_textures[4];
} MidgardTownSceneState;

#endif /* MIDGARD_TYPES_TOWN_H */
