/* DirectSound SFX initialization, WAV PCM loader, channel playback and 3D listener sync. */

#include <string.h>

#include "game_globals.h"
#include "audio/dsound_sfx.h"
#include "render/d3drm_scene.h"
#include "vfs/pak_loader.h"

static s32 Audio_Create3DApplyMode(void)
{
    return 0;
}

u32 Audio_GetBufferStatus(M_IDirectSoundBuffer *buf)
{
    u32 status = 0;

    buf->lpVtbl->GetStatus(buf, &status);
    return status;
}

u32 Audio_PlaySoundBuffer(M_IDirectSoundBuffer *buf, u32 flags)
{
    if ((Audio_GetBufferStatus(buf) & 1U) != 0) {
        buf->lpVtbl->SetCurrentPosition(buf, 0);
    }
    return (u32)buf->lpVtbl->Play(buf, 0, 0, flags);
}

u32 Audio_StartPollTimer(
    const char *wav_path, s32 volume, M_IDirectSoundBuffer **out_buf, M_IDirectSound3DBuffer **out_3d_buf)
{
    s32 slot;
    u32 create_caps;
    M_IDirectSoundBuffer *buf;

    (void)GetWindowLongA(g_dsound_state.owner_hwnd, -6);
    if (g_dsound_state.dsound == NULL) {
        return 0;
    }

    if (out_buf != NULL) {
        *out_buf = NULL;
    }
    if (out_3d_buf != NULL) {
        *out_3d_buf = NULL;
    }

    for (slot = 0; slot < 16 && g_dsound_state.sfx_buffers[slot] != NULL; slot++) {
    }
    if (slot == 16) {
        slot = 0;
    }

    if (g_dsound_state.sfx_buffers[slot] != NULL) {
        g_dsound_state.sfx_buffers[slot]->lpVtbl->Stop(g_dsound_state.sfx_buffers[slot]);
        Audio_StopPollTimer(g_dsound_state.owner_hwnd, 0, (uintptr_t)(slot + 9000), 0);
        g_dsound_state.sfx_buffers[slot] = NULL;
    }

    if (wav_path == NULL) {
        return 1;
    }

    create_caps = (out_3d_buf != NULL) ? 0xF2U : 0xE2U;
    buf = Audio_LoadWavSoundBuffer(wav_path, create_caps, 0);
    g_dsound_state.sfx_buffers[slot] = buf;
    if (buf == NULL) {
        return 0;
    }

    buf->lpVtbl->SetVolume(buf, volume);
    if (out_3d_buf != NULL) {
        buf->lpVtbl->QueryInterface(buf, &M_IID_IDirectSound3DBuffer, (void **)&g_dsound_state.sfx_buffers_3d[slot]);
        *out_3d_buf = g_dsound_state.sfx_buffers_3d[slot];
        if (*out_3d_buf != NULL) {
            (*out_3d_buf)->lpVtbl->SetMinDistance(*out_3d_buf, 0.1f, (u32)Audio_Create3DApplyMode());
            (*out_3d_buf)->lpVtbl->SetMaxDistance(*out_3d_buf, 30.0f, (u32)Audio_Create3DApplyMode());
        }
    }

    if (out_buf == NULL) {
        Audio_PlaySoundBuffer(g_dsound_state.sfx_buffers[slot], 0);
    } else {
        *out_buf = g_dsound_state.sfx_buffers[slot];
    }

    SetTimer(g_dsound_state.owner_hwnd, (size_t)(slot + 9000), 1000U, (void *)Audio_StopPollTimer);
    return 1;
}

void Audio_StopPollTimer(M_HWND hwnd, u32 msg, uintptr_t timer_id, u32 elapsed_ms)
{
    s32 slot = (s32)timer_id - 9000;

    (void)hwnd;
    (void)msg;
    if (slot < 0 || slot >= 16) {
        return;
    }

    if (elapsed_ms == 0 ||
        (g_dsound_state.sfx_buffers[slot] != NULL &&
         (Audio_GetBufferStatus(g_dsound_state.sfx_buffers[slot]) & 1U) == 0)) {
        KillTimer(g_dsound_state.owner_hwnd, (size_t)timer_id);
        if (g_dsound_state.sfx_buffers_3d[slot] != NULL &&
            g_dsound_state.sfx_buffers_3d[slot]->lpVtbl->Release(g_dsound_state.sfx_buffers_3d[slot]) == 0) {
            g_dsound_state.sfx_buffers_3d[slot] = NULL;
        }
        if (g_dsound_state.sfx_buffers[slot] != NULL &&
            g_dsound_state.sfx_buffers[slot]->lpVtbl->Release(g_dsound_state.sfx_buffers[slot]) == 0) {
            g_dsound_state.sfx_buffers[slot] = NULL;
        }
    }
}

