#ifndef MIDGARD_UI_TITLE_CHAR_CREATE_H
#define MIDGARD_UI_TITLE_CHAR_CREATE_H

/* =========================================================================
 * Title Screen Flow, Character Creation Wizard, Credits & Cutscene Menus
 * ========================================================================= */

#include "common.h"
#include "types/ui.h"

s32 Title_MainMenuEvent(MidgardMenuWindow *menu, s32 event_code);
void CharCreate_OpenProfessionMenu(s32 *active_flag_out);
s32 CharCreate_DrawProfessionMenu(MidgardMenuWindow *menu, s32 event_code);
void CharCreate_OpenGenderMenu(s32 *active_flag_out);
s32 CharCreate_DrawGenderMenu(MidgardMenuWindow *menu, s32 event_code);
void CharCreate_OpenNameEntryMenu(s32 *active_flag_out);
s32 CharCreate_NameEntryEvent(MidgardMenuWindow *menu, f32 delta_s);
s32 CharCreate_DrawNameEntryMenu(MidgardMenuWindow *menu, s32 event_code);
void Title_OpenOverwriteConfirmMenu(s32 *active_flag_out);
s32 Title_OverwriteConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
void Title_OpenLoadConfirmMenu(s32 *active_flag_out);
s32 Title_LoadConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
f32 Title_CreditsMovieTickCallback(void *stream, f32 progress);
void Title_OpenCreditsSequence(s32 *active_flag_out);
s32 Title_DrawCreditsRoll(MidgardMenuWindow *menu, f32 delta_s);
s32 Title_DrawCopyrightScreen(MidgardMenuWindow *menu, s32 event_code);
void Title_OpenNewGameSequence(s32 *active_flag_out);
s32 Title_UpdateOpeningCutscene(MidgardMenuWindow *menu, f32 delta_s);
s32 Title_OpeningCutsceneEvent(MidgardMenuWindow *menu, s32 event_code);
void Title_OpenGameOverSequence(s32 *active_flag_out);
s32 Title_UpdateGameOverSequence(MidgardMenuWindow *menu, f32 delta_s);
s32 Title_GameOverEvent(MidgardMenuWindow *menu, s32 event_code);
void Title_OpenBossDialogSequence(s32 *active_flag_out, void *arg_flag);
s32 Title_BossDialogRenderStub(MidgardMenuWindow *menu, f32 delta_s);

#endif /* MIDGARD_UI_TITLE_CHAR_CREATE_H */
