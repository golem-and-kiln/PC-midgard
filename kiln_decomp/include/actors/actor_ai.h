#ifndef MIDGARD_ACTORS_ACTOR_AI_H
#define MIDGARD_ACTORS_ACTOR_AI_H

/* =========================================================================
 * Dungeon Automap Projection, D3D2 Primitive Renderer & Particle Billboards
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

void Actor_LoadVillageState(void);
void ActorAi_WriteAutomapQuadVerts(
    M_SCREEN_QUAD_VERTEX *verts,
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3,
    s32 r, s32 g, u32 b, s32 a0, s32 a1, s32 a2, s32 a3);
s32 ActorAi_CalcAutomapAlpha(f32 dx, f32 dy_unused, f32 dz);
void ActorAi_ProjectAutomapQuad(
    M_SCREEN_QUAD_VERTEX *verts, s32 x0, s32 z0, s32 x1, s32 z1,
    u32 r, u32 g, u32 b);
void ActorAi_RebuildAutomapGeometry(void);
void ActorAi_DrawAutomapMarker(
    s32 cx, s32 cy, s32 radius, s32 r, s32 g, u32 b, s32 alpha);
u32 ActorAi_GetMapGridHeight(void);
void Actor_SubmitScreenQuadStrip(
    const void *vertices, s32 vertex_count, s32 primitive_type,
    s32 textured, s32 additive, s32 unused);
s32 ActorAi_RenderD3dPrimitives(
    const void *vertices, s32 vert_type, u32 vertex_count, s32 primitive_type,
    s32 textured, s32 flip_winding, const s32 *clip_rect, s32 additive);
void ActorAi_CreateBlendMaterial(u32 tex_handle);
u32 Actor_BlendColorChannels(u32 color_a, u32 color_b, f32 blend_t);
u32 Actor_SubmitParticleBillboard(void *particle_state);
f32 ActorAi_MeasureBillboardScreenRadius(f32 radius, const MidgardVec3f *view_pos);
u32 ActorAi_CreateParticleBillboard(
    void **out_vis, M_IDirect3DRMFrame *ref_frame,
    f32 size_a, u32 color_inner, u32 color_outer, f32 z_bias);
u32 ActorAi_ParticleBillboardVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void ActorAi_ParticleBillboardDestroyCb(void *obj, void *ctx);
u32 ActorAi_SpawnTrailRibbonSegment(void *actor_slot, void *trail_entry, s32 preset_idx);
u32 ActorAi_TrailRibbonVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp);
void ActorAi_TrailRibbonBoneDestroyCb(void *obj, void *ctx);
void ActorAi_TrailRibbonFrameDestroyCb(void *obj, void *ctx);
u32 Actor_SpawnParticleBurst(void *out_frame, s32 preset_id);

#endif /* MIDGARD_ACTORS_ACTOR_AI_H */
