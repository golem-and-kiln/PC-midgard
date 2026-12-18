/* Stage prop placement, bounding-box hit testing, automap buffer lifecycle and floor cleanup. */

#include <string.h>

#include "game_globals.h"
#include "dungeon/dungeon_stage.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_props.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_map.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"
#include "town/town_scene.h"

#define DUNGEON_HALF_PI_RAD     1.5707964f
#define DUNGEON_PI_RAD          3.1415927f
#define DUNGEON_THREE_HALF_PI   4.7123890f
#define DUNGEON_DEG_TO_RAD      (3.1415927f / 180.0f)

static void DungeonStage_AttachWallTorch(
    MidgardDungeonIdxState *idx, const MidgardDungeonZoneDef *zone,
    M_IDirect3DRMFrame *parent_frame, f32 wx, f32 wz, f32 yaw_rad)
{
    s32 pick = Util_NextRandomRange(zone->torch_count);
    s32 prop_id = zone->torch_props[pick];
    const MidgardDungeonZoneProp *prop = &zone->props[prop_id];
    const char *mesh_path = Vfs_FormatAssetPath(
        MIDGARD_ASSET_STAGE_SUBDIR, idx->zone_id, prop->mesh_x);
    M_IDirect3DRMFrame *torch_frame = NULL;

    D3drm_LoadFrameHierarchy(&torch_frame, mesh_path, DungeonMesh_DropTextureCallback, NULL);
    D3drm_SetFramePosition(
        torch_frame, parent_frame,
        wx + prop->offset.x, prop->offset.y, wz + prop->offset.z);
    if (yaw_rad != 0.0f) {
        torch_frame->lpVtbl->AddRotation(torch_frame, 1U, 0.0f, 1.0f, 0.0f, yaw_rad);
    }
    torch_frame->lpVtbl->AddScale(
        torch_frame, 1U, prop->scale.x, prop->scale.y, prop->scale.z);
    parent_frame->lpVtbl->AddChild(parent_frame, torch_frame);
    D3drm_DetachAndReleaseFrame(&torch_frame);
    if (torch_frame != NULL && torch_frame->lpVtbl->Release(torch_frame) == 0U) {
        torch_frame = NULL;
    }
}

static void DungeonStage_AddRoofFenceSegment(
    M_IDirect3DRMFrame *parent_frame, const char *x_path, f32 wx, f32 wz, f32 yaw_rad)
{
    M_IDirect3DRMFrame *seg_frame = NULL;

    D3drm_LoadFrameHierarchy(&seg_frame, x_path, DungeonMesh_DropTextureCallback, NULL);
    if (yaw_rad != 0.0f) {
        seg_frame->lpVtbl->AddRotation(seg_frame, 1U, 0.0f, 1.0f, 0.0f, yaw_rad);
    } else {
        seg_frame->lpVtbl->AddRotation(seg_frame, 1U, 0.0f, 1.0f, 0.0f, 0.0f);
    }
    D3drm_SetFramePosition(seg_frame, parent_frame, wx, 0.0f, wz);
    parent_frame->lpVtbl->AddChild(parent_frame, seg_frame);
    D3drm_DetachAndReleaseFrame(&seg_frame);
    if (seg_frame != NULL && seg_frame->lpVtbl->Release(seg_frame) == 0U) {
        seg_frame = NULL;
    }
}

static void DungeonStage_DeleteMatchingFiles(s32 zone_idx, const char *pattern_fmt)
{
    char query_buf[260];
    M_WIN32_FIND_DATAA find_data;
    M_HANDLE find_handle;

    wsprintfA(query_buf, pattern_fmt, zone_idx);
    find_handle = FindFirstFileA(DungeonStage_BuildExeRelativePath(query_buf), &find_data);
    if (find_handle != M_INVALID_HANDLE_VALUE) {
        wsprintfA(query_buf, "%02d\\%s", zone_idx, find_data.file_name);
        DeleteFileA(DungeonStage_BuildExeRelativePath(query_buf));
        while (FindNextFileA(find_handle, &find_data) != 0) {
            wsprintfA(query_buf, "%02d\\%s", zone_idx, find_data.file_name);
            DeleteFileA(DungeonStage_BuildExeRelativePath(query_buf));
        }
        FindClose(find_handle);
    }
}

