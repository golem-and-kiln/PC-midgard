/* Wall/door collision probing, movement ray clipping, dynamic sector mesh streaming and 2D math. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "dungeon/dungeon_map.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_props.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_stage.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"
#include "ui/hud_panels.h"
#include "ui/gdi_text.h"
#include "actors/npc_dialogue.h"

#define MAP_CELL_WALKABLE_LIMIT     100U
#define MAP_CELL_SOLID_START        0x32U
#define MAP_TILE_DOOR_NS_ALT        0x32U
#define MAP_TILE_DOOR_EW_ALT        0x33U
#define MAP_TILE_DOOR_N             0x3CU
#define MAP_TILE_DOOR_W             0x3DU
#define MAP_TILE_DOOR_S             0x3EU
#define MAP_TILE_DOOR_E             0x3FU
#define MAP_TILE_DOOR_N_LOCKED      0x41U
#define MAP_TILE_DOOR_W_LOCKED      0x42U
#define MAP_TILE_DOOR_S_LOCKED      0x43U
#define MAP_TILE_DOOR_E_LOCKED      0x44U

static u32 DungeonMap_TestSampleCellBlocked(
    const MidgardDungeonIdxState *idx, const MidgardDungeonZoneDef *zone,
    f32 pos_x, f32 pos_z, s32 dx, s32 dz, s32 margin, s32 is_player, s32 update_door_flag)
{
    s32 ix = (s32)pos_x;
    s32 iz = (s32)pos_z;
    s32 gx = (ix + idx->entry_x * idx->tile_size + dx) / idx->tile_size;
    s32 gz = (iz + idx->entry_z * idx->tile_size + dz) / idx->tile_size;
    u8 tile = idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)];
    f32 rem_x = (f32)fabs((f64)(ix % idx->tile_size));
    f32 rem_z = (f32)fabs((f64)(iz % idx->tile_size));
    s32 sub_step = idx->tile_size / zone->wall_subdivisions;

    if (tile >= MAP_CELL_WALKABLE_LIMIT) {
        return 1U;
    }

    if (update_door_flag != 0) {
        g_map_hit_door_flag = (tile == MAP_TILE_DOOR_EW_ALT || tile == MAP_TILE_DOOR_NS_ALT) ? 1U : 0U;
    }

    switch (tile) {
    case MAP_TILE_DOOR_NS_ALT:
    case MAP_TILE_DOOR_N:
    case MAP_TILE_DOOR_S:
    case MAP_TILE_DOOR_N_LOCKED:
    case MAP_TILE_DOOR_S_LOCKED:
        if (is_player == 0) {
            return 1U;
        }
        if (rem_x - (f32)margin < (f32)sub_step) {
            return 1U;
        }
        if ((f32)(sub_step * (zone->wall_subdivisions - 1)) < (f32)margin + rem_x) {
            return 1U;
        }
        break;
    case MAP_TILE_DOOR_EW_ALT:
    case MAP_TILE_DOOR_W:
    case MAP_TILE_DOOR_E:
    case MAP_TILE_DOOR_W_LOCKED:
    case MAP_TILE_DOOR_E_LOCKED:
        if (is_player == 0) {
            return 1U;
        }
        if (rem_z - (f32)margin < (f32)sub_step) {
            return 1U;
        }
        if ((f32)(sub_step * (zone->wall_subdivisions - 1)) < (f32)margin + rem_z) {
            return 1U;
        }
        break;
    default:
        break;
    }
    return 0U;
}

static void DungeonMap_DetachSectorVisuals(
    M_IDirect3DRMFrame *world_frame, const MidgardDungeonIdxState *idx, s32 sector_idx)
{
    s32 n;

    if (sector_idx == -1) {
        return;
    }
    world_frame->lpVtbl->DeleteVisual(world_frame, g_room_sector_meshes[sector_idx]);
    for (n = 0; n < 4; n++) {
        s32 nb = idx->rooms[sector_idx].neighbor_rooms[n];
        if (nb != -1) {
            world_frame->lpVtbl->DeleteVisual(world_frame, g_room_sector_meshes[nb]);
        }
    }
}

static void DungeonMap_AttachSectorAndLights(
    M_IDirect3DRMFrame *world_frame, const MidgardDungeonIdxState *idx, s32 sector_idx)
{
    s32 i;

    if (sector_idx == -1) {
        return;
    }
    world_frame->lpVtbl->AddVisual(world_frame, g_room_sector_meshes[sector_idx]);
    for (i = 0; i < 36; i++) {
        const MidgardVec3f *lp = &idx->rooms[sector_idx].prop_light_pos[i / 6][i % 6];
        if (lp->x != 0.0f || lp->y != 0.0f || lp->z != 0.0f) {
            M_IDirect3DRMFrame *fx_frame = NULL;
            Npc_LoadPortraitSurface(&fx_frame, g_room_light_frame, 0);
            D3drm_SetFramePosition(fx_frame, g_room_light_frame, lp->x, lp->y, lp->z);
        }
    }
}

static s32 DungeonMap_CheckDynamicColliders(MidgardDynamicCollider *col, MidgardVec3f *pos)
{
    f32 orig_x = col->last_x;
    f32 orig_z = col->last_z;
    s32 hit = 0;
    s32 i;

    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        MidgardDynamicCollider *other = &g_dynamic_colliders[i];
        f32 dist;
        s32 min_sep;

        if (other == col || other->active == 0) {
            continue;
        }
        min_sep = (col->collision_radius + other->collision_radius) / 2;
        D3drm_GetFramePosition(other->frame, NULL, pos);
        dist = (f32)sqrt((f64)((col->last_z - pos->z) * (col->last_z - pos->z) +
                               (col->last_x - pos->x) * (col->last_x - pos->x)));
        if (dist < (f32)min_sep) {
            col->hit_state = 2U;
            hit = 1;
            if ((f32)sqrt((f64)((col->last_z - pos->z) * (col->last_z - pos->z) +
                                (orig_x - pos->x) * (orig_x - pos->x))) < (f32)min_sep) {
                col->last_z = orig_z;
            }
            if ((f32)sqrt((f64)((orig_z - pos->z) * (orig_z - pos->z) +
                                (col->last_x - pos->x) * (col->last_x - pos->x))) < (f32)min_sep) {
                col->last_x = orig_x;
            }
            if (other->is_player == 0) {
                D3drm_SetFrameVelocity(other->frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            }
        }
    }
    return hit;
}

u32 DungeonMap_PointNearSegment2D(
    s32 x0, s32 z0, s32 x1, s32 z1, s32 px, s32 pz, s32 max_dist)
{
    s32 dx = x1 - x0;
    s32 dz = z1 - z0;
    s32 denom;
    s32 dot;
    s32 proj_x;
    s32 proj_z;
    s32 dist;

    if (x0 == x1 && z0 == z1) {
        return 0U;
    }
    denom = dx * dx + dz * dz;
    dot = (px - x0) * dx + (pz - z0) * dz;
    proj_x = dx * (dot / denom) + x0;
    proj_z = dz * (dot / denom) + z0;
    dist = (s32)sqrt((f64)((px - proj_x) * (px - proj_x) + (pz - proj_z) * (pz - proj_z)));
    return (max_dist < dist) ? 0U : 1U;
}

u32 DungeonMap_CheckFrameCollision(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame,
    void *idx_ptr, s32 margin, s32 is_player)
{
    MidgardDungeonIdxState *idx = idx_ptr;
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[idx->zone_id];
    MidgardVec3f pos;

    D3drm_GetFramePosition(frame, world_frame, &pos);
    if (pos.x > (f32)(idx->grid_width * idx->tile_size) ||
        pos.z > (f32)(idx->grid_height * idx->tile_size)) {
        return 1U;
    }
    if (DungeonMap_TestSampleCellBlocked(idx, zone, pos.x, pos.z, 0, 0, margin, is_player, is_player) != 0U) {
        return 1U;
    }
    if (DungeonMap_TestSampleCellBlocked(idx, zone, pos.x, pos.z, margin, 0, margin, is_player, 0) != 0U) {
        return 1U;
    }
    if (DungeonMap_TestSampleCellBlocked(idx, zone, pos.x, pos.z, -margin, 0, margin, is_player, 0) != 0U) {
        return 1U;
    }
    if (DungeonMap_TestSampleCellBlocked(idx, zone, pos.x, pos.z, 0, margin, margin, is_player, 0) != 0U) {
        return 1U;
    }
    if (DungeonMap_TestSampleCellBlocked(idx, zone, pos.x, pos.z, 0, -margin, margin, is_player, 0) != 0U) {
        return 1U;
    }
    return 0U;
}

u32 DungeonMap_CheckDoorTileTrigger(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame,
    void *idx_ptr, u32 unused_radius,
    s32 check_north, s32 check_east, s32 check_south, s32 check_west)
{
    MidgardDungeonIdxState *idx = idx_ptr;
    MidgardVec3f pos;
    s32 gx;
    s32 gz;
    u8 tile;

    (void)unused_radius;
    D3drm_GetFramePosition(frame, world_frame, &pos);
    if (pos.x > (f32)(idx->grid_width * idx->tile_size)) {
        return 0U;
    }
    gx = ((s32)pos.x + idx->entry_x * idx->tile_size) / idx->tile_size;
    gz = ((s32)pos.z + idx->entry_z * idx->tile_size) / idx->tile_size;
    tile = idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)];
    if (tile < MAP_TILE_DOOR_N || tile > MAP_TILE_DOOR_E_LOCKED) {
        return 0U;
    }
    if ((check_north != 0 && tile == MAP_TILE_DOOR_N) ||
        (check_east != 0 && tile == MAP_TILE_DOOR_W) ||
        (check_south != 0 && tile == MAP_TILE_DOOR_S) ||
        (check_west != 0 && tile == MAP_TILE_DOOR_E)) {
        return 1U;
    }
    if ((check_north != 0 && tile == MAP_TILE_DOOR_N_LOCKED) ||
        (check_east != 0 && tile == MAP_TILE_DOOR_W_LOCKED) ||
        (check_south != 0 && tile == MAP_TILE_DOOR_S_LOCKED) ||
        (check_west != 0 && tile == MAP_TILE_DOOR_E_LOCKED)) {
        return 2U;
    }
    return 0U;
}

void DungeonMap_InitColliderBinding(
    void *collider, M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *world_frame, void *idx_ptr)
{
    MidgardDynamicCollider *col = collider;
    MidgardVec3f pos;

    col->frame = frame;
    col->world_frame = world_frame;
    col->idx = idx_ptr;
    D3drm_GetFramePosition(frame, world_frame, &pos);
    col->last_x = pos.x;
    col->last_z = pos.z;
}

u32 DungeonMap_ClipMovementRay(
    void *idx_ptr, const MidgardVec3f *from_pos, const MidgardVec3f *to_pos,
    MidgardVec3f *out_pos, s32 mode)
{
    MidgardDungeonIdxState *idx = idx_ptr;
    MidgardVec3f adj_from = *from_pos;
    MidgardVec3f adj_to = *to_pos;
    s32 x0;
    s32 x1;
    s32 z0;
    s32 z1;
    s32 step_x;
    s32 step_z;
    s32 cur_x;
    s32 cur_y;
    s32 cur_z;

    if (idx->zone_id == 99) {
        return 0U;
    }

    *out_pos = *to_pos;
    if (adj_from.x < 0.0f) {
        adj_from.x += 0.99f;
    }
    if (adj_to.x < 0.0f) {
        adj_to.x += 0.99f;
    }
    if (adj_from.z < 0.0f) {
        adj_from.z += 0.99f;
    }
    if (adj_to.z < 0.0f) {
        adj_to.z += 0.99f;
    }

    x0 = (s32)adj_from.x;
    x1 = (s32)adj_to.x;
    z0 = (s32)adj_from.z;
    z1 = (s32)adj_to.z;
    step_x = (x1 < x0) ? -1 : 1;
    step_z = (z1 < z0) ? -1 : 1;

    if (fabs((f64)(x1 - x0)) <= fabs((f64)(z1 - z0))) {
        f32 slope_x = (adj_to.x - adj_from.x) / (adj_to.z - adj_from.z);
        f32 slope_y = (adj_to.y - adj_from.y) / (adj_to.z - adj_from.z);

        for (cur_z = z0; cur_z != z1; cur_z += step_z) {
            s32 gx;
            s32 gz;
            u8 tile;

            cur_x = (s32)((f32)x0 + (f32)(cur_z - z0) * slope_x);
            cur_y = (s32)((f32)(cur_z - z0) * slope_y + adj_from.y);
            gx = (cur_x < 0)
                 ? idx->entry_x - (s32)(fabs((f64)(cur_x / idx->tile_size)) + 1.0)
                 : cur_x / idx->tile_size + idx->entry_x;
            gz = (cur_z < 0)
                 ? idx->entry_z - (s32)(fabs((f64)(cur_z / idx->tile_size)) + 1.0)
                 : cur_z / idx->tile_size + idx->entry_z;
            tile = idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)];
            if ((mode == 0 && (tile >= MAP_CELL_WALKABLE_LIMIT || cur_y < 0 || cur_y > idx->tile_size)) ||
                (mode != 0 && (tile >= MAP_CELL_SOLID_START || cur_y < 0 || cur_y > idx->tile_size))) {
                out_pos->x = (f32)cur_x;
                out_pos->y = (f32)cur_y;
                out_pos->z = (f32)cur_z;
                return 1U;
            }
        }
    } else {
        f32 slope_z = (adj_to.z - adj_from.z) / (adj_to.x - adj_from.x);
        f32 slope_y = (adj_to.y - adj_from.y) / (adj_to.x - adj_from.x);

        for (cur_x = x0; cur_x != x1; cur_x += step_x) {
            s32 gx;
            s32 gz;
            u8 tile;

            cur_z = (s32)((f32)z0 + (f32)(cur_x - x0) * slope_z);
            cur_y = (s32)((f32)(cur_x - x0) * slope_y + adj_from.y);
            gx = (cur_x < 0)
                 ? idx->entry_x - (s32)(fabs((f64)(cur_x / idx->tile_size)) + 1.0)
                 : cur_x / idx->tile_size + idx->entry_x;
            gz = (cur_z < 0)
                 ? idx->entry_z - (s32)(fabs((f64)(cur_z / idx->tile_size)) + 1.0)
                 : cur_z / idx->tile_size + idx->entry_z;
            tile = idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)];
            if ((mode == 0 && (tile >= MAP_CELL_WALKABLE_LIMIT || cur_y < 0 || cur_y > idx->tile_size)) ||
                (mode != 0 && (tile >= MAP_CELL_SOLID_START || cur_y < 0 || cur_y > idx->tile_size))) {
                out_pos->x = (f32)cur_x;
                out_pos->y = (f32)cur_y;
                out_pos->z = (f32)cur_z;
                return 1U;
            }
        }
    }
    return 0U;
}

u32 DungeonMap_BuildSectorGeometry(void *actor_slot, f32 *spawn_pos)
{
    MidgardDynamicCollider *col = actor_slot;
    MidgardDungeonIdxState *idx = col->idx;
    MidgardVec3f pos;
    MidgardVec3f tmp_pos;
    f32 prev_x;
    f32 prev_z;
    s32 i;

    col->frame->lpVtbl->GetPosition(col->frame, col->world_frame, &pos);

    if (idx->zone_id == 99) {
        D3drm_GetFramePosition(col->frame, NULL, &pos);
        prev_x = col->last_x;
        prev_z = col->last_z;
        if ((f32)sqrt((f64)(pos.z * pos.z + pos.x * pos.x)) < 990.0f) {
            col->last_x = pos.x;
            col->last_z = pos.z;
        } else {
            f32 cand_x = pos.x;
            f32 cand_z = pos.z;

            col->hit_state = 1U;
            if ((f32)sqrt((f64)(col->last_z * col->last_z + cand_x * cand_x)) < 990.0f) {
                col->last_x = cand_x;
            }
            if ((f32)sqrt((f64)(cand_z * cand_z + col->last_x * col->last_x)) < 990.0f) {
                col->last_z = cand_z;
            }
        }

        DungeonMap_CheckDynamicColliders(col, &tmp_pos);
        spawn_pos[0] = col->last_x;
        spawn_pos[1] = 0.1f;
        spawn_pos[2] = col->last_z;
        D3drm_SetFramePosition(col->frame, NULL, pos.x, 0.1f, pos.z);
        col->last_x = (pos.x == col->last_x) ? pos.x : prev_x;
        col->last_z = (pos.z == col->last_z) ? pos.z : prev_z;

        if (col->is_player != 0) {
            if (g_dungeon_state.minimap_frame == NULL) {
                DungeonProps_SpawnBossEncounter();
            }
            if (g_dungeon_mobs[0].npc->stats.death_fx_done != 0) {
                D3drm_DetachAndReleaseFrame(&g_dungeon_state.minimap_frame);
                g_dungeon_state.minimap_frame = NULL;
                return 1U;
            }
        }
        if (idx->subzone_id == 1) {
            if (col->is_player != 0 && g_dungeon_state.minimap_frame == NULL) {
                Hud_CreateFloorGridMesh(&g_dungeon_state.minimap_frame, "d1f1.bmp", 0x80, 10);
                Hud_CreatePointLightOnFrame(
                    0.0f, 200.0f, 0.0f, 0.3f, 0.3f, 0.3f, 0.0000001f, g_dungeon_state.minimap_frame);
                D3drm_SetSceneLightRGB(0.2f, 0.2f, 0.2f);
                D3drm_SetSceneBackgroundColor(0U);
                g_render_ctx.scene_frame->lpVtbl->SetSceneBackground(
                    g_render_ctx.scene_frame, 0xFF000000U);
                g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
                    g_render_ctx.scene_frame, 400.0f, 1260.0f, 1.0f);
                g_hud_state.sky_enabled = 0;
            }
        } else if (idx->subzone_id == 2 && col->is_player != 0 && g_dungeon_state.minimap_frame == NULL) {
            const char *tower_top = Vfs_FormatAssetPath(
                MIDGARD_ASSET_STAGE_SUBDIR, 0, "99\\t6f1.x");
            D3drm_CreateFrame(&g_dungeon_state.minimap_frame, NULL);
            Hud_CreatePointLightOnFrame(
                0.0f, 200.0f, 0.0f, 0.6f, 0.6f, 0.6f, 0.0000001f, g_dungeon_state.minimap_frame);
            D3drm_SetSceneLightRGB(0.4f, 0.4f, 0.4f);
            D3drm_SetSceneBackgroundColor(0U);
            g_render_ctx.scene_frame->lpVtbl->SetSceneBackground(
                g_render_ctx.scene_frame, 0xFFC0C0C0U);
            g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
                g_render_ctx.scene_frame, 800.0f, 1260.0f, 1.0f);
            D3drm_LoadFrameHierarchy(&col->world_frame, tower_top, Math_AppendBasename, NULL);
            D3drm_SetFramePosition(col->world_frame, NULL, 0.0f, 1.0f, 0.0f);
            D3drm_SetFramePosition(col->frame, NULL, 0.0f, 1.1f, 0.0f);
        }
        return 0U;
    }

    while (g_dungeon_state.minimap_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_dungeon_state.minimap_frame);
        g_dungeon_state.minimap_frame = NULL;
    }

    col->hit_state = 0U;
    prev_x = col->last_x;
    prev_z = col->last_z;

    if (col->is_player != 0) {
        u32 door_hit = DungeonMap_CheckDoorTileTrigger(
            col->frame, col->world_frame, idx, (u32)col->collision_radius, 1, 1, 1, 1);
        if (door_hit != 0U) {
            spawn_pos[0] = prev_x;
            spawn_pos[1] = 0.1f;
            spawn_pos[2] = prev_z;
            col->hit_state = 1U;
            return door_hit;
        }
    }

    if (DungeonMap_CheckFrameCollision(
            col->frame, col->world_frame, idx, col->collision_radius, col->is_player) == 0U) {
        col->last_x = pos.x;
        col->last_z = pos.z;
    } else {
        f32 cand_x = pos.x;
        f32 cand_z = pos.z;

        col->hit_state = 1U;
        D3drm_SetFramePosition(col->frame, NULL, cand_x, 0.1f, col->last_z);
        if (DungeonMap_CheckFrameCollision(
                col->frame, col->world_frame, idx, col->collision_radius, col->is_player) == 0U) {
            col->last_x = cand_x;
        }
        D3drm_SetFramePosition(col->frame, NULL, col->last_x, 0.1f, cand_z);
        if (DungeonMap_CheckFrameCollision(
                col->frame, col->world_frame, idx, col->collision_radius, col->is_player) == 0U) {
            col->last_z = cand_z;
        }
        D3drm_SetFramePosition(col->frame, NULL, pos.x, 0.1f, pos.z);
    }

    DungeonMap_CheckDynamicColliders(col, &tmp_pos);

    if (idx->subzone_id != 10) {
        s32 gx = (s32)col->last_x / idx->tile_size + idx->entry_x;
        s32 gz = (s32)col->last_z / idx->tile_size + idx->entry_z;
        s32 room_idx = DungeonLoad_FindRoomAtCell(idx, gx, gz);

        if (room_idx >= 0) {
            const MidgardDungeonRoom *rm = &idx->rooms[room_idx];
            s32 cx;
            s32 cz;

            col->frame->lpVtbl->GetPosition(col->frame, col->world_frame, &pos);
            for (cx = 0; cx < 5; cx++) {
                for (cz = 0; cz < 5; cz++) {
                    if (rm->prop_ids[cx][cz] != 0 &&
                        rm->x + cx <= gx + 1 && gx - 1 <= rm->x + cx &&
                        rm->z + cz <= gz + 1 && gz - 1 <= rm->z + cz &&
                        DungeonStage_TestPointInPropBounds(
                            rm, cx, cz, (f32)col->collision_radius, col->last_x, col->last_z) != 0U) {
                        col->hit_state = 3U;
                        if (DungeonStage_TestPointInPropBounds(
                                rm, cx, cz, (f32)col->collision_radius, pos.x, col->last_z) != 0U) {
                            col->last_x = prev_x;
                        }
                        if (DungeonStage_TestPointInPropBounds(
                                rm, cx, cz, (f32)col->collision_radius, col->last_x, pos.z) != 0U) {
                            col->last_z = prev_z;
                        }
                    }
                }
            }
        }
    }

    spawn_pos[0] = col->last_x;
    spawn_pos[1] = 0.1f;
    spawn_pos[2] = col->last_z;
    D3drm_SetFramePosition(col->frame, NULL, pos.x, 0.1f, pos.z);
    col->last_x = (pos.x == col->last_x) ? pos.x : prev_x;
    col->last_z = (pos.z == col->last_z) ? pos.z : prev_z;

    if (col->is_player == 0) {
        return 0U;
    }

    {
        s32 player_gx;
        s32 player_gz;
        s32 cur_sector;
        u32 exit_hit;

        col->frame->lpVtbl->GetPosition(col->frame, NULL, &pos);
        player_gx = (s32)pos.x / idx->tile_size + idx->entry_x;
        player_gz = (s32)pos.z / idx->tile_size + idx->entry_z;

        if (g_room_sector_meshes[0] == NULL) {
            DungeonProps_LoadFloorMonstersAndLoot();
            D3drm_GetFramePosition(col->frame, col->world_frame, &tmp_pos);
            spawn_pos[0] = tmp_pos.x + (f32)(idx->tile_size / 2);
            spawn_pos[2] = tmp_pos.z + (f32)(idx->tile_size / 2);
            col->last_x = spawn_pos[0];
            col->last_z = spawn_pos[2];
            g_app_state.camera_follow_active = 0;
            Ui_DrawShadowedGdiText(
                0U, g_loading_label,
                ((g_total_mob_clones + 1) * 100) / (idx->room_count + g_total_mob_clones),
                "Now Loading...");
            for (i = 0; i < idx->room_count; i++) {
                char sector_x[64];
                const char *mesh_path;

                wsprintfA(sector_x, "%02d%02d.x", idx->subzone_id, i);
                mesh_path = Vfs_FormatAssetPath(
                    MIDGARD_ASSET_STAGE_SUBDIR, idx->zone_id, sector_x);
                D3drm_LoadMeshBuilderFile(&g_room_sector_meshes[i], mesh_path, Math_AppendBasename);
                g_room_sector_meshes[i]->lpVtbl->SetColorSource(g_room_sector_meshes[i], 0U);
                g_room_sector_meshes[i]->lpVtbl->SetPerspective(g_room_sector_meshes[i], 1);
                Ui_DrawShadowedGdiText(
                    0U, g_loading_label,
                    ((i + 1 + g_total_mob_clones) * 100) / (idx->room_count + g_total_mob_clones),
                    "Now Loading...");
            }
            g_app_state.camera_follow_active = 1;
        }

        cur_sector = DungeonLoad_FindRoomAtCell(idx, player_gx, player_gz);
        if (cur_sector != -1 && g_active_sector_index != cur_sector) {
            s32 n;

            if (g_room_light_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&g_room_light_frame);
                if (g_room_light_frame != NULL && g_room_light_frame->lpVtbl->Release(g_room_light_frame) == 0U) {
                    g_room_light_frame = NULL;
                }
            }
            g_room_light_frame = NULL;

            DungeonMap_DetachSectorVisuals(col->world_frame, idx, g_active_sector_index);
            D3drm_CreateFrame(&g_room_light_frame, NULL);
            g_active_sector_index = DungeonLoad_FindRoomAtCell(idx, player_gx, player_gz);
            DungeonProps_UpdateActiveRoomMonsters(g_active_sector_index);
            if (g_active_sector_index != -1) {
                idx->rooms[g_active_sector_index].visited_flag = 1;
                DungeonMap_AttachSectorAndLights(col->world_frame, idx, g_active_sector_index);
                for (n = 0; n < 4; n++) {
                    DungeonMap_AttachSectorAndLights(
                        col->world_frame, idx, idx->rooms[g_active_sector_index].neighbor_rooms[n]);
                }
            }
        }

        exit_hit = DungeonMap_CheckDoorTileTrigger(
            col->frame, col->world_frame, idx, (u32)col->collision_radius, 1, 1, 1, 1);
        if (exit_hit != 0U) {
            spawn_pos[0] = prev_x;
            spawn_pos[1] = 0.1f;
            spawn_pos[2] = prev_z;
            return exit_hit;
        }
    }

    return 0U;
}

void Math_AppendBasename(const char *path, void *context_arg, M_IDirect3DRMTexture **out_tex)
{
    size_t len = strlen(path);
    const char *scan = path + len;

    (void)context_arg;
    while (scan > path && *scan != '\\' && *scan != ':') {
        scan = CharPrevA(path, scan);
    }
    if (scan > path) {
        scan++;
    }
    D3drm_LoadCachedTexture(out_tex, Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, scan));
}

u32 Math_CheckBoxIntersection(
    void *collider_a, void *collider_b, MidgardVec3f *out_pos_a, MidgardVec3f *out_pos_b)
{
    MidgardDynamicCollider *ca = collider_a;
    MidgardDynamicCollider *cb = collider_b;
    MidgardVec3f vel_a;
    MidgardVec3f vel_b;
    MidgardVec3f vel_sum;
    MidgardVec3f pos_a;
    MidgardVec3f pos_b;
    f32 dx;
    f32 dz;
    f32 dist;

    D3drm_GetFrameVelocity(ca->frame, NULL, &vel_a, 0);
    D3drm_GetFrameVelocity(cb->frame, NULL, &vel_b, 0);
    D3DRMVectorAdd(&vel_sum, &vel_b, &vel_a);
    D3drm_GetFramePosition(ca->frame, NULL, &pos_a);
    D3drm_GetFramePosition(ca->frame, NULL, out_pos_a);
    D3drm_GetFramePosition(cb->frame, NULL, &pos_b);
    D3drm_GetFramePosition(cb->frame, NULL, out_pos_b);

    dx = pos_a.x - pos_b.x;
    dz = pos_a.z - pos_b.z;
    dist = (f32)sqrt((f64)(dx * dx + dz * dz));
    if (dist < (f32)(ca->collision_radius + cb->collision_radius)) {
        out_pos_a->x = ca->last_x;
        out_pos_a->z = ca->last_z;
        return 1U;
    }
    return 0U;
}

void DungeonMap_SyncActiveSectorVisibility(void *collider)
{
    MidgardDynamicCollider *col = collider;
    const MidgardDungeonIdxState *idx = col->idx;
    s32 i;

    DungeonMap_DetachSectorVisuals(col->world_frame, idx, g_active_sector_index);
    for (i = 0; i < idx->room_count; i++) {
        if (g_room_sector_meshes[i] != NULL) {
            g_room_sector_meshes[i]->lpVtbl->Release(g_room_sector_meshes[i]);
            g_room_sector_meshes[i] = NULL;
        }
    }
    if (g_room_light_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_room_light_frame);
        if (g_room_light_frame != NULL && g_room_light_frame->lpVtbl->Release(g_room_light_frame) == 0U) {
            g_room_light_frame = NULL;
        }
    }
    g_room_light_frame = NULL;
    g_active_sector_index = -1;
}

s32 Math_PointInQuad2D(
    f32 px, f32 pz,
    f32 x0, f32 z0, f32 x1, f32 z1,
    f32 x2, f32 z2, f32 x3, f32 z3)
{
    if ((pz - z0) * (x3 - x0) - (px - x0) * (z3 - z0) >= 0.0f) {
        return 0;
    }
    if ((pz - z3) * (x2 - x3) - (px - x3) * (z2 - z3) >= 0.0f) {
        return 0;
    }
    if ((pz - z2) * (x1 - x2) - (px - x2) * (z1 - z2) >= 0.0f) {
        return 0;
    }
    if ((pz - z1) * (x0 - x1) - (px - x1) * (z0 - z1) >= 0.0f) {
        return 0;
    }
    return 1;
}
