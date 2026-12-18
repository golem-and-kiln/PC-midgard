/* Direct3DRM scene graph, frame transforms, material/light helpers and cached X-file loaders. */

#include <string.h>

#include "game_globals.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"

u32 D3drm_BppToDdbdFlag(s32 bpp)
{
    switch (bpp) {
    case 1:
        return 0x4000U;
    case 2:
        return 0x2000U;
    case 4:
        return 0x1000U;
    case 8:
        return 0x0800U;
    case 16:
        return 0x0400U;
    case 24:
        return 0x0200U;
    case 32:
        return 0x0100U;
    default:
        return 0;
    }
}

M_HRESULT D3drm_SetSceneBackgroundImageFile(const char *file_path)
{
    M_IDirect3DRMTexture *tex = NULL;
    M_HRESULT hr;

    hr = g_render_ctx.d3drm1->lpVtbl->LoadTexture(g_render_ctx.d3drm1, file_path, &tex);
    if (hr == 0) {
        hr = g_render_ctx.scene_frame->lpVtbl->SetSceneBackgroundImage(g_render_ctx.scene_frame, tex);
    }
    if (tex != NULL) {
        tex->lpVtbl->Release(tex);
    }
    return hr;
}

M_HRESULT D3drm_WalkFrameHierarchy(
    M_IDirect3DRMFrame *frame, void *user_ctx,
    s32 (*frame_cb)(M_IDirect3DRMFrame *, void *),
    s32 (*visual_cb)(M_IDirect3DRMFrame *, void *, void *))
{
    M_IDirect3DRMVisualArray *visuals = NULL;
    M_IDirect3DRMFrameArray *children = NULL;
    void *visual = NULL;
    M_IDirect3DRMFrame *child = NULL;
    M_HRESULT hr;
    u32 idx;
    u32 count;
    s32 stop_walk = 0;

    hr = frame->lpVtbl->GetVisuals(frame, &visuals);
    if (hr == 0) {
        hr = frame->lpVtbl->GetChildren(frame, &children);
    }
    if (hr == 0) {
        count = visuals->lpVtbl->GetSize(visuals);
        for (idx = 0; idx < count; idx++) {
            visuals->lpVtbl->GetElement(visuals, idx, &visual);
            if (visual_cb != NULL && visual_cb(frame, visual, user_ctx) == 0) {
                if (visual != NULL && ((M_IUnknown *)visual)->lpVtbl->Release(visual) == 0) {
                    visual = NULL;
                }
                stop_walk = 1;
                break;
            }
            if (visual != NULL && ((M_IUnknown *)visual)->lpVtbl->Release(visual) == 0) {
                visual = NULL;
            }
        }

        if (stop_walk == 0) {
            count = children->lpVtbl->GetSize(children);
            for (idx = 0; idx < count; idx++) {
                children->lpVtbl->GetElement(children, idx, (void **)&child);
                if (frame_cb != NULL && frame_cb(child, user_ctx) == 0) {
                    if (child != NULL && child->lpVtbl->Release(child) == 0) {
                        child = NULL;
                    }
                    break;
                }
                D3drm_WalkFrameHierarchy(child, user_ctx, frame_cb, visual_cb);
                if (child != NULL && child->lpVtbl->Release(child) == 0) {
                    child = NULL;
                }
            }
        }
    }

    if (visuals != NULL && visuals->lpVtbl->Release(visuals) == 0) {
        visuals = NULL;
    }
    if (children != NULL) {
        children->lpVtbl->Release(children);
    }
    return hr;
}

M_HRESULT D3drm_CreateFrame(M_IDirect3DRMFrame **out_frame, M_IDirect3DRMFrame *parent)
{
    M_HRESULT hr;

    if (out_frame != &g_render_ctx.scene_frame && parent == NULL) {
        parent = g_render_ctx.scene_frame;
    }
    hr = g_render_ctx.d3drm1->lpVtbl->CreateFrame(g_render_ctx.d3drm1, parent, out_frame);
    if (parent != NULL && *out_frame != NULL) {
        if ((*out_frame)->lpVtbl->Release(*out_frame) == 0) {
            *out_frame = NULL;
        }
    }
    return hr;
}

M_HRESULT D3drm_DetachAndReleaseFrame(M_IDirect3DRMFrame **frame_ptr)
{
    M_IDirect3DRMFrame *parent = NULL;
    M_HRESULT hr;

    if (frame_ptr == NULL || *frame_ptr == NULL) {
        return 0;
    }
    hr = (*frame_ptr)->lpVtbl->GetParent(*frame_ptr, &parent);
    if (hr == 0) {
        (*frame_ptr)->lpVtbl->AddRef(*frame_ptr);
        if (parent != NULL) {
            parent->lpVtbl->DeleteChild(parent, *frame_ptr);
        }
        if (*frame_ptr != NULL && (*frame_ptr)->lpVtbl->Release(*frame_ptr) == 0) {
            *frame_ptr = NULL;
        }
    }
    return hr;
}

