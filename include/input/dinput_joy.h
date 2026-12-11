#ifndef MIDGARD_INPUT_DINPUT_JOY_H
#define MIDGARD_INPUT_DINPUT_JOY_H

/* =========================================================================
 * DirectInput Keyboard & Joystick Device Discovery, Acquisition & Polling
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/input.h"

const char *Input_LookupHresultText(M_HRESULT hr);
void Input_FormatLogLine(const char *fmt, ...);
M_HRESULT Input_PollKeyboard(void);
u32 Input_PollAllJoysticks(void);
s32 Input_GetJoystickCount(void);
s32 Input_GetJoystickCaps(s32 index, M_DIDEVCAPS **out_caps);
s32 Input_GetJoystickStatePtr(s32 index, M_DIJOYSTATE **out_state);
u32 Input_SetJoystickAxisRange(s32 index, u32 axis_obj_id, s32 min_val, s32 max_val);
u32 Input_SetJoystickDeadzone(s32 index, u32 deadzone);
M_HRESULT Input_AcquireAllDevices(s32 acquire);
u32 Input_InitializeDirectInput(M_HWND owner_hwnd, MidgardJoyDeviceEntry **out_joysticks);
u32 Input_QueryJoystickCaps(const M_DIDEVICEINSTANCEA *inst, M_HWND owner_hwnd);
u32 Input_EnumEffectsNoOp(const void *eff_info, void *ctx);
u32 Input_FormatJoystickAxes(const M_DIDEVICEOBJECTINSTANCEA *obj_inst, void *ctx);
void Input_ShutdownDirectInput(void);
s32 Input_IsEqualGuid(const M_GUID *a, const M_GUID *b);

#endif /* MIDGARD_INPUT_DINPUT_JOY_H */