void Dungeon_SetupStageProps(void *idx_ptr, s32 room_idx, M_IDirect3DRMFrame **out_frame)
{
    MidgardDungeonIdxState *idx = idx_ptr;
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[idx->zone_id];
    MidgardDungeonRoom *rm = &idx->rooms[room_idx];
    M_IDirect3DRMFrame *prop_frame = NULL;
    char x_name[256];
    s32 i;
    s32 r;
    s32 c;

    D3drm_CreateFrame(out_frame, NULL);

    if (zone->torch_count != 0) {
        for (i = 0; i < rm->w; i++) {
            if ((rm->x + i) % zone->torch_mod == 0) {
                f32 tx = (f32)((rm->x + i - idx->entry_x) * idx->tile_size);
                f32 tz_n = (f32)((rm->z - idx->entry_z) * idx->tile_size);
                f32 tz_s = (f32)((rm->z + rm->h - idx->entry_z) * idx->tile_size);

                DungeonStage_AttachWallTorch(idx, zone, *out_frame, tx, tz_n, DUNGEON_PI_RAD);
                DungeonStage_AttachWallTorch(idx, zone, *out_frame, tx, tz_s, 0.0f);
            }
        }
        for (i = 0; i < rm->h; i++) {
            if ((rm->x + i) % zone->torch_mod == 0) {
                f32 tx_e = (f32)((rm->x + rm->w - idx->entry_x) * idx->tile_size);
                f32 tx_w = (f32)((rm->x - idx->entry_x) * idx->tile_size);
                f32 tz = (f32)((rm->z + i - idx->entry_z) * idx->tile_size);

                DungeonStage_AttachWallTorch(idx, zone, *out_frame, tx_e, tz, DUNGEON_HALF_PI_RAD);
                DungeonStage_AttachWallTorch(idx, zone, *out_frame, tx_w, tz, DUNGEON_THREE_HALF_PI);
            }
        }
    }

    if (zone->roof_fence_x[0] != '\0') {
        const char *fence_path = Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, idx->zone_id, zone->roof_fence_x);
        const char *corner_path = Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, idx->zone_id, "t4p2.x");
        s32 special_roof = (idx->zone_id == 5 || idx->zone_id == 10) ? 1 : 0;

        lstrcpyA(x_name, fence_path);
        for (i = 0; i < rm->w; i++) {
            if (i == rm->w - 1 && special_roof != 0) {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, corner_path,
                    (f32)((rm->x + 1 + i - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z - idx->entry_z) * idx->tile_size),
                    DUNGEON_PI_RAD);
            }
            if (i == 0 && special_roof != 0) {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, corner_path,
                    (f32)((rm->x - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z + rm->h - idx->entry_z) * idx->tile_size),
                    0.0f);
            }
            if ((i != rm->w - 1 || special_roof == 0) &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + i, rm->z - 1)] == 'd' &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + i + 1, rm->z - 1)] == 'd') {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, x_name,
                    (f32)((rm->x + 1 + i - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z - idx->entry_z) * idx->tile_size),
                    DUNGEON_PI_RAD);
            }
            if ((i != 0 || special_roof == 0) &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + i, rm->z + rm->h)] == 'd' &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + i - 1, rm->z + rm->h)] == 'd') {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, x_name,
                    (f32)((rm->x + i - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z + rm->h - idx->entry_z) * idx->tile_size),
                    0.0f);
            }
        }
        for (i = 0; i < rm->h; i++) {
            if (i == 0 && special_roof != 0) {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, corner_path,
                    (f32)((rm->x - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z - idx->entry_z) * idx->tile_size),
                    DUNGEON_THREE_HALF_PI);
            }
            if (i == rm->h - 1 && special_roof != 0) {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, corner_path,
                    (f32)((rm->x + rm->w - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z + 1 + i - idx->entry_z) * idx->tile_size),
                    DUNGEON_HALF_PI_RAD);
            }
            if ((i != 0 || special_roof == 0) &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x - 1, rm->z + i)] == 'd' &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x - 1, rm->z + i - 1)] == 'd') {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, x_name,
                    (f32)((rm->x - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z + i - idx->entry_z) * idx->tile_size),
                    DUNGEON_THREE_HALF_PI);
            }
            if ((i != rm->h - 1 || special_roof == 0) &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + rm->w, rm->z + i)] == 'd' &&
                idx->map_cells[DungeonMesh_CellIndex(idx, rm->x + rm->w, rm->z + i + 1)] == 'd') {
                DungeonStage_AddRoofFenceSegment(
                    *out_frame, x_name,
                    (f32)((rm->x + rm->w - idx->entry_x) * idx->tile_size),
                    (f32)((rm->z + 1 + i - idx->entry_z) * idx->tile_size),
                    DUNGEON_HALF_PI_RAD);
            }
        }
    }

    for (c = 0; c < 6; c++) {
        for (r = 0; r < 6; r++) {
            s32 prop_id = rm->prop_ids[c][r];
            const MidgardDungeonZoneProp *prop;
            const char *prop_path;

            rm->prop_light_pos[r][c].x = 0.0f;
            rm->prop_light_pos[r][c].y = 0.0f;
            rm->prop_light_pos[r][c].z = 0.0f;
            if (prop_id == 0) {
                continue;
            }

            prop = &zone->props[prop_id];
            prop_frame = NULL;
            wsprintfA(x_name, "%02d\\%s", idx->zone_id, prop->mesh_x);
            prop_path = Vfs_FormatAssetPath(MIDGARD_ASSET_STAGE_SUBDIR, idx->zone_id, prop->mesh_x);
            D3drm_LoadFrameHierarchy(&prop_frame, prop_path, DungeonMesh_DropTextureCallback, NULL);
            D3drm_SetFramePosition(
                prop_frame,
                *out_frame,
                (f32)((rm->x + c - idx->entry_x) * idx->tile_size),
                0.0f,
                (f32)((rm->z + r - idx->entry_z) * idx->tile_size));

            if (prop->place_rule == 3) {
                if (c == 0) {
                    D3drm_SetFramePosition(prop_frame, prop_frame, 0.0f, 0.0f, (f32)idx->tile_size);
                    prop_frame->lpVtbl->AddRotation(prop_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_HALF_PI_RAD);
                } else if (r == 0) {
                    prop_frame->lpVtbl->AddRotation(prop_frame, 1U, 0.0f, 1.0f, 0.0f, 0.0f);
                } else if (c == rm->w - 1) {
                    D3drm_SetFramePosition(prop_frame, prop_frame, (f32)idx->tile_size, 0.0f, 0.0f);
                    prop_frame->lpVtbl->AddRotation(prop_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_THREE_HALF_PI);
                } else if (r == rm->h - 1) {
                    D3drm_SetFramePosition(
                        prop_frame, prop_frame, (f32)idx->tile_size, 0.0f, (f32)idx->tile_size);
                    prop_frame->lpVtbl->AddRotation(prop_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_PI_RAD);
                }
                D3drm_SetFramePosition(
                    prop_frame, prop_frame, prop->offset.x, prop->offset.y, prop->offset.z);
                prop_frame->lpVtbl->AddRotation(prop_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_PI_RAD);
            } else if (prop->place_rule == 4) {
                D3drm_SetFramePosition(
                    prop_frame,
                    *out_frame,
                    (f32)((rm->x - idx->entry_x) * idx->tile_size + (rm->w * idx->tile_size) / 2),
                    0.0f,
                    (f32)((rm->z - idx->entry_z) * idx->tile_size + (rm->h * idx->tile_size) / 2));
                prop_frame->lpVtbl->AddRotation(
                    prop_frame, 1U, 0.0f, 1.0f, 0.0f, rm->prop_rot_deg[c][r] * DUNGEON_DEG_TO_RAD);
            } else {
                D3drm_SetFramePosition(
                    prop_frame, prop_frame, -prop->offset.x, prop->offset.y, prop->offset.z);
                if (prop->rotate_on_place != 0) {
                    prop_frame->lpVtbl->AddRotation(
                        prop_frame, 1U, 0.0f, 1.0f, 0.0f, rm->prop_rot_deg[c][r] * DUNGEON_DEG_TO_RAD);
                }
            }

            prop_frame->lpVtbl->AddScale(
                prop_frame, 1U, prop->scale.x, prop->scale.y, prop->scale.z);
            prop_frame->lpVtbl->GetPosition(prop_frame, NULL, &rm->prop_centers[c][r]);
            if (prop->light_offset.x != 0.0f ||
                prop->light_offset.y != 0.0f ||
                prop->light_offset.z != 0.0f) {
                MidgardVec3f light_off = prop->light_offset;
                prop_frame->lpVtbl->Transform(prop_frame, &rm->prop_light_pos[r][c], &light_off);
            }

            (*out_frame)->lpVtbl->AddChild(*out_frame, prop_frame);
            D3drm_DetachAndReleaseFrame(&prop_frame);
            if (prop_frame != NULL && prop_frame->lpVtbl->Release(prop_frame) == 0U) {
                prop_frame = NULL;
            }
        }
    }
}

