/* Particle emitters, shockwave rings, spell projectile bursts, and radial shard explosions. */

#include <math.h>
#include <string.h>

#include "game_globals.h"
#include "actors/actor_ai.h"
#include "actors/spell_effects.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"

#define SPELL_EMITTER_PI_RAD 3.1415927f

static const MidgardEmitterPreset k_emitter_presets[5] = {
    { 0xFFFFFF80U, 0x00FF0000U,  6.0f,   4.0f, 200.0f },
    { 0xFFFFFFFFU, 0x000000FFU, 12.0f,  12.0f, 250.0f },
    { 0xFFFFFFFFU, 0x000000FFU,  6.0f,   4.0f, 200.0f },
    { 0xFFFFFFFFU, 0x00FFFF00U,  6.0f,  12.0f, 100.0f },
    { 0xFFFFFFFFU, 0x000000FFU, 16.0f,   8.0f, 200.0f }
};

static const MidgardShockwaveNode k_shockwave_presets[4] = {
    { NULL, 0x000000FFU, 0xFF80FFFFU,  4.0f, -2.0f, 32, 0.0f,  50.0f, 0.20f, 1 },
    { NULL, 0x00FF0000U, 0xFFFFFF00U,  4.0f, -4.0f,  4, 0.0f, 100.0f, 0.05f, 1 },
    { NULL, 0x000000FFU, 0xFF00FFFFU,  4.0f, -4.0f,  4, 0.0f, 100.0f, 0.05f, 1 },
    { NULL, 0x000080FFU, 0xFFFFFFFFU, 12.0f,  0.0f, 32, 0.0f,  50.0f, 0.80f, 0 }
};

static const MidgardProjectileBurstPreset k_proj_burst_presets[3] = {
    { 0xFFFFFFFFU, 0x000080FFU, 20, 0.0f, 0.8f, 200.0f },
    { 0xFFC0FFFFU, 0x000040FFU, 20, 0.0f, 0.8f, 150.0f },
    { 0xFFFFFFFFU, 0x00FFFF40U, 30, 0.0f, 1.2f, 400.0f }
};

static const MidgardShockwaveNode k_radial_presets[3] = {
    { NULL, 0x000000FFU, 0xFF80FFFFU, 4.0f, -2.0f, 32, 0.0f,  50.0f, 0.20f, 1 },
    { NULL, 0x00FF0000U, 0xFFFFFF00U, 4.0f, -4.0f,  4, 0.0f, 100.0f, 0.05f, 1 },
    { NULL, 0x000000FFU, 0xFF00FFFFU, 4.0f, -4.0f,  4, 0.0f, 100.0f, 0.05f, 1 }
};

static void SpellFx_SetFanVertex(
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

u32 SpellFx_SpawnParticleEmitter(void *out_frame, void *parent_frame, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    M_IDirect3DRMFrame *parent = parent_frame;
    const MidgardEmitterPreset *preset = &k_emitter_presets[preset_id];
    MidgardParticleEmitterNode *node = LocalAlloc(0x40U, sizeof(MidgardParticleEmitterNode));
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;
    s32 i;

    if (node == NULL) {
        return 0U;
    }

    if (*frame_ref == NULL) {
        if (D3drm_CreateFrame(frame_ref, NULL) != 0) {
            LocalFree(node);
            return 0U;
        }
        D3drm_SetFramePosition(*frame_ref, parent, 0.0f, 0.0f, 0.0f);
    }

    if ((*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_ParticleEmitterMoveCb, node) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_ParticleEmitterSelfDestroyCb, node) == 0 &&
        parent->lpVtbl->AddDestroyCallback(
            parent, (void *)SpellFx_ParticleEmitterParentDestroyCb, node) == 0 &&
        D3drm_CreateUserVisual(
            (void *)SpellFx_ParticleEmitterVisualCb, node, &vis_ptr) == 0) {
        node->color_inner = preset->color_outer;
        node->color_outer = preset->color_inner;
        node->max_radius = preset->max_radius;
        node->duration_s = preset->duration_s;
        node->owner_frame = *frame_ref;
        node->parent_frame = parent;
        D3drm_GetFramePosition(*frame_ref, parent, &node->offset);

        if (D3drm_AddFrameLight(*frame_ref, 1U, 0.0f, 0.0f, 0.0f, &node->light) == 0) {
            node->light->lpVtbl->SetColor(node->light, 0U);
            node->light->lpVtbl->SetQuadraticAttenuation(node->light, 0.001f);
        }

        for (i = 0; i < 40; i++) {
            MidgardParticleBillboardNode *p = &node->particles[i];
            f32 divisor = (i < 2) ? (f32)(i * 3 + 1) : 50.0f;

            p->ref_frame = *frame_ref;
            p->size_a = preset->max_radius / divisor;
            p->color_inner = node->color_outer;
            p->color_outer = 0U;
            p->z_bias = (i == 0) ? preset->center_glow_z_bias : 0.0f;

            if (i > 1) {
                D3DRMVectorRandom(&node->dirs[i]);
                node->radii[i] = (f32)Util_NextRandomRange((s32)preset->max_radius);
            }
            node->elapsed_s = 0.0f;
            node->visuals[i] = vis_ptr;
        }

        vis = vis_ptr;
        (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
        vis->lpVtbl->Release(vis);
        return 1U;
    }

    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    LocalFree(node);
    return 0U;
}

u32 SpellFx_ParticleEmitterVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardParticleEmitterNode *node = ctx;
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

    for (i = 0; i < 40; i++) {
        Actor_SubmitParticleBillboard(&node->particles[i]);
    }
    return 0U;
}

