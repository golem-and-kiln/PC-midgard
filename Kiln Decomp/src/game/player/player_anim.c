/* Actor skeleton hierarchy creation, .ANM and .WAV caching, and bone/socket bindings. */

#include <string.h>

#include "game_globals.h"
#include "player/player_anim.h"
#include "vfs/pak_loader.h"
#include "audio/dsound_sfx.h"
#include "render/d3drm_scene.h"
#include "combat/combat_core.h"
#include "actors/spell_effects.h"
#include "ui/hud_panels.h"

static const char *Player_GetFileBaseName(const char *path, char *out_buf)
{
    const char *scan;
    s32 len;

    lstrcpyA(out_buf, path);
    len = lstrlenA(out_buf);
    scan = out_buf + len;
    while (scan > out_buf && *scan != '\\' && *scan != ':') {
        scan = CharPrevA(out_buf, scan);
    }
    if (scan > out_buf) {
        scan++;
    }
    return scan;
}

MidgardAnmHeader *Player_LoadAnmAssetCached(const char *asset_path)
{
    char local_path[260];
    const char *base_name = Player_GetFileBaseName(asset_path, local_path);
    s32 slot;
    void *raw_mem;
    u8 *base_bytes;
    MidgardAnmHeader *anm;
    size_t x_size = 0U;
    u32 rel_off;
    void *rel_ptr;

    for (slot = 0; slot < MIDGARD_ANM_CACHE_COUNT; slot++) {
        if (lstrcmpiA(g_anim_file_cache[slot].file_name, base_name) == 0) {
            g_anim_file_cache[slot].ref_count++;
            return g_anim_file_cache[slot].header;
        }
    }

    for (slot = 0; slot < MIDGARD_ANM_CACHE_COUNT && g_anim_file_cache[slot].ref_count != 0; slot++) {
    }
    if (slot == MIDGARD_ANM_CACHE_COUNT) {
        return NULL;
    }

    raw_mem = Vfs_LoadPackedAsset(local_path, NULL);
    if (raw_mem == NULL) {
        return NULL;
    }

    base_bytes = raw_mem;
    anm = raw_mem;

    memcpy(&rel_off, base_bytes + 0x08, sizeof(rel_off));
    rel_ptr = base_bytes + rel_off;
    anm->anim_defs = rel_ptr;

    memcpy(&rel_off, base_bytes + 0x10, sizeof(rel_off));
    rel_ptr = base_bytes + rel_off;
    anm->track_defs = rel_ptr;

    memcpy(&rel_off, base_bytes + 0x18, sizeof(rel_off));
    rel_ptr = base_bytes + rel_off;
    anm->sfx_names = rel_ptr;

    memcpy(&rel_off, base_bytes + 0x20, sizeof(rel_off));
    rel_ptr = base_bytes + rel_off;
    anm->bone_names = rel_ptr;

    memcpy(&rel_off, base_bytes + 0x28, sizeof(rel_off));
    rel_ptr = base_bytes + rel_off;
    anm->trail_defs = rel_ptr;

    anm->x_file_mem = Vfs_LoadPackedAsset(
        Vfs_FormatAssetPath(MIDGARD_ASSET_CREATURE_MESH, anm->x_rel_path), &x_size);
    anm->x_file_size = (u32)x_size;
    if (anm->x_file_mem == NULL) {
        LocalFree(raw_mem);
        return NULL;
    }

    lstrcpyA(g_anim_file_cache[slot].file_name, base_name);
    g_anim_file_cache[slot].header = anm;
    g_anim_file_cache[slot].ref_count = 1;
    return anm;
}

void Player_ReleaseAnmAssetCached(MidgardAnmHeader *anm_data)
{
    s32 slot;

    for (slot = 0; slot < MIDGARD_ANM_CACHE_COUNT; slot++) {
        if (g_anim_file_cache[slot].header == anm_data) {
            break;
        }
    }
    if (slot == MIDGARD_ANM_CACHE_COUNT) {
        return;
    }

    g_anim_file_cache[slot].ref_count--;
    if (g_anim_file_cache[slot].ref_count == 0) {
        if (anm_data != NULL) {
            if (anm_data->x_file_mem != NULL) {
                LocalFree(anm_data->x_file_mem);
            }
            LocalFree(anm_data);
        }
        memset(&g_anim_file_cache[slot], 0, sizeof(MidgardAnmCacheEntry));
    }
}

