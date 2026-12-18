/* Application entrypoint, main window loop, cheat codes, AVI overlay and EAX audio sync. */

#include <string.h>

#include "game_globals.h"
#include "app/win_main.h"
#include "app/setup_dialog.h"
#include "core/game_loop.h"
#include "vfs/pak_loader.h"
#include "video/avi_player.h"
#include "audio/dsound_sfx.h"
#include "audio/bgm_player.h"
#include "input/dinput_joy.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_device.h"
#include "render/ddraw_surface.h"
#include "combat/status_table.h"
#include "gameplay/item_system.h"
#include "player/player_anim.h"
#include "player/player_magic.h"
#include "dungeon/dungeon_loader.h"
#include "actors/actor_ai.h"
#include "ui/hud_panels.h"
#include "town/town_scene.h"

#define APP_MENU_QUIT_ON_KEY          0x9C44U
#define APP_MENU_QUALITY_HIGH         0x9C45U
#define APP_MENU_WINDOWED             0x9C49U
#define APP_MENU_FILTER               0x9C52U
#define APP_MENU_DITHER               0x9C53U
#define APP_MENU_FPS_OVERLAY          0x9C54U
#define APP_MENU_SPEED_1X             0x9C57U
#define APP_MENU_SPEED_2X             0x9C58U
#define APP_MENU_SPEED_5X             0x9C59U
#define APP_MENU_SPEED_10X            0x9C5AU
#define APP_ID_ICON_MAIN              0x0065U
#define APP_ID_ACCEL_MAIN             0x006BU
#define APP_ID_CURSOR_MAIN            0x006DU
#define APP_ID_DLG_SETUP              0x0078U
#define APP_VK_PAUSE                  0x0013U
#define APP_VK_SPACE                  0x0020U
#define APP_EAX_REVERB_ID             0x0001U
#define APP_D3D_DRIVER_BASE_MENU_ID   1000
#define APP_MODE_BASE_MENU_ID         2000

s32 App_ConsumeCheatCode(const char *code)
{
    s32 buf_len = lstrlenA(g_app_state.cheat_input_buf);
    s32 code_len = lstrlenA(code);
    s32 cmp;

    if (buf_len < code_len) {
        return 0;
    }
    cmp = lstrcmpiA(code, g_app_state.cheat_input_buf + (buf_len - code_len));
    if (cmp == 0) {
        g_app_state.cheat_input_buf[0] = '\0';
        return 1;
    }
    return 0;
}

void App_SetMovieProgress(f32 progress)
{
    if (g_avi_overlay.stream != NULL && g_app_state.movie_progress >= 0.0f) {
        g_app_state.movie_progress = progress;
    }
}

f32 App_GetMovieProgress(void)
{
    return g_app_state.movie_progress;
}

void App_StopMovieOverlay(void)
{
    if (g_avi_overlay.stream != NULL) {
        Video_CloseAviStream(&g_avi_overlay);
    }
    g_app_state.movie_progress = -2.0f;
}

s32 App_StartMovieOverlay(
    const char *movie_name, f32 (*tick_cb)(void *stream, f32 progress))
{
    const char *avi_path;
    s32 err;

    App_StopMovieOverlay();
    memset(&g_avi_overlay, 0, sizeof(g_avi_overlay));
    avi_path = Vfs_FormatAssetPath(MIDGARD_ASSET_MOVIE, movie_name);
    err = Video_OpenAviStream(avi_path, g_render_ctx.back_surface, &g_avi_overlay);
    if (err == 0) {
        g_app_state.movie_tick_cb = tick_cb;
        g_app_state.movie_progress = -1.0f;
        App_UpdateMovieOverlay(0.0f);
        return 1;
    }
    return 0;
}

void App_UpdateMovieOverlay(f32 delta_time)
{
    f32 next_progress;
    s32 frame_idx;
    M_RECT src_rect;
    M_RECT dst_rect;

    if (g_app_state.movie_progress < -1.0f) {
        return;
    }

    if (g_app_state.movie_progress == -1.0f) {
        g_app_state.movie_progress = 0.0f;
    } else if (g_avi_overlay.info.scale != 0) {
        f32 fps = (f32)(g_avi_overlay.info.rate / g_avi_overlay.info.scale);
        g_app_state.movie_progress += (fps * delta_time) / 100.0f;
    }

    if (g_app_state.movie_tick_cb == NULL) {
        next_progress = g_app_state.movie_progress;
        if (next_progress > (f32)g_avi_overlay.total_frames) {
            next_progress = (f32)g_avi_overlay.total_frames;
        }
        g_app_state.movie_progress = next_progress;
    } else {
        next_progress = g_app_state.movie_tick_cb(&g_avi_overlay, g_app_state.movie_progress);
        g_app_state.movie_progress = next_progress;
        if (next_progress < 0.0f) {
            g_app_state.movie_progress = -2.0f;
            return;
        }
    }

    frame_idx = (s32)g_app_state.movie_progress;
    Video_DrawAviFrame(&g_avi_overlay, frame_idx);
    SetRect(&src_rect, 0, 0, g_avi_overlay.header.width, g_avi_overlay.header.height);
    SetRect(&dst_rect, 0, 0, g_render_ctx.screen_width, g_render_ctx.screen_height);
    g_render_ctx.back_surface->lpVtbl->Blt(
        g_render_ctx.back_surface, &dst_rect, g_avi_overlay.surface, &src_rect, M_DDBLT_WAIT, NULL);
    Gfx_ClearSurfaceDirectLock(g_render_ctx.back_surface);
}

