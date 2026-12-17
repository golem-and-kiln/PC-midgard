/* Village world terrain grid, tree billboards, building placement & interior collision. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "town/town_scene.h"
#include "vfs/pak_loader.h"
#include "audio/bgm_player.h"
#include "render/d3drm_scene.h"
#include "render/dib_alpha.h"
#include "ui/gdi_text.h"
#include "ui/hud_panels.h"
#include "combat/combat_core.h"
#include "player/player_anim.h"
#include "dungeon/dungeon_map.h"
#include "actors/npc_dialogue.h"

#define TOWN_DEGREES_TO_RAD (3.1415927f / 180.0f)

static M_IDirect3DRMTexture *g_town_ground_textures[4] = { NULL, NULL, NULL, NULL };

/* ========================================================================= */
/* 1. Village Terrain, Foliage Billboards & Scene Loader                     */
/* ========================================================================= */

void Town_LoadSceneAndNpcs(
    M_IDirect3DRMFrame *parent_frame, const u8 *tree_map,
    s32 map_w, s32 map_h, s32 origin_x, s32 origin_z)
{
    M_IDirect3DRMMeshBuilder *town_mb = NULL;
    M_IDirect3DRMMaterial *mat = NULL;
    const char *full_path;
    s32 i;
    s32 row;
    s32 col;

    (void)origin_x;
    (void)origin_z;
    Ui_DrawShadowedGdiText(0U, g_loading_bg_name, 0, "Now Loading...");

    for (i = 0; i < 4; i++) {
        if (g_town_ground_tex[i] != NULL) {
            full_path = Vfs_FormatAssetPath(8, g_town_ground_tex[i]);
            if (D3drm_LoadCachedTexture(&g_town_ground_textures[i], full_path) == 0 &&
                g_town_ground_textures[i] != NULL) {
                g_town_ground_textures[i]->lpVtbl->SetDecalTransparency(g_town_ground_textures[i], 1);
                g_town_ground_textures[i]->lpVtbl->SetDecalTransparentColor(g_town_ground_textures[i], 0U);
            }
        }
    }

    Ui_DrawShadowedGdiText(0U, g_loading_bg_name, 50, "Now Loading...");
    full_path = Vfs_FormatAssetPath(9, "Town.x", Town_LoadTextureCallback);
    D3drm_LoadMeshBuilderFile(&town_mb, full_path, Town_LoadTextureCallback);
    D3drm_SetFramePosition(parent_frame, NULL, 0.0f, 0.0f, 0.0f);
    if (town_mb != NULL) {
        parent_frame->lpVtbl->AddVisual(parent_frame, town_mb);
    }

    Ui_DrawShadowedGdiText(0U, g_loading_bg_name, 75, "Now Loading...");
    for (i = 0; i < 4; i++) {
        full_path = Vfs_FormatAssetPath(8, g_town_tree_bmps[i]);
        D3drm_LoadCachedTexture(&g_town_state.tree_textures[i], full_path);
    }

    for (row = 0; row < map_h; row++) {
        s32 dz = row - origin_z;
        for (col = 0; col < map_w; col++) {
            u8 tile = tree_map[col + row * MIDGARD_TOWN_MAP_DIM];
            if (tile > 0x59U && tile < 0x5EU) {
                s32 dx = col - origin_x;
                Dib_CreateBillboardQuad(
                    (s32)(size_t)parent_frame,
                    dx * 20 + 10,
                    0,
                    dz * 20 + 10,
                    (s32)(tile - 0x5AU));
            }
        }
    }

    Dib_CreateBillboardQuad((s32)(size_t)parent_frame, 1400, -200, -20, 3);

    for (i = 0; i < 4; i++) {
        if (g_town_state.tree_textures[i] != NULL) {
            if (g_town_state.tree_textures[i]->lpVtbl->Release(g_town_state.tree_textures[i]) == 0U) {
                g_town_state.tree_textures[i] = NULL;
            }
        }
    }

    D3drm_CreateMaterialWhite(&mat, 0.0f);
    if (town_mb != NULL) {
        town_mb->lpVtbl->SetMaterial(town_mb, mat);
        if (town_mb->lpVtbl->Release(town_mb) == 0U) {
            town_mb = NULL;
        }
    }
    if (mat != NULL) {
        mat->lpVtbl->Release(mat);
    }
}