s32 Player_LoadSfxCached(const char *wav_name, M_IDirectSoundBuffer **out_buf)
{
    s32 slot;
    M_IDirectSoundBuffer *src_buf;

    if (g_sfx_volume_enabled == 0) {
        return -1;
    }

    for (slot = 0; slot < MIDGARD_SFX_CACHE_COUNT; slot++) {
        if (lstrcmpiA(g_sfx_cache[slot].file_name, wav_name) == 0) {
            *out_buf = Audio_DuplicateSoundBuffer(g_sfx_cache[slot].buffer);
            if (*out_buf == NULL) {
                return -1;
            }
            g_sfx_cache[slot].ref_count++;
            return slot;
        }
    }

    src_buf = Audio_LoadWavSoundBuffer(
        Vfs_FormatAssetPath(MIDGARD_ASSET_WAVE, wav_name, 0x12, 0), 0x12U, 0U);
    *out_buf = Audio_DuplicateSoundBuffer(src_buf);
    if (*out_buf == NULL) {
        return -1;
    }

    for (slot = 0; slot < MIDGARD_SFX_CACHE_COUNT && g_sfx_cache[slot].ref_count != 0; slot++) {
    }
    if (slot >= MIDGARD_SFX_CACHE_COUNT) {
        return -1;
    }

    lstrcpyA(g_sfx_cache[slot].file_name, wav_name);
    g_sfx_cache[slot].buffer = *out_buf;
    *out_buf = Audio_DuplicateSoundBuffer(g_sfx_cache[slot].buffer);
    if (*out_buf == NULL) {
        if (g_sfx_cache[slot].buffer != NULL &&
            g_sfx_cache[slot].buffer->lpVtbl->Release(g_sfx_cache[slot].buffer) == 0U) {
            g_sfx_cache[slot].buffer = NULL;
        }
        return -1;
    }
    g_sfx_cache[slot].ref_count++;
    return slot;
}

void Player_AnimLoadTextureCallback(
    const char *tex_name, void *ctx_arg, M_IDirect3DRMTexture **out_tex)
{
    const char *path = Vfs_FormatAssetPath(MIDGARD_ASSET_TEXTURE, tex_name);
    (void)ctx_arg;
    D3drm_LoadCachedTexture(out_tex, path);
}

void Player_SocketOffsetMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s)
{
    M_HGLOBAL link_mem = ctx;
    MidgardBoneOffsetLink *link = GlobalLock(link_mem);

    (void)delta_s;
    D3drm_SetFramePosition(
        frame, link->bone_frame, link->offset.x, link->offset.y, link->offset.z);
    GlobalUnlock(link_mem);
}

void Player_SocketOffsetDestroyCallback(void *obj, void *ctx)
{
    M_HGLOBAL link_mem = ctx;
    MidgardBoneOffsetLink *link = GlobalLock(link_mem);

    (void)obj;
    if (link->child_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&link->child_frame);
    }
    GlobalUnlock(link_mem);
    GlobalFree(link_mem);
}

void Player_SocketFrameClearCallback(void *obj, void *ctx)
{
    M_HGLOBAL link_mem = ctx;
    MidgardBoneOffsetLink *link = GlobalLock(link_mem);

    (void)obj;
    if (link != NULL) {
        link->child_frame = NULL;
        GlobalUnlock(link_mem);
    }
}

