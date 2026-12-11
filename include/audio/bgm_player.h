#ifndef MIDGARD_AUDIO_BGM_PLAYER_H
#define MIDGARD_AUDIO_BGM_PLAYER_H

/* =========================================================================
 * Background Music Subsystem (CD Audio MCI & Streaming WAV Thread)
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/audio.h"

M_LRESULT Audio_CdAudioWndProc(M_HWND hwnd, M_UINT msg, M_WPARAM wparam, M_LPARAM lparam);
M_MCIERROR Audio_SendMciCommand(M_MCIDEVICEID device_id, M_UINT cmd, uintptr_t flags, uintptr_t param);
u32 Audio_QueryCdTrackLengths(void);
u32 Audio_StopCdDevice(void);
u32 Audio_BgmThreadProc(const char *wav_path);
M_LRESULT Audio_BgmWindowProc(M_HWND hwnd, M_UINT msg, M_WPARAM wparam, M_LPARAM lparam);
s32 Audio_CreateBgmWindow(M_HWND owner_hwnd, s32 use_wav_stream);
void Audio_DestroyBgmWindow(void);
void Audio_PlayBgm(s32 mci_track, const char *wav_path, M_WPARAM loop_flag, s32 start_immediately);
void Audio_StopBgm(void);
void Audio_SetBgmPause(M_WPARAM paused);
void Audio_SetBgmVolume(M_WPARAM volume);
void Audio_FadeBgmVolumeNoOp(void);
s32 Audio_IsBgmFading(void);
s32 Audio_GetBgmElapsedMs(void);
u32 Audio_IsBgmReady(void);
u32 Audio_IsBgmPlaying(void);
u32 Audio_IsBgmLooping(void);

#endif /* MIDGARD_AUDIO_BGM_PLAYER_H */
