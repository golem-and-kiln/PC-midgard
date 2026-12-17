#ifndef MIDGARD_CORE_STORY_EVENTS_H
#define MIDGARD_CORE_STORY_EVENTS_H

/* =========================================================================
 * Story Dialog Sequences & Scripted 3D Cutscenes (Ending/Garden/Tower/Boss)
 * ========================================================================= */

#include "common.h"
#include "types/ui.h"

s32 Story_DialogSequenceEvent(MidgardMenuWindow *menu, s32 event_code);
void Story_StartEndingCutscene(s32 *active_flag_out);
s32 Story_CutsceneAllowSkipRender(MidgardMenuWindow *menu, f32 delta_time);
s32 Story_EndingCutsceneEvent(MidgardMenuWindow *menu, s32 event_code);
void Story_ApplyEndingCameraPreset(s32 preset_index);
f32 Story_EndingMovieTick(void *stream_ptr, f32 progress);
void Story_StartGardenCutscene(s32 *active_flag_out);
s32 Story_GardenRender(MidgardMenuWindow *menu, f32 delta_time);
s32 Story_GardenCutsceneEvent(MidgardMenuWindow *menu, s32 event_code);
f32 Story_GardenMovieTick(void *stream_ptr, f32 progress);
void Story_ApplyGardenCameraPreset(s32 preset_index);
void Story_StartPuppyCutscene(s32 *active_flag_out);
s32 Story_PuppyCutsceneRender(MidgardMenuWindow *menu, f32 delta_time);
s32 Story_PuppyCutsceneEvent(MidgardMenuWindow *menu, s32 event_code);
void Story_StartTowerCutscene(s32 *active_flag_out);
s32 Story_TowerCutsceneRender(MidgardMenuWindow *menu, f32 delta_time);
s32 Story_TowerCutsceneEvent(MidgardMenuWindow *menu, s32 event_code);
void Story_StartFinalBossIntro(s32 *active_flag_out);
s32 Story_FinalBossIntroRender(MidgardMenuWindow *menu, f32 delta_time);
s32 Story_FinalBossIntroEvent(MidgardMenuWindow *menu, s32 event_code);

#endif /* MIDGARD_CORE_STORY_EVENTS_H */
