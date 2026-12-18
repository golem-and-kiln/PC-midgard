/* Procedural dungeon room/corridor grid layout builder, wall cube meshes and ground item drops. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "dungeon/dungeon_mesh.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "actors/npc_dialogue.h"

s32 DungeonMesh_CellIndex(const MidgardDungeonIdxState *idx, s32 gx, s32 gz)
{
    return gx * idx->grid_height - 1 + gz;
}

u32 DungeonMesh_CanExpandRoomSide(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, u32 dir)
{
    s32 i;
    s32 cell;

    switch (dir) {
    case 0U:
        if (idx->grid_height <= rz + 2 + rh) {
            return 0U;
        }
        for (i = rx; i < rx + rw; i++) {
            cell = DungeonMesh_CellIndex(idx, i, rz + 2 + rh);
            if (idx->map_cells[cell] != 0x7FU) {
                return 0U;
            }
        }
        break;
    case 1U:
        if (idx->grid_width <= rx + 2 + rw) {
            return 0U;
        }
        for (i = rz; i < rz + rh; i++) {
            cell = DungeonMesh_CellIndex(idx, rx + 2 + rw, i);
            if (idx->map_cells[cell] != 0x7FU) {
                return 0U;
            }
        }
        break;
    case 2U:
        if (rz - 2 < 1) {
            return 0U;
        }
        for (i = rx; i < rx + rw; i++) {
            cell = DungeonMesh_CellIndex(idx, i, rz - 2);
            if (idx->map_cells[cell] != 0x7FU) {
                return 0U;
            }
        }
        break;
    case 3U:
        if (rx - 2 < 1) {
            return 0U;
        }
        for (i = rz; i < rz + rh; i++) {
            cell = DungeonMesh_CellIndex(idx, rx - 2, i);
            if (idx->map_cells[cell] != 0x7FU) {
                return 0U;
            }
        }
        break;
    default:
        break;
    }
    return 1U;
}

s32 DungeonMesh_MeasureSideExpansion(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, u32 dir)
{
    s32 steps = 0;

    switch (dir) {
    case 0U:
    {
        s32 cur_h = rh;
        while (DungeonMesh_CanExpandRoomSide(idx, rx, rz, rw, cur_h, dir) != 0U) {
            cur_h++;
            steps++;
        }
        break;
    }
    case 1U:
    {
        s32 cur_w = rw;
        while (DungeonMesh_CanExpandRoomSide(idx, rx, rz, cur_w, rh, dir) != 0U) {
            cur_w++;
            steps++;
        }
        break;
    }
    case 2U:
    {
        s32 cur_z = rz;
        while (DungeonMesh_CanExpandRoomSide(idx, rx, cur_z, rw, rh, dir) != 0U) {
            cur_z--;
            steps++;
        }
        break;
    }
    case 3U:
    {
        s32 cur_x = rx;
        while (DungeonMesh_CanExpandRoomSide(idx, cur_x, rz, rw, rh, dir) != 0U) {
            cur_x--;
            steps++;
        }
        break;
    }
    default:
        break;
    }
    return steps;
}

u32 DungeonMesh_RotateDirection(u32 dir, s32 delta)
{
    s32 res = (s32)dir + delta;

    if (res < 0) {
        res += 4;
    }
    if (res > 3) {
        res -= 4;
    }
    return (u32)res;
}

u32 DungeonMesh_CarveRoomCells(
    MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh, s32 narrow_flag)
{
    s32 x;
    s32 z;
    s32 wall_extra_top = 1;
    s32 wall_extra_bot = 1;
    s32 cell;

    (void)narrow_flag;
    rw--;
    rh--;
    if (rx + rw >= idx->grid_width + 2 || rz + rh >= idx->grid_height + 2) {
        return 0U;
    }

    for (z = rz; z <= rz + rh; z++) {
        for (x = rx; x <= rx + rw; x++) {
            cell = DungeonMesh_CellIndex(idx, x, z);
            if (idx->map_cells[cell] != 0x7FU) {
                return 0U;
            }
        }
    }

    for (z = rz; z <= rz + rh; z++) {
        for (x = rx; x <= rx + rw; x++) {
            cell = DungeonMesh_CellIndex(idx, x, z);
            if (idx->map_cells[cell] == 0x7FU) {
                idx->map_cells[cell] = 0U;
            }
        }
    }

    if (rx == 0) {
        rx = 1;
    }
    if (rz == 0) {
        rz = 1;
    }

    for (x = rx - 1; x <= rx + 1 + rw; x++) {
        cell = DungeonMesh_CellIndex(idx, x, rz - 1);
        if (idx->map_cells[cell] == 0x7FU) {
            idx->map_cells[cell] = 'd';
            cell = DungeonMesh_CellIndex(idx, x, rz - 2);
            if (idx->map_cells[cell] != 'd' && x != rx - 1 && x != rx + 1 + rw) {
                wall_extra_top++;
            }
        }
        cell = DungeonMesh_CellIndex(idx, x, rz + 1 + rh);
        if (idx->map_cells[cell] == 0x7FU) {
            idx->map_cells[cell] = 'd';
            cell = DungeonMesh_CellIndex(idx, x, rz + 2 + rh);
            if (idx->map_cells[cell] != 'd' && x != rx - 1 && x != rx + 1 + rw) {
                wall_extra_bot++;
            }
        }
    }

    if (wall_extra_top == 0) {
        for (x = rx - 1; x <= rx + 1 + rw; x++) {
            if (x != rx - 1 && x != rx + 1 + rw) {
                idx->map_cells[DungeonMesh_CellIndex(idx, x, rz - 1)] = 0U;
            }
        }
    }
    if (wall_extra_bot == 0) {
        for (x = rx - 1; x <= rx + 1 + rw; x++) {
            if (x != rx - 1 && x != rx + 1 + rw) {
                idx->map_cells[DungeonMesh_CellIndex(idx, x, rz + 1 + rh)] = 0U;
            }
        }
    }

    wall_extra_top = 1;
    wall_extra_bot = 1;
    for (z = rz - 1; z <= rz + 1 + rh; z++) {
        cell = DungeonMesh_CellIndex(idx, rx - 1, z);
        if (idx->map_cells[cell] == 0x7FU) {
            idx->map_cells[cell] = 'd';
            cell = DungeonMesh_CellIndex(idx, rx - 2, z);
            if (idx->map_cells[cell] != 'd' && z != rz - 1 && z != rz + 1 + rh) {
                wall_extra_top++;
            }
        }
        cell = DungeonMesh_CellIndex(idx, rx + 1 + rw, z);
        if (idx->map_cells[cell] == 0x7FU) {
            idx->map_cells[cell] = 'd';
            cell = DungeonMesh_CellIndex(idx, rx + 2 + rw, z);
            if (idx->map_cells[cell] != 'd' && z != rz - 1 && z != rz + 1 + rh) {
                wall_extra_bot++;
            }
        }
    }

    if (wall_extra_top == 0) {
        for (z = rz - 1; z <= rz + 1 + rh; z++) {
            if (z != rz - 1 && z != rz + 1 + rh) {
                idx->map_cells[DungeonMesh_CellIndex(idx, rx - 1, z)] = 0U;
            }
        }
    }
    if (wall_extra_bot == 0) {
        for (z = rz - 1; z <= rz + 1 + rh; z++) {
            if (z != rz - 1 && z != rz + 1 + rh) {
                idx->map_cells[DungeonMesh_CellIndex(idx, rx + 1 + rw, z)] = 0U;
            }
        }
    }
    return 1U;
}

s32 DungeonMesh_PickExpandDirection(
    const MidgardDungeonIdxState *idx, s32 rx, s32 rz, s32 rw, s32 rh,
    const s32 blocked[4])
{
    for (;;) {
        s32 available = 0;
        s32 d;

        for (d = 0; d < 4; d++) {
            if (blocked[d] == 0 &&
                DungeonMesh_CanExpandRoomSide(idx, rx, rz, rw, rh, (u32)d) != 0U) {
                available++;
            }
        }
        if (available == 0) {
            return -1;
        }
        d = Util_NextRandomRange(4);
        if (blocked[d] == 0 &&
            DungeonMesh_CanExpandRoomSide(idx, rx, rz, rw, rh, (u32)d) != 0U) {
            return d;
        }
    }
}

static void DungeonMesh_LoadRoomState(
    const MidgardDungeonIdxState *idx, s32 room_idx,
    s32 *out_type, s32 *out_x, s32 *out_z, s32 *out_w, s32 *out_h)
{
    const MidgardDungeonRoom *rm = &idx->rooms[room_idx];
    *out_type = rm->type_flag;
    *out_x = rm->x;
    *out_z = rm->z;
    *out_w = rm->w;
    *out_h = rm->h;
}

void DungeonMesh_GenerateMazeRooms(MidgardDungeonIdxState *idx, s32 start_x, s32 start_z)
{
    s32 room_type = 0;
    s32 room_count = 0;
    s32 prev_room = -1;
    s32 rw = 0;
    s32 rh = 0;
    s32 rx = 0;
    s32 rz = 0;
    s32 door_x = 0;
    s32 door_z = 0;
    s32 expand_dir = idx->entry_dir;
    s32 need_seed = 1;

    for (;;) {
        if (need_seed != 0) {
            rw = Util_NextRandomRange(4) + 2;
            rh = Util_NextRandomRange(4) + 2;
            rx = start_x;
            rz = start_z;
            expand_dir = idx->entry_dir;
            room_count = 0;
            prev_room = -1;

            switch (expand_dir) {
            case 0:
                rx = start_x - rw / 2;
                break;
            case 1:
                rz = start_z - rh / 2;
                break;
            case 2:
                rx = start_x - rw / 2;
                rz = (start_z - rh) + 1;
                break;
            case 3:
                rz = start_z - rh / 2;
                rx = (start_x - rw) + 1;
                break;
            default:
                break;
            }
            while (rx < 1) {
                rx++;
            }
            while (rz < 1) {
                rz++;
            }
            while (idx->grid_width <= rx + rw) {
                rx--;
            }
            while (idx->grid_height <= rz + rh) {
                rz--;
            }
            need_seed = 0;
        }

        if (rw > 5) {
            rw = 5;
        }
        if (rh > 5) {
            rh = 5;
        }
        if (rw < 1) {
            rw = 1;
        }
        if (rh < 1) {
            rh = 1;
        }
        if (rw == 1 || rh == 1) {
            room_type = 1;
        }

        if (DungeonMesh_CarveRoomCells(idx, rx, rz, rw, rh, room_type) == 0U) {
            if (prev_room == -1) {
                need_seed = 1;
                continue;
            }
            prev_room--;
            DungeonMesh_LoadRoomState(idx, prev_room, &room_type, &rx, &rz, &rw, &rh);
        } else {
            MidgardDungeonRoom *rm = &idx->rooms[room_count];
            u32 opp_dir = DungeonMesh_RotateDirection((u32)expand_dir, 2);
            s32 d;

            if (room_count != 0) {
                s32 cell = DungeonMesh_CellIndex(idx, door_x, door_z);
                idx->map_cells[cell] = (expand_dir == 0 || expand_dir == 2) ? '2' : '3';
            }
            rm->type_flag = room_type;
            rm->x = rx;
            rm->z = rz;
            rm->w = rw;
            rm->h = rh;
            for (d = 0; d < 4; d++) {
                rm->door_flags[d] = 0;
                rm->neighbor_rooms[d] = -1;
            }
            rm->door_flags[opp_dir] = 1;
            rm->neighbor_rooms[opp_dir] = prev_room;
            if (prev_room != -1) {
                idx->rooms[prev_room].neighbor_rooms[expand_dir] = room_count;
                idx->rooms[prev_room].door_flags[expand_dir] = 1;
            }
            prev_room = room_count;
            room_count++;
        }

        for (;;) {
            s32 max_fit;

            for (;;) {
                const MidgardDungeonRoom *cur = &idx->rooms[prev_room];
                expand_dir = DungeonMesh_PickExpandDirection(
                    idx, cur->x, cur->z, cur->w, cur->h, cur->door_flags);
                if (expand_dir != -1 || --prev_room == -1) {
                    break;
                }
                DungeonMesh_LoadRoomState(idx, prev_room, &room_type, &rx, &rz, &rw, &rh);
            }

            if (prev_room == -1 || room_count == 99) {
                idx->room_count = room_count;
                return;
            }

            switch (expand_dir) {
            case 0:
                door_x = rx + Util_NextRandomRange(rw);
                door_z = rz + rh;
                rz = door_z + 1;
                rh = Util_NextRandomRange(4) + 2;
                break;
            case 1:
                door_x = rx + rw;
                door_z = rz + Util_NextRandomRange(rh);
                rx = door_x + 1;
                rw = Util_NextRandomRange(4) + 2;
                break;
            case 2:
                door_x = rx + Util_NextRandomRange(rw);
                door_z = rz - 1;
                rz -= 2;
                rh = Util_NextRandomRange(4) + 2;
                break;
            case 3:
                door_x = rx - 1;
                door_z = rz + Util_NextRandomRange(rh);
                rx -= 2;
                rw = Util_NextRandomRange(4) + 2;
                break;
            default:
                break;
            }

            if (room_type == 1) {
                rw = Util_NextRandomRange(4) + 2;
                rh = Util_NextRandomRange(4) + 2;
                max_fit = DungeonMesh_MeasureSideExpansion(idx, rx, rz, rw, rh, (u32)expand_dir);
                if (max_fit < 6) {
                    if (expand_dir == 0 || expand_dir == 2) {
                        rw = max_fit;
                    } else {
                        rh = max_fit;
                    }
                }
            }

            if (expand_dir == 0 || expand_dir == 2) {
                max_fit = DungeonMesh_MeasureSideExpansion(idx, rx, rz, rw, rh, (u32)expand_dir);
                if (max_fit < 6) {
                    rh = max_fit;
                }
            } else {
                max_fit = DungeonMesh_MeasureSideExpansion(idx, rx, rz, rw, rh, (u32)expand_dir);
                if (max_fit < 6) {
                    rw = max_fit;
                }
            }

            room_type = 0;
            switch (expand_dir) {
            case 0:
                while (rx + rw - 1 < door_x || door_x < rx) {
                    rx += 0; /* re-pick offset relative to room */
                    door_x = rx + Util_NextRandomRange(rw);
                }
                break;
            case 1:
                while (rz + rh - 1 < door_z || door_z < rz) {
                    door_z = rz + Util_NextRandomRange(rh);
                }
                break;
            case 2:
                rz = (rz - rh) + 1;
                while (rx + rw - 1 < door_x || door_x < rx) {
                    door_x = rx + Util_NextRandomRange(rw);
                }
                break;
            case 3:
                rx = (rx - rw) + 1;
                while (rz + rh - 1 < door_z || door_z < rz) {
                    door_z = rz + Util_NextRandomRange(rh);
                }
                break;
            default:
                break;
            }

            if (idx->map_cells[DungeonMesh_CellIndex(idx, door_x, door_z)] == 'd') {
                break;
            }
            idx->rooms[prev_room].door_flags[expand_dir] = 1;
        }
    }
}

