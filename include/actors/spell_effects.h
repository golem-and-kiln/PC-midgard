#ifndef MIDGARD_ACTORS_SPELL_EFFECTS_H
#define MIDGARD_ACTORS_SPELL_EFFECTS_H

/* =========================================================================
 * Spell VFX Primitives, Particle Emitters & Screen-Space Gradient Overlays
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

u32 SpellFx_ParticleBurstVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_ParticleBurstMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_ParticleBurstDestroyCb(void *obj, void *ctx);
u32 SpellFx_CreateActorShadowVisual(void *out_vis, void *actor_slot);
u32 SpellFx_ActorShadowVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_RenderProjectedDisc(
    f32 cx, f32 cy, f32 cz, f32 radius, u32 center_color, u32 rim_color, s32 textured);
void SpellFx_ActorShadowMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
u32 SpellFx_AttachRibbonTrail(
    void *target_frame_out, void *trail_params, u32 width_or_flags,
    f32 lifetime_s, f32 p5, f32 p6, f32 p7, s32 preset_id);
u32 SpellFx_RibbonTrailVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
s32 SpellFx_ClipBeamSegmentNearZ(
    MidgardVec3f *start_out, MidgardVec3f *end_out, f32 *start_width, f32 *end_width,
    f32 *start_clip, f32 *end_clip);
void SpellFx_RibbonTrailMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_RibbonTrailDestroyCb(void *obj, void *ctx);
void Fx_DrawGradientBar(
    M_IDirectDrawSurface *surface, s32 x1, s32 y1, s32 x2, s32 y2,
    u32 start_color, u32 end_color, s32 fill_percent);
void SpellFx_ShutdownSpriteTextures(void);
void SpellFx_ReleaseSpriteTextureHolders(void);
u32 SpellFx_DrawSpriteQuad(void *vis, void *ctx, s32 reason, void *dev, void *vp);

u32 SpellFx_SpawnParticleEmitter(void *out_frame, void *parent_frame, s32 preset_id);
u32 SpellFx_ParticleEmitterVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_ParticleEmitterMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_ParticleEmitterParentDestroyCb(void *obj, void *ctx);
void SpellFx_ParticleEmitterSelfDestroyCb(void *obj, void *ctx);
u32 SpellFx_SpawnShockwaveRing(void *out_frame, s32 preset_id);
u32 SpellFx_ShockwaveRingVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_ShockwaveRingMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_ShockwaveRingDestroyCb(void *obj, void *ctx);
s32 SpellFx_SpawnOrUpdateProjectile(void **out_handle, s32 preset_id);
u32 SpellFx_ProjectileBurstVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_ProjectileBurstMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_ProjectileBurstDestroyCb(void *obj, void *ctx);
u32 SpellFx_SpawnRadialBurst(void *out_frame, s32 preset_id);
void SpellFx_RadialBurstParentMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_RadialBurstDestroyCb(void *obj, void *ctx);
void *SpellFx_SpawnRadialShard(
    M_IDirect3DRMFrame *parent_frame,
    const MidgardVec3f *a0, const MidgardVec3f *a1,
    const MidgardVec3f *b0, const MidgardVec3f *b1,
    const MidgardVec3f *c0, const MidgardVec3f *c1,
    u32 col_a, u32 col_b, u32 col_c, f32 duration_s);
u32 SpellFx_RadialShardVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_RadialShardMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
f32 *SpellFx_CalcVec3Midpoint(f32 *dst, const f32 *a, const f32 *b);

u32 SpellFx_SpawnBarrierAura(void *out_frame, void *parent_frame, s32 preset_id);
u32 SpellFx_BarrierAuraVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_BarrierAuraMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_BarrierAuraSelfDestroyCb(void *obj, void *ctx);
void SpellFx_BarrierAuraParentDestroyCb(void *obj, void *ctx);
u32 SpellFx_AttachWeaponAura(void *out_frame, void *parent_frame, s32 duration_ms, f32 decay_rate);
u32 SpellFx_WeaponAuraVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_WeaponAuraMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
u32 SpellFx_AttachSocketEffect(void *frame, void *sub_frame, s32 socket_id);
u32 SpellFx_SocketEffectVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void SpellFx_SocketEffectMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void SpellFx_SocketEffectDestroyCb(void *obj, void *ctx);

#endif /* MIDGARD_ACTORS_SPELL_EFFECTS_H */
