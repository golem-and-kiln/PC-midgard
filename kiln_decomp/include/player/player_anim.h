#ifndef MIDGARD_PLAYER_PLAYER_ANIM_H
#define MIDGARD_PLAYER_PLAYER_ANIM_H

/* =========================================================================
 * Actor Skeleton Loading, .ANM/.WAV Asset Caching & Bone Socket Bindings
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/player.h"

s32 Player_CreateCompanionActor(void *actor_slot, const char *asset_path);
MidgardAnmHeader *Player_LoadAnmAssetCached(const char *asset_path);
void Player_ReleaseAnmAssetCached(MidgardAnmHeader *anm_data);
s32 Player_LoadSfxCached(const char *wav_name, M_IDirectSoundBuffer **out_buf);
void Player_AnimLoadTextureCallback(
    const char *tex_name, void *ctx_arg, M_IDirect3DRMTexture **out_tex);
s32 Player_ResolveBoneAnchors(M_IDirect3DRMFrame *frame, void *ctx);
void Player_SocketOffsetMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void Player_SocketOffsetDestroyCallback(void *obj, void *ctx);
void Player_SocketFrameClearCallback(void *obj, void *ctx);
s32 Player_ApplyFrameTextureCallback(M_IDirect3DRMFrame *frame, void *visual, void *ctx);
s32 Player_ReleaseActorParts(void *actor_slot);
void Player_ReleaseSfxCached(M_IDirectSoundBuffer *buf, s32 cache_idx);

#endif /* MIDGARD_PLAYER_PLAYER_ANIM_H */
