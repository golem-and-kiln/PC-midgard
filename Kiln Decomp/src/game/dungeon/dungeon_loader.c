/* Floor 3D mesh/model generation, fog & dynamic lighting setup, stage switching and collision. */

#include <string.h>

#include "game_globals.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_props.h"
#include "dungeon/dungeon_stage.h"
#include "dungeon/dungeon_map.h"
#include "player/player_magic.h"
#include "combat/combat_drops.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "town/town_scene.h"
#include "ui/hud_panels.h"
#include "ui/gdi_text.h"
#include "actors/npc_dialogue.h"
#include "core/story_events.h"
#include "audio/bgm_player.h"

static void DungeonLoad_AddDoorMeshToRoom(
    M_IDirect3DRMFrame *door_model, M_IDirect3DRMMeshBuilder *room_mb,
    f32 dx, f32 dz, f32 yaw_rad)
{
    M_IDirect3DRMFrame *door_frame = NULL;

    D3drm_CreateFrame(&door_frame, NULL);
    if (yaw_rad != 0.0f) {
        D3drm_SetFrameRotation(door_model, NULL, 0.0f, 1.0f, 0.0f, yaw_rad);
    }
    D3drm_SetFramePosition(door_model, NULL, dx, 0.0f, dz);
    door_frame->lpVtbl->AddVisual(door_frame, door_model);
    room_mb->lpVtbl->AddFrame(room_mb, door_frame);
    D3drm_DetachAndReleaseFrame(&door_frame);
    if (yaw_rad != 0.0f) {
        D3drm_SetFrameRotation(door_model, NULL, 0.0f, 1.0f, 0.0f, -yaw_rad);
    }
}

