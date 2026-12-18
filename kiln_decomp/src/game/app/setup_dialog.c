/* Launcher setup dialog sheets, driver/sound/joystick enumeration and test demos. */

#include <string.h>

#include "game_globals.h"
#include "app/setup_dialog.h"
#include "vfs/pak_loader.h"
#include "audio/dsound_sfx.h"
#include "audio/bgm_player.h"
#include "input/dinput_joy.h"
#include "render/ddraw_surface.h"

#define SETUP_IDOK                    1
#define SETUP_IDCANCEL                2
#define SETUP_IDAPPLY                 3
#define SETUP_IDC_VERSION_TXT         0x03EF
#define SETUP_IDC_DRV_LABEL           0x03F0
#define SETUP_IDC_MODE_COMBO          0x03F1
#define SETUP_IDC_DS_COMBO            0x03F2
#define SETUP_IDC_ALPHA_CHK           0x03F3
#define SETUP_IDC_MUSIC_TXT           0x03F4
#define SETUP_IDC_LISTENER_TXT        0x03F5
#define SETUP_IDC_JOY_TXT             0x03F6
#define SETUP_IDC_TAB_CTRL            0x03F8
#define SETUP_IDC_WINDOW_RADIO        0x03FA
#define SETUP_IDC_FULLSCR_RADIO       0x03FB
#define SETUP_IDC_SPEAKER_COMBO       0x03FF
#define SETUP_IDC_SFX_SLIDER          0x0400
#define SETUP_IDC_BGM_SLIDER          0x0401
#define SETUP_IDC_JOY_COMBO           0x0402
#define SETUP_IDC_LISTENER_CAM        0x0403
#define SETUP_IDC_LISTENER_PLR        0x0404
#define SETUP_IDC_MUSIC_CD            0x0405
#define SETUP_IDC_MUSIC_PCM           0x0406
#define SETUP_IDC_RES_LABEL           0x0408
#define SETUP_IDC_FEAT_LABEL          0x0409
#define SETUP_IDC_SND_LABEL           0x040A
#define SETUP_IDC_DITHER_CHK          0x040B
#define SETUP_IDC_FILTER_CHK          0x040C
#define SETUP_IDC_FOG_CHK             0x040D
#define SETUP_IDC_PRESET_BTN          0x040F
#define SETUP_IDC_PRESET_LIST         0x0410
#define SETUP_IDC_TEST_AUDIO          0x0414
#define SETUP_IDC_EAX_BTN             0x041E
#define SETUP_IDD_TAB_INFO            0x0074U
#define SETUP_IDD_TAB_GRAPHICS        0x0079U
#define SETUP_IDD_TAB_SOUND           0x007AU
#define SETUP_IDD_TAB_JOYSTICK        0x007BU
#define SETUP_IDD_PRESET_DLG          0x007CU
#define SETUP_IDD_JOY_CAPTURE         0x0088U
#define SETUP_IDI_JOY_ICON            0x0084U
#define SETUP_IDB_EAX_BASE            0x0091U
#define SETUP_DINPUT_VERSION          0x0500U
#define SETUP_EAX_PROP_ID             1U

static void Setup_PlayDemoSound3D(
    const char *wav_name, s32 slot, s32 set_max_early,
    f32 x, f32 y, f32 z, s32 set_vel, f32 vx)
{
    M_IDirectSound3DBuffer *buf3d = g_setup_dlg.test_sfx_3d[slot];
    const char *wav_path;

    if (wav_name != NULL) {
        wav_path = Vfs_FormatAssetPath(MIDGARD_ASSET_WAVE, wav_name);
        Audio_StartPollTimer(
            wav_path, (g_setup_dlg.sound_volume - 100) * 100,
            &g_setup_dlg.test_sfx_buf, &g_setup_dlg.test_sfx_3d[slot]);
        buf3d = g_setup_dlg.test_sfx_3d[slot];
    }
    if (g_dsound_state.supports_3d != 0) {
        Setup_ApplyTestBufferEax(g_setup_dlg.test_sfx_buf, g_setup_dlg.eax_flag);
    }
    if (buf3d != NULL) {
        if (set_max_early != 0) {
            buf3d->lpVtbl->SetMaxDistance(buf3d, 10.0f, 0);
        }
        buf3d->lpVtbl->SetMinDistance(buf3d, 0.1f, 0);
        buf3d->lpVtbl->SetMaxDistance(buf3d, 100.0f, 0);
        buf3d->lpVtbl->SetPosition(buf3d, x, y, z, 0);
        if (set_vel != 0) {
            buf3d->lpVtbl->SetVelocity(buf3d, vx, 0.0f, 0.0f, 0);
        }
    }
}

s32 Setup_WaitDialogProc(M_HWND hwnd, s32 msg, u32 wparam)
{
    s32 i;
    u32 ctrl_id;
    u32 notify;

    if (msg == (s32)M_WM_CLOSE) {
        EndDialog(hwnd, 0);
        return 1;
    }
    if (msg == (s32)M_WM_INITDIALOG) {
        for (i = 0; g_driver_presets[i].name != NULL; i++) {
            SendDlgItemMessageA(
                hwnd, SETUP_IDC_PRESET_LIST, M_LB_ADDSTRING, 0,
                (M_LPARAM)g_driver_presets[i].name);
        }
        g_setup_dlg.selected_preset = -1;
        SendDlgItemMessageA(hwnd, SETUP_IDC_PRESET_LIST, M_LB_SETCURSEL, (M_WPARAM)-1, 0);
        EnableWindow(GetDlgItem(hwnd, SETUP_IDOK), 0);
        return 1;
    }
    if (msg != (s32)M_WM_COMMAND) {
        return 0;
    }

    ctrl_id = wparam & 0xFFFFU;
    notify = wparam >> 16;
    if (ctrl_id == SETUP_IDCANCEL) {
        EndDialog(hwnd, 0);
        return 1;
    }
    if (ctrl_id == SETUP_IDC_PRESET_LIST) {
        if (notify != 1U && notify != 2U) {
            return 1;
        }
        g_setup_dlg.selected_preset = (s32)SendDlgItemMessageA(
            hwnd, SETUP_IDC_PRESET_LIST, M_LB_GETCURSEL, 0, 0);
        EnableWindow(GetDlgItem(hwnd, SETUP_IDOK), 1);
        if (notify != 2U) {
            return 1;
        }
    } else if (ctrl_id != SETUP_IDOK) {
        return 0;
    }

    if (g_setup_dlg.selected_preset >= 0) {
        const MidgardDriverPreset *p = &g_driver_presets[g_setup_dlg.selected_preset];
        g_setup_dlg.no_dither = (p->allow_dither == 0) ? 1 : 0;
        g_setup_dlg.no_filter = (p->allow_filter == 0) ? 1 : 0;
        g_setup_dlg.no_fog = (p->allow_fog == 0) ? 1 : 0;
        g_setup_dlg.no_alpha = (p->allow_alpha == 0) ? 1 : 0;
    }
    EndDialog(hwnd, 1);
    return 1;
}