void Town_LoadTextureCallback(
    const char *tex_name, void *context_arg, M_IDirect3DRMTexture **out_tex)
{
    const char *full_path;

    (void)context_arg;
    full_path = Vfs_FormatAssetPath(8, tex_name);
    D3drm_LoadCachedTexture(out_tex, full_path);
    if (lstrlenA("kanban") > 0 && memcmp(tex_name, "kanban", (size_t)lstrlenA("kanban")) == 0 &&
        out_tex != NULL && *out_tex != NULL) {
        (*out_tex)->lpVtbl->SetDecalTransparency(*out_tex, 1);
        (*out_tex)->lpVtbl->SetDecalTransparentColor(*out_tex, 0x00FF0000U);
    }
}

u32 Town_InitVillageScene(M_IDirect3DRMFrame *parent_frame, s32 skip_music_flag)
{
    const char *full_path;
    s32 i;

    if (g_town_state.active_building == 0) {
        Audio_PlayBgmTrackDefault(3U, 1);
    }
    if (g_town_state.outdoor_light_frame == NULL && g_town_state.active_building == 0) {
        D3drm_CreateFrame(&g_town_state.outdoor_light_frame, NULL);
        Hud_CreatePointLightOnFrame(
            0.0f, 2000.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.0001f, g_town_state.outdoor_light_frame);
    }

    Ui_DrawShadowedGdiText(0U, g_loading_bg_name, 0, "Now Loading...");
    for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
        g_town_state.obj_root_frames[i] = NULL;
        if (g_town_objects[i].model_name == NULL) {
            g_town_state.obj_root_frames[i] = (i > 0) ? g_town_state.obj_root_frames[i - 1] : NULL;
        } else {
            u32 child_count;
            full_path = Vfs_FormatAssetPath(
                9, g_town_objects[i].model_name, Town_LoadTextureCallback, parent_frame);
            D3drm_LoadFrameHierarchy(
                &g_town_state.obj_root_frames[i],
                full_path,
                Town_LoadTextureCallback,
                parent_frame);
            D3drm_SetFramePosition(
                g_town_state.obj_root_frames[i],
                NULL,
                g_town_objects[i].pos_x,
                0.0f,
                g_town_objects[i].pos_z);
            g_town_state.obj_root_frames[i]->lpVtbl->AddRotation(
                g_town_state.obj_root_frames[i],
                M_D3DRMCOMBINE_BEFORE,
                0.0f,
                1.0f,
                0.0f,
                g_town_objects[i].yaw_deg * TOWN_DEGREES_TO_RAD);
            g_town_state.obj_root_frames[i]->lpVtbl->GetChildren(
                g_town_state.obj_root_frames[i], &g_town_state.obj_child_arrays[i]);
            g_town_state.obj_leaf_frames[i] = NULL;
            child_count = g_town_state.obj_child_arrays[i]->lpVtbl->GetSize(
                g_town_state.obj_child_arrays[i]);
            if (child_count != 0U) {
                u32 sub_count;
                g_town_state.obj_child_arrays[i]->lpVtbl->GetElement(
                    g_town_state.obj_child_arrays[i],
                    0U,
                    (void **)&g_town_state.obj_subframes[i]);
                g_town_state.obj_subframes[i]->lpVtbl->GetChildren(
                    g_town_state.obj_subframes[i], &g_town_state.obj_subchild_arrays[i]);
                sub_count = g_town_state.obj_subchild_arrays[i]->lpVtbl->GetSize(
                    g_town_state.obj_subchild_arrays[i]);
                if (sub_count != 0U) {
                    g_town_state.obj_subchild_arrays[i]->lpVtbl->GetElement(
                        g_town_state.obj_subchild_arrays[i],
                        0U,
                        (void **)&g_town_state.obj_leaf_frames[i]);
                }
            }
        }
    }
    (void)skip_music_flag;
    Town_LoadSceneAndNpcs(
        parent_frame, &g_town_tree_map[0][0], MIDGARD_TOWN_MAP_DIM, MIDGARD_TOWN_MAP_DIM, 50, 50);
    return 1U;
}

/* ========================================================================= */
/* 2. Building Interior Transition, Collision & Camera Ray Clipping          */
/* ========================================================================= */

