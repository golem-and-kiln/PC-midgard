/* Dungeon automap vertex projection, D3D2 primitive submission, particle billboards and trail ribbons. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "actors/actor_ai.h"
#include "actors/spell_effects.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_loader.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_device.h"
#include "combat/status_table.h"
#include "vfs/pak_loader.h"

#define ACTOR_AI_PI_RAD             3.1415927f
#define ACTOR_AI_INV_SQRT2          0.70710677f
#define ACTOR_AI_BURST_LIGHT_ATT_A  0.05f
#define ACTOR_AI_BURST_LIGHT_ATT_B  0.00002f
#define ACTOR_AI_MAX_TRAIL_SAMPLES  40

static const u32 k_trail_ribbon_colors[2][2] = {
    { 0x400000FFU, 0xFF80C0FFU },
    { 0x40FF0000U, 0xFFFF8000U }
};

static const MidgardBurstPreset k_burst_presets[7] = {
    { 0, 0x00FFFF80U, 0xFFFFFF80U, 0x00FF0000U,  8,  0.0f, 0.3f, 0 },
    { 0, 0x00FFFFFFU, 0xFFFFFFFFU, 0x000080FFU, 12,  0.0f, 0.3f, 0 },
    { 0, 0x00FFFF80U, 0xFFFFFF80U, 0x00FF0000U, 40, 20.0f, 0.8f, 1 },
    { 0, 0x00FFFFFFU, 0xFFFFFFFFU, 0x00FFFF00U, 12,  0.0f, 0.2f, 0 },
    { 0, 0x00FFFF80U, 0xFFFF0000U, 0x60800000U,  8,  0.0f, 0.2f, 0 },
    { 1, 0x00FFFFFFU, 0xFFFFFFFFU, 0x000080FFU, 40,  0.0f, 0.8f, 0 },
    { 0, 0x00FFFF80U, 0xFFFFFFFFU, 0x000080FFU, 40, 20.0f, 0.8f, 1 }
};

static const char * const k_automap_floor_formats[12] = {
    "Village",
    "B%d", "B%d", "B%d", "B%d", "B%d",
    "B%d", "B%d", "B%d", "B%d", "B%d", "B%d"
};

static void ActorAi_SetQuadVertex(
    M_SCREEN_QUAD_VERTEX *v, f32 x, f32 y, f32 z, u32 color)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->rhw = 1.0f;
    v->color = color;
    v->specular = 0U;
    v->u = 0.0f;
    v->v = 0.0f;
}

static void ActorAi_EmitAutomapTileEdge(
    s32 x0, s32 y0, s32 x1, s32 y1, u32 r, u32 g, u32 b)
{
    M_SCREEN_QUAD_VERTEX *verts = g_automap_verts_ptr;
    ActorAi_ProjectAutomapQuad(&verts[g_automap_vertex_count], x0, y0, x1, y1, r, g, b);
    g_automap_vertex_count += 6;
}

void Actor_LoadVillageState(void)
{
    M_SCREEN_QUAD_VERTEX marker_verts[3];
    s32 floor_num;
    s32 min_floor;
    s32 quarter_w;
    s32 cx;
    s32 cy;
    s32 half_tile;
    u32 pulse_col;
    char label_buf[256];

    if ((g_dungeon_state.current_area == 0 && g_dungeon_state.current_subzone == 0) ||
        g_dungeon_state.current_subzone == 99 ||
        g_hud_state.show_minimap == 0) {
        return;
    }

    floor_num = Dungeon_GetStageFloorIndex(g_dungeon_idx.zone_id, g_dungeon_idx.subzone_id);
    min_floor = Dungeon_GetStageFloorIndex(3, 1);
    if (floor_num >= min_floor) {
        floor_num = (floor_num - min_floor) + 1;
    }

    quarter_w = g_render_ctx.screen_width / 4;
    g_automap_tile_px = (quarter_w / g_dungeon_idx.grid_width) * 2;
    g_automap_rect.left = quarter_w * 3;

    if (g_automap_draw_flag != 0) {
        s32 raw_idx = Dungeon_GetStageFloorIndex(g_dungeon_idx.zone_id, g_dungeon_idx.subzone_id);
        const char *fmt = (raw_idx >= 0 && raw_idx < 12) ? k_automap_floor_formats[raw_idx] : "B%d";

        wsprintfA(label_buf, fmt, floor_num);
        Status_DrawColoredText(label_buf);
        ActorAi_RebuildAutomapGeometry();
    }

    if (g_automap_vertex_count != 0) {
        g_automap_rect.top = g_automap_tile_px;
        g_automap_rect.right = g_automap_rect.left + quarter_w;
        g_automap_rect.bottom = g_automap_rect.top + quarter_w;
        cx = (g_automap_rect.right + g_automap_rect.left) / 2;
        cy = (g_automap_rect.bottom + g_automap_rect.top) / 2;
        half_tile = g_automap_tile_px / 2;
        pulse_col = ((u32)g_automap_pulse_alpha << 24) | 0x00FF8000U;

        ActorAi_SetQuadVertex(&marker_verts[0], (f32)cx, (f32)(cy - half_tile), 0.0f, pulse_col);
        ActorAi_SetQuadVertex(
            &marker_verts[1], (f32)(cx + half_tile), (f32)(cy + half_tile), 0.0f, pulse_col);
        ActorAi_SetQuadVertex(
            &marker_verts[2], (f32)(cx - half_tile), (f32)(cy + half_tile), 0.0f, pulse_col);

        if (g_automap_draw_flag != 0) {
            M_IDirect3DDevice2 *dev = g_render_ctx.d3d_device;

            dev->lpVtbl->BeginScene(dev);
            Actor_SubmitScreenQuadStrip(
                g_automap_verts_ptr, g_automap_vertex_count, 4,
                (g_d3d_alpha_blend_mode == 1) ? 1 : 0, 0, (s32)(size_t)&g_automap_rect);
            Actor_SubmitScreenQuadStrip(
                marker_verts, 3, 4, 1, 0, (s32)(size_t)&g_automap_rect);
            dev->lpVtbl->EndScene(dev);
        }

        if (g_automap_pulse_alpha == 0xFF) {
            g_automap_pulse_step = -10;
        }
        if (g_automap_pulse_alpha == 0x0F) {
            g_automap_pulse_step = 10;
        }
        g_automap_pulse_alpha += g_automap_pulse_step;
    }
}

void ActorAi_WriteAutomapQuadVerts(
    M_SCREEN_QUAD_VERTEX *verts,
    s32 x0, s32 y0, s32 x1, s32 y1, s32 x2, s32 y2, s32 x3, s32 y3,
    s32 r, s32 g, u32 b, s32 a0, s32 a1, s32 a2, s32 a3)
{
    u32 rgb = ((u32)r << 16) | ((u32)g << 8) | b;

    if (g_d3d_alpha_blend_mode == 0) {
        u32 c0 = ((u32)a0 << 24) | rgb;
        u32 c1 = ((u32)a1 << 24) | rgb;
        u32 c2 = ((u32)a2 << 24) | rgb;
        u32 c3 = ((u32)a3 << 24) | rgb;

        ActorAi_SetQuadVertex(&verts[0], (f32)x0, (f32)y0, 0.0f, c0);
        ActorAi_SetQuadVertex(&verts[1], (f32)x1, (f32)y1, 0.0f, c1);
        ActorAi_SetQuadVertex(&verts[2], (f32)x3, (f32)y3, 0.0f, c3);
        ActorAi_SetQuadVertex(&verts[3], (f32)x0, (f32)y0, 0.0f, c0);
        ActorAi_SetQuadVertex(&verts[4], (f32)x3, (f32)y3, 0.0f, c3);
        ActorAi_SetQuadVertex(&verts[5], (f32)x2, (f32)y2, 0.0f, c2);
    } else if (g_d3d_alpha_blend_mode == 1) {
        f32 cx = (f32)((g_automap_rect.right + g_automap_rect.left) / 2);
        f32 cy = (f32)((g_automap_rect.bottom + g_automap_rect.top) / 2);
        f32 half = (f32)((g_automap_rect.bottom - g_automap_rect.top) / 2);
        f32 max_r = (f32)sqrt((f64)(half * half + half * half));
        f32 dx0 = (f32)x0 - cx;
        f32 dy0 = (f32)y0 - cy;
        f32 dx1 = (f32)x1 - cx;
        f32 dy1 = (f32)y1 - cy;
        f32 dx2 = (f32)x2 - cx;
        f32 dy2 = (f32)y2 - cy;
        f32 dx3 = (f32)x3 - cx;
        f32 dy3 = (f32)y3 - cy;
        u32 c0 = Actor_BlendColorChannels(
            rgb, 0U, (f32)sqrt((f64)(dx0 * dx0 + dy0 * dy0)) / max_r);
        u32 c1 = Actor_BlendColorChannels(
            rgb, 0U, (f32)sqrt((f64)(dx1 * dx1 + dy1 * dy1)) / max_r);
        u32 c2 = Actor_BlendColorChannels(
            rgb, 0U, (f32)sqrt((f64)(dx2 * dx2 + dy2 * dy2)) / max_r);
        u32 c3 = Actor_BlendColorChannels(
            rgb, 0U, (f32)sqrt((f64)(dx3 * dx3 + dy3 * dy3)) / max_r);

        ActorAi_SetQuadVertex(&verts[0], (f32)x0, (f32)y0, 0.0f, c0);
        ActorAi_SetQuadVertex(&verts[1], (f32)x1, (f32)y1, 0.0f, c1);
        ActorAi_SetQuadVertex(&verts[2], (f32)x3, (f32)y3, 0.0f, c3);
        ActorAi_SetQuadVertex(&verts[3], (f32)x0, (f32)y0, 0.0f, c0);
        ActorAi_SetQuadVertex(&verts[4], (f32)x3, (f32)y3, 0.0f, c3);
        ActorAi_SetQuadVertex(&verts[5], (f32)x2, (f32)y2, 0.0f, c2);
    }
}

s32 ActorAi_CalcAutomapAlpha(f32 dx, f32 dy_unused, f32 dz)
{
    s32 alpha = 0xFF - (s32)sqrt((f64)(dx * dx + dz * dz)) * 2;

    (void)dy_unused;
    if (alpha < 0) {
        alpha = 0;
    }
    return alpha;
}

void ActorAi_ProjectAutomapQuad(
    M_SCREEN_QUAD_VERTEX *verts, s32 x0, s32 z0, s32 x1, s32 z1,
    u32 r, u32 g, u32 b)
{
    MidgardVec3f player_pos;
    MidgardVec3f in_pt;
    MidgardVec3f p0;
    MidgardVec3f p1;
    MidgardVec3f p2;
    MidgardVec3f p3;
    s32 min_x = (x0 < x1) ? x0 : x1;
    s32 max_x = (x0 < x1) ? x1 : x0;
    s32 min_z = (z0 < z1) ? z0 : z1;
    s32 max_z = (z0 < z1) ? z1 : z0;
    s32 center_x = (g_automap_rect.right + g_automap_rect.left) / 2;
    s32 center_y = (g_automap_rect.bottom + g_automap_rect.top) / 2;
    s32 a0;
    s32 a1;
    s32 a2;
    s32 a3;

    D3drm_CreateFrame(&g_automap_proj_frame, g_player_actor.root_frame);
    g_automap_proj_frame->lpVtbl->AddRotation(
        g_automap_proj_frame, 1U, 0.0f, 0.0f, 1.0f, ACTOR_AI_PI_RAD);
    g_automap_proj_frame->lpVtbl->AddRotation(
        g_automap_proj_frame, 1U, 0.0f, 1.0f, 0.0f, ACTOR_AI_PI_RAD);

    g_player_actor.root_frame->lpVtbl->GetPosition(g_player_actor.root_frame, NULL, &player_pos);

    in_pt.x = (f32)max_x + player_pos.x - (f32)(g_automap_tile_px / 2);
    in_pt.y = 0.0f;
    in_pt.z = (f32)min_z + player_pos.z - (f32)(g_automap_tile_px / 2);
    g_automap_proj_frame->lpVtbl->InverseTransform(g_automap_proj_frame, &p0, &in_pt);
    a0 = ActorAi_CalcAutomapAlpha(p0.x, p0.y, p0.z);

    in_pt.x = (f32)min_x + player_pos.x - (f32)(g_automap_tile_px / 2);
    in_pt.y = 0.0f;
    in_pt.z = (f32)min_z + player_pos.z - (f32)(g_automap_tile_px / 2);
    g_automap_proj_frame->lpVtbl->InverseTransform(g_automap_proj_frame, &p1, &in_pt);
    a1 = ActorAi_CalcAutomapAlpha(p1.x, p1.y, p1.z);

    in_pt.x = (f32)max_x + player_pos.x - (f32)(g_automap_tile_px / 2);
    in_pt.y = 0.0f;
    in_pt.z = (f32)max_z + player_pos.z - (f32)(g_automap_tile_px / 2);
    g_automap_proj_frame->lpVtbl->InverseTransform(g_automap_proj_frame, &p2, &in_pt);
    a2 = ActorAi_CalcAutomapAlpha(p2.x, p2.y, p2.z);

    in_pt.x = (f32)min_x + player_pos.x - (f32)(g_automap_tile_px / 2);
    in_pt.y = 0.0f;
    in_pt.z = (f32)max_z + player_pos.z - (f32)(g_automap_tile_px / 2);
    g_automap_proj_frame->lpVtbl->InverseTransform(g_automap_proj_frame, &p3, &in_pt);
    a3 = ActorAi_CalcAutomapAlpha(p3.x, p3.y, p3.z);

    ActorAi_WriteAutomapQuadVerts(
        verts,
        (s32)p0.x + center_x, (s32)p0.z + center_y,
        (s32)p1.x + center_x, (s32)p1.z + center_y,
        (s32)p2.x + center_x, (s32)p2.z + center_y,
        (s32)p3.x + center_x, (s32)p3.z + center_y,
        (s32)r, (s32)g, b, a0, a1, a2, a3);

    D3drm_DetachAndReleaseFrame(&g_automap_proj_frame);
}

void ActorAi_RebuildAutomapGeometry(void)
{
    s32 quarter_w = g_render_ctx.screen_width / 4;
    MidgardVec3f pos;
    s32 tile_ox;
    s32 frac_x;
    s32 tile_oz;
    s32 frac_z;
    s32 r;
    s32 c;

    g_automap_rect.left = quarter_w * 3;
    g_automap_rect.top = g_automap_tile_px;
    g_automap_rect.right = g_automap_rect.left + quarter_w;
    g_automap_rect.bottom = g_automap_rect.top + quarter_w;

    if ((g_dungeon_state.current_area == 0 && g_dungeon_state.current_subzone == 0) ||
        g_dungeon_state.current_subzone == 99) {
        return;
    }

    g_player_actor.root_frame->lpVtbl->GetPosition(
        g_player_actor.root_frame, g_dungeon_state.world_frame, &pos);
    pos.x -= (f32)(g_dungeon_idx.tile_size / 2);
    pos.z -= (f32)(g_dungeon_idx.tile_size / 2);

    tile_ox = -(s32)(pos.x / (f32)g_dungeon_idx.tile_size);
    frac_x = -(s32)(((pos.x - (f32)(-(tile_ox * g_dungeon_idx.tile_size))) /
                     (f32)g_dungeon_idx.tile_size) * (f32)g_automap_tile_px);
    if (pos.x < 0.0f) {
        pos.x -= (f32)g_dungeon_idx.tile_size;
    }

    tile_oz = -(s32)(pos.z / (f32)g_dungeon_idx.tile_size);
    frac_z = -(s32)(((pos.z - (f32)(-(tile_oz * g_dungeon_idx.tile_size))) /
                     (f32)g_dungeon_idx.tile_size) * (f32)g_automap_tile_px);
    if (pos.z < 0.0f) {
        pos.z -= (f32)g_dungeon_idx.tile_size;
    }

    g_automap_vertex_count = 0;
    for (r = 0; r < g_dungeon_idx.room_count; r++) {
        const MidgardDungeonRoom *rm = &g_dungeon_idx.rooms[r];
        s32 x0;
        s32 z0;
        s32 x1;
        s32 z1;

        if (rm->visited_flag == 0) {
            continue;
        }
        x0 = (tile_ox + rm->x - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
        z0 = (tile_oz + rm->z - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
        x1 = (tile_ox + rm->x + rm->w - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
        z1 = (tile_oz + rm->z + rm->h - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
        ActorAi_EmitAutomapTileEdge(x0, z1, x1, z0, 0U, 0x40U, 0xFFU);

        for (c = 0; c < rm->w; c++) {
            u8 tn = g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, rm->x + c, rm->z - 1)];
            if ((tn == '3' || tn == '2') &&
                (rm->neighbor_rooms[3] == -1 ||
                 r < rm->neighbor_rooms[3] ||
                 g_dungeon_idx.rooms[rm->neighbor_rooms[3]].visited_flag == 0)) {
                s32 ex0 = (s32)((f32)((tile_ox + rm->x + c - g_dungeon_idx.entry_x) * g_automap_tile_px) +
                                (f32)g_automap_tile_px / 10.0f) + frac_x;
                s32 ez0 = (tile_oz + rm->z - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                s32 ex1 = (s32)((f32)ex0 + ((f32)g_automap_tile_px / 10.0f) * 8.0f);
                ActorAi_EmitAutomapTileEdge(ex0, ez0, ex1, ez0 - g_automap_tile_px, 0x20U, 0x80U, 0xFFU);
            }
            if (tn >= 0x3CU && tn <= 0x44U) {
                s32 dx0 = (tile_ox + c + rm->x - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 dz0 = (tile_oz + rm->z - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(
                    dx0, dz0, dx0 + g_automap_tile_px, dz0 - g_automap_tile_px, 0xFFU, 0x20U, 0U);
            }
        }
        for (c = 0; c < rm->w; c++) {
            u8 ts = g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, rm->x + c, rm->z + rm->h)];
            if ((ts == '3' || ts == '2') &&
                (rm->neighbor_rooms[1] == -1 ||
                 r < rm->neighbor_rooms[1] ||
                 g_dungeon_idx.rooms[rm->neighbor_rooms[1]].visited_flag == 0)) {
                s32 ex0 = (s32)((f32)((tile_ox + rm->x + c - g_dungeon_idx.entry_x) * g_automap_tile_px) +
                                (f32)g_automap_tile_px / 10.0f) + frac_x;
                s32 ez0 = (tile_oz + rm->z + 1 + rm->h - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                s32 ex1 = (s32)((f32)ex0 + ((f32)g_automap_tile_px / 10.0f) * 8.0f);
                ActorAi_EmitAutomapTileEdge(ex0, ez0, ex1, ez0 - g_automap_tile_px, 0x20U, 0x80U, 0xFFU);
            }
            if (ts >= 0x3CU && ts <= 0x44U) {
                s32 dx0 = (tile_ox + c + rm->x - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 dz0 = (tile_oz + rm->z + 1 + rm->h - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(
                    dx0, dz0, dx0 + g_automap_tile_px, dz0 - g_automap_tile_px, 0xFFU, 0x20U, 0U);
            }
        }
        for (c = 0; c < rm->h; c++) {
            u8 tw = g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, rm->x - 1, rm->z + c)];
            if ((tw == '3' || tw == '2') &&
                (rm->neighbor_rooms[2] == -1 ||
                 r < rm->neighbor_rooms[2] ||
                 g_dungeon_idx.rooms[rm->neighbor_rooms[2]].visited_flag == 0)) {
                s32 ex0 = (tile_ox + rm->x - 1 - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 ez0 = (tile_oz + c + rm->z + 1 - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(ex0, ez0, ex0 + g_automap_tile_px, ez0 - g_automap_tile_px, 0x20U, 0x80U, 0xFFU);
            }
            if (tw >= 0x3CU && tw <= 0x44U) {
                s32 dx0 = (tile_ox + rm->x - 1 - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 dz0 = (tile_oz + c + rm->z + 1 - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(
                    dx0, dz0, dx0 + g_automap_tile_px, dz0 - g_automap_tile_px, 0xFFU, 0x20U, 0U);
            }
        }
        for (c = 0; c < rm->h; c++) {
            u8 te = g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, rm->x + rm->w, rm->z + c)];
            if ((te == '3' || te == '2') &&
                (rm->neighbor_rooms[0] == -1 ||
                 r < rm->neighbor_rooms[0] ||
                 g_dungeon_idx.rooms[rm->neighbor_rooms[0]].visited_flag == 0)) {
                s32 ex0 = (tile_ox + rm->x + rm->w - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 ez0 = (tile_oz + c + rm->z + 1 - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(ex0, ez0, ex0 + g_automap_tile_px, ez0 - g_automap_tile_px, 0x20U, 0x80U, 0xFFU);
            }
            if (te >= 0x3CU && te <= 0x44U) {
                s32 dx0 = (tile_ox + rm->x + rm->w - g_dungeon_idx.entry_x) * g_automap_tile_px + frac_x;
                s32 dz0 = (tile_oz + c + rm->z + 1 - g_dungeon_idx.entry_z) * g_automap_tile_px + frac_z;
                ActorAi_EmitAutomapTileEdge(
                    dx0, dz0, dx0 + g_automap_tile_px, dz0 - g_automap_tile_px, 0xFFU, 0x20U, 0U);
            }
        }
    }
}

void ActorAi_DrawAutomapMarker(
    s32 cx, s32 cy, s32 radius, s32 r, s32 g, u32 b, s32 alpha)
{
    M_SCREEN_QUAD_VERTEX fan[6];
    u32 outer_col = ((u32)r << 16) | ((u32)g << 8) | b;
    u32 center_col = ((u32)(alpha & 0xFF) << 24) | 0x00FFFFFFU;

    ActorAi_SetQuadVertex(&fan[0], (f32)cx, (f32)cy, 0.0f, center_col);
    ActorAi_SetQuadVertex(&fan[1], (f32)cx, (f32)(cy - radius), 0.0f, outer_col);
    ActorAi_SetQuadVertex(&fan[2], (f32)(cx + radius), (f32)cy, 0.0f, outer_col);
    ActorAi_SetQuadVertex(&fan[3], (f32)cx, (f32)(cy + radius), 0.0f, outer_col);
    ActorAi_SetQuadVertex(&fan[4], (f32)(cx - radius), (f32)cy, 0.0f, outer_col);
    ActorAi_SetQuadVertex(&fan[5], (f32)cx, (f32)(cy - radius), 0.0f, outer_col);
    Actor_SubmitScreenQuadStrip(fan, 6, 6, 1, 0, 0);
}

u32 ActorAi_GetMapGridHeight(void)
{
    return (u32)g_dungeon_idx.grid_height;
}

void Actor_SubmitScreenQuadStrip(
    const void *vertices, s32 vertex_count, s32 primitive_type,
    s32 textured, s32 additive, s32 unused)
{
    const s32 *clip_rect = (unused != 0) ? (const s32 *)(size_t)unused : NULL;

    ActorAi_RenderD3dPrimitives(
        vertices, 3, (u32)vertex_count, primitive_type, textured, additive, clip_rect, 0);
}

s32 ActorAi_RenderD3dPrimitives(
    const void *vertices, s32 vert_type, u32 vertex_count, s32 primitive_type,
    s32 textured, s32 flip_winding, const s32 *clip_rect, s32 additive)
{
    M_IDirect3DDevice2 *dev = g_render_ctx.d3d_device;
    M_IDirect3DViewport *d3d_vp = NULL;
    void *vp2_raw = NULL;
    u16 *indices = NULL;
    M_D3DCLIPSTATUS clip;
    u32 old_colorkey = 0U;
    s32 hr = 0;
    u32 i;

    dev->lpVtbl->GetRenderState(dev, 0x1CU, &old_colorkey);
    memset(&clip, 0, sizeof(clip));
    clip.flags = 2U;
    clip.minx = 2048.0f;
    clip.miny = 2048.0f;
    if (clip_rect != NULL) {
        clip.minx = (f32)clip_rect[0];
        clip.miny = (f32)clip_rect[1];
        clip.maxx = (f32)clip_rect[2];
        clip.maxy = (f32)clip_rect[3];
    }

    ActorAi_CreateBlendMaterial((u32)additive);
    indices = LocalAlloc(0x40U, (size_t)vertex_count * sizeof(u16));
    if (indices == NULL) {
        return 0;
    }
    for (i = 0; i < vertex_count; i++) {
        indices[i] = (u16)i;
    }

    hr = g_render_ctx.viewport->lpVtbl->GetDirect3DViewport(g_render_ctx.viewport, &d3d_vp);
    if (hr == 0) {
        hr = d3d_vp->lpVtbl->QueryInterface(d3d_vp, &M_IID_IDirect3DViewport2, &vp2_raw);
    }
    if (hr == 0 &&
        (hr = dev->lpVtbl->SetCurrentViewport(dev, vp2_raw)) == 0 &&
        (hr = dev->lpVtbl->SetLightState(dev, 1U, (u32)additive)) == 0 &&
        (hr = dev->lpVtbl->SetLightState(dev, 1U, g_d3d_fx_material_handle)) == 0 &&
        (hr = dev->lpVtbl->SetClipStatus(dev, &clip)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 0x1AU, (u32)g_render_ctx.dither_enable)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 4U, 1U)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 0x1BU, 1U)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 7U, 1U)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 0x0EU, 0U)) == 0 &&
        (hr = dev->lpVtbl->SetRenderState(dev, 0x1CU, 0U)) == 0) {
        if (additive == 0) {
            if (g_d3d_alpha_blend_mode == 0) {
                dev->lpVtbl->SetRenderState(dev, 0x13U, 5U);
                if (textured != 0 && (g_render_ctx.active_driver.texture_caps & 2U) != 0U) {
                    dev->lpVtbl->SetRenderState(dev, 0x14U, 2U);
                } else {
                    dev->lpVtbl->SetRenderState(dev, 0x14U, 6U);
                }
            } else if (g_d3d_alpha_blend_mode == 1) {
                dev->lpVtbl->SetRenderState(dev, 0x13U, (textured != 0) ? 2U : 5U);
                if (textured != 0 && (g_render_ctx.active_driver.texture_caps & 2U) != 0U) {
                    dev->lpVtbl->SetRenderState(dev, 0x14U, 2U);
                } else {
                    dev->lpVtbl->SetRenderState(dev, 0x14U, 6U);
                }
                if (vert_type == 3) {
                    M_SCREEN_QUAD_VERTEX *mut_verts = (M_SCREEN_QUAD_VERTEX *)(size_t)vertices;
                    for (i = 0; i < vertex_count; i++) {
                        mut_verts[i].color = (mut_verts[i].color & 0x00FFFFFFU) | 0xFF000000U;
                    }
                }
            }
        } else {
            dev->lpVtbl->SetRenderState(dev, 0x29U, (textured == 0) ? 1U : 0U);
            if (textured == 0) {
                dev->lpVtbl->SetRenderState(dev, 0x13U, 5U);
                dev->lpVtbl->SetRenderState(dev, 0x14U, 6U);
            } else {
                dev->lpVtbl->SetRenderState(dev, 0x13U, 2U);
                dev->lpVtbl->SetRenderState(dev, 0x14U, 2U);
            }
        }

        if (vert_type == 3 && flip_winding != 0) {
            const M_SCREEN_QUAD_VERTEX *src_verts = vertices;
            M_SCREEN_QUAD_VERTEX *flipped = LocalAlloc(
                0x40U, (size_t)vertex_count * sizeof(M_SCREEN_QUAD_VERTEX));
            if (flipped != NULL) {
                memcpy(flipped, src_verts, (size_t)vertex_count * sizeof(M_SCREEN_QUAD_VERTEX));
                if (primitive_type == 5) {
                    for (i = 0; i < vertex_count / 2U; i++) {
                        flipped[i * 2U] = src_verts[i * 2U + 1U];
                        flipped[i * 2U + 1U] = src_verts[i * 2U];
                    }
                } else if (primitive_type == 6 && vertex_count > 1U) {
                    for (i = 0; i < (vertex_count - 1U) / 2U; i++) {
                        flipped[i + 1U] = src_verts[(vertex_count - 1U) - i];
                        flipped[(vertex_count - 1U) - i] = src_verts[i + 1U];
                    }
                }
                dev->lpVtbl->DrawIndexedPrimitive(
                    dev, (u32)primitive_type, 3U, flipped, vertex_count, indices, vertex_count, 1U);
                LocalFree(flipped);
            }
        }

        dev->lpVtbl->DrawIndexedPrimitive(
            dev, (u32)primitive_type, (u32)vert_type, (void *)(size_t)vertices,
            vertex_count, indices, vertex_count, 1U);
        dev->lpVtbl->GetClipStatus(dev, &clip);
        Render_ForceUpdateViewportRect(clip.minx, clip.miny, clip.maxx, clip.maxy);
        dev->lpVtbl->SetRenderState(dev, 0x1CU, old_colorkey);
        dev->lpVtbl->SetRenderState(dev, 0x13U, 2U);
        dev->lpVtbl->SetRenderState(dev, 0x14U, 1U);
        dev->lpVtbl->SetRenderState(dev, 0x1BU, 0U);
        dev->lpVtbl->SetRenderState(dev, 0x0EU, 1U);
        if (additive != 0) {
            dev->lpVtbl->SetRenderState(dev, 0x29U, 0U);
            dev->lpVtbl->SetRenderState(dev, 0x15U, 2U);
        }
    }

    LocalFree(indices);
    if (d3d_vp != NULL && d3d_vp->lpVtbl->Release(d3d_vp) == 0U) {
        d3d_vp = NULL;
    }
    if (vp2_raw != NULL) {
        M_IDirect3DViewport *vp2 = vp2_raw;
        vp2->lpVtbl->Release(vp2);
    }
    return hr;
}

void ActorAi_CreateBlendMaterial(u32 tex_handle)
{
    M_D3DMATERIAL mat;

    if (g_d3d_fx_material != NULL && g_d3d_fx_material->lpVtbl->Release(g_d3d_fx_material) == 0U) {
        g_d3d_fx_material = NULL;
    }
    if (g_render_ctx.d3d2->lpVtbl->CreateMaterial(
            g_render_ctx.d3d2, (void **)&g_d3d_fx_material, NULL) == 0) {
        memset(&mat, 0, sizeof(mat));
        mat.size = (u32)sizeof(mat);
        mat.diffuse[0] = 1.0f;
        mat.diffuse[1] = 1.0f;
        mat.diffuse[2] = 1.0f;
        mat.diffuse[3] = 1.0f;
        mat.ambient[0] = 1.0f;
        mat.ambient[1] = 1.0f;
        mat.ambient[2] = 1.0f;
        mat.ambient[3] = 1.0f;
        mat.power = 40.0f;
        mat.tex_handle = tex_handle;
        mat.ramp_size = 16U;
        g_d3d_fx_material->lpVtbl->SetMaterial(g_d3d_fx_material, &mat);
        g_d3d_fx_material->lpVtbl->GetHandle(
            g_d3d_fx_material, g_render_ctx.d3d_device, &g_d3d_fx_material_handle);
    }
}

u32 Actor_BlendColorChannels(u32 color_a, u32 color_b, f32 blend_t)
{
    f32 t = blend_t;
    s32 r;
    s32 g;
    s32 b;
    s32 a;

    if (t > 1.0f) {
        t = 1.0f;
    }
    if (t < 0.0f) {
        t = 0.0f;
    }

    r = (s32)((color_a >> 16) & 0xFFU) +
        (s32)((f32)(((s32)((color_b >> 16) & 0xFFU) - (s32)((color_a >> 16) & 0xFFU))) * t);
    g = (s32)((color_a >> 8) & 0xFFU) +
        (s32)((f32)(((s32)((color_b >> 8) & 0xFFU) - (s32)((color_a >> 8) & 0xFFU))) * t);
    b = (s32)(color_a & 0xFFU) +
        (s32)((f32)(((s32)(color_b & 0xFFU) - (s32)(color_a & 0xFFU))) * t);
    a = (s32)(color_a >> 24) +
        (s32)((f32)(((s32)(color_b >> 24) - (s32)(color_a >> 24))) * t);

    return ((u32)a << 24) | ((u32)r << 16) | ((u32)g << 8) | (u32)b;
}

u32 Actor_SubmitParticleBillboard(void *particle_state)
{
    MidgardParticleBillboardNode *node = particle_state;
    MidgardVec3f world_pos;
    MidgardVec4f screen_pos;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 rx;
    f32 ry;
    u32 center_col;
    u32 outer_col;
    M_SCREEN_QUAD_VERTEX fan[10];

    if (node->ref_frame == NULL) {
        world_pos = node->local_pos;
    } else {
        node->ref_frame->lpVtbl->Transform(node->ref_frame, &world_pos, &node->local_pos);
    }

    g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &screen_pos, &world_pos);
    sx = screen_pos.x / screen_pos.w;
    sy = screen_pos.y / screen_pos.w;
    sz = (screen_pos.z - node->z_bias) / (screen_pos.w - node->z_bias);

    if (screen_pos.z >= 0.0f && screen_pos.z < screen_pos.w) {
        if (g_d3d_alpha_blend_mode == 0) {
            center_col = node->color_inner;
            outer_col = node->color_outer;
        } else {
            center_col = Actor_BlendColorChannels(node->color_inner, node->color_outer, 0.5f);
            outer_col = 0U;
        }

        rx = ActorAi_MeasureBillboardScreenRadius(node->size_a, &world_pos);
        ry = rx;
        if (node->size_b != 0.0f) {
            rx = ActorAi_MeasureBillboardScreenRadius(node->size_b, &world_pos);
        }
        if (node->size_c != 0.0f) {
            ry = ActorAi_MeasureBillboardScreenRadius(node->size_c, &world_pos);
        }

        ActorAi_SetQuadVertex(&fan[0], sx, sy, sz, center_col);
        ActorAi_SetQuadVertex(&fan[1], sx + rx, sy, sz, outer_col);
        ActorAi_SetQuadVertex(
            &fan[2], sx + rx * ACTOR_AI_INV_SQRT2, sy + ry * ACTOR_AI_INV_SQRT2, sz, outer_col);
        ActorAi_SetQuadVertex(&fan[3], sx, sy + ry, sz, outer_col);
        ActorAi_SetQuadVertex(
            &fan[4], sx - rx * ACTOR_AI_INV_SQRT2, sy + ry * ACTOR_AI_INV_SQRT2, sz, outer_col);
        ActorAi_SetQuadVertex(&fan[5], sx - rx, sy, sz, outer_col);
        ActorAi_SetQuadVertex(
            &fan[6], sx - rx * ACTOR_AI_INV_SQRT2, sy - ry * ACTOR_AI_INV_SQRT2, sz, outer_col);
        ActorAi_SetQuadVertex(&fan[7], sx, sy - ry, sz, outer_col);
        ActorAi_SetQuadVertex(
            &fan[8], sx + rx * ACTOR_AI_INV_SQRT2, sy - ry * ACTOR_AI_INV_SQRT2, sz, outer_col);
        ActorAi_SetQuadVertex(&fan[9], sx + rx, sy, sz, outer_col);
        Actor_SubmitScreenQuadStrip(fan, 10, 6, 1, 0, 0);
    }
    return 0U;
}

f32 ActorAi_MeasureBillboardScreenRadius(f32 radius, const MidgardVec3f *view_pos)
{
    MidgardVec4f proj_base;
    MidgardVec4f proj_edge;
    MidgardVec3f cam_pt;
    MidgardVec3f world_edge;
    MidgardVec3f src_pt = *view_pos;

    g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj_base, &src_pt);
    g_render_ctx.camera_frame->lpVtbl->InverseTransform(
        g_render_ctx.camera_frame, &cam_pt, &src_pt);
    cam_pt.x += radius;
    g_render_ctx.camera_frame->lpVtbl->Transform(
        g_render_ctx.camera_frame, &world_edge, &cam_pt);
    g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj_edge, &world_edge);
    return proj_edge.x / proj_edge.w - proj_base.x / proj_base.w;
}

u32 ActorAi_CreateParticleBillboard(
    void **out_vis, M_IDirect3DRMFrame *ref_frame,
    f32 size_a, u32 color_inner, u32 color_outer, f32 z_bias)
{
    MidgardParticleBillboardNode *node = LocalAlloc(0x40U, sizeof(MidgardParticleBillboardNode));
    M_IDirect3DRMUserVisual *vis = NULL;

    *out_vis = NULL;
    if (node != NULL) {
        node->ref_frame = ref_frame;
        node->size_a = size_a;
        node->color_inner = color_inner;
        node->color_outer = color_outer;
        node->z_bias = z_bias;
        if (D3drm_CreateUserVisual(
                ActorAi_ParticleBillboardVisualCb, node, out_vis) == 0) {
            vis = *out_vis;
            if (vis->lpVtbl->AddDestroyCallback(
                    vis, (void *)ActorAi_ParticleBillboardDestroyCb, node) == 0) {
                return 1U;
            }
        }
        LocalFree(node);
    }
    if (*out_vis != NULL) {
        vis = *out_vis;
        if (vis->lpVtbl->Release(vis) == 0U) {
            *out_vis = NULL;
        }
    }
    return 0U;
}

u32 ActorAi_ParticleBillboardVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason == 1) {
        return Actor_SubmitParticleBillboard(ctx);
    }
    return 0U;
}

void ActorAi_ParticleBillboardDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

u32 ActorAi_SpawnTrailRibbonSegment(void *actor_slot, void *trail_entry, s32 preset_idx)
{
    MidgardPlayerActor *actor = actor_slot;
    MidgardWeaponTrailEntry *trail = trail_entry;
    MidgardTrailRibbonNode *node;
    M_IDirect3DRMFrame *base_frame = NULL;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;

    node = LocalAlloc(0x40U, sizeof(MidgardTrailRibbonNode));
    if (node != NULL) {
        if ((trail->trail_frame != NULL || D3drm_CreateFrame(&trail->trail_frame, NULL) == 0) &&
            D3drm_CreateUserVisual(ActorAi_TrailRibbonVisualCb, node, &vis_ptr) == 0 &&
            trail->trail_frame->lpVtbl->AddVisual(trail->trail_frame, vis_ptr) == 0) {
            if (trail->attach_frame == actor->edge01_frame) {
                base_frame = actor->hilt01_frame;
            }
            if (trail->attach_frame == actor->edge02_frame) {
                base_frame = actor->hilt02_frame;
            }
            if (trail->attach_frame == actor->foot_right) {
                base_frame = actor->knee_right;
            }

            node->actor = actor;
            node->attach_frame = trail->trail_frame;
            node->edge_frame = base_frame;
            node->edge_ref = base_frame;
            node->base_frame = trail->attach_frame;
            node->color_inner = k_trail_ribbon_colors[preset_idx][0];
            node->color_outer = k_trail_ribbon_colors[preset_idx][1];
            node->last_phase = actor->anim_phase;
            node->start_phase = (f32)trail->trail_def->start_frame;
            node->end_phase = (f32)trail->trail_def->end_frame;
            node->max_age = 20.0f;

            if (vis_ptr != NULL) {
                vis = vis_ptr;
                if (vis->lpVtbl->Release(vis) == 0U) {
                    vis_ptr = NULL;
                }
            }
            if (node->attach_frame->lpVtbl->AddDestroyCallback(
                    node->attach_frame, (void *)ActorAi_TrailRibbonFrameDestroyCb, node) == 0 &&
                node->edge_frame->lpVtbl->AddDestroyCallback(
                    node->edge_frame, (void *)ActorAi_TrailRibbonBoneDestroyCb, node) == 0) {
                return 1U;
            }
        }
    }

    if (node != NULL) {
        LocalFree(node);
    }
    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    return 0U;
}

u32 ActorAi_TrailRibbonVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardTrailRibbonNode *node = ctx;
    MidgardPlayerActor *actor = node->actor;
    M_SCREEN_QUAD_VERTEX strip[ACTOR_AI_MAX_TRAIL_SAMPLES * 2];
    f32 target_phase;
    f32 sample_phase;
    s32 i;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1) {
        return 0U;
    }

    while (node->sample_count > 1 &&
           node->max_age <= actor->anim_phase - node->samples[0].anim_phase) {
        memmove(
            &node->samples[0], &node->samples[1],
            (size_t)(node->sample_count - 1) * sizeof(MidgardTrailSample));
        node->sample_count--;
    }

    target_phase = (actor->anim_phase >= node->end_phase) ? node->end_phase : actor->anim_phase;
    sample_phase = node->last_phase + (f32)(node->sample_count != 0);
    while (sample_phase <= target_phase) {
        if (node->sample_count == ACTOR_AI_MAX_TRAIL_SAMPLES) {
            memmove(
                &node->samples[0], &node->samples[1],
                (size_t)(ACTOR_AI_MAX_TRAIL_SAMPLES - 1) * sizeof(MidgardTrailSample));
            node->sample_count--;
        }
        actor->anim_set->lpVtbl->SetTime(actor->anim_set, sample_phase);
        if (actor->root_frame != NULL) {
            actor->root_frame->lpVtbl->Move(actor->root_frame, 0.0f);
        }
        D3drm_GetFramePosition(
            node->edge_ref, NULL, &node->samples[node->sample_count].inner_pos);
        D3drm_GetFramePosition(
            node->base_frame, NULL, &node->samples[node->sample_count].outer_pos);
        node->samples[node->sample_count].anim_phase = sample_phase;
        node->sample_count++;
        if (sample_phase == target_phase) {
            break;
        }
        sample_phase = (sample_phase + 1.0f >= target_phase) ? target_phase : (sample_phase + 1.0f);
    }
    node->last_phase = actor->anim_phase;
    if (node->sample_count == 0) {
        return 0U;
    }

    for (i = 0; i < node->sample_count; i++) {
        MidgardVec4f proj_in;
        MidgardVec4f proj_out;
        f32 age = node->last_phase - node->samples[i].anim_phase;
        u32 c_in;
        u32 c_out;

        if (g_d3d_alpha_blend_mode == 0) {
            s32 alpha_in = (s32)((((f32)(node->color_inner >> 24)) *
                                  ((node->max_age - age) > 0.0f ? (node->max_age - age) : 0.0f)) /
                                 node->max_age);
            s32 alpha_out = (s32)((((f32)(node->color_outer >> 24)) *
                                   ((node->max_age - age) > 0.0f ? (node->max_age - age) : 0.0f)) /
                                  node->max_age);
            c_in = ((u32)alpha_in << 24) | (node->color_inner & 0x00FFFFFFU);
            c_out = ((u32)alpha_out << 24) | (node->color_outer & 0x00FFFFFFU);
        } else {
            f32 t_in = age / node->max_age + 0.5f;
            f32 t_out = age / node->max_age;
            c_in = Actor_BlendColorChannels(node->color_inner, 0U, (t_in > 1.0f) ? 1.0f : t_in);
            c_out = Actor_BlendColorChannels(node->color_outer, 0U, (t_out > 1.0f) ? 1.0f : t_out);
        }

        g_render_ctx.viewport->lpVtbl->Transform(
            g_render_ctx.viewport, &proj_in, &node->samples[i].inner_pos);
        ActorAi_SetQuadVertex(
            &strip[i * 2], proj_in.x / proj_in.w, proj_in.y / proj_in.w, proj_in.z / proj_in.w, c_in);

        g_render_ctx.viewport->lpVtbl->Transform(
            g_render_ctx.viewport, &proj_out, &node->samples[i].outer_pos);
        ActorAi_SetQuadVertex(
            &strip[i * 2 + 1], proj_out.x / proj_out.w, proj_out.y / proj_out.w, proj_out.z / proj_out.w, c_out);
    }

    Actor_SubmitScreenQuadStrip(strip, node->sample_count * 2, 5, 1, 1, 0);
    return 0U;
}

void ActorAi_TrailRibbonBoneDestroyCb(void *obj, void *ctx)
{
    MidgardTrailRibbonNode *node = ctx;
    M_IDirect3DRMFrame *attach_frame = node->attach_frame;

    (void)obj;
    node->edge_frame = NULL;
    D3drm_DetachAndReleaseFrame(&attach_frame);
}

void ActorAi_TrailRibbonFrameDestroyCb(void *obj, void *ctx)
{
    MidgardTrailRibbonNode *node = ctx;

    (void)obj;
    if (node->edge_frame != NULL) {
        node->edge_frame->lpVtbl->DeleteDestroyCallback(
            node->edge_frame, (void *)ActorAi_TrailRibbonBoneDestroyCb, node);
    }
    LocalFree(node);
}

u32 Actor_SpawnParticleBurst(void *out_frame, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    const MidgardBurstPreset *preset = &k_burst_presets[preset_id];
    MidgardParticleBurstNode *burst;
    void *vis_ptr = NULL;
    s32 i;

    burst = LocalAlloc(0x40U, sizeof(MidgardParticleBurstNode));
    if (burst != NULL &&
        (*frame_ref != NULL || D3drm_CreateFrame(frame_ref, NULL) == 0) &&
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_ParticleBurstMoveCb, burst) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_ParticleBurstDestroyCb, burst) == 0) {
        burst->color_light = preset->color_light;
        burst->color_inner = preset->color_inner;
        burst->color_outer = preset->color_outer;
        burst->additive_flag = preset->has_center_glow;
        burst->elapsed_s = 0.0f;
        burst->life_s = (f32)preset->spread_or_life;
        burst->size_val = preset->particle_size;

        if (D3drm_AddFrameLight(*frame_ref, 1U, 0.0f, 0.0f, 0.0f, &burst->light) == 0) {
            burst->light->lpVtbl->SetColor(burst->light, burst->color_light);
            burst->light->lpVtbl->SetQuadraticAttenuation(
                burst->light,
                (burst->additive_flag == 0) ? ACTOR_AI_BURST_LIGHT_ATT_A : ACTOR_AI_BURST_LIGHT_ATT_B);
        }

        for (i = 0; i < 16; i++) {
            MidgardParticleBillboardNode *p = &burst->particles[i];
            s32 spread = preset->spread_or_life;

            if (burst->additive_flag == 0 && i == 0) {
                continue;
            }
            p->ref_frame = *frame_ref;
            p->size_a = (i == 0) ? (f32)(spread >> 3) : preset->particle_size;
            p->color_inner = burst->color_inner;
            p->color_outer = burst->color_outer;
            p->z_bias = (i == 0) ? preset->center_radius : 0.0f;

            burst->velocities[i].x = (f32)(Util_NextRandomRange(spread) - spread / 2);
            burst->velocities[i].y = (f32)(Util_NextRandomRange(spread) - spread / 2);
            burst->velocities[i].z = (f32)(Util_NextRandomRange(spread) - spread / 2);
            if (preset->mode_y_abs == 1 && burst->velocities[i].y < 0.0f) {
                burst->velocities[i].y = -burst->velocities[i].y;
            }
            if (i > 0) {
                p->local_pos.x = burst->velocities[i].x / 10.0f;
                p->local_pos.y = burst->velocities[i].y / 10.0f;
                p->local_pos.z = burst->velocities[i].z / 10.0f;
            }
        }

        if (D3drm_CreateUserVisual(SpellFx_ParticleBurstVisualCb, burst, &vis_ptr) == 0) {
            M_IDirect3DRMUserVisual *vis = vis_ptr;
            (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
            if (vis != NULL) {
                vis->lpVtbl->Release(vis);
            }
            return 1U;
        }
    }

    if (*frame_ref != NULL) {
        D3drm_DetachAndReleaseFrame(frame_ref);
    }
    return 0U;
}
