/* Room props, floor/ceiling tiles, monster spawn planning, clone pooling and boss encounter setup. */

#include <string.h>

#include "game_globals.h"
#include "dungeon/dungeon_props.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_map.h"
#include "player/player_anim.h"
#include "player/player_magic.h"
#include "combat/combat_drops.h"
#include "gameplay/item_system.h"
#include "vfs/pak_loader.h"
#include "render/d3drm_scene.h"
#include "ui/gdi_text.h"
#include "actors/npc_dialogue.h"
#include "audio/bgm_player.h"

static s32 DungeonProps_AnyPatternEnabledProp(const MidgardDungeonZoneDef *zone, s32 pat_idx)
{
    s32 pick;
    do {
        pick = Util_NextRandomRange(zone->prop_count - 1) + 1;
    } while (zone->prop_patterns[pat_idx][pick] == 0);
    return pick;
}

void DungeonProps_PopulateRoomObjects(MidgardDungeonIdxState *idx, s32 room_idx)
{
    MidgardDungeonRoom *rm = &idx->rooms[room_idx];
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[idx->zone_id];
    s32 pat_idx;
    s32 area;
    s32 count;
    s32 i;

    for (i = 0; i < 6; i++) {
        s32 j;
        for (j = 0; j < 6; j++) {
            rm->prop_ids[i][j] = 0;
        }
    }
    rm->visited_flag = 0;

    if (rm->type_flag != 0 || rm->w <= 1 || rm->h <= 1 ||
        zone->prop_count == 0 || idx->special_room_idx == room_idx) {
        return;
    }

    pat_idx = Util_NextRandomRange(zone->prop_pattern_count);
    area = rm->w * rm->h;
    count = Util_NextRandomRange(area / 2 + 1) - 1 + area / 2;

    for (i = 0; i < count; i++) {
        s32 prop_id = DungeonProps_AnyPatternEnabledProp(zone, pat_idx);
        s32 adj_x = idx->entry_x;
        s32 adj_z = idx->entry_z;
        s32 tries = 0;
        s32 rx = 0;
        s32 rz = 0;

        switch (idx->entry_dir) {
        case 0: adj_x = idx->entry_x + 1; break;
        case 1: adj_z = idx->entry_z + 1; break;
        case 2: adj_x = idx->entry_x - 1; break;
        case 3: adj_z = idx->entry_z - 1; break;
        default: break;
        }

        while (tries < 100) {
            s32 wx;
            s32 wz;
            s32 rule;
            s32 edge_ok;

            rx = Util_NextRandomRange(rm->w);
            rz = Util_NextRandomRange(rm->h);
            tries++;

            wx = rm->x + rx;
            wz = rm->z + rz;
            if ((wx == idx->entry_x && wz == idx->entry_z) || (wx == adj_x && wz == adj_z)) {
                continue;
            }
            if ((wx == idx->entry_x || wx == idx->entry_x + 1) &&
                (wz == idx->entry_z || wz == idx->entry_z + 1)) {
                i++;
                continue;
            }
            if (rm->prop_ids[rx][rz] != 0) {
                continue;
            }

            edge_ok = ((rx != 0 && rz != 0 && rx != rm->w - 1 && rz != rm->h - 1) ||
                       ((rx == 0 || idx->map_cells[DungeonMesh_CellIndex(idx, wx - 1, wz)] == 'd') &&
                        (rz == 0 || idx->map_cells[DungeonMesh_CellIndex(idx, wx, wz - 1)] == 'd') &&
                        (rx == rm->w - 1 || idx->map_cells[DungeonMesh_CellIndex(idx, wx + 1, wz)] == 'd') &&
                        (rz == rm->h - 1 || idx->map_cells[DungeonMesh_CellIndex(idx, wx, wz + 1)] == 'd')));
            if (!edge_ok) {
                continue;
            }

            rule = (s32)zone->props[prop_id].place_rule;
            if (rule == 4) {
                if (rx == (rm->w + 1) / 2 && rz == (rm->h + 1) / 2 &&
                    rm->w == rm->h && rm->w > 1) {
                    break;
                }
                prop_id = DungeonProps_AnyPatternEnabledProp(zone, pat_idx);
            } else if (rule == 3) {
                if (rx == 0 || rz == 0 || rx == rm->w - 1 || rz == rm->h - 1) {
                    if ((rz == 0 || rm->h == rz || rm->w + 1 == rx) &&
                        (rx == 0 || rm->w == rx || rm->h + 1 == rz)) {
                        break;
                    }
                }
                prop_id = DungeonProps_AnyPatternEnabledProp(zone, pat_idx);
            } else if (rx != rm->w + 1 && rz != rm->h + 1 && rx != rm->w && rz != rm->h) {
                if ((rx != 0 && rz != 0 && rx != rm->w && rz != rm->h) ||
                    zone->props[prop_id].place_rule != 0) {
                    break;
                }
                prop_id = DungeonProps_AnyPatternEnabledProp(zone, pat_idx);
            }
        }

        rm->prop_ids[rx][rz] = prop_id;
        if (zone->props[prop_id].rot_step == 0.0f) {
            rm->prop_rot_deg[rx][rz] = 0.0f;
        } else {
            s32 divs = (s32)(360.0f / zone->props[prop_id].rot_step);
            s32 pick = Util_NextRandomRange(divs);
            rm->prop_rot_deg[rx][rz] = (f32)pick * zone->props[prop_id].rot_step;
        }
    }
}