void App_PreRenderBackdropAndMovie(void *ctx, f32 delta_time)
{
    (void)ctx;
    g_render_ctx.viewport->lpVtbl->ForceUpdate(
        g_render_ctx.viewport, 0, 0,
        (u32)g_render_ctx.screen_width, (u32)g_render_ctx.screen_height);
    if (g_hud_state.backdrop_enabled != 0) {
        Hud_DrawPanoramaBackdrop(delta_time);
    }
    if (g_app_state.movie_progress >= -1.0f) {
        App_UpdateMovieOverlay(delta_time);
    }
}

void App_QueueSfxPlayback(M_IDirectSoundBuffer *buf, s32 *active_flag_out)
{
    s32 slot = g_dsound_state.pending_sfx_count;

    g_dsound_state.pending_sfx_buffers[slot] = buf;
    g_dsound_state.pending_sfx_flags[slot] = active_flag_out;
    *active_flag_out = 1;
    g_dsound_state.pending_sfx_count = slot + 1;
}

M_WPARAM App_WinMain(M_HINSTANCE hinst)
{
    M_MSG msg;
    M_HACCEL accel;
    s32 i;
    s32 speaker_idx;
    s32 btn_val = 0;

    memset(&msg, 0, sizeof(msg));
    g_app_state.hinst = hinst;
    do {
        if (Audio_FindMusicDrivePath(g_app_state.main_hwnd, 0) == 0) {
            break;
        }

        if (g_app_state.argc < 2 || lstrcmpiA(g_app_state.argv[1], "setup") != 0) {
            if (g_app_state.argc > 1) {
                g_app_state.initial_dungeon_stage = -1;
            }
        } else {
            Config_WriteRegistryDword("Main", "SafetyComplete", 0);
            g_app_state.argc = 1;
        }

        if (Config_ReadRegistryDword("Main", "SafetyComplete") == 0 &&
            DialogBoxParamA(
                g_app_state.hinst, M_MAKEINTRESOURCEA(APP_ID_DLG_SETUP),
                NULL, Setup_MainSheetProc, 0) == 0) {
            return 0;
        }

        Config_WriteRegistryDword("Main", "SafetyComplete", 0);
        if (Config_ReadRegistryValue("Main", "SoundVolume", &g_dsound_state.sfx_volume_pct) == 0) {
            g_dsound_state.sfx_volume_pct = 100;
        }
        if (Config_ReadRegistryValue("Main", "MusicVolume", &g_dsound_state.bgm_volume_pct) == 0) {
            g_dsound_state.bgm_volume_pct = 100;
        }

        for (i = 0; i < 6; i++) {
            if (Config_ReadRegistryValue("Main", g_joy_button_cfgs[i].reg_key, &btn_val) != 0) {
                g_joy_button_masks[i] = (btn_val > 0) ? (1U << ((u32)(btn_val - 1) & 31U)) : 0U;
            }
        }

        g_input_state.active_joystick = (s32)Config_ReadRegistryDword("Main", "JoyStickNo");
        if (App_CreateMainWindow() == 0 ||
            Item_LoadItemDat() == 0 ||
            Status_LoadDataFile() == 0) {
            return 0;
        }

        Audio_InitializeDirectSound(g_app_state.main_hwnd);
        if (Config_ReadRegistryValue("Main", "EaxFlag", &g_app_state.eax_enabled) == 0) {
            g_app_state.eax_enabled = g_dsound_state.supports_3d;
        }
        if (g_dsound_state.dsound != NULL) {
            speaker_idx = (s32)Config_ReadRegistryDword("Main", "SpeakerType");
            if (speaker_idx >= 0 && speaker_idx < 5) {
                g_dsound_state.dsound->lpVtbl->SetSpeakerConfig(
                    g_dsound_state.dsound, (u32)g_speaker_ids[speaker_idx]);
            }
        }

        if (Audio_FindMusicDrivePath(g_app_state.main_hwnd, 1) == 0) {
            break;
        }

        ShowWindow(g_app_state.main_hwnd, M_SW_SHOW);
        UpdateWindow(g_app_state.main_hwnd);

        if (Input_InitializeDirectInput(g_app_state.main_hwnd, NULL) == 0) {
            MessageBoxA(g_app_state.main_hwnd, "DirectInput initialize failed.", "Error", M_MB_OK);
            break;
        }

        {
            s32 windowed = (s32)Config_ReadRegistryDword("Main", "WindowMode");
            if (Render_InitializeDirect3DRM(
                    g_app_state.main_hwnd, (windowed == 0), 0,
                    App_RecreateOffscreenWorkSurface, App_OnRenderShutdownCallback) == 0) {
                MessageBoxA(g_app_state.main_hwnd, "Direct3D initialize failed.", "Error", M_MB_OK);
                break;
            }
        }

    AVIFileInit();
    if (g_render_ctx.is_fullscreen != 0) {
        App_ApplyWindowModeStyle(g_app_state.main_hwnd, 0);
    }

    D3drm_SetTextureQuality(Config_ReadRegistryDword("Main", "NoFilter") == 0 ? 1U : 0U);
    g_render_ctx.scene_frame->lpVtbl->SetSceneFogEnable(
        g_render_ctx.scene_frame,
        (M_BOOL)(Config_ReadRegistryDword("Main", "NoFog") == 0));
    D3drm_SetRenderQuality(M_D3DRMRENDER_GOURAUD);
    D3drm_SetDitherEnable(Config_ReadRegistryDword("Main", "NoDither") == 0 ? 1 : 0);
    g_render_ctx.no_alpha = (Config_ReadRegistryDword("Main", "NoAlpha") != 0) ? 1 : 0;

    D3drm_SetFramePosition(
        g_render_ctx.camera_frame, g_player_actor.root_frame,
        g_app_state.camera_offset.x, g_app_state.camera_offset.y, g_app_state.camera_offset.z);
    g_render_ctx.camera_frame->lpVtbl->AddMoveCallback(
        g_render_ctx.camera_frame, (void *)App_UpdateAudioListener, NULL);
    GameMenu_OpenTitleMenu(&g_app_state.title_menu_active);

    if (g_render_ctx.is_fullscreen != 0) {
        ShowCursor(0);
    }

    accel = LoadAcceleratorsA(hinst, M_MAKEINTRESOURCEA(APP_ID_ACCEL_MAIN));
    for (;;) {
        while (PeekMessageA(&msg, NULL, 0, 0, 0) == 0) {
            u32 now_ms;
            u32 elapsed_ms;
            f32 delta_s;

            if (g_render_ctx.initialized == 0) {
                g_app_state.prev_tick_ms = timeGetTime();
                continue;
            }
            now_ms = timeGetTime();
            if (g_app_state.prev_tick_ms == 0) {
                g_app_state.prev_tick_ms = timeGetTime();
            }
            elapsed_ms = now_ms - g_app_state.prev_tick_ms;
            if (elapsed_ms <= 10U) {
                continue;
            }
            if (elapsed_ms >= 1001U) {
                elapsed_ms = 1000U;
            }
            delta_s = (f32)elapsed_ms / ((f32)g_app_state.speed_divisor * 10.0f);

            Input_PollKeyboard();
            Input_PollAllJoysticks();

            if (g_app_state.title_menu_active == 0) {
                if (Player_UpdateControlsAndActions(delta_s) == 0) {
                    Render_RenderFrameAndPresent(
                        0.0f, App_PreRenderBackdropAndMovie, &g_render_ctx.camera_frame);
                    Gfx_BltSurfaceRegion(
                        (M_IDirectDrawSurface *)g_render_ctx.work_surface, 0, 0,
                        g_render_ctx.back_surface, NULL, 0);
                } else {
                    s32 slot_idx = (s32)(g_player_stats.status_flags == 0) +
                                   g_player_stats.profession * 2;
                    g_play_timer_slots[slot_idx] += (s32)elapsed_ms;
                }
                if (g_app_state.initial_dungeon_stage >= 0 && g_app_state.scene_fog_active == 0) {
                    Dungeon_CheckWallCollision(-1);
                }
                if (g_app_state.title_menu_active == 0) {
                    g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, delta_s);
                    g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, delta_s);
                }
            }

            if (g_app_state.title_menu_active == 0 || g_app_state.is_paused != 0) {
                f32 sim_dt = 0.0f;
                if (g_app_state.is_paused == 0) {
                    sim_dt = (g_app_state.single_step_mode == 0) ? delta_s : 1.0f;
                }
                Render_RenderFrameAndPresent(
                    sim_dt, App_PreRenderBackdropAndMovie, &g_render_ctx.camera_frame);
                if (g_app_state.scene_fog_active == 0) {
                    Actor_LoadVillageState();
                }
            } else if (g_app_state.movie_progress < -1.0f) {
                Gfx_BltSurfaceRegion(
                    g_render_ctx.back_surface, 0, 0,
                    (M_IDirectDrawSurface *)g_render_ctx.work_surface, NULL, 0);
            } else {
                App_UpdateMovieOverlay(delta_s);
            }

            if (g_app_state.title_menu_active == 0) {
                if (g_app_state.is_paused == 0 &&
                    g_player_stats.hp > 0 &&
                    g_player_stats.max_hp > 0 &&
                    g_app_state.scene_fog_active == 0) {
                    Status_DrawHudLabels(delta_s);
                }
                App_DrawDebugFpsOverlay((s32)(100000U / elapsed_ms));
            }

            GameMenu_UpdateAndDrawAll(delta_s);
            Hud_ShowToastMessage(0, NULL);

            if (g_app_state.is_quitting == 0) {
                M_HRESULT present_hr;

                if (g_dsound_state.dsound != NULL &&
                    g_dsound_state.sfx_volume_pct != 0 &&
                    g_dsound_state.listener != NULL &&
                    g_dsound_state.pending_sfx_count > 0) {
                    g_dsound_state.listener->lpVtbl->CommitDeferredSettings(g_dsound_state.listener);
                    for (i = 0; i < g_dsound_state.pending_sfx_count; i++) {
                        App_ApplyEaxEnvironment(g_dsound_state.pending_sfx_buffers[i]);
                        Audio_PlaySoundBuffer(g_dsound_state.pending_sfx_buffers[i], 0);
                        *g_dsound_state.pending_sfx_flags[i] = 0;
                    }
                    g_dsound_state.pending_sfx_count = 0;
                }

                if (g_render_ctx.is_fullscreen == 0) {
                    M_RECT client_rc;
                    M_RECT screen_rc;
                    M_POINT pt;

                    GetClientRect(g_app_state.main_hwnd, &client_rc);
                    CopyRect(&screen_rc, &client_rc);
                    pt.x = 0;
                    pt.y = 0;
                    ClientToScreen(g_app_state.main_hwnd, &pt);
                    OffsetRect(&screen_rc, pt.x, pt.y);
                    present_hr = g_render_ctx.front_surface->lpVtbl->Blt(
                        g_render_ctx.front_surface, &screen_rc,
                        g_render_ctx.back_surface, &client_rc, M_DDBLT_WAIT, NULL);
                } else {
                    present_hr = g_render_ctx.front_surface->lpVtbl->Flip(
                        g_render_ctx.front_surface, NULL, 1U);
                }

                if (present_hr == M_DDERR_SURFACELOST) {
                    g_render_ctx.front_surface->lpVtbl->Restore(g_render_ctx.front_surface);
                    g_render_ctx.back_surface->lpVtbl->Restore(g_render_ctx.back_surface);
                }

                if (g_app_state.speed_divisor > 1) {
                    M_HDC wnd_dc = GetDC(g_app_state.main_hwnd);
                    M_HDC mem_dc = CreateCompatibleDC(wnd_dc);
                    M_HBITMAP cap_bmp = CreateCompatibleBitmap(
                        wnd_dc, g_render_ctx.screen_width, g_render_ctx.screen_height);
                    M_RECT clip_rc;
                    M_BITMAP bmp_info;
                    M_BITMAPINFO *dib_info;
                    size_t dib_size;

                    SelectObject(mem_dc, cap_bmp);
                    GetClientRect(g_app_state.main_hwnd, &clip_rc);
                    StretchBlt(
                        mem_dc, 0, 0, g_render_ctx.screen_width, g_render_ctx.screen_height,
                        wnd_dc, 0, 0, g_render_ctx.screen_width, g_render_ctx.screen_height,
                        M_SRCCOPY);
                    GetObjectA(cap_bmp, (s32)sizeof(bmp_info), &bmp_info);
                    dib_size = (size_t)bmp_info.bm_width_bytes * (size_t)bmp_info.bm_height +
                               sizeof(M_BITMAPINFOHEADER) + 4U;
                    dib_info = (M_BITMAPINFO *)LocalAlloc(M_LMEM_ZEROINIT, dib_size);
                    if (dib_info != NULL) {
                        dib_info->bmi_header.size = (u32)sizeof(M_BITMAPINFOHEADER);
                        dib_info->bmi_header.width = bmp_info.bm_width;
                        dib_info->bmi_header.height = bmp_info.bm_height;
                        dib_info->bmi_header.planes = 1;
                        dib_info->bmi_header.bit_count = bmp_info.bm_bits_pixel;
                        dib_info->bmi_header.compression = 0U;
                        GetDIBits(
                            mem_dc, cap_bmp, 0U, (u32)bmp_info.bm_height,
                            dib_info->bmi_colors, dib_info, 0U);
                        OpenClipboard(g_app_state.main_hwnd);
                        EmptyClipboard();
                        SetClipboardData(M_CF_DIB, dib_info);
                        CloseClipboard();
                        LocalFree(dib_info);
                    }
                    DeleteDC(mem_dc);
                    ReleaseDC(g_app_state.main_hwnd, wnd_dc);
                    DeleteObject(cap_bmp);
                }

                g_app_state.prev_tick_ms = now_ms;
                if (g_app_state.single_step_mode != 0) {
                    g_app_state.is_paused = 1;
                }
            }
        }

        if (GetMessageA(&msg, NULL, 0, 0) == 0) {
            break;
        }
        if (TranslateAcceleratorA(g_app_state.main_hwnd, accel, &msg) == 0) {
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
    }

    Config_WriteRegistryDword("Main", "SafetyComplete", 1U);
    if (g_render_ctx.is_fullscreen == 0) {
        M_RECT save_rect;
        GetWindowRect(g_app_state.main_hwnd, &save_rect);
        Config_WriteRegistryValue("Main", "WindowRect", 3U, &save_rect, (M_DWORD)sizeof(save_rect));
    }
    if (g_avi_overlay.stream != NULL) {
        Video_CloseAviStream(&g_avi_overlay);
    }
    Audio_StopBgm();
    AVIFileExit();
    Audio_DestroyBgmWindow();
        if (g_render_ctx.is_fullscreen != 0) {
            ShowCursor(1);
        }
    } while (0);

    Render_ShutdownDirect3DRM();
    Audio_ShutdownDirectSound();
    Input_ShutdownDirectInput();
    return msg.wParam;
}