s32 Setup_MainSheetProc(M_HWND hwnd, u32 msg, u32 wparam, u32 *lparam_hdr)
{
    char text[80];
    s32 i;

    if (msg < M_WM_COMMAND) {
        if (msg == M_WM_INITDIALOG) {
            M_IDirectInput *di = NULL;
            M_HWND tab_hwnd;
            M_TCITEMA item;
            M_HINSTANCE inst;

            wsprintfA(text, "Version %d.%02d", 1, 21);
            SetDlgItemTextA(hwnd, SETUP_IDC_VERSION_TXT, text);
            g_setup_dlg.window_mode = (Config_ReadRegistryDword("Main", "WindowMode") != 0U) ? 1 : 0;
            g_setup_dlg.width = (s32)Config_ReadRegistryDword("Main", "ScreenWidth");
            g_setup_dlg.height = (s32)Config_ReadRegistryDword("Main", "ScreenHeight");
            g_setup_dlg.bpp = (s32)Config_ReadRegistryDword("Main", "ScreenBpp");
            g_setup_dlg.no_dither = (s32)Config_ReadRegistryDword("Main", "NoDither");
            g_setup_dlg.no_filter = (s32)Config_ReadRegistryDword("Main", "NoFilter");
            g_setup_dlg.no_fog = (s32)Config_ReadRegistryDword("Main", "NoFog");
            g_setup_dlg.no_alpha = (s32)Config_ReadRegistryDword("Main", "NoAlpha");
            g_setup_dlg.listener_pos = (s32)Config_ReadRegistryDword("Main", "ListenerPosition");
            g_setup_dlg.music_device = (s32)Config_ReadRegistryDword("Main", "MusicDevice");
            if (Config_ReadRegistryValue("Main", "SoundVolume", &g_setup_dlg.sound_volume) == 0) {
                g_setup_dlg.sound_volume = 100;
            }
            if (Config_ReadRegistryValue("Main", "MusicVolume", &g_setup_dlg.music_volume) == 0) {
                g_setup_dlg.music_volume = 100;
            }
            g_setup_dlg.speaker_type = (s32)Config_ReadRegistryDword("Main", "SpeakerType");
            if (Config_ReadRegistryValue("Main", "EaxFlag", &g_setup_dlg.eax_flag) == 0) {
                Audio_InitializeDirectSound(hwnd);
                g_setup_dlg.eax_flag = g_dsound_state.supports_3d;
                Audio_ShutdownDirectSound();
            }

            g_setup_dlg.display_dev_count = 0;
            memset(g_setup_dlg.display_devs, 0, sizeof(g_setup_dlg.display_devs));
            DirectDrawEnumerateA((void *)Setup_EnumDisplayDriverCallback, NULL);
            Config_ReadRegistryValue("Main", "DirectDraw", text);
            g_setup_dlg.selected_display_dev = 0;
            for (i = 0; i < g_setup_dlg.display_dev_count; i++) {
                if (lstrcmpA(g_setup_dlg.display_devs[i].driver_name, text) == 0) {
                    Config_ReadRegistryValue("Main", "Direct3D", text);
                    if (lstrcmpA(g_setup_dlg.display_devs[i].device_name, text) == 0) {
                        g_setup_dlg.selected_display_dev = i;
                    }
                }
            }
            Setup_PopulateDisplayModes();

            g_setup_dlg.sound_dev_count = 0;
            memset(g_setup_dlg.sound_devs, 0, sizeof(g_setup_dlg.sound_devs));
            DirectSoundEnumerateA((void *)Setup_EnumSoundDriverCallback, NULL);
            Config_ReadRegistryValue("Main", "DirectSound", text);
            g_setup_dlg.selected_sound_dev = 0;
            for (i = 0; i < g_setup_dlg.sound_dev_count; i++) {
                if (lstrcmpA(g_setup_dlg.sound_devs[i].name, text) == 0) {
                    g_setup_dlg.selected_sound_dev = i;
                }
            }

            inst = (M_HINSTANCE)(intptr_t)GetWindowLongA(hwnd, M_GWL_HINSTANCE);
            DirectInputCreateA(inst, SETUP_DINPUT_VERSION, &di, NULL);
            g_setup_dlg.joy_count = 0;
            if (di != NULL) {
                di->lpVtbl->EnumDevices(
                    di, M_DI8_DEVCLASS_GAMECTRL, (void *)Setup_EnumJoystickDeviceCallback,
                    di, M_DIEDFL_ATTACHEDONLY);
                di->lpVtbl->Release(di);
            }
            Config_ReadRegistryValue("Main", "JoyStick", text);
            g_setup_dlg.selected_joy = 0;
            for (i = 0; i < g_setup_dlg.joy_count; i++) {
                if (lstrcmpA(text, g_setup_dlg.joys[i].product_name) == 0) {
                    g_setup_dlg.selected_joy = i;
                }
            }
            for (i = 0; i < 6; i++) {
                Config_ReadRegistryValue("Main", g_joy_button_cfgs[i].reg_key, &g_joy_button_cfgs[i].button_num);
            }

            memset(&item, 0, sizeof(item));
            item.mask = 1U;
            item.i_image = -1;
            tab_hwnd = GetDlgItem(hwnd, SETUP_IDC_TAB_CTRL);
            item.psz_text = "Information";
            SendMessageA(tab_hwnd, M_TCM_INSERTITEMA, 0, (M_LPARAM)&item);
            item.psz_text = "Graphic";
            SendMessageA(tab_hwnd, M_TCM_INSERTITEMA, 1, (M_LPARAM)&item);
            item.psz_text = "Sound";
            SendMessageA(tab_hwnd, M_TCM_INSERTITEMA, 2, (M_LPARAM)&item);
            item.psz_text = "Joystick";
            SendMessageA(tab_hwnd, M_TCM_INSERTITEMA, 3, (M_LPARAM)&item);
            SendMessageA(tab_hwnd, M_TCM_SETCURSEL, 0, 0);
            g_setup_dlg.active_tab = 0;
            g_setup_dlg.active_page_hwnd = CreateDialogParamA(
                g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_TAB_INFO),
                tab_hwnd, Setup_SummaryTabProc, 0);
            return 1;
        }
        if (msg == M_WM_CLOSE) {
            EndDialog(hwnd, 0);
            return 1;
        }
        if (msg != M_WM_NOTIFY) {
            return 0;
        }
        if (lparam_hdr[1] == SETUP_IDC_TAB_CTRL && lparam_hdr[2] == M_TCN_SELCHANGE) {
            M_HWND tab_hwnd = (M_HWND)(uintptr_t)lparam_hdr[0];
            if (g_setup_dlg.active_page_hwnd != NULL) {
                DestroyWindow(g_setup_dlg.active_page_hwnd);
            }
            g_setup_dlg.active_tab = (s32)SendMessageA(tab_hwnd, M_TCM_GETCURSEL, 0, 0);
            switch (g_setup_dlg.active_tab) {
            case 0:
                g_setup_dlg.active_page_hwnd = CreateDialogParamA(
                    g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_TAB_INFO),
                    tab_hwnd, Setup_SummaryTabProc, 0);
                break;
            case 1:
                g_setup_dlg.active_page_hwnd = CreateDialogParamA(
                    g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_TAB_GRAPHICS),
                    tab_hwnd, Setup_GraphicsTabProc, 0);
                break;
            case 2:
                g_setup_dlg.active_page_hwnd = CreateDialogParamA(
                    g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_TAB_SOUND),
                    tab_hwnd, Setup_AudioTabProc, 0);
                break;
            case 3:
                g_setup_dlg.active_page_hwnd = CreateDialogParamA(
                    g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_TAB_JOYSTICK),
                    tab_hwnd, Setup_OpenPropertySheet, 0);
                break;
            default:
                break;
            }
        }
        return 1;
    }

    if (msg != M_WM_COMMAND) {
        return 0;
    }

    g_setup_dlg.close_action = (s32)(wparam & 0xFFFFU);
    if (g_setup_dlg.close_action == SETUP_IDCANCEL) {
        EndDialog(hwnd, 0);
        return 1;
    }
    if (g_setup_dlg.close_action != SETUP_IDOK && g_setup_dlg.close_action != SETUP_IDAPPLY) {
        return 0;
    }

    {
        const MidgardSetupDisplayDevice *dev = &g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev];
        const char *snd_name = (g_setup_dlg.sound_dev_count < 1)
                               ? g_setup_dlg.empty_sound_name
                               : g_setup_dlg.sound_devs[g_setup_dlg.selected_sound_dev].name;
        const char *joy_name = (g_setup_dlg.joy_count < 1)
                               ? g_setup_dlg.empty_joy_name
                               : g_setup_dlg.joys[g_setup_dlg.selected_joy].product_name;

        Config_WriteRegistryValue("Main", "DirectDraw", M_REG_SZ, dev->driver_name, 0);
        Config_WriteRegistryValue("Main", "Direct3D", M_REG_SZ, dev->device_name, 0);
        Config_WriteRegistryDword("Main", "WindowMode", (u32)g_setup_dlg.window_mode);
        Config_WriteRegistryDword("Main", "ScreenWidth", (u32)g_setup_dlg.width);
        Config_WriteRegistryDword("Main", "ScreenHeight", (u32)g_setup_dlg.height);
        Config_WriteRegistryDword("Main", "ScreenBpp", (u32)g_setup_dlg.bpp);
        Config_WriteRegistryDword("Main", "NoDither", (u32)g_setup_dlg.no_dither);
        Config_WriteRegistryDword("Main", "NoFilter", (u32)g_setup_dlg.no_filter);
        Config_WriteRegistryDword("Main", "NoFog", (u32)g_setup_dlg.no_fog);
        Config_WriteRegistryDword("Main", "NoAlpha", (u32)g_setup_dlg.no_alpha);
        Config_WriteRegistryValue("Main", "DirectSound", M_REG_SZ, snd_name, 0);
        Config_WriteRegistryDword("Main", "ListenerPosition", (u32)g_setup_dlg.listener_pos);
        Config_WriteRegistryDword("Main", "MusicDevice", (u32)g_setup_dlg.music_device);
        Config_WriteRegistryDword("Main", "SoundVolume", (u32)g_setup_dlg.sound_volume);
        Config_WriteRegistryDword("Main", "MusicVolume", (u32)g_setup_dlg.music_volume);
        Config_WriteRegistryDword("Main", "SpeakerType", (u32)g_setup_dlg.speaker_type);
        Config_WriteRegistryDword("Main", "EaxFlag", (u32)g_setup_dlg.eax_flag);
        Config_WriteRegistryValue("Main", "JoyStick", M_REG_SZ, joy_name, 0);
        Config_WriteRegistryDword("Main", "JoyStickNo", (u32)g_setup_dlg.selected_joy);
        for (i = 0; i < 6; i++) {
            Config_WriteRegistryDword(
                "Main", g_joy_button_cfgs[i].reg_key, (u32)g_joy_button_cfgs[i].button_num);
        }
        Config_WriteRegistryDword("Main", "SafetyComplete", 1U);
    }
    EndDialog(hwnd, (g_setup_dlg.close_action == SETUP_IDAPPLY) ? 1 : 0);
    return 1;
}

