#ifndef MIDGARD_TYPES_AUDIO_H
#define MIDGARD_TYPES_AUDIO_H

/* =========================================================================
 * DirectSound SFX & MCI / Threaded WAV Background Music Types
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef struct MidgardSoundChannel {
    M_IDirectSoundBuffer *buffer;
    M_IDirectSound3DBuffer *buffer_3d;
    u32 base_freq;
    s32 volume;
    s32 pan;
    s32 is_3d;
    s32 is_looping;
    s32 in_use;
} MidgardSoundChannel;

typedef struct MidgardDirectSoundState {
    M_IDirectSound *dsound;
    M_IDirectSoundBuffer *primary_buffer;
    M_IDirectSound3DListener *listener;
    M_HWND owner_hwnd;
    s32 supports_3d;
    s32 timer_id;
    s32 initialized;
    s32 master_sfx_volume;
    s32 sfx_volume_pct;
    s32 bgm_volume_pct;
    M_IDirectSoundBuffer *sfx_buffers[16];
    M_IDirectSound3DBuffer *sfx_buffers_3d[16];
    M_IDirectSoundBuffer *pending_sfx_buffers[64];
    s32 *pending_sfx_flags[64];
    s32 pending_sfx_count;
    MidgardSoundChannel channels[32];
} MidgardDirectSoundState;

typedef struct MidgardCdTrackTime {
    u8 minutes;
    u8 seconds;
    u8 frames;
} MidgardCdTrackTime;

typedef struct MidgardRiffWavHeader {
    u8 riff_tag[4];
    u32 file_size;
    u8 wave_fmt_tag[8];
    u32 fmt_chunk_size;
    u16 audio_format;
    u16 channels;
    u32 sample_rate;
    u32 byte_rate;
    u16 block_align;
    u16 bits_per_sample;
    u8 data_tag[4];
    u32 data_bytes;
} MidgardRiffWavHeader;

typedef struct MidgardBgmState {
    M_MCIDEVICEID mci_device_id;
    M_HWND music_hwnd;
    M_HANDLE bgm_thread;
    u32 bgm_thread_id;
    s32 active_track;
    s32 current_track_index;
    s32 track_count;
    s32 fade_step;
    s32 loop_enabled;
    s32 is_playing;
    s32 is_paused;
    s32 is_ready;
    s32 use_wav_streaming;
    s32 bgm_volume;
    s32 max_volume;
    s32 saved_aux_volume;
    u32 playback_start_ms;
    M_WAVEFORMATEX stream_format;
    M_IDirectSoundBuffer *stream_buffer;
    MidgardCdTrackTime track_lengths[50];
    char pending_wav_path[260];
    char current_wav_path[260];
    char music_root_dir[260];
} MidgardBgmState;

#endif /* MIDGARD_TYPES_AUDIO_H */
