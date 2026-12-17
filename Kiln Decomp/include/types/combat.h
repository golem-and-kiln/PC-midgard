#ifndef MIDGARD_TYPES_COMBAT_H
#define MIDGARD_TYPES_COMBAT_H

/* =========================================================================
 * Enemy Templates, Active Encounters, Damage & Drop Tables
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"

#define MIDGARD_MAX_ACTIVE_ENEMIES 64

typedef struct MidgardEnemyTemplate {
    s32 enemy_id;
    char name[32];
    char mesh_name[32];
    s32 max_hp;
    s32 atk;
    s32 def;
    s32 exp_reward;
    s32 gold_reward;
    s32 drop_table_id;
    s32 ai_type;
    s32 element;
    f32 move_speed;
    f32 attack_range;
    f32 aggro_range;
    f32 hit_radius;
} MidgardEnemyTemplate;

typedef struct MidgardEnemyInstance {
    s32 active;
    s32 alive;
    s32 template_id;
    s32 hp;
    s32 max_hp;
    s32 state;
    s32 state_timer;
    s32 hit_flash_timer;
    s32 attack_cooldown;
    s32 status_bits;
    s32 sector_index;
    MidgardVec3f pos;
    MidgardVec3f home_pos;
    MidgardVec3f dir;
    f32 yaw;
    f32 scale;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMMeshBuilder *mesh;
} MidgardEnemyInstance;

typedef struct MidgardStatusRecord {
    s32 level;
    s32 required_exp;
    s32 hp_gain;
    s32 mp_gain;
    s32 str_gain;
    s32 int_gain;
    s32 dex_gain;
    s32 vit_gain;
} MidgardStatusRecord;

typedef struct MidgardCombatSummary {
    s32 battle_active;
    s32 boss_encounter;
    s32 target_enemy_index;
    s32 last_damage_dealt;
    s32 last_damage_taken;
    s32 combo_count;
    s32 level_up_pending;
} MidgardCombatSummary;

#endif /* MIDGARD_TYPES_COMBAT_H */