s32 Player_ResolveBoneAnchors(M_IDirect3DRMFrame *frame, void *ctx)
{
    MidgardPlayerActor *actor = ctx;
    char full_name[80];
    const char *suffix;
    u32 remaining;
    s32 prefix_len;
    u32 bone_idx;
    u32 i;

    wsprintfA(full_name, "%d_", actor->actor_anim_slot);
    prefix_len = lstrlenA(full_name);
    remaining = (u32)(80 - prefix_len);
    frame->lpVtbl->GetName(frame, &remaining, full_name + prefix_len);

    suffix = full_name + prefix_len;
    while (*suffix != '\0' && *suffix != '_') {
        suffix = CharNextA(suffix);
    }
    if (*suffix != '\0') {
        suffix++;
    }

    for (bone_idx = 0U; bone_idx < actor->anm_data->bone_count; bone_idx++) {
        if (lstrcmpiA(suffix, actor->anm_data->bone_names + bone_idx * 16) == 0) {
            for (i = 0U; i < actor->track_count; i++) {
                if (actor->anim_tracks[i].track_def->bone_idx == (s32)bone_idx) {
                    actor->anim_tracks[i].bone_frame = frame;
                }
            }
            for (i = 0U; i < actor->trail_count; i++) {
                if (actor->trail_entries[i].trail_def->bone_idx == (s32)bone_idx) {
                    actor->trail_entries[i].attach_frame = frame;
                }
            }
            break;
        }
    }

    if (lstrcmpiA(suffix, "head") == 0) {
        actor->head_frame = frame;
    }
    if (lstrcmpiA(suffix, "bust") == 0) {
        actor->bust_frame = frame;
    }
    if (lstrcmpiA(suffix, "body") == 0) {
        actor->body_frame = frame;
    }
    if (lstrcmpiA(suffix, "L_palm") == 0) {
        actor->palm_left = frame;
    }
    if (lstrcmpiA(suffix, "R_palm") == 0) {
        actor->palm_right = frame;
    }
    if (lstrcmpiA(suffix, "L_knee") == 0) {
        actor->knee_left = frame;
    }
    if (lstrcmpiA(suffix, "R_knee") == 0) {
        actor->knee_right = frame;
    }
    if (lstrcmpiA(suffix, "L_foot") == 0) {
        actor->foot_left = frame;
    }
    if (lstrcmpiA(suffix, "R_foot") == 0) {
        actor->foot_right = frame;
    }
    if (lstrcmpiA(suffix, "Edge01") == 0) {
        actor->edge01_frame = frame;
    }
    if (lstrcmpiA(suffix, "Hilt01") == 0) {
        actor->hilt01_frame = frame;
    }

    if (suffix[0] > '/' && suffix[0] < ':') {
        M_IDirect3DRMFrame *parent_frame = NULL;
        M_IDirect3DRMFrame *proxy_frame = NULL;
        M_HGLOBAL link_mem = GlobalAlloc(2U, sizeof(MidgardBoneOffsetLink));
        MidgardBoneOffsetLink *link;

        frame->lpVtbl->GetParent(frame, &parent_frame);
        if (link_mem != NULL) {
            link = GlobalLock(link_mem);
            D3drm_GetFramePosition(frame, parent_frame, &link->offset);
            D3drm_CreateFrame(&proxy_frame, NULL);
            link->child_frame = proxy_frame;
            link->bone_frame = parent_frame;
            GlobalUnlock(link_mem);

            proxy_frame->lpVtbl->AddMoveCallback(
                proxy_frame, (void *)Player_SocketOffsetMoveCallback, link_mem);
            proxy_frame->lpVtbl->AddDestroyCallback(
                proxy_frame, (void *)Player_SocketFrameClearCallback, link_mem);
            parent_frame->lpVtbl->AddDestroyCallback(
                parent_frame, (void *)Player_SocketOffsetDestroyCallback, link_mem);
            if (suffix[0] == '0') {
                SpellFx_AttachSocketEffect(frame, parent_frame, suffix[1] - '0');
            }
        }
        if (parent_frame != NULL && parent_frame->lpVtbl->Release(parent_frame) == 0U) {
            parent_frame = NULL;
        }
    }

    frame->lpVtbl->SetName(frame, full_name);
    return 1;
}

s32 Player_ApplyFrameTextureCallback(M_IDirect3DRMFrame *frame, void *visual, void *ctx)
{
    MidgardPlayerActor *actor = ctx;
    M_IDirect3DRMFrame *vis_frame = visual;
    char full_name[80];
    const char *suffix;
    u32 remaining;
    s32 prefix_len;

    wsprintfA(full_name, "%d_", actor->actor_anim_slot);
    prefix_len = lstrlenA(full_name);
    remaining = (u32)(80 - prefix_len);
    vis_frame->lpVtbl->GetName(vis_frame, &remaining, full_name + prefix_len);

    suffix = full_name + prefix_len;
    while (*suffix != '\0' && *suffix != '_') {
        suffix = CharNextA(suffix);
    }
    if (*suffix != '\0') {
        suffix++;
    }

    if (lstrcmpiA(suffix, "L_palm") == 0 || lstrcmpiA(suffix, "R_palm") == 0) {
        frame->lpVtbl->DeleteVisual(frame, visual);
    } else {
        vis_frame->lpVtbl->SetName(vis_frame, full_name);
        if (g_shadow_quality_mode > 1) {
            void *shadow_vis = NULL;
            Hud_ShadowVisualCallback(frame, visual, &shadow_vis);
            if (shadow_vis != NULL) {
                M_IUnknown *unk = shadow_vis;
                unk->lpVtbl->Release(unk);
            }
        }
    }
    return 1;
}

s32 Player_ReleaseActorParts(void *actor_slot)
{
    MidgardPlayerActor *actor = actor_slot;
    u32 i;

    for (i = 0U; i < actor->trail_count; i++) {
        if (actor->trail_entries[i].trail_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&actor->trail_entries[i].trail_frame);
        }
    }

    for (i = 0U; i < actor->track_count; i++) {
        MidgardAnimTrackEntry *tr = &actor->anim_tracks[i];
        if (tr->sfx_buf != NULL) {
            tr->sfx_buf->lpVtbl->Stop(tr->sfx_buf);
            if (tr->sfx_3d_buf != NULL &&
                tr->sfx_3d_buf->lpVtbl->Release(tr->sfx_3d_buf) == 0U) {
                tr->sfx_3d_buf = NULL;
            }
            Player_ReleaseSfxCached(tr->sfx_buf, tr->sfx_cache_idx);
        }
    }

    if (actor->weapon_attach_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->weapon_attach_frame);
    }
    if (actor->shield_attach_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->shield_attach_frame);
    }
    if (actor->shadow_attach_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->shadow_attach_frame);
    }
    if (actor->weapon_trail_frame != NULL) {
        D3drm_DetachAndReleaseFrame(&actor->weapon_trail_frame);
    }

    Player_ReleaseAnmAssetCached(actor->anm_data);

    if (actor->anim_set != NULL &&
        actor->anim_set->lpVtbl->Release(actor->anim_set) == 0U) {
        actor->anim_set = NULL;
    }
    D3drm_DetachAndReleaseFrame(&actor->root_frame);

    if (actor == &g_player_actor) {
        g_app_state.player_cam_frame = NULL;
    }
    memset(actor, 0, sizeof(MidgardPlayerActor));
    return 1;
}

