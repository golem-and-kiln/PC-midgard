/* DirectInput keyboard and joystick enumeration, polling, property tuning and shutdown. */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "game_globals.h"
#include "input/dinput_joy.h"

static const MidgardHresultEntry s_dx_hresult_table[145] = {
    {(s32)0x00000000U, "No error."},
    {(s32)0x88760005U, "This object is already initialized."},
    {(s32)0x8876023EU, "Return if a clipper object is attached to the source surface passed into a BltFast call."},
    {(s32)0x8876000AU, "This surface can not be attached to the requested surface."},
    {(s32)0x88760014U, "This surface can not be detached from the requested surface."},
    {(s32)0x88760249U, "Windows can not create any more DCs."},
    {(s32)0x88760247U, "Can't duplicate primary & 3D surfaces, or surfaces that are implicitly created."},
    {(s32)0x88760237U, "An attempt was made to set a cliplist for a clipper object that is already monitoring an hwnd."},
    {(s32)0x88760190U, "No src color key specified for this operation."},
    {(s32)0x88760028U, "Support is currently not available."},
    {(s32)0x88760232U, "A DirectDraw object representing this driver has already been created for this process."},
    {(s32)0x88760037U, "An exception was encountered while performing the requested operation."},
    {(s32)0x88760245U, "An attempt was made to set the cooperative level when it was already set to exclusive."},
    {M_HR_E_FAIL, "Generic failure."},
    {(s32)0x8876005AU, "Height of rectangle provided is not a multiple of reqd alignment."},
    {(s32)0x8876023BU, "The CooperativeLevel HWND has already been set. It can not be reset while the process has surfaces or palettes created."},
    {(s32)0x8876023AU, "HWND used by DirectDraw CooperativeLevel has been subclassed, this prevents DirectDraw from restoring state."},
    {(s32)0x8876024CU, "This surface can not be restored because it is an implicitly created surface."},
    {(s32)0x8876005FU, "Unable to match primary surface creation request with existing primary surface."},
    {(s32)0x88760064U, "One or more of the caps bits passed to the callback are incorrect."},
    {(s32)0x8876006EU, "DirectDraw does not support the provided cliplist."},
    {(s32)0x88760231U, "The GUID passed to DirectDrawCreate is not a valid DirectDraw driver identifier."},
    {(s32)0x88760078U, "DirectDraw does not support the requested mode."},
    {(s32)0x88760082U, "DirectDraw received a pointer that was an invalid DIRECTDRAW object."},
    {M_HR_E_INVALIDARG, "One or more of the parameters passed to the function are incorrect."},
    {(s32)0x88760091U, "The pixel format was invalid as specified."},
    {(s32)0x88760243U, "Returned when the position of the overlay on the destination is no longer legal for that destination."},
    {(s32)0x88760096U, "Rectangle provided was invalid."},
    {(s32)0x887600A0U, "Operation could not be carried out because one or more surfaces are locked."},
    {(s32)0x887600AAU, "There is no 3D present."},
    {(s32)0x887600B4U, "Operation could not be carried out because there is no alpha accleration hardware present or available."},
    {(s32)0x8876023FU, "No blitter hardware present."},
    {(s32)0x887600CDU, "No cliplist available."},
    {(s32)0x88760238U, "No clipper object attached to surface object."},
    {(s32)0x887600D2U, "Operation could not be carried out because there is no color conversion hardware present or available."},
    {(s32)0x887600D7U, "Surface doesn't currently have a color key"},
    {(s32)0x887600DCU, "Operation could not be carried out because there is no hardware support of the destination color key."},
    {(s32)0x887600D4U, "Create function called without DirectDraw object method SetCooperativeLevel being called."},
    {(s32)0x8876024AU, "No DC was ever created for this surface."},
    {(s32)0x88760240U, "No DirectDraw ROP hardware."},
    {(s32)0x88760233U, "A hardware-only DirectDraw object creation was attempted but the driver does not support any hardware."},
    {(s32)0x88760235U, "Software emulation not available."},
    {(s32)0x887600E1U, "Operation requires the application to have exclusive mode but the application does not have exclusive mode."},
    {(s32)0x887600E6U, "Flipping visible surfaces is not supported."},
    {(s32)0x887600F0U, "There is no GDI present."},
    {(s32)0x88760239U, "Clipper notification requires an HWND or no HWND has previously been set as the CooperativeLevel HWND."},
    {(s32)0x887600FAU, "Operation could not be carried out because there is no hardware present or available."},
    {(s32)0x88760242U, "Returned when GetOverlayPosition is called on an overlay that UpdateOverlay has never been called on to establish a destination."},
    {(s32)0x88760104U, "Operation could not be carried out because there is no overlay hardware present or available."},
    {(s32)0x8876023CU, "No palette object attached to this surface."},
    {(s32)0x8876023DU, "No hardware support for 16 or 256 color palettes."},
    {(s32)0x88760118U, "Operation could not be carried out because there is no appropriate raster op hardware present or available."},
    {(s32)0x88760122U, "Operation could not be carried out because there is no rotation hardware present or available."},
    {(s32)0x88760136U, "Operation could not be carried out because there is no hardware support for stretching."},
    {(s32)0x8876013CU, "DirectDrawSurface is not in 4 bit color palette and the requested operation requires 4 bit color palette."},
    {(s32)0x8876013DU, "DirectDrawSurface is not in 4 bit color index palette and the requested operation requires 4 bit color index palette."},
    {(s32)0x88760140U, "DirectDrawSurface is not in 8 bit color mode and the requested operation requires 8 bit color."},
    {(s32)0x88760244U, "Returned when an overlay member is called for a non-overlay surface."},
    {(s32)0x8876014AU, "Operation could not be carried out because there is no texture mapping hardware present or available."},
    {(s32)0x88760246U, "An attempt has been made to flip a surface that is not flippable."},
    {(s32)0x887600FFU, "Requested item was not found."},
    {(s32)0x88760248U, "Surface was not locked.  An attempt to unlock a surface that was not locked at all, or by this process, has been attempted."},
    {(s32)0x8876024DU, "The surface being used is not a palette-based surface."},
    {(s32)0x8876014FU, "Operation could not be carried out because there is no hardware support for vertical blank synchronized operations."},
    {(s32)0x88760154U, "Operation could not be carried out because there is no hardware support for zbuffer blitting."},
    {(s32)0x8876015EU, "Overlay surfaces could not be z layered based on their BltOrder because the hardware does not support z layering of overlays."},
    {(s32)0x88760168U, "The hardware needed for the requested operation has already been allocated."},
    {M_HR_E_OUTOFMEMORY, "DirectDraw does not have enough memory to perform the operation."},
    {(s32)0x8876017CU, "DirectDraw does not have enough memory to perform the operation."},
    {(s32)0x8876017EU, "The hardware does not support clipped overlays."},
    {(s32)0x88760180U, "Can only have ony color key active at one time for overlays."},
    {(s32)0x88760241U, "Returned when GetOverlayPosition is called on a hidden overlay."},
    {(s32)0x88760183U, "Access to this palette is being refused because the palette is already locked by another thread."},
    {(s32)0x88760234U, "This process already has created a primary surface."},
    {(s32)0x88760236U, "Region passed to Clipper::GetClipList is too small."},
    {(s32)0x8876019AU, "This surface is already attached to the surface it is being attached to."},
    {(s32)0x887601A4U, "This surface is already a dependency of the surface it is being made a dependency of."},
    {(s32)0x887601AEU, "Access to this surface is being refused because the surface is already locked by another thread."},
    {(s32)0x887601B8U, "Access to surface refused because the surface is obscured."},
    {(s32)0x887601C2U, "Access to this surface is being refused because the surface memory is gone. The DirectDrawSurface object representing this surface should have Restore called on it."},
    {(s32)0x887601CCU, "The requested surface is not attached."},
    {(s32)0x887601D6U, "Height requested by DirectDraw is too large."},
    {(s32)0x887601E0U, "Size requested by DirectDraw is too large, but the individual height and width are OK."},
    {(s32)0x887601EAU, "Width requested by DirectDraw is too large."},
    {M_HR_E_NOTIMPL, "Action not supported."},
    {(s32)0x887601FEU, "FOURCC format requested is unsupported by DirectDraw."},
    {(s32)0x88760208U, "Bitmask in the pixel format requested is unsupported by DirectDraw."},
    {(s32)0x88760219U, "Vertical blank is in progress."},
    {(s32)0x8876021CU, "Informs DirectDraw that the previous Blt which is transfering information to or from this Surface is incomplete."},
    {(s32)0x8876024BU, "This surface can not be restored because it was created in a different mode."},
    {(s32)0x88760230U, "Rectangle provided was not horizontally aligned on required boundary."},
    {(s32)0x887602BCU, "D3DERR_BADMAJORVERSION"},
    {(s32)0x887602BDU, "D3DERR_BADMINORVERSION"},
    {(s32)0x887602CAU, "D3DERR_EXECUTE_LOCKED"},
    {(s32)0x887602CBU, "D3DERR_EXECUTE_NOT_LOCKED"},
    {(s32)0x887602C6U, "D3DERR_EXECUTE_CREATE_FAILED"},
    {(s32)0x887602C7U, "D3DERR_EXECUTE_DESTROY_FAILED"},
    {(s32)0x887602C8U, "D3DERR_EXECUTE_LOCK_FAILED"},
    {(s32)0x887602C9U, "D3DERR_EXECUTE_UNLOCK_FAILED"},
    {(s32)0x887602CCU, "D3DERR_EXECUTE_FAILED"},
    {(s32)0x887602CDU, "D3DERR_EXECUTE_CLIPPED_FAILED"},
    {(s32)0x887602D0U, "D3DERR_TEXTURE_NO_SUPPORT"},
    {(s32)0x887602D8U, "D3DERR_TEXTURE_NOT_LOCKED"},
    {(s32)0x887602D7U, "D3DERR_TEXTURELOCKED"},
    {(s32)0x887602D1U, "D3DERR_TEXTURE_CREATE_FAILED"},
    {(s32)0x887602D2U, "D3DERR_TEXTURE_DESTROY_FAILED"},
    {(s32)0x887602D3U, "D3DERR_TEXTURE_LOCK_FAILED"},
    {(s32)0x887602D4U, "D3DERR_TEXTURE_UNLOCK_FAILED"},
    {(s32)0x887602D5U, "D3DERR_TEXTURE_LOAD_FAILED"},
    {(s32)0x887602DAU, "D3DERR_MATRIX_CREATE_FAILED"},
    {(s32)0x887602DBU, "D3DERR_MATRIX_DESTROY_FAILED"},
    {(s32)0x887602DCU, "D3DERR_MATRIX_SETDATA_FAILED"},
    {(s32)0x887602DEU, "D3DERR_SETVIEWPORTDATA_FAILED"},
    {(s32)0x887602E4U, "D3DERR_MATERIAL_CREATE_FAILED"},
    {(s32)0x887602E5U, "D3DERR_MATERIAL_DESTROY_FAILED"},
    {(s32)0x887602E6U, "D3DERR_MATERIAL_SETDATA_FAILED"},
    {(s32)0x887602EEU, "D3DERR_LIGHT_SET_FAILED"},
    {(s32)0x8876030DU, "D3DRMERR_BADOBJECT"},
    {(s32)0x8876030EU, "D3DRMERR_BADTYPE"},
    {(s32)0x8876030FU, "D3DRMERR_BADALLOC"},
    {(s32)0x88760310U, "D3DRMERR_FACEUSED"},
    {(s32)0x88760311U, "D3DRMERR_NOTFOUND"},
    {(s32)0x88760312U, "D3DRMERR_NOTDONEYET"},
    {(s32)0x88760313U, "The file was not found."},
    {(s32)0x88760314U, "D3DRMERR_BADFILE"},
    {(s32)0x88760315U, "D3DRMERR_BADDEVICE"},
    {(s32)0x88760316U, "D3DRMERR_BADVALUE"},
    {(s32)0x88760317U, "D3DRMERR_BADMAJORVERSION"},
    {(s32)0x88760318U, "D3DRMERR_BADMINORVERSION"},
    {(s32)0x88760319U, "D3DRMERR_UNABLETOEXECUTE"},
    {(s32)0x8878000AU, "DSERR_ALLOCATED"},
    {(s32)0x8878001EU, "DSERR_CONTROLUNAVAIL"},
    {M_HR_E_INVALIDARG, "DSERR_INVALIDPARAM"},
    {(s32)0x88780032U, "DSERR_INVALIDCALL"},
    {M_HR_E_FAIL, "DSERR_GENERIC"},
    {(s32)0x88780046U, "DSERR_PRIOLEVELNEEDED"},
    {M_HR_E_OUTOFMEMORY, "DSERR_OUTOFMEMORY"},
    {(s32)0x88780064U, "DSERR_BADFORMAT"},
    {M_HR_E_NOTIMPL, "DSERR_UNSUPPORTED"},
    {(s32)0x88780078U, "DSERR_NODRIVER"},
    {(s32)0x88780082U, "DSERR_ALREADYINITIALIZED"},
    {M_HR_CLASS_NOAGG, "DSERR_NOAGGREGATION"},
    {(s32)0x88780096U, "DSERR_BUFFERLOST"},
    {(s32)0x887800A0U, "DSERR_OTHERAPPHASPRIO"},
    {(s32)0x887800AAU, "DSERR_UNINITIALIZED"}
};

