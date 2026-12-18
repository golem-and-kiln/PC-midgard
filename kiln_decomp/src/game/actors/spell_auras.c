/* Barrier ray auras, decaying weapon aura glows, and bone-socket particle attachments. */

#include <math.h>

#include "game_globals.h"
#include "actors/actor_ai.h"
#include "actors/spell_effects.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"

#define SPELL_AURA_PI_RAD 3.1415927f

static const MidgardBarrierPreset k_barrier_presets[3] = {
    { 0xFFFFFF80U, 0x00FF0000U, 12.0f, 12.0f },
    { 0xFFFFFFFFU, 0x000000FFU, 12.0f, 12.0f },
    { 0xFFFFFFFFU, 0x000000FFU,  6.0f,  4.0f }
};

static const MidgardSocketEffectPreset k_socket_presets[2] = {
    { 0xFFFFFFFFU, 0x000000FFU, 0x00FFFFFFU, 0.0f, 0.1f, 0.0f,   1 },
    { 0xFFFFFFFFU, 0x00FFFF00U, 0x00FFFF80U, 2.0f, 4.0f, 0.001f, 0 }
};

static void SpellFx_SetFanVert(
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

u32 SpellFx_SpawnBarrierAura(void *out_frame, void *parent_frame, s32 preset_id)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    M_IDirect3DRMFrame *parent = parent_frame;
    const MidgardBarrierPreset *preset = &k_barrier_presets[preset_id];
    MidgardBarrierAuraNode *node = LocalAlloc(0x40U, sizeof(MidgardBarrierAuraNode));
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
            *frame_ref, (void *)SpellFx_BarrierAuraMoveCb, node) == 0 &&
        (*frame_ref)->lpVtbl->AddDestroyCallback(
            *frame_ref, (void *)SpellFx_BarrierAuraSelfDestroyCb, node) == 0 &&
        parent->lpVtbl->AddDestroyCallback(
            parent, (void *)SpellFx_BarrierAuraParentDestroyCb, node) == 0 &&
        D3drm_CreateUserVisual(
            (void *)SpellFx_BarrierAuraVisualCb, node, &vis_ptr) == 0) {
        node->color_inner = preset->color_inner;
        node->color_outer = preset->color_outer;
        node->radius = preset->radius;
        node->owner_frame = *frame_ref;
        node->parent_frame = parent;
        D3drm_GetFramePosition(*frame_ref, parent, &node->offset);

        if (D3drm_AddFrameLight(*frame_ref, 1U, 0.0f, 0.0f, 0.0f, &node->light) == 0) {
            node->light->lpVtbl->SetColor(node->light, 0U);
            node->light->lpVtbl->SetQuadraticAttenuation(node->light, 0.001f);
        }

        for (i = 0; i < 2; i++) {
            MidgardParticleBillboardNode *core = &node->cores[i];
            core->ref_frame = *frame_ref;
            core->size_a = preset->radius / (f32)(i * 3 + 1);
            core->color_inner = node->color_inner;
            core->color_outer = node->color_outer;
            core->z_bias = (i == 0) ? preset->center_glow_z_bias : 0.0f;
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

u32 SpellFx_BarrierAuraVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardBarrierAuraNode *node = ctx;
    MidgardVec3f center_world;
    MidgardVec4f center_proj;
    M_SCREEN_QUAD_VERTEX verts[18];
    f32 cx;
    f32 cy;
    f32 cz;
    f32 screen_r;
    u32 col_center;
    u32 col_edge;
    s32 i;

    (void)vis;
    (void)reason;
    (void)dev;
    (void)vp;
    Actor_SubmitParticleBillboard(&node->cores[0]);
    Actor_SubmitParticleBillboard(&node->cores[1]);

    if (g_d3d_alpha_blend_mode == 0) {
        col_center = Actor_BlendColorChannels(node->color_inner, node->color_outer, 0.2f);
        col_edge = node->color_outer;
    } else {
        col_center = Actor_BlendColorChannels(node->color_inner, node->color_outer, 0.5f);
        col_edge = 0U;
    }

    D3drm_GetFramePosition(node->parent_frame, NULL, &center_world);
    screen_r = ActorAi_MeasureBillboardScreenRadius(node->radius, &center_world);
    g_render_ctx.viewport->lpVtbl->Transform(
        g_render_ctx.viewport, &center_proj, &center_world);

    cx = center_proj.x / center_proj.w;
    cy = center_proj.y / center_proj.w;
    cz = center_proj.z / center_proj.w;

    for (i = 0; i < 6; i++) {
        MidgardBarrierRay *ray = &node->rays[i];
        f32 abs_phase = (ray->pulse_phase >= 0.0f) ? ray->pulse_phase : -ray->pulse_phase;
        f32 span = abs_phase - ray->half_width_deg;
        f32 rad_a = ((ray->angle_deg + span) * SPELL_AURA_PI_RAD) / 180.0f;
        f32 rad_b = ((ray->angle_deg - span) * SPELL_AURA_PI_RAD) / 180.0f;
        f32 ray_len = screen_r * 8.0f;

        SpellFx_SetFanVert(&verts[i * 3 + 0], cx, cy, cz, col_center);
        SpellFx_SetFanVert(
            &verts[i * 3 + 1],
            cx + (f32)cos((double)rad_a) * ray_len,
            cy + (f32)sin((double)rad_a) * ray_len,
            cz, col_edge);
        SpellFx_SetFanVert(
            &verts[i * 3 + 2],
            cx + (f32)cos((double)rad_b) * ray_len,
            cy + (f32)sin((double)rad_b) * ray_len,
            cz, col_edge);
    }

    Actor_SubmitScreenQuadStrip(verts, 18, 4, 1, 0, 0);
    return 0U;
}

void SpellFx_BarrierAuraMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardBarrierAuraNode *node = ctx;
    s32 i;

    if (delta_s == 0.0f) {
        return;
    }

    D3drm_SetFramePosition(
        frame, node->parent_frame, node->offset.x, node->offset.y, node->offset.z);
    D3drm_SetFrameOrientation(frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);

    for (i = 0; i < 2; i++) {
        MidgardParticleBillboardNode *core = &node->cores[i];
        core->color_inner = node->color_inner;
        core->color_outer = node->color_outer;
        if (node->light != NULL) {
            u32 light_col = Actor_BlendColorChannels(
                0U, core->color_inner, (f32)(core->color_inner >> 24) / 255.0f);
            node->light->lpVtbl->SetColor(node->light, light_col & 0x00FFFFFFU);
        }
    }

    for (i = 0; i < 6; i++) {
        MidgardBarrierRay *ray = &node->rays[i];
        if (ray->half_width_deg <= ray->pulse_phase) {
            ray->angle_deg = (f32)Util_NextRandomRange(360);
            ray->rot_speed = (f32)(Util_NextRandomRange(16) - 8);
            ray->half_width_deg = (f32)(Util_NextRandomRange(4) + 6);
            ray->pulse_speed = ray->half_width_deg / 8.0f +
                               (f32)Util_NextRandomRange(10) / 10.0f;
            ray->pulse_phase = -ray->half_width_deg;
        }
        ray->angle_deg += (delta_s * ray->rot_speed) / 10.0f;
        ray->pulse_phase += (delta_s * ray->pulse_speed) / 10.0f;
        if (ray->pulse_phase > ray->half_width_deg) {
            ray->pulse_phase = ray->half_width_deg;
        }
    }
}

