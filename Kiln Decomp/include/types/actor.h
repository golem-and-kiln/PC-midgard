#ifndef MIDGARD_TYPES_ACTOR_H
#define MIDGARD_TYPES_ACTOR_H

/* =========================================================================
 * Village NPCs, Dungeon Props & Spell / Particle Effect Nodes
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"
#include "types/player.h"

typedef struct MidgardNpcActor {
    s32 active;
    s32 npc_id;
    s32 role;
    s32 anim_frame;
    MidgardVec3f pos;
    f32 yaw;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMMeshBuilder *mesh;
    char label[32];
    s32 struct_size;
    s32 actor_kind;
    u32 state_bits;
    s32 boss_flag;
    MidgardPlayerStats stats;
    MidgardItemSlot drop_item;
    MidgardPlayerActor actor;
} MidgardNpcActor;

typedef struct MidgardSpellEffect {
    s32 active;
    s32 effect_type;
    s32 lifetime;
    s32 max_lifetime;
    s32 owner_is_player;
    s32 damage;
    MidgardVec3f pos;
    MidgardVec3f vel;
    f32 radius;
    f32 alpha;
    M_IDirect3DRMFrame *frame;
    M_IDirect3DRMMeshBuilder *mesh;
    M_HLOCAL extra_mem;
} MidgardSpellEffect;

typedef struct MidgardParticleBillboardNode {
    M_IDirect3DRMFrame *ref_frame;
    MidgardVec3f local_pos;
    f32 size_a;
    f32 size_b;
    f32 size_c;
    u32 color_inner;
    u32 color_outer;
    f32 z_bias;
} MidgardParticleBillboardNode;

typedef struct MidgardTrailSample {
    MidgardVec3f inner_pos;
    MidgardVec3f outer_pos;
    f32 anim_phase;
} MidgardTrailSample;

typedef struct MidgardTrailRibbonNode {
    MidgardPlayerActor *actor;
    M_IDirect3DRMFrame *attach_frame;
    M_IDirect3DRMFrame *edge_frame;
    M_IDirect3DRMFrame *edge_ref;
    M_IDirect3DRMFrame *base_frame;
    u32 color_inner;
    u32 color_outer;
    f32 max_age;
    f32 last_phase;
    f32 start_phase;
    f32 end_phase;
    s32 sample_count;
    MidgardTrailSample samples[40];
} MidgardTrailRibbonNode;

typedef struct MidgardParticleBurstNode {
    MidgardParticleBillboardNode particles[16];
    MidgardVec3f velocities[16];
    u32 color_light;
    u32 color_inner;
    u32 color_outer;
    M_IDirect3DRMLight *light;
    f32 elapsed_s;
    f32 life_s;
    f32 size_val;
    s32 additive_flag;
} MidgardParticleBurstNode;

typedef struct MidgardBillboardSpriteNode {
    s32 kind;
    u32 tex_handle;
    s32 bmp_width;
    s32 bmp_height;
    MidgardVec3f pos;
    MidgardVec3f dir;
    MidgardVec3f up;
    M_IDirect3DRMFrame *owner_frame;
    M_IDirect3DRMFrame *parent_frame;
    f32 elapsed_s;
    M_IDirect3DRMLight *light;
    f32 x_min;
    f32 y_min;
    f32 x_max;
    f32 y_max;
    s32 frame_counter;
} MidgardBillboardSpriteNode;

typedef struct MidgardBurstPreset {
    s32 mode_y_abs;
    u32 color_light;
    u32 color_inner;
    u32 color_outer;
    s32 spread_or_life;
    f32 center_radius;
    f32 particle_size;
    s32 has_center_glow;
} MidgardBurstPreset;

typedef struct MidgardBillboardPreset {
    s32 kind;
    const char *bmp_fmt;
    f32 x_min;
    f32 y_min;
    f32 x_max;
    f32 y_max;
} MidgardBillboardPreset;

typedef struct MidgardEmitterPreset {
    u32 color_outer;
    u32 color_inner;
    f32 center_glow_z_bias;
    f32 max_radius;
    f32 duration_s;
} MidgardEmitterPreset;

typedef struct MidgardParticleEmitterNode {
    void *visuals[40];
    MidgardParticleBillboardNode particles[40];
    f32 radii[40];
    MidgardVec3f dirs[40];
    M_IDirect3DRMFrame *owner_frame;
    M_IDirect3DRMFrame *parent_frame;
    MidgardVec3f offset;
    f32 max_radius;
    u32 color_inner;
    u32 color_outer;
    M_IDirect3DRMLight *light;
    f32 elapsed_s;
    f32 duration_s;
} MidgardParticleEmitterNode;

typedef struct MidgardRibbonPreset {
    s32 mode;
    u32 color_inner;
    u32 color_outer;
    f32 z_bias;
    f32 beam_width;
} MidgardRibbonPreset;

typedef struct MidgardRibbonTrailNode {
    s32 mode;
    M_IDirect3DRMLight *light;
    M_IDirect3DRMFrame *ref_frame;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 rot_y;
    f32 rot_x;
    MidgardParticleBillboardNode billboard;
} MidgardRibbonTrailNode;

typedef struct MidgardShockwaveNode {
    M_IDirect3DRMFrame *owner_frame;
    u32 color_center;
    u32 color_edge;
    f32 radius;
    f32 z_offset;
    s32 segments;
    f32 elapsed_s;
    f32 duration_s;
    f32 expand_speed;
    s32 additive;
} MidgardShockwaveNode;

typedef struct MidgardBarrierRay {
    f32 angle_deg;
    f32 half_width_deg;
    f32 rot_speed;
    f32 pulse_speed;
    f32 pulse_phase;
} MidgardBarrierRay;

typedef struct MidgardBarrierPreset {
    u32 color_inner;
    u32 color_outer;
    f32 center_glow_z_bias;
    f32 radius;
} MidgardBarrierPreset;

typedef struct MidgardBarrierAuraNode {
    MidgardParticleBillboardNode cores[2];
    MidgardBarrierRay rays[6];
    M_IDirect3DRMFrame *owner_frame;
    M_IDirect3DRMFrame *parent_frame;
    MidgardVec3f offset;
    f32 radius;
    u32 color_inner;
    u32 color_outer;
    M_IDirect3DRMLight *light;
} MidgardBarrierAuraNode;

typedef struct MidgardProjectileBurstPreset {
    u32 color_inner;
    u32 color_outer;
    s32 spread;
    f32 z_bias;
    f32 size;
    f32 duration_s;
} MidgardProjectileBurstPreset;

typedef struct MidgardProjectileBurstNode {
    MidgardParticleBillboardNode particles[16];
    MidgardVec3f targets[16];
    u32 color_inner;
    u32 color_outer;
    M_IDirect3DRMLight *light;
    f32 elapsed_s;
    f32 spread;
    f32 size;
    f32 duration_s;
} MidgardProjectileBurstNode;

typedef struct MidgardRadialShardVert {
    MidgardVec3f pos;
    u32 color;
} MidgardRadialShardVert;

typedef struct MidgardRadialShardNode {
    M_IDirect3DRMFrame *owner_frame;
    MidgardRadialShardVert verts[3];
    u32 fade_color;
    f32 elapsed_s;
    f32 duration_s;
} MidgardRadialShardNode;

typedef struct MidgardWeaponAuraNode {
    M_IDirect3DRMLight *light;
    void *visual;
    MidgardParticleBillboardNode billboard;
    f32 base_size;
    u32 base_inner;
    u32 base_outer;
    f32 remaining_s;
} MidgardWeaponAuraNode;

typedef struct MidgardSocketEffectPreset {
    u32 color_inner;
    u32 color_outer;
    u32 light_color;
    f32 z_bias;
    f32 half_size;
    f32 light_attenuation;
    s32 shadow_copy;
} MidgardSocketEffectPreset;

#endif /* MIDGARD_TYPES_ACTOR_H */