static const MidgardJoyTypeName s_joystick_type_names[7] = {
    {2, "a traditional joystick"},
    {3, "a joystick optimized for flight simulation"},
    {4, "a device whose primary purpose is to provide button input"},
    {5, "a device for yaw control"},
    {6, "a steering wheel"},
    {7, "a device that tracks the movement of the user's head"},
    {0, "unknown type"}
};

const char *Input_LookupHresultText(M_HRESULT hr)
{
    s32 i;

    for (i = 0; i < (s32)ARRAY_COUNT(s_dx_hresult_table); i++) {
        if (s_dx_hresult_table[i].hr == hr) {
            return s_dx_hresult_table[i].text;
        }
    }
    return "Unknown HRESULT";
}

void Input_FormatLogLine(const char *fmt, ...)
{
    char line_buf[256];
    va_list args;

    va_start(args, fmt);
    vsnprintf(line_buf, sizeof(line_buf), fmt, args);
    va_end(args);
    lstrcatA(line_buf, "\r\n");
}

M_HRESULT Input_PollKeyboard(void)
{
    M_HRESULT hr = 0;

    if (g_input_state.dinput == NULL) {
        return 1;
    }

    while (g_input_state.keyboard->lpVtbl->Poll(g_input_state.keyboard) >= 0) {
        hr = g_input_state.keyboard->lpVtbl->GetDeviceState(
            g_input_state.keyboard, sizeof(g_input_state.key_state), g_input_state.key_state);
        if ((hr == M_HR_DIERR_INPUTLOST &&
             g_input_state.keyboard->lpVtbl->Acquire(g_input_state.keyboard) < 0) ||
            hr != M_HR_DIERR_INPUTLOST) {
            break;
        }
    }

    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
        memset(g_input_state.key_state, 0, sizeof(g_input_state.key_state));
    }
    return hr;
}