u32 Dungeon_LoadFloorModels(s32 zone_id, s32 subzone_id, MidgardDungeonIdxState *idx)
{
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[zone_id];
    M_IDirect3DRMMeshBuilder *wall_x_mb = NULL;
    M_IDirect3DRMMeshBuilder *wall_z_mb = NULL;
    M_IDirect3DRMFrame *door_closed_frame = NULL;
    M_IDirect3DRMFrame *door_open_frame = NULL;
    M_IDirect3DRMMeshBuilder *ceil_mb = NULL;
    M_IDirect3DRMTexture *floor_tex[10];
    M_IDirect3DRMTexture *wall_tex[10];
    M_IDirect3DRMTexture *ceil_tex[10];
    char loading_title[256];
    char tex_file[256];
    s32 portal_gx = -1;
    s32 portal_gz = -1;
    s32 r;
    s32 i;

    memset(floor_tex, 0, sizeof(floor_tex));
    memset(wall_tex, 0, sizeof(wall_tex));
    memset(ceil_tex, 0, sizeof(ceil_tex));

    idx->zone_id = zone_id;
    idx->subzone_id = subzone_id;

    D3drm_LoadMeshBuilderFile(
        &wall_x_mb,
        Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, zone_id, zone->wall_corner_x, DungeonMesh_DropTextureCallback),
        DungeonMesh_DropTextureCallback);
    wall_x_mb->lpVtbl->Translate(
        wall_x_mb, (f32)idx->tile_size * 0.5f, 0.0f, (f32)idx->tile_size * 0.5f);

    D3drm_LoadMeshBuilderFile(
        &wall_z_mb,
        Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, zone_id, zone->wall_straight_x, DungeonMesh_DropTextureCallback),
        DungeonMesh_DropTextureCallback);
    wall_z_mb->lpVtbl->Translate(
        wall_z_mb, (f32)idx->tile_size * 0.5f, 0.0f, (f32)idx->tile_size * 0.5f);

    {
        const char *door_c_name = (idx->zone_id == 3 && idx->subzone_id == 1)
                                  ? "t2a3.x"
                                  : zone->door_closed_x;
        D3drm_LoadFrameHierarchy(
            &door_closed_frame,
            Vfs_FormatAssetPath(
                MIDGARD_ASSET_STAGE_SUBDIR, zone_id, door_c_name, DungeonMesh_DropTextureCallback, 0),
            DungeonMesh_DropTextureCallback,
            NULL);
    }

    D3drm_LoadFrameHierarchy(
        &door_open_frame,
        Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, zone_id, zone->door_open_x, DungeonMesh_DropTextureCallback, 0),
        DungeonMesh_DropTextureCallback,
        NULL);

    if (zone->sky_ceiling_x[0] != '\0') {
        D3drm_LoadMeshBuilderFile(
            &ceil_mb,
            Vfs_FormatAssetPath(
                MIDGARD_ASSET_STAGE_SUBDIR, zone_id, zone->sky_ceiling_x, DungeonMesh_DropTextureCallback),
            DungeonMesh_DropTextureCallback);
    }

    DungeonMesh_BuildFloorLayout(idx);

    for (i = 0; i < zone->wall_tex_count; i++) {
        wsprintfA(tex_file, "%s.bmp", zone->wall_tex[i]);
        D3drm_LoadCachedTexture(&wall_tex[i], Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, tex_file));
    }
    for (i = 0; i < zone->floor_tex_count; i++) {
        wsprintfA(tex_file, "%s.bmp", zone->floor_tex[i]);
        D3drm_LoadCachedTexture(&floor_tex[i], Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, tex_file));
    }
    for (i = 0; i < zone->ceil_tex_count; i++) {
        wsprintfA(tex_file, "%s.bmp", zone->ceil_tex[i]);
        D3drm_LoadCachedTexture(&ceil_tex[i], Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, tex_file));
    }

    wsprintfA(loading_title, "T_Create");
    if (g_dungeon_state.current_floor > Dungeon_GetStageFloorIndex(3, 1)) {
        wsprintfA(loading_title, "D_Create");
    }
    Ui_DrawShadowedGdiText(0U, loading_title, 0, g_loading_label);

    for (r = 0; r < idx->room_count; r++) {
        const MidgardDungeonRoom *rm = &idx->rooms[r];
        M_IDirect3DRMMeshBuilder *room_mb = NULL;
        M_IDirect3DRMFrame *props_frame = NULL;
        M_IDirect3DRMMaterial *room_mat = NULL;
        s32 x;
        s32 z;

        D3drm_CreateMeshBuilder(&room_mb);
        for (z = rm->z - 1; z <= rm->z + rm->h; z++) {
            for (x = rm->x - 1; x <= rm->x + rm->w; x++) {
                u8 cell_val = idx->map_cells[DungeonMesh_CellIndex(idx, x, z)];
                f32 ts = (f32)idx->tile_size;
                f32 cx = ts * 0.5f + ts * (f32)(x - idx->entry_x);
                f32 cz = ts * 0.5f + ts * (f32)(z - idx->entry_z);

                g_current_build_texture = NULL;
                if (cell_val > 0x3BU && cell_val < 0x40U && idx->zone_id == 12 && idx->subzone_id == 1) {
                    idx->map_cells[DungeonMesh_CellIndex(idx, x, z)] = 'd';
                    cell_val = 'd';
                }
                if (cell_val > 0x3BU && cell_val < 0x40U && idx->zone_id == 10 && idx->subzone_id == 1) {
                    idx->map_cells[DungeonMesh_CellIndex(idx, x, z)] = 'd';
                    cell_val = 'd';
                }

                switch (cell_val) {
                case '3':
                    if (x != 0) {
                        wall_x_mb->lpVtbl->Translate(
                            wall_x_mb, ts * (f32)(x - idx->entry_x), 0.0f, ts * (f32)(z - idx->entry_z));
                        room_mb->lpVtbl->AddMeshBuilder(room_mb, wall_x_mb);
                        wall_x_mb->lpVtbl->Translate(
                            wall_x_mb, ts * (f32)-(x - idx->entry_x), 0.0f, ts * (f32)-(z - idx->entry_z));
                    } else {
                        break;
                    }
                    /* fall through */
                case '2':
                    if (z != 0) {
                        if (ceil_mb != NULL) {
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)(x - idx->entry_x), 0.0f, ts * (f32)(z - idx->entry_z));
                            room_mb->lpVtbl->AddMeshBuilder(room_mb, ceil_mb);
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)-(x - idx->entry_x), 0.0f, ts * (f32)-(z - idx->entry_z));
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)(x + 1 - idx->entry_x), 0.0f, ts * (f32)(z - idx->entry_z));
                            room_mb->lpVtbl->AddMeshBuilder(room_mb, ceil_mb);
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)-(x + 1 - idx->entry_x), 0.0f, ts * (f32)-(z - idx->entry_z));
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)(x - idx->entry_x), 0.0f, ts * (f32)(z + 1 - idx->entry_z));
                            room_mb->lpVtbl->AddMeshBuilder(room_mb, ceil_mb);
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)-(x - idx->entry_x), 0.0f, ts * (f32)-(z + 1 - idx->entry_z));
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)(x + 1 - idx->entry_x), 0.0f, ts * (f32)(z + 1 - idx->entry_z));
                            room_mb->lpVtbl->AddMeshBuilder(room_mb, ceil_mb);
                            ceil_mb->lpVtbl->Translate(
                                ceil_mb, ts * (f32)-(x + 1 - idx->entry_x), 0.0f, ts * (f32)-(z + 1 - idx->entry_z));
                        }
                        if (idx->map_cells[DungeonMesh_CellIndex(idx, x, z)] != '3') {
                            wall_z_mb->lpVtbl->Translate(
                                wall_z_mb, ts * (f32)(x - idx->entry_x), 0.0f, ts * (f32)(z - idx->entry_z));
                            room_mb->lpVtbl->AddMeshBuilder(room_mb, wall_z_mb);
                            wall_z_mb->lpVtbl->Translate(
                                wall_z_mb, ts * (f32)-(x - idx->entry_x), 0.0f, ts * (f32)-(z - idx->entry_z));
                        }
                    }
                    break;
                case '<':
                    DungeonLoad_AddDoorMeshToRoom(door_open_frame, room_mb, cx, cz, 3.1415927f);
                    break;
                case '=':
                    DungeonLoad_AddDoorMeshToRoom(door_open_frame, room_mb, cx, cz, 4.712389f);
                    break;
                case '>':
                    DungeonLoad_AddDoorMeshToRoom(door_open_frame, room_mb, cx, cz, 0.0f);
                    break;
                case '?':
                    DungeonLoad_AddDoorMeshToRoom(door_open_frame, room_mb, cx, cz, 1.5707964f);
                    break;
                case 'A':
                    DungeonLoad_AddDoorMeshToRoom(door_closed_frame, room_mb, cx, cz, 3.1415927f);
                    if (g_dungeon_idx.zone_id == 3 && g_dungeon_idx.subzone_id == 1) {
                        portal_gx = x;
                        portal_gz = z;
                    }
                    break;
                case 'B':
                    DungeonLoad_AddDoorMeshToRoom(door_closed_frame, room_mb, cx, cz, 4.712389f);
                    if (g_dungeon_idx.zone_id == 3 && g_dungeon_idx.subzone_id == 1) {
                        portal_gx = x;
                        portal_gz = z;
                    }
                    break;
                case 'C':
                    DungeonLoad_AddDoorMeshToRoom(door_closed_frame, room_mb, cx, cz, 0.0f);
                    if (g_dungeon_idx.zone_id == 3 && g_dungeon_idx.subzone_id == 1) {
                        portal_gx = x;
                        portal_gz = z;
                    }
                    break;
                case 'D':
                    DungeonLoad_AddDoorMeshToRoom(door_closed_frame, room_mb, cx, cz, 1.5707964f);
                    if (g_dungeon_idx.zone_id == 3 && g_dungeon_idx.subzone_id == 1) {
                        portal_gx = x;
                        portal_gz = z;
                    }
                    break;
                case 'd':
                {
                    u32 mask = 0U;
                    if (x == 0 || x == rm->x - 1 ||
                        idx->map_cells[(x - 1) * idx->grid_height - 1 + z] > 0x31U) {
                        mask |= 8U;
                    }
                    if (z == 0 || z == rm->z - 1 ||
                        idx->map_cells[x * idx->grid_height - 2 + z] > 0x31U) {
                        mask |= 4U;
                    }
                    if (idx->grid_width + 1 == x || x == rm->x + rm->w ||
                        idx->map_cells[(x + 1) * idx->grid_height - 1 + z] > 0x31U) {
                        mask |= 2U;
                    }
                    if (idx->grid_height + 1 == z || z == rm->z + rm->h ||
                        idx->map_cells[x * idx->grid_height + z] > 0x31U) {
                        mask |= 1U;
                    }
                    g_current_build_texture = (Util_NextRandomRange(2) == 0)
                        ? wall_tex[Util_NextRandomRange(zone->wall_tex_count)]
                        : wall_tex[0];
                    DungeonMesh_BuildWallBlock(
                        room_mb, idx, mask,
                        (x - idx->entry_x) * idx->tile_size,
                        0,
                        (z - idx->entry_z) * idx->tile_size);
                    break;
                }
                default:
                    break;
                }

                if (cell_val < 100U && (cell_val > 0x44U || cell_val < 0x3CU) &&
                    x != rm->x - 1 && z != rm->z - 1) {
                    g_current_build_texture = (Util_NextRandomRange(2) == 0)
                        ? floor_tex[Util_NextRandomRange(zone->floor_tex_count)]
                        : floor_tex[0];
                    DungeonProps_AddFloorOrCeilingQuad(
                        room_mb, idx, x - idx->entry_x, 0, z - idx->entry_z);

                    g_current_build_texture = (Util_NextRandomRange(2) == 0)
                        ? ceil_tex[Util_NextRandomRange(zone->ceil_tex_count)]
                        : ceil_tex[0];
                    DungeonProps_AddFloorOrCeilingQuad(
                        room_mb, idx, x - idx->entry_x, idx->tile_size, z - idx->entry_z);
                }
            }
        }

        DungeonProps_PopulateRoomObjects(idx, r);
        Dungeon_SetupStageProps(idx, r, &props_frame);
        room_mb->lpVtbl->AddFrame(room_mb, props_frame);
        D3drm_DetachAndReleaseFrame(&props_frame);

        wsprintfA(tex_file, "%02d%02d.x", subzone_id, r);
        {
            const char *out_path = Vfs_FormatAssetPath(
                MIDGARD_ASSET_STAGE_SUBDIR, zone_id, tex_file);
            M_HANDLE existing = CreateFileA(
                out_path, M_GENERIC_READ, 1U, NULL, M_OPEN_EXISTING, M_FILE_ATTRIBUTE_NORMAL, NULL);
            if (existing != M_INVALID_HANDLE_VALUE) {
                CloseHandle(existing);
                DeleteFileA(Vfs_FormatAssetPath(MIDGARD_ASSET_STAGE_SUBDIR, zone_id, tex_file));
            }
        }

        D3drm_CreateMaterialWhite(&room_mat, 50.0f);
        room_mb->lpVtbl->SetMaterial(room_mb, room_mat);
        room_mb->lpVtbl->Save(
            room_mb,
            Vfs_FormatAssetPath(MIDGARD_ASSET_STAGE_SUBDIR, zone_id, tex_file),
            0U,
            0xFU);

        if (room_mb->lpVtbl->Release(room_mb) == 0U) {
            room_mb = NULL;
        }
        if (room_mat != NULL && room_mat->lpVtbl->Release(room_mat) == 0U) {
            room_mat = NULL;
        }
        Ui_DrawShadowedGdiText(
            0U, loading_title, ((r + 1) * 100) / idx->room_count, "Now Creating...");
    }

    if (portal_gx != -1 && portal_gz != -1) {
        idx->map_cells[DungeonMesh_CellIndex(idx, portal_gx, portal_gz)] = 'd';
    }

    for (i = 0; i < zone->wall_tex_count; i++) {
        if (wall_tex[i] != NULL && wall_tex[i]->lpVtbl->Release(wall_tex[i]) == 0U) {
            wall_tex[i] = NULL;
        }
    }
    for (i = 0; i < zone->floor_tex_count; i++) {
        if (floor_tex[i] != NULL && floor_tex[i]->lpVtbl->Release(floor_tex[i]) == 0U) {
            floor_tex[i] = NULL;
        }
    }
    for (i = 0; i < zone->ceil_tex_count; i++) {
        if (ceil_tex[i] != NULL && ceil_tex[i]->lpVtbl->Release(ceil_tex[i]) == 0U) {
            ceil_tex[i] = NULL;
        }
    }

    if (wall_x_mb != NULL && wall_x_mb->lpVtbl->Release(wall_x_mb) == 0U) {
        wall_x_mb = NULL;
    }
    if (wall_z_mb != NULL && wall_z_mb->lpVtbl->Release(wall_z_mb) == 0U) {
        wall_z_mb = NULL;
    }
    if (ceil_mb != NULL && ceil_mb->lpVtbl->Release(ceil_mb) == 0U) {
        ceil_mb = NULL;
    }
    if (door_closed_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&door_closed_frame);
    }
    if (door_open_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&door_open_frame);
    }
    for (i = 1; i < zone->prop_count; i++) {
        if (g_prop_textures[i] != NULL && g_prop_textures[i]->lpVtbl->Release(g_prop_textures[i]) == 0U) {
            g_prop_textures[i] = NULL;
        }
    }
    DungeonProps_PlanFloorMonsters();
    return 1U;
}

