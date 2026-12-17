/* Background music controller: MCI Redbook CD-Audio and threaded DirectSound WAV streaming. */

#include <string.h>

#include "game_globals.h"
#include "audio/bgm_player.h"
#include "audio/dsound_sfx.h"

#define MIDGARD_BGM_RING_BYTES 0x20000U
#define MIDGARD_BGM_CHUNK_MIN  0x4000U

M_LRESULT Audio_CdAudioWndProc(M_HWND hwnd, M_UINT msg, M_WPARAM wparam, M_LPARAM lparam)
{
    if (msg < M_MM_MCINOTIFY + 1U) {
        if (msg == M_MM_MCINOTIFY) {
            M_MCI_SET_PARMS set_parms;
            M_MCI_PLAY_PARMS play_parms;
            s32 track_idx;

            if (wparam != 1U || g_bgm_state.loop_enabled == 0 || g_bgm_state.is_playing == 0) {
                return 0;
            }
            set_parms.callback = 0;
            set_parms.time_format = 10U;
            set_parms.audio = 0;
            if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_SET, 0x400U, (uintptr_t)&set_parms) != 0) {
                return 0;
            }
            memset(&play_parms, 0, sizeof(play_parms));
            track_idx = g_bgm_state.active_track - 1;
            play_parms.callback = (M_DWORD)(uintptr_t)hwnd;
            play_parms.from = (u32)g_bgm_state.active_track & 0xFFU;
            play_parms.to = (u32)g_bgm_state.active_track |
                ((u32)g_bgm_state.track_lengths[track_idx].minutes << 8) |
                ((u32)g_bgm_state.track_lengths[track_idx].seconds << 16) |
                ((u32)g_bgm_state.track_lengths[track_idx].frames << 24);
            if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_PLAY, 0x0DU, (uintptr_t)&play_parms) == 0) {
                g_bgm_state.playback_start_ms = timeGetTime();
            }
            return 0;
        }

        if (msg == M_WM_CREATE) {
            s32 attempt = 0;
            while (attempt < 10 && Audio_QueryCdTrackLengths() == 0) {
                attempt++;
            }
            if (attempt == 10) {
                return -1;
            }
            g_bgm_state.is_ready = 1;
            g_bgm_state.is_playing = 0;
            return 0;
        }

        if (msg == M_WM_DESTROY) {
            if (g_bgm_state.is_ready != 0) {
                Audio_StopCdDevice();
            }
        } else if (msg == M_WM_TIMER) {
            s32 next_vol = g_bgm_state.bgm_volume + g_bgm_state.fade_step;
            u32 packed_vol;

            if (next_vol > g_bgm_state.max_volume) {
                next_vol = g_bgm_state.max_volume;
            }
            if (next_vol < 0) {
                next_vol = 0;
            }
            g_bgm_state.bgm_volume = next_vol;
            packed_vol = ((u32)next_vol & 0xFFFFU) | (((u32)next_vol & 0xFFFFU) << 16);
            auxSetVolume((M_UINT)g_bgm_state.mci_device_id, packed_vol);
            if (g_bgm_state.bgm_volume == 0 || g_bgm_state.bgm_volume == g_bgm_state.max_volume) {
                g_bgm_state.fade_step = 0;
                KillTimer(hwnd, (size_t)wparam);
            }
            return 0;
        }
    } else {
        if (msg == M_WM_USER) {
            s32 track = (s32)lparam;
            M_MCI_OPEN_PARMSA open_parms;
            M_MCI_SET_PARMS set_parms;
            M_MCI_PLAY_PARMS play_parms;
            u32 play_flags;
            u32 raw_aux = 0;

            if (g_bgm_state.is_ready == 0 || track <= 0 || track > g_bgm_state.track_count) {
                return 0;
            }
            if (g_bgm_state.is_playing != 0 && track == g_bgm_state.current_track_index) {
                return 0;
            }

            g_bgm_state.loop_enabled = (wparam != 0) ? 1 : 0;
            Audio_StopCdDevice();
            g_bgm_state.active_track = track;
            if (g_bgm_state.is_paused != 0) {
                g_bgm_state.is_playing = 1;
                return 0;
            }

            memset(&open_parms, 0, sizeof(open_parms));
            open_parms.device_type = "cdaudio";
            if (Audio_SendMciCommand(0, M_MCI_OPEN, 0x2100U, (uintptr_t)&open_parms) != 0) {
                return 0;
            }
            g_bgm_state.mci_device_id = open_parms.device_id;

            set_parms.callback = 0;
            set_parms.time_format = 10U;
            set_parms.audio = 0;
            if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_SET, 0x400U, (uintptr_t)&set_parms) != 0) {
                return 0;
            }

            memset(&play_parms, 0, sizeof(play_parms));
            play_parms.callback = (M_DWORD)(uintptr_t)hwnd;
            play_parms.from = (u32)track & 0xFFU;
            play_parms.to = (u32)track |
                ((u32)g_bgm_state.track_lengths[track - 1].minutes << 8) |
                ((u32)g_bgm_state.track_lengths[track - 1].seconds << 16) |
                ((u32)g_bgm_state.track_lengths[track - 1].frames << 24);
            play_flags = 0x0CU | ((g_bgm_state.loop_enabled != 0) ? 1U : 0U);
            if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_PLAY, play_flags, (uintptr_t)&play_parms) != 0) {
                return 0;
            }

            g_bgm_state.playback_start_ms = timeGetTime();
            if (g_bgm_state.max_volume < 0) {
                if (auxGetVolume((M_UINT)g_bgm_state.mci_device_id, &raw_aux) == 0) {
                    g_bgm_state.max_volume = (s32)(raw_aux & 0xFFFFU);
                    g_bgm_state.bgm_volume = g_bgm_state.max_volume;
                } else {
                    g_bgm_state.max_volume = 0;
                }
            }
            g_bgm_state.is_playing = 1;
            g_bgm_state.current_track_index = track;
            return 1;
        }

        if (msg == M_WM_USER + 1U) {
            if (g_bgm_state.is_ready == 0) {
                return 0;
            }
            return (M_LRESULT)Audio_StopCdDevice();
        }

        if (msg == M_WM_USER + 2U) {
            if (g_bgm_state.is_playing != 0 && g_bgm_state.is_paused != (s32)wparam) {
                g_bgm_state.is_paused = (s32)wparam;
                if (wparam == 0) {
                    g_bgm_state.is_playing = 0;
                    SendMessageA(hwnd, M_WM_USER, (M_WPARAM)g_bgm_state.loop_enabled, g_bgm_state.active_track);
                } else {
                    Audio_StopCdDevice();
                }
            }
            return 0;
        }
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