u32 DungeonMesh_BuildFloorLayout(MidgardDungeonIdxState *idx)
{
    s32 x;
    s32 z;
    s32 ex;
    s32 ez;
    s32 seed_x;
    s32 seed_z;

    if (idx->grid_width == -1) {
        idx->grid_width = 15;
    }
    if (idx->grid_height == -1) {
        idx->grid_height = 15;
    }
    if (idx->entry_x == -1) {
        idx->entry_x = 12;
    }
    if (idx->entry_z == -1) {
        idx->entry_z = 1;
    }
    if (idx->exit_x == -1) {
        idx->exit_x = 18;
    }
    if (idx->exit_z == -1) {
        idx->exit_z = 18;
    }

    if (idx->zone_id == 11) {
        idx->grid_width = 15;
        idx->grid_height = 15;
        idx->entry_x = 3;
        idx->entry_z = 0;
        idx->entry_dir = 0;
    }

    idx->map_mem_handle = GlobalAlloc(0x42U, (size_t)(idx->grid_width * idx->grid_height * 2));
    idx->map_cells = GlobalLock(idx->map_mem_handle);

    for (x = 0; x < idx->grid_width; x++) {
        for (z = 0; z < idx->grid_height; z++) {
            idx->map_cells[DungeonMesh_CellIndex(idx, x, z)] = 0x7FU;
        }
    }
    for (x = 0; x < idx->grid_width; x++) {
        idx->map_cells[DungeonMesh_CellIndex(idx, x, 0)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, x, idx->grid_height - 1)] = 'd';
    }
    for (z = 0; z < idx->grid_height; z++) {
        idx->map_cells[DungeonMesh_CellIndex(idx, 0, z)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, idx->grid_width - 1, z)] = 'd';
    }

    ex = idx->entry_x;
    ez = idx->entry_z;
    switch (idx->entry_dir) {
    case 0:
        idx->entry_z++;
        break;
    case 1:
        idx->entry_x++;
        break;
    case 2:
        idx->entry_z--;
        break;
    case 3:
        idx->entry_x--;
        break;
    default:
        break;
    }

    seed_x = idx->entry_x;
    seed_z = (idx->entry_z == 0) ? 1 : idx->entry_z;

    switch (idx->entry_dir) {
    case 0:
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez - 1)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex - 1, ez)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex + 1, ez)] = 'd';
        break;
    case 1:
        idx->map_cells[DungeonMesh_CellIndex(idx, ex - 1, ez)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez - 1)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez + 1)] = 'd';
        break;
    case 2:
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez + 1)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex - 1, ez)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex + 1, ez)] = 'd';
        break;
    case 3:
        idx->map_cells[DungeonMesh_CellIndex(idx, ex + 1, ez)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez - 1)] = 'd';
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez + 1)] = 'd';
        break;
    default:
        break;
    }

    if (idx->zone_id != 11) {
        u32 ent_dir = (u32)idx->entry_dir;
        idx->map_cells[DungeonMesh_CellIndex(idx, ex, ez)] = (u8)(ent_dir + 'A');
    }

    if (idx->zone_id == 11) {
        s32 d;
        u32 exit_dir = DungeonMesh_RotateDirection(0U, 2);

        idx->room_count = 2;
        DungeonMesh_CarveRoomCells(idx, 1, 1, 5, 5, 0);
        idx->rooms[0].type_flag = 0;
        idx->rooms[0].x = 1;
        idx->rooms[0].z = 1;
        idx->rooms[0].w = 5;
        idx->rooms[0].h = 5;
        idx->map_cells[DungeonMesh_CellIndex(idx, 3, 6)] = '2';
        for (d = 0; d < 4; d++) {
            idx->rooms[0].door_flags[d] = -1;
        }
        idx->rooms[0].door_flags[0] = 1;

        DungeonMesh_CarveRoomCells(idx, 3, 7, 1, 5, 0);
        idx->rooms[1].type_flag = 0;
        idx->rooms[1].x = 3;
        idx->rooms[1].z = 6;
        idx->rooms[1].w = 1;
        idx->rooms[1].h = 5;
        for (d = 0; d < 4; d++) {
            idx->rooms[1].door_flags[d] = -1;
        }
        idx->rooms[1].door_flags[2] = 0;

        ex = idx->rooms[1].z + idx->rooms[1].h;
        idx->map_cells[DungeonMesh_CellIndex(idx, 3, ex)] = (u8)(exit_dir + '<');
        idx->exit_x = 3;
        idx->exit_z = ex;
        idx->special_room_idx = -1;
    } else {
        s32 goal_dir;
        s32 gx = 0;
        s32 gz = 0;

        if ((idx->layout_mode & 0xFF) == 2) {
            DungeonMesh_GenerateMazeRooms(idx, seed_x, seed_z);
        }

        for (;;) {
            s32 pick = Util_NextRandomRange(idx->room_count);
            const MidgardDungeonRoom *rm;
            s32 valid = 0;

            idx->special_room_idx = pick;
            rm = &idx->rooms[pick];
            goal_dir = Util_NextRandomRange(4);

            switch (goal_dir) {
            case 0:
                gx = rm->x + Util_NextRandomRange(rm->w);
                gz = rm->z + rm->h;
                if ((idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz - 1)] == 'd' || gz - 1 < 1) &&
                    (idx->map_cells[DungeonMesh_CellIndex(idx, gx - 1, gz)] == 'd' ||
                     idx->map_cells[DungeonMesh_CellIndex(idx, gx + 1, gz)] == 'd') &&
                    idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz + 1)] == 0U) {
                    valid = 1;
                }
                break;
            case 1:
                gx = rm->x + rm->w;
                gz = rm->z + Util_NextRandomRange(rm->h);
                if ((idx->map_cells[DungeonMesh_CellIndex(idx, gx + 1, gz)] == 'd' || gx + 1 >= idx->grid_width) &&
                    (idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz - 1)] == 'd' ||
                     idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz + 1)] == 'd') &&
                    idx->map_cells[DungeonMesh_CellIndex(idx, gx - 1, gz)] == 0U) {
                    valid = 1;
                }
                break;
            case 2:
                gx = rm->x + Util_NextRandomRange(rm->w);
                gz = rm->z - 1;
                if ((idx->map_cells[DungeonMesh_CellIndex(idx, gx, rm->z)] == 'd' || idx->grid_height <= rm->z) &&
                    (idx->map_cells[DungeonMesh_CellIndex(idx, gx - 1, gz)] == 'd' ||
                     idx->map_cells[DungeonMesh_CellIndex(idx, gx + 1, gz)] == 'd') &&
                    idx->map_cells[DungeonMesh_CellIndex(idx, gx, rm->z - 2)] == 0U) {
                    valid = 1;
                }
                break;
            case 3:
                gx = rm->x - 1;
                gz = rm->z + Util_NextRandomRange(rm->h);
                if ((rm->x - 2 < 1 || idx->map_cells[DungeonMesh_CellIndex(idx, rm->x - 2, gz)] == 'd') &&
                    (idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz - 1)] == 'd' ||
                     idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz + 1)] == 'd') &&
                    idx->map_cells[DungeonMesh_CellIndex(idx, rm->x, gz)] == 0U) {
                    valid = 1;
                }
                break;
            default:
                break;
            }

            if (idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)] == 'd' && valid != 0) {
                break;
            }
        }

        {
            u32 exit_dir = DungeonMesh_RotateDirection((u32)goal_dir, 2);
            idx->map_cells[DungeonMesh_CellIndex(idx, gx, gz)] = (u8)(exit_dir + '<');
            idx->exit_x = gx;
            idx->exit_z = gz;
        }
    }
    return 1U;
}