void DungeonProps_AddFloorOrCeilingQuad(
    M_IDirect3DRMMeshBuilder *mb, const MidgardDungeonIdxState *idx,
    s32 grid_x, s32 height_y, s32 grid_z)
{
    f32 x0 = (f32)(grid_x * idx->tile_size);
    f32 y0 = (f32)height_y;
    f32 z0 = (f32)(grid_z * idx->tile_size);
    f32 s = (f32)idx->tile_size;
    s32 norm_idx = mb->lpVtbl->AddNormal(mb, 0.0f, 1.0f, 0.0f);
    M_IDirect3DRMFace *face = NULL;
    s32 v_idx[4];
    s32 i;

    D3drm_CreateFace(&face);
    if (y0 == 0.0f) {
        v_idx[0] = mb->lpVtbl->AddVertex(mb, x0, y0, z0);
        v_idx[1] = mb->lpVtbl->AddVertex(mb, x0, y0, z0 + s);
        v_idx[2] = mb->lpVtbl->AddVertex(mb, x0 + s, y0, z0 + s);
        v_idx[3] = mb->lpVtbl->AddVertex(mb, x0 + s, y0, z0);
    } else {
        v_idx[3] = mb->lpVtbl->AddVertex(mb, x0, y0, z0);
        v_idx[2] = mb->lpVtbl->AddVertex(mb, x0, y0, z0 + s);
        v_idx[1] = mb->lpVtbl->AddVertex(mb, x0 + s, y0, z0 + s);
        v_idx[0] = mb->lpVtbl->AddVertex(mb, x0 + s, y0, z0);
    }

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
            default:
                break;
            }
        }
    }
    face->lpVtbl->SetTexture(face, g_current_build_texture);
    if (face->lpVtbl->Release(face) == 0U) {
        face = NULL;
    }
}

