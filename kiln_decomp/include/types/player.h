#ifndef MIDGARD_TYPES_PLAYER_H
#define MIDGARD_TYPES_PLAYER_H

/* =========================================================================
 * Player Profile, Stats, Equipment, Skeleton Animation & Class Data Types
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"

#define MIDGARD_MAX_INVENTORY_SLOTS  100
#define MIDGARD_MAX_STORAGE_SLOTS    128
#define MIDGARD_MAX_SPELLS           32
#define MIDGARD_EQUIP_SLOT_COUNT     8
#define MIDGARD_SKILL_COUNT          7
#define MIDGARD_ANM_CACHE_COUNT      50
#define MIDGARD_SFX_CACHE_COUNT      50

typedef struct MidgardComputedStats {
    s32 hp;
    s32 max_hp;
    f32 mp;
    f32 max_mp;
    s32 profession;
    s32 exp;
    s32 level;
    s32 gold;
    s32 str;
    s32 intl;
    s32 agi;
    s32 res;
} MidgardComputedStats;

typedef struct MidgardAnmAnimDef {
    u32 start_frame;
    u32 end_frame;
    s32 move_speed_cm;
} MidgardAnmAnimDef;

typedef struct MidgardAnmTrackDef {
    u32 anim_key;
    s32 bone_idx;
    s32 sfx_idx;
    f32 min_dist;
    f32 max_dist;
} MidgardAnmTrackDef;

typedef struct MidgardAnmTrailDef {
    u32 start_frame;
    u32 end_frame;
    s32 bone_idx;
    u32 zone_and_flags;
    u32 hit_radius;
    s32 damage_pct;
    s32 cam_turn_cdeg;
    s32 sfx_indices[2];
    f32 sfx_min_dist;
    f32 sfx_max_dist;
    s32 particle_presets[2];
    s32 effect_kind;
} MidgardAnmTrailDef;

typedef struct MidgardAnmHeader {
    s32 magic_00;
    u32 anim_count;
    MidgardAnmAnimDef *anim_defs;
    u32 track_count;
    MidgardAnmTrackDef *track_defs;
    s32 reserved_14;
    char *sfx_names;
    u32 bone_count;
    char *bone_names;
    u32 trail_count;
    MidgardAnmTrailDef *trail_defs;
    char x_rel_path[20];
    u32 collider_radius;
    u32 move_speeds_ms[4];
    u32 spin_speed_ms;
    void *x_file_mem;
    u32 x_file_size;
} MidgardAnmHeader;

typedef struct MidgardAnimTrackEntry {
    MidgardAnmTrackDef *track_def;
    M_IDirect3DRMFrame *bone_frame;
    s32 sfx_cache_idx;
    M_IDirectSoundBuffer *sfx_buf;
    M_IDirectSound3DBuffer *sfx_3d_buf;
    s32 active_flag;
    s32 sfx_playing_flag;
} MidgardAnimTrackEntry;

typedef struct MidgardWeaponTrailEntry {
    MidgardAnmTrailDef *trail_def;
    M_IDirect3DRMFrame *attach_frame;
    M_IDirect3DRMFrame *trail_frame;
    s32 sfx_cache_indices[2];
    M_IDirectSoundBuffer *sfx_bufs[2];
    M_IDirectSound3DBuffer *sfx_3d_bufs[2];
    s32 sfx_playing_flags[2];
    s32 active_state;
    s32 hit_registered;
} MidgardWeaponTrailEntry;

typedef struct MidgardAnmCacheEntry {
    char file_name[16];
    s32 ref_count;
    MidgardAnmHeader *header;
} MidgardAnmCacheEntry;

typedef struct MidgardSfxCacheEntry {
    char file_name[16];
    s32 ref_count;
    M_IDirectSoundBuffer *buffer;
} MidgardSfxCacheEntry;

typedef struct MidgardBoneOffsetLink {
    M_IDirect3DRMFrame *child_frame;
    M_IDirect3DRMFrame *bone_frame;
    MidgardVec3f offset;
} MidgardBoneOffsetLink;

typedef struct MidgardCharClassDef {
    char name[32];
    s32 base_hp;
    s32 hp_per_lv;
    s32 base_mp;
    s32 mp_per_lv;
    s32 base_str;
    s32 str_per_lv;
    s32 base_int;
    s32 int_per_lv;
    s32 base_agi;
    s32 agi_per_lv;
    s32 base_res;
    s32 res_per_lv;
    s32 start_exp_base;
    char start_weapon[32];
    char start_shield[32];
    char start_armor[32];
} MidgardCharClassDef;

typedef struct MidgardPlayerStats {
    char name[32];
    s32 profession;
    s32 gender;
    s32 level;
    s32 exp;
    s32 next_exp;
    s32 hp;
    s32 max_hp;
    s32 mp;
    s32 max_mp;
    s32 str;
    s32 intl;
    s32 dex;
    s32 vit;
    s32 luc;
    s32 atk;
    s32 def;
    s32 matk;
    s32 mdef;
    s32 gold;
    s32 floor_depth;
    s32 max_floor_reached;
    s32 kills;
    s32 steps;
    s32 equipped_weapon;
    s32 equipped_shield;
    s32 equipped_armor;
    s32 equipped_helm;
    s32 equipped_ring;
    s32 equipped_magic;
    s32 status_flags;
    s32 play_seconds;
    char profession_title[32];
    f32 mp_f;
    f32 max_mp_f;
    s32 equipped_slots[MIDGARD_EQUIP_SLOT_COUNT];
    s32 active_skill_id;
    s32 quick_item_slot;
    s32 skill_xp[MIDGARD_SKILL_COUNT];
    s32 dress_egg_count;
    s32 portal_return_floor;
    s32 death_fx_done;
    s32 unknown_base_48;
} MidgardPlayerStats;

typedef struct MidgardPlayerActor {
    M_IDirect3DRMFrame *root_frame;
    M_IDirect3DRMFrame *head_frame;
    M_IDirect3DRMFrame *bust_frame;
    M_IDirect3DRMFrame *body_frame;
    M_IDirect3DRMFrame *palm_left;
    M_IDirect3DRMFrame *palm_right;
    M_IDirect3DRMFrame *knee_left;
    M_IDirect3DRMFrame *knee_right;
    M_IDirect3DRMFrame *foot_left;
    M_IDirect3DRMFrame *foot_right;
    M_IDirect3DRMFrame *weapon_edge;
    M_IDirect3DRMFrame *weapon_hilt;
    MidgardVec3f pos;
    MidgardVec3f vel;
    f32 yaw;
    f32 pitch;
    f32 move_speed;
    f32 anim_phase;
    s32 anim_state;
    s32 attack_timer;
    s32 guard_active;
    s32 dash_active;
    s32 invincible_timer;
    s32 spell_cooldown;
    s32 active_spell_id;
    s32 actor_anim_slot;
    u32 body_visible_flag;
    s32 active_flag;
    s32 struct_size;
    s32 armor_model_state;
    s32 collider_handle;
    s32 slime_transform_active;
    s32 lock_target_idx;
    s32 input_block_flag;
    M_IDirect3DRMFrame *weapon_attach_frame;
    M_IDirect3DRMFrame *shield_attach_frame;
    M_IDirect3DRMFrame *edge01_frame;
    M_IDirect3DRMFrame *hilt01_frame;
    M_IDirect3DRMFrame *edge02_frame;
    M_IDirect3DRMFrame *hilt02_frame;
    M_IDirect3DRMFrame *weapon_trail_frame;
    M_IDirect3DRMFrame *shadow_attach_frame;
    u32 body_anim_flags;
    s32 current_anim_id;
    s32 next_idle_anim;
    M_IDirect3DRMAnimationSet *anim_set;
    s32 action_locked_flag;
    void *last_hit_ctx;
    s32 queued_spell_id;
    s32 combo_step;
    u32 combo_window_flags;
    f32 barrier_timer;
    s32 barrier_type;
    s32 spell_power_level;
    s32 interaction_lock;
    s32 active_buff_flag;
    s32 dual_weapon_flag;
    u32 track_count;
    MidgardAnimTrackEntry anim_tracks[50];
    u32 trail_count;
    MidgardWeaponTrailEntry trail_entries[32];
    void *anim_header;
    MidgardAnmHeader *anm_data;
    void *anim_ctx;
} MidgardPlayerActor;

#endif /* MIDGARD_TYPES_PLAYER_H */