void DungeonMesh_FreeLayoutCells(MidgardDungeonIdxState *idx)
{
    if (idx->map_cells != NULL) {
        GlobalUnlock(idx->map_mem_handle);
        GlobalFree(idx->map_mem_handle);
        idx->map_mem_handle = NULL;
        idx->map_cells = NULL;
    }
}

u32 DungeonMesh_BuildWallBlock(
    M_IDirect3DRMMeshBuilder *mb, const MidgardDungeonIdxState *idx,
    u32 neighbor_mask, s32 wx, s32 wy, s32 wz)
{
    f32 s = (f32)idx->tile_size;
    f32 fx = (f32)wx;
    f32 fy = (f32)wy;
    f32 fz = (f32)wz;
    MidgardVec3f verts[8];
    s32 v_idx[8][1];
    s32 n_idx[6];
    s32 f;
    s32 v;

    verts[0].x = fx + s; verts[0].y = fy + s; verts[0].z = fz;
    verts[1].x = fx + s; verts[1].y = fy + s; verts[1].z = fz + s;
    verts[2].x = fx;     verts[2].y = fy + s; verts[2].z = fz + s;
    verts[3].x = fx;     verts[3].y = fy + s; verts[3].z = fz;
    verts[4].x = fx + s; verts[4].y = fy;     verts[4].z = fz;
    verts[5].x = fx + s; verts[5].y = fy;     verts[5].z = fz + s;
    verts[6].x = fx;     verts[6].y = fy;     verts[6].z = fz + s;
    verts[7].x = fx;     verts[7].y = fy;     verts[7].z = fz;

    for (f = 0; f < 8; f++) {
        v_idx[f][0] = mb->lpVtbl->AddVertex(mb, verts[f].x, verts[f].y, verts[f].z);
    }

    for (f = 0; f < 6; f++) {
        const MidgardVec3f *p0 = &verts[g_cube_face_indices[f][0]];
        const MidgardVec3f *p1 = &verts[g_cube_face_indices[f][1]];
        const MidgardVec3f *p2 = &verts[g_cube_face_indices[f][2]];
        f32 ax = p1->x - p0->x;
        f32 ay = p1->y - p0->y;
        f32 az = p1->z - p0->z;
        f32 bx = p2->x - p1->x;
        f32 by = p2->y - p1->y;
        f32 bz = p2->z - p1->z;
        f32 nx = ay * bz - az * by;
        f32 ny = az * bx - ax * bz;
        f32 nz = ax * by - ay * bx;
        f32 len = (f32)sqrt((double)(nx * nx + ny * ny + nz * nz));

        if (len == 0.0f) {
            nx = 1.0f;
            ny = 0.0f;
            nz = 0.0f;
        } else {
            nx /= len;
            ny /= len;
            nz /= len;
        }
        n_idx[f] = mb->lpVtbl->AddNormal(mb, nx, ny, nz);
    }

    for (f = 1; f < 5; f++) {
        M_IDirect3DRMFace *face = NULL;
        s32 hidden = ((neighbor_mask & 4U) != 0U && f == 1) ||
                     ((neighbor_mask & 2U) != 0U && f == 2) ||
                     ((neighbor_mask & 1U) != 0U && f == 3) ||
                     ((neighbor_mask & 8U) != 0U && f == 4);

        if (hidden != 0) {
            continue;
        }

        mb->lpVtbl->CreateFace(mb, &face);
        if (face == NULL) {
            continue;
        }
        face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
        face->lpVtbl->SetTexture(face, g_current_build_texture);
        mb->lpVtbl->AddFace(mb, face);
        for (v = 0; v < 4; v++) {
            face->lpVtbl->AddVertexAndNormalIndexed(
                face, (u32)v_idx[g_cube_face_indices[f][v]][0], (u32)n_idx[f]);
            face->lpVtbl->SetTextureTopology(face, 0, 0);
            face->lpVtbl->SetTextureCoordinates(
                face, (u32)v, g_cube_wall_uvs[f][v][0], g_cube_wall_uvs[f][v][1]);
        }
        if (face->lpVtbl->Release(face) == 0U) {
            face = NULL;
        }
    }
    return 0U;
}

