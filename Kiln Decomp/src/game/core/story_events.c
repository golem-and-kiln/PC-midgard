/* Scripted NPC/boss dialogue sequences and 3D cutscenes (ending, garden, puppy, tower, boss intro). */

#include <string.h>

#include "game_globals.h"
#include "core/story_events.h"
#include "core/game_loop.h"
#include "app/win_main.h"
#include "vfs/pak_loader.h"
#include "audio/dsound_sfx.h"
#include "audio/bgm_player.h"
#include "render/d3drm_scene.h"
#include "combat/combat_core.h"
#include "player/player_anim.h"
#include "player/player_magic.h"
#include "dungeon/dungeon_mesh.h"
#include "dungeon/dungeon_props.h"
#include "dungeon/dungeon_loader.h"
#include "actors/npc_dialogue.h"
#include "actors/spell_effects.h"
#include "ui/gdi_text.h"
#include "ui/hud_panels.h"
#include "ui/title_char_create.h"

#define STORY_EVT_CONFIRM       1
#define STORY_EVT_CANCEL        2
#define STORY_EVT_CLOSE         3
#define STORY_NUM_STAGE_ACTORS  50

static s32 Story_FindFirstActiveActor(void)
{
    s32 i;

    for (i = 0; i < STORY_NUM_STAGE_ACTORS; i++) {
        if (g_dungeon_state.stage_actors[i].active != 0) {
            return i;
        }
    }
    return STORY_NUM_STAGE_ACTORS;
}

s32 Story_DialogSequenceEvent(MidgardMenuWindow *menu, s32 event_code)
{
    MidgardStageActor *actor = menu->user_data;
    const char **lines = menu->labels;

    if (event_code == 0) {
        g_app_state.story_line_index = 0;
        return 0;
    }

    if (actor->dialog_count > 0 && actor->dialog_enabled != 0) {
        return 1;
    }

    if (event_code == STORY_EVT_CONFIRM || event_code == STORY_EVT_CANCEL) {
        if (lines[g_app_state.story_line_index][0] == '\0') {
            Hud_ShowToastMessage(2, lines[g_app_state.story_line_index - 1]);
            return 0;
        }
        Hud_ShowToastMessage(0, lines[g_app_state.story_line_index]);
        g_app_state.story_line_index++;
        if (g_dungeon_state.current_area == 5 && g_app_state.story_line_index == 3) {
            actor->dialog_count = 0;
        }
        return 1;
    }

    if (event_code == STORY_EVT_CLOSE) {
        g_app_state.scene_fog_active = 0;
        if (g_dungeon_state.current_area == 2) {
            Hud_ShowToastMessage(0, g_system_status_strs[2] != NULL ? g_system_status_strs[2] : "");
            Ui_DrawShadowedGdiText(0, "Now Loading...", 0, "dragon");
            Dungeon_LoadStage(Dungeon_GetStageFloorIndex(99, 1));
            Title_OpenNewGameSequence(NULL);
        } else if (g_dungeon_state.current_area == 5) {
            Hud_ShowToastMessage(0, g_system_status_strs[3] != NULL ? g_system_status_strs[3] : "");
            Ui_DrawShadowedGdiText(0, "Now Loading...", 0, "dragon");
            Dungeon_LoadStage(Dungeon_GetStageFloorIndex(99, 2));
            Story_StartTowerCutscene(NULL);
        } else {
            void *fx_frame = NULL;
            MidgardVec3f pos;

            actor->trigger_flag = 0;
            SpellFx_SpawnOrUpdateProjectile(&fx_frame, 2);
            D3drm_GetFramePosition(actor->frame, NULL, &pos);
            D3drm_SetFramePosition(fx_frame, NULL, pos.x, pos.y, pos.z);
            D3drm_SetFramePosition(actor->frame, g_player_actor.root_frame, 0.0f, 0.0f, -2000.0f);
            actor->ready_flag = 1;
            g_dungeon_state.current_area++;
        }
    }
    return 0;
}