void DungeonProps_PlanFloorMonsters(void)
{
    const MidgardDungeonZoneDef *zone = &g_dungeon_zones[g_dungeon_idx.zone_id];
    s32 spawn_idx = 0;
    s32 set_idx;
    s32 entry;

    g_dungeon_mob_count = 0;
    if (zone->monster_set_count == 0) {
        return;
    }

    set_idx = Util_NextRandomRange(zone->monster_set_count);
    g_dungeon_state.boss_room_index = -1;

    for (entry = 0; zone->monster_sets[set_idx][entry] != -1; entry++) {
        s32 tmpl_idx = zone->monster_sets[set_idx][entry];
        const MidgardMonsterTemplateDef *tmpl = &g_monster_templates[tmpl_idx];
        s32 req_lv = g_dungeon_floors[g_dungeon_state.current_floor].req_story_progress;

        if (tmpl->is_boss_only != 0 &&
            g_app_state.story_progress >= req_lv &&
            req_lv != 0 &&
            g_dungeon_idx.zone_id != 10) {
            continue;
        }

        for (;;) {
            s32 gx = 0;
            s32 gz = 0;
            s32 room_idx = 0;
            MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[spawn_idx];
            MidgardVec3f out_pos;
            M_IDirect3DRMFrame *tmp_frame = NULL;
            MidgardDynamicCollider probe;

            if (tmpl->is_boss_only == 0) {
                for (;;) {
                    gx = Util_NextRandomRange(g_dungeon_idx.grid_width);
                    gz = Util_NextRandomRange(g_dungeon_idx.grid_height);
                    if (g_dungeon_idx.zone_id == 11) {
                        gx = g_dungeon_idx.entry_x;
                        gz = g_dungeon_idx.entry_z + 1;
                        mob->pos.x = 0.0f;
                        mob->pos.y = 0.0f;
                        mob->pos.z = 80.0f;
                        break;
                    }
                    room_idx = DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz);
                    if (room_idx != 0) {
                        s32 half_ts = g_dungeon_idx.tile_size / 2;
                        mob->pos.x = (f32)((gx - g_dungeon_idx.entry_x) * g_dungeon_idx.tile_size +
                                           (g_dungeon_idx.tile_size >> 2) +
                                           Util_NextRandomRange(half_ts));
                        mob->pos.z = (f32)((gz - g_dungeon_idx.entry_z) * g_dungeon_idx.tile_size +
                                           (g_dungeon_idx.tile_size >> 2) +
                                           Util_NextRandomRange(half_ts));
                        mob->pos.y = 0.0f;
                        if (g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, gx, gz)] == 0U) {
                            break;
                        }
                    }
                }
            } else {
                for (;;) {
                    do {
                        room_idx = Util_NextRandomRange(g_dungeon_idx.room_count);
                    } while (room_idx == 0);
                    g_dungeon_state.boss_room_index = room_idx;
                    mob->pos.x = (f32)(g_dungeon_idx.rooms[room_idx].w * g_dungeon_idx.tile_size) * 0.5f +
                                 (f32)((g_dungeon_idx.rooms[room_idx].x - g_dungeon_idx.entry_x) *
                                       g_dungeon_idx.tile_size);
                    mob->pos.z = (f32)(g_dungeon_idx.rooms[room_idx].h * g_dungeon_idx.tile_size) * 0.5f +
                                 (f32)((g_dungeon_idx.rooms[room_idx].z - g_dungeon_idx.entry_z) *
                                       g_dungeon_idx.tile_size);
                    mob->pos.y = 0.0f;
                    gx = (s32)mob->pos.x / g_dungeon_idx.tile_size + g_dungeon_idx.entry_x;
                    gz = (s32)mob->pos.z / g_dungeon_idx.tile_size + g_dungeon_idx.entry_z;
                    if (g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, gx, gz)] == 0U) {
                        break;
                    }
                }
            }

            mob->active = 1;
            mob->has_drop = 0;
            mob->home_pos = mob->pos;
            mob->template_idx = tmpl_idx;
            mob->collider_handle = 0;

            D3drm_CreateFrame(&tmp_frame, NULL);
            D3drm_SetFramePosition(tmp_frame, NULL, mob->pos.x, mob->pos.y, mob->pos.z);

            memset(&probe, 0, sizeof(probe));
            probe.active = 1;
            probe.is_player = 0;
            probe.frame = tmp_frame;
            probe.world_frame = g_dungeon_state.world_frame;
            probe.idx = &g_dungeon_idx;
            probe.collision_radius = 10;
            DungeonMap_BuildSectorGeometry(&probe, &out_pos.x);
            D3drm_DetachAndReleaseFrame(&tmp_frame);

            if (out_pos.x == mob->pos.x && out_pos.z == mob->pos.z) {
                mob->room_id = DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz);
                spawn_idx++;
                break;
            }
        }
    }
    g_dungeon_mob_count = spawn_idx;
}