void DungeonMesh_SpawnGroundDrop(
    M_IDirect3DRMFrame *parent_frame, const MidgardVec3f *pos, const MidgardItemSlot *item)
{
    s32 slot;
    MidgardGroundDrop *drop;
    const char *mesh_path;
    M_HRESULT hr;

    for (slot = 0; slot < MIDGARD_MAX_GROUND_DROPS; slot++) {
        if (g_ground_drops[slot].active == 0) {
            break;
        }
    }
    if (slot >= MIDGARD_MAX_GROUND_DROPS) {
        return;
    }

    drop = &g_ground_drops[slot];
    drop->active = 1;
    drop->pos = *pos;
    memcpy(&drop->item, item, sizeof(MidgardItemSlot));
    drop->frame = NULL;

    if ((item->flags >> 16) == MIDGARD_ITEM_CATEGORY_GOLD) {
        s32 fl = g_dungeon_state.current_floor;
        const char *coin_mesh;
        drop->item.price = fl * fl + Util_NextRandomRange(fl * 10 + 1);
        if (drop->item.price < 100) {
            coin_mesh = "coin000";
        } else if (drop->item.price < 1000) {
            coin_mesh = "coin001";
        } else {
            coin_mesh = "coin002";
        }
        mesh_path = Vfs_FormatAssetPath(
            MIDGARD_ASSET_ITEM_MESH, coin_mesh, DungeonMesh_DropTextureCallback, NULL);
    } else {
        mesh_path = Vfs_FormatAssetPath(
            MIDGARD_ASSET_ITEM_MESH, item->ground_mesh, DungeonMesh_DropTextureCallback, NULL);
    }

    hr = D3drm_LoadFrameHierarchy(&drop->frame, mesh_path, DungeonMesh_DropTextureCallback, NULL);
    if (hr == 0 && drop->frame != NULL) {
        D3drm_SetFramePosition(drop->frame, parent_frame, pos->x, pos->y, pos->z);
        D3drm_SetFrameRotation(
            drop->frame, drop->frame,
            0.0f, 1.0f, 0.0f,
            ((f32)Util_NextRandomRange(360) * 3.1415927f) / 180.0f);
        Npc_LoadPortraitSurface(NULL, drop->frame, 6);
    }
}

