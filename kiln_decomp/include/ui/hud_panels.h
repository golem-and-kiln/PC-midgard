#ifndef MIDGARD_UI_HUD_PANELS_H
#define MIDGARD_UI_HUD_PANELS_H

/* =========================================================================
 * Panorama Backdrop, 3D Visual Helpers, Projectile VFX & Toast Overlay
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

s32 Hud_ReleaseBackdropSurface(void);
u32 Hud_ReloadBackdropSurfaceNamed(const char *path);
void Hud_ReloadBackdropSurface(void);
void Hud_ShadowVisualCallback(M_IDirect3DRMFrame *frame, void *visual, void **out_vis);
void Hud_DrawPanoramaBackdrop(f32 delta_s);
u32 Hud_ResetSceneSkyAndSprites(void);
u32 Hud_CreateFloorGridMesh(M_IDirect3DRMFrame **out_frame, const char *tex_name, s32 tile_size, s32 grid_half);
void Hud_DestroyFloorGridVisualCallback(void *obj, M_IDirect3DRMFrame **frame_ref);
u32 Hud_CreateQuadMeshVisual(M_IDirect3DRMMeshBuilder **out_mb, const char *tex_name, f32 width, f32 height);
u32 Hud_CreateBillboardSprite(
    const char *res_name, s32 offset_x, s32 offset_y,
    f32 world_x, f32 world_y, f32 world_z,
    M_IDirect3DRMFrame **frame_ref, M_IDirect3DRMFrame *parent_frame);
u32 Hud_BillboardSpriteRenderCallback(u32 unused_arg, void *ctx, s32 reason);
void Hud_DestroyBillboardSpriteCallback(void *obj, void *ctx);
u32 Hud_CreatePointLightOnFrame(
    f32 x, f32 y, f32 z,
    f32 r, f32 g, f32 b,
    f32 quadratic_att, M_IDirect3DRMFrame *parent_frame);
u32 Hud_SpawnProjectileFx(
    void *caster_actor, void *target_actor, void *hit_payload,
    const MidgardVec3f *spawn_pos, const MidgardVec3f *dir_vel, s32 preset_id);
void Hud_ProjectileMoveCallback(M_IDirect3DRMFrame *frame, void *ctx);
u32 Hud_ProjectileRenderCallback(u32 unused_arg, void *ctx, s32 reason);
void Hud_ProjectileTickCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void Hud_ProjectileTargetDestroyCallback(void *obj, void *ctx);
void Hud_ProjectileDestroyCallback(void *obj, void *ctx);
u32 Hud_ProjectileImpactCallback(void *unused_obj, void *ctx);
void Hud_ProjectileCollisionMoveCallback(M_IDirect3DRMFrame *frame, void *ctx);
u32 Hud_CreateTrailBeamVisual(
    void *caster_actor, void *source_actor,
    const MidgardVec3f *spawn_pos, void *hit_ctx, f32 timer_s);
void Hud_TrailBeamMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void Hud_DestroyTrailBeamCallback(void *obj, void *ctx);
void Hud_ShowToastMessage(s32 duration_sec, const char *fmt, ...);

#endif /* MIDGARD_UI_HUD_PANELS_H */
