/* HUD backdrop panorama, Direct3DRM scene/quad builders, projectile VFX & toast messages. */

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "game_globals.h"
#include "ui/hud_panels.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_surface.h"
#include "audio/dsound_sfx.h"
#include "combat/combat_core.h"
#include "dungeon/dungeon_loader.h"
#include "actors/actor_ai.h"
#include "actors/npc_dialogue.h"
#include "actors/spell_effects.h"

#define HUD_TRANSPARENT_MAGENTA 0x00FF00FFU
#define HUD_PI_DOUBLE           3.1415926535
#define HUD_QUARTER_PI_F        0.7853982f
#define HUD_PROJ_LIGHT_ATT      0.0001f

static M_IDirect3DRMFrame *g_sky_root_frame = NULL;
static M_IDirect3DRMFrame *g_sky_front_frame = NULL;
static M_IDirect3DRMFrame *g_sky_back_frame = NULL;
static M_IDirect3DRMLight *g_sky_light = NULL;

/* ========================================================================= */
/* 1. Panorama Backdrop & Sky Light Lifecycle                                */
/* ========================================================================= */

s32 Hud_ReleaseBackdropSurface(void)
{
    const char *full_path;
    M_HBITMAP bmp;
    M_RECT bounds;

    if (g_hud_state.backdrop_path[0] == '\0') {
        return 1;
    }

    full_path = Vfs_FormatAssetPath(1, g_hud_state.backdrop_path, &bounds, NULL);
    bmp = Gfx_LoadBitmapResOrFile(full_path, &bounds);
    if (bmp != NULL) {
        g_hud_state.backdrop_width = bounds.right;
        g_hud_state.backdrop_height = bounds.bottom;
        g_hud_state.backdrop_surface = Gfx_CreateOffscreenSurface(bounds.right, bounds.bottom, 64U);
        if (g_hud_state.backdrop_surface != NULL) {
            Gfx_CopyBitmapToSurface(g_hud_state.backdrop_surface, bmp, &bounds, 0U);
            DeleteObject(bmp);
            return 1;
        }
        DeleteObject(bmp);
    }

    if (g_hud_state.backdrop_surface != NULL) {
        if (g_hud_state.backdrop_surface->lpVtbl->Release(g_hud_state.backdrop_surface) == 0U) {
            g_hud_state.backdrop_surface = NULL;
        }
    }
    return 0;
}

u32 Hud_ReloadBackdropSurfaceNamed(const char *path)
{
    if (g_hud_state.backdrop_surface != NULL) {
        if (g_hud_state.backdrop_surface->lpVtbl->Release(g_hud_state.backdrop_surface) == 0U) {
            g_hud_state.backdrop_surface = NULL;
        }
    }
    if (path == NULL || path[0] == '\0') {
        g_hud_state.backdrop_path[0] = '\0';
        return 1U;
    }
    lstrcpyA(g_hud_state.backdrop_path, path);
    return (u32)Hud_ReleaseBackdropSurface();
}

void Hud_ReloadBackdropSurface(void)
{
    if (g_hud_state.backdrop_surface != NULL) {
        if (g_hud_state.backdrop_surface->lpVtbl->Release(g_hud_state.backdrop_surface) == 0U) {
            g_hud_state.backdrop_surface = NULL;
        }
    }
}

void Hud_ShadowVisualCallback(M_IDirect3DRMFrame *frame, void *visual, void **out_vis)
{
    void *local_vis = NULL;

    if (out_vis == NULL) {
        out_vis = &local_vis;
    }
    D3drm_CreateShadowVisual(visual, g_sky_light, 0.0f, 0.1f, 0.0f, 0.0f, 1.0f, 0.0f, out_vis);
    frame->lpVtbl->AddVisual(frame, *out_vis);
}

void Hud_DrawPanoramaBackdrop(f32 delta_s)
{
    M_IDirect3DRMViewport *vp = g_render_ctx.viewport;
    M_IDirect3DRMFrame *cam = g_render_ctx.camera_frame;
    MidgardVec3f dir;
    MidgardVec3f up;
    MidgardVec3f world_pt;
    f32 screen_pt[4];
    M_RECT src_rect;
    s32 x_offset = 0;
    s32 y_offset = 0;
    s32 max_y;
    s32 copy_right;

    (void)delta_s;
    if (g_hud_state.backdrop_surface == NULL) {
        return;
    }

    if (g_render_ctx.screen_width < g_hud_state.backdrop_width) {
        f64 angle_norm;
        s32 horizon_y;

        D3drm_GetFrameOrientation(cam, NULL, &dir, &up);
        angle_norm = atan2((f64)dir.x, (f64)dir.z) / HUD_PI_DOUBLE;
        if (angle_norm < 0.0) {
            angle_norm += 2.0;
        }
        x_offset = (s32)((angle_norm * (f64)g_hud_state.backdrop_width) / 2.0);
        x_offset %= g_hud_state.backdrop_width;
        if (g_hud_state.backdrop_width == g_render_ctx.screen_width) {
            x_offset = 0;
        }

        world_pt.x = 0.0f;
        world_pt.y = 0.0f;
        world_pt.z = vp->lpVtbl->GetBack(vp);
        cam->lpVtbl->Transform(cam, &world_pt, &world_pt);
        vp->lpVtbl->Transform(vp, screen_pt, &world_pt);
        horizon_y = (s32)screen_pt[1];
        y_offset = (horizon_y - g_hud_state.backdrop_height) + 4;
    }

    vp->lpVtbl->Clear(vp);
    if (g_render_ctx.screen_height < y_offset + g_hud_state.backdrop_height) {
        max_y = g_render_ctx.screen_height;
    } else {
        max_y = y_offset + g_hud_state.backdrop_height;
    }
    vp->lpVtbl->ForceUpdate(vp, 0U, (u32)y_offset, (u32)g_render_ctx.screen_width, (u32)max_y);

    if (x_offset + g_render_ctx.screen_width < g_hud_state.backdrop_width) {
        copy_right = x_offset + g_render_ctx.screen_width;
    } else {
        copy_right = g_hud_state.backdrop_width;
    }
    SetRect(&src_rect, x_offset, 0, copy_right, g_hud_state.backdrop_height);
    Gfx_BltSurfaceRegion(
        g_render_ctx.back_surface, 0, y_offset, g_hud_state.backdrop_surface, &src_rect, 0U);

    if (src_rect.right - src_rect.left < g_render_ctx.screen_width) {
        SetRect(
            &src_rect,
            0,
            0,
            (x_offset + g_render_ctx.screen_width) - g_hud_state.backdrop_width,
            g_hud_state.backdrop_height);
        Gfx_BltSurfaceRegion(
            g_render_ctx.back_surface,
            g_render_ctx.screen_width - src_rect.right,
            y_offset,
            g_hud_state.backdrop_surface,
            &src_rect,
            0U);
    }
}