void DungeonProps_CreateCachedActor(MidgardPlayerActor *actor, const char *anm_path)
{
    Player_CreateCompanionActor(actor, anm_path);
    actor->root_frame->lpVtbl->DeleteMoveCallback(
        actor->root_frame, (void *)Combat_ProcessDropsAndVictory, actor);
}

static s32 DungeonProps_IsRoomNeighbor(const MidgardDungeonRoom *rm, s32 room_id)
{
    s32 k;
    for (k = 0; k < 4; k++) {
        if (rm->neighbor_rooms[k] == room_id) {
            return 1;
        }
    }
    return 0;
}

void DungeonProps_UpdateActiveRoomMonsters(s32 room_idx)
{
    const MidgardDungeonRoom *rm = &g_dungeon_idx.rooms[room_idx];
    s32 i;

    if (room_idx == g_dungeon_state.boss_room_index &&
        g_dungeon_floors[g_dungeon_state.current_floor].req_story_progress != 0) {
        Audio_PlayBgmTrackDefault(7U, 1U);
    }

    for (i = 0; i < g_dungeon_mob_count; i++) {
        MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[i];
        if (mob->npc->actor.root_frame != NULL) {
            D3drm_GetFramePosition(mob->npc->actor.root_frame, NULL, &mob->pos);
        }
    }

    for (i = 0; i < g_dungeon_mob_count; i++) {
        MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[i];

        if (mob->npc->actor.root_frame != NULL) {
            s32 gx;
            s32 gz;
            D3drm_GetFramePosition(mob->npc->actor.root_frame, NULL, &mob->pos);
            gx = (s32)mob->pos.x / g_dungeon_idx.tile_size + g_dungeon_idx.entry_x;
            gz = (s32)mob->pos.z / g_dungeon_idx.tile_size + g_dungeon_idx.entry_z;
            mob->room_id = DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz);
        }

        if (mob->npc->actor.root_frame != NULL &&
            mob->room_id != room_idx &&
            DungeonProps_IsRoomNeighbor(rm, mob->room_id) == 0) {
            mob->npc->actor.root_frame->lpVtbl->DeleteMoveCallback(
                mob->npc->actor.root_frame,
                (void *)Combat_ProcessDropsAndVictory,
                &mob->npc->actor);
            if (mob->npc->actor.weapon_attach_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&mob->npc->actor.weapon_attach_frame);
            }
            if (mob->npc->actor.shield_attach_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&mob->npc->actor.shield_attach_frame);
            }
            D3drm_SetFrameVelocity(mob->npc->actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFramePosition(
                mob->npc->actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -2000.0f);
            g_mob_actor_in_use[mob->template_idx][mob->clone_idx] = 0;
            mob->npc->actor.root_frame = NULL;
            if (g_dynamic_colliders[mob->collider_handle].is_player == 0) {
                DungeonLoad_UnregisterDynamicCollider(mob->collider_handle);
            }
        }

        if (mob->active != 0 &&
            (mob->room_id == room_idx || DungeonProps_IsRoomNeighbor(rm, mob->room_id) != 0) &&
            mob->npc->actor.root_frame == NULL) {
            s32 clone;
            for (clone = 0; clone < g_mob_template_clone_counts[mob->template_idx]; clone++) {
                const MidgardMonsterTemplateDef *tmpl = &g_monster_templates[mob->template_idx];
                if (g_mob_actor_in_use[mob->template_idx][clone] == 0) {
                    lstrcpyA(mob->npc->stats.profession_title, tmpl->class_name);
                    g_mob_actor_in_use[mob->template_idx][clone] = 1;
                    mob->clone_idx = clone;
                    memcpy(&mob->npc->actor,
                           &g_mob_actor_cache[mob->template_idx][clone],
                           sizeof(MidgardPlayerActor));
                    mob->npc->actor.root_frame->lpVtbl->AddMoveCallback(
                        mob->npc->actor.root_frame,
                        (void *)Combat_ProcessDropsAndVictory,
                        &mob->npc->actor);
                    D3drm_SetFramePosition(
                        mob->npc->actor.root_frame, NULL, mob->pos.x, mob->pos.y, mob->pos.z);
                    mob->npc->actor.anim_header = &mob->npc->stats;
                    g_dungeon_mobs[i].npc->actor.anim_header = &mob->npc->stats;
                    mob->collider_handle = DungeonLoad_RegisterDynamicCollider(
                        mob->npc->actor.root_frame,
                        (s32)mob->npc->actor.anm_data->collider_radius,
                        0,
                        (u32)i);

                    if (tmpl->equip_shield != 0) {
                        if ((mob->npc->drop_item.flags >> 16) == 14U) {
                            Item_AttachEquipmentVisual(&mob->npc->actor, &mob->npc->drop_item, 1);
                        } else {
                            Item_AttachEquipmentVisual(
                                &mob->npc->actor,
                                &g_inventory_slots[mob->npc->stats.equipped_slots[1]],
                                1);
                        }
                    }

                    if (tmpl->equip_weapon != 0 || tmpl->equip_special != 0) {
                        if (tmpl->equip_special == 0) {
                            if ((mob->npc->drop_item.flags & 1U) == 0U ||
                                (mob->npc->drop_item.flags & MIDGARD_ITEM_FLAG_TWO_HANDED) != 0U) {
                                Item_AttachEquipmentVisual(
                                    &mob->npc->actor,
                                    &g_inventory_slots[mob->npc->stats.equipped_slots[0]],
                                    0);
                            } else {
                                Item_AttachEquipmentVisual(&mob->npc->actor, &mob->npc->drop_item, 0);
                            }
                        } else if ((mob->npc->drop_item.flags & MIDGARD_ITEM_FLAG_TWO_HANDED) == 0U) {
                            Item_AttachEquipmentVisual(
                                &mob->npc->actor,
                                &g_inventory_slots[mob->npc->stats.equipped_slots[0]],
                                0);
                        } else {
                            Item_AttachEquipmentVisual(&mob->npc->actor, &mob->npc->drop_item, 0);
                        }
                    }
                    break;
                }
            }
        }
    }
}