u32 Input_PollAllJoysticks(void)
{
    s32 i;
    M_HRESULT hr = 0;

    for (i = 0; i < 16 && hr >= 0; i++) {
        M_IDirectInputDevice *joy = g_input_state.joysticks[i].device;
        if (joy == NULL) {
            continue;
        }
        do {
            hr = joy->lpVtbl->Poll(joy);
            if (hr >= 0) {
                hr = joy->lpVtbl->GetDeviceState(joy, sizeof(M_DIJOYSTATE), &g_input_state.joysticks[i].state);
                if (hr != M_HR_DIERR_INPUTLOST) {
                    break;
                }
            }
            hr = joy->lpVtbl->Acquire(joy);
            if (hr < 0) {
                break;
            }
        } while (hr == M_HR_DIERR_INPUTLOST);
    }

    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
    }
    return 0;
}

s32 Input_GetJoystickCount(void)
{
    s32 count = 0;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (g_input_state.joysticks[i].device != NULL) {
            count++;
        }
    }
    return count;
}

s32 Input_GetJoystickCaps(s32 index, M_DIDEVCAPS **out_caps)
{
    M_IDirectInputDevice *joy = g_input_state.joysticks[index].device;

    *out_caps = NULL;
    if (joy != NULL) {
        *out_caps = &g_input_state.joysticks[index].caps;
    }
    return (joy == NULL) ? 1 : 0;
}