u32 Hud_ResetSceneSkyAndSprites(void)
{
    if (g_sky_root_frame == NULL && D3drm_CreateFrame(&g_sky_root_frame, NULL) != 0) {
        return 0U;
    }
    if (g_sky_front_frame == NULL && D3drm_CreateFrame(&g_sky_front_frame, g_sky_root_frame) != 0) {
        return 0U;
    }
    if (g_sky_back_frame == NULL && D3drm_CreateFrame(&g_sky_back_frame, g_sky_root_frame) != 0) {
        return 0U;
    }

    D3drm_SetFramePosition(g_sky_front_frame, g_sky_root_frame, 0.0f, 0.0f, -999.0f);
    D3drm_SetFramePosition(g_sky_back_frame, g_sky_root_frame, 0.0f, 0.0f, 999.0f);
    D3drm_SetFrameOrientation(
        g_sky_root_frame, NULL, 0.0f, -1.0f, 0.0f, -1.0f, 0.0f, 0.0f);
    if (g_sky_light == NULL) {
        D3drm_AddFrameLight(g_sky_root_frame, 3U, 0.0f, 0.0f, 0.0f, &g_sky_light);
    }
    D3drm_SetSceneBackgroundColor(0U);
    return 1U;
}

/* ========================================================================= */
/* 2. Direct3DRM Floor Grid & Quad Mesh Builders                             */
/* ========================================================================= */

u32 Hud_CreateFloorGridMesh(
    M_IDirect3DRMFrame **out_frame, const char *tex_name, s32 tile_size, s32 grid_half)
{
    M_IDirect3DRMTexture *tex = NULL;
    M_IDirect3DRMMeshBuilder *mb = NULL;
    M_IDirect3DRMMaterial *mat = NULL;
    M_IDirect3DRMFace *face = NULL;
    const char *full_path;
    s32 norm_idx;
    s32 gx;
    s32 gz;
    s32 i;
    s32 v_idx[4];

    full_path = Vfs_FormatAssetPath(8, tex_name);
    if (D3drm_LoadCachedTexture(&tex, full_path) != 0) {
        return 0U;
    }

    if (*out_frame == NULL) {
        D3drm_CreateFrame(out_frame, NULL);
    }
    D3drm_CreateMeshBuilder(&mb);
    D3drm_CreateMaterialWhite(&mat, 5.0f);
    mat->lpVtbl->SetSpecular(mat, 0.0f, 0.0f, 0.0f);
    mb->lpVtbl->SetMaterial(mb, mat);
    if (mat != NULL && mat->lpVtbl->Release(mat) == 0U) {
        mat = NULL;
    }

    norm_idx = mb->lpVtbl->AddNormal(mb, 0.0f, 1.0f, 0.0f);
    for (gz = -grid_half * tile_size; gz < grid_half * tile_size; gz += tile_size) {
        for (gx = -grid_half * tile_size; gx < grid_half * tile_size; gx += tile_size) {
            D3drm_CreateFace(&face);
            v_idx[0] = mb->lpVtbl->AddVertex(mb, (f32)gx, 0.0f, (f32)gz);
            v_idx[1] = mb->lpVtbl->AddVertex(mb, (f32)gx, 0.0f, (f32)(gz + tile_size));
            v_idx[2] = mb->lpVtbl->AddVertex(mb, (f32)(gx + tile_size), 0.0f, (f32)(gz + tile_size));
            v_idx[3] = mb->lpVtbl->AddVertex(mb, (f32)(gx + tile_size), 0.0f, (f32)gz);
            face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
            mb->lpVtbl->AddFace(mb, face);
            for (i = 0; i < 4; i++) {
                face->lpVtbl->AddVertexAndNormalIndexed(face, (u32)v_idx[i], (u32)norm_idx);
                if (g_setup_config.dither != 0) {
                    face->lpVtbl->SetTextureTopology(face, 0, 0);
                    switch (i) {
                    case 0:
                        face->lpVtbl->SetTextureCoordinates(face, 0U, 0.0f, 0.0f);
                        break;
                    case 1:
                        face->lpVtbl->SetTextureCoordinates(face, 1U, 0.0f, 1.0f);
                        break;
                    case 2:
                        face->lpVtbl->SetTextureCoordinates(face, 2U, 1.0f, 1.0f);
                        break;
                    case 3:
                        face->lpVtbl->SetTextureCoordinates(face, 3U, 1.0f, 0.0f);
                        break;
                    }
                }
            }
            if (g_setup_config.dither != 0) {
                face->lpVtbl->SetTexture(face, tex);
            }
            if (face != NULL && face->lpVtbl->Release(face) == 0U) {
                face = NULL;
            }
        }
    }

    if (tex != NULL && tex->lpVtbl->Release(tex) == 0U) {
        tex = NULL;
    }
    mb->lpVtbl->SetColorRGB(mb, 1.0f, 1.0f, 1.0f);
    mb->lpVtbl->SetQuality(mb, 1U);
    (*out_frame)->lpVtbl->AddVisual(*out_frame, mb);
    (*out_frame)->lpVtbl->AddMoveCallback(
        *out_frame, (void *)Hud_DestroyFloorGridVisualCallback, (void *)(size_t)tile_size);
    if (mb != NULL && mb->lpVtbl->Release(mb) == 0U) {
        mb = NULL;
    }
    return 1U;
}

