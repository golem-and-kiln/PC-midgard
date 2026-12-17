#ifndef MIDGARD_TYPES_UI_H
#define MIDGARD_TYPES_UI_H

/* =========================================================================
 * HUD Overlays, Menu Windows, Setup Dialogs & Font State
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef struct MidgardGdiFontCache {
    M_HFONT font_small;
    M_HFONT font_medium;
    M_HFONT font_large;
    M_LOGFONTA ui_logfont;
    M_LOGFONTA heading_logfont;
    M_COLORREF text_color;
    M_COLORREF shadow_color;
    s32 line_height;
    char cached_overlay_label[256];
} MidgardGdiFontCache;

typedef struct MidgardHudState {
    s32 show_fps;
    s32 show_minimap;
    s32 show_status_bar;
    s32 active_dialog_mode;
    s32 backdrop_enabled;
    s32 cursor_index;
    s32 confirm_selection;
    s32 prompt_timer;
    f32 current_fps;
    u32 last_fps_tick;
    u32 frame_counter;
    M_RECT message_rect;
    char message_text[512];
    M_IDirectDrawSurface *backdrop_surface;
    s32 backdrop_width;
    s32 backdrop_height;
    s32 sky_enabled;
    M_IDirect3DRMShadow *shadow_visual;
    char backdrop_path[64];
} MidgardHudState;

typedef struct MidgardDriverPreset {
    const char *name;
    s32 allow_dither;
    s32 allow_filter;
    s32 allow_fog;
    s32 allow_alpha;
} MidgardDriverPreset;

typedef struct MidgardJoyButtonConfig {
    const char *reg_key;
    s32 combo_ctrl_id;
    s32 icon_ctrl_id;
    s32 button_num;
} MidgardJoyButtonConfig;

typedef struct MidgardMenuWindow {
    s32 style;
    s32 x;
    s32 y;
    s32 width;
    s32 row_height;
    s32 item_count;
    s32 visible_rows;
    u32 highlight_color;
    const char **labels;
    s32 (*render_cb)(struct MidgardMenuWindow *menu, f32 delta_time);
    s32 (*event_cb)(struct MidgardMenuWindow *menu, s32 event_code);
    void *user_data;
    s32 selected_index;
    s32 scroll_offset;
    s32 hidden;
    s32 *active_flag_out;
    s32 *result_out;
    s32 repeat_started;
    f32 text_fade_timer;
    f32 highlight_pulse_deg;
    s32 prev_right_hold;
    s32 prev_left_hold;
    u32 joy_btn_mask;
    u32 confirm_hold;
    u32 cancel_hold;
    void *list_data;
    s32 user_tag;
} MidgardMenuWindow;

typedef struct MidgardSetupDisplayDevice {
    M_GUID *guid_ptr;
    s32 is_primary;
    u32 dd_flags;
    M_D3DDEVICEDESC d3d_desc;
    char driver_name[128];
    char device_name[128];
} MidgardSetupDisplayDevice;

typedef struct MidgardSetupDisplayMode {
    s32 enabled;
    s32 width;
    s32 height;
    s32 bpp;
    char label[84];
} MidgardSetupDisplayMode;

typedef struct MidgardSetupSoundDevice {
    M_GUID *guid_ptr;
    u8 caps_raw[96];
    char name[132];
} MidgardSetupSoundDevice;

typedef struct MidgardSetupJoyInfo {
    M_GUID guid_instance;
    char product_name[80];
    u32 caps_raw[11];
} MidgardSetupJoyInfo;

typedef struct MidgardSetupDialogState {
    s32 selected_preset;
    s32 no_dither;
    s32 no_filter;
    s32 no_fog;
    s32 no_alpha;
    s32 window_mode;
    s32 width;
    s32 height;
    s32 bpp;
    s32 listener_pos;
    s32 music_device;
    s32 sound_volume;
    s32 music_volume;
    s32 speaker_type;
    s32 eax_flag;
    s32 display_dev_count;
    s32 selected_display_dev;
    MidgardSetupDisplayDevice display_devs[8];
    s32 mode_count;
    s32 selected_mode;
    MidgardSetupDisplayMode modes[80];
    s32 sound_dev_count;
    s32 selected_sound_dev;
    MidgardSetupSoundDevice sound_devs[8];
    s32 joy_count;
    s32 selected_joy;
    MidgardSetupJoyInfo joys[16];
    M_HWND active_page_hwnd;
    s32 active_tab;
    s32 close_action;
    s32 demo_tick;
    s32 assign_btn_slot;
    M_IDirectSoundBuffer *test_sfx_buf;
    M_IDirectSound3DBuffer *test_sfx_3d[4];
    M_IDirectSound3DListener *test_listener;
    char empty_sound_name[4];
    char empty_joy_name[4];
} MidgardSetupDialogState;

typedef struct MidgardSetupConfig {
    s32 driver_index;
    s32 width;
    s32 height;
    s32 bpp;
    s32 fullscreen;
    s32 dither;
    s32 filter;
    s32 alpha;
    s32 fog;
    s32 sound_enabled;
    s32 music_device;
    s32 joystick_index;
    s32 key_bindings[16];
    s32 joy_bindings[16];
    char driver_name[128];
    char sound_driver_name[128];
} MidgardSetupConfig;

#define MIDGARD_PROJECTILE_PARTICLE_COUNT 40

typedef struct MidgardProjectilePreset {
    s32 style;
    u32 primary_color;
    u32 secondary_color;
    s32 reserved_0c;
    f32 speed_min;
    f32 speed_max;
    f32 spread;
    f32 reserved_1c;
    s32 turn_rate;
} MidgardProjectilePreset;

typedef struct MidgardProjectileParticle {
    s32 visual_kind;
    MidgardVec3f pos;
    f32 scale_x;
    f32 scale_y;
    f32 rotation;
    u32 color_inner;
    u32 color_outer;
    s32 dead_flag;
    f32 alpha;
} MidgardProjectileParticle;

typedef struct MidgardProjectileSoundSpec {
    s32 reserved_00[9];         /* +0x00..+0x20 */
    f32 min_distance;           /* +0x24 */
    f32 max_distance;           /* +0x28 */
    s32 reserved_2c[2];         /* +0x2C..+0x30 */
    u32 preset_index;           /* +0x34 */
} MidgardProjectileSoundSpec;

