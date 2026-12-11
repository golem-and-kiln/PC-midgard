#ifndef MIDGARD_TYPES_DUNGEON_H
#define MIDGARD_TYPES_DUNGEON_H

/* =========================================================================
 * Dungeon Grid, Floor Index (.idx/.str), Lighting, Zones, Monsters & Props
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"
#include "types/item.h"

#define MIDGARD_MAP_MAX_DIM       64
#define MIDGARD_MAX_DUNGEON_ROOMS 99
#define MIDGARD_MAX_MOB_SPAWNS    255
#define MIDGARD_MAX_COLLIDERS     255
#define MIDGARD_MAX_GROUND_DROPS  255

struct MidgardNpcActor;

typedef struct MidgardDungeonCell {
    u8 tile_type;
    u8 wall_flags;
    u8 room_id;
    u8 trigger_id;
    u8 visited;
    u8 door_state;
    u8 floor_tex;
    u8 ceiling_tex;
    f32 floor_height;
    f32 ceiling_height;
} MidgardDungeonCell;

typedef struct MidgardDungeonSector {
    s32 sector_id;
    s32 sector_type;
    MidgardBox3f bounds;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMMeshBuilder *mesh;
    s32 prop_count;
    s32 visible;
} MidgardDungeonSector;

typedef struct MidgardStageActor {
    s32 active;
    s32 dialog_count;
    s32 ready_flag;
    s32 dialog_enabled;
    s32 anim_state;
    s32 trigger_flag;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMFrame *subframe;
    M_IDirect3DRMMeshBuilder *mesh;
} MidgardStageActor;

typedef struct MidgardDungeonRoom {
    s32 type_flag;
    s32 x;
    s32 z;
    s32 w;
    s32 h;
    s32 door_flags[4];
    s32 neighbor_rooms[4];
    s32 prop_ids[6][6];
    f32 prop_rot_deg[6][6];
    MidgardVec3f prop_centers[6][6];
    MidgardVec3f prop_light_pos[6][6];
    s32 visited_flag;
} MidgardDungeonRoom;

typedef struct MidgardDungeonIdxState {
    s32 zone_id;
    s32 subzone_id;
    s32 layout_mode;
    s32 grid_width;
    s32 grid_height;
    s32 entry_x;
    s32 entry_z;
    s32 entry_dir;
    s32 exit_x;
    s32 exit_z;
    s32 tile_size;
    s32 room_count;
    MidgardDungeonRoom rooms[MIDGARD_MAX_DUNGEON_ROOMS];
    M_HGLOBAL map_mem_handle;
    u8 *map_cells;
    s32 special_room_idx;
} MidgardDungeonIdxState;

typedef struct MidgardGroundDrop {
    s32 active;
    MidgardItemSlot item;
    MidgardVec3f pos;
    M_IDirect3DRMFrame *frame;
} MidgardGroundDrop;

typedef struct MidgardDungeonMobSpawn {
    struct MidgardNpcActor *npc;
    s32 active;
    s32 has_drop;
    s32 ai_behavior;
    s32 template_idx;
    s32 clone_idx;
    s32 collider_handle;
    MidgardVec3f pos;
    MidgardVec3f home_pos;
    s32 room_id;
    s32 state_timer;
    s32 engaged_flag;
} MidgardDungeonMobSpawn;

typedef struct MidgardDynamicCollider {
    s32 active;
    s32 is_player;
    s32 mob_idx;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMFrame *world_frame;
    MidgardDungeonIdxState *idx;
    f32 last_x;
    f32 last_z;
    s32 collision_radius;
    u32 hit_state;
} MidgardDynamicCollider;

typedef struct MidgardDungeonZoneProp {
    char mesh_x[64];
    MidgardVec3f scale;
    MidgardVec3f offset;
    s32 rotate_on_place;
    s32 place_rule;
    MidgardVec3f light_offset;
    s32 bbox_min_x;
    s32 bbox_min_z;
    s32 bbox_max_x;
    s32 bbox_max_z;
    s32 prop_enabled;
    f32 rot_step;
} MidgardDungeonZoneProp;

typedef struct MidgardDungeonZoneDef {
    s32 prop_count;
    s32 prop_pattern_count;
    s32 tile_size;
    s32 wall_subdivisions;
    char wall_corner_x[64];
    char wall_straight_x[64];
    char door_closed_x[64];
    char door_open_x[64];
    char sky_ceiling_x[64];
    char roof_fence_x[64];
    MidgardDungeonZoneProp props[16];
    s32 prop_patterns[4][64];
    s32 torch_count;
    s32 torch_mod;
    s32 torch_props[10];
    s32 floor_tex_count;
    char floor_tex[8][32];
    s32 wall_tex_count;
    char wall_tex[10][32];
    s32 ceil_tex_count;
    char ceil_tex[4][32];
    s32 monster_set_count;
    s32 monster_sets[8][32];
    s32 bgm_track;
    f32 ambient_rgb[3];
    f32 fog_rgb[3];
    f32 light_rgb[3];
} MidgardDungeonZoneDef;

typedef struct MidgardDungeonFloorDef {
    s32 zone_id;
    s32 subzone_id;
    char area_name_up[64];
    char area_name_down[64];
    s32 req_story_progress;
} MidgardDungeonFloorDef;

typedef struct MidgardMonsterTemplateDef {
    char anm_name[32];
    char class_name[32];
    s32 ai_style_count;
    s32 ai_styles[10];
    s32 equip_weapon;
    s32 equip_shield;
    s32 equip_special;
    s32 drop_chance_pct;
    s32 drop_categories[23];
    s32 is_boss_only;
} MidgardMonsterTemplateDef;

typedef struct MidgardDungeonState {
    s32 current_area;
    s32 current_floor;
    s32 current_subzone;
    s32 map_width;
    s32 map_height;
    s32 fog_enabled;
    s32 fog_color;
    f32 fog_start;
    f32 fog_end;
    f32 ambient_r;
    f32 ambient_g;
    f32 ambient_b;
    MidgardVec3f spawn_pos;
    f32 spawn_yaw;
    M_IDirect3DRMFrame *world_frame;
    M_IDirect3DRMLight *ambient_light;
    M_IDirect3DRMLight *point_light;
    M_HGLOBAL idx_mem;
    M_HGLOBAL str_mem;
    s32 sector_count;
    MidgardDungeonSector sectors[128];
    MidgardDungeonCell cells[MIDGARD_MAP_MAX_DIM][MIDGARD_MAP_MAX_DIM];
    s32 prop_active[50];
    s32 prop_state[50];
    s32 prop_triggers[50];
    M_IDirect3DRMFrame *prop_frames[50];
    M_IDirect3DRMFrame *prop_subframes[50];
    M_IDirect3DRMMeshBuilder *prop_meshes[50];
    MidgardStageActor stage_actors[50];
    s32 cutscene_dragon_part_state;
    s32 boss_room_index;
    M_IDirect3DRMFrame *minimap_frame;
    s32 bgm_started;
    s32 stage_transition_busy;
    s32 collider_high_water;
    s32 spawn_zone_guard;
} MidgardDungeonState;

#endif /* MIDGARD_TYPES_DUNGEON_H */