void SpellFx_ParticleEmitterMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardParticleEmitterNode *node = ctx;
    f32 pulse_t;
    f32 step_t;
    s32 i;

    if (delta_s == 0.0f) {
        return;
    }

    D3drm_SetFramePosition(
        frame, node->parent_frame, node->offset.x, node->offset.y, node->offset.z);
    D3drm_SetFrameOrientation(frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    node->elapsed_s += delta_s;

    pulse_t = node->elapsed_s / node->duration_s;
    for (i = 0; i < 2; i++) {
        MidgardParticleBillboardNode *core = &node->particles[i];
        core->color_inner = Actor_BlendColorChannels(
            node->color_outer, node->color_inner, pulse_t);
        core->color_outer = Actor_BlendColorChannels(0U, node->color_outer, pulse_t);
        if (node->light != NULL) {
            u32 light_col = Actor_BlendColorChannels(
                0U, core->color_inner, (f32)(core->color_inner >> 24) / 255.0f);
            node->light->lpVtbl->SetColor(node->light, light_col & 0x00FFFFFFU);
        }
    }

    for (i = 2; i < 40; i++) {
        MidgardParticleBillboardNode *p = &node->particles[i];
        node->radii[i] -= (delta_s / 100.0f) * node->max_radius;
        while (node->radii[i] <= 0.0f) {
            node->radii[i] += node->max_radius;
            D3DRMVectorRandom(&node->dirs[i]);
        }
        p->local_pos.x = node->dirs[i].x * node->radii[i];
        p->local_pos.y = node->dirs[i].y * node->radii[i];
        p->local_pos.z = node->dirs[i].z * node->radii[i];

        step_t = (node->max_radius - node->radii[i]) / (node->max_radius / 2.0f);
        p->color_inner = Actor_BlendColorChannels(
            node->color_outer, node->color_inner, step_t);
        p->color_outer = Actor_BlendColorChannels(0U, node->color_outer, step_t);
    }
}

void SpellFx_ParticleEmitterParentDestroyCb(void *obj, void *ctx)
{
    MidgardParticleEmitterNode *node = ctx;
    M_IDirect3DRMFrame *owner = node->owner_frame;

    (void)obj;
    node->parent_frame = NULL;
    D3drm_DetachAndReleaseFrame(&owner);
}

void SpellFx_ParticleEmitterSelfDestroyCb(void *obj, void *ctx)
{
    MidgardParticleEmitterNode *node = ctx;

    (void)obj;
    if (node->parent_frame != NULL) {
        node->parent_frame->lpVtbl->DeleteDestroyCallback(
            node->parent_frame, (void *)SpellFx_ParticleEmitterParentDestroyCb, node);
    }
    LocalFree(node);
}