u32 DungeonStage_IsPropEnabled(s32 prop_idx)
{
    return (u32)g_dungeon_zones[g_dungeon_idx.zone_id].props[prop_idx].prop_enabled;
}

u32 DungeonStage_TestPointInPropBounds(
    const MidgardDungeonRoom *room, s32 cell_x, s32 cell_z, f32 margin, f32 test_x, f32 test_z)
{
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[g_dungeon_idx.zone_id];
    s32 prop_id = room->prop_ids[cell_x][cell_z];
    const MidgardDungeonZoneProp *prop = &zone->props[prop_id];
    MidgardVec3f local_pt;
    MidgardVec3f corner;
    f32 qx[4];
    f32 qz[4];
    f32 cx = room->prop_centers[cell_x][cell_z].x;
    f32 cz = room->prop_centers[cell_x][cell_z].z;

    D3drm_CreateFrame(&g_prop_bounds_frame, NULL);
    D3drm_SetFramePosition(
        g_prop_bounds_frame, NULL,
        (f32)((room->x + cell_x - g_dungeon_idx.entry_x) * g_dungeon_idx.tile_size),
        0.0f,
        (f32)((room->z + cell_z - g_dungeon_idx.entry_z) * g_dungeon_idx.tile_size));

    if (prop->place_rule == 3) {
        if (cell_x == 0) {
            D3drm_SetFramePosition(
                g_prop_bounds_frame, g_prop_bounds_frame, 0.0f, 0.0f, (f32)g_dungeon_idx.tile_size);
            g_prop_bounds_frame->lpVtbl->AddRotation(
                g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_HALF_PI_RAD);
        } else if (cell_z == 0) {
            g_prop_bounds_frame->lpVtbl->AddRotation(
                g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, 0.0f);
        } else if (cell_x == room->w - 1) {
            D3drm_SetFramePosition(
                g_prop_bounds_frame, g_prop_bounds_frame, (f32)g_dungeon_idx.tile_size, 0.0f, 0.0f);
            g_prop_bounds_frame->lpVtbl->AddRotation(
                g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_THREE_HALF_PI);
        } else if (cell_z == room->h - 1) {
            D3drm_SetFramePosition(
                g_prop_bounds_frame, g_prop_bounds_frame,
                (f32)g_dungeon_idx.tile_size, 0.0f, (f32)g_dungeon_idx.tile_size);
            g_prop_bounds_frame->lpVtbl->AddRotation(
                g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_PI_RAD);
        }
        D3drm_SetFramePosition(
            g_prop_bounds_frame, g_prop_bounds_frame,
            prop->offset.x, prop->offset.y, prop->offset.z);
        g_prop_bounds_frame->lpVtbl->AddRotation(
            g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, DUNGEON_PI_RAD);
    } else if (prop->place_rule == 4) {
        D3drm_SetFramePosition(
            g_prop_bounds_frame, NULL,
            (f32)((room->x - g_dungeon_idx.entry_x) * g_dungeon_idx.tile_size +
                  (room->w * g_dungeon_idx.tile_size) / 2),
            0.0f,
            (f32)((room->z - g_dungeon_idx.entry_z) * g_dungeon_idx.tile_size +
                  (room->h * g_dungeon_idx.tile_size) / 2));
        g_prop_bounds_frame->lpVtbl->AddRotation(
            g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, room->prop_rot_deg[cell_x][cell_z] * DUNGEON_DEG_TO_RAD);
    } else {
        D3drm_SetFramePosition(
            g_prop_bounds_frame, g_prop_bounds_frame,
            -prop->offset.x, prop->offset.y, prop->offset.z);
        if (prop->rotate_on_place != 0) {
            g_prop_bounds_frame->lpVtbl->AddRotation(
                g_prop_bounds_frame, 1U, 0.0f, 1.0f, 0.0f, room->prop_rot_deg[cell_x][cell_z] * DUNGEON_DEG_TO_RAD);
        }
    }

    g_prop_bounds_frame->lpVtbl->AddRotation(
        g_prop_bounds_frame, 1U, 1.0f, 0.0f, 0.0f, DUNGEON_PI_RAD);

    local_pt.x = ((f32)prop->bbox_min_x * prop->scale.x) / 2.0f + cx - margin;
    local_pt.y = 0.0f;
    local_pt.z = ((f32)prop->bbox_min_z * prop->scale.z) / 2.0f + cz - margin;
    g_prop_bounds_frame->lpVtbl->InverseTransform(g_prop_bounds_frame, &corner, &local_pt);
    qx[0] = corner.x + cx;
    qz[0] = corner.z + cz;

    local_pt.x = ((f32)prop->bbox_min_x * prop->scale.x) / 2.0f + cx - margin;
    local_pt.y = 0.0f;
    local_pt.z = ((f32)prop->bbox_max_z * prop->scale.z) / 2.0f + cz + margin;
    g_prop_bounds_frame->lpVtbl->InverseTransform(g_prop_bounds_frame, &corner, &local_pt);
    qx[1] = corner.x + cx;
    qz[1] = corner.z + cz;

    local_pt.x = ((f32)prop->bbox_max_x * prop->scale.x) / 2.0f + cx + margin;
    local_pt.y = 0.0f;
    local_pt.z = ((f32)prop->bbox_max_z * prop->scale.z) / 2.0f + cz + margin;
    g_prop_bounds_frame->lpVtbl->InverseTransform(g_prop_bounds_frame, &corner, &local_pt);
    qx[2] = corner.x + cx;
    qz[2] = corner.z + cz;

    local_pt.x = ((f32)prop->bbox_max_x * prop->scale.x) / 2.0f + cx + margin;
    local_pt.y = 0.0f;
    local_pt.z = ((f32)prop->bbox_min_z * prop->scale.z) / 2.0f + cz - margin;
    g_prop_bounds_frame->lpVtbl->InverseTransform(g_prop_bounds_frame, &corner, &local_pt);
    qx[3] = corner.x + cx;
    qz[3] = corner.z + cz;

    D3drm_DetachAndReleaseFrame(&g_prop_bounds_frame);
    if (g_prop_bounds_frame != NULL && g_prop_bounds_frame->lpVtbl->Release(g_prop_bounds_frame) == 0U) {
        g_prop_bounds_frame = NULL;
    }

    return (u32)Math_PointInQuad2D(test_x, test_z, qx[0], qz[0], qx[1], qz[1], qx[2], qz[2], qx[3], qz[3]);
}