s32 DungeonProps_CountLivingMonsters(void)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < g_dungeon_mob_count; i++) {
        if (g_dungeon_mobs[i].active != 0) {
            count++;
        }
    }
    return count;
}

void DungeonProps_SetMonsterTransform(
    s32 mob_idx, const MidgardVec3f *pos, const MidgardVec3f *dir, const MidgardVec3f *up)
{
    MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[mob_idx];
    s32 gx;
    s32 gz;
    s32 c;

    mob->pos = *pos;
    D3drm_SetFramePosition(mob->npc->actor.root_frame, NULL, pos->x, pos->y, pos->z);
    gx = (s32)pos->x / g_dungeon_idx.tile_size + g_dungeon_idx.entry_x;
    gz = (s32)pos->z / g_dungeon_idx.tile_size + g_dungeon_idx.entry_z;
    mob->room_id = DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz);

    for (c = 0; c < MIDGARD_MAX_COLLIDERS; c++) {
        if (g_dynamic_colliders[c].frame == mob->npc->actor.root_frame) {
            g_dynamic_colliders[c].last_x = pos->x;
            g_dynamic_colliders[c].last_z = pos->z;
        }
    }

    if ((dir->x != 0.0f || dir->y != 0.0f || dir->z != 0.0f) &&
        (up->x != 0.0f || up->y != 0.0f || up->z != 0.0f)) {
        D3drm_SetFrameOrientation(
            mob->npc->actor.root_frame, NULL,
            dir->x, dir->y, dir->z, up->x, up->y, up->z);
    }
}