M_MCIERROR Audio_SendMciCommand(M_MCIDEVICEID device_id, M_UINT cmd, uintptr_t flags, uintptr_t param)
{
    char error_buf[128];
    M_MCIERROR err = mciSendCommandA(device_id, cmd, flags, param);

    if (err != 0) {
        mciGetErrorStringA(err, error_buf, sizeof(error_buf));
    }
    return err;
}

u32 Audio_QueryCdTrackLengths(void)
{
    M_MCI_OPEN_PARMSA open_parms;
    M_MCI_SET_PARMS set_parms;
    M_MCI_STATUS_PARMS status_parms;
    s32 i;

    memset(&open_parms, 0, sizeof(open_parms));
    open_parms.device_type = "cdaudio";
    if (Audio_SendMciCommand(0, M_MCI_OPEN, 0x2100U, (uintptr_t)&open_parms) != 0) {
        return 0;
    }
    g_bgm_state.mci_device_id = open_parms.device_id;

    set_parms.callback = 0;
    set_parms.time_format = 10U;
    set_parms.audio = 0;
    if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_SET, 0x402U, (uintptr_t)&set_parms) != 0) {
        Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_CLOSE, 2U, 0);
        return 0;
    }

    memset(&status_parms, 0, sizeof(status_parms));
    status_parms.item = 3U;
    if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_STATUS, 0x102U, (uintptr_t)&status_parms) != 0) {
        Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_CLOSE, 2U, 0);
        return 0;
    }

    g_bgm_state.track_count = ((s32)status_parms.return_value < 51) ? (s32)status_parms.return_value : 50;
    for (i = 0; i < g_bgm_state.track_count; i++) {
        status_parms.item = 1U;
        status_parms.track = (M_DWORD)(i + 1);
        if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_STATUS, 0x112U, (uintptr_t)&status_parms) != 0) {
            g_bgm_state.track_count = i;
            break;
        }
        g_bgm_state.track_lengths[i].minutes = (u8)(status_parms.return_value & 0xFFU);
        g_bgm_state.track_lengths[i].seconds = (u8)((status_parms.return_value >> 8) & 0xFFU);
        g_bgm_state.track_lengths[i].frames = (u8)((status_parms.return_value >> 16) & 0xFFU);
    }

    Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_CLOSE, 0, 0);
    return 1;
}