void Dungeon_ClearStageActors(void)
{
    s32 i;

    if (g_dungeon_state.current_area == 0) {
        Town_CleanupScene();
    } else {
        if (g_dungeon_idx.map_cells != NULL) {
            Dungeon_FormatFloorDataPaths();
        }
        Dungeon_ClearFloorProps();
        for (i = 0; i < MIDGARD_MAX_GROUND_DROPS; i++) {
            if (g_ground_drops[i].active != 0) {
                DungeonMesh_RemoveGroundDrop(i);
            }
            if (i < g_dungeon_mob_count && g_town_npcs[i].actor.root_frame != NULL) {
                memset(&g_town_npcs[i], 0, sizeof(g_town_npcs[i]));
            }
        }
        DungeonMesh_FreeLayoutCells(&g_dungeon_idx);
    }
}

void Dungeon_CleanupCachedFloorFiles(void)
{
    s32 zone_idx;

    for (zone_idx = 0; zone_idx < 13; zone_idx++) {
        DungeonStage_DeleteMatchingFiles(zone_idx, "%02d\\*.idx");
        DungeonStage_DeleteMatchingFiles(zone_idx, "%02d\\*.str");
        DungeonStage_DeleteMatchingFiles(zone_idx, "%02d\\0*.x");
    }
}