void DungeonProps_GetMonsterTransform(
    s32 mob_idx, MidgardVec3f *out_pos, MidgardVec3f *out_dir, MidgardVec3f *out_up)
{
    MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[mob_idx];

    if (mob->npc->actor.root_frame != NULL) {
        D3drm_GetFramePosition(mob->npc->actor.root_frame, NULL, &mob->pos);
    }
    *out_pos = mob->pos;
    D3drm_GetFrameOrientation(mob->npc->actor.root_frame, NULL, out_dir, out_up);
}

void DungeonProps_LoadFloorMonstersAndLoot(void)
{
    s32 counts[255];
    s32 loaded = 0;
    s32 total;
    s32 r;
    s32 i;
    s32 c;

    for (i = 0; i < 255; i++) {
        g_mob_template_clone_counts[i] = 0;
    }

    for (r = 0; r < g_dungeon_idx.room_count; r++) {
        for (i = 0; i < 255; i++) {
            counts[i] = 0;
        }
        for (i = 0; i < g_dungeon_mob_count; i++) {
            MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[i];
            mob->pos = mob->home_pos;
            {
                s32 gx = (s32)mob->pos.x / g_dungeon_idx.tile_size + g_dungeon_idx.entry_x;
                s32 gz = (s32)mob->pos.z / g_dungeon_idx.tile_size + g_dungeon_idx.entry_z;
                mob->room_id = DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz);
            }
            if (mob->room_id == r) {
                counts[mob->template_idx]++;
            }
            for (c = 0; c < 4; c++) {
                if (mob->room_id == g_dungeon_idx.rooms[r].neighbor_rooms[c]) {
                    counts[mob->template_idx]++;
                }
            }
        }
        for (i = 0; i < 255; i++) {
            if (g_mob_template_clone_counts[i] < counts[i]) {
                g_mob_template_clone_counts[i] = counts[i];
            }
        }
    }

    g_total_mob_clones = 0;
    for (i = 0; i < 255; i++) {
        g_total_mob_clones += g_mob_template_clone_counts[i];
    }

    total = g_dungeon_idx.room_count + g_total_mob_clones;
    Ui_DrawShadowedGdiText(0U, NULL, 0, "Now Loading...");

    for (i = 0; i < 255; i++) {
        for (c = 0; c < g_mob_template_clone_counts[i]; c++) {
            const char *anm_path = Vfs_FormatAssetPath(
                MIDGARD_ASSET_CREATURE_ANM, g_monster_templates[i].anm_name);

            DungeonProps_CreateCachedActor(&g_mob_actor_cache[i][c], anm_path);
            D3drm_SetFrameVelocity(g_mob_actor_cache[i][c].root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFramePosition(
                g_mob_actor_cache[i][c].root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -2000.0f);
            g_mob_actor_in_use[i][c] = 0;
            loaded++;
            Ui_DrawShadowedGdiText(
                0U, g_loading_label,
                (total > 0) ? ((loaded * 100) / total) : 0,
                "Now Loading...");
        }
    }

    for (i = 0; i < g_dungeon_mob_count; i++) {
        MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[i];
        const MidgardMonsterTemplateDef *tmpl = &g_monster_templates[mob->template_idx];
        s32 style_pick;

        mob->npc = &g_town_npcs[i];
        memset(mob->npc, 0, sizeof(MidgardNpcActor));
        mob->npc->struct_size = 0x4D8;
        mob->state_timer = 0;

        Player_ApplyClassStats(tmpl->class_name, &mob->npc->stats, g_dungeon_state.current_floor * 2, 1);
        style_pick = Util_NextRandomRange(tmpl->ai_style_count);
        mob->ai_behavior = tmpl->ai_styles[style_pick];

        if (Util_NextRandomRange(100) < tmpl->drop_chance_pct + g_dungeon_state.current_floor) {
            while (mob->has_drop == 0) {
                s32 tier = Util_NextRandomRange(g_player_stats.level / 10 + 1);
                s32 k;
                Item_GenerateDrop(
                    0U, (u32)(tier * (g_dungeon_state.current_floor + 1) * 10), 1, &mob->npc->drop_item);
                if (g_player_stats.profession == 3 ||
                    Util_NextRandomRange(100) < g_player_stats.luc / 2) {
                    mob->npc->drop_item.flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
                }
                for (k = 0; k < 23; k++) {
                    if (tmpl->drop_categories[k] == -1) {
                        break;
                    }
                    if ((s32)(mob->npc->drop_item.flags >> 16) == tmpl->drop_categories[k]) {
                        mob->has_drop = 1;
                    }
                }
            }
        } else if (Util_NextRandomRange(100) > tmpl->drop_chance_pct + g_dungeon_state.current_floor) {
            lstrcpyA(mob->npc->drop_item.name, "Gold");
            mob->npc->drop_item.flags = (u32)(MIDGARD_ITEM_CATEGORY_GOLD << 16);
            mob->has_drop = 1;
        }
        mob->npc->actor.root_frame = NULL;
    }

    if (g_dungeon_idx.zone_id != 11) {
        s32 extra_drops = Util_NextRandomRange(10);
        for (i = 0; i < extra_drops; i++) {
            MidgardVec3f drop_pos;
            MidgardItemSlot drop_item;
            s32 gx = 0;
            s32 gz = 0;
            s32 tier;

            for (;;) {
                gx = Util_NextRandomRange(g_dungeon_idx.grid_width);
                gz = Util_NextRandomRange(g_dungeon_idx.grid_height);
                if (DungeonLoad_FindRoomAtCell(&g_dungeon_idx, gx, gz) != 0 &&
                    g_dungeon_idx.map_cells[DungeonMesh_CellIndex(&g_dungeon_idx, gx, gz)] == 0U) {
                    break;
                }
            }
            drop_pos.x = (f32)((gx - g_dungeon_idx.entry_x) * g_dungeon_idx.tile_size +
                               (g_dungeon_idx.tile_size >> 2) +
                               Util_NextRandomRange(g_dungeon_idx.tile_size / 2));
            drop_pos.y = 0.0f;
            drop_pos.z = (f32)((gz - g_dungeon_idx.entry_z) * g_dungeon_idx.tile_size +
                               (g_dungeon_idx.tile_size >> 2) +
                               Util_NextRandomRange(g_dungeon_idx.tile_size / 2));

            tier = Util_NextRandomRange(g_player_stats.level / 10 + 1);
            Item_GenerateDrop(
                0U, (u32)((tier + 1) * (g_dungeon_state.current_floor + 1) * 10), 1, &drop_item);
            if (g_player_stats.profession == 3 ||
                Util_NextRandomRange(100) < g_player_stats.luc / 2) {
                drop_item.flags |= MIDGARD_ITEM_FLAG_IDENTIFIED;
            }
            DungeonMesh_SpawnGroundDrop(NULL, &drop_pos, &drop_item);
        }
    }
}