void App_DrawDebugFpsOverlay(s32 fps_centi)
{
    M_HDC hdc = NULL;
    M_HFONT font;
    char text[128];
    M_TEXTMETRIC_SIZE sz;
    s32 anim_frame;

    if (g_app_state.debug_fps_overlay == 0 || g_render_ctx.back_surface == NULL) {
        return;
    }

    font = Gdi_CreateFontSized(&g_logfont_arial_black, g_render_ctx.screen_width / 32);
    anim_frame = (s32)g_player_actor.anim_phase;
    if (g_render_ctx.is_fullscreen == 0) {
        wsprintfA(
            text, "%d x %d x %d    FPS:%3d.%02d    Anime %4d    ",
            g_render_ctx.screen_width, g_render_ctx.screen_height, g_render_ctx.desktop_bpp,
            fps_centi / 100, fps_centi % 100, anim_frame);
    } else {
        wsprintfA(
            text, "%d x %d x %d    FPS:%3d.%02d    Anime %4d    ",
            g_render_ctx.window_width, g_render_ctx.window_height, g_render_ctx.window_bpp,
            fps_centi / 100, fps_centi % 100, anim_frame);
    }

    g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &hdc);
    SelectObject(hdc, font);
    SetTextColor(hdc, M_COLOR_UI_WHITE);
    SetBkMode(hdc, M_TRANSPARENT);
    GetTextExtentPoint32A(hdc, text, lstrlenA(text), &sz);
    ExtTextOutA(hdc, g_render_ctx.screen_width - sz.cx, 0, M_ETO_CLIPPED, NULL, text, (M_UINT)lstrlenA(text), NULL);
    g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, hdc);
    DeleteObject(font);
    g_render_ctx.viewport->lpVtbl->ForceUpdate(
        g_render_ctx.viewport, 0, 0, (u32)g_render_ctx.screen_width, (u32)sz.cy);
}