s32 DungeonLoad_FindRoomAtCell(const MidgardDungeonIdxState *idx, s32 gx, s32 gz)
{
    s32 i;

    for (i = 0; i < idx->room_count; i++) {
        const MidgardDungeonRoom *rm = &idx->rooms[i];
        if (rm->x <= gx && rm->z <= gz && gx <= rm->x + rm->w && gz <= rm->z + rm->h) {
            return i;
        }
    }
    return -1;
}

u32 Dungeon_FormatFloorDataPaths(void)
{
    char file_name[256];
    const char *path;
    M_HANDLE file_handle;
    M_DWORD io_bytes = 0U;
    M_DWORD str_bytes;
    s32 i;

    for (i = 0; i < g_dungeon_mob_count; i++) {
        g_dungeon_mobs[i].active = 1;
    }

    wsprintfA(file_name, "%02d.idx", g_dungeon_state.current_subzone);
    path = Vfs_FormatAssetPath(
        MIDGARD_ASSET_STAGE_SUBDIR, g_dungeon_state.current_area, file_name);
    file_handle = CreateFileA(
        path, M_GENERIC_WRITE, 0U, NULL, M_CREATE_ALWAYS, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == M_INVALID_HANDLE_VALUE) {
        return 0U;
    }
    WriteFile(file_handle, &g_dungeon_idx, 0x217E0U, &io_bytes, NULL);
    CloseHandle(file_handle);

    wsprintfA(file_name, "%02d.str", g_dungeon_state.current_subzone);
    path = Vfs_FormatAssetPath(
        MIDGARD_ASSET_STAGE_SUBDIR, g_dungeon_state.current_area, file_name);
    file_handle = CreateFileA(
        path, M_GENERIC_WRITE, 0U, NULL, M_CREATE_ALWAYS, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == M_INVALID_HANDLE_VALUE) {
        return 0U;
    }
    str_bytes = (M_DWORD)(g_dungeon_idx.grid_width * g_dungeon_idx.grid_height);
    WriteFile(file_handle, g_dungeon_idx.map_cells, str_bytes, &io_bytes, NULL);
    CloseHandle(file_handle);
    return 1U;
}