s32 Town_UpdateInteriorAndCollision(MidgardPlayerActor *player)
{
    MidgardVec3f player_pos;
    MidgardVec3f local_pt;
    MidgardVec3f prev_dir;
    MidgardVec3f prev_up;
    char backdrop_name[260];
    char npc_anm[64];
    s32 i;
    s32 result = 0;

    g_town_state.can_interact = 0;
    if (g_town_state.active_building == 0) {
        result = 1;
        for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
            const MidgardTownObjectDef *obj = &g_town_objects[i];
            D3drm_GetFramePosition(player->root_frame, NULL, &player_pos);
            if (g_town_state.obj_root_frames[i] != NULL) {
                g_town_state.obj_root_frames[i]->lpVtbl->InverseTransform(
                    g_town_state.obj_root_frames[i], &local_pt, &player_pos);
                if (Math_PointInQuad2D(
                        local_pt.x, local_pt.z,
                        obj->local_quad[0].x, obj->local_quad[0].y,
                        obj->local_quad[3].x, obj->local_quad[3].y,
                        obj->local_quad[2].x, obj->local_quad[2].y,
                        obj->local_quad[1].x, obj->local_quad[1].y) != 0) {
                    return 0;
                }
            }
            if (obj->building_type != 0 &&
                g_town_state.obj_leaf_frames[i] != NULL) {
                D3drm_GetFramePosition(player->root_frame, g_town_state.obj_leaf_frames[i], &local_pt);
                if (local_pt.x * local_pt.x + local_pt.z * local_pt.z < 100.0f) {
                    const MidgardTownInterior *interior;
                    g_town_state.menu_open = 1;
                    g_town_state.sky_fog_saved = g_render_ctx.scene_frame->lpVtbl->GetSceneFogEnable(
                        g_render_ctx.scene_frame);
                    g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(g_render_ctx.scene_frame, 0);
                    g_town_state.active_building = obj->building_type;
                    interior = &g_town_interiors[g_town_state.active_building - 1];
                    g_town_state.entering_from_obj = i;
                    g_town_state.saved_player_x = player->pos.x;
                    g_town_state.saved_player_z = player->pos.z;
                    player->pos.x = 0.0f;
                    player->pos.z = 0.0f;
                    player->root_frame->lpVtbl->SetPosition(
                        player->root_frame, NULL, 0.0f, 2000.0f, 0.0f);
                    D3drm_CreateFrame(&g_town_state.interior_root_frame, NULL);
                    g_town_state.interior_root_frame->lpVtbl->SetPosition(
                        g_town_state.interior_root_frame, player->root_frame, 0.0f, 0.0f, 0.0f);
                    D3drm_SetFramePosition(
                        g_render_ctx.camera_frame,
                        NULL,
                        interior->cam_pos.x,
                        interior->cam_pos.y,
                        interior->cam_pos.z);
                    D3drm_SetFrameOrientation(
                        g_render_ctx.camera_frame,
                        NULL,
                        interior->cam_dir.x,
                        interior->cam_dir.y,
                        interior->cam_dir.z,
                        interior->cam_up.x,
                        interior->cam_up.y,
                        interior->cam_up.z);
                    g_app_state.camera_follow_active = 0;
                    wsprintfA(npc_anm, "%s", interior->prop_name);
                    Player_CreateCompanionActor(&g_town_npc_actor, Vfs_FormatAssetPath(3, npc_anm));
                    D3drm_SetFramePosition(
                        g_town_npc_actor.root_frame,
                        NULL,
                        interior->npc_pos.x,
                        interior->npc_pos.y + 2000.0f,
                        interior->npc_pos.z);
                    D3drm_SetFrameOrientation(
                        g_town_npc_actor.root_frame,
                        NULL,
                        interior->npc_dir.x,
                        interior->npc_dir.y,
                        interior->npc_dir.z,
                        0.0f,
                        1.0f,
                        0.0f);
                    D3drm_SetFrameVelocity(g_town_npc_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);

                    if (g_render_ctx.screen_width == 640) {
                        wsprintfA(backdrop_name, "%s640", interior->name);
                    } else {
                        wsprintfA(backdrop_name, "%s320", interior->name);
                    }
                    Hud_ReloadBackdropSurfaceNamed(backdrop_name);
                    D3drm_SetSceneLightRGB(
                        interior->ambient_rgb.x, interior->ambient_rgb.y, interior->ambient_rgb.z);

                    if (interior->prop_kind != 0) {
                        g_town_state.interior_prop_frame = NULL;
                        Npc_LoadPortraitSurface(
                            &g_town_state.interior_prop_frame,
                            g_town_state.interior_root_frame,
                            interior->prop_kind);
                        D3drm_SetFramePosition(
                            g_town_state.interior_prop_frame,
                            g_town_state.interior_root_frame,
                            interior->prop_pos.x,
                            interior->prop_pos.y,
                            interior->prop_pos.z);
                    }

                    {
                        s32 b;
                        const char *const *imgs = (g_render_ctx.screen_width == 640)
                            ? interior->hires_images
                            : interior->lores_images;
                        const MidgardInteriorBillboard *bbs = (g_render_ctx.screen_width == 640)
                            ? interior->hires_billboards
                            : interior->lores_billboards;
                        for (b = 0; b < 2 && imgs[b] != NULL && imgs[b][0] != '\0'; b++) {
                            Hud_CreateBillboardSprite(
                                imgs[b],
                                (s32)bbs[b].width,
                                (s32)bbs[b].height,
                                bbs[b].pos.x,
                                bbs[b].pos.y,
                                bbs[b].pos.z,
                                &g_player_actor.root_frame,
                                g_town_state.interior_root_frame);
                        }
                    }

                    {
                        s32 l;
                        for (l = 0; l < interior->light_count; l++) {
                            Hud_CreatePointLightOnFrame(
                                interior->light_pos[l].x,
                                interior->light_pos[l].y + 2000.0f,
                                interior->light_pos[l].z,
                                interior->light_rgb[l].x,
                                interior->light_rgb[l].y,
                                interior->light_rgb[l].z,
                                0.00005f,
                                g_town_state.interior_root_frame);
                        }
                    }

                    D3drm_GetFrameOrientation(g_render_ctx.camera_frame, NULL, &prev_dir, &prev_up);
                    D3drm_SetFrameOrientation(
                        g_player_actor.root_frame, NULL, prev_dir.x, 0.0f, prev_dir.z, 0.0f, 1.0f, 0.0f);
                    g_town_state.interior_active = 1;
                    Audio_PlayBgmTrackDefault((u32)interior->bgm_track, 1);
                    Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
                    D3drm_DetachAndReleaseFrame(&g_town_state.outdoor_light_frame);
                    break;
                }
            }
        }
        return result;
    }

    /* Inside an interior building: evaluate walkable / blocked / exit quads */
    {
        const MidgardTownCollisionQuad *quads =
            g_town_interior_quads[g_town_state.active_building - 1];
        for (i = 0; quads[i].zone_type != -1; i++) {
            s32 hit;
            D3drm_GetFramePosition(player->root_frame, NULL, &player_pos);
            hit = Math_PointInQuad2D(
                player_pos.x, player_pos.z,
                quads[i].corners[0].x, quads[i].corners[0].y,
                quads[i].corners[3].x, quads[i].corners[3].y,
                quads[i].corners[2].x, quads[i].corners[2].y,
                quads[i].corners[1].x, quads[i].corners[1].y);
            if (quads[i].zone_type == 0 && hit != 0) {
                return 0;
            }
            if (quads[i].zone_type == 1 && hit != 0) {
                result = 1;
            }
            if (quads[i].zone_type == 2 && hit != 0) {
                g_town_state.active_building = 0;
                g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(
                    g_render_ctx.scene_frame, g_town_state.sky_fog_saved);
                D3drm_SetFramePosition(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.0f);
                g_app_state.camera_follow_active = 1;
                Hud_ReloadBackdropSurfaceNamed(NULL);
                player->pos.x = g_town_state.saved_player_x;
                player->pos.z = g_town_state.saved_player_z;
                player->root_frame->lpVtbl->SetPosition(
                    player->root_frame, NULL, player->pos.x, 0.1f, player->pos.z);
                D3drm_SetFrameOrientation(
                    g_player_actor.root_frame,
                    g_town_state.obj_leaf_frames[g_town_state.entering_from_obj],
                    0.0f,
                    0.0f,
                    -1.0f,
                    0.0f,
                    1.0f,
                    0.0f);
                D3drm_SetSceneLightRGB(0.5f, 0.5f, 0.5f);
                Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
                D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
                D3drm_DetachAndReleaseFrame(&g_town_state.interior_root_frame);
                if (g_town_state.interior_root_frame != NULL) {
                    if (g_town_state.interior_root_frame->lpVtbl->Release(
                            g_town_state.interior_root_frame) == 0U) {
                        g_town_state.interior_root_frame = NULL;
                    }
                }
                Player_ReleaseActorParts(&g_town_npc_actor);
                g_town_npc_actor.root_frame = NULL;
                g_town_state.interior_active = 0;
                Audio_PlayBgmTrackDefault(3U, 1);
                D3drm_CreateFrame(&g_town_state.outdoor_light_frame, NULL);
                Hud_CreatePointLightOnFrame(
                    0.0f, 2000.0f, 0.0f, 0.5f, 0.5f, 0.5f, 0.0001f, g_town_state.outdoor_light_frame);
                return 0;
            }
        }
    }
    return result;
}