void Hud_DestroyFloorGridVisualCallback(void *obj, M_IDirect3DRMFrame **frame_ref)
{
    M_IDirect3DRMFrame *frame = obj;
    f32 step = (f32)(size_t)frame_ref;
    MidgardVec3f rel_pos;

    D3drm_GetFramePosition(g_player_actor.root_frame, frame, &rel_pos);
    while (step < rel_pos.x) {
        D3drm_SetFramePosition(frame, frame, step, 0.0f, 0.0f);
        rel_pos.x -= step;
    }
    while (rel_pos.x < -step) {
        D3drm_SetFramePosition(frame, frame, -step, 0.0f, 0.0f);
        rel_pos.x += step;
    }
    while (step < rel_pos.z) {
        D3drm_SetFramePosition(frame, frame, 0.0f, 0.0f, step);
        rel_pos.z -= step;
    }
    while (rel_pos.z < -step) {
        D3drm_SetFramePosition(frame, frame, 0.0f, 0.0f, -step);
        rel_pos.z += step;
    }
}

u32 Hud_CreateQuadMeshVisual(
    M_IDirect3DRMMeshBuilder **out_mb, const char *tex_name, f32 width, f32 height)
{
    M_IDirect3DRMTexture *tex = NULL;
    M_IDirect3DRMFace *face = NULL;
    s32 norm_idx;
    s32 v_idx[3];
    s32 i;

    if (D3drm_LoadCachedTexture(&tex, tex_name) != 0) {
        return 0U;
    }

    tex->lpVtbl->Changed(tex, 1, 0);
    D3drm_CreateMeshBuilder(out_mb);
    norm_idx = (*out_mb)->lpVtbl->AddNormal(*out_mb, 0.0f, 1.0f, 0.0f);

    /* First triangle */
    D3drm_CreateFace(&face);
    face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
    v_idx[0] = (*out_mb)->lpVtbl->AddVertex(*out_mb, -width * 0.5f, height, 0.0f);
    v_idx[1] = (*out_mb)->lpVtbl->AddVertex(*out_mb, -width * 0.5f, 0.0f, 0.0f);
    v_idx[2] = (*out_mb)->lpVtbl->AddVertex(*out_mb, width * 0.5f, 0.0f, 0.0f);
    (*out_mb)->lpVtbl->AddFace(*out_mb, face);
    for (i = 0; i < 3; i++) {
        face->lpVtbl->AddVertexAndNormalIndexed(face, (u32)v_idx[i], (u32)norm_idx);
        if (g_setup_config.dither != 0) {
            face->lpVtbl->SetTextureTopology(face, 0, 0);
            if (i == 0) {
                face->lpVtbl->SetTextureCoordinates(face, 0U, 0.0f, 1.0f);
            } else if (i == 1) {
                face->lpVtbl->SetTextureCoordinates(face, 1U, 0.0f, 0.0f);
            } else {
                face->lpVtbl->SetTextureCoordinates(face, 2U, 1.0f, 0.0f);
            }
        }
    }
    if (g_setup_config.dither != 0) {
        face->lpVtbl->SetTexture(face, tex);
    }
    if (face != NULL && face->lpVtbl->Release(face) == 0U) {
        face = NULL;
    }

    /* Second triangle */
    D3drm_CreateFace(&face);
    face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
    v_idx[0] = (*out_mb)->lpVtbl->AddVertex(*out_mb, -width * 0.5f, height, 0.0f);
    v_idx[1] = (*out_mb)->lpVtbl->AddVertex(*out_mb, width * 0.5f, 0.0f, 0.0f);
    v_idx[2] = (*out_mb)->lpVtbl->AddVertex(*out_mb, width * 0.5f, height, 0.0f);
    (*out_mb)->lpVtbl->AddFace(*out_mb, face);
    for (i = 0; i < 3; i++) {
        face->lpVtbl->AddVertexAndNormalIndexed(face, (u32)v_idx[i], (u32)norm_idx);
        if (g_setup_config.dither != 0) {
            face->lpVtbl->SetTextureTopology(face, 0, 0);
            if (i == 0) {
                face->lpVtbl->SetTextureCoordinates(face, 0U, 0.0f, 1.0f);
            } else if (i == 1) {
                face->lpVtbl->SetTextureCoordinates(face, 1U, 1.0f, 0.0f);
            } else {
                face->lpVtbl->SetTextureCoordinates(face, 2U, 1.0f, 1.0f);
            }
        }
    }
    if (g_setup_config.dither != 0) {
        face->lpVtbl->SetTexture(face, tex);
    }
    if (face != NULL && face->lpVtbl->Release(face) == 0U) {
        face = NULL;
    }

    if (tex != NULL && tex->lpVtbl->Release(tex) == 0U) {
        tex = NULL;
    }
    return 1U;
}

/* ========================================================================= */
/* 3. Billboard Sprites & Point Lights                                       */
/* ========================================================================= */

u32 Hud_CreateBillboardSprite(
    const char *res_name, s32 offset_x, s32 offset_y,
    f32 world_x, f32 world_y, f32 world_z,
    M_IDirect3DRMFrame **frame_ref, M_IDirect3DRMFrame *parent_frame)
{
    const char *full_path;
    M_HBITMAP bmp;
    M_IDirectDrawSurface *surf = NULL;
    MidgardBillboardSprite *sprite = NULL;
    M_IDirect3DRMFrame *frame = NULL;
    void *uv_raw = NULL;
    M_IUnknown *uv;
    M_RECT bounds;
    u32 ck;

    full_path = Vfs_FormatAssetPath(1, res_name, &bounds, NULL);
    bmp = Gfx_LoadBitmapResOrFile(full_path, &bounds);
    if (bmp != NULL) {
        surf = Gfx_CreateOffscreenSurface(bounds.right, bounds.bottom, 2112U);
        if (surf != NULL) {
            Gfx_CopyBitmapToSurface(surf, bmp, &bounds, 0U);
            DeleteObject(bmp);
            bmp = NULL;
            ck = Gfx_ConvertRgbToSurfaceColor(surf, HUD_TRANSPARENT_MAGENTA);
            Gfx_SetSurfaceSrcColorKey(surf, ck);

            if (D3drm_CreateFrame(&frame, parent_frame) == 0) {
                sprite = LocalAlloc(0x40U, sizeof(MidgardBillboardSprite));
                if (sprite != NULL &&
                    frame->lpVtbl->AddDestroyCallback(
                        frame, (void *)Hud_DestroyBillboardSpriteCallback, sprite) == 0 &&
                    D3drm_CreateUserVisual(
                        (void *)Hud_BillboardSpriteRenderCallback, sprite, &uv_raw) == 0) {
                    uv = uv_raw;
                    frame->lpVtbl->AddVisual(frame, uv);
                    sprite->surface = surf;
                    sprite->world_pos.x = world_x;
                    sprite->world_pos.y = world_y;
                    sprite->world_pos.z = world_z;
                    sprite->offset_x = offset_x;
                    sprite->offset_y = offset_y;
                    CopyRect(&sprite->dst_rect, &bounds);
                    OffsetRect(&sprite->dst_rect, offset_x, offset_y);
                    sprite->frame_ref = frame_ref;
                    if (uv != NULL) {
                        uv->lpVtbl->Release(uv);
                    }
                    return 1U;
                }
            }
        }
    }

    if (frame != NULL) {
        D3drm_DetachAndReleaseFrame(&frame);
    }
    if (surf != NULL) {
        surf->lpVtbl->Release(surf);
    }
    if (sprite != NULL) {
        LocalFree(sprite);
    }
    if (bmp != NULL) {
        DeleteObject(bmp);
    }
    return 0U;
}