u32 SpellFx_SpawnShockwaveRing(void *out_frame, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    MidgardShockwaveNode *node = LocalAlloc(0x40U, sizeof(MidgardShockwaveNode));
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;

    if (node != NULL &&
        (*frame_ref != NULL || D3drm_CreateFrame(frame_ref, NULL) == 0) &&
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_ShockwaveRingMoveCb, node) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_ShockwaveRingDestroyCb, node) == 0) {
        *node = k_shockwave_presets[preset_id];
        node->owner_frame = *frame_ref;
        if (D3drm_CreateUserVisual(
                (void *)SpellFx_ShockwaveRingVisualCb, node, &vis_ptr) == 0) {
            vis = vis_ptr;
            (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
            vis->lpVtbl->Release(vis);
            return 1U;
        }
    } else if (node != NULL) {
        LocalFree(node);
    }

    if (*frame_ref != NULL) {
        D3drm_DetachAndReleaseFrame(frame_ref);
    }
    return 0U;
}

u32 SpellFx_ShockwaveRingVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardShockwaveNode *node = ctx;
    M_SCREEN_QUAD_VERTEX fan[50];
    MidgardVec4f proj;
    MidgardVec3f local_pt;
    MidgardVec3f world_pt;
    u32 target_col;
    u32 center_col;
    u32 edge_col;
    f32 phase;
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

    phase = node->elapsed_s / node->duration_s;
    target_col = (g_d3d_alpha_blend_mode == 1 || (node->color_center >> 24) == 0U)
                     ? 0U : node->color_edge;
    center_col = Actor_BlendColorChannels(node->color_center, target_col, phase);

    local_pt.x = 0.0f;
    local_pt.y = 0.0f;
    local_pt.z = -node->z_offset;
    node->owner_frame->lpVtbl->Transform(node->owner_frame, &world_pt, &local_pt);
    g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj, &world_pt);
    if (proj.z < 0.0f || proj.w <= proj.z) {
        return 0U;
    }
    SpellFx_SetFanVertex(&fan[0], &proj, center_col);

    target_col = (g_d3d_alpha_blend_mode == 1 || (node->color_edge >> 24) == 0U)
                     ? 0U : node->color_center;
    edge_col = Actor_BlendColorChannels(node->color_edge, target_col, phase);

    for (i = 1; i <= node->segments; i++) {
        f32 rad = (((f32)((i * 360) / node->segments)) * SPELL_EMITTER_PI_RAD) / 180.0f;
        local_pt.x = (f32)cos((double)rad) * node->radius;
        local_pt.y = (f32)sin((double)rad) * node->radius;
        local_pt.z = 0.0f;
        node->owner_frame->lpVtbl->Transform(node->owner_frame, &world_pt, &local_pt);
        g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj, &world_pt);
        SpellFx_SetFanVertex(&fan[i], &proj, edge_col);
    }

    fan[node->segments + 1] = fan[1];
    Actor_SubmitScreenQuadStrip(fan, node->segments + 2, 6, 1, node->additive, 0);
    return 0U;
}

void SpellFx_ShockwaveRingMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardShockwaveNode *node = ctx;
    M_IDirect3DRMFrame *self_frame = frame;

    if (delta_s == 0.0f) {
        return;
    }

    node->elapsed_s += delta_s;
    if (node->expand_speed != 0.0f) {
        node->radius += delta_s * node->expand_speed;
    }
    if (node->elapsed_s >= node->duration_s) {
        D3drm_DetachAndReleaseFrame(&self_frame);
    }
}

void SpellFx_ShockwaveRingDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

