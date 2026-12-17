/* Title screen menu events, character creation wizard, credits roll & opening/gameover cutscenes. */

#include <ctype.h>
#include <string.h>

#include "game_globals.h"
#include "ui/title_char_create.h"
#include "ui/hud_panels.h"
#include "ui/gdi_text.h"
#include "core/game_loop.h"
#include "core/story_events.h"
#include "app/win_main.h"
#include "vfs/pak_loader.h"
#include "audio/bgm_player.h"
#include "audio/dsound_sfx.h"
#include "render/d3drm_scene.h"
#include "render/ddraw_surface.h"
#include "combat/combat_core.h"
#include "player/player_anim.h"
#include "player/player_magic.h"
#include "dungeon/dungeon_loader.h"
#include "dungeon/dungeon_stage.h"
#include "actors/npc_dialogue.h"

#define TITLE_COLOR_HIGHLIGHT 0xC04080FFU

static const char *g_prof_menu_labels[5] = {
    "#Fighter", "#Magician", "#Priest", "#Thief", "#Monk"
};
static const char *g_gender_menu_labels[2] = {
    "#Male", "#Female"
};
static const char *g_yesno_labels[2] = {
    "#YES", "#NO"
};
static const char *g_no_yes_labels[2] = {
    "#No", "#Yes"
};
static const char *g_boss_dialog_lines[6] = {
    "It's been a long time since I've had a visitor...",
    "I see... You've bested me twice now...",
    "This is the lowest level of the underworld...",
    "Well done making it this far...",
    "Was not our benevolent god, but a demon...",
    "Thou have bested me. Please, I wish to..."
};

static s32 g_title_has_save_file = 0;
static s32 g_title_movie_finished = 0;
static s32 g_title_prof_result = 0;
static s32 g_title_gender_result = 0;
static s32 g_title_name_result = 0;
static s32 g_title_confirm_result = 0;
static s32 g_title_load_confirm_result = 0;
static s32 g_credits_saved_area = 0;
static s32 g_gameover_saved_area = 0;
static s32 g_gameover_saved_floor = 0;
static s32 g_opening_saved_area = 0;
static s32 g_opening_saved_floor = 0;
static M_IDirect3DRMFrame *g_title_logo_frame = NULL;
static M_IDirect3DRMFrame *g_credits_frame_a = NULL;
static M_IDirect3DRMFrame *g_credits_frame_b = NULL;
static M_IDirectDrawSurface *g_credits_logo_surf = NULL;
static MidgardStageActor *g_opening_stage_actor = NULL;
static char g_title_saved_backdrop[64];

/* ========================================================================= */
/* 1. Title Main Menu & Character Creation Wizard                            */
/* ========================================================================= */

s32 Title_MainMenuEvent(MidgardMenuWindow *menu, s32 event_code)
{
    char job_bmp[80];
    const char *save_path;
    M_HANDLE hfile;
    u32 fsize;

    if (event_code == 0) {
        g_title_movie_finished = 0;
        g_title_has_save_file = 0;
        save_path = Vfs_FormatAssetPath(11, "player.dat");
        hfile = CreateFileA(save_path, 0x80000000U, 1U, NULL, 4U, 0x80U, NULL);
        if (hfile != (M_HANDLE)(intptr_t)-1) {
            fsize = GetFileSize(hfile, NULL);
            if (fsize != 0U) {
                menu->selected_index = 1;
                g_title_has_save_file = 1;
            }
            CloseHandle(hfile);
        }
        if (g_title_logo_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&g_title_logo_frame);
            g_title_logo_frame = NULL;
        }
        Audio_FormatBgmTrackPath(1U, 0, 0);
        App_StartMovieOverlay("opening", Title_CreditsMovieTickCallback);
    }

    if (g_title_movie_finished == 0 && (event_code == 2 || event_code == 1)) {
        if (App_GetMovieProgress() < 495.0f) {
            App_SetMovieProgress(495.0f);
        }
        g_title_movie_finished = 1;
        Audio_PlayBgmTrackDefault(14U, 0);
        return 1;
    }
    if (event_code == 2) {
        return 1;
    }

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out != 0 || g_title_has_save_file == 0) {
            App_StopMovieOverlay();
        }
        if (g_title_logo_frame != NULL) {
            D3drm_DetachAndReleaseFrame(&g_title_logo_frame);
            g_title_logo_frame = NULL;
        }
        switch (*menu->result_out) {
        case 0:
            if (g_title_has_save_file == 0) {
                Audio_PlayBgmTrackDefault(2U, 0);
                CharCreate_OpenProfessionMenu(&g_app_state.title_menu_active);
            } else {
                Title_OpenLoadConfirmMenu(&g_app_state.title_menu_active);
            }
            break;
        case 1:
            if (g_title_has_save_file == 0) {
                Audio_PlayBgmTrackDefault(2U, 0);
                CharCreate_OpenProfessionMenu(&g_app_state.title_menu_active);
            } else {
                Dungeon_SetupFloorLighting(0);
                Dungeon_ResetStageProgress();
                Player_LoadProfileDat();
                wsprintfA(
                    job_bmp,
                    "job%02d%c",
                    g_player_stats.profession,
                    (g_player_stats.gender == 0) ? 'a' : 'b');
                Ui_DrawShadowedGdiText(0U, job_bmp, 0, "Now Loading...");
                Player_FormatSaveStatusError(2);
                Dungeon_LoadStage(0);
            }
            break;
        case -1:
        case 2:
            SendMessageA(g_app_state.main_hwnd, M_WM_DESTROY, 0U, 0);
            break;
        }
        return 0;
    }
    return 0;
}