u32 Dungeon_LoadIndexAndStructure(void)
{
    char file_name[256];
    const char *path;
    M_HANDLE file_handle;
    M_DWORD io_bytes = 0U;
    M_DWORD str_bytes;

    wsprintfA(file_name, "%02d.idx", g_dungeon_state.current_subzone);
    path = Vfs_FormatAssetPath(
        MIDGARD_ASSET_STAGE_SUBDIR, g_dungeon_state.current_area, file_name);
    file_handle = CreateFileA(
        path, M_GENERIC_READ, 1U, NULL, M_OPEN_EXISTING, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == M_INVALID_HANDLE_VALUE) {
        MessageBoxA(NULL, "Dungeon Data Index Load Error", "", 0U);
        return 0U;
    }
    ReadFile(file_handle, &g_dungeon_idx, 0x217E0U, &io_bytes, NULL);
    CloseHandle(file_handle);

    g_dungeon_idx.map_mem_handle = GlobalAlloc(
        0x42U, (size_t)(g_dungeon_idx.grid_width * g_dungeon_idx.grid_height));
    g_dungeon_idx.map_cells = GlobalLock(g_dungeon_idx.map_mem_handle);

    wsprintfA(file_name, "%02d.str", g_dungeon_state.current_subzone);
    path = Vfs_FormatAssetPath(
        MIDGARD_ASSET_STAGE_SUBDIR, g_dungeon_state.current_area, file_name);
    file_handle = CreateFileA(
        path, M_GENERIC_READ, 1U, NULL, M_OPEN_EXISTING, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle == M_INVALID_HANDLE_VALUE) {
        MessageBoxA(NULL, "Dungeon Data Structure Load Error", "", 0U);
        return 0U;
    }
    str_bytes = (M_DWORD)(g_dungeon_idx.grid_width * g_dungeon_idx.grid_height);
    ReadFile(file_handle, g_dungeon_idx.map_cells, str_bytes, &io_bytes, NULL);
    CloseHandle(file_handle);
    return 1U;
}