void Player_ReleaseSfxCached(M_IDirectSoundBuffer *buf, s32 cache_idx)
{
    if (buf != NULL) {
        buf->lpVtbl->Release(buf);
    }
    if (cache_idx >= 0) {
        g_sfx_cache[cache_idx].ref_count--;
        if (g_sfx_cache[cache_idx].ref_count == 0) {
            if (g_sfx_cache[cache_idx].buffer != NULL &&
                g_sfx_cache[cache_idx].buffer->lpVtbl->Release(g_sfx_cache[cache_idx].buffer) == 0U) {
                g_sfx_cache[cache_idx].buffer = NULL;
            }
            memset(&g_sfx_cache[cache_idx], 0, sizeof(MidgardSfxCacheEntry));
        }
    }
}

s32 Player_CreateCompanionActor(void *actor_slot, const char *asset_path)
{
    MidgardPlayerActor *actor = actor_slot;
    u32 i;
    u32 sfx_slot;

    memset(actor, 0, sizeof(MidgardPlayerActor));
    actor->struct_size = (s32)sizeof(MidgardPlayerActor);
    actor->actor_anim_slot = (s32)g_actor_id_counter;

    actor->anm_data = Player_LoadAnmAssetCached(asset_path);
    if (actor->anm_data == NULL ||
        D3drm_CreateFrame(&actor->root_frame, NULL) != 0 ||
        D3drm_CreateAnimationSet(&actor->anim_set) != 0 ||
        actor->anim_set->lpVtbl->Load(
            actor->anim_set, actor->anm_data->x_file_mem, NULL, 2U,
            (void *)Player_AnimLoadTextureCallback, actor, actor->root_frame) != 0 ||
        actor->root_frame->lpVtbl->AddMoveCallback(
            actor->root_frame, (void *)Combat_ProcessDropsAndVictory, actor) != 0) {
        if (actor->anm_data != NULL) {
            Player_ReleaseAnmAssetCached(actor->anm_data);
        }
        if (actor->root_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&actor->root_frame);
        }
        return 0;
    }

    actor->track_count = actor->anm_data->track_count;
    actor->trail_count = actor->anm_data->trail_count;
    D3drm_SetFramePosition(actor->root_frame, NULL, 0.0f, 0.0f, 0.0f);
    D3drm_WalkFrameHierarchy(
        actor->root_frame, actor,
        Player_ResolveBoneAnchors,
        Player_ApplyFrameTextureCallback);

    if (g_shadow_quality_mode < 2) {
        SpellFx_CreateActorShadowVisual(&actor->shadow_attach_frame, actor);
    }

    for (i = 0U; i < actor->track_count; i++) {
        MidgardAnmTrackDef *def = &actor->anm_data->track_defs[i];
        MidgardAnimTrackEntry *tr = &actor->anim_tracks[i];

        tr->track_def = def;
        if (g_sfx_volume_enabled != 0) {
            tr->sfx_cache_idx = Player_LoadSfxCached(
                actor->anm_data->sfx_names + def->sfx_idx * 16, &tr->sfx_buf);
        }
        tr->active_flag = 0;
    }

    for (i = 0U; i < actor->trail_count; i++) {
        MidgardAnmTrailDef *tdef = &actor->anm_data->trail_defs[i];
        MidgardWeaponTrailEntry *entry = &actor->trail_entries[i];

        entry->trail_def = tdef;
        for (sfx_slot = 0U; sfx_slot < 2U; sfx_slot++) {
            if (tdef->sfx_indices[sfx_slot] >= 0 && g_sfx_volume_enabled != 0) {
                entry->sfx_cache_indices[sfx_slot] = Player_LoadSfxCached(
                    actor->anm_data->sfx_names + tdef->sfx_indices[sfx_slot] * 16,
                    &entry->sfx_bufs[sfx_slot]);
            }
        }
    }

    g_actor_id_counter++;
    Combat_InitEncounterState(actor, 0, 0.0f);
    actor->active_flag = 1;
    return 1;
}