s32 Input_GetJoystickStatePtr(s32 index, M_DIJOYSTATE **out_state)
{
    M_IDirectInputDevice *joy = g_input_state.joysticks[index].device;

    *out_state = &g_input_state.neutral_joy_state;
    if (joy != NULL) {
        *out_state = &g_input_state.joysticks[index].state;
    }
    return (joy == NULL) ? 1 : 0;
}

u32 Input_SetJoystickAxisRange(s32 index, u32 axis_obj_id, s32 min_val, s32 max_val)
{
    M_IDirectInputDevice *joy = g_input_state.joysticks[index].device;
    M_DIPROPRANGE range_prop;
    M_HRESULT hr;

    if (joy == NULL) {
        return 1;
    }

    range_prop.size = (u32)sizeof(range_prop);
    range_prop.header_size = 16U;
    range_prop.obj = axis_obj_id;
    range_prop.how = 1U;
    range_prop.min = min_val;
    range_prop.max = max_val;

    hr = joy->lpVtbl->SetProperty(joy, (const void *)(uintptr_t)4U, &range_prop);
    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
    }
    return 0;
}

u32 Input_SetJoystickDeadzone(s32 index, u32 deadzone)
{
    M_IDirectInputDevice *joy = g_input_state.joysticks[index].device;
    M_DIPROPDWORD dword_prop;
    M_HRESULT hr;

    if (joy == NULL) {
        return 1;
    }

    dword_prop.size = (u32)sizeof(dword_prop);
    dword_prop.header_size = 16U;
    dword_prop.obj = 0;
    dword_prop.how = 0;
    dword_prop.data = deadzone;

    hr = joy->lpVtbl->SetProperty(joy, (const void *)(uintptr_t)9U, &dword_prop);
    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
    }
    return 0;
}