u32 Hud_BillboardSpriteRenderCallback(u32 unused_arg, void *ctx, s32 reason)
{
    MidgardBillboardSprite *sprite = ctx;
    MidgardVec3f frame_pos;
    f32 frame_proj[4];
    f32 target_proj[4];

    (void)unused_arg;
    if (reason == 0) {
        return 1U;
    }
    if (reason == 1) {
        D3drm_GetFramePosition(*sprite->frame_ref, NULL, &frame_pos);
        g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, target_proj, &frame_pos);
        g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, frame_proj, &sprite->world_pos);
        if ((frame_proj[2] / frame_proj[3]) < (target_proj[2] / target_proj[3])) {
            Gfx_BltSurfaceRegion(
                g_render_ctx.back_surface,
                sprite->offset_x,
                sprite->offset_y,
                sprite->surface,
                NULL,
                1U);
            g_render_ctx.viewport->lpVtbl->ForceUpdate(
                g_render_ctx.viewport,
                (u32)sprite->dst_rect.left,
                (u32)sprite->dst_rect.top,
                (u32)sprite->dst_rect.right,
                (u32)sprite->dst_rect.bottom);
        }
    }
    return 0U;
}

void Hud_DestroyBillboardSpriteCallback(void *obj, void *ctx)
{
    MidgardBillboardSprite *sprite = ctx;

    (void)obj;
    if (sprite->surface != NULL) {
        if (sprite->surface->lpVtbl->Release(sprite->surface) == 0U) {
            sprite->surface = NULL;
        }
    }
    LocalFree(sprite);
}

u32 Hud_CreatePointLightOnFrame(
    f32 x, f32 y, f32 z,
    f32 r, f32 g, f32 b,
    f32 quadratic_att, M_IDirect3DRMFrame *parent_frame)
{
    M_IDirect3DRMFrame *frame = NULL;
    M_IDirect3DRMLight *light = NULL;

    if (D3drm_CreateFrame(&frame, parent_frame) == 0) {
        D3drm_SetFramePosition(frame, NULL, x, y, z);
        if (D3drm_AddFrameLight(frame, 4U, r, g, b, &light) == 0) {
            light->lpVtbl->SetQuadraticAttenuation(light, quadratic_att);
            return 1U;
        }
    }
    if (frame != NULL) {
        D3drm_DetachAndReleaseFrame(&frame);
    }
    return 0U;
}

/* ========================================================================= */
/* 4. Projectile VFX System & Collisions                                     */
/* ========================================================================= */