static void DungeonLoad_ConfigureZoneAtmosphere(s32 floor_id, s32 is_stage_warp)
{
    if (g_dungeon_state.current_subzone == 0) {
        lstrcpyA(g_loading_label, g_dungeon_floors[floor_id].area_name_down);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
            g_render_ctx.scene_frame, 0.0f, 600.0f, 1.0f);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogColor(
            g_render_ctx.scene_frame, 0x00C8C8C8U);
        D3drm_SetSceneLightRGB(0.5f, 0.5f, 0.5f);
        D3drm_SetSceneBackgroundColor(0x00C8C8C8U);
        if (is_stage_warp != 0) {
            g_dungeon_state.world_frame->lpVtbl->SetColorRGB(
                g_dungeon_state.world_frame, 1.0f, 1.0f, 1.0f);
        }
        g_dungeon_state.spawn_zone_guard = 1;
        Town_InteractWithInteriorNpc();
    } else if (g_dungeon_state.current_area == 99) {
        if (is_stage_warp == 0) {
            D3drm_SetSceneLightRGB(0.4f, 0.4f, 0.4f);
            Hud_CreatePointLightOnFrame(0.0f, 200.0f, 0.0f, 0.3f, 0.3f, 0.3f, 1e-7f, g_dungeon_state.world_frame);
        }
        g_dungeon_idx.zone_id = g_dungeon_state.current_area;
        g_dungeon_idx.subzone_id = g_dungeon_state.current_subzone;
    } else {
        const MidgardDungeonZoneDef *zone = &g_dungeon_zones[g_dungeon_state.current_area];
        f32 scale = (f32)Util_NextRandomRange(100) / 100.0f + 0.5f;
        M_D3DCOLOR fog_c = D3DRMCreateColorRGB(
            zone->fog_rgb[0] / 255.0f, zone->fog_rgb[1] / 255.0f, zone->fog_rgb[2] / 255.0f);

        g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
            g_render_ctx.scene_frame, 200.0f, 600.0f, 1.0f);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogColor(g_render_ctx.scene_frame, fog_c);
        Hud_CreatePointLightOnFrame(
            0.0f, 200.0f, 0.0f,
            scale * zone->light_rgb[0], scale * zone->light_rgb[1], scale * zone->light_rgb[2],
            1e-7f,
            g_dungeon_state.world_frame);
        D3drm_SetSceneLightRGB(
            scale * zone->ambient_rgb[0], scale * zone->ambient_rgb[1], scale * zone->ambient_rgb[2]);
        D3drm_SetSceneBackgroundColor(fog_c);
        g_dungeon_state.spawn_zone_guard = 0;
    }
}

static void DungeonLoad_LoadOrCreateFloorData(s32 seed_x, s32 seed_z, s32 seed_dir)
{
    char idx_name[256];
    M_HANDLE file_handle;

    if (g_dungeon_state.current_subzone == 0 || g_dungeon_state.current_area == 99) {
        return;
    }

    wsprintfA(idx_name, "%02d.idx", g_dungeon_state.current_subzone);
    file_handle = CreateFileA(
        Vfs_FormatAssetPath(
            MIDGARD_ASSET_STAGE_SUBDIR, g_dungeon_state.current_area, idx_name),
        M_GENERIC_READ,
        1U,
        NULL,
        M_OPEN_EXISTING,
        M_FILE_ATTRIBUTE_NORMAL,
        NULL);
    if (file_handle == M_INVALID_HANDLE_VALUE) {
        g_dungeon_idx.layout_mode = 2;
        g_dungeon_idx.grid_width = 20;
        g_dungeon_idx.grid_height = 20;
        g_dungeon_idx.entry_x = seed_x;
        g_dungeon_idx.entry_z = seed_z;
        g_dungeon_idx.entry_dir = seed_dir;
        g_dungeon_idx.exit_x = -1;
        g_dungeon_idx.exit_z = -1;
        g_dungeon_idx.tile_size = g_dungeon_zones[g_dungeon_state.current_area].tile_size;
        Dungeon_LoadFloorModels(
            g_dungeon_state.current_area, g_dungeon_state.current_subzone, &g_dungeon_idx);
        Dungeon_FormatFloorDataPaths();
    } else {
        CloseHandle(file_handle);
        Dungeon_LoadIndexAndStructure();
    }
    DungeonProps_LoadFloorMonstersAndLoot();
}

void Dungeon_SetupFloorLighting(s32 floor_id)
{
    s32 i;

    g_dungeon_state.bgm_started = 0;
    g_dungeon_idx.entry_dir = 0;
    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].active != 0) {
            DungeonLoad_UnregisterDynamicCollider(i);
        }
    }

    g_dungeon_state.current_floor = floor_id;
    g_dungeon_state.sector_count = floor_id;
    g_dungeon_state.current_area = g_dungeon_floors[floor_id].zone_id;
    g_dungeon_state.current_subzone = g_dungeon_floors[floor_id].subzone_id;

    if (g_dungeon_state.world_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_dungeon_state.world_frame);
    }
    D3drm_CreateFrame(&g_dungeon_state.world_frame, NULL);

    DungeonLoad_ConfigureZoneAtmosphere(floor_id, 0);
    DungeonLoad_LoadOrCreateFloorData(10, 0, 0);
}

s32 DungeonLoad_RegisterDynamicCollider(
    M_IDirect3DRMFrame *frame, s32 collider_radius, s32 is_player, u32 mob_idx)
{
    MidgardVec3f pos;
    s32 slot = g_dungeon_state.collider_high_water;
    s32 i;

    D3drm_GetFramePosition(frame, NULL, &pos);
    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].active == 0) {
            slot = i;
            break;
        }
    }
    if (g_dungeon_state.collider_high_water == slot) {
        g_dungeon_state.collider_high_water++;
    }

    DungeonMap_InitColliderBinding(&g_dynamic_colliders[slot], frame, g_dungeon_state.world_frame, &g_dungeon_idx);
    g_dynamic_colliders[slot].is_player = is_player;
    g_dynamic_colliders[slot].collision_radius = collider_radius;
    g_dynamic_colliders[slot].mob_idx = (is_player == 0) ? (s32)mob_idx : -1;
    g_dynamic_colliders[slot].last_x = pos.x;
    g_dynamic_colliders[slot].last_z = pos.z;
    g_dynamic_colliders[slot].active = 1;
    return slot;
}

