#ifndef MIDGARD_TYPES_APP_H
#define MIDGARD_TYPES_APP_H

/* =========================================================================
 * Top-Level Midgard Application Lifecycle & Game Mode State Machine
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef enum MidgardGameMode {
    MIDGARD_MODE_BOOT = 0,
    MIDGARD_MODE_TITLE = 1,
    MIDGARD_MODE_CHAR_CREATE = 2,
    MIDGARD_MODE_TOWN = 3,
    MIDGARD_MODE_DUNGEON = 4,
    MIDGARD_MODE_INN = 5,
    MIDGARD_MODE_SHOP = 6,
    MIDGARD_MODE_TEMPLE = 7,
    MIDGARD_MODE_CUTSCENE = 8,
    MIDGARD_MODE_ENDING = 9,
    MIDGARD_MODE_CREDITS = 10
} MidgardGameMode;

typedef struct MidgardAppState {
    M_HINSTANCE hinst;
    M_HWND main_hwnd;
    M_HACCEL accel_table;
    M_HMENU main_menu;
    s32 cmd_show;
    s32 is_running;
    s32 is_active;
    s32 is_paused;
    s32 window_mode_switch;
    MidgardGameMode game_mode;
    MidgardGameMode next_game_mode;
    u32 frame_time_ms;
    u32 prev_tick_ms;
    u32 delta_ms;
    s32 frame_ticks;
    s32 title_phase;
    s32 story_progress;
    s32 safety_complete;
    char window_title[128];
    s32 argc;
    char **argv;
    s32 window_width;
    s32 window_height;
    s32 title_menu_active;
    s32 single_step_mode;
    s32 is_quitting;
    s32 debug_fps_overlay;
    s32 capture_frames;
    s32 speed_divisor;
    s32 eax_enabled;
    s32 eax_supported;
    s32 eax_global_flag;
    s32 scene_fog_active;
    s32 listener_on_player;
    s32 initial_dungeon_stage;
    s32 menu_close_guard;
    s32 quit_confirm_result;
    s32 title_menu_result;
    s32 restore_menu_result;
    s32 options_menu_result;
    s32 game_menu_open;
    s32 camera_smooth_frames;
    s32 camera_follow_active;
    MidgardVec3f camera_offset;
    M_IDirect3DRMFrame *player_cam_frame;
    MidgardVec3f camera_dir;
    MidgardVec3f camera_up;
    char cheat_input_buf[80];
    f32 movie_progress;
    f32 (*movie_tick_cb)(void *stream, f32 progress);
    f32 ending_elapsed_s;
    f32 garden_elapsed_s;
    u32 restore_prompt_start_ms;
    s32 ending_cutscene_done;
    s32 garden_cutscene_done;
    M_IDirect3DRMFrame *ending_light_frame;
    M_IDirect3DRMFrame *garden_light_frame;
    M_IDirect3DRMFrame *cutscene_actor_0;
    M_IDirect3DRMFrame *cutscene_actor_1;
    s32 saved_zone_id;
    s32 saved_subzone_id;
    s32 saved_tower_zone_id;
    s32 saved_tower_subzone_id;
    s32 saved_ending_zone_id;
    s32 saved_ending_subzone_id;
    u32 saved_ambient_flag_0;
    u32 saved_ambient_flag_1;
    M_IDirect3DRMFrame *ending_dragon_frame;
    M_IDirect3DRMFrame *garden_companion_frame;
    M_IDirect3DRMFrame *tower_dragon_frame;
    MidgardStageActor *active_puppy_actor;
    MidgardStageActor *active_tower_actor;
    MidgardStageActor *active_boss_actor;
    void *title_menu_sprite;
    s32 title_sprite_ready;
    s32 title_sprite_flag;
    s32 story_line_index;
    s32 tower_trigger_flag;
    s32 ending_trigger_flag;
    s32 garden_trigger_flag;
    s32 char_create_prof;
    s32 char_create_gender;
    char char_create_name[32];
    s32 char_create_caret_tick;
    s32 char_create_active_step;
    s32 char_create_result;
    s32 overwrite_confirm_active;
    s32 overwrite_confirm_result;
    s32 load_confirm_active;
    s32 load_confirm_result;
    s32 credits_active;
    f32 credits_scroll_y;
    s32 opening_active;
    s32 opening_phase;
    f32 opening_elapsed_s;
    s32 gameover_active;
    f32 gameover_elapsed_s;
    s32 menu_nav_up_hold;
    s32 menu_nav_down_hold;
    s32 menu_nav_dir;
    s32 menu_repeat_ms;
    s32 save_summary_valid;
    char save_summary_text[64];
} MidgardAppState;

#endif /* MIDGARD_TYPES_APP_H */