void App_ApplyWindowModeStyle(M_HWND hwnd, s32 windowed)
{
    u32 style = (u32)GetWindowLongA(hwnd, M_GWL_STYLE);

    if (windowed == 0) {
        style &= M_WS_FULLSCREEN_CLEAR;
    } else {
        style |= M_WS_OVERLAPPED_BITS;
    }
    SetWindowLongA(hwnd, M_GWL_STYLE, (M_LONG)style);
    SetWindowPos(hwnd, NULL, 0, 0, 0, 0, M_SWP_NOZORDER_KEEPPOS);
    ShowWindow(hwnd, M_SW_SHOW);
}

s32 App_CreateMainWindow(void)
{
    M_WNDCLASSEXA wc;
    M_RECT wnd_rect;
    M_RECT desktop_rect;
    M_RECT intersect_rect;
    s32 w = 640;
    s32 h = 480;
    M_HWND hwnd;

    wc.size = (u32)sizeof(wc);
    wc.style = 0;
    wc.wnd_proc = (void *)App_MainWndProc;
    wc.cls_extra = 0;
    wc.wnd_extra = 0;
    wc.instance = g_app_state.hinst;
    wc.icon = LoadIconA(g_app_state.hinst, M_MAKEINTRESOURCEA(APP_ID_ICON_MAIN));
    wc.icon_sm = NULL;
    wc.cursor = LoadCursorA(g_app_state.hinst, M_MAKEINTRESOURCEA(APP_ID_CURSOR_MAIN));
    wc.background = NULL;
    wc.menu_name = NULL;
    wc.class_name = "Midgard";
    if (RegisterClassExA(&wc) == 0) {
        return 0;
    }

    Config_ReadRegistryValue("Main", "ScreenWidth", &w);
    Config_ReadRegistryValue("Main", "ScreenHeight", &h);
    SetRect(&wnd_rect, 0, 0, w, h);
    AdjustWindowRectEx(&wnd_rect, M_WS_POPUP_WINDOW, (wc.menu_name != NULL), M_WS_EX_WINDOWEDGE);
    g_app_state.window_width = wnd_rect.right - wnd_rect.left;
    g_app_state.window_height = wnd_rect.bottom - wnd_rect.top;
    SetRect(&wnd_rect, 0, 0, g_app_state.window_width, g_app_state.window_height);
    Config_ReadRegistryValue("Main", "WindowRect", &wnd_rect);

    SetRect(&desktop_rect, 0, 0, GetSystemMetrics(0), GetSystemMetrics(0));
    if (IntersectRect(&intersect_rect, &wnd_rect, &desktop_rect) == 0) {
        SetRect(&wnd_rect, M_CW_USEDEFAULT, M_CW_USEDEFAULT, M_CW_USEDEFAULT, M_CW_USEDEFAULT);
    }

    hwnd = CreateWindowExA(
        M_WS_EX_WINDOWEDGE, "Midgard", "Midgard", M_WS_POPUP_WINDOW,
        wnd_rect.left, wnd_rect.top, g_app_state.window_width, g_app_state.window_height,
        NULL, NULL, g_app_state.hinst, NULL);
    if (hwnd == NULL) {
        return 0;
    }
    g_app_state.main_hwnd = hwnd;
    return 1;
}