void DungeonProps_SpawnBossEncounter(void)
{
    s32 tmpl_idx = 0;
    s32 i;
    const MidgardMonsterTemplateDef *tmpl;
    s32 ai_pick;

    for (i = 0; i < 255; i++) {
        g_mob_template_clone_counts[i] = 0;
    }

    if (g_dungeon_idx.subzone_id == 1) {
        Ui_DrawShadowedGdiText(0U, "Dragon", 0, "Dragon");
        tmpl_idx = 9;
    } else if (g_dungeon_idx.subzone_id == 2) {
        Ui_DrawShadowedGdiText(0U, "Dragon", 0, "Dragon");
        tmpl_idx = 30;
    }

    g_dungeon_mob_count = 1;
    g_mob_template_clone_counts[tmpl_idx] = 1;
    tmpl = &g_monster_templates[tmpl_idx];

    DungeonProps_CreateCachedActor(
        &g_mob_actor_cache[tmpl_idx][0],
        Vfs_FormatAssetPath(MIDGARD_ASSET_CREATURE_ANM, tmpl->anm_name));

    g_dungeon_mobs[0].npc = &g_town_npcs[0];
    memset(&g_town_npcs[0], 0, sizeof(MidgardNpcActor));
    g_town_npcs[0].struct_size = 0x4D8;

    Player_ApplyClassStats(tmpl->class_name, &g_town_npcs[0].stats, g_dungeon_state.current_floor * 2, 1);
    ai_pick = Util_NextRandomRange(tmpl->ai_style_count);
    g_dungeon_mobs[0].ai_behavior = tmpl->ai_styles[ai_pick];
    lstrcpyA(g_town_npcs[0].stats.profession_title, tmpl->class_name);
    g_dungeon_mobs[0].has_drop = 0;
    g_dungeon_mobs[0].clone_idx = 0;

    memcpy(&g_town_npcs[0].actor, &g_mob_actor_cache[tmpl_idx][0], sizeof(MidgardPlayerActor));
    g_town_npcs[0].actor.root_frame->lpVtbl->AddMoveCallback(
        g_town_npcs[0].actor.root_frame,
        (void *)Combat_ProcessDropsAndVictory,
        &g_town_npcs[0].actor);
    D3drm_SetFramePosition(g_town_npcs[0].actor.root_frame, NULL, 0.0f, 0.1f, 100.0f);
    g_town_npcs[0].actor.anim_header = &g_town_npcs[0].stats;
    g_dungeon_mobs[0].collider_handle = DungeonLoad_RegisterDynamicCollider(
        g_town_npcs[0].actor.root_frame,
        (s32)g_town_npcs[0].actor.anm_data->collider_radius,
        0,
        0U);
}