M_HRESULT D3drm_ResetCameraAndViewport(void *unused_ctx)
{
    M_HRESULT hr;
    u32 dev_w;
    u32 dev_h;

    (void)unused_ctx;
    D3drm_ReleaseCameraFrame();
    if (g_render_ctx.viewport != NULL &&
        g_render_ctx.viewport->lpVtbl->Release(g_render_ctx.viewport) == 0) {
        g_render_ctx.viewport = NULL;
    }

    hr = D3drm_CreateFrame(&g_render_ctx.camera_frame, NULL);
    if (hr == 0) {
        dev_w = g_render_ctx.d3drm_device->lpVtbl->GetWidth(g_render_ctx.d3drm_device);
        dev_h = g_render_ctx.d3drm_device->lpVtbl->GetHeight(g_render_ctx.d3drm_device);
        hr = g_render_ctx.d3drm->lpVtbl->CreateViewport(
            g_render_ctx.d3drm,
            g_render_ctx.d3drm_device,
            g_render_ctx.camera_frame,
            0, 0, dev_w, dev_h,
            &g_render_ctx.viewport);
        if (hr == 0) {
            hr = g_render_ctx.viewport->lpVtbl->SetFront(g_render_ctx.viewport, 1.0f);
        }
        if (hr == 0) {
            hr = g_render_ctx.viewport->lpVtbl->SetBack(g_render_ctx.viewport, 5000.0f);
        }
        if (hr == 0) {
            hr = g_render_ctx.viewport->lpVtbl->SetField(g_render_ctx.viewport, 0.5f);
        }
    }
    return hr;
}

void D3drm_ReleaseCameraFrame(void)
{
    if (g_render_ctx.camera_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&g_render_ctx.camera_frame);
    }
}

M_HRESULT D3drm_AddFrameLight(
    M_IDirect3DRMFrame *frame, u32 light_type, f32 r, f32 g, f32 b, M_IDirect3DRMLight **out_light)
{
    M_IDirect3DRMLight *light = NULL;
    M_HRESULT hr;

    hr = g_render_ctx.d3drm->lpVtbl->CreateLightRGB(g_render_ctx.d3drm, light_type, r, g, b, &light);
    if (hr == 0) {
        hr = frame->lpVtbl->AddLight(frame, light);
    }
    if (out_light != NULL) {
        *out_light = light;
    }
    if (light != NULL) {
        light->lpVtbl->Release(light);
    }
    return hr;
}

M_HRESULT D3drm_CreateAnimationSet(M_IDirect3DRMAnimationSet **out_anim_set)
{
    return g_render_ctx.d3drm->lpVtbl->CreateAnimationSet(g_render_ctx.d3drm, (void **)out_anim_set);
}

M_HRESULT D3drm_CreateMaterialWhite(M_IDirect3DRMMaterial **out_mat, f32 spec_power)
{
    M_HRESULT hr;

    hr = g_render_ctx.d3drm->lpVtbl->CreateMaterial(g_render_ctx.d3drm, spec_power, out_mat);
    if (*out_mat != NULL) {
        (*out_mat)->lpVtbl->SetEmissive(*out_mat, 0.0f, 0.0f, 0.0f);
        (*out_mat)->lpVtbl->SetSpecular(*out_mat, 0.15f, 0.15f, 0.15f);
    }
    return hr;
}

M_HRESULT D3drm_CreateMeshBuilder(M_IDirect3DRMMeshBuilder **out_builder)
{
    return g_render_ctx.d3drm->lpVtbl->CreateMeshBuilder(g_render_ctx.d3drm, out_builder);
}

M_HRESULT D3drm_CreateFace(M_IDirect3DRMFace **out_face)
{
    return g_render_ctx.d3drm->lpVtbl->CreateFace(g_render_ctx.d3drm, out_face);
}

M_HRESULT D3drm_CreateUserVisual(void *cb, void *arg, void **out_visual)
{
    return g_render_ctx.d3drm->lpVtbl->CreateUserVisual(g_render_ctx.d3drm, cb, arg, out_visual);
}