M_LRESULT App_MainWndProc(M_HWND hwnd, u32 msg, M_WPARAM wparam, M_LPARAM lparam)
{
    s32 i;

    if (msg == M_WM_SYSCOMMAND && g_render_ctx.is_fullscreen != 0 && IsIconic(hwnd) == 0) {
        if (wparam == M_SC_SCREENSAVE || wparam != M_SC_CLOSE) {
            return 0;
        }
    }

    if (msg == M_WM_CHAR) {
        s32 len = lstrlenA(g_app_state.cheat_input_buf);
        if (len > 78) {
            lstrcpyA(g_app_state.cheat_input_buf, g_app_state.cheat_input_buf + 1);
            len = lstrlenA(g_app_state.cheat_input_buf);
        }
        g_app_state.cheat_input_buf[len] = (char)(wparam & 0xFFU);
        g_app_state.cheat_input_buf[len + 1] = '\0';
        return 0;
    }

    switch (msg) {
    case M_WM_DESTROY:
        g_app_state.is_quitting = 1;
        PostQuitMessage(0);
        break;
    case M_WM_ACTIVATE:
        g_render_ctx.initialized = ((wparam & 0xFFFFU) != 0U) ? 1 : 0;
        g_app_state.is_active = g_render_ctx.initialized;
        Input_AcquireAllDevices(g_render_ctx.initialized);
        break;
    case M_WM_CLOSE:
        if (g_render_ctx.work_surface == NULL || g_render_ctx.back_surface == NULL) {
            SendMessageA(g_app_state.main_hwnd, M_WM_DESTROY, 0, 0);
        } else {
            s32 *flag_ptr = (GameMenu_GetDepth() > 0) ? NULL : &g_app_state.title_menu_active;
            GameMenu_OpenQuitConfirm(flag_ptr);
        }
        return 0;
    case M_WM_KEYDOWN:
        if (wparam == APP_VK_PAUSE) {
            g_app_state.is_paused = (g_app_state.is_paused == 0) ? 1 : 0;
            if (g_app_state.is_paused != 0) {
                D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            }
            g_app_state.single_step_mode = 0;
            return 0;
        }
        if (wparam == APP_VK_SPACE && g_app_state.is_paused != 0) {
            D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            g_app_state.is_paused = 0;
            g_app_state.single_step_mode = 1;
            return 0;
        }
        break;
    case M_WM_ENTERMENULOOP:
        g_app_state.is_paused = 1;
        if (g_render_ctx.is_fullscreen != 0 && g_render_ctx.ddraw != NULL) {
            g_render_ctx.ddraw->lpVtbl->FlipToGDISurface(g_render_ctx.ddraw);
        }
        DrawMenuBar(hwnd);
        RedrawWindow(hwnd, NULL, NULL, M_RDW_INTERNALPAINT);
        return 0;
    case M_WM_COMMAND: {
        u32 cmd = (u32)(wparam & 0xFFFFU);
        if (cmd == APP_MENU_FILTER) {
            D3drm_SetTextureQuality(g_render_ctx.texture_quality == 0 ? 1U : 0U);
            return 0;
        }
        if (cmd == APP_MENU_DITHER) {
            D3drm_SetDitherEnable(g_render_ctx.dither_enable == 0 ? 1 : 0);
            return 0;
        }
        if (cmd == APP_MENU_FPS_OVERLAY) {
            g_app_state.debug_fps_overlay = (g_app_state.debug_fps_overlay == 0) ? 1 : 0;
            return 0;
        }
        break;
    }
    case M_WM_INITMENUPOPUP: {
        M_HMENU menu = (M_HMENU)(uintptr_t)wparam;
        const MidgardD3dDriverInfo *drv = &g_render_ctx.active_driver;

        CheckMenuItem(menu, APP_MENU_WINDOWED, (M_UINT)(g_render_ctx.is_fullscreen == 0));
        CheckMenuItem(menu, APP_MENU_QUIT_ON_KEY, (g_render_ctx.render_quality == (s32)M_D3DRMRENDER_FLAT) ? M_MF_CHECKED : 0U);
        CheckMenuItem(menu, APP_MENU_QUALITY_HIGH, (g_render_ctx.render_quality == (s32)M_D3DRMRENDER_GOURAUD) ? M_MF_CHECKED : 0U);
        CheckMenuItem(menu, APP_MENU_SPEED_1X, (g_app_state.speed_divisor == 1) ? M_MF_CHECKED : 0U);
        CheckMenuItem(menu, APP_MENU_SPEED_2X, (g_app_state.speed_divisor == 2) ? M_MF_CHECKED : 0U);
        CheckMenuItem(menu, APP_MENU_SPEED_5X, (g_app_state.speed_divisor == 5) ? M_MF_CHECKED : 0U);
        CheckMenuItem(menu, APP_MENU_SPEED_10X, (g_app_state.speed_divisor == 10) ? M_MF_CHECKED : 0U);

        if ((drv->texture_caps & M_D3DPT_BILINEAR) == 0U) {
            EnableMenuItem(menu, APP_MENU_FILTER, M_MF_GRAYED);
        } else {
            EnableMenuItem(menu, APP_MENU_FILTER, M_MF_ENABLED);
            CheckMenuItem(menu, APP_MENU_FILTER, (g_render_ctx.texture_quality != 0) ? M_MF_CHECKED : 0U);
        }
        if ((drv->shade_caps & M_D3DPT_DITHER) == 0U) {
            EnableMenuItem(menu, APP_MENU_DITHER, M_MF_GRAYED);
        } else {
            EnableMenuItem(menu, APP_MENU_FILTER, M_MF_ENABLED);
            CheckMenuItem(menu, APP_MENU_DITHER, (g_render_ctx.dither_enable != 0) ? M_MF_CHECKED : 0U);
        }

        for (i = 0; i < g_render_ctx.mode_count; i++) {
            CheckMenuItem(
                menu, (M_UINT)(APP_MODE_BASE_MENU_ID + i),
                (i == g_render_ctx.selected_mode) ? M_MF_CHECKED : 0U);
            EnableMenuItem(
                menu, (M_UINT)(APP_MODE_BASE_MENU_ID + i),
                (M_UINT)(g_render_ctx.modes[i].supported == 0));
        }
        for (i = 0; i < g_render_ctx.driver_count; i++) {
            CheckMenuItem(
                menu, (M_UINT)(APP_D3D_DRIVER_BASE_MENU_ID + i),
                (i == g_render_ctx.selected_driver) ? M_MF_CHECKED : 0U);
        }
        break;
    }
    case M_WM_EXITMENULOOP:
        g_render_ctx.filter_mode = g_render_ctx.render_quality;
        g_app_state.is_paused = 0;
        g_app_state.prev_tick_ms = timeGetTime();
        return 0;
    default:
        break;
    }
    return DefWindowProcA(hwnd, msg, wparam, lparam);
}