M_HRESULT Input_AcquireAllDevices(s32 acquire)
{
    M_HRESULT hr = 1;
    s32 i;

    if (g_input_state.keyboard != NULL) {
        if (acquire == 0) {
            hr = g_input_state.keyboard->lpVtbl->Unacquire(g_input_state.keyboard);
        } else {
            hr = g_input_state.keyboard->lpVtbl->Acquire(g_input_state.keyboard);
        }
    }

    for (i = 0; i < g_input_state.joystick_count && hr >= 0; i++) {
        M_IDirectInputDevice *joy = g_input_state.joysticks[i].device;
        if (joy == NULL) {
            continue;
        }
        if (acquire == 0) {
            hr = joy->lpVtbl->Unacquire(joy);
        } else {
            hr = joy->lpVtbl->Acquire(joy);
        }
    }

    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
    }
    return hr;
}

u32 Input_InitializeDirectInput(M_HWND owner_hwnd, MidgardJoyDeviceEntry **out_joysticks)
{
    M_HINSTANCE inst;
    M_IDirectInputDevice *kb_dev = NULL;
    M_HRESULT hr;
    s32 i;

    Input_FormatLogLine("<DiectInput>");
    inst = (M_HINSTANCE)(uintptr_t)GetWindowLongA(owner_hwnd, -6);
    hr = DirectInputCreateA(inst, 0x0500U, &g_input_state.dinput, NULL);
    if (hr >= 0) {
        memset(g_input_state.key_state, 0, sizeof(g_input_state.key_state));
        hr = g_input_state.dinput->lpVtbl->CreateDevice(
            g_input_state.dinput, &M_GUID_SysKeyboard, &kb_dev, NULL);
        if (hr >= 0 &&
            kb_dev->lpVtbl->QueryInterface(kb_dev, &M_IID_IDirectInputDevice2A, (void **)&g_input_state.keyboard) >= 0) {
            if (kb_dev->lpVtbl->Release(kb_dev) == 0) {
                kb_dev = NULL;
            }
            hr = g_input_state.keyboard->lpVtbl->SetDataFormat(
                g_input_state.keyboard, &g_c_di_df_keyboard_tag);
            if (hr >= 0 &&
                (hr = g_input_state.keyboard->lpVtbl->SetCooperativeLevel(g_input_state.keyboard, owner_hwnd, 6U)) >= 0) {
                g_input_state.joystick_count = 0;
                memset(g_input_state.joysticks, 0, sizeof(g_input_state.joysticks));
                memset(&g_input_state.neutral_joy_state, 0, sizeof(g_input_state.neutral_joy_state));
                for (i = 0; i < 4; i++) {
                    g_input_state.neutral_joy_state.pov[i] = 0xFFFFFFFFU;
                }

                hr = g_input_state.dinput->lpVtbl->EnumDevices(
                    g_input_state.dinput, 4U, (void *)Input_QueryJoystickCaps, owner_hwnd, 1U);
                if (hr >= 0) {
                    if (g_input_state.joystick_count == 0) {
                        Input_FormatLogLine("dilib: Joystick not found.");
                    }
                    for (i = 0; i < g_input_state.joystick_count; i++) {
                        Input_SetJoystickAxisRange(i, 0, -1000, 1000);
                        Input_SetJoystickAxisRange(i, 4U, -1000, 1000);
                    }
                    if (GetActiveWindow() != owner_hwnd || Input_AcquireAllDevices(1) >= 0) {
                        if (out_joysticks != NULL) {
                            *out_joysticks = g_input_state.joysticks;
                        }
                        return 1;
                    }
                }
            }
        }
    }

    if (hr < 0) {
        Input_FormatLogLine("dilib: %s", Input_LookupHresultText(hr));
    }
    Input_AcquireAllDevices(0);
    if (g_input_state.keyboard != NULL &&
        g_input_state.keyboard->lpVtbl->Release(g_input_state.keyboard) == 0) {
        g_input_state.keyboard = NULL;
    }
    if (g_input_state.dinput != NULL &&
        g_input_state.dinput->lpVtbl->Release(g_input_state.dinput) == 0) {
        g_input_state.dinput = NULL;
    }
    return 0;
}