u32 Audio_GetBufferPositions(M_IDirectSoundBuffer *buf, u32 *out_play_pos, u32 *out_write_pos)
{
    u32 play_pos = 0;
    u32 write_pos = 0;
    M_HRESULT hr;

    hr = buf->lpVtbl->GetCurrentPosition(buf, &play_pos, &write_pos);
    if (out_play_pos != NULL) {
        *out_play_pos = play_pos;
    }
    if (out_write_pos != NULL) {
        *out_write_pos = write_pos;
    }
    return (u32)hr;
}

M_IDirectSoundBuffer *Audio_CreateSoundBufferFromPcm(
    const void *pcm_data, u32 byte_count, u32 caps_flags, const M_WAVEFORMATEX *wfx)
{
    M_DSBUFFERDESC desc;
    M_IDirectSoundBuffer *buf = NULL;
    void *ptr1 = NULL;
    void *ptr2 = NULL;
    u32 len1 = 0;
    u32 len2 = 0;

    if (g_dsound_state.dsound == NULL) {
        return NULL;
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    desc.flags = caps_flags;
    desc.buffer_bytes = byte_count;
    desc.wave_format = (void *)wfx;

    if (g_dsound_state.dsound->lpVtbl->CreateSoundBuffer(g_dsound_state.dsound, &desc, &buf, NULL) != 0) {
        return NULL;
    }

    if (pcm_data == NULL) {
        return buf;
    }

    if (buf->lpVtbl->Lock(buf, 0, byte_count, &ptr1, &len1, &ptr2, &len2, 0) == 0) {
        memcpy(ptr1, pcm_data, len1);
        if (len2 != 0 && ptr2 != NULL) {
            memcpy(ptr2, (const u8 *)pcm_data + len1, len2);
        }
        if (buf->lpVtbl->Unlock(buf, ptr1, len1, ptr2, len2) == 0) {
            return buf;
        }
    }
    return NULL;
}

u32 Audio_ReadWavHeaderAndPcm(const char *wav_path, M_WAVEFORMATEX *out_wfx, void *out_pcm, u32 max_bytes)
{
    M_HANDLE file_handle;
    MidgardRiffWavHeader hdr;
    M_DWORD read_bytes = 0;
    u32 result_size = 0;

    file_handle = CreateFileA(
        wav_path, M_GENERIC_READ, 1U, NULL, M_OPEN_EXISTING, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle != M_INVALID_HANDLE_VALUE &&
        ReadFile(file_handle, &hdr, (M_DWORD)sizeof(hdr), &read_bytes, NULL) != 0 &&
        read_bytes == (M_DWORD)sizeof(hdr)) {
        if (out_pcm != NULL) {
            u32 to_read = (max_bytes < hdr.data_bytes) ? max_bytes : hdr.data_bytes;
            M_DWORD pcm_read = 0;
            if (ReadFile(file_handle, out_pcm, to_read, &pcm_read, NULL) == 0 || pcm_read != to_read) {
                CloseHandle(file_handle);
                return 0;
            }
        }
        result_size = (max_bytes == 0) ? hdr.data_bytes : ((max_bytes < hdr.data_bytes) ? max_bytes : hdr.data_bytes);
        if (out_wfx != NULL) {
            memset(out_wfx, 0, sizeof(*out_wfx));
            out_wfx->format_tag = 1;
            out_wfx->channels = hdr.channels;
            out_wfx->samples_per_sec = hdr.sample_rate;
            out_wfx->block_align = hdr.block_align;
            out_wfx->avg_bytes_per_sec = out_wfx->samples_per_sec * (u32)out_wfx->block_align;
            out_wfx->bits_per_sample = hdr.bits_per_sample;
        }
    }

    if (file_handle != M_INVALID_HANDLE_VALUE) {
        CloseHandle(file_handle);
    }
    return result_size;
}

M_IDirectSoundBuffer *Audio_LoadWavSoundBuffer(const char *wav_path, u32 caps_flags, u32 max_bytes)
{
    M_WAVEFORMATEX wfx;
    u32 pcm_bytes;
    void *pcm_buf = NULL;
    M_IDirectSoundBuffer *buf = NULL;

    pcm_bytes = Audio_ReadWavHeaderAndPcm(wav_path, &wfx, NULL, 0);
    if (pcm_bytes != 0) {
        if ((caps_flags & 2U) == 0 && max_bytes != 0) {
            pcm_bytes = max_bytes;
        }
        pcm_buf = LocalAlloc(M_LMEM_ZEROINIT, pcm_bytes);
        if (pcm_buf != NULL &&
            Audio_ReadWavHeaderAndPcm(wav_path, &wfx, pcm_buf, pcm_bytes) != 0) {
            buf = Audio_CreateSoundBufferFromPcm(pcm_buf, pcm_bytes, caps_flags, &wfx);
        }
    }

    if (pcm_buf != NULL) {
        LocalFree(pcm_buf);
    }
    return buf;
}

M_IDirectSoundBuffer *Audio_DuplicateSoundBuffer(M_IDirectSoundBuffer *orig_buf)
{
    M_IDirectSoundBuffer *dup = NULL;

    g_dsound_state.dsound->lpVtbl->DuplicateSoundBuffer(g_dsound_state.dsound, orig_buf, &dup);
    return dup;
}

M_IDirectSound3DListener *Audio_Query3DListener(void)
{
    M_IDirectSound3DListener *listener = NULL;

    g_dsound_state.primary_buffer->lpVtbl->QueryInterface(
        g_dsound_state.primary_buffer, &M_IID_IDirectSound3DListener, (void **)&listener);
    return listener;
}

M_HRESULT Audio_Update3DBufferFromFrame(
    M_IDirectSound3DBuffer *buf_3d, M_IDirect3DRMFrame *frame, u32 apply_mode)
{
    MidgardVec3f pos;
    MidgardVec3f vel;
    MidgardVec3f dir;
    MidgardVec3f up;
    M_HRESULT hr;

    (void)apply_mode;
    memset(&pos, 0, sizeof(pos));
    memset(&vel, 0, sizeof(vel));
    memset(&dir, 0, sizeof(dir));
    memset(&up, 0, sizeof(up));

    hr = buf_3d->lpVtbl->GetAllParameters(buf_3d, NULL);
    if (hr == 0 &&
        D3drm_GetFramePosition(frame, NULL, &pos) == 0 &&
        D3drm_GetFrameOrientation(frame, NULL, &dir, &up) == 0 &&
        D3drm_GetFrameVelocity(frame, NULL, &vel, 0) == 0) {
        hr = buf_3d->lpVtbl->SetPosition(buf_3d, pos.x, pos.y, pos.z, 0);
    }
    return hr;
}

M_HRESULT Audio_Update3DListenerFromFrame(
    M_IDirectSound3DListener *listener, M_IDirect3DRMFrame *frame, u32 apply_mode)
{
    MidgardVec3f pos;
    MidgardVec3f vel;
    M_HRESULT hr;

    (void)apply_mode;
    memset(&pos, 0, sizeof(pos));
    memset(&vel, 0, sizeof(vel));

    hr = listener->lpVtbl->GetAllParameters(listener, NULL);
    if (hr == 0 &&
        D3drm_GetFramePosition(frame, NULL, &pos) == 0 &&
        D3drm_GetFrameVelocity(frame, NULL, &vel, 0) == 0) {
        hr = listener->lpVtbl->SetPosition(listener, pos.x, pos.y, pos.z, 0);
    }
    return hr;
}

M_IDirectSound *Audio_InitializeDirectSound(M_HWND owner_hwnd)
{
    M_IDirectSound *ds = NULL;
    M_DSBUFFERDESC desc;
    M_WAVEFORMATEX wfx;
    M_IDirectSoundBuffer *probe_buf;
    M_IKsPropertySet *prop_set = NULL;
    u32 support = 0;

    if (g_dsound_state.dsound == NULL) {
        DirectSoundEnumerateA((void *)Audio_CreateSoundDevice, &ds);
    } else {
        ds = g_dsound_state.dsound;
    }

    if ((ds != NULL || DirectSoundCreate(NULL, &ds, NULL) == 0) &&
        ds->lpVtbl->SetCooperativeLevel(ds, owner_hwnd, 2) == 0) {
        memset(&desc, 0, sizeof(desc));
        desc.size = (u32)sizeof(desc);
        desc.flags = 0x11U;
        if (ds->lpVtbl->CreateSoundBuffer(ds, &desc, &g_dsound_state.primary_buffer, NULL) == 0) {
            memset(&wfx, 0, sizeof(wfx));
            wfx.format_tag = 1;
            wfx.channels = 2;
            wfx.samples_per_sec = 44100U;
            wfx.block_align = 4;
            wfx.avg_bytes_per_sec = 176400U;
            wfx.bits_per_sample = 16;

            g_dsound_state.primary_buffer->lpVtbl->SetFormat(g_dsound_state.primary_buffer, &wfx);
            if (g_dsound_state.primary_buffer->lpVtbl->Play(g_dsound_state.primary_buffer, 0, 0, 1U) == 0) {
                g_dsound_state.owner_hwnd = owner_hwnd;
                g_dsound_state.dsound = ds;
                memset(g_dsound_state.sfx_buffers, 0, sizeof(g_dsound_state.sfx_buffers));
                memset(g_dsound_state.sfx_buffers_3d, 0, sizeof(g_dsound_state.sfx_buffers_3d));

                wfx.format_tag = 1;
                wfx.channels = 1;
                wfx.samples_per_sec = 11025U;
                wfx.block_align = 2;
                wfx.avg_bytes_per_sec = 22050U;
                wfx.bits_per_sample = 16;

                g_dsound_state.supports_3d = 0;
                probe_buf = Audio_CreateSoundBufferFromPcm(NULL, 1024U, 0x12U, &wfx);
                if (probe_buf != NULL &&
                    probe_buf->lpVtbl->QueryInterface(probe_buf, &M_IID_IKsPropertySet, (void **)&prop_set) >= 0 &&
                    prop_set->lpVtbl->QuerySupport(prop_set, &M_GUID_DS3D_PROPSET_A, 0, &support) >= 0 &&
                    (support & 3U) == 3U &&
                    prop_set->lpVtbl->QuerySupport(prop_set, &M_GUID_DS3D_PROPSET_B, 0, &support) >= 0 &&
                    (support & 3U) == 3U) {
                    g_dsound_state.supports_3d = 1;
                }
                if (prop_set != NULL) {
                    prop_set->lpVtbl->Release(prop_set);
                }
                if (probe_buf != NULL) {
                    probe_buf->lpVtbl->Release(probe_buf);
                }
                return g_dsound_state.dsound;
            }
        }
    }

    Audio_ShutdownDirectSound();
    return NULL;
}

s32 Audio_CreateSoundDevice(void *guid, const char *driver_desc, const char *driver_name, M_IDirectSound **out_ds)
{
    char preferred_driver[256];
    M_IDirectSound *ds = NULL;

    (void)driver_name;
    preferred_driver[0] = '\0';
    Config_ReadRegistryValue("Main", "DirectSound", (u8 *)preferred_driver);
    if ((preferred_driver[0] != '\0' || guid == NULL) && strcmp(preferred_driver, driver_desc) != 0) {
        return 1;
    }

    if (DirectSoundCreate(NULL, &ds, NULL) == 0) {
        *out_ds = ds;
        return 0;
    }
    return 1;
}

void Audio_ShutdownDirectSound(void)
{
    if (g_dsound_state.primary_buffer != NULL) {
        if (g_dsound_state.primary_buffer->lpVtbl->Release(g_dsound_state.primary_buffer) == 0) {
            g_dsound_state.primary_buffer = NULL;
        }
    }
    if (g_dsound_state.dsound != NULL) {
        if (g_dsound_state.dsound->lpVtbl->Release(g_dsound_state.dsound) == 0) {
            g_dsound_state.dsound = NULL;
        }
    }
}