void DungeonMesh_DropTextureCallback(
    const char *tex_name, void *ctx_arg, M_IDirect3DRMTexture **out_tex)
{
    size_t len = strlen(tex_name);
    const char *scan = tex_name + len;

    (void)ctx_arg;
    while (tex_name < scan && *scan != '\\' && *scan != ':') {
        scan = CharPrevA(tex_name, scan);
    }
    if (tex_name < scan) {
        scan++;
    }
    D3drm_LoadCachedTexture(out_tex, Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, scan));
}

s32 DungeonMesh_FindNearestGroundDrop(MidgardItemSlot *out_item, MidgardVec3f *out_pos)
{
    MidgardVec3f player_pos;
    s32 best_idx = -1;
    f32 best_dist = -1.0f;
    s32 i;

    D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
    for (i = 0; i < MIDGARD_MAX_GROUND_DROPS; i++) {
        if (g_ground_drops[i].active != 0) {
            f32 dx = player_pos.x - g_ground_drops[i].pos.x;
            f32 dz = player_pos.z - g_ground_drops[i].pos.z;
            f32 dist = (f32)sqrt((double)(dx * dx + dz * dz));

            if (dist < best_dist || best_dist == -1.0f) {
                best_dist = dist;
                D3drm_GetFramePosition(g_ground_drops[i].frame, NULL, out_pos);
                memcpy(out_item, &g_ground_drops[i].item, sizeof(MidgardItemSlot));
                best_idx = i;
            }
        }
    }
    return best_idx;
}

void DungeonMesh_RemoveGroundDrop(s32 drop_index)
{
    g_ground_drops[drop_index].active = 0;
    if (g_ground_drops[drop_index].frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_ground_drops[drop_index].frame);
    }
}