u32 Input_QueryJoystickCaps(const M_DIDEVICEINSTANCEA *inst, M_HWND owner_hwnd)
{
    M_DIDEVCAPS caps;
    M_IDirectInputDevice *dev1 = NULL;
    M_IDirectInputDevice *dev2 = NULL;
    M_HRESULT hr;
    s32 type_idx;
    const char *ff_suffix;
    s32 slot;

    memset(&caps, 0, sizeof(caps));
    caps.size = (u32)sizeof(caps);
    hr = g_input_state.dinput->lpVtbl->CreateDevice(
        g_input_state.dinput, &inst->guid_instance, &dev1, NULL);
    if (hr >= 0) {
        dev1->lpVtbl->QueryInterface(dev1, &M_IID_IDirectInputDevice2A, (void **)&dev2);
        if (dev1->lpVtbl->Release(dev1) == 0) {
            dev1 = NULL;
        }
        hr = dev2->lpVtbl->SetDataFormat(dev2, &g_c_di_df_joystick_tag);
        if (hr >= 0 &&
            dev2->lpVtbl->SetCooperativeLevel(dev2, owner_hwnd, 5U) >= 0 &&
            dev2->lpVtbl->GetCapabilities(dev2, &caps) >= 0) {
            Input_FormatLogLine("dilib: \"%s\" is detected.", inst->instance_name, inst->product_name);
            for (type_idx = 0; s_joystick_type_names[type_idx].type_id != 0; type_idx++) {
                if (s_joystick_type_names[type_idx].type_id == (s32)((inst->dev_type >> 8) & 0xFFU)) {
                    break;
                }
            }
            ff_suffix = ((caps.flags & 0x100U) != 0) ? " (Support Force Feedback)" : "";
            Input_FormatLogLine(
                "dilib: Capabilities: %dAxes, %dButtons, %dPOVs%s",
                caps.axes, caps.buttons, caps.povs, ff_suffix);
            Input_FormatLogLine("dilib: This is %s.", s_joystick_type_names[type_idx].label);
            Input_FormatLogLine("dilib: Object list");

            dev2->lpVtbl->EnumObjects(dev2, (void *)Input_FormatJoystickAxes, NULL, 0);
            if ((caps.flags & 0x100U) != 0) {
                dev2->lpVtbl->EnumEffects(dev2, (void *)Input_EnumEffectsNoOp, NULL, 0);
            }

            slot = g_input_state.joystick_count;
            memcpy(&g_input_state.joysticks[slot].caps, &caps, sizeof(caps));
            g_input_state.joysticks[slot].device = dev2;
            lstrcpyA(g_input_state.joysticks[slot].product_name, inst->product_name);
            g_input_state.joystick_count++;
        }
    }
    return 1;
}