void Town_InteractWithInteriorNpc(void)
{
    MidgardVec3f prev_dir;
    MidgardVec3f prev_up;
    char backdrop_name[256];

    if (g_town_state.active_building == 0) {
        return;
    }

    if (g_town_npc_actor.root_frame != NULL) {
        Player_ReleaseActorParts(&g_town_npc_actor);
        g_town_npc_actor.root_frame = NULL;
    }
    if (g_town_state.interior_root_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_town_state.interior_root_frame);
    }

    {
        s32 no_fog = (s32)Config_ReadRegistryDword("Main", "NoFog");
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(g_render_ctx.scene_frame, no_fog == 0);
    }

    {
        const MidgardTownInterior *interior = &g_town_interiors[g_town_state.active_building - 1];
        s32 i;
        g_town_state.menu_open = 1;
        g_town_state.sky_fog_saved = g_render_ctx.scene_frame->lpVtbl->GetSceneFogEnable(
            g_render_ctx.scene_frame);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(g_render_ctx.scene_frame, 0);
        for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
            if (g_town_objects[i].building_type == g_town_state.active_building) {
                g_town_state.entering_from_obj = i;
                break;
            }
        }
        g_player_actor.root_frame->lpVtbl->SetPosition(
            g_player_actor.root_frame, NULL, 0.0f, 2000.0f, 0.0f);
        D3drm_CreateFrame(&g_town_state.interior_root_frame, NULL);
        g_town_state.interior_root_frame->lpVtbl->SetPosition(
            g_town_state.interior_root_frame, g_player_actor.root_frame, 0.0f, 0.0f, 0.0f);
        D3drm_SetFramePosition(
            g_render_ctx.camera_frame,
            NULL,
            interior->cam_pos.x,
            interior->cam_pos.y,
            interior->cam_pos.z);
        D3drm_SetFrameOrientation(
            g_render_ctx.camera_frame,
            NULL,
            interior->cam_dir.x,
            interior->cam_dir.y,
            interior->cam_dir.z,
            interior->cam_up.x,
            interior->cam_up.y,
            interior->cam_up.z);
        g_app_state.camera_follow_active = 0;
        Player_CreateCompanionActor(&g_town_npc_actor, Vfs_FormatAssetPath(3, interior->prop_name));
        D3drm_SetFramePosition(
            g_town_npc_actor.root_frame,
            NULL,
            interior->npc_pos.x,
            interior->npc_pos.y + 2000.0f,
            interior->npc_pos.z);
        D3drm_SetFrameOrientation(
            g_town_npc_actor.root_frame,
            NULL,
            interior->npc_dir.x,
            interior->npc_dir.y,
            interior->npc_dir.z,
            0.0f,
            1.0f,
            0.0f);

        if (g_render_ctx.screen_width == 640) {
            wsprintfA(backdrop_name, "%s640", interior->name);
        } else {
            wsprintfA(backdrop_name, "%s320", interior->name);
        }
        Hud_ReloadBackdropSurfaceNamed(backdrop_name);
        D3drm_SetSceneLightRGB(
            interior->ambient_rgb.x, interior->ambient_rgb.y, interior->ambient_rgb.z);

        if (interior->prop_kind != 0) {
            g_town_state.interior_prop_frame = NULL;
            Npc_LoadPortraitSurface(
                &g_town_state.interior_prop_frame,
                g_town_state.interior_root_frame,
                interior->prop_kind);
            D3drm_SetFramePosition(
                g_town_state.interior_prop_frame,
                g_town_state.interior_root_frame,
                interior->prop_pos.x,
                interior->prop_pos.y,
                interior->prop_pos.z);
        }

        {
            s32 b;
            const char *const *imgs = (g_render_ctx.screen_width == 640)
                ? interior->hires_images
                : interior->lores_images;
            const MidgardInteriorBillboard *bbs = (g_render_ctx.screen_width == 640)
                ? interior->hires_billboards
                : interior->lores_billboards;
            for (b = 0; b < 2 && imgs[b] != NULL && imgs[b][0] != '\0'; b++) {
                Hud_CreateBillboardSprite(
                    imgs[b],
                    (s32)bbs[b].width,
                    (s32)bbs[b].height,
                    bbs[b].pos.x,
                    bbs[b].pos.y,
                    bbs[b].pos.z,
                    &g_player_actor.root_frame,
                    g_town_state.interior_root_frame);
            }
        }

        for (i = 0; i < interior->light_count; i++) {
            Hud_CreatePointLightOnFrame(
                interior->light_pos[i].x,
                interior->light_pos[i].y + 2000.0f,
                interior->light_pos[i].z,
                interior->light_rgb[i].x,
                interior->light_rgb[i].y,
                interior->light_rgb[i].z,
                0.00005f,
                g_town_state.interior_root_frame);
        }

        D3drm_GetFrameOrientation(g_render_ctx.camera_frame, NULL, &prev_dir, &prev_up);
        D3drm_SetFrameOrientation(
            g_player_actor.root_frame, NULL, prev_dir.x, 0.0f, prev_dir.z, 0.0f, 1.0f, 0.0f);
        g_town_state.interior_active = 1;
        Audio_PlayBgmTrackDefault((u32)interior->bgm_track, 1);
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
    }
}