s32 SpellFx_SpawnOrUpdateProjectile(void **out_handle, s32 preset_id)
{
    void *raw_ref = out_handle;
    M_IDirect3DRMFrame **frame_ref = raw_ref;
    const MidgardProjectileBurstPreset *preset = &k_proj_burst_presets[preset_id];
    MidgardProjectileBurstNode *node;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;
    s32 i;

    node = LocalAlloc(0x40U, sizeof(MidgardProjectileBurstNode));
    if (node == NULL ||
        (*frame_ref == NULL && D3drm_CreateFrame(frame_ref, NULL) != 0) ||
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_ProjectileBurstMoveCb, node) != 0 ||
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_ProjectileBurstDestroyCb, node) != 0 ||
        D3drm_CreateUserVisual(
            (void *)SpellFx_ProjectileBurstVisualCb, node, &vis_ptr) != 0) {
        if (node != NULL) {
            LocalFree(node);
        }
        if (*frame_ref != NULL) {
            D3drm_DetachAndReleaseFrame(frame_ref);
        }
        return 0;
    }

    node->color_inner = preset->color_inner;
    node->color_outer = preset->color_outer;
    node->elapsed_s = 0.0f;
    node->spread = (f32)preset->spread;
    node->size = preset->size;
    node->duration_s = preset->duration_s;

    if (D3drm_AddFrameLight(*frame_ref, 1U, 0.0f, 0.0f, 0.0f, &node->light) == 0) {
        node->light->lpVtbl->SetColor(node->light, node->color_inner & 0x00FFFFFFU);
        node->light->lpVtbl->SetQuadraticAttenuation(node->light, 0.001f);
    }

    for (i = 1; i < 16; i++) {
        MidgardParticleBillboardNode *p = &node->particles[i];
        s32 spread = preset->spread;
        f32 ty;

        p->ref_frame = *frame_ref;
        p->size_a = preset->size;
        p->color_inner = node->color_inner;
        p->color_outer = node->color_outer;
        p->z_bias = 0.0f;

        node->targets[i].x = (f32)(Util_NextRandomRange(spread) - spread / 2);
        ty = (f32)(Util_NextRandomRange(spread) - spread / 2);
        if (ty < 0.0f) {
            ty = -ty;
        }
        node->targets[i].y = ty + ty + (f32)(spread / 2);
        node->targets[i].z = (f32)(Util_NextRandomRange(spread) - spread / 2);

        p->local_pos.x = node->targets[i].x / 10.0f;
        p->local_pos.y = node->targets[i].y / 10.0f;
        p->local_pos.z = node->targets[i].z / 10.0f;
    }

    vis = vis_ptr;
    (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
    vis->lpVtbl->Release(vis);
    return 1;
}

u32 SpellFx_ProjectileBurstVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardProjectileBurstNode *node = ctx;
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
        if (node->particles[i].ref_frame != NULL) {
            Actor_SubmitParticleBillboard(&node->particles[i]);
            Actor_SubmitParticleBillboard(&node->particles[i]);
        }
    }
    return 0U;
}

void SpellFx_ProjectileBurstMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardProjectileBurstNode *node = ctx;
    M_IDirect3DRMFrame *self_frame = frame;
    f32 progress;
    f32 size_div;
    s32 alive_count;
    s32 i;

    if (delta_s == 0.0f) {
        return;
    }

    node->elapsed_s += delta_s;
    progress = node->elapsed_s / node->duration_s;

    if (node->light != NULL) {
        u32 light_col = Actor_BlendColorChannels(node->color_inner, 0U, progress);
        node->light->lpVtbl->SetColor(node->light, light_col & 0x00FFFFFFU);
    }

    alive_count = 0;
    for (i = 1; i < 16; i++) {
        MidgardParticleBillboardNode *p = &node->particles[i];
        p->color_outer = Actor_BlendColorChannels(node->color_outer, 0U, progress);
        if (p->color_outer == 0U) {
            p->color_inner = Actor_BlendColorChannels(
                node->color_outer, 0U, progress - 1.0f);
        } else {
            p->color_inner = Actor_BlendColorChannels(
                node->color_inner, node->color_outer, progress);
        }

        size_div = (progress) / 2.0f;
        if (size_div < 1.0f) {
            size_div = 1.0f;
        }
        p->size_a = node->size / size_div;

        if (p->color_inner != 0U) {
            MidgardVec3f diff;
            MidgardVec3f cur_pos = p->local_pos;
            f32 div_xz = (node->elapsed_s < 1.0f) ? 1.0f : node->elapsed_s;
            f32 div_y = node->duration_s / delta_s;

            if (div_y < 1.0f) {
                div_y = 1.0f;
            }
            D3DRMVectorSubtract(&diff, &node->targets[i], &p->local_pos);
            diff.x /= div_xz;
            diff.y /= div_y;
            diff.z /= div_xz;
            D3DRMVectorAdd(&p->local_pos, &cur_pos, &diff);
            alive_count++;
        }
    }

    if (alive_count == 0) {
        D3drm_DetachAndReleaseFrame(&self_frame);
    }
}