void Story_StartEndingCutscene(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Story_CutsceneAllowSkipRender;
    cfg.event_cb = Story_EndingCutsceneEvent;
    Player_FormatSaveStatusError(3);
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Story_CutsceneAllowSkipRender(MidgardMenuWindow *menu, f32 delta_time)
{
    (void)menu;
    (void)delta_time;
    return 1;
}

s32 Story_EndingCutsceneEvent(MidgardMenuWindow *menu, s32 event_code)
{
    (void)menu;
    if (event_code == 0) {
        g_companion_actor.root_frame->lpVtbl->AddScale(
            g_companion_actor.root_frame, 0U, 1.0f, 1.0f, 1.0f);
        g_companion_actor.actor_anim_slot = 1;
        D3drm_CreateFrame(&g_app_state.ending_light_frame, NULL);
        D3drm_AddFrameLight(g_app_state.ending_light_frame, M_D3DRMLIGHT_POINT, 1.0f, 1.0f, 1.0f, NULL);
        D3drm_SetFrameOrientation(
            g_app_state.ending_light_frame, NULL, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D3drm_SetSceneLightRGB(0.4f, 0.4f, 0.4f);

        g_app_state.scene_fog_active = 1;
        g_app_state.camera_follow_active = 0;
        Story_ApplyEndingCameraPreset(0);
        Combat_InitEncounterState(&g_player_actor, 2, 0.0f);

        g_render_ctx.viewport->lpVtbl->SetBack(g_render_ctx.viewport, 6000.0f);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogColor(
            g_render_ctx.scene_frame, M_COLOR_FOG_ENDING);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
            g_render_ctx.scene_frame, 3000.0f, 4000.0f, 1.0f);

        Story_EndingMovieTick(NULL, -1.0f);
        App_StartMovieOverlay("ending", Story_EndingMovieTick);
        Audio_FormatBgmTrackPath(17, 0U, 0U);

        g_app_state.saved_ending_zone_id = g_dungeon_state.current_area;
        g_app_state.saved_ending_subzone_id = g_dungeon_state.current_floor;
        g_dungeon_state.current_area = 99;
        g_dungeon_state.current_floor = 99;
        return 0;
    }

    if (event_code == STORY_EVT_CLOSE) {
        D3drm_DetachAndReleaseFrame(&g_app_state.ending_light_frame);
        g_companion_actor.root_frame->lpVtbl->AddScale(
            g_companion_actor.root_frame, 0U, 0.0f, 0.0f, 0.0f);
        g_companion_actor.actor_anim_slot = 0;
        D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f);
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_app_state.saved_ending_zone_id;
        g_dungeon_state.current_floor = g_app_state.saved_ending_subzone_id;
        Title_OpenCreditsSequence(NULL);
        return 0;
    }

    return 1;
}

void Story_ApplyEndingCameraPreset(s32 preset_index)
{
    const f32 *c = g_ending_cam_presets[preset_index];

    Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
    D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 8000.0f, 0.0f);
    D3drm_SetFrameOrientation(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFramePosition(g_render_ctx.camera_frame, g_player_actor.root_frame, c[0], c[1], c[2]);
    D3drm_SetFrameOrientation(
        g_render_ctx.camera_frame, g_player_actor.root_frame,
        c[3], c[4], c[5], c[6], c[7], c[8]);
}