void Town_CheckWorldBoundsCollision(MidgardPlayerActor *player)
{
    MidgardVec3f pos;
    s32 start_building = g_town_state.active_building;
    f32 orig_x;
    f32 orig_z;

    if (g_town_state.pending_init_arg != NULL) {
        Town_InitVillageScene((M_IDirect3DRMFrame *)(size_t)*g_town_state.pending_init_arg, 0);
        g_town_state.pending_init_arg = NULL;
    }
    while (g_town_state.pending_cleanup_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_town_state.pending_cleanup_frame);
        g_town_state.pending_cleanup_frame = NULL;
    }

    player->root_frame->lpVtbl->GetPosition(player->root_frame, NULL, &pos);
    if (Town_UpdateInteriorAndCollision(player) != 0) {
        if (start_building == g_town_state.active_building) {
            player->pos.x = pos.x;
            player->pos.z = pos.z;
        }
        return;
    }
    if (start_building != g_town_state.active_building) {
        return;
    }

    orig_x = pos.x;
    orig_z = pos.z;
    D3drm_SetFramePosition(player->root_frame, NULL, pos.x, pos.y, player->pos.z);
    if (Town_UpdateInteriorAndCollision(player) != 0) {
        if (start_building != g_town_state.active_building) {
            return;
        }
        player->pos.x = orig_x;
    }

    D3drm_SetFramePosition(player->root_frame, NULL, player->pos.x, pos.y, orig_z);
    if (Town_UpdateInteriorAndCollision(player) != 0) {
        if (start_building != g_town_state.active_building) {
            return;
        }
        player->pos.z = orig_z;
    }

    if (start_building == g_town_state.active_building) {
        D3drm_SetFramePosition(player->root_frame, NULL, player->pos.x, pos.y, player->pos.z);
    }
}