u32 Input_EnumEffectsNoOp(const void *eff_info, void *ctx)
{
    (void)eff_info;
    (void)ctx;
    return 1;
}

u32 Input_FormatJoystickAxes(const M_DIDEVICEOBJECTINSTANCEA *obj_inst, void *ctx)
{
    char text[260];

    (void)ctx;
    wsprintfA(text, "%s: ", obj_inst->name);
    if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_XAxis) != 0) {
        lstrcatA(text, "X-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_YAxis) != 0) {
        lstrcatA(text, "Y-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_ZAxis) != 0) {
        lstrcatA(text, "Z-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_RxAxis) != 0) {
        lstrcatA(text, "Rx-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_RyAxis) != 0) {
        lstrcatA(text, "Ry-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_RzAxis) != 0) {
        lstrcatA(text, "Rz-Axis");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_Button) != 0) {
        lstrcatA(text, "Button");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_Slider) != 0) {
        lstrcatA(text, "Slider");
    } else if (Input_IsEqualGuid(&obj_inst->guid_type, &M_GUID_POV) != 0) {
        lstrcatA(text, "POV");
    } else {
        lstrcatA(text, "Unknown");
    }
    Input_FormatLogLine(text);
    return 1;
}

void Input_ShutdownDirectInput(void)
{
    s32 i;

    if (g_input_state.keyboard != NULL) {
        g_input_state.keyboard->lpVtbl->Unacquire(g_input_state.keyboard);
        if (g_input_state.keyboard->lpVtbl->Release(g_input_state.keyboard) == 0) {
            g_input_state.keyboard = NULL;
        }
    }
    for (i = 0; i < g_input_state.joystick_count; i++) {
        M_IDirectInputDevice *joy = g_input_state.joysticks[i].device;
        if (joy != NULL) {
            joy->lpVtbl->Unacquire(joy);
            if (joy->lpVtbl->Release(joy) == 0) {
                g_input_state.joysticks[i].device = NULL;
            }
        }
    }
    if (g_input_state.dinput != NULL &&
        g_input_state.dinput->lpVtbl->Release(g_input_state.dinput) == 0) {
        g_input_state.dinput = NULL;
    }
}

s32 Input_IsEqualGuid(const M_GUID *a, const M_GUID *b)
{
    return (memcmp(a, b, sizeof(M_GUID)) == 0) ? 1 : 0;
}
