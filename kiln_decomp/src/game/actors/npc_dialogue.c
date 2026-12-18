/* Billboard sprite visuals and dungeon monster/boss AI steering & action state machines. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "actors/npc_dialogue.h"
#include "actors/spell_effects.h"
#include "combat/combat_core.h"
#include "dungeon/dungeon_map.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_surface.h"
#include "render/dib_alpha.h"
#include "vfs/pak_loader.h"

#define NPC_PI_RAD              3.1415927f
#define NPC_QUARTER_PI_RAD      0.7853982f
#define NPC_THREE_QUARTER_PI    2.3561945f
#define NPC_TURN_THRESHOLD_RAD  0.17453292f
#define NPC_LIGHT_QUADRATIC_ATT 0.0002f

static const MidgardBillboardPreset k_billboard_presets[11] = {
    {  0, "fp_08c.bmp",  -2.0f,  6.0f,   2.0f,  -2.0f },
    {  1, "inn%da.bmp",   0.0f,  0.0f,   0.0f,   0.0f },
    {  2, "tool%db.bmp",  0.0f,  0.0f,   0.0f,   0.0f },
    {  3, "sonic.bmp",   -2.0f,  2.0f,   2.0f,  -2.0f },
    {  4, "gas.bmp",     -2.0f,  2.0f,   2.0f,  -2.0f },
    {  4, "heart.bmp",   -2.0f,  2.0f,   2.0f,  -2.0f },
    {  5, "twinkle.bmp", -1.0f,  1.0f,   1.0f,  -1.0f },
    {  6, "thunder.bmp", -4.0f, 32.0f,   4.0f,   0.0f },
    {  7, "wisp.bmp",    -4.0f,  4.0f,   4.0f,  -4.0f },
    {  8, "cloud1.bmp",   0.0f,  0.0f, 128.0f, 128.0f },
    {  9, "cloud2.bmp",   0.0f,  0.0f, 128.0f, 128.0f }
};

static const s32 k_monster_ai_action_table[19][5] = {
    {  0,  0,  0,  0,  5 },
    {  2,  2,  2,  1,  5 },
    { 20, 20,  4,  4,  4 },
    {  0,  0, 19,  1,  5 },
    { 20, 20,  2,  1,  5 },
    {  0,  1,  2,  1, 22 },
    {  0,  0,  1,  1,  5 },
    {  0,  1,  1,  5, 22 },
    {  0, 19, 20,  1,  5 },
    {  0,  1,  1,  1,  5 },
    {  2, 19, 20,  2,  5 },
    {  0,  1,  1,  1,  5 },
    {  2,  2,  2,  1, 19 },
    { 19, 19, 19, 19, 19 },
    {  2,  2, 20,  5,  5 },
    {  1,  1,  1,  1, 24 },
    {  2,  2,  2, 20,  5 },
    { 27, 27,  4,  4,  4 },
    { 25,  1,  1, 22, 20 }
};

static s32 NpcEvent_ClassifyTargetSector(f32 yaw_rad)
{
    if (yaw_rad >= NPC_THREE_QUARTER_PI || yaw_rad <= -NPC_THREE_QUARTER_PI) {
        return 4;
    }
    if (yaw_rad > NPC_QUARTER_PI_RAD) {
        return 1;
    }
    if (yaw_rad < -NPC_QUARTER_PI_RAD) {
        return 2;
    }
    return 3;
}

static f32 NpcEvent_GetTurnSpeedRad(const MidgardPlayerActor *actor)
{
    switch (actor->body_anim_flags & 0x0FU) {
    case 0:
    case 5:
        return 1.0f / 500.0f;
    case 1:
        return (f32)actor->anm_data->move_speeds_ms[2] / 500.0f;
    case 2:
        return (f32)actor->anm_data->move_speeds_ms[3] / 500.0f;
    case 4:
        return (f32)actor->anm_data->spin_speed_ms / 500.0f;
    default:
        return 0.0f;
    }
}

void NpcEvent_TransformWorldToScreen(
    M_IDirect3DRMFrame *frame, MidgardVec4f *out_proj, f32 x, f32 y, f32 z)
{
    MidgardVec3f local_pt;
    MidgardVec3f world_pt;

    local_pt.x = x;
    local_pt.y = y;
    local_pt.z = z;
    frame->lpVtbl->Transform(frame, &world_pt, &local_pt);
    g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, out_proj, &world_pt);
    out_proj->x /= out_proj->w;
    out_proj->y /= out_proj->w;
    out_proj->z /= out_proj->w;
    out_proj->w = 1.0f;
}

void NpcEvent_BuildSpriteVertex(
    M_IDirect3DRMFrame *frame, M_SCREEN_QUAD_VERTEX *out_vert,
    f32 x, f32 y, f32 z, u32 color, u32 specular, f32 u, f32 v)
{
    MidgardVec3f local_pt;
    MidgardVec3f world_pt;
    MidgardVec3f cam_pos;

    local_pt.x = x;
    local_pt.y = y;
    local_pt.z = z;
    frame->lpVtbl->Transform(frame, &world_pt, &local_pt);
    D3drm_GetFramePosition(g_render_ctx.camera_frame, NULL, &cam_pos);
    out_vert->x = world_pt.x - cam_pos.x;
    out_vert->y = world_pt.y - cam_pos.y;
    out_vert->z = world_pt.z - cam_pos.z;
    out_vert->color = color;
    out_vert->specular = specular;
    out_vert->u = u;
    out_vert->v = v;
}

void *Npc_LoadPortraitSurface(void *out_frame, void *parent_frame, s32 portrait_id)
{
    M_IDirect3DRMFrame *local_frame = NULL;
    M_IDirect3DRMFrame **frame_ref = (out_frame != NULL) ? out_frame : &local_frame;
    M_IDirect3DRMFrame *parent = parent_frame;
    const MidgardBillboardPreset *preset = &k_billboard_presets[portrait_id];
    MidgardBillboardSpriteNode *node = LocalAlloc(0x40U, sizeof(MidgardBillboardSpriteNode));
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;
    M_HBITMAP bmp = NULL;
    M_RECT dims;
    char bmp_name[80];
    const char *full_path;

    if (node != NULL &&
        (*frame_ref != NULL || D3drm_CreateFrame(frame_ref, NULL) == 0) &&
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)NpcEvent_BillboardMoveCallback, node) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)NpcEvent_BillboardSelfDestroyCb, node) == 0 &&
        D3drm_CreateUserVisual((void *)SpellFx_DrawSpriteQuad, node, &vis_ptr) == 0) {
        wsprintfA(bmp_name, preset->bmp_fmt, g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(MIDGARD_ASSET_BITMAP, bmp_name, &dims);
        bmp = Gfx_LoadBitmapResOrFile(full_path, &dims);
        if (bmp != NULL) {
            node->bmp_width = dims.right;
            node->bmp_height = dims.bottom;
            DeleteObject(bmp);

            vis = vis_ptr;
            (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
            if (vis->lpVtbl->Release(vis) == 0U) {
                vis_ptr = NULL;
            }

            node->kind = preset->kind;
            node->owner_frame = *frame_ref;
            node->parent_frame = parent;
            node->elapsed_s = 0.0f;
            node->x_min = preset->x_min;
            node->y_min = preset->y_min;
            node->x_max = preset->x_max;
            node->y_max = preset->y_max;

            if (g_sprite_tex_refcounts[node->kind] == 0) {
                if (Dib_LoadBitmapResource(
                        &g_sprite_tex_holders[node->kind], g_render_ctx.d3d_device,
                        Vfs_FormatAssetPath(MIDGARD_ASSET_BITMAP, bmp_name)) == 0U) {
                    LocalFree(node);
                    return NULL;
                }
            }
            node->tex_handle = NpcEvent_GetD3dTextureHandle(&g_sprite_tex_holders[node->kind]);
            g_sprite_tex_refcounts[node->kind]++;

            switch (node->kind) {
            case 0:
                D3drm_AddFrameLight(*frame_ref, 1U, 1.0f, 1.0f, 1.0f, &node->light);
                if (node->light != NULL) {
                    node->light->lpVtbl->SetQuadraticAttenuation(
                        node->light, NPC_LIGHT_QUADRATIC_ATT);
                }
                break;
            case 5:
                node->frame_counter = 16;
                break;
            case 8:
            case 9:
                D3drm_SetFramePosition(*frame_ref, NULL, 0.0f, 0.0f, -node->y_max);
                break;
            default:
                break;
            }

            if (parent != NULL) {
                if (parent->lpVtbl->AddDestroyCallback(
                        parent, (void *)NpcEvent_BillboardParentDestroyCb, node) == 0) {
                    D3drm_GetFramePosition(*frame_ref, parent, &node->pos);
                    D3drm_GetFrameOrientation(*frame_ref, parent, &node->dir, &node->up);
                    return node;
                }
            } else {
                return node;
            }
        }
    }

    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    if (node != NULL) {
        LocalFree(node);
    }
    return NULL;
}

void NpcEvent_BillboardMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardBillboardSpriteNode *node = ctx;
    MidgardVec3f pos;

    node->elapsed_s += delta_s;
    switch (node->kind) {
    case 0:
        if (node->light != NULL) {
            u32 flicker = (u32)(Util_NextRandomRange(64) + 192);
            node->light->lpVtbl->SetColor(
                node->light, (flicker << 8) | 0x00FF0040U);
        }
        D3drm_GetFramePosition(g_render_ctx.camera_frame, frame, &pos);
        D3drm_SetFrameOrientation(frame, frame, -pos.x, 0.0f, -pos.z, 0.0f, 1.0f, 0.0f);
        break;
    case 3:
        node->frame_counter = (s32)node->elapsed_s;
        if ((u32)node->frame_counter > 15U) {
            M_IDirect3DRMFrame *dead_f = frame;
            D3drm_DetachAndReleaseFrame(&dead_f);
        }
        break;
    case 4:
        D3drm_GetFramePosition(g_render_ctx.camera_frame, frame, &pos);
        D3drm_SetFrameOrientation(frame, frame, pos.x, 0.0f, pos.z, 0.0f, 1.0f, 0.0f);
        break;
    case 5:
        D3drm_GetFramePosition(node->parent_frame, NULL, &pos);
        D3drm_SetFramePosition(frame, NULL, pos.x, pos.y, pos.z);
        D3drm_LookAtFrame(frame, g_render_ctx.camera_frame, NULL);
        if ((u32)node->frame_counter > 15U &&
            Util_NextRandomRange((s32)node->elapsed_s + 1) > 400) {
            node->frame_counter = 0;
            node->elapsed_s = 0.0f;
        }
        break;
    case 6:
        node->frame_counter = (s32)node->elapsed_s;
        if ((u32)node->frame_counter > 3U) {
            M_IDirect3DRMFrame *dead_f = frame;
            D3drm_DetachAndReleaseFrame(&dead_f);
        }
        D3drm_GetFramePosition(g_render_ctx.camera_frame, frame, &pos);
        D3drm_SetFrameOrientation(frame, frame, -pos.x, 0.0f, -pos.z, 0.0f, 1.0f, 0.0f);
        break;
    case 7:
        D3drm_GetFramePosition(node->parent_frame, NULL, &pos);
        D3drm_SetFramePosition(frame, NULL, pos.x, pos.y, pos.z);
        D3drm_LookAtFrame(frame, g_render_ctx.camera_frame, NULL);
        break;
    case 8:
    case 9:
        D3drm_GetFramePosition(g_app_state.player_cam_frame, frame, &pos);
        if (node->y_max + node->y_max < pos.z) {
            D3drm_GetFramePosition(frame, NULL, &pos);
            D3drm_SetFramePosition(frame, NULL, pos.x, pos.y, pos.z + node->y_max);
        }
        break;
    default:
        break;
    }
}

void NpcEvent_BillboardParentDestroyCb(void *obj, void *ctx)
{
    MidgardBillboardSpriteNode *node = ctx;
    M_IDirect3DRMFrame *owner = node->owner_frame;

    (void)obj;
    owner->lpVtbl->DeleteMoveCallback(owner, (void *)NpcEvent_BillboardMoveCallback, node);
    node->parent_frame = NULL;
    D3drm_DetachAndReleaseFrame(&owner);
}

void NpcEvent_BillboardSelfDestroyCb(void *obj, void *ctx)
{
    MidgardBillboardSpriteNode *node = ctx;

    (void)obj;
    if (node->parent_frame != NULL) {
        node->parent_frame->lpVtbl->DeleteDestroyCallback(
            node->parent_frame, (void *)NpcEvent_BillboardParentDestroyCb, node);
    }
    g_sprite_tex_refcounts[node->kind]--;
    if (g_sprite_tex_refcounts[node->kind] == 0) {
        Dib_ReleaseTextureHolder(&g_sprite_tex_holders[node->kind]);
    }
    LocalFree(node);
}

void *NpcEvent_ClearQuadHelper(MidgardD3dTextureHolder *holder)
{
    holder->vid_surface = NULL;
    holder->sys_surface = NULL;
    holder->palette = NULL;
    holder->tex_handle = 0U;
    return holder;
}

void NpcEvent_RepeatCallback(void *array_base, u32 elem_size, s32 count, void (*cb)(void *elem))
{
    u8 *cursor = array_base;
    while (--count >= 0) {
        cb(cursor);
        cursor += elem_size;
    }
}

u32 NpcEvent_GetD3dTextureHandle(MidgardD3dTextureHolder *holder)
{
    return holder->tex_handle;
}

void NpcEvent_UpdateBossMonsterAi(MidgardNpcActor *npc)
{
    MidgardPlayerActor *actor = &npc->actor;
    u32 move_mode = actor->body_anim_flags & 0x0FU;
    MidgardVec3f player_pos;
    MidgardVec3f npc_pos;
    MidgardVec3f diff;
    MidgardVec3f rel;
    f32 half_dist;
    f32 target_yaw;
    s32 sector;

    D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    if (actor->action_locked_flag != 0) {
        return;
    }

    if (actor->current_anim_id == 5 || actor->current_anim_id == 4) {
        move_mode = 2U;
    }

    D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
    D3drm_GetFramePosition(actor->root_frame, NULL, &npc_pos);
    D3DRMVectorSubtract(&diff, &player_pos, &npc_pos);
    half_dist = (f32)sqrt((f64)(diff.z * diff.z + diff.x * diff.x)) * 0.5f;
    D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &rel);
    target_yaw = (f32)atan2((f64)rel.x, (f64)rel.z);
    sector = NpcEvent_ClassifyTargetSector(target_yaw);

    if (sector == 4 && g_boss_knockback_active == 0) {
        actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, NPC_PI_RAD);
        Combat_InitEncounterState(actor, 10, 0.0f);
        actor->action_locked_flag = 1;
        return;
    }

    if (sector == 4 && half_dist < 50.0f && half_dist > 20.0f &&
        g_boss_knockback_active != 0 && move_mode != 0U) {
        g_boss_knockback_active = 0;
        D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        g_player_actor.interaction_lock = 0;
        actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 8U;
        Combat_InitEncounterState(actor, 0x48, 0.0f);
        actor->action_locked_flag = 1;
        return;
    }

    if (sector == 3 && half_dist < 50.0f && half_dist > 20.0f && g_boss_knockback_active == 0) {
        g_boss_knockback_active = 0;
        D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        g_player_actor.interaction_lock = 0;
        actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 8U;
        Combat_InitEncounterState(actor, 0x44, 0.0f);
        actor->action_locked_flag = 1;
        return;
    }

    if (sector == 3 && half_dist < 50.0f && g_boss_knockback_active == 0) {
        if (Util_NextRandomRange(5) == 0) {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            Combat_InitEncounterState(actor, 0, 0.0f);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 5U;
            Combat_InitEncounterState(actor, 0x30, 0.0f);
            actor->action_locked_flag = 1;
        } else {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            g_player_actor.interaction_lock = 0;
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 8U;
            Combat_InitEncounterState(actor, 0x4C, 0.0f);
            actor->action_locked_flag = 1;
        }
        return;
    }

    if (target_yaw < -NPC_TURN_THRESHOLD_RAD) {
        D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0005f);
        actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x20000U;
    } else if (target_yaw > NPC_TURN_THRESHOLD_RAD) {
        actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x10000U;
    } else {
        actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
    }

    if (half_dist < 50.0f && sector == 3) {
        if (g_boss_knockback_active == 0) {
            s32 next_anim = (move_mode == 0U) ? 1 : 2;
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 2U;
            actor->next_idle_anim = 2;
            if (actor->current_anim_id != next_anim) {
                Combat_InitEncounterState(actor, next_anim, 0.0f);
            }
        } else {
            g_boss_knockback_active = 0;
            Combat_InitEncounterState(actor, 5, 0.0f);
            actor->action_locked_flag = 1;
        }
    } else if (move_mode != 2U) {
        if (g_boss_knockback_active == 0) {
            s32 next_anim = (move_mode == 0U) ? 4 : 5;
            g_boss_knockback_active = 1;
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 2U;
            if (actor->current_anim_id != next_anim) {
                Combat_InitEncounterState(actor, next_anim, 0.0f);
            }
            actor->next_idle_anim = 5;
        } else {
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 2U;
            Combat_InitEncounterState(actor, 6, 0.0f);
        }
    }
}

u32 NpcEvent_SelectMonsterAiAction(MidgardNpcActor *npc, s32 ai_behavior)
{
    MidgardPlayerActor *actor = &npc->actor;
    MidgardVec3f player_pos;
    MidgardVec3f npc_pos;
    MidgardVec3f diff;
    MidgardVec3f ray_hit;
    f32 dist;
    u32 action;

    D3drm_SetFrameRotation(npc->actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    if (actor->action_locked_flag != 0) {
        return 0U;
    }
    if (ai_behavior == 14) {
        NpcEvent_UpdateBossMonsterAi(npc);
        return 0U;
    }

    D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
    D3drm_GetFramePosition(actor->root_frame, NULL, &npc_pos);
    D3DRMVectorSubtract(&diff, &player_pos, &npc_pos);
    dist = (f32)sqrt((f64)((player_pos.z - npc_pos.z) * (player_pos.z - npc_pos.z) +
                           (player_pos.x - npc_pos.x) * (player_pos.x - npc_pos.x)));

    if (dist > 240.0f) {
        action = (u32)k_monster_ai_action_table[ai_behavior][0];
    } else if (dist > 150.0f) {
        action = (u32)k_monster_ai_action_table[ai_behavior][1];
    } else if (dist > 50.0f) {
        action = (u32)k_monster_ai_action_table[ai_behavior][2];
    } else if (dist > 20.0f) {
        action = (u32)k_monster_ai_action_table[ai_behavior][3];
    } else {
        action = (u32)k_monster_ai_action_table[ai_behavior][4];
    }

    D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &diff);
    if (diff.x < 3.0f && diff.x > -3.0f && diff.z < 0.0f) {
        action = 100U;
    }

    player_pos.y = 10.0f;
    npc_pos.y = 10.0f;
    switch (action) {
    case 4U:
        break;
    case 5U:
    case 22U:
        dist = dist / 5.0f;
        if (dist < 0.0f) {
            dist = 0.0f;
        }
        D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &diff);
        if ((diff.x >= 3.0f || diff.x <= -3.0f || diff.z <= 0.0f) &&
            Util_NextRandomRange((s32)dist) != 0) {
            action = 1U;
        } else if (diff.x >= 3.0f || diff.x <= -3.0f || diff.z <= 0.0f) {
            action = 19U;
        }
        break;
    case 20U:
    case 25U:
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &npc_pos);
        D3drm_GetFramePosition(actor->root_frame, NULL, &player_pos);
        if (DungeonMap_ClipMovementRay(&g_dungeon_idx, &player_pos, &npc_pos, &ray_hit, 0) != 0U) {
            action = 0U;
        } else if (Util_NextRandomRange(10) != 0) {
            action = 19U;
        } else {
            D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &diff);
            if (diff.x >= 3.0f || diff.x <= -3.0f || diff.z <= 0.0f) {
                action = 19U;
            }
        }
        break;
    default:
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &npc_pos);
        D3drm_GetFramePosition(actor->root_frame, NULL, &player_pos);
        if (DungeonMap_ClipMovementRay(&g_dungeon_idx, &player_pos, &npc_pos, &ray_hit, 1) != 0U) {
            action = 23U;
        }
        break;
    }
    return action;
}

void Npc_UpdateDungeonMonsterAi(void *npc_actor, s32 ai_behavior, const MidgardVec3f *home_pos)
{
    MidgardNpcActor *npc = npc_actor;
    MidgardPlayerActor *actor = &npc->actor;
    u32 cur_mode = actor->body_anim_flags;
    u32 action;
    s32 collider_slot = -1;
    s32 i;
    f32 turn_speed;
    MidgardVec3f rel;

    if (actor->root_frame == NULL || actor->anm_data == NULL) {
        return;
    }

    D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    action = NpcEvent_SelectMonsterAiAction(npc, ai_behavior);
    if (actor->action_locked_flag != 0) {
        return;
    }

    if (action == 22U) {
        action = (Util_NextRandomRange(5) == 0) ? 20U : 5U;
    }
    if (action == 26U) {
        action = (Util_NextRandomRange(5) == 0) ? 20U : 24U;
    }
    if (action == 27U) {
        action = (Util_NextRandomRange(5) == 0) ? 25U : 20U;
    }
    if ((action == 20U || action == 25U) && Util_NextRandomRange(5) != 0) {
        action = 1U;
    }

    for (i = 0; i < MIDGARD_MAX_COLLIDERS; i++) {
        if (g_dynamic_colliders[i].frame == actor->root_frame) {
            collider_slot = i;
            break;
        }
    }
    if (collider_slot < 0) {
        return;
    }

    g_dungeon_mobs[g_dynamic_colliders[collider_slot].mob_idx].engaged_flag = 1;
    turn_speed = NpcEvent_GetTurnSpeedRad(actor);

    if (action == 23U) {
        M_IDirect3DRMFrame *home_frame = NULL;
        f32 home_yaw;
        u32 move_mode;

        D3drm_CreateFrame(&home_frame, NULL);
        D3drm_SetFramePosition(home_frame, NULL, home_pos->x, 0.1f, home_pos->z);
        D3drm_GetFramePosition(home_frame, actor->root_frame, &rel);
        D3drm_DetachAndReleaseFrame(&home_frame);
        home_yaw = (f32)atan2((f64)rel.x, (f64)rel.z);
        if (home_yaw < -NPC_TURN_THRESHOLD_RAD) {
            D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, -turn_speed);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x20000U;
        } else if (home_yaw > NPC_TURN_THRESHOLD_RAD) {
            D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, turn_speed);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x10000U;
        } else {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, home_yaw);
        }

        if (cur_mode != 1U) {
            move_mode = actor->body_anim_flags & 0x0FU;
            if (move_mode != 1U) {
                s32 target_anim = (move_mode == 0U) ? 1 : 2;
                actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 1U;
                if (actor->current_anim_id != target_anim) {
                    Combat_InitEncounterState(actor, target_anim, 0.0f);
                }
            }
        }
        return;
    }

    D3drm_GetFramePosition(g_player_actor.root_frame, actor->root_frame, &rel);
    {
        f32 target_yaw = (f32)atan2((f64)rel.x, (f64)rel.z);

        if (action == 0U) {
            if ((actor->body_anim_flags & 0xF0000U) != 0U) {
                D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0.0f);
                if ((actor->body_anim_flags & 0x0FU) == 0U &&
                    actor->next_idle_anim == actor->current_anim_id) {
                    Combat_InitEncounterState(actor, 0, 0.0f);
                }
                actor->body_anim_flags &= 0xFFF0FFFFU;
            }
        } else if (target_yaw < -NPC_TURN_THRESHOLD_RAD) {
            D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, -turn_speed);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x20000U;
        } else if (target_yaw > NPC_TURN_THRESHOLD_RAD) {
            D3drm_SetFrameRotation(actor->root_frame, NULL, 0.0f, 1.0f, 0.0f, turn_speed);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFF0FFFFU) | 0x10000U;
        } else {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
        }

        if (cur_mode == action) {
            return;
        }

        if (action == 24U) {
            actor->active_buff_flag = 1;
            actor->action_locked_flag = 1;
            Combat_TriggerCounterAttack(actor);
        } else if (action == 5U) {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            Combat_InitEncounterState(actor, 0, 0.0f);
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 5U;
            Combat_InitEncounterState(actor, 0x30, 0.0f);
            actor->action_locked_flag = 1;
        } else if (action == 20U) {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            g_player_actor.interaction_lock = 0;
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 8U;
            Combat_InitEncounterState(actor, 0x44, 0.0f);
            actor->action_locked_flag = 1;
        } else if (action == 100U || action == 25U) {
            actor->root_frame->lpVtbl->AddRotation(actor->root_frame, 1U, 0.0f, 1.0f, 0.0f, target_yaw);
            D3drm_SetFrameVelocity(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            g_player_actor.interaction_lock = 0;
            actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 8U;
            Combat_InitEncounterState(actor, 0x48, 0.0f);
            actor->action_locked_flag = 1;
        } else {
            u32 move_mode = actor->body_anim_flags & 0x0FU;
            if (action == 1U || action == 2U) {
                if (move_mode != action) {
                    s32 target_anim = (move_mode == 0U)
                                      ? ((action != 2U) ? 1 : 4)
                                      : ((action != 2U) ? 2 : 5);
                    actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | action;
                    if (actor->current_anim_id != target_anim) {
                        Combat_InitEncounterState(actor, target_anim, 0.0f);
                    }
                }
            } else if (action == 4U) {
                if (move_mode != 4U) {
                    actor->body_anim_flags = (actor->body_anim_flags & 0xFFFFFFF0U) | 4U;
                    if (actor->current_anim_id != 8 && actor->current_anim_id != 7) {
                        Combat_InitEncounterState(actor, 7, 0.0f);
                    }
                }
            } else if (move_mode == 1U || move_mode == 2U || move_mode == 4U) {
                actor->body_anim_flags &= 0xFFFFFFF0U;
                if (move_mode == 1U) {
                    actor->next_idle_anim = 3;
                } else if (move_mode == 2U) {
                    actor->next_idle_anim = 6;
                } else {
                    actor->next_idle_anim = 9;
                }
            }
        }
    }
}