s32 App_RecreateOffscreenWorkSurface(void)
{
    M_IDirectDrawSurface *surf;

    Hud_ReleaseBackdropSurface();
    surf = (M_IDirectDrawSurface *)g_render_ctx.work_surface;
    if (surf != NULL && surf->lpVtbl->Release(surf) == 0) {
        g_render_ctx.work_surface = NULL;
    }
    g_render_ctx.work_surface = Gfx_CreateOffscreenSurface(
        (u32)g_render_ctx.screen_width, (u32)g_render_ctx.screen_height, 0x40U);
    return 1;
}

void App_ApplyEaxEnvironment(M_IDirectSoundBuffer *buf)
{
    s32 env_id = 0;
    s32 zone;
    M_IKsPropertySet *prop_set = NULL;

    if (g_dsound_state.supports_3d == 0 || g_app_state.eax_enabled == 0) {
        return;
    }

    zone = Town_GetActiveBuildingZone();
    if (zone < 0) {
        switch (g_dungeon_state.current_area) {
        case 0:
        case 6:
            env_id = (g_app_state.eax_global_flag != 0) ? 21 : 8;
            break;
        case 1:
        case 2:
        case 7:
        case 11:
        case 12:
            env_id = (g_app_state.eax_global_flag != 0) ? 13 : 5;
            break;
        case 3:
        case 4:
        case 5:
        case 8:
        case 9:
        case 10:
            env_id = (g_app_state.eax_global_flag != 0) ? 6 : 12;
            break;
        case 99:
            env_id = 19;
            break;
        default:
            break;
        }
    } else if (zone <= 1) {
        env_id = 19;
    } else if (zone <= 3) {
        env_id = 2;
    } else if (zone == 4) {
        env_id = 7;
    }

    if (buf->lpVtbl->QueryInterface(buf, &M_IID_IKsPropertySet, (void **)&prop_set) >= 0) {
        prop_set->lpVtbl->Set(
            prop_set, &M_GUID_DS3D_PROPSET_A, APP_EAX_REVERB_ID,
            NULL, 0, &env_id, (u32)sizeof(env_id));
        if (prop_set != NULL) {
            prop_set->lpVtbl->Release(prop_set);
        }
    }
}