void DungeonLoad_UpdateColliderFrame(s32 collider_handle, M_IDirect3DRMFrame *frame)
{
    g_dynamic_colliders[collider_handle].frame = frame;
}

void DungeonLoad_UnregisterDynamicCollider(s32 collider_handle)
{
    if (g_dynamic_colliders[collider_handle].is_player != 0) {
        DungeonMap_SyncActiveSectorVisibility(&g_dynamic_colliders[collider_handle]);
    }
    if (g_dynamic_colliders[collider_handle].active != 0) {
        g_dynamic_colliders[collider_handle].active = 0;
    }
    g_dynamic_colliders[collider_handle].frame = NULL;
    g_dynamic_colliders[collider_handle].is_player = 0;
}

static void DungeonLoad_DespawnDeadNpcCollider(s32 col_idx)
{
    s32 mob_idx = g_dynamic_colliders[col_idx].mob_idx;
    MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[mob_idx];

    mob->active = 0;
    if (mob->has_drop != 0) {
        MidgardVec3f pos_v;
        D3drm_GetFramePosition(mob->npc->actor.root_frame, NULL, &pos_v);
        DungeonMesh_SpawnGroundDrop(
            g_dynamic_colliders[col_idx].world_frame, &mob->pos, &mob->npc->drop_item);
        mob->has_drop = 0;
    }
    if (mob->npc->actor.root_frame != NULL) {
        mob->npc->actor.root_frame->lpVtbl->DeleteMoveCallback(
            mob->npc->actor.root_frame, (void *)Combat_ProcessDropsAndVictory, &mob->npc->actor);
        if (mob->npc->actor.weapon_attach_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&mob->npc->actor.weapon_attach_frame);
        }
        if (mob->npc->actor.shield_attach_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&mob->npc->actor.shield_attach_frame);
        }
        D3drm_SetFrameVelocity(mob->npc->actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        D3drm_SetFramePosition(
            mob->npc->actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -2000.0f);
    }
    g_mob_actor_in_use[mob->template_idx][mob->clone_idx] = 0;
    mob->npc->actor.root_frame = NULL;
    DungeonLoad_UnregisterDynamicCollider(col_idx);
}

u32 Dungeon_CheckWallCollision(s32 collider_handle)
{
    s32 i;
    MidgardVec3f new_pos = { 0.0f, 0.0f, 0.0f };

    if (collider_handle >= g_dungeon_state.collider_high_water) {
        return 0U;
    }

    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].active != 0 && g_dynamic_colliders[i].is_player == 0) {
            MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[g_dynamic_colliders[i].mob_idx];
            if (mob->npc->stats.death_fx_done == 0) {
                mob->active = 1;
            } else if (mob->active != 0) {
                DungeonLoad_DespawnDeadNpcCollider(i);
            }
        }
    }

    if (collider_handle == -1) {
        for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
            MidgardDynamicCollider *col = &g_dynamic_colliders[i];
            if (col->active == 0) {
                continue;
            }
            if (g_dungeon_state.current_subzone == 0 && g_dungeon_state.current_area == 0) {
                MidgardPlayerActor *actor = (col->is_player != 0)
                    ? &g_player_actor
                    : &g_dungeon_mobs[col->mob_idx].npc->actor;
                Town_CheckWorldBoundsCollision(actor);
            } else if (col->is_player == 0) {
                MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[col->mob_idx];
                if (mob->active != 0) {
                    Npc_UpdateDungeonMonsterAi(mob->npc, mob->ai_behavior, &mob->home_pos);
                    mob->engaged_flag = 1;
                    DungeonMap_BuildSectorGeometry(col, &new_pos.x);
                    D3drm_SetFramePosition(col->frame, NULL, new_pos.x, new_pos.y, new_pos.z);
                    mob->pos = new_pos;
                }
            } else {
                u32 res = DungeonMap_BuildSectorGeometry(col, &new_pos.x);
                if (res == 1U) {
                    if (g_dungeon_idx.zone_id == 11) {
                        Story_StartGardenCutscene(NULL);
                        return 1U;
                    }
                    if (g_app_state.story_progress < g_dungeon_floors[g_dungeon_state.current_floor].req_story_progress &&
                        g_dungeon_idx.zone_id != 99) {
                        Hud_ShowToastMessage(5, g_town_dialogue_strs[56]);
                        D3drm_SetFramePosition(col->frame, col->world_frame, new_pos.x, new_pos.y, new_pos.z);
                    } else {
                        g_dungeon_state.stage_transition_busy = 1;
                        Dungeon_SetupFloorFogAndLight(1);
                        D3drm_GetFramePosition(col->frame, col->world_frame, &new_pos);
                    }
                } else if (res == 2U) {
                    g_dungeon_state.stage_transition_busy = 1;
                    Dungeon_SetupFloorFogAndLight(-1);
                    D3drm_GetFramePosition(col->frame, col->world_frame, &new_pos);
                }
                D3drm_SetFramePosition(col->frame, col->world_frame, new_pos.x, new_pos.y, new_pos.z);
            }
        }
    } else if (g_dungeon_state.current_subzone == 0 && g_dungeon_state.current_area == 0) {
        if (g_dynamic_colliders[collider_handle].active != 0) {
            MidgardPlayerActor *actor = (g_dynamic_colliders[collider_handle].is_player != 0)
                ? &g_player_actor
                : &g_dungeon_mobs[g_dynamic_colliders[collider_handle].mob_idx].npc->actor;
            Town_CheckWorldBoundsCollision(actor);
        }
    } else if (g_dynamic_colliders[collider_handle].is_player == 0) {
        if (g_dynamic_colliders[collider_handle].active != 0) {
            MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[g_dynamic_colliders[collider_handle].mob_idx];
            Npc_UpdateDungeonMonsterAi(mob->npc, mob->ai_behavior, &mob->home_pos);
        }
        return 0U;
    } else if (g_dynamic_colliders[collider_handle].active != 0) {
        MidgardDynamicCollider *col = &g_dynamic_colliders[collider_handle];
        u32 res = DungeonMap_BuildSectorGeometry(col, &new_pos.x);
        if (res == 1U) {
            g_dungeon_state.stage_transition_busy = 1;
            Dungeon_SetupFloorFogAndLight(1);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_GetFramePosition(col->frame, col->world_frame, &new_pos);
        } else if (res == 2U) {
            g_dungeon_state.stage_transition_busy = 1;
            Dungeon_SetupFloorFogAndLight(-1);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_GetFramePosition(col->frame, col->world_frame, &new_pos);
        }
        D3drm_SetFramePosition(col->frame, NULL, new_pos.x, new_pos.y, new_pos.z);
    }

    if (g_dungeon_state.current_subzone != 0 || g_dungeon_state.current_area != 0 ||
        g_dungeon_state.bgm_started != 0 || g_dungeon_state.stage_transition_busy != 0) {
        s32 track = g_dungeon_zones[g_dungeon_state.current_area].bgm_track;
        if (track != 0 && g_dungeon_state.bgm_started == 0 &&
            g_dungeon_state.stage_transition_busy == 0) {
            Audio_PlayBgmTrackDefault((u32)track, 1U);
            g_dungeon_state.bgm_started = 1;
        } else {
            g_dungeon_state.stage_transition_busy = 0;
        }
    }
    return 1U;
}

