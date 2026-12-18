#ifndef MIDGARD_AUDIO_DSOUND_SFX_H
#define MIDGARD_AUDIO_DSOUND_SFX_H

/* =========================================================================
 * DirectSound SFX Buffer Management, WAV Loading & 3D Positional Audio
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/audio.h"

u32 Audio_GetBufferStatus(M_IDirectSoundBuffer *buf);
u32 Audio_PlaySoundBuffer(M_IDirectSoundBuffer *buf, u32 flags);
u32 Audio_StartPollTimer(
    const char *wav_path, s32 volume, M_IDirectSoundBuffer **out_buf, M_IDirectSound3DBuffer **out_3d_buf);
void Audio_StopPollTimer(M_HWND hwnd, u32 msg, uintptr_t timer_id, u32 elapsed_ms);
u32 Audio_GetBufferPositions(M_IDirectSoundBuffer *buf, u32 *out_play_pos, u32 *out_write_pos);
M_IDirectSoundBuffer *Audio_CreateSoundBufferFromPcm(
    const void *pcm_data, u32 byte_count, u32 caps_flags, const M_WAVEFORMATEX *wfx);
u32 Audio_ReadWavHeaderAndPcm(const char *wav_path, M_WAVEFORMATEX *out_wfx, void *out_pcm, u32 max_bytes);
M_IDirectSoundBuffer *Audio_LoadWavSoundBuffer(const char *wav_path, u32 caps_flags, u32 max_bytes);
M_IDirectSoundBuffer *Audio_DuplicateSoundBuffer(M_IDirectSoundBuffer *orig_buf);
M_IDirectSound3DListener *Audio_Query3DListener(void);
M_HRESULT Audio_Update3DBufferFromFrame(
    M_IDirectSound3DBuffer *buf_3d, M_IDirect3DRMFrame *frame, u32 apply_mode);
M_HRESULT Audio_Update3DListenerFromFrame(
    M_IDirectSound3DListener *listener, M_IDirect3DRMFrame *frame, u32 apply_mode);
M_IDirectSound *Audio_InitializeDirectSound(M_HWND owner_hwnd);
s32 Audio_CreateSoundDevice(void *guid, const char *driver_desc, const char *driver_name, M_IDirectSound **out_ds);
void Audio_ShutdownDirectSound(void);

#endif /* MIDGARD_AUDIO_DSOUND_SFX_H */