void SpellFx_ProjectileBurstDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

u32 SpellFx_SpawnRadialBurst(void *out_frame, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    const MidgardShockwaveNode *preset = &k_radial_presets[preset_id];
    MidgardVec3f apex = { 0.0f, 0.0f, -preset->z_offset };
    s32 i;

    if (*frame_ref == NULL && D3drm_CreateFrame(frame_ref, NULL) != 0) {
        return 0U;
    }

    for (i = 1; i <= preset->segments; i++) {
        f32 rad_prev = (((f32)(((i - 1) * 360) / preset->segments)) * SPELL_EMITTER_PI_RAD) / 180.0f;
        f32 rad_curr = (((f32)((i * 360) / preset->segments)) * SPELL_EMITTER_PI_RAD) / 180.0f;
        MidgardVec3f p0;
        MidgardVec3f p1;
        u32 mid_col;

        p0.x = (f32)cos((double)rad_prev) * preset->radius;
        p0.y = (f32)sin((double)rad_prev) * preset->radius;
        p0.z = 0.0f;
        p1.x = (f32)cos((double)rad_curr) * preset->radius;
        p1.y = (f32)sin((double)rad_curr) * preset->radius;
        p1.z = 0.0f;

        mid_col = Actor_BlendColorChannels(preset->color_edge, preset->color_center, 0.5f);

        SpellFx_SpawnRadialShard(
            *frame_ref, &apex, &apex, &p0, &apex, &p1, &apex,
            preset->color_center, preset->color_edge, mid_col, preset->duration_s);
        SpellFx_SpawnRadialShard(
            *frame_ref, &p0, &apex, &p0, &p0, &p1, &p0,
            preset->color_center, preset->color_edge, mid_col, preset->duration_s);
        SpellFx_SpawnRadialShard(
            *frame_ref, &p1, &apex, &p1, &p1, &p0, &p1,
            preset->color_center, preset->color_edge, mid_col, preset->duration_s);
        SpellFx_SpawnRadialShard(
            *frame_ref, &p0, &apex, &p1, &p0, &p1, &apex,
            preset->color_edge, preset->color_center, mid_col, preset->duration_s);
    }

    if ((*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_RadialBurstParentMoveCb, NULL) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_RadialBurstDestroyCb, NULL) == 0) {
        return 1U;
    }

    if (*frame_ref != NULL) {
        D3drm_DetachAndReleaseFrame(frame_ref);
    }
    return 0U;
}

void SpellFx_RadialBurstParentMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    M_IDirect3DRMFrame *self_frame = frame;
    M_IDirect3DRMFrameArray *children = NULL;

    (void)ctx;
    (void)delta_s;
    if (frame->lpVtbl->GetChildren(frame, &children) == 0) {
        if (children->lpVtbl->GetSize(children) == 0U) {
            D3drm_DetachAndReleaseFrame(&self_frame);
        }
        if (children != NULL) {
            children->lpVtbl->Release(children);
        }
    }
}

void SpellFx_RadialBurstDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}