u32 Audio_StopCdDevice(void)
{
    u32 packed_vol;

    if (g_bgm_state.is_playing == 0) {
        return 1;
    }

    if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_STOP, 2U, 0) != 0) {
        return 0;
    }

    g_bgm_state.bgm_volume = g_bgm_state.max_volume;
    packed_vol = ((u32)g_bgm_state.bgm_volume & 0xFFFFU) | (((u32)g_bgm_state.bgm_volume & 0xFFFFU) << 16);
    auxSetVolume((M_UINT)g_bgm_state.mci_device_id, packed_vol);

    if (Audio_SendMciCommand(g_bgm_state.mci_device_id, M_MCI_CLOSE, 2U, 0) != 0) {
        return 0;
    }

    g_bgm_state.is_playing = 0;
    g_bgm_state.is_paused = 0;
    return 1;
}

u32 Audio_BgmThreadProc(const char *wav_path)
{
    u32 pcm_total;
    u32 cursor_bytes;
    u32 ring_write_pos;
    u32 play_pos = 0;
    u32 silent_tail = 0;
    M_HANDLE file_handle;
    M_DWORD io_bytes = 0;
    M_DSBUFFERDESC desc;

    if (g_bgm_state.stream_buffer != NULL) {
        g_bgm_state.stream_buffer->lpVtbl->Stop(g_bgm_state.stream_buffer);
        if (g_bgm_state.stream_buffer->lpVtbl->Release(g_bgm_state.stream_buffer) == 0) {
            g_bgm_state.stream_buffer = NULL;
        }
    }

    pcm_total = Audio_ReadWavHeaderAndPcm(wav_path, NULL, NULL, 0);
    if (pcm_total == 0) {
        return 0;
    }

    g_bgm_state.stream_buffer = Audio_LoadWavSoundBuffer(wav_path, 0xE0U, MIDGARD_BGM_RING_BYTES);
    if (g_bgm_state.stream_buffer == NULL) {
        return 0;
    }

    memset(&desc, 0, sizeof(desc));
    desc.size = (u32)sizeof(desc);
    Audio_GetBufferPositions(g_bgm_state.stream_buffer, &ring_write_pos, NULL);
    g_bgm_state.stream_buffer->lpVtbl->SetVolume(
        g_bgm_state.stream_buffer, (g_bgm_state.bgm_volume - 100) * 100);
    if (g_bgm_state.is_paused == 0) {
        Audio_PlaySoundBuffer(g_bgm_state.stream_buffer, 1U);
    }

    cursor_bytes = MIDGARD_BGM_RING_BYTES;
    file_handle = CreateFileA(
        wav_path, M_GENERIC_READ, 1U, NULL, M_OPEN_EXISTING, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle != M_INVALID_HANDLE_VALUE) {
        SetFilePointer(file_handle, (s32)(cursor_bytes + 0x2CU), NULL, M_FILE_BEGIN);
    }
    g_bgm_state.is_playing = 1;
    lstrcpyA(g_bgm_state.current_wav_path, wav_path);

    while (g_bgm_state.is_playing != 0) {
        u32 free_bytes;
        void *p1 = NULL;
        void *p2 = NULL;
        u32 sz1 = 0;
        u32 sz2 = 0;
        u32 remaining;

        Audio_GetBufferPositions(g_bgm_state.stream_buffer, &play_pos, NULL);
        free_bytes = ((play_pos + MIDGARD_BGM_RING_BYTES) - ring_write_pos) % MIDGARD_BGM_RING_BYTES;
        if (free_bytes < MIDGARD_BGM_CHUNK_MIN) {
            Sleep(100U);
            continue;
        }

        if (g_bgm_state.stream_buffer->lpVtbl->Lock(
                g_bgm_state.stream_buffer, ring_write_pos, free_bytes, &p1, &sz1, &p2, &sz2, 0) != 0) {
            Audio_StopBgm();
            break;
        }

        {
            u8 *dst = (u8 *)p1;
            u32 chunk = sz1;
            remaining = pcm_total - cursor_bytes;
            if (remaining < sz1) {
                if (silent_tail == 0 && file_handle != M_INVALID_HANDLE_VALUE) {
                    ReadFile(file_handle, p1, remaining, &io_bytes, NULL);
                } else {
                    memset(p1, 0, remaining);
                }
                chunk -= remaining;
                dst += remaining;
                cursor_bytes = 0;
                if (file_handle != M_INVALID_HANDLE_VALUE) {
                    SetFilePointer(file_handle, 0x2C, NULL, M_FILE_BEGIN);
                }
                if (g_bgm_state.loop_enabled == 0) {
                    silent_tail = 1;
                }
            }
            if (silent_tail == 0 && file_handle != M_INVALID_HANDLE_VALUE) {
                ReadFile(file_handle, dst, chunk, &io_bytes, NULL);
            } else {
                memset(dst, 0, chunk);
            }
            cursor_bytes += chunk;
        }

        if (sz2 != 0 && p2 != NULL) {
            u8 *dst2 = (u8 *)p2;
            u32 chunk2 = sz2;
            remaining = pcm_total - cursor_bytes;
            if (remaining < sz2) {
                if (silent_tail == 0 && file_handle != M_INVALID_HANDLE_VALUE) {
                    ReadFile(file_handle, p2, remaining, &io_bytes, NULL);
                } else {
                    memset(p2, 0, remaining);
                }
                chunk2 -= remaining;
                dst2 += remaining;
                cursor_bytes = 0;
                if (file_handle != M_INVALID_HANDLE_VALUE) {
                    SetFilePointer(file_handle, 0x2C, NULL, M_FILE_BEGIN);
                }
                if (g_bgm_state.loop_enabled == 0) {
                    silent_tail = 1;
                }
            }
            if (silent_tail == 0 && file_handle != M_INVALID_HANDLE_VALUE) {
                ReadFile(file_handle, dst2, chunk2, &io_bytes, NULL);
            } else {
                memset(dst2, 0, chunk2);
            }
            cursor_bytes += chunk2;
        }

        g_bgm_state.stream_buffer->lpVtbl->Unlock(g_bgm_state.stream_buffer, p1, sz1, p2, sz2);
        ring_write_pos = play_pos;
        Sleep(100U);
    }

    if (file_handle != M_INVALID_HANDLE_VALUE) {
        CloseHandle(file_handle);
    }
    if (g_bgm_state.stream_buffer != NULL) {
        g_bgm_state.stream_buffer->lpVtbl->Stop(g_bgm_state.stream_buffer);
        if (g_bgm_state.stream_buffer->lpVtbl->Release(g_bgm_state.stream_buffer) == 0) {
            g_bgm_state.stream_buffer = NULL;
        }
    }
    g_bgm_state.is_playing = 0;
    ExitThread(1U);
    return 0;
}