u32 Town_ClipCameraRayAgainstBuildings(
    const MidgardVec3f *from_pos, const MidgardVec3f *to_pos, MidgardVec3f *out_hit)
{
    MidgardVec3f test_pt;
    MidgardVec3f local_pt;
    f32 step_x = (to_pos->x < from_pos->x) ? -1.0f : 1.0f;
    f32 step_z = (to_pos->z < from_pos->z) ? -1.0f : 1.0f;
    s32 prev_inside = 0;
    s32 i;

    *out_hit = *to_pos;
    for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
        if (g_town_state.obj_root_frames[i] != NULL) {
            const MidgardTownObjectDef *obj = &g_town_objects[i];
            test_pt = *from_pos;
            g_town_state.obj_root_frames[i]->lpVtbl->InverseTransform(
                g_town_state.obj_root_frames[i], &local_pt, &test_pt);
            if (Math_PointInQuad2D(
                    local_pt.x, local_pt.z,
                    obj->local_quad[0].x + 3.0f, obj->local_quad[0].y + 3.0f,
                    obj->local_quad[1].x - 3.0f, obj->local_quad[1].y + 3.0f,
                    obj->local_quad[2].x - 3.0f, obj->local_quad[2].y - 3.0f,
                    obj->local_quad[3].x + 3.0f, obj->local_quad[3].y - 3.0f) != 0) {
                prev_inside = 1;
            }
        }
    }

    if (fabs((f64)(to_pos->x - from_pos->x)) <= fabs((f64)(to_pos->z - from_pos->z))) {
        f32 cz = from_pos->z;
        f32 inv_dz = (to_pos->z != from_pos->z) ? (1.0f / (to_pos->z - from_pos->z)) : 0.0f;
        f32 slope_x = (to_pos->x - from_pos->x) * inv_dz;
        f32 slope_y = (to_pos->y - from_pos->y) * inv_dz;
        while ((cz < to_pos->z && step_z > 0.0f) || (to_pos->z < cz && step_z < 0.0f)) {
            f32 cx = (cz - from_pos->z) * slope_x + from_pos->x;
            f32 cy = (cz - from_pos->z) * slope_y + from_pos->y;
            s32 hit_any = 0;
            for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
                if (g_town_state.obj_root_frames[i] != NULL) {
                    const MidgardTownObjectDef *obj = &g_town_objects[i];
                    test_pt.x = cx;
                    test_pt.y = cy;
                    test_pt.z = cz;
                    g_town_state.obj_root_frames[i]->lpVtbl->InverseTransform(
                        g_town_state.obj_root_frames[i], &local_pt, &test_pt);
                    if (Math_PointInQuad2D(
                            local_pt.x, local_pt.z,
                            obj->local_quad[0].x + 3.0f, obj->local_quad[0].y + 3.0f,
                            obj->local_quad[1].x - 3.0f, obj->local_quad[1].y + 3.0f,
                            obj->local_quad[2].x - 3.0f, obj->local_quad[2].y - 3.0f,
                            obj->local_quad[3].x + 3.0f, obj->local_quad[3].y - 3.0f) != 0 ||
                        cy == 0.0f) {
                        if (prev_inside == 0) {
                            out_hit->x = cx;
                            out_hit->y = cy;
                            out_hit->z = cz;
                            return 1U;
                        }
                        hit_any = 1;
                    }
                }
            }
            prev_inside = hit_any;
            cz += step_z;
        }
    } else {
        f32 cx = from_pos->x;
        f32 inv_dx = (to_pos->x != from_pos->x) ? (1.0f / (to_pos->x - from_pos->x)) : 0.0f;
        f32 slope_z = (to_pos->z - from_pos->z) * inv_dx;
        f32 slope_y = (to_pos->y - from_pos->y) * inv_dx;
        while ((cx < to_pos->x && step_x > 0.0f) || (to_pos->x < cx && step_x < 0.0f)) {
            f32 cz = (cx - from_pos->x) * slope_z + from_pos->z;
            f32 cy = (cx - from_pos->x) * slope_y + from_pos->y;
            s32 hit_any = 0;
            for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
                if (g_town_state.obj_root_frames[i] != NULL) {
                    const MidgardTownObjectDef *obj = &g_town_objects[i];
                    test_pt.x = cx;
                    test_pt.y = cy;
                    test_pt.z = cz;
                    g_town_state.obj_root_frames[i]->lpVtbl->InverseTransform(
                        g_town_state.obj_root_frames[i], &local_pt, &test_pt);
                    if (Math_PointInQuad2D(
                            local_pt.x, local_pt.z,
                            obj->local_quad[0].x + 3.0f, obj->local_quad[0].y + 3.0f,
                            obj->local_quad[1].x - 3.0f, obj->local_quad[1].y + 3.0f,
                            obj->local_quad[2].x - 3.0f, obj->local_quad[2].y - 3.0f,
                            obj->local_quad[3].x + 3.0f, obj->local_quad[3].y - 3.0f) != 0 ||
                        cy == 0.0f) {
                        if (prev_inside == 0) {
                            out_hit->x = cx;
                            out_hit->y = cy;
                            out_hit->z = cz;
                            return 1U;
                        }
                        hit_any = 1;
                    }
                }
            }
            prev_inside = hit_any;
            cx += step_x;
        }
    }
    return 0U;
}

