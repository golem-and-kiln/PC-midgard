/* Particle burst callbacks, actor shadow discs, ribbon beams, gradient gauges, and billboard quad rendering. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "actors/actor_ai.h"
#include "actors/npc_dialogue.h"
#include "actors/spell_effects.h"
#include "render/d3drm_scene.h"

#define SPELL_FX_PI_RAD         3.1415927f
#define SPELL_FX_HALF_PI_RAD    1.5707964f

static const MidgardVec3f k_shadow_disc_ring[10] = {
    {  0.0f,       0.0f,  0.0f       },
    {  1.0f,       0.0f,  0.0f       },
    {  0.7071068f, 0.0f, -0.7071068f },
    {  0.0f,       0.0f, -1.0f       },
    { -0.7071068f, 0.0f, -0.7071068f },
    { -1.0f,       0.0f,  0.0f       },
    { -0.7071068f, 0.0f,  0.7071068f },
    {  0.0f,       0.0f,  1.0f       },
    {  0.7071068f, 0.0f,  0.7071068f },
    {  1.0f,       0.0f,  0.0f       }
};

static const MidgardRibbonPreset k_ribbon_presets[2] = {
    { 1, 0xFFFFFFFFU, 0x000000FFU, 0.0f, 3.0f },
    { 0, 0xFFFFFFFFU, 0x000000FFU, 10.0f, 2.0f }
};

static void SpellFx_SetScreenVertex(
    M_SCREEN_QUAD_VERTEX *v, f32 x, f32 y, f32 z, f32 rhw,
    u32 color, f32 u_coord, f32 v_coord)
{
    v->x = x;
    v->y = y;
    v->z = z;
    v->rhw = rhw;
    v->color = color;
    v->specular = 0U;
    v->u = u_coord;
    v->v = v_coord;
}

static void SpellFx_SetClippedDiscVertex(
    M_SCREEN_QUAD_VERTEX *v, const MidgardVec4f *proj, u32 color)
{
    v->x = proj->x / proj->w;
    v->y = proj->y / proj->w;
    v->z = proj->z / proj->w;
    v->rhw = 1.0f;
    v->color = color;
    v->specular = 0U;
    v->u = 0.0f;
    v->v = 0.0f;
}

u32 SpellFx_ParticleBurstVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardParticleBurstNode *burst = ctx;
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

    for (i = 0; i < 16; i++) {
        if (burst->particles[i].ref_frame != NULL) {
            Actor_SubmitParticleBillboard(&burst->particles[i]);
            Actor_SubmitParticleBillboard(&burst->particles[i]);
        }
    }
    return 0U;
}

void SpellFx_ParticleBurstMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardParticleBurstNode *burst = ctx;
    M_IDirect3DRMFrame *self_frame = frame;
    f32 step_sq;
    f32 glow_alpha;
    f32 div_val;
    s32 alive_count;
    s32 i;

    if (delta_s == 0.0f) {
        return;
    }

    burst->elapsed_s += delta_s;
    step_sq = (burst->elapsed_s * burst->elapsed_s) / 16.0f;
    if (step_sq < 1.0f) {
        step_sq = 1.0f;
    }
    if (step_sq > 255.0f) {
        step_sq = 255.0f;
    }
    glow_alpha = step_sq;

    if (burst->light != NULL) {
        u32 light_col = Actor_BlendColorChannels(
            burst->color_light, 0U, (glow_alpha / 255.0f) / 2.0f);
        burst->light->lpVtbl->SetColor(burst->light, light_col & 0x00FFFFFFU);
    }

    if (burst->additive_flag != 0) {
        MidgardParticleBillboardNode *center = &burst->particles[0];
        s32 tick;

        center->color_inner = Actor_BlendColorChannels(
            burst->color_inner, burst->color_outer, glow_alpha / 255.0f);
        center->color_outer = Actor_BlendColorChannels(
            burst->color_outer, 0U, glow_alpha / 255.0f);
        for (tick = 0; (f32)tick < delta_s; tick++) {
            center->size_a += (burst->life_s - center->size_a) / 40.0f;
        }
    }

    div_val = (burst->additive_flag != 0) ? 32.0f : 16.0f;
    step_sq = (burst->elapsed_s * burst->elapsed_s) / div_val;
    if (step_sq < 1.0f) {
        step_sq = 1.0f;
    }
    if (step_sq > 255.0f) {
        step_sq = 255.0f;
    }
    glow_alpha = step_sq;

    alive_count = 0;
    for (i = 1; i < 16; i++) {
        MidgardParticleBillboardNode *p = &burst->particles[i];
        f32 size_div = glow_alpha / 100.0f;

        p->color_inner = Actor_BlendColorChannels(
            burst->color_inner, burst->color_outer, glow_alpha / 255.0f);
        p->color_outer = Actor_BlendColorChannels(
            burst->color_outer, 0U, glow_alpha / 255.0f);
        if (size_div < 1.0f) {
            size_div = 1.0f;
        }
        p->size_a = burst->size_val / size_div;

        if (p->color_outer != 0U) {
            MidgardVec3f diff;
            MidgardVec3f cur_pos = p->local_pos;
            f32 scale_div = 40.0f / delta_s;

            if (scale_div < 1.0f) {
                scale_div = 1.0f;
            }
            D3DRMVectorSubtract(&diff, &burst->velocities[i], &p->local_pos);
            diff.x /= scale_div;
            diff.y /= scale_div;
            diff.z /= scale_div;
            D3DRMVectorAdd(&p->local_pos, &cur_pos, &diff);
            alive_count++;
        }
    }

    if (alive_count == 0) {
        D3drm_DetachAndReleaseFrame(&self_frame);
    }
}

void SpellFx_ParticleBurstDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

u32 SpellFx_CreateActorShadowVisual(void *out_vis, void *actor_slot)
{
    M_IDirect3DRMFrame **frame_ref = out_vis;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;

    if (*frame_ref == NULL && D3drm_CreateFrame(frame_ref, NULL) != 0) {
        return 0U;
    }
    if ((*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_ActorShadowMoveCb, actor_slot) == 0 &&
        D3drm_CreateUserVisual(
            (void *)SpellFx_ActorShadowVisualCb, actor_slot, &vis_ptr) == 0) {
        vis = vis_ptr;
        (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
        vis->lpVtbl->Release(vis);
        return 1U;
    }

    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    return 0U;
}

u32 SpellFx_ActorShadowVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardPlayerActor *actor = ctx;
    MidgardVec3f shadow_pos;
    u32 center_color = 0xFF000000U;
    u32 rim_color = 0U;
    s32 saved_blend;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1 ||
        actor->body_frame == NULL ||
        actor->bust_frame == NULL ||
        actor->anm_data == NULL ||
        actor->anm_data->collider_radius == 0U) {
        return 0U;
    }

    saved_blend = g_d3d_alpha_blend_mode;
    if (saved_blend == 1) {
        center_color = 0x80000000U;
        rim_color = 0x80000000U;
    }

    D3drm_GetFramePosition(actor->body_frame, NULL, &shadow_pos);
    g_d3d_alpha_blend_mode = 0;
    SpellFx_RenderProjectedDisc(
        shadow_pos.x, shadow_pos.y, shadow_pos.z,
        (f32)actor->anm_data->collider_radius, center_color, rim_color, 0);
    g_d3d_alpha_blend_mode = saved_blend;
    return 0U;
}

void SpellFx_RenderProjectedDisc(
    f32 cx, f32 cy, f32 cz, f32 radius, u32 center_color, u32 rim_color, s32 textured)
{
    M_SCREEN_QUAD_VERTEX verts[10];
    MidgardVec4f proj;
    MidgardVec3f world_pt;
    s32 i;

    for (i = 0; i < 10; i++) {
        world_pt.x = radius * k_shadow_disc_ring[i].x + cx;
        world_pt.y = cy + k_shadow_disc_ring[i].y;
        world_pt.z = radius * k_shadow_disc_ring[i].z + cz;
        g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj, &world_pt);
        if (proj.z < 0.0f || proj.w <= proj.z) {
            return;
        }
        SpellFx_SetClippedDiscVertex(
            &verts[i], &proj, (i == 0) ? center_color : rim_color);
    }

    Actor_SubmitScreenQuadStrip(verts, 10, 6, textured, 0, 0);
}

void SpellFx_ActorShadowMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardPlayerActor *actor = ctx;

    (void)delta_s;
    D3drm_SetFramePosition(frame, actor->body_frame, 0.0f, 0.0f, 0.0f);
}

u32 SpellFx_AttachRibbonTrail(
    void *target_frame_out, void *trail_params, u32 width_or_flags,
    f32 lifetime_s, f32 p5, f32 p6, f32 p7, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = target_frame_out;
    M_IDirect3DRMFrame *ref_frame = trail_params;
    const MidgardRibbonPreset *preset = &k_ribbon_presets[preset_id];
    MidgardRibbonTrailNode *node = LocalAlloc(0x40U, sizeof(MidgardRibbonTrailNode));
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;

    if (node == NULL) {
        return 0U;
    }

    if ((*frame_ref == NULL && D3drm_CreateFrame(frame_ref, NULL) != 0) ||
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_RibbonTrailMoveCb, node) != 0 ||
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_RibbonTrailDestroyCb, node) != 0) {
        LocalFree(node);
        return 0U;
    }

    node->mode = preset->mode;
    node->ref_frame = ref_frame;
    memcpy(&node->offset_x, &width_or_flags, sizeof(f32));
    node->offset_y = lifetime_s;
    node->offset_z = p5;
    node->rot_y = p6;
    node->rot_x = p7;

    if (D3drm_AddFrameLight(*frame_ref, 1U, 0.0f, 0.0f, 0.0f, &node->light) == 0) {
        node->light->lpVtbl->SetColor(node->light, preset->color_inner & 0x00FFFFFFU);
        node->light->lpVtbl->SetQuadraticAttenuation(node->light, 0.0001f);
    }

    node->billboard.ref_frame = *frame_ref;
    node->billboard.color_inner = preset->color_inner;
    node->billboard.color_outer = preset->color_outer;
    node->billboard.size_a = preset->beam_width;

    if (D3drm_CreateUserVisual(
            (void *)SpellFx_RibbonTrailVisualCb, node, &vis_ptr) != 0) {
        LocalFree(node);
        return 0U;
    }

    vis = vis_ptr;
    (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
    vis->lpVtbl->Release(vis);

    if (node->mode == 0) {
        void *head_vis = NULL;
        void *core_vis = NULL;
        if (ActorAi_CreateParticleBillboard(
                &head_vis, *frame_ref, node->billboard.size_a * 4.0f,
                node->billboard.color_inner, node->billboard.color_outer,
                preset->z_bias) == 0U) {
            return 0U;
        }
        vis = head_vis;
        (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
        vis->lpVtbl->Release(vis);

        if (ActorAi_CreateParticleBillboard(
                &core_vis, *frame_ref, node->billboard.size_a,
                node->billboard.color_inner, node->billboard.color_outer, 0.0f) == 0U) {
            return 0U;
        }
        vis = core_vis;
        (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
        vis->lpVtbl->Release(vis);
    }

    return 1U;
}

u32 SpellFx_RibbonTrailVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardRibbonTrailNode *node = ctx;
    MidgardParticleBillboardNode *bb = &node->billboard;
    MidgardVec3f origin_pos;
    MidgardVec3f tip_pos;
    MidgardVec3f ray_dir;
    MidgardVec3f ray_ref = { 0.0f, 0.0f, 300.0f };
    MidgardVec4f clip_start;
    MidgardVec4f clip_end;
    MidgardVec3f screen_start;
    MidgardVec3f screen_end;
    M_SCREEN_QUAD_VERTEX beam_verts[6];
    u32 col_start;
    u32 col_center;
    u32 col_edge;
    u32 col_tip;
    f32 w_start;
    f32 w_end;
    f32 beam_angle;
    f32 perp_plus;
    f32 perp_minus;
    s32 swapped;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1) {
        return 0U;
    }

    if (g_d3d_alpha_blend_mode == 1) {
        col_center = Actor_BlendColorChannels(bb->color_inner, bb->color_outer, 0.5f);
        col_edge = 0U;
        col_tip = 0U;
    } else {
        col_center = bb->color_inner;
        col_edge = bb->color_outer;
        col_tip = bb->color_outer;
    }
    col_start = col_center;

    D3drm_GetFramePosition(bb->ref_frame, NULL, &origin_pos);
    w_start = ActorAi_MeasureBillboardScreenRadius(bb->size_a, &origin_pos);
    g_render_ctx.viewport->lpVtbl->Transform(
        g_render_ctx.viewport, &clip_start, &origin_pos);

    bb->ref_frame->lpVtbl->Transform(bb->ref_frame, &tip_pos, &ray_ref);
    D3DRMVectorSubtract(&ray_dir, &origin_pos, &tip_pos);
    if (node->mode == 0 && ray_dir.y > 0.0f) {
        tip_pos.x = origin_pos.x - (ray_dir.x * origin_pos.y) / ray_dir.y;
        tip_pos.y = 0.1f;
        tip_pos.z = origin_pos.z - (ray_dir.z * origin_pos.y) / ray_dir.y;
    }

    w_end = ActorAi_MeasureBillboardScreenRadius(bb->size_a, &tip_pos);
    g_render_ctx.viewport->lpVtbl->Transform(
        g_render_ctx.viewport, &clip_end, &tip_pos);

    if (clip_start.z < 0.0f && clip_end.z < 0.0f) {
        return 0U;
    }

    swapped = SpellFx_ClipBeamSegmentNearZ(
        &screen_start, &screen_end, &w_start, &w_end,
        &clip_start.x, &clip_end.x);
    if (node->mode != 0) {
        if (swapped == 0) {
            col_start = bb->color_outer;
        } else {
            col_center = bb->color_outer;
        }
    }

    beam_angle = (f32)atan2(
        (double)(screen_start.y - screen_end.y),
        (double)(screen_end.x - screen_start.x));
    perp_plus = beam_angle + SPELL_FX_HALF_PI_RAD;
    perp_minus = beam_angle - SPELL_FX_HALF_PI_RAD;

    SpellFx_SetScreenVertex(
        &beam_verts[0], screen_start.x, screen_start.y, screen_start.z, 1.0f,
        col_center, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &beam_verts[1],
        screen_start.x + (f32)cos((double)perp_plus) * w_start,
        screen_start.y - (f32)sin((double)perp_plus) * w_start,
        screen_start.z, 1.0f, col_edge, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &beam_verts[2],
        screen_end.x + (f32)cos((double)perp_plus) * w_end,
        screen_end.y - (f32)sin((double)perp_plus) * w_end,
        screen_end.z, 1.0f, col_tip, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &beam_verts[3], screen_end.x, screen_end.y, screen_end.z, 1.0f,
        col_start, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &beam_verts[4],
        screen_end.x + (f32)cos((double)perp_minus) * w_end,
        screen_end.y - (f32)sin((double)perp_minus) * w_end,
        screen_end.z, 1.0f, col_tip, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &beam_verts[5],
        screen_start.x + (f32)cos((double)perp_minus) * w_start,
        screen_start.y - (f32)sin((double)perp_minus) * w_start,
        screen_start.z, 1.0f, col_edge, 0.0f, 0.0f);

    Actor_SubmitScreenQuadStrip(beam_verts, 6, 6, 1, 0, 0);
    if (node->mode == 0) {
        Actor_SubmitScreenQuadStrip(beam_verts, 6, 6, 1, 0, 0);
    }

    D3drm_GetFramePosition(bb->ref_frame, NULL, &origin_pos);
    bb->ref_frame->lpVtbl->Transform(bb->ref_frame, &tip_pos, &ray_ref);
    D3DRMVectorSubtract(&ray_dir, &origin_pos, &tip_pos);
    if (node->mode == 0 && ray_dir.y > 0.0f) {
        f32 hit_x = origin_pos.x - (ray_dir.x * origin_pos.y) / ray_dir.y;
        f32 hit_z = origin_pos.z - (ray_dir.z * origin_pos.y) / ray_dir.y;

        SpellFx_RenderProjectedDisc(
            hit_x, 0.1f, hit_z, bb->size_a * 4.0f, col_center, col_edge, 1);
        SpellFx_RenderProjectedDisc(
            hit_x, 0.1f, hit_z, bb->size_a + bb->size_a, col_center, col_edge, 1);
    }
    return 0U;
}

s32 SpellFx_ClipBeamSegmentNearZ(
    MidgardVec3f *start_out, MidgardVec3f *end_out, f32 *start_width, f32 *end_width,
    f32 *start_clip, f32 *end_clip)
{
    f32 orig_z0 = start_clip[2];
    f32 orig_z1 = end_clip[2];

    if (orig_z0 < orig_z1) {
        f32 tmp[4];
        f32 tmp_w;

        memcpy(tmp, start_clip, sizeof(tmp));
        memcpy(start_clip, end_clip, sizeof(tmp));
        memcpy(end_clip, tmp, sizeof(tmp));
        tmp_w = *start_width;
        *start_width = *end_width;
        *end_width = tmp_w;
    }

    start_out->x = start_clip[0] / start_clip[3];
    start_out->y = start_clip[1] / start_clip[3];
    start_out->z = start_clip[2] / start_clip[3];
    end_out->x = end_clip[0] / end_clip[3];
    end_out->y = end_clip[1] / end_clip[3];
    end_out->z = end_clip[2] / end_clip[3];

    if (end_clip[3] < 0.0f) {
        f32 t = start_clip[2] / (start_clip[2] - end_clip[2]);
        *end_width = ((-*end_width - *start_width) * start_clip[2]) /
                     (start_clip[2] - end_clip[2]) + *start_width;
        end_out->x = start_out->x - (end_out->x - start_out->x) * t;
        end_out->y = start_out->y - (end_out->y - start_out->y) * t;
        end_out->z = 0.0f;
    }

    return (orig_z0 < orig_z1) ? 1 : 0;
}

void SpellFx_RibbonTrailMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardRibbonTrailNode *node = ctx;

    (void)delta_s;
    D3drm_SetFramePosition(
        frame, node->ref_frame, node->offset_x, node->offset_y, node->offset_z);
    D3drm_SetFrameOrientation(
        frame, node->ref_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    if (node->rot_y != 0.0f) {
        frame->lpVtbl->AddRotation(frame, 1U, 0.0f, 1.0f, 0.0f, node->rot_y);
    }
    if (node->rot_x != 0.0f) {
        frame->lpVtbl->AddRotation(frame, 1U, 1.0f, 0.0f, 0.0f, node->rot_x);
    }
}

void SpellFx_RibbonTrailDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

void Fx_DrawGradientBar(
    M_IDirectDrawSurface *surface, s32 x1, s32 y1, s32 x2, s32 y2,
    u32 start_color, u32 end_color, s32 fill_percent)
{
    M_SCREEN_QUAD_VERTEX quad[4];
    s32 saved_blend;
    s32 fill_width;
    u32 fg_color = start_color;
    u32 bg_color = end_color;

    (void)surface;
    saved_blend = g_d3d_alpha_blend_mode;
    SpellFx_SetScreenVertex(&quad[0], (f32)x1, (f32)y1, 0.0f, 1.0f, bg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(&quad[1], (f32)x2, (f32)y1, 0.0f, 1.0f, bg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(&quad[2], (f32)x1, (f32)y2, 0.0f, 1.0f, bg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(&quad[3], (f32)x2, (f32)y2, 0.0f, 1.0f, bg_color, 0.0f, 0.0f);

    g_d3d_alpha_blend_mode = 0;
    Actor_SubmitScreenQuadStrip(quad, 4, 5, 0, 0, 0);
    g_d3d_alpha_blend_mode = saved_blend;

    fill_width = (s32)((f32)(x2 - x1) * ((f32)fill_percent / 100.0f));
    if (g_d3d_alpha_blend_mode != 0) {
        fg_color = Actor_BlendColorChannels(
            0U, (fg_color & 0x00FFFFFFU) | 0xFF000000U,
            (f32)(fg_color >> 24) / 255.0f);
    }

    SpellFx_SetScreenVertex(
        &quad[0], (f32)x1, (f32)y1, 0.0f, 1.0f, fg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &quad[1], (f32)(x1 + fill_width), (f32)y1, 0.0f, 1.0f, fg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &quad[2], (f32)x1, (f32)y2, 0.0f, 1.0f, fg_color, 0.0f, 0.0f);
    SpellFx_SetScreenVertex(
        &quad[3], (f32)(x1 + fill_width), (f32)y2, 0.0f, 1.0f, fg_color, 0.0f, 0.0f);
    Actor_SubmitScreenQuadStrip(quad, 4, 5, 1, 0, 0);
}

void SpellFx_ShutdownSpriteTextures(void)
{
    SpellFx_ReleaseSpriteTextureHolders();
}

static void SpellFx_ClearSpriteHolderAdapter(void *elem)
{
    NpcEvent_ClearQuadHelper(elem);
}

void SpellFx_ReleaseSpriteTextureHolders(void)
{
    NpcEvent_RepeatCallback(
        g_sprite_tex_holders, (u32)sizeof(MidgardD3dTextureHolder), 16,
        SpellFx_ClearSpriteHolderAdapter);
}

u32 SpellFx_DrawSpriteQuad(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardBillboardSpriteNode *node = ctx;
    M_SCREEN_QUAD_VERTEX verts[4];
    M_SCREEN_QUAD_VERTEX cell_verts[4];
    MidgardVec4f proj;
    u32 filter_val;
    f32 x_off;
    f32 y_off;
    f32 z_off;
    f32 u_base;
    f32 v_base;
    f32 gx;
    f32 gz;
    f32 fade_t;
    u32 band_col;
    u32 fade_col;
    s32 saved_blend;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1) {
        return 0U;
    }

    filter_val = 2U - (u32)(g_render_ctx.texture_quality != 0);

    switch (node->kind) {
    case 0:
        NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, 0.0f, 0.0f, 0.0f);
        if (proj.z >= 0.0f && proj.z <= 1.0f) {
            u_base = (f32)(((u32)node->frame_counter % 12U) % 6U) * 0.125f;
            v_base = (f32)(((u32)node->frame_counter % 12U) / 6U) * 0.25f;
            z_off = -(node->x_max - node->x_min) / 2.0f;
            node->frame_counter++;

            NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_min, z_off);
            SpellFx_SetScreenVertex(&verts[0], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.125f, v_base);
            NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_min, z_off);
            SpellFx_SetScreenVertex(&verts[1], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, v_base);
            NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_max, z_off);
            SpellFx_SetScreenVertex(&verts[2], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.125f, v_base + 0.25f);
            NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_max, z_off);
            SpellFx_SetScreenVertex(&verts[3], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, v_base + 0.25f);

            ActorAi_RenderD3dPrimitives(
                verts, 3, 4U, 5, 1, 1, NULL, (s32)node->tex_handle);
        }
        break;

    case 1:
    case 2:
        NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, 0.0f, 0.0f, 0.0f);
        if (node->kind == 1) {
            x_off = (g_render_ctx.screen_width == 640) ? 329.0f : 167.0f;
            y_off = (g_render_ctx.screen_width == 640) ? 227.0f : 115.0f;
        } else {
            x_off = (g_render_ctx.screen_width == 640) ? 176.0f : 88.0f;
            y_off = (g_render_ctx.screen_width == 640) ? 150.0f : 83.0f;
        }
        SpellFx_SetScreenVertex(&verts[0], x_off, y_off, proj.z, proj.w, 0xFFFFFFFFU, 0.0f, 0.0f);
        SpellFx_SetScreenVertex(&verts[1], x_off + (f32)node->bmp_width, y_off, proj.z, proj.w, 0xFFFFFFFFU, 1.0f, 0.0f);
        SpellFx_SetScreenVertex(&verts[2], x_off, y_off + (f32)node->bmp_height, proj.z, proj.w, 0xFFFFFFFFU, 0.0f, 1.0f);
        SpellFx_SetScreenVertex(&verts[3], x_off + (f32)node->bmp_width, y_off + (f32)node->bmp_height, proj.z, proj.w, 0xFFFFFFFFU, 1.0f, 1.0f);

        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x11U, 1U);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x12U, 1U);
        ActorAi_RenderD3dPrimitives(
            verts, 3, 4U, 5, 0, 0, NULL, (s32)node->tex_handle);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x11U, filter_val);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x12U, filter_val);
        break;

    case 3:
    case 4:
    case 5:
        if (node->kind != 5 || (u32)node->frame_counter < 16U) {
            NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, 0.0f, 0.0f, 0.0f);
            if (proj.z >= 0.0f && proj.z <= 1.0f) {
                u_base = (f32)(((u32)node->frame_counter % 16U) % 4U) * 0.25f;
                v_base = (f32)(((u32)node->frame_counter % 16U) / 4U) * 0.25f;
                z_off = (node->kind == 5) ? 4.0f : 0.0f;
                if (node->kind != 3) {
                    node->frame_counter++;
                }

                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_min, z_off);
                SpellFx_SetScreenVertex(&verts[0], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.25f, v_base);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_min, z_off);
                SpellFx_SetScreenVertex(&verts[1], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, v_base);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_max, z_off);
                SpellFx_SetScreenVertex(&verts[2], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.25f, v_base + 0.25f);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_max, z_off);
                SpellFx_SetScreenVertex(&verts[3], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, v_base + 0.25f);

                ActorAi_RenderD3dPrimitives(
                    verts, 3, 4U, 5, 1, (node->kind == 3) ? 1 : 0, NULL, (s32)node->tex_handle);
            }
        }
        break;

    case 6:
        NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, 0.0f, 0.0f, 0.0f);
        if (proj.z >= 0.0f && proj.z <= 1.0f) {
            u_base = (f32)((u32)node->frame_counter % 4U) * 0.25f;
            v_base = 0.0f;
            for (;;) {
                node->frame_counter++;
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_min + v_base, 0.0f);
                SpellFx_SetScreenVertex(&verts[0], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, 0.0f);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_min + v_base, 0.0f);
                SpellFx_SetScreenVertex(&verts[1], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.25f, 0.0f);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_min, node->y_max + v_base, 0.0f);
                SpellFx_SetScreenVertex(&verts[2], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base, 1.0f);
                NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, node->x_max, node->y_max + v_base, 0.0f);
                SpellFx_SetScreenVertex(&verts[3], proj.x, proj.y, proj.z, proj.w, 0xFFFFFFFFU, u_base + 0.25f, 1.0f);
                if (proj.y / proj.w < 0.0f) {
                    break;
                }
                ActorAi_RenderD3dPrimitives(
                    verts, 3, 4U, 5, 1, 0, NULL, (s32)node->tex_handle);
                v_base += node->y_min - node->y_max;
            }
        }
        break;

    case 8:
    case 9:
        y_off = (node->kind == 8) ? -10.0f : 0.0f;
        z_off = (node->kind == 8) ? 40.0f : 0.0f;
        for (gz = node->y_max; gz <= node->y_max * 8.0f; gz += node->y_max) {
            for (gx = node->x_max * -3.0f; gx < node->x_max * 3.0f; gx += node->x_max) {
                NpcEvent_BuildSpriteVertex(node->owner_frame, &cell_verts[0], gx, y_off, gz + z_off, 0xFFFFFFFFU, 0U, 0.0f, 1.0f);
                NpcEvent_BuildSpriteVertex(node->owner_frame, &cell_verts[1], gx + node->x_max, y_off, gz + z_off, 0xFFFFFFFFU, 0U, 1.0f, 1.0f);
                NpcEvent_BuildSpriteVertex(node->owner_frame, &cell_verts[2], gx + node->x_max, y_off, gz + z_off - node->y_max, 0xFFFFFFFFU, 0U, 1.0f, 0.0f);
                NpcEvent_BuildSpriteVertex(node->owner_frame, &cell_verts[3], gx, y_off, gz + z_off - node->y_max, 0xFFFFFFFFU, 0U, 0.0f, 0.0f);
                ActorAi_RenderD3dPrimitives(
                    cell_verts, 2, 4U, 6, (node->kind == 9) ? 1 : 0, 0, NULL, (s32)node->tex_handle);
            }
        }

        if (node->kind != 8) {
            f32 qh = (f32)(g_render_ctx.screen_height / 4);
            f32 th = (f32)(g_render_ctx.screen_height / 3);
            f32 hh = (f32)(g_render_ctx.screen_height / 2);
            f32 sw = (f32)g_render_ctx.screen_width;
            f32 sh = (f32)g_render_ctx.screen_height;

            band_col = 0xFF000028U;
            SpellFx_SetScreenVertex(&verts[0], 0.0f, 0.0f, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[1], sw, 0.0f, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[2], 0.0f, qh, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[3], sw, qh, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            ActorAi_RenderD3dPrimitives(verts, 3, 4U, 5, 0, 0, NULL, 0);

            SpellFx_SetScreenVertex(&verts[0], 0.0f, qh, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[1], sw, qh, 0.9f, 1.0f, band_col, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[2], 0.0f, th, 0.9f, 1.0f, 0xFFFFFFFFU, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[3], sw, th, 0.9f, 1.0f, 0xFFFFFFFFU, 0.0f, 0.0f);
            ActorAi_RenderD3dPrimitives(verts, 3, 4U, 5, 0, 0, NULL, 0);

            SpellFx_SetScreenVertex(&verts[0], 0.0f, th, 0.9f, 1.0f, 0xFFFFFFFFU, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[1], sw, th, 0.9f, 1.0f, 0xFFFFFFFFU, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[2], 0.0f, hh, 0.9f, 1.0f, 0U, 0.0f, 0.0f);
            SpellFx_SetScreenVertex(&verts[3], sw, hh, 0.9f, 1.0f, 0U, 0.0f, 0.0f);
            ActorAi_RenderD3dPrimitives(verts, 3, 4U, 5, 1, 0, NULL, 0);

            if (node->elapsed_s / 1500.0f <= 1.0f) {
                fade_t = node->elapsed_s - 500.0f;
                if (fade_t < 0.0f) {
                    fade_t = 0.0f;
                }
                fade_col = Actor_BlendColorChannels(0xFF000000U, 0U, fade_t / 1000.0f);
                saved_blend = g_d3d_alpha_blend_mode;
                g_d3d_alpha_blend_mode = 0;

                SpellFx_SetScreenVertex(&verts[0], 0.0f, 0.0f, 0.9f, 1.0f, fade_col, 0.0f, 0.0f);
                SpellFx_SetScreenVertex(&verts[1], sw, 0.0f, 0.9f, 1.0f, fade_col, 0.0f, 0.0f);
                SpellFx_SetScreenVertex(&verts[2], 0.0f, sh, 0.9f, 1.0f, fade_col, 0.0f, 0.0f);
                SpellFx_SetScreenVertex(&verts[3], sw, sh, 0.9f, 1.0f, fade_col, 0.0f, 0.0f);
                ActorAi_RenderD3dPrimitives(verts, 3, 4U, 5, 0, 0, NULL, 0);
                g_d3d_alpha_blend_mode = saved_blend;
            }
        }
        break;

    case 10:
        NpcEvent_TransformWorldToScreen(node->owner_frame, &proj, 0.0f, 0.0f, 0.0f);
        y_off = (f32)(g_render_ctx.screen_height - 55);
        SpellFx_SetScreenVertex(&verts[0], 0.0f, y_off, 0.0f, 1.0f, 0xFFFFFFFFU, 0.0f, 0.0f);
        SpellFx_SetScreenVertex(&verts[1], (f32)node->bmp_width, y_off, 0.0f, 1.0f, 0xFFFFFFFFU, 1.0f, 0.0f);
        SpellFx_SetScreenVertex(&verts[2], 0.0f, y_off + (f32)node->bmp_height, 0.0f, 1.0f, 0xFFFFFFFFU, 0.0f, 1.0f);
        SpellFx_SetScreenVertex(&verts[3], (f32)node->bmp_width, y_off + (f32)node->bmp_height, 0.0f, 1.0f, 0xFFFFFFFFU, 1.0f, 1.0f);

        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x11U, 1U);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x12U, 1U);
        ActorAi_RenderD3dPrimitives(
            verts, 3, 4U, 5, 0, 0, NULL, (s32)node->tex_handle);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x11U, filter_val);
        g_render_ctx.d3d_device->lpVtbl->SetRenderState(g_render_ctx.d3d_device, 0x12U, filter_val);
        break;

    default:
        break;
    }

    return 0U;
}