void CharCreate_OpenProfessionMenu(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = (g_render_ctx.screen_width * 2) / 3;
    cfg.y = g_render_ctx.screen_height / 2;
    cfg.width = g_render_ctx.screen_width / 4;
    cfg.row_height = g_render_ctx.screen_height / 15;
    cfg.item_count = 5;
    cfg.visible_rows = 5;
    cfg.highlight_color = TITLE_COLOR_HIGHLIGHT;
    cfg.labels = g_prof_menu_labels;
    cfg.event_cb = CharCreate_DrawProfessionMenu;
    GameMenu_Push(&cfg, active_flag_out, &g_title_prof_result);
}

s32 CharCreate_DrawProfessionMenu(MidgardMenuWindow *menu, s32 event_code)
{
    char res_name[16];
    const char *full_path;
    const char *prompt;
    M_HBITMAP bmp;
    M_HFONT font;
    M_HDC surf_dc = NULL;
    s32 text_x = (g_render_ctx.screen_width * 11) / 24;
    s32 text_y = (g_render_ctx.screen_height * 7) / 8;

    if (event_code == 0 || event_code == 2) {
        wsprintfA(res_name, "job%02d_%d", menu->selected_index, g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(1, res_name, NULL);
        bmp = Gfx_LoadBitmapResOrFile(full_path, NULL);
        if (bmp == NULL) {
            return 0;
        }
        Gfx_CopyBitmapToSurface(g_title_backdrop_surface, bmp, NULL, NULL);
        DeleteObject(bmp);

        font = Gdi_CreateFontSized(&g_logfont_mincho, g_render_ctx.screen_height / 12);
        g_title_backdrop_surface->lpVtbl->GetDC(g_title_backdrop_surface, &surf_dc);
        SetBkMode(surf_dc, 1);
        SelectObject(surf_dc, font);
        prompt = "Choose a profession.";
        SetTextColor(surf_dc, 0x00FFFFFFU);
        ExtTextOutA(surf_dc, text_x + 1, text_y + 1, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        SetTextColor(surf_dc, 0U);
        ExtTextOutA(surf_dc, text_x, text_y, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        g_title_backdrop_surface->lpVtbl->ReleaseDC(g_title_backdrop_surface, surf_dc);
        DeleteObject(font);
    }

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out == -1) {
            GameMenu_OpenTitleMenu(&g_app_state.title_menu_active);
        } else {
            g_app_state.char_create_prof = *menu->result_out;
            CharCreate_OpenGenderMenu(&g_app_state.title_menu_active);
        }
    }
    return 0;
}

void CharCreate_OpenGenderMenu(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = (g_render_ctx.screen_width * 2) / 3;
    cfg.y = (g_render_ctx.screen_height * 2) / 3;
    cfg.width = g_render_ctx.screen_width / 4;
    cfg.row_height = g_render_ctx.screen_height / 15;
    cfg.item_count = 2;
    cfg.visible_rows = 2;
    cfg.highlight_color = TITLE_COLOR_HIGHLIGHT;
    cfg.labels = g_gender_menu_labels;
    cfg.event_cb = CharCreate_DrawGenderMenu;
    GameMenu_Push(&cfg, active_flag_out, &g_title_gender_result);
}

s32 CharCreate_DrawGenderMenu(MidgardMenuWindow *menu, s32 event_code)
{
    char res_name[16];
    const char *full_path;
    const char *prompt;
    M_HBITMAP bmp;
    M_HFONT font;
    M_HDC surf_dc = NULL;
    s32 text_x = (g_render_ctx.screen_width * 11) / 24;
    s32 text_y = (g_render_ctx.screen_height * 7) / 8;

    if (event_code == 0 || event_code == 2) {
        wsprintfA(
            res_name,
            "job%02d%c_%d",
            g_app_state.char_create_prof,
            menu->selected_index + 'a',
            g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(1, res_name, NULL);
        bmp = Gfx_LoadBitmapResOrFile(full_path, NULL);
        if (bmp == NULL) {
            return 0;
        }
        Gfx_CopyBitmapToSurface(g_title_backdrop_surface, bmp, NULL, NULL);
        DeleteObject(bmp);

        font = Gdi_CreateFontSized(&g_logfont_mincho, g_render_ctx.screen_height / 12);
        g_title_backdrop_surface->lpVtbl->GetDC(g_title_backdrop_surface, &surf_dc);
        SetBkMode(surf_dc, 1);
        SelectObject(surf_dc, font);
        prompt = "Select your gender.";
        SetTextColor(surf_dc, 0x00FFFFFFU);
        ExtTextOutA(surf_dc, text_x + 1, text_y + 1, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        SetTextColor(surf_dc, 0U);
        ExtTextOutA(surf_dc, text_x, text_y, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        g_title_backdrop_surface->lpVtbl->ReleaseDC(g_title_backdrop_surface, surf_dc);
        DeleteObject(font);
    }

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out == -1) {
            CharCreate_OpenProfessionMenu(&g_app_state.title_menu_active);
        } else {
            g_app_state.char_create_gender = *menu->result_out;
            CharCreate_OpenNameEntryMenu(&g_app_state.title_menu_active);
        }
    }
    return 0;
}

void CharCreate_OpenNameEntryMenu(s32 *active_flag_out)
{
    const char *name_prompt_row[1] = { g_app_state.save_summary_text };
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 0;
    cfg.x = g_render_ctx.screen_width / 2;
    cfg.y = (g_render_ctx.screen_height * 2) / 3;
    cfg.width = (g_render_ctx.screen_width * 4) / 10;
    cfg.row_height = g_render_ctx.screen_height / 15;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.highlight_color = TITLE_COLOR_HIGHLIGHT;
    cfg.labels = name_prompt_row;
    cfg.render_cb = CharCreate_NameEntryEvent;
    cfg.event_cb = CharCreate_DrawNameEntryMenu;
    g_app_state.char_create_name[0] = '\0';
    g_app_state.cheat_input_buf[0] = '\0';
    GameMenu_Push(&cfg, active_flag_out, &g_title_name_result);
}

s32 CharCreate_NameEntryEvent(MidgardMenuWindow *menu, f32 delta_s)
{
    s32 len;

    (void)delta_s;
    while (g_app_state.cheat_input_buf[0] != '\0') {
        u8 ch = (u8)g_app_state.cheat_input_buf[0];
        lstrcpyA(g_app_state.cheat_input_buf, &g_app_state.cheat_input_buf[1]);
        if (ch == '\b') {
            len = lstrlenA(g_app_state.char_create_name);
            if (len > 0) {
                g_app_state.char_create_name[len - 1] = '\0';
            }
        } else if (!iscntrl(ch)) {
            len = lstrlenA(g_app_state.char_create_name);
            if (len < 31 && isprint(ch)) {
                g_app_state.char_create_name[len] = (char)ch;
                g_app_state.char_create_name[len + 1] = '\0';
            }
        }
    }
    wsprintfA(g_app_state.save_summary_text, " %s_", g_app_state.char_create_name);
    menu->text_fade_timer = 90.0f;
    return 0;
}

s32 CharCreate_DrawNameEntryMenu(MidgardMenuWindow *menu, s32 event_code)
{
    char res_name[16];
    const char *full_path;
    const char *prompt;
    M_HBITMAP bmp;
    M_HFONT font;
    M_HDC surf_dc = NULL;
    s32 text_x = (g_render_ctx.screen_width * 11) / 24;
    s32 text_y = (g_render_ctx.screen_height * 7) / 8;

    if (event_code == 0 || event_code == 2) {
        wsprintfA(
            res_name,
            "job%02d%c_%d",
            g_app_state.char_create_prof,
            (g_app_state.char_create_gender == 0) ? 'a' : 'b',
            g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(1, res_name, NULL);
        bmp = Gfx_LoadBitmapResOrFile(full_path, NULL);
        if (bmp == NULL) {
            return 0;
        }
        Gfx_CopyBitmapToSurface(g_title_backdrop_surface, bmp, NULL, NULL);
        DeleteObject(bmp);

        font = Gdi_CreateFontSized(&g_logfont_mincho, g_render_ctx.screen_height / 12);
        g_title_backdrop_surface->lpVtbl->GetDC(g_title_backdrop_surface, &surf_dc);
        SetBkMode(surf_dc, 1);
        SelectObject(surf_dc, font);
        prompt = "Enter a name.";
        SetTextColor(surf_dc, 0x00FFFFFFU);
        ExtTextOutA(surf_dc, text_x + 1, text_y + 1, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        SetTextColor(surf_dc, 0U);
        ExtTextOutA(surf_dc, text_x, text_y, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
        g_title_backdrop_surface->lpVtbl->ReleaseDC(g_title_backdrop_surface, surf_dc);
        DeleteObject(font);
    }

    if (event_code == 1 && g_app_state.char_create_name[0] == '\0') {
        return 1;
    }

    if (event_code == 3 && menu->result_out != NULL) {
        if (*menu->result_out == -1) {
            CharCreate_OpenGenderMenu(&g_app_state.title_menu_active);
        } else {
            Title_OpenOverwriteConfirmMenu(&g_app_state.title_menu_active);
        }
    }
    return 0;
}

void Title_OpenOverwriteConfirmMenu(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = g_render_ctx.screen_width / 2;
    cfg.y = (g_render_ctx.screen_height * 17) / 24;
    cfg.width = g_render_ctx.screen_width / 4;
    cfg.row_height = g_render_ctx.screen_height / 15;
    cfg.item_count = 2;
    cfg.visible_rows = 2;
    cfg.highlight_color = TITLE_COLOR_HIGHLIGHT;
    cfg.labels = g_yesno_labels;
    cfg.event_cb = Title_OverwriteConfirmEvent;
    GameMenu_Push(&cfg, active_flag_out, &g_title_confirm_result);
}

s32 Title_OverwriteConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    char buf_path[80];
    char buf_info[80];
    const char *full_path;
    const char *prompt;
    M_HBITMAP bmp;
    M_HFONT font;
    M_HDC surf_dc = NULL;
    s32 i;
    s32 text_x = (g_render_ctx.screen_width * 11) / 24;
    s32 text_y = (g_render_ctx.screen_height * 7) / 8;

    if (event_code == 0) {
        wsprintfA(
            buf_path,
            "job%02d%c_%d",
            g_app_state.char_create_prof,
            (g_app_state.char_create_gender == 0) ? 'a' : 'b',
            g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(1, buf_path, NULL);
        bmp = Gfx_LoadBitmapResOrFile(full_path, NULL);
        if (bmp != NULL) {
            Gfx_CopyBitmapToSurface(g_title_backdrop_surface, bmp, NULL, NULL);
            DeleteObject(bmp);

            g_title_backdrop_surface->lpVtbl->GetDC(g_title_backdrop_surface, &surf_dc);
            SetBkMode(surf_dc, 1);
            font = Gdi_CreateFontSized(&g_logfont_times, g_render_ctx.screen_height / 12);
            SelectObject(surf_dc, font);
            for (i = 1; i >= 0; i--) {
                SetTextColor(surf_dc, (i != 0) ? 0U : 0x00FFFFFFU);
                ExtTextOutA(
                    surf_dc,
                    g_render_ctx.screen_width / 2 + i,
                    g_render_ctx.screen_height / 2 + i,
                    0U,
                    NULL,
                    g_app_state.char_create_name,
                    (u32)lstrlenA(g_app_state.char_create_name),
                    NULL);
                wsprintfA(
                    buf_info,
                    "%s %s",
                    g_profession_names[g_app_state.char_create_prof],
                    (g_app_state.char_create_gender == 0) ? "Female" : "Male");
                ExtTextOutA(
                    surf_dc,
                    g_render_ctx.screen_width / 2 + i,
                    g_render_ctx.screen_height / 10 + i + g_render_ctx.screen_height / 2,
                    0U,
                    NULL,
                    buf_info,
                    (u32)lstrlenA(buf_info),
                    NULL);
            }
            DeleteObject(font);

            font = Gdi_CreateFontSized(&g_logfont_mincho, g_render_ctx.screen_height / 12);
            SelectObject(surf_dc, font);
            prompt = g_system_status_strs[0] != NULL ? g_system_status_strs[0] : "Begin with this character?";
            SetTextColor(surf_dc, 0x00FFFFFFU);
            ExtTextOutA(surf_dc, text_x + 1, text_y + 1, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
            SetTextColor(surf_dc, 0U);
            ExtTextOutA(surf_dc, text_x, text_y, 0U, NULL, prompt, (u32)lstrlenA(prompt), NULL);
            g_title_backdrop_surface->lpVtbl->ReleaseDC(g_title_backdrop_surface, surf_dc);
            DeleteObject(font);
        }
    }

    if (event_code != 3 || menu->result_out == NULL) {
        return 0;
    }

    if (*menu->result_out == 0) {
        Dungeon_FreeFloorData();
        Dungeon_SetupFloorLighting(0);
        Dungeon_ResetStageProgress();
        Player_InitNewCharacter(g_app_state.char_create_prof, g_app_state.char_create_gender);
        wsprintfA(
            buf_path,
            "job%02d%c",
            g_player_stats.profession,
            (g_player_stats.gender == 0) ? 'a' : 'b');
        Ui_DrawShadowedGdiText(0U, buf_path, 0, "Now Loading...");
        lstrcpyA(g_player_stats.name, g_app_state.char_create_name);
        Player_SaveProfileDat();
        Player_FormatSaveStatusError(2);
        Dungeon_LoadStage(0);
        return 0;
    }

    if (*menu->result_out == -1 || *menu->result_out == 1) {
        CharCreate_OpenProfessionMenu(&g_app_state.title_menu_active);
    }
    return 0;
}

void Title_OpenLoadConfirmMenu(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.x = g_render_ctx.screen_width / 3;
    cfg.y = (g_render_ctx.screen_height * 7) / 12;
    cfg.width = g_render_ctx.screen_width / 3;
    cfg.row_height = g_render_ctx.screen_height / 10;
    cfg.item_count = 2;
    cfg.visible_rows = 2;
    cfg.highlight_color = TITLE_COLOR_HIGHLIGHT;
    cfg.labels = g_no_yes_labels;
    cfg.event_cb = Title_LoadConfirmEvent;
    GameMenu_Push(&cfg, active_flag_out, &g_title_load_confirm_result);
    Hud_ShowToastMessage(0, "Starting a new game will delete your saved data. Continue?");
}

s32 Title_LoadConfirmEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 3 && menu->result_out != NULL) {
        Hud_ShowToastMessage(0, "");
        if (*menu->result_out == 1) {
            Audio_PlayBgmTrackDefault(2U, 0);
            CharCreate_OpenProfessionMenu(&g_app_state.title_menu_active);
        } else {
            GameMenu_OpenTitleMenu(&g_app_state.title_menu_active);
        }
    }
    return 0;
}

/* ========================================================================= */
/* 2. Credits Roll & Copyright Sequence                                      */
/* ========================================================================= */

f32 Title_CreditsMovieTickCallback(void *stream, f32 progress)
{
    s32 len = AVIStreamLength(stream);

    if (progress == 0.0f) {
        Audio_SetBgmPause(0);
    }
    if ((f32)len < progress) {
        progress -= (f32)len;
        if (len == 495) {
            progress = 495.0f;
        } else {
            while ((f32)(len - 495) <= progress) {
                progress -= (f32)(len - 495);
            }
            progress += 495.0f;
        }
        if (g_title_movie_finished == 0) {
            g_title_movie_finished = 1;
            Audio_PlayBgmTrackDefault(14U, 0);
        }
    }
    return progress;
}

void Title_OpenCreditsSequence(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 0;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Title_DrawCreditsRoll;
    cfg.event_cb = Title_DrawCopyrightScreen;
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Title_DrawCreditsRoll(MidgardMenuWindow *menu, f32 delta_s)
{
    M_HFONT font_lg = Gdi_CreateFontSized(&g_logfont_italic, 64);
    M_HFONT font_md = Gdi_CreateFontSized(&g_logfont_italic, 48);
    M_HFONT font_sm = Gdi_CreateFontSized(&g_logfont_italic, 36);
    s32 step_y = (g_render_ctx.screen_height * 34) / 480;
    s32 min_y = step_y * -103;
    s32 raw_y;
    s32 cur_y;
    s32 i;

    (void)menu;
    g_app_state.credits_scroll_y += delta_s;
    raw_y = (s32)((f32)g_render_ctx.screen_height -
                  (g_app_state.credits_scroll_y * (f32)g_render_ctx.screen_height) / 30000.0f *
                  (f32)step_y / 14.0f);
    cur_y = (raw_y > min_y) ? raw_y : min_y;

    for (i = 0; g_credits_lines[i] != NULL; i++) {
        const char *line = g_credits_lines[i];
        if (line[0] != '\0' && cur_y < g_render_ctx.screen_height) {
            if (line[0] == '#') {
                u8 img_idx = (u8)line[1];
                M_DDSURFACEDESC sd;
                M_IDirectDrawSurface *img = g_credits_images[img_idx % 16U];
                if (img != NULL) {
                    memset(&sd, 0, sizeof(sd));
                    sd.size = (u32)sizeof(sd);
                    img->lpVtbl->GetSurfaceDesc(img, &sd);
                    Gfx_BltSurfaceRegion(
                        g_render_ctx.back_surface,
                        (s32)((u32)(g_render_ctx.screen_width - (s32)sd.width) >> 1),
                        cur_y,
                        img,
                        NULL,
                        1U);
                }
            } else {
                M_HDC back_dc = NULL;
                M_TEXTMETRIC_SIZE tsz;
                const char *text = line;
                u32 len;

                g_render_ctx.back_surface->lpVtbl->GetDC(g_render_ctx.back_surface, &back_dc);
                if (line[0] == '%') {
                    SelectObject(back_dc, font_lg);
                    text++;
                } else if (line[0] == '$') {
                    SelectObject(back_dc, font_md);
                    text++;
                } else {
                    SelectObject(back_dc, font_sm);
                }
                SetBkMode(back_dc, 1);
                len = (u32)lstrlenA(text);
                GetTextExtentPoint32A(back_dc, text, (s32)len, &tsz);
                if (cur_y + tsz.cy > -1) {
                    SetTextColor(back_dc, 0U);
                    ExtTextOutA(
                        back_dc,
                        (g_render_ctx.screen_width - tsz.cx) / 2 + g_render_ctx.screen_width / 320,
                        cur_y + g_render_ctx.screen_height / 240,
                        0U,
                        NULL,
                        text,
                        len,
                        NULL);
                    SetTextColor(back_dc, 0x00FFFFFFU);
                    ExtTextOutA(
                        back_dc,
                        (g_render_ctx.screen_width - tsz.cx) / 2,
                        cur_y,
                        0U,
                        NULL,
                        text,
                        len,
                        NULL);
                }
                g_render_ctx.back_surface->lpVtbl->ReleaseDC(g_render_ctx.back_surface, back_dc);
            }
        }
        cur_y += step_y;
    }

    DeleteObject(font_lg);
    DeleteObject(font_md);
    DeleteObject(font_sm);
    return 1;
}

s32 Title_DrawCopyrightScreen(MidgardMenuWindow *menu, s32 event_code)
{
    char res_name[260];
    const char *full_path;
    MidgardD3dPixelFormat pf;

    (void)menu;
    if (event_code == 0) {
        g_app_state.credits_scroll_y = 0.0f;
        wsprintfA(res_name, "Copyright%d", g_render_ctx.screen_width);
        full_path = Vfs_FormatAssetPath(1, res_name, NULL, 0, 64);
        g_credits_logo_surf = Gfx_CreateSurfaceFromBitmap(full_path, NULL, NULL, 64U);
        if (g_credits_logo_surf != NULL) {
            memset(&pf, 0, sizeof(pf));
            pf.size = (u32)sizeof(pf);
            g_credits_logo_surf->lpVtbl->GetPixelFormat(g_credits_logo_surf, &pf);
            Gfx_SetSurfaceSrcColorKey(g_credits_logo_surf, pf.r_bit_mask | pf.b_bit_mask);
        }

        g_credits_frame_a = NULL;
        Npc_LoadPortraitSurface(&g_credits_frame_a, NULL, 9);
        g_credits_frame_b = NULL;
        Npc_LoadPortraitSurface(&g_credits_frame_b, NULL, 10);
        D3drm_SetFramePosition(g_credits_frame_a, NULL, 0.0f, 8000.0f, 0.0f);
        D3drm_SetFramePosition(g_credits_frame_b, NULL, 0.0f, 8000.0f, 0.0f);

        D3drm_CreateFrame(&g_companion_actor.root_frame, NULL);
        D3drm_SetFramePosition(g_companion_actor.root_frame, NULL, 0.0f, 8000.0f, 0.0f);
        D3drm_SetFrameOrientation(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        D3drm_SetFrameVelocity(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.25f, 0);
        g_companion_actor.root_frame->lpVtbl->AddRotation(
            g_companion_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 1.0f, 0.0f, 0.0f, 0.17453292f);

        Audio_PlayBgmTrackDefault(18U, 0);
        g_app_state.scene_fog_active = 1;
        g_credits_saved_area = g_dungeon_state.current_area;
        g_opening_saved_floor = g_dungeon_state.current_floor;
        g_dungeon_state.current_floor = 99;
        g_dungeon_state.current_area = 99;
        return 0;
    }

    if (event_code == 1 || event_code == 2) {
        return 0;
    }

    if (event_code == 3) {
        Audio_StopBgm();
        D3drm_DetachAndReleaseFrame(&g_credits_frame_a);
        D3drm_DetachAndReleaseFrame(&g_credits_frame_b);
        if (g_credits_logo_surf != NULL) {
            if (g_credits_logo_surf->lpVtbl->Release(g_credits_logo_surf) == 0U) {
                g_credits_logo_surf = NULL;
            }
        }
        g_app_state.scene_fog_active = 0;
        g_dungeon_state.current_area = g_credits_saved_area;
        g_dungeon_state.current_floor = g_opening_saved_floor;
        g_town_state.active_building = 0;
        Hud_ReloadBackdropSurfaceNamed(g_title_saved_backdrop);
        Player_ReleaseActorParts(&g_player_actor);
        Dungeon_FreeFloorData();
        Dungeon_ClearStageActors();
        GameMenu_OpenTitleMenu(&g_app_state.title_menu_active);
        return 0;
    }

    return 1;
}

/* ========================================================================= */
/* 3. Opening Story Cutscene, Game Over & Boss Dialog Trigger                */
/* ========================================================================= */

void Title_OpenNewGameSequence(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Title_UpdateOpeningCutscene;
    cfg.event_cb = Title_OpeningCutsceneEvent;
    Audio_StopBgm();
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Title_UpdateOpeningCutscene(MidgardMenuWindow *menu, f32 delta_s)
{
    MidgardVec3f actor_pos;
    MidgardVec3f player_pos;
    MidgardVec3f to_player;
    s32 i;
    const char *wav_path;

    menu->highlight_pulse_deg += delta_s;
    switch (menu->selected_index) {
    case 0:
        for (i = 0; i < 50 && g_dungeon_state.stage_actors[i].active == 0; i++) {
        }
        g_opening_stage_actor = &g_dungeon_state.stage_actors[i];
        Player_AttachWeaponEffects();
        D3drm_SetFramePosition(
            g_player_actor.root_frame, g_opening_stage_actor->frame, 0.0f, 0.0f, 100.0f);
        D3drm_SetFrameOrientation(
            g_player_actor.root_frame, g_opening_stage_actor->frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        g_app_state.camera_smooth_frames = 30;
        g_app_state.camera_offset.x = 0.0f;
        g_app_state.camera_offset.y = 0.0f;
        g_app_state.camera_offset.z = -50.0f;
        g_app_state.scene_fog_active = 1;
        menu->selected_index++;
        menu->highlight_pulse_deg = 0.0f;
        break;
    case 1:
        if (menu->highlight_pulse_deg >= 1000.0f) {
            wav_path = Vfs_FormatAssetPath(2, "roar");
            Audio_StartPollTimer(wav_path, g_setup_config.sound_enabled, NULL, NULL);
            Combat_InitEncounterState(&g_player_actor, 1, 0.0f);
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 2:
        if (menu->highlight_pulse_deg >= 500.0f) {
            g_player_actor.anim_state = 3;
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 3:
        if (menu->highlight_pulse_deg >= 1000.0f) {
            D3drm_SetFramePosition(
                g_opening_stage_actor->frame, g_player_actor.root_frame, -2.0f, 0.0f, -140.0f);
            D3drm_SetFrameOrientation(
                g_opening_stage_actor->frame, g_player_actor.root_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            g_player_actor.root_frame->lpVtbl->AddRotation(
                g_player_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 3.1415927f);
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            Combat_InitEncounterState(g_opening_stage_actor, 4, 0.0f);
            g_app_state.camera_offset.x = 0.0f;
            g_app_state.camera_offset.y = 10.0f;
            g_app_state.camera_offset.z = -50.0f;
            Audio_SetBgmPause(0);
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 4:
        if (g_player_actor.attack_timer == 0) {
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 5:
        D3drm_GetFramePosition(g_opening_stage_actor->frame, NULL, &actor_pos);
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
        D3DRMVectorSubtract(&to_player, &player_pos, &actor_pos);
        D3drm_SetFrameOrientation(
            g_companion_actor.root_frame, NULL, to_player.x, 0.0f, to_player.z, 0.0f, 1.0f, 0.0f);
        Combat_InitEncounterState(&g_player_actor, 39, 0.0f);
        D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        g_app_state.camera_offset.x = 0.0f;
        g_app_state.camera_offset.y = 10.0f;
        g_app_state.camera_offset.z = -30.0f;
        menu->selected_index++;
        menu->highlight_pulse_deg = 0.0f;
        break;
    case 6:
        D3drm_SetFramePosition(
            g_companion_actor.root_frame, g_opening_stage_actor->subframe, 0.0f, 10.0f, 0.0f);
        D3drm_GetFramePosition(g_opening_stage_actor->frame, NULL, &actor_pos);
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
        D3DRMVectorSubtract(&to_player, &player_pos, &actor_pos);
        D3drm_SetFrameOrientation(
            g_companion_actor.root_frame, NULL, to_player.x, 0.0f, to_player.z, 0.0f, 1.0f, 0.0f);
        if (g_player_actor.attack_timer == 0) {
            g_player_actor.root_frame->lpVtbl->AddRotation(
                g_player_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 3.1415927f);
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 7:
        D3drm_SetFramePosition(
            g_companion_actor.root_frame, g_opening_stage_actor->subframe, 0.0f, 10.0f, 0.0f);
        D3drm_GetFramePosition(g_opening_stage_actor->frame, NULL, &actor_pos);
        D3drm_GetFramePosition(g_player_actor.root_frame, NULL, &player_pos);
        D3DRMVectorSubtract(&to_player, &player_pos, &actor_pos);
        D3drm_SetFrameOrientation(
            g_companion_actor.root_frame, NULL, to_player.x, 0.0f, to_player.z, 0.0f, 1.0f, 0.0f);
        if (g_player_actor.attack_timer == 0) {
            Combat_InitEncounterState(g_opening_stage_actor, 72, 0.0f);
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 8:
        D3drm_SetFramePosition(
            g_companion_actor.root_frame, g_opening_stage_actor->subframe, 0.0f, 10.0f, 0.0f);
        D3drm_SetFrameOrientation(
            g_companion_actor.root_frame, g_opening_stage_actor->frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        D3drm_SetFramePosition(
            g_player_actor.root_frame, g_opening_stage_actor->frame, 0.0f, 0.0f, -160.0f);
        D3drm_LookAtFrame(g_player_actor.root_frame, g_opening_stage_actor->frame, NULL);
        D3drm_SetFramePosition(
            g_companion_actor.root_frame, g_player_actor.body_frame, 0.0f, 0.0f, -4.0f);
        D3drm_SetFrameOrientation(
            g_companion_actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        g_app_state.camera_offset.x = -20.0f;
        g_app_state.camera_offset.y = 0.0f;
        g_app_state.camera_offset.z = -50.0f;
        menu->selected_index++;
        menu->highlight_pulse_deg = 0.0f;
        break;
    case 9:
        if (g_opening_stage_actor->trigger_flag == 0) {
            GameMenu_CloseAll();
        }
        break;
    }
    return 1;
}

s32 Title_OpeningCutsceneEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        menu->selected_index = 0;
        menu->hidden = 1;
        Audio_FormatBgmTrackPath(10U, 1, 0);
        g_opening_saved_area = g_dungeon_state.current_area;
        g_opening_saved_floor = g_dungeon_state.current_floor;
        g_dungeon_state.current_floor = 99;
        g_dungeon_state.current_area = 99;
        return 0;
    }
    if (event_code == 3) {
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_opening_saved_area;
        g_dungeon_state.current_floor = g_opening_saved_floor;
        return 0;
    }
    return 1;
}

void Title_OpenGameOverSequence(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Title_UpdateGameOverSequence;
    cfg.event_cb = Title_GameOverEvent;
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Title_UpdateGameOverSequence(MidgardMenuWindow *menu, f32 delta_s)
{
    menu->highlight_pulse_deg += delta_s;
    switch (menu->selected_index) {
    case 0:
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        Combat_InitEncounterState(&g_player_actor, 45, 0.0f);
        g_app_state.camera_smooth_frames = 100;
        g_app_state.camera_offset.z = -100.0f;
        g_app_state.scene_fog_active = 1;
        menu->selected_index++;
        break;
    case 1:
        if (g_player_actor.attack_timer == 0) {
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 2:
        Combat_InitEncounterState(&g_player_actor, 45, 0.0f);
        menu->selected_index++;
        menu->highlight_pulse_deg = 0.0f;
        break;
    case 3:
        if (menu->highlight_pulse_deg >= 1800.0f) {
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            g_player_actor.anim_state = 4;
            g_player_actor.root_frame->lpVtbl->AddRotation(
                g_player_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 3.1415927f);
            g_companion_actor.root_frame->lpVtbl->AddRotation(
                g_companion_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 3.1415927f);
            menu->selected_index++;
            menu->highlight_pulse_deg = 0.0f;
        }
        break;
    case 4:
        if (menu->highlight_pulse_deg >= 800.0f) {
            g_app_state.camera_smooth_frames = 30;
            g_app_state.camera_offset.z = -50.0f;
            GameMenu_CloseAll();
        }
        break;
    }
    return 1;
}

s32 Title_GameOverEvent(MidgardMenuWindow *menu, s32 event_code)
{
    s32 i;

    if (event_code == 0) {
        menu->selected_index = 0;
        menu->hidden = 1;
        Player_AttachWeaponEffects();
        Audio_StopBgm();
        g_gameover_saved_area = g_dungeon_state.current_area;
        g_gameover_saved_floor = g_dungeon_state.current_floor;
        g_dungeon_state.current_floor = 99;
        g_dungeon_state.current_area = 99;
        return 0;
    }
    if (event_code == 3) {
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_gameover_saved_area;
        g_dungeon_state.current_floor = g_gameover_saved_floor;
        for (i = 0; i < 50 && g_dungeon_state.stage_actors[i].active == 0; i++) {
        }
        if (i < 50) {
            g_dungeon_state.stage_actors[i].ready_flag = 1;
        }
        Story_StartPuppyCutscene(NULL);
        return 0;
    }
    return 1;
}

void Title_OpenBossDialogSequence(s32 *active_flag_out, void *arg_flag)
{
    MidgardMenuWindow cfg;
    const char *lines[2];

    (void)arg_flag;
    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    lines[0] = g_boss_dialog_lines[
        (g_app_state.story_progress >= 0 && g_app_state.story_progress < 5)
            ? g_app_state.story_progress
            : 5];
    lines[1] = NULL;
    cfg.labels = lines;
    cfg.render_cb = Title_BossDialogRenderStub;
    cfg.event_cb = Story_DialogSequenceEvent;
    D3drm_SetFrameOrientation(
        g_companion_actor.root_frame,
        g_player_actor.root_frame,
        g_camera_eye.x,
        g_camera_eye.y,
        g_camera_eye.z,
        g_camera_target.x,
        g_camera_target.y,
        g_camera_target.z);
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Title_BossDialogRenderStub(MidgardMenuWindow *menu, f32 delta_s)
{
    (void)menu;
    (void)delta_s;
    return 1;
}