M_HRESULT D3drm_CreateShadowVisual(
    void *visual, M_IDirect3DRMLight *light, f32 px, f32 py, f32 pz,
    f32 nx, f32 ny, f32 nz, void **out_visual)
{
    return g_render_ctx.d3drm->lpVtbl->CreateShadow(
        g_render_ctx.d3drm, visual, light, px, py, pz, nx, ny, nz, out_visual);
}

M_HRESULT D3drm_SetRenderQuality(u32 quality)
{
    g_render_ctx.render_quality = (s32)quality;
    return g_render_ctx.d3drm_device->lpVtbl->SetQuality(g_render_ctx.d3drm_device, quality);
}

M_HRESULT D3drm_SetTextureQuality(u32 tex_quality)
{
    g_render_ctx.texture_quality = (s32)tex_quality;
    return g_render_ctx.d3drm_device->lpVtbl->SetTextureQuality(g_render_ctx.d3drm_device, tex_quality);
}

M_HRESULT D3drm_SetDitherEnable(M_BOOL dither)
{
    g_render_ctx.dither_enable = dither;
    return g_render_ctx.d3drm_device->lpVtbl->SetDither(g_render_ctx.d3drm_device, dither);
}

M_HRESULT D3drm_SetFramePosition(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->SetPosition(frame, ref, x, y, z);
}

M_HRESULT D3drm_GetFramePosition(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, MidgardVec3f *out_pos)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->GetPosition(frame, ref, out_pos);
}

M_HRESULT D3drm_SetFrameOrientation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    f32 dx, f32 dy, f32 dz, f32 ux, f32 uy, f32 uz)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->SetOrientation(frame, ref, dx, dy, dz, ux, uy, uz);
}

M_HRESULT D3drm_GetFrameOrientation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    MidgardVec3f *out_dir, MidgardVec3f *out_up)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->GetOrientation(frame, ref, out_dir, out_up);
}

M_HRESULT D3drm_SetFrameVelocity(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 vx, f32 vy, f32 vz, M_BOOL rot)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->SetVelocity(frame, ref, vx, vy, vz, rot);
}

M_HRESULT D3drm_GetFrameVelocity(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref,
    MidgardVec3f *out_vel, M_BOOL rot)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->GetVelocity(frame, ref, out_vel, rot);
}

M_HRESULT D3drm_SetFrameRotation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z, f32 theta)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->SetRotation(frame, ref, x, y, z, theta);
}

M_HRESULT D3drm_GetFrameRotation(
    M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *ref, MidgardVec3f *out_axis, f32 *out_theta)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->GetRotation(frame, ref, out_axis, out_theta);
}

M_HRESULT D3drm_LookAtFrame(M_IDirect3DRMFrame *frame, M_IDirect3DRMFrame *target, M_IDirect3DRMFrame *ref)
{
    if (ref == NULL) {
        ref = g_render_ctx.scene_frame;
    }
    return frame->lpVtbl->LookAt(frame, target, ref, 0);
}

M_HRESULT D3drm_SetSceneLightRGB(f32 r, f32 g, f32 b)
{
    M_IDirect3DRMVisualArray *lights = NULL;
    M_IDirect3DRMLight *light = NULL;
    M_HRESULT hr;

    if (g_render_ctx.scene_frame == NULL) {
        return 0;
    }

    hr = g_render_ctx.scene_frame->lpVtbl->GetLights(g_render_ctx.scene_frame, (void **)&lights);
    if (hr == 0) {
        if (lights->lpVtbl->GetSize(lights) == 0) {
            hr = g_render_ctx.d3drm->lpVtbl->CreateLightRGB(g_render_ctx.d3drm, 0, r, g, b, &light);
            if (hr == 0) {
                hr = g_render_ctx.scene_frame->lpVtbl->AddLight(g_render_ctx.scene_frame, light);
                if (hr == 0 && light != NULL) {
                    light->lpVtbl->Release(light);
                }
            }
        } else {
            lights->lpVtbl->GetElement(lights, 0, (void **)&light);
            if (lights->lpVtbl->Release(lights) == 0) {
                lights = NULL;
            }
            light->lpVtbl->SetColorRGB(light, r, g, b);
        }
    }
    return hr;
}