u32 Hud_SpawnProjectileFx(
    void *caster_actor, void *target_actor, void *hit_payload,
    const MidgardVec3f *spawn_pos, const MidgardVec3f *dir_vel, s32 preset_id)
{
    const MidgardProjectilePreset presets[9] = {
        { 0, 0xFFFFFF80U, 0x00FF0000U, 0, 4.0f, 1.0f, 2.0f, 0.0f,  40 },
        { 0, 0xFFFFFFFFU, 0x000000FFU, 0, 4.0f, 0.4f, 0.8f, 0.0f, 200 },
        { 1, 0xFFFFFFFFU, 0x00000000U, 0, 4.0f, 0.2f, 0.4f, 0.0f,   0 },
        { 0, 0xFFFFFFFFU, 0x00FFFF00U, 0, 8.0f, 0.4f, 0.8f, 0.0f, 140 },
        { 0, 0x80008000U, 0x00000000U, 0, 6.0f, 0.2f, 0.4f, 0.0f,   0 },
        { 3, 0xFFFFFFFFU, 0x00000000U, 0, 4.0f, 0.2f, 0.4f, 0.0f,  80 },
        { 0, 0xFFFFFF80U, 0x00FF0000U, 0, 4.0f, 0.4f, 0.8f, 0.0f, 100 },
        { 0, 0xFFFFFFFFU, 0x00FFFF00U, 0, 2.0f, 1.0f, 2.0f, 0.0f,  20 },
        { 0, 0x00000000U, 0x00000000U, 0, 0.0f, 0.0f, 0.0f, 0.0f,   0 }
    };
    const MidgardProjectilePreset *preset = &presets[preset_id];
    MidgardProjectileState *proj;
    M_IDirect3DRMFrame *frame = NULL;
    void *user_vis_raw = NULL;
    M_IUnknown *user_vis = NULL;
    MidgardPlayerActor *caster = caster_actor;
    MidgardProjectilePayload *payload_in = hit_payload;
    s32 i;

    proj = LocalAlloc(0x40U, sizeof(MidgardProjectileState));
    if (proj != NULL &&
        D3drm_CreateFrame(&frame, NULL) == 0 &&
        frame->lpVtbl->AddMoveCallback(frame, (void *)Hud_ProjectileTickCallback, proj) == 0 &&
        caster->root_frame->lpVtbl->AddDestroyCallback(
            caster->root_frame, (void *)Hud_ProjectileTargetDestroyCallback, proj) == 0 &&
        frame->lpVtbl->AddDestroyCallback(
            frame, (void *)Hud_ProjectileDestroyCallback, proj) == 0) {
        D3drm_SetFramePosition(frame, NULL, spawn_pos->x, spawn_pos->y, spawn_pos->z);
        D3drm_SetFrameOrientation(
            frame, NULL, dir_vel->x, 0.0f, dir_vel->z, 0.0f, 1.0f, 0.0f);

        proj->style = preset->style;
        proj->caster_actor = caster_actor;
        proj->hit_param = (f32)(size_t)caster->root_frame;
        proj->target_actor = target_actor;
        proj->min_speed = preset->speed_min;
        proj->max_speed = preset->speed_max;
        proj->reserved_4c = preset->reserved_1c;
        proj->turn_rate = (f32)preset->turn_rate;
        memcpy(&proj->vel, dir_vel, sizeof(MidgardVec3f));
        memcpy(&proj->payload, payload_in, sizeof(MidgardProjectilePayload));
        proj->payload.owner_frame = frame;
        proj->active_frame = frame;
        proj->primary_color = preset->primary_color;
        proj->secondary_color = preset->secondary_color;
        proj->spread = (f32)preset->reserved_0c;
        proj->reserved_90 = (s32)preset->reserved_0c;

        if (g_setup_config.sound_enabled != 0 && payload_in->sound_loop != NULL && frame != NULL) {
            void *ds3d_raw = NULL;
            M_IDirectSound3DBuffer *ds3d;
            f32 min_dist = 0.1f;

            payload_in->sound_loop->lpVtbl->QueryInterface(
                payload_in->sound_loop, &M_IID_IDirectSound3DBuffer, &ds3d_raw);
            ds3d = ds3d_raw;
            proj->payload.ds3d_buf = ds3d;
            if (payload_in->spec->min_distance >= 0.1f) {
                min_dist = payload_in->spec->min_distance;
            }
            ds3d->lpVtbl->SetMinDistance(ds3d, min_dist, 0U);
            if (payload_in->spec->max_distance > 0.0f) {
                ds3d->lpVtbl->SetMaxDistance(ds3d, payload_in->spec->max_distance, 0U);
            }
            frame->lpVtbl->AddMoveCallback(frame, (void *)Hud_ProjectileMoveCallback, &proj->payload);
            Audio_Update3DBufferFromFrame(proj->payload.ds3d_buf, frame, 0);
            Audio_PlaySoundBuffer(payload_in->sound_loop, 1);
        }

        if (proj->style == 0) {
            if (D3drm_CreateUserVisual(
                    (void *)Hud_ProjectileRenderCallback, proj, &user_vis_raw) != 0) {
                if (frame != NULL) {
                    D3drm_DetachAndReleaseFrame(&frame);
                }
                return 0U;
            }
            user_vis = user_vis_raw;
            frame->lpVtbl->AddVisual(frame, user_vis);
            if (user_vis != NULL) {
                user_vis->lpVtbl->Release(user_vis);
            }

            for (i = 0; i < MIDGARD_PROJECTILE_PARTICLE_COUNT; i++) {
                proj->particles[i].visual_kind = 0;
                proj->particles[i].scale_x = (f32)preset->primary_color;
                proj->particles[i].scale_y = (f32)preset->secondary_color;
                {
                    f32 denom = (proj->style != 0) ? 24.0f : 12.0f;
                    proj->particles[i].scale_y = preset->spread / denom;
                }
                proj->particles[i].color_inner = preset->primary_color;
                proj->particles[i].color_outer = preset->secondary_color;
                proj->particles[i].dead_flag = -1;
                proj->particle_life[i] = (f32)Util_NextRandomRange(100);
            }

            {
                u32 col = proj->primary_color;
                f32 r = (f32)((col >> 16) & 0xFFU) / 255.0f;
                f32 g = (f32)((col >> 8) & 0xFFU) / 255.0f;
                f32 b = (f32)(col & 0xFFU) / 255.0f;
                D3drm_AddFrameLight(frame, 1U, r, g, b, &proj->light);
                if (proj->light != NULL) {
                    proj->light->lpVtbl->SetQuadraticAttenuation(proj->light, HUD_PROJ_LIGHT_ATT);
                }
            }
        } else if (proj->style == 3) {
            Npc_LoadPortraitSurface(&frame, NULL, 5);
        }
        return 1U;
    }

    if (frame != NULL) {
        D3drm_DetachAndReleaseFrame(&frame);
    }
    return 0U;
}

void Hud_ProjectileMoveCallback(M_IDirect3DRMFrame *frame, void *ctx)
{
    MidgardProjectilePayload *payload = ctx;

    if (payload->ds3d_buf != NULL) {
        Audio_Update3DBufferFromFrame(payload->ds3d_buf, frame, 0);
    }
}

u32 Hud_ProjectileRenderCallback(u32 unused_arg, void *ctx, s32 reason)
{
    MidgardProjectileState *proj = ctx;
    MidgardProjectileParticle center_particle;
    s32 i;

    (void)unused_arg;
    if (reason == 0) {
        return 1U;
    }
    if (reason == 1) {
        if (proj->active_frame != NULL) {
            center_particle.visual_kind = 1;
            memcpy(&center_particle.pos, &proj->active_frame, sizeof(MidgardVec3f));
            center_particle.alpha = 0.5f;
            if (proj->style != 2) {
                Actor_SubmitParticleBillboard(&center_particle);
            }
            Actor_SubmitParticleBillboard(&center_particle);
        }
        for (i = 0; i < MIDGARD_PROJECTILE_PARTICLE_COUNT; i++) {
            if (proj->particles[i].dead_flag == 0) {
                f32 t = proj->particle_life[i] / 100.0f;
                if (t > 1.0f) {
                    t = 1.0f;
                }
                proj->particles[i].color_inner = Actor_BlendColorChannels(
                    proj->primary_color, proj->secondary_color, t);
                proj->particles[i].color_outer = Actor_BlendColorChannels(
                    proj->secondary_color, 0U, t);
                Actor_SubmitParticleBillboard(&proj->particles[i]);
            }
        }
    }
    return 0U;
}