void *SpellFx_SpawnRadialShard(
    M_IDirect3DRMFrame *parent_frame,
    const MidgardVec3f *a0, const MidgardVec3f *a1,
    const MidgardVec3f *b0, const MidgardVec3f *b1,
    const MidgardVec3f *c0, const MidgardVec3f *c1,
    u32 col_a, u32 col_b, u32 col_c, f32 duration_s)
{
    M_IDirect3DRMFrame *shard_frame = NULL;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;
    MidgardRadialShardNode *node;
    MidgardVec3f centroid;
    MidgardVec3f rand_axis;
    s32 spin_deg;

    if (D3drm_CreateFrame(&shard_frame, parent_frame) != 0) {
        return NULL;
    }
    node = LocalAlloc(0x40U, sizeof(MidgardRadialShardNode));
    if (node != NULL) {
        SpellFx_CalcVec3Midpoint(&node->verts[0].pos.x, &a0->x, &a1->x);
        SpellFx_CalcVec3Midpoint(&node->verts[1].pos.x, &b0->x, &b1->x);
        SpellFx_CalcVec3Midpoint(&node->verts[2].pos.x, &c0->x, &c1->x);

        centroid.x = (node->verts[0].pos.x + node->verts[1].pos.x + node->verts[2].pos.x) / 3.0f;
        centroid.y = (node->verts[0].pos.y + node->verts[1].pos.y + node->verts[2].pos.y) / 3.0f;
        centroid.z = (node->verts[0].pos.z + node->verts[1].pos.z + node->verts[2].pos.z) / 3.0f;

        D3drm_SetFramePosition(shard_frame, parent_frame, centroid.x, centroid.y, centroid.z);
        D3drm_SetFrameVelocity(
            shard_frame, parent_frame,
            centroid.x / 50.0f, centroid.y / 50.0f, centroid.z / 50.0f, 0);

        D3DRMVectorSubtract(&node->verts[0].pos, &node->verts[0].pos, &centroid);
        D3DRMVectorSubtract(&node->verts[1].pos, &node->verts[1].pos, &centroid);
        D3DRMVectorSubtract(&node->verts[2].pos, &node->verts[2].pos, &centroid);

        node->verts[0].color = col_a;
        node->verts[1].color = col_b;
        node->verts[2].color = col_c;
        node->owner_frame = shard_frame;
        node->elapsed_s = 0.0f;
        node->duration_s = duration_s;

        if (D3drm_CreateUserVisual(
                (void *)SpellFx_RadialShardVisualCb, node, &vis_ptr) == 0) {
            vis = vis_ptr;
            shard_frame->lpVtbl->AddVisual(shard_frame, vis);
            vis->lpVtbl->Release(vis);

            D3DRMVectorRandom(&rand_axis);
            spin_deg = Util_NextRandomRange(50);
            D3drm_SetFrameRotation(
                shard_frame, NULL, rand_axis.x, rand_axis.y, rand_axis.z,
                (((f32)(spin_deg / 10 + 1)) * SPELL_EMITTER_PI_RAD) / 180.0f);

            if (shard_frame->lpVtbl->AddMoveCallback(
                    shard_frame, (void *)SpellFx_RadialShardMoveCb, node) == 0) {
                return node;
            }
        }
        LocalFree(node);
    }

    if (shard_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&shard_frame);
    }
    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    return NULL;
}

u32 SpellFx_RadialShardVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardRadialShardNode *node = ctx;
    M_SCREEN_QUAD_VERTEX verts[3];
    MidgardVec4f proj;
    MidgardVec3f world_pt;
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

    for (i = 0; i < 3; i++) {
        u32 base_col = node->verts[i].color;
        u32 fade_target = (g_d3d_alpha_blend_mode == 1 || (base_col >> 24) == 0U)
                              ? 0U : node->fade_color;
        u32 vert_col = Actor_BlendColorChannels(
            base_col, fade_target, node->elapsed_s / node->duration_s);

        node->owner_frame->lpVtbl->Transform(
            node->owner_frame, &world_pt, &node->verts[i].pos);
        g_render_ctx.viewport->lpVtbl->Transform(g_render_ctx.viewport, &proj, &world_pt);
        SpellFx_SetFanVertex(&verts[i], &proj, vert_col);
    }

    Actor_SubmitScreenQuadStrip(verts, 3, 6, 1, 1, 0);
    return 0U;
}

void SpellFx_RadialShardMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardRadialShardNode *node = ctx;
    M_IDirect3DRMFrame *self_frame = frame;

    node->elapsed_s += delta_s;
    if (node->elapsed_s >= node->duration_s) {
        D3drm_DetachAndReleaseFrame(&self_frame);
        LocalFree(node);
    }
}

f32 *SpellFx_CalcVec3Midpoint(f32 *dst, const f32 *a, const f32 *b)
{
    dst[0] = (a[0] + b[0]) / 2.0f;
    dst[1] = (a[1] + b[1]) / 2.0f;
    dst[2] = (a[2] + b[2]) / 2.0f;
    return dst;
}