void SpellFx_BarrierAuraSelfDestroyCb(void *obj, void *ctx)
{
    MidgardBarrierAuraNode *node = ctx;

    (void)obj;
    if (node->parent_frame != NULL) {
        node->parent_frame->lpVtbl->DeleteDestroyCallback(
            node->parent_frame, (void *)SpellFx_BarrierAuraParentDestroyCb, node);
    }
    LocalFree(node);
}

void SpellFx_BarrierAuraParentDestroyCb(void *obj, void *ctx)
{
    MidgardBarrierAuraNode *node = ctx;
    M_IDirect3DRMFrame *owner = node->owner_frame;

    (void)obj;
    node->parent_frame = NULL;
    D3drm_DetachAndReleaseFrame(&owner);
}

u32 SpellFx_AttachWeaponAura(void *out_frame, void *parent_frame, s32 duration_ms, f32 decay_rate)
{
    M_IDirect3DRMFrame **frame_ref = out_frame;
    M_IDirect3DRMFrame *parent = parent_frame;
    MidgardWeaponAuraNode *node = NULL;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;
    M_IDirect3DRMLight *light = NULL;

    (void)decay_rate;
    if (*frame_ref == NULL && D3drm_CreateFrame(frame_ref, NULL) != 0) {
        return 0U;
    }

    node = LocalAlloc(0x40U, sizeof(MidgardWeaponAuraNode));
    if (node != NULL &&
        D3drm_CreateUserVisual(
            (void *)SpellFx_WeaponAuraVisualCb, &node->billboard, &vis_ptr) == 0 &&
        (*frame_ref)->lpVtbl->AddMoveCallback(
            *frame_ref, (void *)SpellFx_WeaponAuraMoveCb, node) == 0 &&
        D3drm_AddFrameLight(*frame_ref, 1U, 1.0f, 1.0f, 1.0f, &light) == 0) {
        light->lpVtbl->SetQuadraticAttenuation(light, 0.001f);
        node->light = light;
        node->visual = vis_ptr;
        node->remaining_s = (f32)duration_ms;
        node->billboard.ref_frame = parent;
        node->base_size = 4.0f;
        node->billboard.size_a = 4.0f;
        node->base_inner = 0xC1000000U;
        node->billboard.z_bias = -8.0f;
        node->base_outer = 0x000040FFU;
        node->billboard.color_outer = 0x000040FFU;
        node->billboard.local_pos.z = 2.0f;

        vis = vis_ptr;
        (*frame_ref)->lpVtbl->AddVisual(*frame_ref, vis);
        vis->lpVtbl->Release(vis);
        light->lpVtbl->Release(light);
        return 1U;
    }

    if (node != NULL) {
        LocalFree(node);
    }
    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    if (light != NULL) {
        light->lpVtbl->Release(light);
    }
    return 0U;
}