M_HRESULT D3drm_LoadCachedTexture(M_IDirect3DRMTexture **out_tex, const char *file_path)
{
    char work_path[260];
    MidgardTexCacheEntry *entries;
    M_HLOCAL grown;
    M_HRESULT hr;
    u32 idx;

    lstrcpyA(work_path, file_path);
    if (g_render_ctx.tex_cache_handle == NULL) {
        g_render_ctx.tex_cache_handle = LocalAlloc(M_LHND, sizeof(MidgardTexCacheEntry));
        if (g_render_ctx.tex_cache_handle == NULL) {
            return M_D3DRMERR_BADALLOC;
        }
    }

    entries = (MidgardTexCacheEntry *)LocalLock(g_render_ctx.tex_cache_handle);
    if (entries == NULL) {
        return M_D3DRMERR_BADALLOC;
    }

    for (idx = 0; idx < g_render_ctx.tex_cache_count; idx++) {
        if (lstrcmpiA(entries[idx].file_path, work_path) == 0) {
            entries[idx].texture->lpVtbl->AddRef(entries[idx].texture);
            *out_tex = entries[idx].texture;
            LocalUnlock(g_render_ctx.tex_cache_handle);
            return 0;
        }
    }
    LocalUnlock(g_render_ctx.tex_cache_handle);

    grown = LocalReAlloc(
        g_render_ctx.tex_cache_handle,
        (size_t)(g_render_ctx.tex_cache_count + 1U) * sizeof(MidgardTexCacheEntry),
        M_LMEM_ZEROINIT);
    if (grown == NULL) {
        return M_D3DRMERR_BADALLOC;
    }
    g_render_ctx.tex_cache_handle = grown;

    hr = g_render_ctx.d3drm1->lpVtbl->LoadTexture(g_render_ctx.d3drm1, work_path, out_tex);
    if (hr == 0 && *out_tex != NULL) {
        hr = (*out_tex)->lpVtbl->AddDestroyCallback(*out_tex, (void *)D3drm_TextureDestroyCallback, NULL);
        if (hr == 0) {
            entries = (MidgardTexCacheEntry *)LocalLock(g_render_ctx.tex_cache_handle);
            if (entries == NULL) {
                return M_D3DRMERR_BADALLOC;
            }
            entries[g_render_ctx.tex_cache_count].texture = *out_tex;
            lstrcpyA(entries[g_render_ctx.tex_cache_count].file_path, work_path);
            g_render_ctx.tex_cache_count++;
            LocalUnlock(g_render_ctx.tex_cache_handle);
        }
    }
    return hr;
}

void D3drm_TextureDestroyCallback(void *obj, void *arg)
{
    MidgardTexCacheEntry *entries;
    M_HLOCAL shrunk;
    u32 idx;

    (void)arg;
    if (g_render_ctx.tex_cache_handle == NULL) {
        return;
    }

    entries = (MidgardTexCacheEntry *)LocalLock(g_render_ctx.tex_cache_handle);
    if (entries == NULL) {
        return;
    }

    for (idx = 0; idx < g_render_ctx.tex_cache_count; idx++) {
        if ((void *)entries[idx].texture == obj) {
            break;
        }
    }

    if (idx == g_render_ctx.tex_cache_count) {
        LocalUnlock(g_render_ctx.tex_cache_handle);
        return;
    }

    g_render_ctx.tex_cache_count--;
    if (idx < g_render_ctx.tex_cache_count) {
        memmove(
            &entries[idx],
            &entries[idx + 1U],
            (size_t)(g_render_ctx.tex_cache_count - idx) * sizeof(MidgardTexCacheEntry));
    }
    LocalUnlock(g_render_ctx.tex_cache_handle);

    if (g_render_ctx.tex_cache_count == 0) {
        LocalFree(g_render_ctx.tex_cache_handle);
        g_render_ctx.tex_cache_handle = NULL;
    } else {
        shrunk = LocalReAlloc(
            g_render_ctx.tex_cache_handle,
            (size_t)(g_render_ctx.tex_cache_count + 1U) * sizeof(MidgardTexCacheEntry),
            M_LMEM_ZEROINIT);
        if (shrunk != NULL) {
            g_render_ctx.tex_cache_handle = shrunk;
        }
    }
}

M_HRESULT D3drm_LoadFrameHierarchy(
    M_IDirect3DRMFrame **out_frame, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **), M_IDirect3DRMFrame *parent)
{
    char work_path[260];
    M_D3DRMLOADMEMORY mem_load;
    void *asset_buf;
    size_t asset_size = 0;
    M_HRESULT hr = 1;

    lstrcpyA(work_path, file_path);
    if (parent == NULL) {
        parent = g_render_ctx.scene_frame;
    }
    if (tex_cb == NULL) {
        tex_cb = D3drm_LoadTextureCallback;
    }

    if (*out_frame != NULL || D3drm_CreateFrame(out_frame, parent) == 0) {
        asset_buf = Vfs_LoadPackedAsset(work_path, &asset_size);
        if (asset_buf != NULL) {
            mem_load.memory = asset_buf;
            mem_load.size = (u32)asset_size;
            hr = (*out_frame)->lpVtbl->Load(*out_frame, &mem_load, NULL, 2U, (void *)tex_cb, work_path);
            if (hr == 0) {
                LocalFree(asset_buf);
                D3drm_WalkFrameHierarchy(*out_frame, NULL, NULL, D3drm_SetMeshBuilderPerspectiveCallback);
            } else {
                LocalFree(asset_buf);
            }
        }
    }
    return hr;
}

