#ifndef MIDGARD_APP_SETUP_DIALOG_H
#define MIDGARD_APP_SETUP_DIALOG_H

/* =========================================================================
 * Launcher Setup Property Sheet, Device Enumeration & Driver Preset Dialogs
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

s32 Setup_WaitDialogProc(M_HWND hwnd, s32 msg, u32 wparam);
s32 Setup_MainSheetProc(M_HWND hwnd, u32 msg, u32 wparam, u32 *lparam_hdr);
void Setup_PopulateDisplayModes(void);
u32 Setup_EnumDisplayModeCallback(M_DDSURFACEDESC *desc);
u32 Setup_MatchDisplayDeviceCallback(
    M_GUID *guid, const char *driver_desc, const char *driver_name, M_IDirectDraw **out_dd);
s32 Setup_GraphicsTabProc(M_HWND hwnd, s32 msg, u32 wparam);
void Setup_RefreshGraphicsControls(M_HWND hwnd);
s32 Setup_AudioTabProc(M_HWND hwnd, u32 msg, u32 wparam, M_HWND lparam_ctrl);
u32 Setup_MatchSoundDeviceCallback(
    M_GUID *guid, const char *dev_name, const char *unused, M_IDirectSound **out_ds);
void Setup_ApplyTestBufferEax(M_IDirectSoundBuffer *buf, s32 eax_flag);
s32 Setup_OpenPropertySheet(M_HWND hwnd, s32 msg, u32 wparam);
s32 Setup_CaptureJoyButtonProc(M_HWND hwnd, u32 msg, s16 wparam, s32 btn_slot);
void Setup_PopulateJoyButtons(M_HWND hwnd);
u32 Setup_EnumJoyButtonCallback(const M_DIDEVICEOBJECTINSTANCEA *obj, M_HWND hwnd);
s32 Setup_SummaryTabProc(M_HWND hwnd, s32 msg);
u32 Setup_EnumDisplayDriverCallback(M_GUID *guid);
u32 Setup_EnumD3dDeviceCallback(
    M_GUID *guid, const char *dev_name, const char *dev_desc,
    M_D3DDEVICEDESC *hw_desc, M_D3DDEVICEDESC *hel_desc, MidgardSetupDisplayDevice *out_dev);
u32 Setup_EnumSoundDriverCallback(M_GUID *guid, const char *dev_name);
u32 Setup_EnumJoystickDeviceCallback(const M_DIDEVICEINSTANCEA *inst, M_IDirectInput *dinput);

#endif /* MIDGARD_APP_SETUP_DIALOG_H */