void Dungeon_ClearFloorProps(void)
{
    s32 i;
    s32 c;

    if (g_dungeon_state.minimap_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_dungeon_state.minimap_frame);
        g_dungeon_state.minimap_frame = NULL;
    }

    for (i = 0; i < g_dungeon_mob_count; i++) {
        MidgardDungeonMobSpawn *mob = &g_dungeon_mobs[i];
        if (mob->npc->actor.root_frame != NULL) {
            mob->npc->actor.root_frame->lpVtbl->DeleteMoveCallback(
                mob->npc->actor.root_frame,
                (void *)Combat_ProcessDropsAndVictory,
                &mob->npc->actor);
            if (mob->npc->actor.weapon_attach_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&mob->npc->actor.weapon_attach_frame);
            }
            if (mob->npc->actor.shield_attach_frame != NULL) {
                D3drm_DetachAndReleaseFrame(&mob->npc->actor.shield_attach_frame);
            }
            mob->npc->actor.root_frame = NULL;
        }
    }

    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].is_player == 0 && g_dynamic_colliders[i].active != 0) {
            DungeonLoad_UnregisterDynamicCollider(i);
        }
    }

    for (i = 0; i < 32; i++) {
        for (c = 0; c < g_mob_template_clone_counts[i]; c++) {
            MidgardPlayerActor *cached = &g_mob_actor_cache[i][c];
            while (cached->weapon_attach_frame != NULL) {
                cached->weapon_attach_frame->lpVtbl->DeleteMoveCallback(
                    cached->weapon_attach_frame,
                    (void *)Combat_ProcessDropsAndVictory,
                    cached);
                D3drm_DetachAndReleaseFrame(&cached->weapon_attach_frame);
            }
            while (cached->shield_attach_frame != NULL) {
                cached->shield_attach_frame->lpVtbl->DeleteMoveCallback(
                    cached->shield_attach_frame,
                    (void *)Combat_ProcessDropsAndVictory,
                    cached);
                D3drm_DetachAndReleaseFrame(&cached->shield_attach_frame);
            }
            if (cached->root_frame != NULL) {
                Player_ReleaseActorParts(cached);
                cached->root_frame = NULL;
            }
        }
    }
}