void Hud_ProjectileTickCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardProjectileState *proj = ctx;
    MidgardVec3f cur_pos;
    MidgardVec3f rand_offset;
    MidgardVec3f world_pt;
    MidgardVec3f target_pos;
    MidgardVec3f new_pos;
    MidgardVec3f hit_pos;
    f32 fog_start;
    f32 fog_end;
    f32 fog_density;
    s32 i;

    if (delta_s == 0.0f) {
        return;
    }

    proj->move_accum += delta_s;
    while (proj->move_accum >= 1.0f) {
        if (proj->style == 0) {
            for (i = 0; i < MIDGARD_PROJECTILE_PARTICLE_COUNT; i++) {
                proj->particles[i].pos.x += proj->particle_vel[i].x;
                proj->particles[i].pos.y += proj->particle_vel[i].y;
                proj->particles[i].pos.z += proj->particle_vel[i].z;
                proj->particle_life[i] += 1.0f;
                if (proj->particle_life[i] >= 100.0f) {
                    if (proj->active_frame == NULL) {
                        proj->particles[i].dead_flag = 1;
                    } else {
                        proj->particle_life[i] -= 100.0f;
                        rand_offset.x = ((f32)Util_NextRandomRange((s32)(proj->spread * 1000.0f)) / 1000.0f -
                                         proj->spread * 0.5f) * 0.5f;
                        rand_offset.y = ((f32)Util_NextRandomRange((s32)(proj->spread * 1000.0f)) / 1000.0f -
                                         proj->spread * 0.5f) * 0.5f;
                        rand_offset.z = 0.0f;
                        frame->lpVtbl->Transform(frame, &proj->particles[i].pos, &rand_offset);
                        if (proj->style == 0) {
                            rand_offset.x *= 0.01f;
                            rand_offset.y *= 0.01f;
                            rand_offset.z = -0.01f;
                        }
                        frame->lpVtbl->Transform(frame, &world_pt, &rand_offset);
                        D3drm_GetFramePosition(frame, NULL, &cur_pos);
                        D3DRMVectorSubtract(&proj->particle_vel[i], &world_pt, &cur_pos);
                        proj->particles[i].pos.x += proj->particle_vel[i].x * proj->particle_life[i];
                        proj->particles[i].pos.y += proj->particle_vel[i].y * proj->particle_life[i];
                        proj->particles[i].pos.z += proj->particle_vel[i].z * proj->particle_life[i];
                        proj->particles[i].dead_flag = 0;
                    }
                }
            }
        } else if (proj->style == 1 && proj->active_frame != NULL) {
            proj->step_counter++;
            if ((proj->step_counter % 4U) == 0U) {
                M_IDirect3DRMFrame *burst_frame = NULL;
                if (Npc_LoadPortraitSurface(&burst_frame, NULL, 3) != NULL) {
                    MidgardVec3f burst_pos;
                    MidgardVec3f burst_dir;
                    MidgardVec3f burst_up;
                    D3drm_GetFramePosition(frame, NULL, &burst_pos);
                    D3drm_SetFramePosition(burst_frame, NULL, burst_pos.x, burst_pos.y, burst_pos.z);
                    D3drm_GetFrameOrientation(frame, NULL, &burst_dir, &burst_up);
                    D3drm_SetFrameOrientation(
                        burst_frame, NULL,
                        burst_dir.x, burst_dir.y, burst_dir.z,
                        burst_up.x, burst_up.y, burst_up.z);
                    D3drm_SetFrameVelocity(burst_frame, NULL, 0.0f, 0.0f, 0.1f, 0);
                }
            }
        }

        if (proj->active_frame != NULL) {
            f32 speed = D3DRMVectorModulus(&proj->vel);
            if (proj->target_actor != NULL && proj->turn_rate != 0.0f) {
                MidgardPlayerActor *target = proj->target_actor;
                M_IDirect3DRMFrame *target_subframe;
                MidgardVec3f rel_to_target;
                f32 yaw;

                if (target->knee_right != NULL) {
                    target_subframe = target->knee_right;
                } else if (target->weapon_edge != NULL) {
                    target_subframe = target->weapon_edge;
                } else if (target->knee_left != NULL) {
                    target_subframe = target->knee_left;
                } else {
                    target_subframe = target->palm_right;
                }

                D3drm_GetFramePosition(target_subframe, proj->active_frame, &rel_to_target);
                yaw = (f32)atan2((f64)rel_to_target.x, (f64)rel_to_target.z);
                if (yaw > HUD_QUARTER_PI_F || yaw < -HUD_QUARTER_PI_F) {
                    proj->target_actor = NULL;
                } else {
                    MidgardVec3f aim_delta;
                    f32 vel_mag;
                    f32 delta_mag;
                    f32 ratio;

                    D3drm_GetFramePosition(target_subframe, NULL, &target_pos);
                    D3drm_GetFramePosition(proj->active_frame, NULL, &cur_pos);
                    D3DRMVectorSubtract(&aim_delta, &target_pos, &cur_pos);
                    vel_mag = D3DRMVectorModulus(&proj->vel);
                    delta_mag = D3DRMVectorModulus(&aim_delta);
                    ratio = (delta_mag != 0.0f) ? (vel_mag / delta_mag) : 0.0f;
                    aim_delta.x *= ratio;
                    aim_delta.y *= ratio;
                    aim_delta.z *= ratio;
                    proj->vel.x += (aim_delta.x - proj->vel.x) / proj->turn_rate;
                    proj->vel.y += (aim_delta.y - proj->vel.y) / proj->turn_rate;
                    proj->vel.z += (aim_delta.z - proj->vel.z) / proj->turn_rate;
                }
            }

            if (speed < proj->min_speed && speed != 0.0f) {
                proj->vel.x = (proj->vel.x * proj->min_speed) / speed;
                proj->vel.y = (proj->vel.y * proj->min_speed) / speed;
                proj->vel.z = (proj->vel.z * proj->min_speed) / speed;
            }
            if (proj->max_speed < speed && speed != 0.0f) {
                proj->vel.x = (proj->vel.x * proj->max_speed) / speed;
                proj->vel.y = (proj->vel.y * proj->max_speed) / speed;
                proj->vel.z = (proj->vel.z * proj->max_speed) / speed;
            }

            D3drm_GetFramePosition(frame, NULL, &cur_pos);
            D3DRMVectorAdd(&new_pos, &cur_pos, &proj->vel);
            D3drm_SetFramePosition(frame, NULL, new_pos.x, new_pos.y, new_pos.z);

            if (Combat_ProcessHitTarget(proj->caster_actor, &proj->payload, &new_pos) != 0U) {
                if (proj->payload.sound_loop != NULL) {
                    proj->payload.sound_loop->lpVtbl->Stop(proj->payload.sound_loop);
                }
                if (proj->payload.sound_impact != NULL) {
                    Audio_PlaySoundBuffer(proj->payload.sound_impact, 0);
                }
                proj->active_frame = NULL;
                if (proj->light != NULL) {
                    frame->lpVtbl->DeleteLight(frame, proj->light);
                }
                break;
            }

            if (g_dungeon_state.sector_count > 0 &&
                Dungeon_ResolveCameraCollision(&hit_pos, &cur_pos, &new_pos) != 0) {
                if (proj->payload.sound_loop != NULL) {
                    proj->payload.sound_loop->lpVtbl->Stop(proj->payload.sound_loop);
                }
                if (proj->payload.sound_impact != NULL) {
                    Audio_PlaySoundBuffer(proj->payload.sound_impact, 0);
                }
                {
                    M_IDirect3DRMFrame *burst = NULL;
                    Actor_SpawnParticleBurst(&burst, proj->reserved_90);
                    D3drm_SetFramePosition(burst, NULL, hit_pos.x, hit_pos.y, hit_pos.z);
                }
                proj->active_frame = NULL;
                if (proj->light != NULL) {
                    frame->lpVtbl->DeleteLight(frame, proj->light);
                }
                break;
            }

            D3drm_GetFramePosition(frame, g_player_actor.root_frame, &hit_pos);
            g_render_ctx.scene_frame->lpVtbl->GetSceneFogParams(
                g_render_ctx.scene_frame, &fog_start, &fog_end, &fog_density);
            if (fog_end <= D3DRMVectorModulus(&hit_pos)) {
                if (proj->payload.sound_loop != NULL) {
                    proj->payload.sound_loop->lpVtbl->Stop(proj->payload.sound_loop);
                }
                proj->active_frame = NULL;
                if (proj->light != NULL) {
                    frame->lpVtbl->DeleteLight(frame, proj->light);
                }
                break;
            }
        }
        proj->move_accum -= 1.0f;
    }

    for (i = 0; i < MIDGARD_PROJECTILE_PARTICLE_COUNT; i++) {
        if (proj->particles[i].dead_flag == 0) {
            break;
        }
    }
    if (proj->active_frame == NULL && (proj->style != 0 || i == MIDGARD_PROJECTILE_PARTICLE_COUNT)) {
        M_IDirect3DRMFrame *self_frame = frame;
        D3drm_DetachAndReleaseFrame(&self_frame);
    }
}