typedef struct MidgardProjectilePayload {
    MidgardProjectileSoundSpec *spec;   /* +0x00 */
    M_IDirect3DRMFrame *owner_frame;    /* +0x04 */
    s32 reserved_08[4];                 /* +0x08..+0x14 */
    M_IDirectSoundBuffer *sound_loop;   /* +0x18 */
    M_IDirectSoundBuffer *sound_impact; /* +0x1C */
    M_IDirectSound3DBuffer *ds3d_buf;   /* +0x20 */
    s32 reserved_24[4];                 /* +0x24..+0x30 */
} MidgardProjectilePayload;

typedef struct MidgardProjectileState {
    s32 style;                  /* +0x00 */
    void *caster_actor;         /* +0x04 */
    void *target_actor;         /* +0x08 */
    f32 hit_param;              /* +0x0C */
    MidgardProjectilePayload payload; /* +0x10..+0x40 (copied from 0x34 bytes, frame stored at payload.owner_frame) */
    f32 min_speed;              /* +0x44 */
    f32 max_speed;              /* +0x48 */
    f32 reserved_4c;            /* +0x4C */
    f32 turn_rate;              /* +0x50 */
    u32 step_counter;           /* +0x54 */
    MidgardVec3f vel;           /* +0x58..+0x60 */
    f32 move_accum;             /* +0x64 */
    M_IDirect3DRMLight *light;  /* +0x68 */
    M_IDirect3DRMFrame *active_frame; /* +0x6C */
    f32 reserved_70[3];         /* +0x70..+0x78 */
    f32 spread;                 /* +0x7C */
    s32 reserved_80[2];         /* +0x80..+0x84 */
    u32 primary_color;          /* +0x88 */
    u32 secondary_color;        /* +0x8C */
    s32 reserved_90;            /* +0x90 */
    MidgardProjectileParticle particles[MIDGARD_PROJECTILE_PARTICLE_COUNT]; /* +0x94 */
    MidgardVec3f particle_vel[MIDGARD_PROJECTILE_PARTICLE_COUNT];           /* +0x6D4 */
    f32 particle_life[MIDGARD_PROJECTILE_PARTICLE_COUNT];                   /* +0x8B4 */
} MidgardProjectileState;

typedef struct MidgardBillboardSprite {
    MidgardVec3f world_pos;
    s32 offset_x;
    s32 offset_y;
    M_RECT dst_rect;
    M_IDirectDrawSurface *surface;
    M_IDirect3DRMFrame **frame_ref;
} MidgardBillboardSprite;

typedef struct MidgardTrailBeam {
    void *caster_actor;
    void *source_actor;
    void *hit_ctx;
    MidgardVec3f pos;
    f32 reserved_18;
    f32 timer_s;
} MidgardTrailBeam;

#endif /* MIDGARD_TYPES_UI_H */