static void DungeonLoad_TeardownFloorAssets(s32 save_exit_flag, s32 *out_x, s32 *out_z, s32 *out_dir)
{
    s32 i;

    Player_SaveProfileDat();
    if (g_dungeon_zones[g_dungeon_state.current_area].bgm_track != 0 &&
        g_dungeon_state.bgm_started != 0) {
        Audio_StopBgm();
    }
    g_dungeon_state.bgm_started = 0;

    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].active != 0) {
            DungeonLoad_UnregisterDynamicCollider(i);
        }
    }

    if (g_dungeon_state.current_subzone == 0) {
        Town_CleanupScene();
    } else {
        if (save_exit_flag != 0 && g_dungeon_idx.map_cells != NULL) {
            Dungeon_FormatFloorDataPaths();
            if (save_exit_flag > 0) {
                s32 cell = DungeonMesh_CellIndex(&g_dungeon_idx, g_dungeon_idx.exit_x, g_dungeon_idx.exit_z);
                *out_dir = (s32)g_dungeon_idx.map_cells[cell] - '<';
                *out_x = g_dungeon_idx.exit_x;
                *out_z = g_dungeon_idx.exit_z;
            } else {
                *out_dir = g_dungeon_idx.entry_dir;
                *out_x = g_dungeon_idx.entry_x;
                *out_z = g_dungeon_idx.entry_z;
            }
        }
        Dungeon_ClearStageActors();
        Dungeon_FreeFloorData();
        if (g_dungeon_state.world_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&g_dungeon_state.world_frame);
            g_dungeon_state.world_frame = NULL;
        }
    }
}

static void DungeonLoad_ApplySpawnPositions(f32 spawn_x, f32 spawn_z, s32 facing_mode)
{
    MidgardVec3f pos_v;
    s32 i;

    if (g_dungeon_state.current_subzone != 0 || g_dungeon_state.current_area != 0) {
        switch (facing_mode) {
        case 0:
        case 0x3C:
        case 0x41:
            D3drm_SetFrameOrientation(
                g_player_actor.root_frame, g_dungeon_state.world_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            break;
        case 1:
        case 0x3D:
        case 0x42:
            D3drm_SetFrameOrientation(
                g_player_actor.root_frame, g_dungeon_state.world_frame,
                1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
            break;
        case 2:
        case 0x3E:
        case 0x43:
            D3drm_SetFrameOrientation(
                g_player_actor.root_frame, g_dungeon_state.world_frame,
                0.0f, 0.0f, -1.0f, 0.0f, 1.0f, 0.0f);
            break;
        case 3:
        case 0x3F:
        case 0x44:
            D3drm_SetFrameOrientation(
                g_player_actor.root_frame, g_dungeon_state.world_frame,
                -1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f);
            break;
        default:
            break;
        }
    }

    Player_ReloadBodyModel(1);
    Player_AttachWeaponEffects();
    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].is_player != 0) {
            D3drm_GetFramePosition(g_dynamic_colliders[i].frame, NULL, &pos_v);
            D3drm_SetFramePosition(
                g_dynamic_colliders[i].frame, g_dungeon_state.world_frame,
                spawn_x, pos_v.y, spawn_z);
            g_dynamic_colliders[i].last_x = spawn_x;
            g_dynamic_colliders[i].last_z = spawn_z;
        }
    }
    Dungeon_ResetStageProgress();
}