void Hud_ProjectileTargetDestroyCallback(void *obj, void *ctx)
{
    MidgardProjectileState *proj = ctx;

    (void)obj;
    proj->target_actor = NULL;
    proj->hit_param = 0.0f;
}

void Hud_ProjectileDestroyCallback(void *obj, void *ctx)
{
    MidgardProjectileState *proj = ctx;

    (void)obj;
    if (proj->hit_param != 0.0f) {
        M_IDirect3DRMFrame *target_frame = (M_IDirect3DRMFrame *)(size_t)proj->hit_param;
        target_frame->lpVtbl->DeleteDestroyCallback(
            target_frame, (void *)Hud_ProjectileTargetDestroyCallback, proj);
    }
    if (proj->payload.sound_loop != NULL) {
        proj->payload.sound_loop->lpVtbl->Stop(proj->payload.sound_loop);
        if (proj->payload.ds3d_buf != NULL) {
            if (proj->payload.ds3d_buf->lpVtbl->Release(proj->payload.ds3d_buf) == 0U) {
                proj->payload.ds3d_buf = NULL;
            }
        }
    }
    LocalFree(proj);
}

u32 Hud_ProjectileImpactCallback(void *unused_obj, void *ctx)
{
    MidgardProjectileState *proj = ctx;
    M_IDirect3DRMFrame **link;

    (void)unused_obj;
    link = LocalAlloc(0x40U, sizeof(M_IDirect3DRMFrame *) * 2U);
    if (link == NULL) {
        return 0U;
    }

    if (SpellFx_AttachRibbonTrail(
            &proj->target_actor, proj->caster_actor, 0U,
            -2.5f, 2.0f, 0.0f, 0.5235988f, (s32)(proj->payload.spec->preset_index % 10U)) == 0U) {
        LocalFree(link);
        return 0U;
    }

    link[0] = unused_obj;
    link[1] = (M_IDirect3DRMFrame *)proj;
    {
        M_IDirect3DRMFrame *trail_frame = proj->target_actor;
        if (trail_frame->lpVtbl->AddMoveCallback(
                trail_frame, (void *)Hud_ProjectileCollisionMoveCallback, link) == 0) {
            return 1U;
        }
    }
    LocalFree(link);
    return 0U;
}

void Hud_ProjectileCollisionMoveCallback(M_IDirect3DRMFrame *frame, void *ctx)
{
    void **link = ctx;
    MidgardVec3f frame_pos;
    MidgardVec3f forward_local;
    MidgardVec3f world_forward;
    MidgardVec3f delta;
    MidgardVec3f impact_pos;

    D3drm_GetFramePosition(frame, NULL, &frame_pos);
    forward_local.x = 0.0f;
    forward_local.y = 0.0f;
    forward_local.z = 200.0f;
    frame->lpVtbl->Transform(frame, &world_forward, &forward_local);
    D3DRMVectorSubtract(&delta, &frame_pos, &world_forward);
    if (delta.y != 0.0f) {
        impact_pos.x = frame_pos.x - (delta.x * frame_pos.y) / delta.y;
        impact_pos.y = 0.1f;
        impact_pos.z = frame_pos.z - (delta.z * frame_pos.y) / delta.y;
        Combat_ProcessHitTarget(link[0], link[1], &impact_pos);
    }
}

