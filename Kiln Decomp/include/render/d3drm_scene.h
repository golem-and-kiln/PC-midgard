#ifndef MIDGARD_RENDER_D3DRM_SCENE_H
#define MIDGARD_RENDER_D3DRM_SCENE_H

/* =========================================================================
 * Direct3DRM Scene Graph, Frame Transform & MeshBuilder Helpers
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"

u32 D3drm_BppToDdbdFlag(s32 bpp);
M_HRESULT D3drm_SetSceneBackgroundImageFile(const char *file_path);
M_HRESULT D3drm_WalkFrameHierarchy(
    M_IDirect3DRMFrame *frame, void *user_ctx,
    s32 (*frame_cb)(M_IDirect3DRMFrame *, void *),
    s32 (*visual_cb)(M_IDirect3DRMFrame *, void *, void *));
M_HRESULT D3drm_CreateFrame(M_IDirect3DRMFrame **out_frame, M_IDirect3DRMFrame *parent);
M_HRESULT D3drm_DetachAndReleaseFrame(M_IDirect3DRMFrame **frame_ptr);
M_HRESULT D3drm_ResetCameraAndViewport(void *unused_ctx);
void D3drm_ReleaseCameraFrame(void);
M_HRESULT D3drm_AddFrameLight(
    M_IDirect3DRMFrame *frame, u32 light_type, f32 r, f32 g, f32 b, M_IDirect3DRMLight **out_light);
M_HRESULT D3drm_CreateAnimationSet(M_IDirect3DRMAnimationSet **out_anim_set);
M_HRESULT D3drm_CreateMaterialWhite(M_IDirect3DRMMaterial **out_mat, f32 spec_power);
M_HRESULT D3drm_CreateMeshBuilder(M_IDirect3DRMMeshBuilder **out_builder);
M_HRESULT D3drm_CreateFace(M_IDirect3DRMFace **out_face);
M_HRESULT D3drm_CreateUserVisual(void *cb, void *arg, void **out_visual);
M_HRESULT D3drm_CreateShadowVisual(
    void *visual, M_IDirect3DRMLight *light, f32 px, f32 py, f32 pz,
    f32 nx, f32 ny, f32 nz, void **out_visual);
M_HRESULT D3drm_SetRenderQuality(u32 quality);
M_HRESULT D3drm_SetTextureQuality(u32 tex_quality);
M_HRESULT D3drm_SetDitherEnable(M_BOOL dither);
M_HRESULT D3drm_SetFramePosition(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z);
M_HRESULT D3drm_GetFramePosition(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, MidgardVec3f *out_pos);
M_HRESULT D3drm_SetFrameOrientation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    f32 dx, f32 dy, f32 dz, f32 ux, f32 uy, f32 uz);
M_HRESULT D3drm_GetFrameOrientation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    MidgardVec3f *out_dir, MidgardVec3f *out_up);
M_HRESULT D3drm_SetFrameVelocity(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 vx, f32 vy, f32 vz, M_BOOL rot);
M_HRESULT D3drm_GetFrameVelocity(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    MidgardVec3f *out_vel, M_BOOL rot);
M_HRESULT D3drm_SetFrameRotation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z, f32 theta);
M_HRESULT D3drm_GetFrameRotation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, MidgardVec3f *out_axis, f32 *out_theta);
M_HRESULT D3drm_LookAtFrame(M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *target, M_IDirect3DRMFrame *ref);
M_HRESULT D3drm_SetSceneLightRGB(f32 r, f32 g, f32 b);
M_HRESULT D3drm_LoadCachedTexture(M_IDirect3DRMTexture **out_tex, const char *file_path);
void D3drm_TextureDestroyCallback(void *obj, void *arg);
M_HRESULT D3drm_LoadFrameHierarchy(
    M_IDirect3DRMFrame **out_frame, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **), M_IDirect3DRMFrame *parent);
void D3drm_LoadTextureCallback(const char *tex_name, void *context_path, M_IDirect3DRMTexture **out_tex);
s32 D3drm_SetMeshBuilderPerspectiveCallback(M_IDirect3DRMFrame *unused_frame, void *visual, void *unused_ctx);
M_HRESULT D3drm_LoadMeshBuilderFile(
    M_IDirect3DRMMeshBuilder **out_mb, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **));
M_HRESULT D3drm_LoadAnimationSetFile(
    M_IDirect3DRMAnimationSet **out_anim_set, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **), M_IDirect3DRMFrame *root);
M_HRESULT D3drm_SetSceneBackgroundRGB(f32 r, f32 g, f32 b);
M_HRESULT D3drm_SetSceneBackgroundColor(M_D3DCOLOR color);

#endif /* MIDGARD_RENDER_D3DRM_SCENE_H */