void Setup_PopulateDisplayModes(void)
{
    M_IDirectDraw *dd = NULL;
    s32 i;
    s32 j;
    MidgardSetupDisplayMode tmp;

    g_setup_dlg.mode_count = 0;
    DirectDrawEnumerateA((void *)Setup_MatchDisplayDeviceCallback, &dd);
    if (dd == NULL &&
        DirectDrawCreate(
            g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev].guid_ptr, &dd, NULL) != 0) {
        return;
    }

    Gfx_EnumHelperDisplayModes(dd, (void *)Setup_EnumDisplayModeCallback);
    dd->lpVtbl->Release(dd);

    for (i = 0; i < g_setup_dlg.mode_count - 1; i++) {
        for (j = i + 1; j < g_setup_dlg.mode_count; j++) {
            s32 key_i = g_setup_dlg.modes[i].bpp * 1000 +
                        g_setup_dlg.modes[i].width + g_setup_dlg.modes[i].height;
            s32 key_j = g_setup_dlg.modes[j].bpp * 1000 +
                        g_setup_dlg.modes[j].width + g_setup_dlg.modes[j].height;
            if (key_i < key_j) {
                tmp = g_setup_dlg.modes[i];
                g_setup_dlg.modes[i] = g_setup_dlg.modes[j];
                g_setup_dlg.modes[j] = tmp;
            }
        }
    }

    for (;;) {
        M_HDC desktop_dc = GetDC(NULL);
        s32 desktop_bpp = GetDeviceCaps(desktop_dc, M_GDI_BITSPIXEL);
        s32 matching_bpp_count = 0;

        ReleaseDC(NULL, desktop_dc);
        for (i = 0; i < g_setup_dlg.mode_count; i++) {
            MidgardSetupDisplayMode *mode = &g_setup_dlg.modes[i];
            const char *bpp_name = "";
            u32 bpp_mask = 0U;

            mode->enabled = 0;
            if (mode->bpp == 16) {
                bpp_mask = M_D3D_BPP_16;
                bpp_name = "HighColor";
            } else if (mode->bpp == 24) {
                bpp_mask = M_D3D_BPP_24;
                bpp_name = "TrueColor";
            } else if (mode->bpp == 32) {
                bpp_mask = M_D3D_BPP_32;
                bpp_name = "TrueColor(32bit)";
            }

            wsprintfA(mode->label, "%dx%d %s", mode->width, mode->height, bpp_name);
            if ((g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev].d3d_desc.device_render_bit_depth & bpp_mask) != 0U) {
                if (mode->bpp == desktop_bpp) {
                    matching_bpp_count++;
                    mode->enabled = 1;
                } else if (g_setup_dlg.window_mode == 0) {
                    mode->enabled = 1;
                }
            }
        }

        g_setup_dlg.selected_mode = -1;
        for (j = 0; j < g_setup_dlg.mode_count; j++) {
            const MidgardSetupDisplayMode *mode = &g_setup_dlg.modes[j];
            if (mode->enabled == 0) {
                continue;
            }
            if (mode->width == g_setup_dlg.width &&
                mode->height == g_setup_dlg.height &&
                mode->bpp == g_setup_dlg.bpp) {
                g_setup_dlg.selected_mode = j;
                break;
            }
            if (g_setup_dlg.selected_mode == -1 ||
                (mode->width == g_setup_dlg.width && mode->height == g_setup_dlg.height)) {
                g_setup_dlg.selected_mode = j;
            }
        }

        g_setup_dlg.width = g_setup_dlg.modes[g_setup_dlg.selected_mode].width;
        g_setup_dlg.height = g_setup_dlg.modes[g_setup_dlg.selected_mode].height;
        g_setup_dlg.bpp = g_setup_dlg.modes[g_setup_dlg.selected_mode].bpp;
        if (matching_bpp_count != 0) {
            return;
        }
        g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev].dd_flags &= ~M_DDSCAPS_CANWINDOWED;
        if (g_setup_dlg.window_mode == 0) {
            return;
        }
        g_setup_dlg.window_mode = 0;
    }
}

