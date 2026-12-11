#ifndef MIDGARD_APP_WIN_MAIN_H
#define MIDGARD_APP_WIN_MAIN_H

/* =========================================================================
 * Application Entrypoint, Main Window, Cheat Input, Overlay & EAX Audio
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

s32 App_ConsumeCheatCode(const char *code);
void App_SetMovieProgress(f32 progress);
f32 App_GetMovieProgress(void);
void App_StopMovieOverlay(void);
s32 App_StartMovieOverlay(
    const char *movie_name, f32 (*tick_cb)(void *stream, f32 progress));
void App_UpdateMovieOverlay(f32 delta_time);
void App_PreRenderBackdropAndMovie(void *ctx, f32 delta_time);
void App_QueueSfxPlayback(M_IDirectSoundBuffer *buf, s32 *active_flag_out);
M_WPARAM App_WinMain(M_HINSTANCE hinst);
void App_DrawDebugFpsOverlay(s32 fps_centi);
void App_ApplyWindowModeStyle(M_HWND hwnd, s32 windowed);
s32 App_CreateMainWindow(void);
M_LRESULT App_MainWndProc(M_HWND hwnd, u32 msg, M_WPARAM wparam, M_LPARAM lparam);
s32 App_RecreateOffscreenWorkSurface(void);
void App_ApplyEaxEnvironment(M_IDirectSoundBuffer *buf);
void App_UpdateAudioListener(M_IDirect3DRMFrame *cam_frame, void *arg, f32 delta_time);
void App_OnRenderShutdownCallback(void);
u32 App_ScaleColorAlpha(u32 argb_color, s32 alpha_scale);

#endif /* MIDGARD_APP_WIN_MAIN_H */