u32 Hud_CreateTrailBeamVisual(
    void *caster_actor, void *source_actor,
    const MidgardVec3f *spawn_pos, void *hit_ctx, f32 timer_s)
{
    MidgardTrailBeam *beam;
    M_IDirect3DRMFrame *frame = NULL;
    MidgardProjectilePayload *hit_payload = hit_ctx;

    beam = LocalAlloc(0x40U, sizeof(MidgardTrailBeam));
    if (beam == NULL) {
        return 0U;
    }

    beam->caster_actor = caster_actor;
    beam->source_actor = source_actor;
    beam->pos = *spawn_pos;
    beam->hit_ctx = hit_ctx;
    beam->timer_s = timer_s;

    D3drm_CreateFrame(&frame, NULL);
    if (frame != NULL &&
        frame->lpVtbl->AddMoveCallback(frame, (void *)Hud_TrailBeamMoveCallback, beam) == 0 &&
        frame->lpVtbl->AddDestroyCallback(frame, (void *)Hud_DestroyTrailBeamCallback, beam) == 0) {
        D3drm_SetFramePosition(frame, NULL, spawn_pos->x, spawn_pos->y, spawn_pos->z);
        if (hit_payload->sound_loop != NULL) {
            if (hit_payload->ds3d_buf != NULL) {
                Audio_Update3DBufferFromFrame(hit_payload->ds3d_buf, frame, 1);
            }
            Audio_PlaySoundBuffer(hit_payload->sound_loop, 0);
        }
        return 1U;
    }

    if (frame != NULL) {
        D3drm_DetachAndReleaseFrame(&frame);
    }
    LocalFree(beam);
    return 0U;
}

void Hud_TrailBeamMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardTrailBeam *beam = ctx;
    M_IDirect3DRMFrame *fx_frame;

    beam->timer_s -= delta_s;
    if (beam->source_actor != NULL) {
        MidgardPlayerActor *src = beam->source_actor;
        D3drm_GetFramePosition(src->root_frame, NULL, &beam->pos);
    }
    if (beam->timer_s <= 0.0f) {
        fx_frame = NULL;
        Npc_LoadPortraitSurface(&fx_frame, NULL, 7);
        D3drm_SetFramePosition(fx_frame, NULL, beam->pos.x, beam->pos.y, beam->pos.z);

        fx_frame = NULL;
        Actor_SpawnParticleBurst(&fx_frame, 5);
        D3drm_SetFramePosition(fx_frame, NULL, beam->pos.x, beam->pos.y, beam->pos.z);

        fx_frame = NULL;
        SpellFx_SpawnShockwaveRing(&fx_frame, 3);
        D3drm_SetFramePosition(fx_frame, NULL, beam->pos.x, beam->pos.y, beam->pos.z);
        D3drm_SetFrameVelocity(fx_frame, NULL, 0.0f, 1.0f, 0.0f, 0);

        beam->pos.y += 10.0f;
        Combat_ProcessHitTarget(beam->caster_actor, beam->hit_ctx, &beam->pos);
        {
            M_IDirect3DRMFrame *self_frame = frame;
            D3drm_DetachAndReleaseFrame(&self_frame);
        }
    }
}

void Hud_DestroyTrailBeamCallback(void *obj, void *ctx)
{
    MidgardTrailBeam *beam = ctx;

    (void)obj;
    beam->source_actor = NULL;
    LocalFree(beam);
}

/* ========================================================================= */
/* 5. Centered Screen Toast Message Overlay                                  */
/* ========================================================================= */

void Hud_ShowToastMessage(s32 duration_sec, const char *fmt, ...)
{
    u32 alpha_val = 255U;
    u32 expire_tick;
    u32 now_tick;
    M_HDC back_dc = NULL;
    M_HFONT font;
    M_RECT draw_rect;
    M_TEXTMETRIC_SIZE text_size;
    s32 text_len;

    if (g_render_ctx.back_surface == NULL) {
        return;
    }

    if (fmt != NULL) {
        va_list args;
        va_start(args, fmt);
        vsnprintf(g_hud_state.message_text, sizeof(g_hud_state.message_text), fmt, args);
        va_end(args);

        if (duration_sec == 0) {
            expire_tick = 0U;
        } else {
            expire_tick = timeGetTime() + (u32)((duration_sec + 1) * 1000);
        }
        g_hud_state.prompt_timer = (s32)expire_tick;
    }

    if (g_hud_state.prompt_timer != 0 && timeGetTime() > (u32)g_hud_state.prompt_timer) {
        g_hud_state.message_text[0] = '\0';
    }
    if (g_hud_state.message_text[0] == '\0') {
        return;
    }

    font = Gdi_CreateFontSized(&g_logfont_gothic, g_render_ctx.screen_height / 24);
    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &back_dc);
    SelectObject(back_dc, font);

    now_tick = timeGetTime();
    if ((u32)g_hud_state.prompt_timer - now_tick < 1000U) {
        u32 fade = (((u32)g_hud_state.prompt_timer - now_tick) * 255U) / 1000U + 64U;
        alpha_val = (fade < 256U) ? fade : 255U;
    }

    {
        M_COLORREF fg = (alpha_val & 0xFFU) | ((alpha_val & 0xFFU) << 8) | ((alpha_val & 0xFFU) << 16);
        SetTextColor(back_dc, fg);
        SetBkMode(back_dc, 1);
        text_len = lstrlenA(g_hud_state.message_text);
        GetTextExtentPoint32A(back_dc, g_hud_state.message_text, text_len, &text_size);
        SetRect(&draw_rect, 0, 0, text_size.cx, text_size.cy);
        OffsetRect(
            &draw_rect,
            (g_render_ctx.screen_width - text_size.cx) / 2,
            g_render_ctx.screen_height - text_size.cy * 3);
        if (alpha_val == 255U) {
            SetTextColor(back_dc, 0U);
            OffsetRect(&draw_rect, 1, 1);
            ExtTextOutA(
                back_dc,
                draw_rect.left,
                draw_rect.top,
                4U,
                &draw_rect,
                g_hud_state.message_text,
                (u32)text_len,
                NULL);
            OffsetRect(&draw_rect, -1, -1);
            SetTextColor(back_dc, fg);
        }
        ExtTextOutA(
            back_dc,
            draw_rect.left,
            draw_rect.top,
            4U,
            &draw_rect,
            g_hud_state.message_text,
            (u32)text_len,
            NULL);
    }

    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, back_dc);
    DeleteObject(font);
    g_render_ctx.viewport->lpVtbl->ForceUpdate(
        g_render_ctx.viewport,
        (u32)draw_rect.left,
        (u32)draw_rect.top,
        (u32)draw_rect.right,
        (u32)draw_rect.bottom);
}