u32 Setup_EnumDisplayModeCallback(M_DDSURFACEDESC *desc)
{
    s32 idx;

    if ((desc->height == 640U && desc->width == 480U) || desc->pixel_format[3] < 9U) {
        idx = g_setup_dlg.mode_count;
        g_setup_dlg.modes[idx].width = (s32)desc->height;
        g_setup_dlg.modes[idx].height = (s32)desc->width;
        g_setup_dlg.modes[idx].bpp = (s32)desc->pixel_format[3];
        g_setup_dlg.mode_count++;
        if (g_setup_dlg.mode_count == 80) {
            return 0;
        }
    }
    return 1;
}

u32 Setup_MatchDisplayDeviceCallback(
    M_GUID *guid, const char *driver_desc, const char *driver_name, M_IDirectDraw **out_dd)
{
    M_IDirectDraw *dd = NULL;
    M_IDirectDraw4 *dd4 = NULL;
    M_DDDEVICEIDENTIFIER ident;

    (void)driver_desc;
    (void)driver_name;
    if (DirectDrawCreate(guid, &dd, NULL) != 0) {
        return 1;
    }
    dd->lpVtbl->QueryInterface(dd, &M_IID_IDirectDraw4, (void **)&dd4);
    dd4->lpVtbl->GetDeviceIdentifier(dd4, &ident, 0);
    if (dd4 != NULL) {
        dd4->lpVtbl->Release(dd4);
    }
    if (strcmp(
            ident.description,
            g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev].driver_name) == 0) {
        *out_dd = dd;
        return 0;
    }
    dd->lpVtbl->Release(dd);
    return 1;
}

s32 Setup_GraphicsTabProc(M_HWND hwnd, s32 msg, u32 wparam)
{
    s32 i;
    u32 ctrl_id;
    M_WPARAM sel;

    if (msg == (s32)M_WM_INITDIALOG) {
        for (i = 0; i < g_setup_dlg.display_dev_count; i++) {
            sel = (M_WPARAM)SendDlgItemMessageA(
                hwnd, SETUP_IDC_BGM_SLIDER, M_CB_ADDSTRING, 0,
                (M_LPARAM)g_setup_dlg.display_devs[i].driver_name);
            SendDlgItemMessageA(hwnd, SETUP_IDC_BGM_SLIDER, M_CB_SETITEMDATA, sel, i);
        }
        SendDlgItemMessageA(
            hwnd, SETUP_IDC_BGM_SLIDER, M_CB_SETCURSEL, (M_WPARAM)g_setup_dlg.selected_display_dev, 0);
        Setup_RefreshGraphicsControls(hwnd);
        return 1;
    }
    if (msg != (s32)M_WM_COMMAND) {
        return 0;
    }

    ctrl_id = wparam & 0xFFFFU;
    switch (ctrl_id) {
    case SETUP_IDC_MODE_COMBO:
        if ((wparam >> 16) == 1U) {
            sel = (M_WPARAM)SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_CB_GETCURSEL, 0, 0);
            g_setup_dlg.selected_mode = (s32)SendDlgItemMessageA(
                hwnd, (s32)ctrl_id, M_CB_GETITEMDATA, sel, 0);
            g_setup_dlg.width = g_setup_dlg.modes[g_setup_dlg.selected_mode].width;
            g_setup_dlg.height = g_setup_dlg.modes[g_setup_dlg.selected_mode].height;
            g_setup_dlg.bpp = g_setup_dlg.modes[g_setup_dlg.selected_mode].bpp;
        }
        break;
    case SETUP_IDC_ALPHA_CHK:
        if ((wparam >> 16) == 0U) {
            g_setup_dlg.no_alpha = (SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_BM_GETCHECK, 0, 0) == 0) ? 1 : 0;
        }
        break;
    case SETUP_IDC_WINDOW_RADIO:
    case SETUP_IDC_FULLSCR_RADIO:
        g_setup_dlg.window_mode = (ctrl_id == (u32)SETUP_IDC_WINDOW_RADIO) ? 1 : 0;
        Setup_PopulateDisplayModes();
        Setup_RefreshGraphicsControls(hwnd);
        break;
    case SETUP_IDC_BGM_SLIDER:
        if ((wparam >> 16) == 1U) {
            sel = (M_WPARAM)SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_CB_GETCURSEL, 0, 0);
            g_setup_dlg.selected_display_dev = (s32)SendDlgItemMessageA(
                hwnd, (s32)ctrl_id, M_CB_GETITEMDATA, sel, 0);
            Setup_PopulateDisplayModes();
            Setup_RefreshGraphicsControls(hwnd);
        }
        break;
    case SETUP_IDC_DITHER_CHK:
        if ((wparam >> 16) == 0U) {
            g_setup_dlg.no_dither = (SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_BM_GETCHECK, 0, 0) == 0) ? 1 : 0;
        }
        break;
    case SETUP_IDC_FILTER_CHK:
        if ((wparam >> 16) == 0U) {
            g_setup_dlg.no_filter = (SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_BM_GETCHECK, 0, 0) == 0) ? 1 : 0;
        }
        break;
    case SETUP_IDC_FOG_CHK:
        if ((wparam >> 16) == 0U) {
            g_setup_dlg.no_fog = (SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_BM_GETCHECK, 0, 0) == 0) ? 1 : 0;
        }
        break;
    case SETUP_IDC_PRESET_BTN:
        if (DialogBoxParamA(
                g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_PRESET_DLG),
                hwnd, Setup_WaitDialogProc, 0) != 0) {
            Setup_RefreshGraphicsControls(hwnd);
        }
        break;
    default:
        break;
    }
    return 1;
}

void Setup_RefreshGraphicsControls(M_HWND hwnd)
{
    const MidgardSetupDisplayDevice *dev = &g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev];
    s32 i;
    M_WPARAM sel_item = 0;

    if ((dev->dd_flags & M_DDSCAPS_CANWINDOWED) == 0U) {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_WINDOW_RADIO), 0);
        g_setup_dlg.window_mode = 0;
    } else {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_WINDOW_RADIO), 1);
    }

    CheckRadioButton(
        hwnd, SETUP_IDC_WINDOW_RADIO, SETUP_IDC_FULLSCR_RADIO,
        SETUP_IDC_FULLSCR_RADIO - (g_setup_dlg.window_mode != 0 ? 1 : 0));

    SendDlgItemMessageA(hwnd, SETUP_IDC_MODE_COMBO, M_CB_RESETCONTENT, 0, 0);
    for (i = 0; i < g_setup_dlg.mode_count; i++) {
        if (g_setup_dlg.modes[i].enabled != 0) {
            M_WPARAM idx = (M_WPARAM)SendDlgItemMessageA(
                hwnd, SETUP_IDC_MODE_COMBO, M_CB_ADDSTRING, 0,
                (M_LPARAM)g_setup_dlg.modes[i].label);
            SendDlgItemMessageA(hwnd, SETUP_IDC_MODE_COMBO, M_CB_SETITEMDATA, idx, i);
            if (g_setup_dlg.selected_mode == i) {
                sel_item = idx;
            }
        }
    }
    SendDlgItemMessageA(hwnd, SETUP_IDC_MODE_COMBO, M_CB_SETCURSEL, sel_item, 0);

    if ((dev->d3d_desc.tri_caps.raster_caps & M_D3DPT_DITHER) == 0U) {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_DITHER_CHK), 0);
        g_setup_dlg.no_dither = 1;
    } else {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_DITHER_CHK), 1);
    }
    if ((dev->d3d_desc.tri_caps.texture_filter_caps & M_D3DPT_BILINEAR) == 0U) {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_FILTER_CHK), 0);
        g_setup_dlg.no_filter = 1;
    } else {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_FILTER_CHK), 1);
    }
    if ((dev->d3d_desc.tri_caps.shade_caps & M_D3DDP_FOGTABLE) == 0U) {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_FOG_CHK), 0);
        g_setup_dlg.no_fog = 1;
    } else {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_FOG_CHK), 1);
    }
    if ((dev->d3d_desc.tri_caps.shade_caps & M_D3DDP_ALPHASTENCIL) == 0U) {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_ALPHA_CHK), 0);
        g_setup_dlg.no_alpha = 1;
    } else {
        EnableWindow(GetDlgItem(hwnd, SETUP_IDC_ALPHA_CHK), 1);
    }

    SendDlgItemMessageA(hwnd, SETUP_IDC_DITHER_CHK, M_BM_SETCHECK, (M_WPARAM)(g_setup_dlg.no_dither == 0), 0);
    SendDlgItemMessageA(hwnd, SETUP_IDC_FILTER_CHK, M_BM_SETCHECK, (M_WPARAM)(g_setup_dlg.no_filter == 0), 0);
    SendDlgItemMessageA(hwnd, SETUP_IDC_FOG_CHK, M_BM_SETCHECK, (M_WPARAM)(g_setup_dlg.no_fog == 0), 0);
    SendDlgItemMessageA(hwnd, SETUP_IDC_ALPHA_CHK, M_BM_SETCHECK, (M_WPARAM)(g_setup_dlg.no_alpha == 0), 0);
}