M_LRESULT Audio_BgmWindowProc(M_HWND hwnd, M_UINT msg, M_WPARAM wparam, M_LPARAM lparam)
{
    M_DWORD exit_code = 0;
    M_DWORD thread_id = 0;

    if (msg < M_WM_USER + 2U) {
        if (msg == M_WM_USER + 1U) {
            if (g_bgm_state.bgm_thread != NULL) {
                g_bgm_state.is_playing = 0;
                WaitForSingleObject(g_bgm_state.bgm_thread, 1000U);
                GetExitCodeThread(g_bgm_state.bgm_thread, &exit_code);
                if (exit_code == 0x103U) {
                    TerminateThread(g_bgm_state.bgm_thread, 1U);
                    g_bgm_state.bgm_thread = NULL;
                }
            }
            g_bgm_state.is_playing = 0;
            g_bgm_state.is_paused = 0;
            return 0;
        }

        if (msg == M_WM_CREATE) {
            if (g_dsound_state.dsound == NULL) {
                return -1;
            }
            g_bgm_state.is_ready = 1;
            g_bgm_state.is_playing = 0;
            return 0;
        }

        if (msg == M_WM_DESTROY) {
            if (g_bgm_state.bgm_thread != NULL) {
                g_bgm_state.is_playing = 0;
                WaitForSingleObject(g_bgm_state.bgm_thread, 1000U);
                GetExitCodeThread(g_bgm_state.bgm_thread, &exit_code);
                if (exit_code == 0x103U) {
                    TerminateThread(g_bgm_state.bgm_thread, 1U);
                    g_bgm_state.bgm_thread = NULL;
                }
            }
            g_bgm_state.is_playing = 0;
        } else if (msg == M_WM_USER) {
            const char *wav_path = (const char *)(uintptr_t)lparam;
            if (g_bgm_state.is_ready == 0) {
                return 0;
            }
            if (g_bgm_state.is_playing != 0 && lstrcmpiA(wav_path, g_bgm_state.current_wav_path) == 0) {
                return 0;
            }
            if (g_bgm_state.bgm_thread != NULL) {
                g_bgm_state.is_playing = 0;
                WaitForSingleObject(g_bgm_state.bgm_thread, 1000U);
                GetExitCodeThread(g_bgm_state.bgm_thread, &exit_code);
                if (exit_code == 0x103U) {
                    return 0;
                }
            }
            g_bgm_state.loop_enabled = (wparam != 0) ? 1 : 0;
            g_bgm_state.bgm_thread = CreateThread(
                NULL, 0x1000U, (void *)Audio_BgmThreadProc, (void *)(uintptr_t)lparam, 0, &thread_id);
            return 0;
        }
    } else {
        if (msg == M_WM_USER + 2U) {
            if (g_bgm_state.is_playing != 0 && g_bgm_state.is_paused != (s32)wparam &&
                g_bgm_state.stream_buffer != NULL) {
                if (wparam == 0) {
                    Audio_PlaySoundBuffer(g_bgm_state.stream_buffer, 1U);
                } else {
                    g_bgm_state.stream_buffer->lpVtbl->Stop(g_bgm_state.stream_buffer);
                }
            }
            g_bgm_state.is_paused = (s32)wparam;
            return 0;
        }
        if (msg == M_WM_USER + 3U) {
            g_bgm_state.bgm_volume = (s32)wparam;
            if (g_bgm_state.is_playing != 0 && g_bgm_state.stream_buffer != NULL) {
                g_bgm_state.stream_buffer->lpVtbl->SetVolume(
                    g_bgm_state.stream_buffer, ((s32)wparam - 100) * 100);
            }
        }
    }

    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

s32 Audio_CreateBgmWindow(M_HWND owner_hwnd, s32 use_wav_stream)
{
    M_WNDCLASSA wc;
    M_HINSTANCE inst;

    inst = (M_HINSTANCE)(uintptr_t)GetWindowLongA(owner_hwnd, -6);
    g_bgm_state.use_wav_streaming = use_wav_stream;
    if (use_wav_stream == 0) {
        wc.wnd_proc = (void *)Audio_CdAudioWndProc;
    } else if (use_wav_stream == 1) {
        wc.wnd_proc = (void *)Audio_BgmWindowProc;
    } else {
        return 0;
    }

    wc.style = 0;
    wc.cls_extra = 0;
    wc.wnd_extra = 0;
    wc.instance = inst;
    wc.icon = NULL;
    wc.cursor = NULL;
    wc.background = NULL;
    wc.menu_name = NULL;
    wc.class_name = "MUSIC";

    RegisterClassA(&wc);
    if (g_bgm_state.music_hwnd != NULL) {
        DestroyWindow(g_bgm_state.music_hwnd);
    }
    g_bgm_state.music_hwnd = CreateWindowExA(
        0x40000U, "MUSIC", "MUSIC", 0, 0, 0, 0, 0, owner_hwnd, NULL, inst, NULL);
    return (g_bgm_state.music_hwnd != NULL) ? 1 : 0;
}

void Audio_DestroyBgmWindow(void)
{
    M_HINSTANCE inst;

    if (g_bgm_state.music_hwnd != NULL) {
        Audio_StopBgm();
        Audio_FadeBgmVolumeNoOp();
        inst = (M_HINSTANCE)(uintptr_t)GetWindowLongA(g_bgm_state.music_hwnd, -6);
        if (DestroyWindow(g_bgm_state.music_hwnd) != 0) {
            UnregisterClassA("MUSIC", inst);
            g_bgm_state.music_hwnd = NULL;
        }
    }
}

void Audio_PlayBgm(s32 mci_track, const char *wav_path, M_WPARAM loop_flag, s32 start_immediately)
{
    lstrcpyA(g_bgm_state.pending_wav_path, wav_path);
    if (g_bgm_state.music_hwnd != NULL) {
        g_bgm_state.is_paused = (start_immediately == 0) ? 1 : 0;
        if (g_bgm_state.use_wav_streaming == 0) {
            SendMessageA(g_bgm_state.music_hwnd, M_WM_USER, loop_flag, (M_LPARAM)mci_track);
        } else if (g_bgm_state.use_wav_streaming == 1) {
            SendMessageA(g_bgm_state.music_hwnd, M_WM_USER, loop_flag, (M_LPARAM)(uintptr_t)g_bgm_state.pending_wav_path);
        }
    }
}

void Audio_StopBgm(void)
{
    if (g_bgm_state.music_hwnd != NULL) {
        SendMessageA(g_bgm_state.music_hwnd, M_WM_USER + 1U, 0, 0);
    }
}

void Audio_SetBgmPause(M_WPARAM paused)
{
    if (g_bgm_state.music_hwnd != NULL) {
        SendMessageA(g_bgm_state.music_hwnd, M_WM_USER + 2U, paused, 0);
    }
}

void Audio_SetBgmVolume(M_WPARAM volume)
{
    if (g_bgm_state.music_hwnd != NULL) {
        SendMessageA(g_bgm_state.music_hwnd, M_WM_USER + 3U, volume, 0);
    }
}

void Audio_FadeBgmVolumeNoOp(void)
{
}

s32 Audio_IsBgmFading(void)
{
    return (g_bgm_state.fade_step != 0) ? 1 : 0;
}

s32 Audio_GetBgmElapsedMs(void)
{
    if (g_bgm_state.music_hwnd == NULL || g_bgm_state.is_playing == 0) {
        return 0;
    }
    return (s32)(timeGetTime() - g_bgm_state.playback_start_ms);
}

u32 Audio_IsBgmReady(void)
{
    return (u32)g_bgm_state.is_ready;
}

u32 Audio_IsBgmPlaying(void)
{
    return (u32)g_bgm_state.is_playing;
}

u32 Audio_IsBgmLooping(void)
{
    return (u32)g_bgm_state.loop_enabled;
}