void App_UpdateAudioListener(M_IDirect3DRMFrame *cam_frame, void *arg, f32 delta_time)
{
    MidgardVec3f cur_pos;
    MidgardVec3f target_pos;
    MidgardVec3f step_delta;
    MidgardVec3f player_dir;
    MidgardVec3f player_up;
    M_IDirect3DRMFrame *listener_frame;
    f32 blend;

    (void)arg;
    if (delta_time != 0.0f && g_app_state.camera_follow_active != 0) {
        target_pos = g_app_state.camera_offset;
        g_player_actor.root_frame->lpVtbl->Transform(
            g_player_actor.root_frame, &cur_pos, &target_pos);
        if (g_app_state.initial_dungeon_stage >= 0 && g_app_state.title_menu_active == 0) {
            D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &target_pos);
            Dungeon_ResolveCameraCollision(&step_delta, &target_pos, &cur_pos);
            D3drm_GetFramePosition(cam_frame, NULL, &target_pos);
            D3DRMVectorSubtract(&cur_pos, &step_delta, &target_pos);
            blend = (f32)g_app_state.camera_smooth_frames / delta_time;
            if (blend < 1.0f) {
                blend = 1.0f;
            }
            step_delta.x = cur_pos.x / blend;
            step_delta.y = cur_pos.y / blend;
            step_delta.z = cur_pos.z / blend;
            D3DRMVectorAdd(&cur_pos, &target_pos, &step_delta);
        }
        D3drm_SetFramePosition(cam_frame, NULL, cur_pos.x, cur_pos.y, cur_pos.z);
        D3drm_LookAtFrame(cam_frame, g_player_actor.root_frame, NULL);
    }

    if (g_dsound_state.dsound != NULL) {
        if (g_dsound_state.listener == NULL) {
            g_dsound_state.listener = Audio_Query3DListener();
            g_dsound_state.listener->lpVtbl->SetRolloffFactor(g_dsound_state.listener, 10.0f, 1U);
            g_app_state.listener_on_player = (s32)Config_ReadRegistryDword("Main", "ListenerPosition");
        }
        listener_frame = (g_app_state.listener_on_player != 0 && g_player_actor.body_frame != NULL)
                         ? g_player_actor.body_frame : cam_frame;
        Audio_Update3DListenerFromFrame(g_dsound_state.listener, listener_frame, 0);
        if (g_app_state.listener_on_player != 0 && g_player_actor.body_frame != NULL) {
            D3drm_GetFrameOrientation(g_player_actor.body_frame, NULL, &player_dir, &player_up);
            g_dsound_state.listener->lpVtbl->SetOrientation(
                g_dsound_state.listener,
                -player_dir.x, -player_dir.y, -player_dir.z,
                player_up.x, player_up.y, player_up.z, 0);
        }
    }
}

void App_OnRenderShutdownCallback(void)
{
    Hud_ReloadBackdropSurface();
}

u32 App_ScaleColorAlpha(u32 argb_color, s32 alpha_scale)
{
    u32 r = ((argb_color >> 16) & 0xFFU) * (u32)alpha_scale / 0xFFU;
    u32 g = ((argb_color >> 8) & 0xFFU) * (u32)alpha_scale / 0xFFU;
    u32 b = (argb_color & 0xFFU) * (u32)alpha_scale / 0xFFU;
    u32 a = argb_color >> 24;

    if (g_render_ctx.no_alpha == 1) {
        f32 t = ((f32)(s32)(a * (u32)alpha_scale) / 255.0f) / 255.0f;
        return Actor_BlendColorChannels(0U, argb_color & 0x00FFFFFFU, t);
    }
    if (r == 0U && g == 0U && b == 0U) {
        return (((u32)((s32)(a * (u32)alpha_scale) / 255)) << 24) | (argb_color & 0x00FFFFFFU);
    }
    return (a << 24) | (r << 16) | (g << 8) | b;
}