f32 Story_EndingMovieTick(void *stream_ptr, f32 progress)
{
    MidgardAviStream *avi = stream_ptr;
    f32 prev = g_app_state.ending_elapsed_s;

    if (avi != NULL) {
        if (prev < 82.0f && 82.0f <= progress) {
            Audio_SetBgmPause(0U);
            Combat_InitEncounterState(&g_player_actor, 39, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 82.0f);
        }

        switch ((s32)progress) {
        case 83:
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, -0.4f, 0.0f, -0.2f);
            break;
        case 84:
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, 0.4f);
            break;
        case 85:
        case 86:
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, 0.4f, 0.0f, 0.0f);
            break;
        case 87:
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, -0.4f, 0.0f, 0.2f);
            break;
        case 88:
        case 89:
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -0.2f);
            break;
        default:
            break;
        }

        if (prev < 90.0f && 90.0f <= progress) {
            Story_ApplyEndingCameraPreset(1);
            Combat_InitEncounterState(&g_player_actor, 45, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 90.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 90.0f);
            D3drm_SetSceneLightRGB(0.4f, 0.4f, 0.4f);
        }

        if (prev < 155.0f && 155.0f <= progress) {
            Story_ApplyEndingCameraPreset(2);
            Combat_InitEncounterState(&g_player_actor, 5, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 155.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 155.0f);
            D3drm_SetFrameVelocity(
                g_render_ctx.camera_frame, g_render_ctx.camera_frame, 0.0f, 0.0f, -0.2f, 0);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 155.0f);
        }

        if (prev < 302.0f && 302.0f <= progress) {
            Story_ApplyEndingCameraPreset(3);
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 302.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 302.0f);
            D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.2f, 0);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 302.0f);
        }

        if (prev < 362.0f && 362.0f <= progress) {
            Story_ApplyEndingCameraPreset(4);
            Combat_InitEncounterState(&g_player_actor, 8, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 302.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 302.0f);
            D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.02f, 0.0f, 0.02f, 0);
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0017453292f);
        }

        if (prev < 492.0f && 492.0f <= progress) {
            D3drm_SetSceneLightRGB(0.6f, 0.6f, 0.6f);
            Story_ApplyEndingCameraPreset(5);
            D3drm_SetFrameRotation(g_companion_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            D3drm_SetFramePosition(
                g_companion_actor.root_frame, g_player_actor.root_frame, 800.0f, 1600.0f, -4800.0f);
            D3drm_SetFrameOrientation(
                g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            g_player_actor.body_visible_flag = 0U;
            g_companion_actor.root_frame->lpVtbl->AddRotation(
                g_companion_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 1.0f, 0.0f, 0.0f, 0.44505897f);
            g_companion_actor.root_frame->lpVtbl->AddRotation(
                g_companion_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 0.37524578f);
            g_companion_actor.root_frame->lpVtbl->AddRotation(
                g_companion_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 0.0f, 1.0f, 0.17453292f);
            D3drm_SetFrameRotation(
                g_companion_actor.root_frame, g_companion_actor.root_frame,
                0.33f, 0.7f, 0.0f, -0.0011519173f);
            Combat_InitEncounterState(&g_companion_actor, 2, 0.0f);
            g_companion_actor.root_frame->lpVtbl->Move(g_companion_actor.root_frame, progress - 492.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 492.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 492.0f);
        }

        if (prev < 630.0f && 630.0f <= progress) {
            Combat_InitEncounterState(&g_player_actor, 1, 0.0f);
            g_player_actor.root_frame->lpVtbl->Move(g_player_actor.root_frame, progress - 630.0f);
            g_render_ctx.camera_frame->lpVtbl->Move(g_render_ctx.camera_frame, progress - 630.0f);
        }

        if ((prev < 107.0f && 107.0f <= progress) ||
            (prev < 230.0f && 230.0f <= progress) ||
            (prev < 392.0f && 392.0f <= progress) ||
            (prev < 662.0f && 662.0f <= progress) ||
            (prev < 934.0f && 934.0f <= progress)) {
            D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f);
            D3drm_SetFramePosition(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFrameVelocity(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        }

        if (prev < 770.0f && 770.0f <= progress) {
            Story_ApplyEndingCameraPreset(6);
            g_render_ctx.scene_frame->lpVtbl->SetSceneFogColor(
                g_render_ctx.scene_frame, M_COLOR_KEY_SHADOW | 0x404040U);
            g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
                g_render_ctx.scene_frame, 2000.0f, 4000.0f, 1.0f);
            Combat_InitEncounterState(&g_companion_actor, 60, 0.0f);
            D3drm_SetFramePosition(
                g_companion_actor.root_frame, g_player_actor.root_frame, 0.0f, 40.0f, 0.0f);
            D3drm_SetFrameOrientation(
                g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            D3drm_SetFrameVelocity(
                g_companion_actor.root_frame, NULL, -0.2f, -4.0f, 0.85f, 0);
            D3drm_SetFrameRotation(
                g_companion_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0034906585f);
        }

        if (progress >= 492.0f) {
            D3drm_SetFramePosition(
                g_player_actor.root_frame, g_companion_actor.root_frame, 0.0f, 0.0f, 0.0f);
            D3drm_SetFrameOrientation(
                g_player_actor.root_frame, g_companion_actor.root_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        }

        if ((f32)avi->total_frames < progress) {
            App_StopMovieOverlay();
            GameMenu_CloseAll();
            progress = -1.0f;
        }
    }

    g_app_state.ending_elapsed_s = progress;
    return progress;
}

void Story_StartGardenCutscene(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;
    const char *anm_path;

    memset(&cfg, 0, sizeof(cfg));
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Story_GardenRender;
    cfg.event_cb = Story_GardenCutsceneEvent;

    Player_FormatSaveStatusError(2);
    Audio_StopBgm();
    g_app_state.garden_cutscene_done = 0;
    Player_ReleaseActorParts(&g_companion_actor);
    anm_path = Vfs_FormatAssetPath(MIDGARD_ASSET_CREATURE_ANM, "57a");
    Player_CreateCompanionActor(&g_companion_actor, anm_path);
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Story_GardenRender(MidgardMenuWindow *menu, f32 delta_time)
{
    (void)menu;
    (void)delta_time;
    if (g_app_state.garden_cutscene_done != 0) {
        GameMenu_CloseAll();
    }
    return 1;
}

s32 Story_GardenCutsceneEvent(MidgardMenuWindow *menu, s32 event_code)
{
    (void)menu;
    if (event_code == 0) {
        g_companion_actor.root_frame->lpVtbl->AddScale(
            g_companion_actor.root_frame, 0U, 1.0f, 1.0f, 1.0f);
        g_companion_actor.actor_anim_slot = 1;
        D3drm_CreateFrame(&g_app_state.garden_light_frame, NULL);
        D3drm_AddFrameLight(g_app_state.garden_light_frame, M_D3DRMLIGHT_POINT, 0.4f, 0.4f, 0.4f, NULL);
        D3drm_SetFrameOrientation(
            g_app_state.garden_light_frame, NULL, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 1.0f);
        D3drm_SetSceneLightRGB(0.6f, 0.6f, 0.6f);

        g_app_state.scene_fog_active = 1;
        g_app_state.camera_follow_active = 0;
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        g_render_ctx.viewport->lpVtbl->SetBack(g_render_ctx.viewport, 6000.0f);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogColor(
            g_render_ctx.scene_frame, M_COLOR_FOG_GARDEN);
        g_render_ctx.scene_frame->lpVtbl->SetSceneFogParams(
            g_render_ctx.scene_frame, 280.0f, 320.0f, 1.0f);

        Story_GardenMovieTick(NULL, -1.0f);
        App_StartMovieOverlay("Garden", Story_GardenMovieTick);
        Audio_FormatBgmTrackPath(12, 0U, 1U);

        g_app_state.saved_zone_id = g_dungeon_state.current_area;
        g_app_state.saved_subzone_id = g_dungeon_state.current_floor;
        g_dungeon_state.current_area = 99;
        g_dungeon_state.current_floor = 99;
        Ui_DrawShadowedGdiText(g_app_state.saved_subzone_id, "tower", 0, "");
        return 0;
    }

    if (event_code == STORY_EVT_CLOSE) {
        D3drm_DetachAndReleaseFrame(&g_app_state.garden_light_frame);
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_app_state.saved_zone_id;
        g_dungeon_state.current_floor = g_app_state.saved_subzone_id;
        g_dungeon_state.current_area++;
        Dungeon_LoadStage(Dungeon_GetStageFloorIndex(3, 1));
        return 0;
    }

    return 1;
}

f32 Story_GardenMovieTick(void *stream_ptr, f32 progress)
{
    MidgardAviStream *avi = stream_ptr;
    f32 prev = g_app_state.garden_elapsed_s;

    if (avi != NULL) {
        if (prev < 0.0f && 0.0f <= progress) {
            Story_ApplyGardenCameraPreset(0);
            D3drm_SetFramePosition(g_player_actor.root_frame, g_render_ctx.camera_frame, 0.0f, 0.0f, -100.0f);
            D3drm_SetFramePosition(g_companion_actor.root_frame, g_render_ctx.camera_frame, 0.0f, 0.0f, -100.0f);
            Audio_SetBgmPause(0U);
        }

        if (prev < 240.0f && 240.0f <= progress) {
            Story_ApplyGardenCameraPreset(0);
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0031415927f);
            D3drm_SetFrameVelocity(
                g_player_actor.root_frame, g_player_actor.root_frame, 0.04f, 0.0f, 0.0f, 1);
        }
        if (prev < 320.0f && 320.0f <= progress) {
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0013962634f);
        }
        if (prev < 360.0f && 360.0f <= progress) {
            D3drm_SetFrameRotation(
                g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, -0.0006981317f);
        }
        if (prev < 380.0f && 380.0f <= progress) {
            D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        }

        if (240.0f <= progress && progress < 420.0f) {
            Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        }
        if (240.0f <= progress && progress < 840.0f) {
            D3drm_SetFramePosition(
                g_companion_actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, -20.0f);
            D3drm_LookAtFrame(g_companion_actor.root_frame, g_player_actor.root_frame, NULL);
        }

        if (prev < 420.0f && 420.0f <= progress) {
            Story_ApplyGardenCameraPreset(1);
            Combat_InitEncounterState(&g_player_actor, 1, 0.0f);
            Combat_InitEncounterState(&g_companion_actor, 4, 0.0f);
            D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.08f, 0);
        }

        if (prev < 710.0f && 710.0f <= progress) {
            Story_ApplyGardenCameraPreset(2);
            g_app_state.saved_ambient_flag_0 = g_player_actor.body_visible_flag;
            g_app_state.saved_ambient_flag_1 = g_companion_actor.body_visible_flag;
            g_companion_actor.body_visible_flag = 0U;
            g_player_actor.body_visible_flag = 0U;
            Combat_InitEncounterState(&g_player_actor, 1, 0.0f);
            Combat_InitEncounterState(&g_companion_actor, 4, 0.0f);
        }

        if (prev < 780.0f && 780.0f <= progress) {
            Story_ApplyGardenCameraPreset(3);
            g_player_actor.body_visible_flag = g_app_state.saved_ambient_flag_0;
            g_companion_actor.body_visible_flag = g_app_state.saved_ambient_flag_1;
            Combat_InitEncounterState(&g_player_actor, 1, 0.0f);
            Combat_InitEncounterState(&g_companion_actor, 4, 0.0f);
            D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.08f, 0);
        }

        if (prev < 840.0f && 840.0f <= progress) {
            g_companion_actor.active_spell_id = 3;
            D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.05f, 0);
        }
        if (prev < 842.0f && 842.0f <= progress) {
            g_dungeon_state.cutscene_dragon_part_state = 6;
        }

        if ((prev < 630.0f && 630.0f <= progress) || (prev < 990.0f && 990.0f <= progress)) {
            D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f);
            D3drm_SetFramePosition(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f);
            D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
            D3drm_SetFrameVelocity(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
        }

        if ((f32)avi->total_frames < progress) {
            App_StopMovieOverlay();
            g_app_state.garden_cutscene_done = 1;
            progress = -1.0f;
        }
    }

    g_app_state.garden_elapsed_s = progress;
    return progress;
}