void Dungeon_SetupFloorFogAndLight(s32 floor_delta)
{
    s32 seed_x = 10;
    s32 seed_z = 0;
    s32 seed_dir = 0;
    f32 spawn_x = 0.0f;
    f32 spawn_z = 0.0f;

    DungeonLoad_TeardownFloorAssets((floor_delta < 0) ? -1 : 1, &seed_x, &seed_z, &seed_dir);

    if (floor_delta < 0) {
        lstrcpyA(g_loading_label, g_dungeon_floors[g_dungeon_state.current_floor].area_name_up);
    } else {
        lstrcpyA(g_loading_label, g_dungeon_floors[g_dungeon_state.current_floor].area_name_down);
    }

    g_dungeon_state.current_floor += floor_delta;
    g_dungeon_state.sector_count = g_dungeon_state.current_floor;
    g_dungeon_state.current_area = g_dungeon_floors[g_dungeon_state.current_floor].zone_id;
    g_dungeon_state.current_subzone = g_dungeon_floors[g_dungeon_state.current_floor].subzone_id;

    if (g_dungeon_state.current_subzone != 0) {
        Ui_DrawShadowedGdiText(
            (u32)g_dungeon_state.current_subzone, g_loading_label, 0, "Now Loading...");
    }

    if (g_dungeon_state.world_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_dungeon_state.world_frame);
        g_dungeon_state.world_frame = NULL;
    }
    D3drm_CreateFrame(&g_dungeon_state.world_frame, NULL);
    DungeonLoad_ConfigureZoneAtmosphere(g_dungeon_state.current_floor, 1);
    DungeonLoad_LoadOrCreateFloorData(seed_x, seed_z, seed_dir);

    if ((g_dungeon_state.current_subzone != 0 || g_dungeon_state.current_area != 0) &&
        floor_delta == -1) {
        u8 exit_ch = g_dungeon_idx.map_cells[
            DungeonMesh_CellIndex(&g_dungeon_idx, g_dungeon_idx.exit_x, g_dungeon_idx.exit_z)];
        f32 lx = (f32)g_dungeon_idx.exit_x;
        f32 lz = (f32)g_dungeon_idx.exit_z;

        switch (exit_ch) {
        case '<': lz += 1.0f; break;
        case '=': lx += 1.0f; break;
        case '>': lz -= 1.0f; break;
        case '?': lx -= 1.0f; break;
        default: break;
        }
        spawn_x = (lx - (f32)g_dungeon_idx.entry_x) * (f32)g_dungeon_idx.tile_size;
        spawn_z = (lz - (f32)g_dungeon_idx.entry_z) * (f32)g_dungeon_idx.tile_size;
        DungeonLoad_ApplySpawnPositions(spawn_x, spawn_z, (s32)exit_ch);
    } else {
        DungeonLoad_ApplySpawnPositions(spawn_x, spawn_z, g_dungeon_idx.entry_dir);
    }
}

void Dungeon_LoadStage(s32 stage_index)
{
    s32 seed_x = 10;
    s32 seed_z = 0;
    s32 seed_dir = 0;
    f32 spawn_x = 0.0f;
    f32 spawn_z = 0.0f;

    DungeonLoad_TeardownFloorAssets((stage_index == -1) ? 1 : 0, &seed_x, &seed_z, &seed_dir);

    g_loading_label[0] = '\0';
    g_dungeon_state.current_floor = stage_index;
    g_dungeon_state.sector_count = stage_index;
    g_dungeon_state.current_area = g_dungeon_floors[stage_index].zone_id;
    g_dungeon_state.current_subzone = g_dungeon_floors[stage_index].subzone_id;

    if (g_dungeon_state.world_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_dungeon_state.world_frame);
        g_dungeon_state.world_frame = NULL;
    }
    D3drm_CreateFrame(&g_dungeon_state.world_frame, NULL);
    DungeonLoad_ConfigureZoneAtmosphere(stage_index, 1);
    DungeonLoad_LoadOrCreateFloorData(seed_x, seed_z, seed_dir);

    if (stage_index == -1 && (g_dungeon_state.current_subzone != 0 || g_dungeon_state.current_area != 0)) {
        u8 exit_ch = g_dungeon_idx.map_cells[
            DungeonMesh_CellIndex(&g_dungeon_idx, g_dungeon_idx.exit_x, g_dungeon_idx.exit_z)];
        f32 lx = (f32)g_dungeon_idx.exit_x;
        f32 lz = (f32)g_dungeon_idx.exit_z;

        switch (exit_ch) {
        case '<': lz += 1.0f; break;
        case '=': lx += 1.0f; break;
        case '>': lz -= 1.0f; break;
        case '?': lx -= 1.0f; break;
        default: break;
        }
        spawn_x = (lx - (f32)g_dungeon_idx.entry_x) * (f32)g_dungeon_idx.tile_size;
        spawn_z = (lz - (f32)g_dungeon_idx.entry_z) * (f32)g_dungeon_idx.tile_size;
    }
    DungeonLoad_ApplySpawnPositions(spawn_x, spawn_z, g_dungeon_idx.entry_dir);
}

s32 Dungeon_GetStageFloorIndex(s32 zone, s32 subzone)
{
    s32 i;

    for (i = 0; i < 34; i++) {
        if (g_dungeon_floors[i].zone_id == 99 && g_dungeon_floors[i].subzone_id == 99) {
            return -1;
        }
        if ((zone == g_dungeon_floors[i].zone_id || zone == -1) &&
            (subzone == g_dungeon_floors[i].subzone_id || subzone == -1)) {
            return i;
        }
    }
    return -1;
}

u32 Dungeon_ResolveCameraCollision(
    MidgardVec3f *out_pos, const MidgardVec3f *from_pos, const MidgardVec3f *target_pos)
{
    *out_pos = *target_pos;
    if (g_dungeon_state.current_subzone == 99 || g_dungeon_state.world_frame == NULL) {
        return 0U;
    }
    if (g_dungeon_state.current_subzone == 0 && g_dungeon_state.current_area == 0) {
        return Town_ClipCameraRayAgainstBuildings(from_pos, target_pos, out_pos);
    }
    return DungeonMap_ClipMovementRay(&g_dungeon_idx, from_pos, target_pos, out_pos, 0);
}
