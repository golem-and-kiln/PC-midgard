#ifndef MIDGARD_TYPES_INPUT_H
#define MIDGARD_TYPES_INPUT_H

/* =========================================================================
 * DirectInput Keyboard & Joystick State Types
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

#define M_DIK_ESCAPE      0x01U
#define M_DIK_RETURN      0x1CU
#define M_DIK_Z           0x2CU
#define M_DIK_X           0x2DU
#define M_DIK_NUMPADENTER 0x9CU
#define M_DIK_UP          0xC8U
#define M_DIK_LEFT        0xCBU
#define M_DIK_RIGHT       0xCDU
#define M_DIK_DOWN        0xD0U

typedef struct MidgardJoyAxisRange {
    s32 min_val;
    s32 max_val;
    s32 center_val;
    s32 deadzone;
} MidgardJoyAxisRange;

typedef struct MidgardJoyDeviceEntry {
    M_IDirectInputDevice *device;
    M_DIDEVCAPS caps;
    M_DIJOYSTATE state;
    M_GUID guid_instance;
    char product_name[260];
    char instance_name[260];
    s32 supports_ff;
    s32 acquired;
} MidgardJoyDeviceEntry;

typedef struct MidgardHresultEntry {
    s32 hr;
    const char *text;
} MidgardHresultEntry;

typedef struct MidgardJoyTypeName {
    s32 type_id;
    const char *label;
} MidgardJoyTypeName;

typedef struct MidgardInputState {
    M_IDirectInput *dinput;
    M_IDirectInputDevice *keyboard;
    M_HWND owner_hwnd;
    s32 joystick_count;
    s32 active_joystick;
    MidgardJoyDeviceEntry joysticks[16];
    M_DIJOYSTATE neutral_joy_state;
    u8 key_state[256];
    u8 prev_key_state[256];
    s32 button_map[16];
    s32 joy_axis_deadzone;
    s32 mouse_x;
    s32 mouse_y;
    s32 mouse_buttons;
    s32 action_keys[7];
    u32 action_joy_masks[6];
    u32 prev_joy_buttons;
    s32 prev_menu_key;
    s32 prev_map_key;
    s32 prev_item_key;
    s32 prev_guard_hold;
    s32 guard_hold;
    s32 dash_hold;
} MidgardInputState;

#endif /* MIDGARD_TYPES_INPUT_H */
