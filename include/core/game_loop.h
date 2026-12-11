#ifndef MIDGARD_CORE_GAME_LOOP_H
#define MIDGARD_CORE_GAME_LOOP_H

/* =========================================================================
 * Modal Menu Stack, Panel Box Rendering & System/Title/Options Menus
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/ui.h"

void GameUi_DrawShadedPanelRect(
    s32 left, s32 top, s32 right, s32 bottom, s32 border, u32 base_color);
s32 GameMenu_Push(
    const MidgardMenuWindow *template_cfg, s32 *active_flag_out, s32 *result_out);
void GameMenu_UpdateAndDrawAll(f32 delta_time);
void GameMenu_UpdateTop(MidgardMenuWindow *menu, f32 delta_time);
void GameMenu_DrawBox(MidgardMenuWindow *menu, f32 delta_time);
s32 GameMenu_GetDepth(void);
void GameMenu_CloseAll(void);
void GameMenu_OpenRenderOptions(s32 *active_flag_out);
s32 GameMenu_RenderOptionsEvent(MidgardMenuWindow *menu, s32 event_code);
s32 GameMenu_RenderOptionsDraw(MidgardMenuWindow *menu, f32 delta_time);
void GameMenu_OpenQuitConfirm(s32 *active_flag_out);
s32 GameMenu_QuitConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
void GameMenu_OpenRestoreMenu(s32 *active_flag_out);
s32 GameMenu_RestoreWaitDraw(MidgardMenuWindow *menu, f32 delta_time);
s32 GameMenu_RestoreMenuEvent(MidgardMenuWindow *menu, s32 event_code);
void GameMenu_OpenTitleMenu(s32 *active_flag_out);
s32 GameMenu_TitleScreenRender(MidgardMenuWindow *menu, f32 delta_time);

#endif /* MIDGARD_CORE_GAME_LOOP_H */