void Story_ApplyGardenCameraPreset(s32 preset_index)
{
    const f32 *c = g_garden_cam_presets[preset_index];

    D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    D3drm_SetFrameVelocity(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFrameRotation(g_player_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    D3drm_SetFramePosition(g_player_actor.root_frame, NULL, 0.0f, 8000.0f, 0.0f);
    D3drm_SetFrameOrientation(g_player_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    D3drm_SetFrameVelocity(g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFrameRotation(g_companion_actor.root_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
    D3drm_SetFramePosition(g_companion_actor.root_frame, NULL, 0.0f, 8000.0f, -10.0f);
    D3drm_SetFrameOrientation(
        g_companion_actor.root_frame, NULL, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
    D3drm_SetFrameVelocity(g_render_ctx.camera_frame, NULL, 0.0f, 0.0f, 0.0f, 0);
    D3drm_SetFramePosition(g_render_ctx.camera_frame, g_player_actor.root_frame, c[0], c[1], c[2]);
    D3drm_SetFrameOrientation(
        g_render_ctx.camera_frame, g_player_actor.root_frame,
        c[3], c[4], c[5], c[6], c[7], c[8]);
}

void Story_StartPuppyCutscene(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Story_PuppyCutsceneRender;
    cfg.event_cb = Story_PuppyCutsceneEvent;
    Audio_StopBgm();
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Story_PuppyCutsceneRender(MidgardMenuWindow *menu, f32 delta_time)
{
    s32 idx;

    menu->text_fade_timer += delta_time;
    switch (menu->selected_index) {
    case 0:
        idx = Story_FindFirstActiveActor();
        if (idx != STORY_NUM_STAGE_ACTORS) {
            MidgardStageActor *actor = &g_dungeon_state.stage_actors[idx];
            g_app_state.active_puppy_actor = actor;
            Player_AttachWeaponEffects();
            D3drm_SetFramePosition(g_player_actor.root_frame, g_player_actor.root_frame, 0.0f, 0.0f, 100.0f);
            Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
            g_app_state.camera_offset.x = 0.0f;
            g_app_state.camera_offset.y = 0.0f;
            g_app_state.camera_offset.z = -30.0f;
            g_app_state.camera_smooth_frames = 30;
            D3drm_SetFrameOrientation(
                g_render_ctx.camera_frame, g_player_actor.root_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            D3drm_SetFramePosition(actor->frame, g_player_actor.root_frame, 0.0f, 0.0f, -20.0f);
            D3drm_SetFrameOrientation(
                actor->frame, g_player_actor.root_frame, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            D3drm_SetFrameRotation(actor->frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
            Combat_InitEncounterState(&actor->anim_state, 0, 0.0f);
            g_app_state.scene_fog_active = 1;
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
        break;
    case 1:
        if (menu->text_fade_timer >= 400.0f) {
            if (g_dsound_state.sfx_volume_pct != 0) {
                const char *wav = Vfs_FormatAssetPath(MIDGARD_ASSET_WAVE, "puppy");
                Audio_StartPollTimer(wav, g_dsound_state.sfx_volume_pct, NULL, NULL);
            }
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
        break;
    case 2:
        if (menu->text_fade_timer >= 100.0f) {
            Combat_InitEncounterState(&g_player_actor, 10, 0.0f);
            g_player_actor.root_frame->lpVtbl->AddRotation(
                g_player_actor.root_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 3.1415927f);
            g_render_ctx.camera_frame->lpVtbl->AddRotation(
                g_render_ctx.camera_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 2.7925267f);
            g_app_state.camera_offset.z = -50.0f;
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
        break;
    case 3:
        if (g_player_actor.attack_timer == 0) {
            Audio_SetBgmPause(0U);
            menu->selected_index++;
        }
        break;
    case 4:
        if (menu->text_fade_timer >= 200.0f) {
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
        break;
    case 5:
        D3drm_SetFrameOrientation(
            g_render_ctx.camera_frame, g_player_actor.root_frame,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        g_app_state.camera_smooth_frames = 30;
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        GameMenu_CloseAll();
        break;
    default:
        break;
    }
    return 1;
}

s32 Story_PuppyCutsceneEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        menu->selected_index = 0;
        menu->hidden = 1;
        Audio_FormatBgmTrackPath(11, 1U, 0U);
        g_app_state.saved_zone_id = g_dungeon_state.current_area;
        g_app_state.saved_subzone_id = g_dungeon_state.current_floor;
        g_dungeon_state.current_area = 99;
        g_dungeon_state.current_floor = 99;
        return 0;
    }
    if (event_code == STORY_EVT_CLOSE) {
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_app_state.saved_zone_id;
        g_dungeon_state.current_floor = g_app_state.saved_subzone_id;
        return 0;
    }
    return 1;
}

void Story_StartTowerCutscene(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Story_TowerCutsceneRender;
    cfg.event_cb = Story_TowerCutsceneEvent;
    Audio_StopBgm();
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Story_TowerCutsceneRender(MidgardMenuWindow *menu, f32 delta_time)
{
    MidgardVec3f dir;
    MidgardVec3f up;
    s32 idx;

    menu->text_fade_timer += delta_time;
    if (menu->selected_index == 0) {
        idx = Story_FindFirstActiveActor();
        if (idx != STORY_NUM_STAGE_ACTORS) {
            MidgardStageActor *actor = &g_dungeon_state.stage_actors[idx];
            g_app_state.active_tower_actor = actor;
            Player_AttachWeaponEffects();
            D3drm_SetFramePosition(actor->frame, NULL, 0.0f, 8000.0f, 0.0f);
            Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
            g_app_state.camera_offset.x = 0.0f;
            g_app_state.camera_offset.y = 10.0f;
            g_app_state.camera_offset.z = -100.0f;
            g_app_state.camera_smooth_frames = 1;
            D3drm_SetFrameOrientation(
                g_render_ctx.camera_frame, g_player_actor.root_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            g_render_ctx.camera_frame->lpVtbl->AddRotation(
                g_render_ctx.camera_frame, M_D3DRMCOMBINE_BEFORE, 0.0f, 1.0f, 0.0f, 0.7853982f);
            D3drm_SetFrameRotation(
                g_render_ctx.camera_frame, NULL, 0.0f, 1.0f, 0.0f, 0.00034906584f);
            g_app_state.scene_fog_active = 1;
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
    } else if (menu->selected_index == 1) {
        if (menu->text_fade_timer >= 400.0f) {
            D3drm_SetFrameOrientation(
                g_render_ctx.camera_frame, g_player_actor.root_frame,
                0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
            g_render_ctx.camera_frame->lpVtbl->AddRotation(
                g_render_ctx.camera_frame, M_D3DRMCOMBINE_BEFORE, 1.0f, 0.0f, 0.0f, 0.6981317f);
            D3drm_SetFrameRotation(
                g_render_ctx.camera_frame, NULL, 0.0f, 1.0f, 0.0f, 0.00034906584f);
            g_app_state.camera_offset.z = -200.0f;
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
        }
    } else if (menu->selected_index == 2 && menu->text_fade_timer >= 600.0f) {
        MidgardStageActor *actor = g_app_state.active_tower_actor;
        Audio_SetBgmPause(0U);
        D3drm_SetFramePosition(actor->frame, g_player_actor.root_frame, 0.0f, 0.0f, 1000.0f);
        D3drm_LookAtFrame(actor->frame, g_player_actor.root_frame, NULL);
        g_app_state.camera_smooth_frames = 30;
        D3drm_SetFrameOrientation(
            g_render_ctx.camera_frame, g_player_actor.root_frame,
            0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f);
        g_render_ctx.camera_frame->lpVtbl->AddRotation(
            g_render_ctx.camera_frame, M_D3DRMCOMBINE_BEFORE, 1.0f, 0.0f, 0.0f, -0.17453292f);
        D3drm_GetFrameOrientation(g_render_ctx.camera_frame, g_player_actor.root_frame, &dir, &up);
        D3drm_SetFrameRotation(g_render_ctx.camera_frame, NULL, 0.0f, 1.0f, 0.0f, 0.0f);
        g_app_state.camera_offset.y = 0.0f;
        g_app_state.camera_offset.z = -50.0f;
        GameMenu_CloseAll();
    }
    return 1;
}

s32 Story_TowerCutsceneEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        menu->selected_index = 0;
        menu->hidden = 1;
        Audio_FormatBgmTrackPath(16, 1U, 0U);
        g_app_state.saved_tower_zone_id = g_dungeon_state.current_area;
        g_app_state.saved_tower_subzone_id = g_dungeon_state.current_floor;
        g_dungeon_state.current_area = 99;
        g_dungeon_state.current_floor = 99;
        return 0;
    }
    if (event_code == STORY_EVT_CLOSE) {
        g_app_state.scene_fog_active = 0;
        g_dungeon_state.current_area = g_app_state.saved_tower_zone_id;
        g_dungeon_state.current_floor = g_app_state.saved_tower_subzone_id;
        return 0;
    }
    return 1;
}

void Story_StartFinalBossIntro(s32 *active_flag_out)
{
    MidgardMenuWindow cfg;

    memset(&cfg, 0, sizeof(cfg));
    cfg.style = 1;
    cfg.item_count = 1;
    cfg.visible_rows = 1;
    cfg.render_cb = Story_FinalBossIntroRender;
    cfg.event_cb = Story_FinalBossIntroEvent;
    GameMenu_Push(&cfg, active_flag_out, NULL);
}

s32 Story_FinalBossIntroRender(MidgardMenuWindow *menu, f32 delta_time)
{
    s32 idx;

    menu->text_fade_timer += delta_time;
    if (menu->selected_index == 0) {
        idx = Story_FindFirstActiveActor();
        g_app_state.active_boss_actor = &g_dungeon_state.stage_actors[idx];
        Combat_InitEncounterState(&g_player_actor, 0, 0.0f);
        Combat_InitEncounterState(&g_player_actor, 45, 0.0f);
        D3drm_SetFrameVelocity(g_app_state.active_boss_actor->frame, NULL, 0.0f, 0.1f, 0.0f, 0);
        g_app_state.camera_smooth_frames = 4000;
        g_app_state.camera_offset.z = 10.0f;
        g_app_state.scene_fog_active = 1;
        menu->selected_index++;
    } else if (menu->selected_index == 1) {
        D3drm_SetFramePosition(
            g_render_ctx.camera_frame, g_app_state.active_boss_actor->subframe,
            0.0f, 0.0f, 0.0f);
        if (g_app_state.active_boss_actor->ready_flag != 0) {
            menu->selected_index++;
            menu->text_fade_timer = 0.0f;
            g_app_state.camera_smooth_frames = 30;
            g_app_state.camera_offset.z = -50.0f;
            Dungeon_ClearFloorProps();
            GameMenu_CloseAll();
        }
    }
    return 1;
}

s32 Story_FinalBossIntroEvent(MidgardMenuWindow *menu, s32 event_code)
{
    if (event_code == 0) {
        menu->selected_index = 0;
        menu->hidden = 1;
        Player_AttachWeaponEffects();
        Audio_StopBgm();
        g_app_state.saved_zone_id = g_dungeon_state.current_area;
        g_app_state.saved_subzone_id = g_dungeon_state.current_floor;
        g_dungeon_state.current_area = 99;
        g_dungeon_state.current_floor = 99;
        return 0;
    }
    if (event_code == STORY_EVT_CLOSE) {
        g_app_state.scene_fog_active = 0;
        g_app_state.camera_follow_active = 1;
        g_dungeon_state.current_area = g_app_state.saved_zone_id;
        g_dungeon_state.current_floor = g_app_state.saved_subzone_id;
        Story_StartEndingCutscene(NULL);
        return 0;
    }
    return 1;
}