s32 Setup_AudioTabProc(M_HWND hwnd, u32 msg, u32 wparam, M_HWND lparam_ctrl)
{
    M_IDirectSound *ds = NULL;
    M_HBITMAP bmp;
    s32 i;

    if (msg < (u32)M_WM_SYSCOMMAND) {
        if (msg == M_WM_COMMAND) {
            u32 ctrl_id = wparam & 0xFFFFU;
            switch (ctrl_id) {
            case SETUP_IDC_DS_COMBO:
                if ((wparam >> 16) == 1U) {
                    M_WPARAM cur;
                    if (SendDlgItemMessageA(hwnd, SETUP_IDC_TEST_AUDIO, M_BM_GETCHECK, 0, 0) != 0) {
                        SendDlgItemMessageA(hwnd, SETUP_IDC_TEST_AUDIO, M_BM_SETCHECK, 0, 0);
                        SendMessageA(hwnd, M_WM_COMMAND, (M_WPARAM)SETUP_IDC_TEST_AUDIO, 0);
                    }
                    cur = (M_WPARAM)SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_CB_GETCURSEL, 0, 0);
                    g_setup_dlg.selected_sound_dev = (s32)SendDlgItemMessageA(
                        hwnd, (s32)ctrl_id, M_CB_GETITEMDATA, cur, 0);
                }
                break;
            case SETUP_IDC_SPEAKER_COMBO:
                if ((wparam >> 16) == 1U) {
                    g_setup_dlg.speaker_type = (s32)SendDlgItemMessageA(
                        hwnd, SETUP_IDC_SPEAKER_COMBO, M_CB_GETCURSEL, 0, 0);
                    if (g_dsound_state.dsound != NULL) {
                        g_dsound_state.dsound->lpVtbl->SetSpeakerConfig(
                            g_dsound_state.dsound, (u32)g_speaker_ids[g_setup_dlg.speaker_type]);
                    }
                }
                break;
            case SETUP_IDC_LISTENER_CAM:
            case SETUP_IDC_LISTENER_PLR:
                if ((wparam >> 16) == 0U) {
                    g_setup_dlg.listener_pos = (ctrl_id == (u32)SETUP_IDC_LISTENER_PLR) ? 1 : 0;
                    if (g_setup_dlg.test_listener != NULL) {
                        g_setup_dlg.test_listener->lpVtbl->SetPosition(
                            g_setup_dlg.test_listener, 0.0f, 0.0f,
                            (g_setup_dlg.listener_pos == 0) ? 0.4f : 0.0f, 0U);
                        g_setup_dlg.test_listener->lpVtbl->SetOrientation(
                            g_setup_dlg.test_listener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0U);
                    }
                }
                break;
            case SETUP_IDC_MUSIC_CD:
            case SETUP_IDC_MUSIC_PCM:
                if ((wparam >> 16) == 0U) {
                    g_setup_dlg.music_device = (ctrl_id == (u32)SETUP_IDC_MUSIC_PCM) ? 1 : 0;
                }
                break;
            case SETUP_IDC_TEST_AUDIO:
                if (SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_BM_GETCHECK, 0, 0) == 0) {
                    Audio_StopBgm();
                    KillTimer(hwnd, 0U);
                } else {
                    if (g_dsound_state.dsound == NULL) {
                        DirectSoundEnumerateA((void *)Setup_MatchSoundDeviceCallback, &ds);
                        if (ds == NULL) {
                            return 1;
                        }
                        g_dsound_state.dsound = ds;
                        Audio_InitializeDirectSound(hwnd);
                        g_dsound_state.dsound->lpVtbl->SetSpeakerConfig(
                            g_dsound_state.dsound, (u32)g_speaker_ids[g_setup_dlg.speaker_type]);
                        Audio_CreateBgmWindow(g_app_state.main_hwnd, (g_setup_dlg.music_device == 0) ? 1 : 0);
                        g_setup_dlg.test_listener = Audio_Query3DListener();
                        g_setup_dlg.test_listener->lpVtbl->SetRolloffFactor(
                            g_setup_dlg.test_listener, 10.0f, 0U);
                        g_setup_dlg.test_listener->lpVtbl->SetPosition(
                            g_setup_dlg.test_listener, 0.0f, 0.0f,
                            (g_setup_dlg.listener_pos == 0) ? 0.4f : 0.0f, 0U);
                        g_setup_dlg.test_listener->lpVtbl->SetOrientation(
                            g_setup_dlg.test_listener, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0U);
                    }
                    Audio_SetBgmVolume((M_WPARAM)g_setup_dlg.music_volume);
                    Audio_PlayBgmTrackDefault(g_demo_bgm_tracks[Util_NextRandomRange(2)], 1U);
                    SetTimer(hwnd, 0U, 100U, NULL);
                    g_setup_dlg.demo_tick = 0;
                }
                break;
            case SETUP_IDC_EAX_BTN:
                g_setup_dlg.eax_flag = (g_dsound_state.supports_3d != 0 &&
                                        IsDlgButtonChecked(hwnd, (s32)ctrl_id) != 0U) ? 1 : 0;
                SendDlgItemMessageA(hwnd, SETUP_IDC_EAX_BTN, M_BM_SETCHECK, (M_WPARAM)g_setup_dlg.eax_flag, 0);
                bmp = LoadBitmapA(
                    g_app_state.hinst,
                    M_MAKEINTRESOURCEA(SETUP_IDB_EAX_BASE - (u32)(g_setup_dlg.eax_flag != 0)));
                SendDlgItemMessageA(hwnd, SETUP_IDC_EAX_BTN, M_BM_SETIMAGE, 0, (M_LPARAM)bmp);
                break;
            default:
                break;
            }
            return 1;
        }
        if (msg == M_WM_DESTROY) {
            if (g_dsound_state.dsound == NULL) {
                return 0;
            }
            if (g_setup_dlg.test_listener != NULL &&
                g_setup_dlg.test_listener->lpVtbl->Release(g_setup_dlg.test_listener) == 0) {
                g_setup_dlg.test_listener = NULL;
            }
            if (SendDlgItemMessageA(hwnd, SETUP_IDC_TEST_AUDIO, M_BM_GETCHECK, 0, 0) == 0) {
                Audio_StopBgm();
                KillTimer(hwnd, 0U);
            }
            Audio_DestroyBgmWindow();
            Audio_ShutdownDirectSound();
            return 0;
        }
        if (msg != M_WM_INITDIALOG) {
            return 0;
        }
        if (g_setup_dlg.sound_dev_count < 1) {
            EnableWindow(GetDlgItem(hwnd, SETUP_IDC_DS_COMBO), 0);
            EnableWindow(GetDlgItem(hwnd, SETUP_IDC_MUSIC_CD), 0);
            EnableWindow(GetDlgItem(hwnd, SETUP_IDC_TEST_AUDIO), 0);
            g_setup_dlg.music_device = 1;
        } else {
            for (i = 0; i < g_setup_dlg.sound_dev_count; i++) {
                M_WPARAM idx = (M_WPARAM)SendDlgItemMessageA(
                    hwnd, SETUP_IDC_DS_COMBO, M_CB_ADDSTRING, 0,
                    (M_LPARAM)g_setup_dlg.sound_devs[i].name);
                SendDlgItemMessageA(hwnd, SETUP_IDC_DS_COMBO, M_CB_SETITEMDATA, idx, i);
            }
            SendDlgItemMessageA(
                hwnd, SETUP_IDC_DS_COMBO, M_CB_SETCURSEL, (M_WPARAM)g_setup_dlg.selected_sound_dev, 0);
        }

        CheckRadioButton(
            hwnd, SETUP_IDC_LISTENER_CAM, SETUP_IDC_LISTENER_PLR,
            SETUP_IDC_LISTENER_CAM + (g_setup_dlg.listener_pos != 0 ? 1 : 0));
        CheckRadioButton(
            hwnd, SETUP_IDC_MUSIC_CD, SETUP_IDC_MUSIC_PCM,
            SETUP_IDC_MUSIC_CD + (g_setup_dlg.music_device != 0 ? 1 : 0));
        SendDlgItemMessageA(hwnd, SETUP_IDC_SFX_SLIDER, M_TBM_SETRANGE, 0, 0x00640000);
        SendDlgItemMessageA(hwnd, SETUP_IDC_SFX_SLIDER, M_TBM_SETPOS, 1, g_setup_dlg.sound_volume);
        SendDlgItemMessageA(hwnd, SETUP_IDC_BGM_SLIDER, M_TBM_SETRANGE, 0, 0x00640000);
        SendDlgItemMessageA(hwnd, SETUP_IDC_BGM_SLIDER, M_TBM_SETPOS, 1, g_setup_dlg.music_volume);

        for (i = 0; i < 5; i++) {
            SendDlgItemMessageA(
                hwnd, SETUP_IDC_SPEAKER_COMBO, M_CB_ADDSTRING, 0, (M_LPARAM)g_speaker_names[i]);
        }
        SendDlgItemMessageA(
            hwnd, SETUP_IDC_SPEAKER_COMBO, M_CB_SETCURSEL, (M_WPARAM)g_setup_dlg.speaker_type, 0);
        Audio_InitializeDirectSound(hwnd);
        if (g_dsound_state.supports_3d == 0) {
            g_setup_dlg.eax_flag = 0;
        }
        SendDlgItemMessageA(hwnd, SETUP_IDC_EAX_BTN, M_BM_SETCHECK, (M_WPARAM)(g_setup_dlg.eax_flag != 0), 0);
        bmp = LoadBitmapA(
            g_app_state.hinst,
            M_MAKEINTRESOURCEA(SETUP_IDB_EAX_BASE - (u32)(g_setup_dlg.eax_flag != 0)));
        SendDlgItemMessageA(hwnd, SETUP_IDC_EAX_BTN, M_BM_SETIMAGE, 0, (M_LPARAM)bmp);
        Audio_ShutdownDirectSound();
        return 1;
    }

    if (msg == M_WM_TIMER) {
        s32 tick = g_setup_dlg.demo_tick % 100;
        s32 step = tick / 10;
        s32 sub = tick % 10;

        switch (step) {
        case 0:
        case 1:
        case 2:
        case 3:
            if (sub == 0) {
                Setup_PlayDemoSound3D(
                    "SkeStep", step, 0, 0.6f - (f32)step / 6.0f, 0.0f, 0.0f, 0, 0.0f);
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        case 4:
            Setup_PlayDemoSound3D(
                (sub == 0) ? "swing01" : NULL, step, 0,
                0.5f - (f32)sub / 4.0f, 0.0f, 0.1f, 1, 5.0f);
            if (sub == 0) {
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        case 5:
            if (sub == 0) {
                Setup_PlayDemoSound3D("guard01", step, 0, 0.1f, 0.0f, 0.0f, 0, 0.0f);
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        case 6:
            if (sub == 0) {
                Setup_PlayDemoSound3D("growl01", step, 0, -0.1f, 0.0f, -0.1f, 0, 0.0f);
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        case 8:
            Setup_PlayDemoSound3D(
                (sub == 0) ? "burn00" : NULL, step, (sub == 0),
                (f32)sub / 4.0f - 1.0f, 0.0f, (f32)sub / 4.0f - 1.0f, 1, 5.0f);
            if (sub == 0) {
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        case 9:
            if (sub == 0) {
                Setup_PlayDemoSound3D("hit01", step, 0, 0.0f, 0.0f, 0.1f, 0, 0.0f);
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
                Setup_PlayDemoSound3D("vf021", step, 0, 0.0f, 0.0f, 0.1f, 0, 0.0f);
                Audio_PlaySoundBuffer(g_setup_dlg.test_sfx_buf, 0);
            }
            break;
        default:
            break;
        }
        g_setup_dlg.demo_tick = tick + 1;
        return 1;
    }

    if (msg != M_WM_HSCROLL) {
        return 0;
    }
    if ((wparam & 0xFFFFU) <= 7U) {
        s32 slider_id = GetDlgCtrlID(lparam_ctrl);
        if (slider_id == SETUP_IDC_SFX_SLIDER) {
            g_setup_dlg.sound_volume = (s32)SendDlgItemMessageA(
                hwnd, SETUP_IDC_SFX_SLIDER, M_TBM_GETPOS, 0, 0);
        } else if (slider_id == SETUP_IDC_BGM_SLIDER) {
            g_setup_dlg.music_volume = (s32)SendDlgItemMessageA(
                hwnd, SETUP_IDC_BGM_SLIDER, M_TBM_GETPOS, 0, 0);
            Audio_SetBgmVolume((M_WPARAM)g_setup_dlg.music_volume);
        }
    }
    return 1;
}

u32 Setup_MatchSoundDeviceCallback(
    M_GUID *guid, const char *dev_name, const char *unused, M_IDirectSound **out_ds)
{
    M_IDirectSound *ds = NULL;
    s32 i;

    (void)unused;
    for (i = 0; i < g_setup_dlg.sound_dev_count; i++) {
        if (strcmp(dev_name, g_setup_dlg.sound_devs[g_setup_dlg.selected_sound_dev].name) == 0) {
            if (DirectSoundCreate(guid, &ds, NULL) == 0) {
                *out_ds = ds;
                return 0;
            }
            return 1;
        }
    }
    return 1;
}

void Setup_ApplyTestBufferEax(M_IDirectSoundBuffer *buf, s32 eax_flag)
{
    M_IKsPropertySet *prop_set = NULL;
    s32 env_id = (eax_flag != 0) ? 13 : 19;

    if (buf->lpVtbl->QueryInterface(buf, &M_IID_IKsPropertySet, (void **)&prop_set) >= 0) {
        prop_set->lpVtbl->Set(
            prop_set, &M_GUID_DS3D_PROPSET_A, SETUP_EAX_PROP_ID,
            NULL, 0, &env_id, (u32)sizeof(env_id));
        if (prop_set != NULL) {
            prop_set->lpVtbl->Release(prop_set);
        }
    }
}

s32 Setup_OpenPropertySheet(M_HWND hwnd, s32 msg, u32 wparam)
{
    s32 i;
    M_HICON icon;
    u32 ctrl_id;

    if (msg == (s32)M_WM_INITDIALOG) {
        icon = LoadIconA(g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDI_JOY_ICON));
        for (i = 0; i < 6; i++) {
            SendDlgItemMessageA(
                hwnd, g_joy_button_cfgs[i].icon_ctrl_id, M_BM_SETIMAGE, M_IMAGE_ICON, (M_LPARAM)icon);
        }
        if (g_setup_dlg.joy_count < 1) {
            EnableWindow(GetDlgItem(hwnd, SETUP_IDC_JOY_COMBO), 0);
            for (i = 0; i < 6; i++) {
                EnableWindow(GetDlgItem(hwnd, g_joy_button_cfgs[i].combo_ctrl_id), 0);
                EnableWindow(GetDlgItem(hwnd, g_joy_button_cfgs[i].icon_ctrl_id), 0);
            }
            EnableWindow(GetDlgItem(hwnd, 0x411), 0);
        } else {
            for (i = 0; i < g_setup_dlg.joy_count; i++) {
                M_WPARAM idx = (M_WPARAM)SendDlgItemMessageA(
                    hwnd, SETUP_IDC_JOY_COMBO, M_CB_ADDSTRING, 0,
                    (M_LPARAM)g_setup_dlg.joys[i].product_name);
                SendDlgItemMessageA(hwnd, SETUP_IDC_JOY_COMBO, M_CB_SETITEMDATA, idx, i);
            }
            SendDlgItemMessageA(
                hwnd, SETUP_IDC_JOY_COMBO, M_CB_SETCURSEL, (M_WPARAM)g_setup_dlg.selected_joy, 0);
            Setup_PopulateJoyButtons(hwnd);
        }
        return 1;
    }

    if (msg != (s32)M_WM_COMMAND) {
        return 0;
    }

    ctrl_id = wparam & 0xFFFFU;
    if (ctrl_id == (u32)SETUP_IDC_JOY_COMBO) {
        if ((wparam >> 16) == 1U) {
            M_WPARAM cur = (M_WPARAM)SendDlgItemMessageA(hwnd, (s32)ctrl_id, M_CB_GETCURSEL, 0, 0);
            g_setup_dlg.selected_joy = (s32)SendDlgItemMessageA(
                hwnd, (s32)ctrl_id, M_CB_GETITEMDATA, cur, 0);
            Setup_PopulateJoyButtons(hwnd);
        }
        return 0;
    }

    for (i = 0; i < 6; i++) {
        if ((u32)g_joy_button_cfgs[i].combo_ctrl_id == ctrl_id) {
            g_joy_button_cfgs[i].button_num = (s32)SendDlgItemMessageA(
                hwnd, (s32)ctrl_id, M_CB_GETCURSEL, 0, 0);
            return 0;
        }
        if ((u32)g_joy_button_cfgs[i].icon_ctrl_id == ctrl_id) {
            if (DialogBoxParamA(
                    g_app_state.hinst, M_MAKEINTRESOURCEA(SETUP_IDD_JOY_CAPTURE),
                    hwnd, Setup_CaptureJoyButtonProc, i) != 0) {
                SendDlgItemMessageA(
                    hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_SETCURSEL,
                    (M_WPARAM)g_joy_button_cfgs[i].button_num, 0);
            }
            return 0;
        }
    }
    return 0;
}

s32 Setup_CaptureJoyButtonProc(M_HWND hwnd, u32 msg, s16 wparam, s32 btn_slot)
{
    M_DIJOYSTATE *joy_state = NULL;
    s32 btn_count;
    s32 i;

    if (msg < M_WM_TIMER) {
        if (msg == M_WM_COMMAND) {
            if (wparam != SETUP_IDCANCEL) {
                return 0;
            }
            EndDialog(hwnd, 0);
            return 1;
        }
        if (msg == M_WM_DESTROY) {
            Input_ShutdownDirectInput();
            return 1;
        }
        if (msg != M_WM_INITDIALOG) {
            return 0;
        }
        Input_InitializeDirectInput(hwnd, NULL);
        g_setup_dlg.assign_btn_slot = btn_slot;
        SetTimer(hwnd, 0U, 1U, NULL);
        return 1;
    }

    if (msg != M_WM_TIMER) {
        return 0;
    }
    Input_PollAllJoysticks();
    Input_GetJoystickStatePtr(g_setup_dlg.selected_joy, &joy_state);
    btn_count = (s32)g_setup_dlg.joys[g_setup_dlg.selected_joy].caps_raw[4];
    for (i = 0; i < btn_count; i++) {
        if (joy_state->buttons[i] != 0) {
            g_joy_button_cfgs[g_setup_dlg.assign_btn_slot].button_num = i + 1;
            KillTimer(hwnd, 0U);
            EndDialog(hwnd, 1);
        }
    }
    return 1;
}

void Setup_PopulateJoyButtons(M_HWND hwnd)
{
    M_HINSTANCE inst;
    M_IDirectInput *di = NULL;
    M_IDirectInputDevice *dev = NULL;
    M_IDirectInputDevice *dev2 = NULL;
    u32 i;
    M_WPARAM sel;

    for (i = 0; i < 6U; i++) {
        SendDlgItemMessageA(hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_RESETCONTENT, 0, 0);
        SendDlgItemMessageA(hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_ADDSTRING, 0, (M_LPARAM)"No Use");
        SendDlgItemMessageA(hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_SETCURSEL, 0, 0);
    }

    inst = (M_HINSTANCE)(intptr_t)GetWindowLongA(hwnd, M_GWL_HINSTANCE);
    DirectInputCreateA(inst, SETUP_DINPUT_VERSION, &di, NULL);
    if (di == NULL) {
        return;
    }
    if (di->lpVtbl->CreateDevice(di, &g_setup_dlg.joys[g_setup_dlg.selected_joy].guid_instance, &dev, NULL) >= 0 &&
        dev->lpVtbl->QueryInterface(dev, &M_IID_IDirectInputDevice2A, (void **)&dev2) >= 0) {
        dev2->lpVtbl->EnumObjects(dev2, (void *)Setup_EnumJoyButtonCallback, hwnd, M_DIDFT_BUTTON);
        dev2->lpVtbl->Release(dev2);
    }
    if (dev != NULL) {
        dev->lpVtbl->Release(dev);
    }
    di->lpVtbl->Release(di);

    for (i = 0; i < 6U; i++) {
        u32 max_btns = g_setup_dlg.joys[g_setup_dlg.selected_joy].caps_raw[4];
        sel = ((u32)g_joy_button_cfgs[i].button_num > max_btns)
              ? 0U : (M_WPARAM)g_joy_button_cfgs[i].button_num;
        SendDlgItemMessageA(hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_SETCURSEL, sel, 0);
    }
}

u32 Setup_EnumJoyButtonCallback(const M_DIDEVICEOBJECTINSTANCEA *obj, M_HWND hwnd)
{
    u32 i;

    for (i = 0; i < 6U; i++) {
        SendDlgItemMessageA(
            hwnd, g_joy_button_cfgs[i].combo_ctrl_id, M_CB_ADDSTRING, 0, (M_LPARAM)obj->name);
    }
    return 1;
}

s32 Setup_SummaryTabProc(M_HWND hwnd, s32 msg)
{
    char text[256];
    const char *mode_str;
    const char *snd_str;
    const char *joy_str;

    if (msg != (s32)M_WM_INITDIALOG) {
        return 0;
    }

    SetDlgItemTextA(
        hwnd, SETUP_IDC_DRV_LABEL, g_setup_dlg.display_devs[g_setup_dlg.selected_display_dev].driver_name);
    mode_str = (g_setup_dlg.window_mode == 0) ? "Fullscreen" : "Window";
    wsprintfA(text, "%s %s", mode_str, g_setup_dlg.modes[g_setup_dlg.selected_mode].label);
    SetDlgItemTextA(hwnd, SETUP_IDC_RES_LABEL, text);

    text[0] = '\0';
    if (g_setup_dlg.no_dither == 0) {
        lstrcatA(text, "Dither, ");
    }
    if (g_setup_dlg.no_filter == 0) {
        lstrcatA(text, "Bilinear Filter, ");
    }
    if (g_setup_dlg.no_fog == 0) {
        lstrcatA(text, "Fog, ");
    }
    if (g_setup_dlg.no_alpha == 0) {
        lstrcatA(text, "Alpha Gauroud, ");
    }
    if (text[0] != '\0') {
        s32 len = lstrlenA(text);
        text[len - 2] = '\0';
    }
    SetDlgItemTextA(hwnd, SETUP_IDC_FEAT_LABEL, text);

    snd_str = (g_setup_dlg.sound_dev_count < 1)
              ? "Nothing" : g_setup_dlg.sound_devs[g_setup_dlg.selected_sound_dev].name;
    SetDlgItemTextA(hwnd, SETUP_IDC_SND_LABEL, snd_str);
    SetDlgItemTextA(hwnd, SETUP_IDC_MUSIC_TXT, (g_setup_dlg.music_device == 0) ? "PCM" : "CD-DA");
    SetDlgItemTextA(hwnd, SETUP_IDC_LISTENER_TXT, (g_setup_dlg.listener_pos == 0) ? "Camera" : "Player");
    joy_str = (g_setup_dlg.joy_count < 1)
              ? "No Joystick" : g_setup_dlg.joys[g_setup_dlg.selected_joy].product_name;
    SetDlgItemTextA(hwnd, SETUP_IDC_JOY_TXT, joy_str);
    return 1;
}

u32 Setup_EnumDisplayDriverCallback(M_GUID *guid)
{
    M_IDirectDraw *dd = NULL;
    M_IDirect3D2 *d3d = NULL;
    M_IDirectDraw4 *dd4 = NULL;
    M_DDCAPS hw_caps;
    M_DDCAPS hel_caps;
    M_DDDEVICEIDENTIFIER ident;
    MidgardSetupDisplayDevice *entry = &g_setup_dlg.display_devs[g_setup_dlg.display_dev_count];

    if (DirectDrawCreate(guid, &dd, NULL) == 0) {
        memset(&hw_caps, 0, sizeof(hw_caps));
        hw_caps.size = (u32)sizeof(hw_caps);
        memset(&hel_caps, 0, sizeof(hel_caps));
        hel_caps.size = (u32)sizeof(hel_caps);
        dd->lpVtbl->GetCaps(dd, &hw_caps, &hel_caps);
        entry->dd_flags = ((hw_caps.caps & 1U) == 0U)
                          ? hel_caps.window_caps_word : hw_caps.window_caps_word;
        dd->lpVtbl->QueryInterface(dd, &M_IID_IDirect3D2, (void **)&d3d);
        dd->lpVtbl->QueryInterface(dd, &M_IID_IDirectDraw4, (void **)&dd4);
        d3d->lpVtbl->EnumDevices(d3d, (void *)Setup_EnumD3dDeviceCallback, entry);
        dd4->lpVtbl->GetDeviceIdentifier(dd4, &ident, 0);
        if (d3d != NULL) {
            d3d->lpVtbl->Release(d3d);
        }
        if (dd4 != NULL) {
            dd4->lpVtbl->Release(dd4);
        }
        dd->lpVtbl->Release(dd);
        entry->guid_ptr = guid;
        lstrcpynA(entry->driver_name, ident.description, 128);
        g_setup_dlg.display_dev_count++;
    }
    return 1;
}

u32 Setup_EnumD3dDeviceCallback(
    M_GUID *guid, const char *dev_name, const char *dev_desc,
    M_D3DDEVICEDESC *hw_desc, M_D3DDEVICEDESC *hel_desc, MidgardSetupDisplayDevice *out_dev)
{
    M_D3DDEVICEDESC *chosen;
    s32 is_hw;

    (void)guid;
    (void)dev_desc;
    if (hw_desc->color_model == M_D3D_DRIVER_HARDWARE3D && hw_desc->device_render_bit_depth != 0U) {
        chosen = hw_desc;
        is_hw = 1;
    } else if (hel_desc->color_model == M_D3D_DRIVER_HARDWARE3D && hel_desc->device_render_bit_depth != 0U) {
        chosen = hel_desc;
        is_hw = 0;
    } else {
        return 1;
    }

    if (out_dev->is_primary == 0 || is_hw != 0) {
        out_dev->d3d_desc = *chosen;
        out_dev->is_primary = is_hw;
        lstrcpynA(out_dev->device_name, dev_name, 128);
    }
    return 1;
}

u32 Setup_EnumSoundDriverCallback(M_GUID *guid, const char *dev_name)
{
    M_IDirectSound *ds = NULL;
    M_DSCAPS caps;
    MidgardSetupSoundDevice *entry = &g_setup_dlg.sound_devs[g_setup_dlg.sound_dev_count];

    if (DirectSoundCreate(guid, &ds, NULL) == 0) {
        caps.size = (u32)sizeof(caps);
        ds->lpVtbl->GetCaps(ds, &caps);
        ds->lpVtbl->Release(ds);
        entry->guid_ptr = guid;
        lstrcpynA(entry->name, dev_name, 128);
        g_setup_dlg.sound_dev_count++;
    }
    return 1;
}

u32 Setup_EnumJoystickDeviceCallback(const M_DIDEVICEINSTANCEA *inst, M_IDirectInput *dinput)
{
    M_IDirectInputDevice *dev = NULL;
    M_IDirectInputDevice *dev2 = NULL;
    M_DIDEVCAPS caps;
    MidgardSetupJoyInfo *entry = &g_setup_dlg.joys[g_setup_dlg.joy_count];

    memset(&caps, 0, sizeof(caps));
    caps.size = (u32)sizeof(caps);
    if (dinput->lpVtbl->CreateDevice(dinput, &inst->guid_instance, &dev, NULL) >= 0 &&
        dev->lpVtbl->QueryInterface(dev, &M_IID_IDirectInputDevice2A, (void **)&dev2) >= 0 &&
        dev2->lpVtbl->GetCapabilities(dev2, &caps) >= 0) {
        if (dev2 != NULL) {
            dev2->lpVtbl->Release(dev2);
        }
        if (dev != NULL) {
            dev->lpVtbl->Release(dev);
        }
        entry->guid_instance = inst->guid_instance;
        lstrcpynA(entry->product_name, inst->product_name, 80);
        memcpy(entry->caps_raw, &caps, sizeof(caps));
        g_setup_dlg.joy_count++;
    }
    return 1;
}