void D3drm_LoadTextureCallback(const char *tex_name, void *context_path, M_IDirect3DRMTexture **out_tex)
{
    char resolved[260];
    char *scan;
    s32 len;

    lstrcpyA(resolved, (const char *)context_path);
    len = lstrlenA(resolved);
    scan = resolved + len;
    while (scan > resolved && *scan != ':' && *scan != '\\') {
        scan = CharPrevA(resolved, scan);
    }
    if (scan > resolved) {
        scan++;
    }
    lstrcpyA(scan, tex_name);
    D3drm_LoadCachedTexture(out_tex, resolved);
}

s32 D3drm_SetMeshBuilderPerspectiveCallback(M_IDirect3DRMFrame *unused_frame, void *visual, void *unused_ctx)
{
    M_IDirect3DRMMeshBuilder *mb = NULL;

    (void)unused_frame;
    (void)unused_ctx;
    if (((M_IUnknown *)visual)->lpVtbl->QueryInterface(visual, &M_IID_IDirect3DRMMeshBuilder2, (void **)&mb) == 0) {
        mb->lpVtbl->SetPerspective(mb, 1);
        if (mb != NULL) {
            mb->lpVtbl->Release(mb);
        }
    }
    return 1;
}

M_HRESULT D3drm_LoadMeshBuilderFile(
    M_IDirect3DRMMeshBuilder **out_mb, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **))
{
    char work_path[260];
    M_D3DRMLOADMEMORY mem_load;
    void *asset_buf;
    size_t asset_size = 0;
    M_HRESULT hr;

    lstrcpyA(work_path, file_path);
    if (tex_cb == NULL) {
        tex_cb = D3drm_LoadTextureCallback;
    }

    hr = D3drm_CreateMeshBuilder(out_mb);
    if (hr == 0) {
        asset_buf = Vfs_LoadPackedAsset(work_path, &asset_size);
        if (asset_buf != NULL) {
            mem_load.memory = asset_buf;
            mem_load.size = (u32)asset_size;
            hr = (*out_mb)->lpVtbl->Load(*out_mb, &mem_load, NULL, 2U, (void *)tex_cb, work_path);
            LocalFree(asset_buf);
            if (hr == 0) {
                hr = (*out_mb)->lpVtbl->GenerateNormals(*out_mb);
                if (hr == 0) {
                    (*out_mb)->lpVtbl->SetPerspective(*out_mb, 1);
                }
            }
        } else {
            hr = 1;
        }
    }
    return hr;
}

M_HRESULT D3drm_LoadAnimationSetFile(
    M_IDirect3DRMAnimationSet **out_anim_set, const char *file_path,
    void (*tex_cb)(const char *, void *, M_IDirect3DRMTexture **), M_IDirect3DRMFrame *root)
{
    char work_path[260];
    M_D3DRMLOADMEMORY mem_load;
    void *asset_buf;
    size_t asset_size = 0;
    M_HRESULT hr;

    lstrcpyA(work_path, file_path);
    if (tex_cb == NULL) {
        tex_cb = D3drm_LoadTextureCallback;
    }

    hr = D3drm_CreateAnimationSet(out_anim_set);
    if (hr == 0) {
        asset_buf = Vfs_LoadPackedAsset(work_path, &asset_size);
        if (asset_buf != NULL) {
            mem_load.memory = asset_buf;
            mem_load.size = (u32)asset_size;
            hr = (*out_anim_set)->lpVtbl->Load(
                *out_anim_set, &mem_load, NULL, 2U, (void *)tex_cb, work_path, root);
            LocalFree(asset_buf);
        } else {
            hr = 1;
        }
    }
    return hr;
}

M_HRESULT D3drm_SetSceneBackgroundRGB(f32 r, f32 g, f32 b)
{
    return g_render_ctx.scene_frame->lpVtbl->SetSceneBackgroundRGB(g_render_ctx.scene_frame, r, g, b);
}

M_HRESULT D3drm_SetSceneBackgroundColor(M_D3DCOLOR color)
{
    return g_render_ctx.scene_frame->lpVtbl->SetSceneBackground(g_render_ctx.scene_frame, color);
}