char *DungeonStage_BuildExeRelativePath(char *path)
{
    if (path[1] != ':') {
        if (g_vfs_state.exe_dir[0] == '\0') {
            s32 len;
            const char *scan;

            GetModuleFileNameA(NULL, g_vfs_state.exe_dir, sizeof(g_vfs_state.exe_dir));
            len = lstrlenA(g_vfs_state.exe_dir);
            for (scan = g_vfs_state.exe_dir + len;
                 scan > g_vfs_state.exe_dir && *scan != '\\';
                 scan = CharPrevA(g_vfs_state.exe_dir, scan)) {
            }
            g_vfs_state.exe_dir[(s32)(scan - g_vfs_state.exe_dir)] = '\0';
        }
        wsprintfA(g_vfs_state.exe_rel_path_buf, "%s\\%s", g_vfs_state.exe_dir, path);
        return g_vfs_state.exe_rel_path_buf;
    }
    return path;
}

void Dungeon_ResetStageProgress(void)
{
    if ((g_dungeon_state.current_area != 0 || g_dungeon_state.current_subzone != 0) &&
        g_dungeon_state.current_area != 99 &&
        g_dungeon_state.current_subzone != 99) {
        s32 quarter_w = g_render_ctx.screen_width / 4;

        g_automap_mem_handle = GlobalAlloc(0x42U, (size_t)((g_dungeon_idx.room_count * 5 + 3) * 0x180));
        g_automap_verts_ptr = GlobalLock(g_automap_mem_handle);
        g_automap_rect.top = (quarter_w / g_dungeon_idx.grid_width) * 2;
        g_automap_rect.left = quarter_w * 3;
        g_automap_rect.right = g_automap_rect.left + quarter_w;
        g_automap_rect.bottom = g_automap_rect.top + quarter_w;
        g_automap_tile_px = g_automap_rect.top;
    }
}

void Dungeon_FreeFloorData(void)
{
    if (g_automap_mem_handle != NULL) {
        GlobalUnlock(g_automap_mem_handle);
        GlobalFree(g_automap_mem_handle);
        g_automap_mem_handle = NULL;
    }
}