u32 SpellFx_WeaponAuraVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardParticleBillboardNode *bb = ctx;
    MidgardParticleBillboardNode bb_copy;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1) {
        return 0U;
    }

    bb_copy = *bb;
    Actor_SubmitParticleBillboard(&bb_copy);
    bb_copy.size_a /= 2.0f;
    Actor_SubmitParticleBillboard(&bb_copy);
    return 0U;
}

void SpellFx_WeaponAuraMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardWeaponAuraNode *node = ctx;

    node->remaining_s -= delta_s;
    D3drm_SetFramePosition(frame, node->billboard.ref_frame, 0.0f, 0.0f, 0.0f);

    if (node->remaining_s > 0.0f && node->remaining_s < 500.0f) {
        f32 ratio = node->remaining_s / 500.0f;
        u32 base_col = (g_d3d_alpha_blend_mode == 1) ? 0U : node->billboard.color_outer;

        node->light->lpVtbl->SetColorRGB(node->light, ratio, ratio, ratio);
        node->billboard.color_inner = Actor_BlendColorChannels(
            base_col, node->base_inner, ratio + ratio);
        node->billboard.color_outer = Actor_BlendColorChannels(
            0U, node->base_outer, ratio + ratio);
        node->billboard.size_a = (node->base_size * node->remaining_s) / 500.0f;
    }

    if (node->remaining_s <= 0.0f) {
        frame->lpVtbl->DeleteMoveCallback(frame, (void *)SpellFx_WeaponAuraMoveCb, node);
        frame->lpVtbl->DeleteVisual(frame, node->visual);
        frame->lpVtbl->DeleteLight(frame, node->light);
        LocalFree(node);
    }
}

u32 SpellFx_AttachSocketEffect(void *frame, void *sub_frame, s32 socket_id)
{
    M_IDirect3DRMFrame *owner = frame;
    M_IDirect3DRMFrame *target = sub_frame;
    const MidgardSocketEffectPreset *preset = &k_socket_presets[socket_id];
    M_IDirect3DRMLight *light = NULL;
    MidgardParticleBillboardNode *node = NULL;
    void *vis_ptr = NULL;
    M_IDirect3DRMUserVisual *vis = NULL;

    if (preset->light_attenuation != 0.0f) {
        if (D3drm_AddFrameLight(owner, 1U, 1.0f, 1.0f, 1.0f, &light) != 0) {
            return 0U;
        }
        light->lpVtbl->SetColor(light, preset->light_color);
        light->lpVtbl->SetQuadraticAttenuation(light, preset->light_attenuation);
        light->lpVtbl->Release(light);
        light = NULL;
    }

    node = LocalAlloc(0x40U, sizeof(MidgardParticleBillboardNode));
    if (node != NULL) {
        node->ref_frame = target;
        node->size_a = preset->half_size + preset->half_size;
        node->color_inner = preset->color_inner;
        node->color_outer = preset->color_outer;
        node->z_bias = preset->z_bias;

        if (D3drm_CreateUserVisual(
                (void *)SpellFx_SocketEffectVisualCb, node, &vis_ptr) == 0 &&
            owner->lpVtbl->AddMoveCallback(
                owner, (void *)SpellFx_SocketEffectMoveCb, node) == 0 &&
            owner->lpVtbl->AddDestroyCallback(
                owner, (void *)SpellFx_SocketEffectDestroyCb, node) == 0) {
            vis = vis_ptr;
            owner->lpVtbl->AddVisual(owner, vis);
            vis->lpVtbl->Release(vis);
            return 1U;
        }
        LocalFree(node);
    }

    if (vis_ptr != NULL) {
        vis = vis_ptr;
        vis->lpVtbl->Release(vis);
    }
    return 0U;
}

u32 SpellFx_SocketEffectVisualCb(void *vis, void *ctx, s32 reason, void *dev, void *vp)
{
    MidgardParticleBillboardNode *bb = ctx;
    MidgardParticleBillboardNode bb_copy;

    (void)vis;
    (void)dev;
    (void)vp;
    if (reason == 0) {
        return 1U;
    }
    if (reason != 1) {
        return 0U;
    }

    bb_copy = *bb;
    Actor_SubmitParticleBillboard(&bb_copy);
    bb_copy.size_a /= 2.0f;
    bb_copy.z_bias = 0.0f;
    Actor_SubmitParticleBillboard(&bb_copy);
    return 0U;
}

void SpellFx_SocketEffectMoveCb(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    MidgardParticleBillboardNode *node = ctx;
    f32 mat[16];

    (void)delta_s;
    frame->lpVtbl->GetTransform(frame, mat);
    node->size_b = mat[0] * node->size_a;
    node->size_c = mat[5] * node->size_a;
}

void SpellFx_SocketEffectDestroyCb(void *obj, void *ctx)
{
    (void)obj;
    LocalFree(ctx);
}