void Town_CleanupScene(void)
{
    M_IDirect3DRMFrame *prev_shared = NULL;
    s32 i;

    {
        s32 no_fog = (s32)Config_ReadRegistryDword("Main", "NoFog");
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(g_render_ctx.scene_frame, no_fog == 0);
    }

    if (g_town_npc_actor.root_frame != NULL) {
        Player_ReleaseActorParts(&g_town_npc_actor);
        g_town_npc_actor.root_frame = NULL;
    }
    if (g_town_state.interior_root_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_town_state.interior_root_frame);
        g_town_state.interior_root_frame = NULL;
    }
    if (g_town_state.outdoor_light_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_town_state.outdoor_light_frame);
    }
    if (g_town_state.active_building != 0) {
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(
            g_render_ctx.scene_frame, g_town_state.sky_fog_saved);
        D3drm_SetFramePosition(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.0f);
        g_app_state.camera_follow_active = 1;
        Hud_ReloadBackdropSurfaceNamed(NULL);
        Player_ReleaseActorParts(&g_town_npc_actor);
        g_town_npc_actor.root_frame = NULL;
        g_town_state.menu_open = 0;
    }

    for (i = 0; i < MIDGARD_TOWN_OBJECT_COUNT; i++) {
        if (prev_shared == g_town_state.obj_root_frames[i]) {
            g_town_state.obj_root_frames[i] = NULL;
        } else {
            prev_shared = g_town_state.obj_root_frames[i];
            if (g_town_state.obj_root_frames[i] != NULL) {
                D3drm_DetachAndReleaseFrame(&g_town_state.obj_root_frames[i]);
            }
            if (g_town_state.obj_leaf_frames[i] != NULL) {
                if (g_town_state.obj_subchild_arrays[i] != NULL &&
                    g_town_state.obj_subchild_arrays[i]->lpVtbl->Release(
                        g_town_state.obj_subchild_arrays[i]) == 0U) {
                    g_town_state.obj_subchild_arrays[i] = NULL;
                }
                if (g_town_state.obj_child_arrays[i] != NULL &&
                    g_town_state.obj_child_arrays[i]->lpVtbl->Release(
                        g_town_state.obj_child_arrays[i]) == 0U) {
                    g_town_state.obj_child_arrays[i] = NULL;
                }
                if (g_town_state.obj_subframes[i] != NULL &&
                    g_town_state.obj_subframes[i]->lpVtbl->Release(
                        g_town_state.obj_subframes[i]) == 0U) {
                    g_town_state.obj_subframes[i] = NULL;
                }
                if (g_town_state.obj_leaf_frames[i]->lpVtbl->Release(
                        g_town_state.obj_leaf_frames[i]) == 0U) {
                    g_town_state.obj_leaf_frames[i] = NULL;
                }
            }
        }
    }

    for (i = 0; i < 4; i++) {
        if (g_town_ground_textures[i] != NULL) {
            if (g_town_ground_textures[i]->lpVtbl->Release(g_town_ground_textures[i]) == 0U) {
                g_town_ground_textures[i] = NULL;
            }
        }
    }
}

s32 Town_GetActiveBuildingZone(void)
{
    if (g_dungeon_state.current_area == 0 && g_dungeon_state.current_floor == 0) {
        if (g_town_state.entering_from_obj == 0 && g_town_state.active_building == 0) {
            return 0;
        }
        return g_town_state.active_building + 1;
    }
    return -1;
}
