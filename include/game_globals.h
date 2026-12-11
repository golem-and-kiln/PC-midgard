#ifndef MIDGARD_GAME_GLOBALS_H
#define MIDGARD_GAME_GLOBALS_H

/* =========================================================================
 * Canonical Shared Globals Across All Midgard Subsystems
 * ========================================================================= */

#include "common.h"
#include "types/math.h"
#include "types/win32_dx.h"
#include "types/render.h"
#include "types/audio.h"
#include "types/input.h"
#include "types/video.h"
#include "types/vfs.h"
#include "types/player.h"
#include "types/item.h"
#include "types/combat.h"
#include "types/dungeon.h"
#include "types/actor.h"
#include "types/ui.h"
#include "types/town.h"
#include "types/app.h"

extern MidgardAppState g_app_state;
extern MidgardRenderContext g_render_ctx;
extern MidgardDirectSoundState g_dsound_state;
extern MidgardBgmState g_bgm_state;
extern MidgardInputState g_input_state;
extern MidgardVfsState g_vfs_state;
extern MidgardPlayerStats g_player_stats;
extern MidgardPlayerActor g_player_actor;
extern MidgardPlayerActor g_companion_actor;
extern MidgardItemDef g_item_defs[256];
extern MidgardItemSlot g_inventory_slots[MIDGARD_MAX_INVENTORY_SLOTS];
extern MidgardItemSlot g_storage_slots[MIDGARD_MAX_STORAGE_SLOTS];
extern MidgardShopState g_shop_state;
extern MidgardEnemyTemplate g_enemy_templates[128];
extern MidgardEnemyInstance g_active_enemies[MIDGARD_MAX_ACTIVE_ENEMIES];
extern MidgardStatusRecord g_status_table[100];
extern MidgardCombatSummary g_combat_summary;
extern MidgardDungeonState g_dungeon_state;
extern MidgardNpcActor g_town_npcs[64];
extern MidgardSpellEffect g_spell_effects[128];
extern MidgardGdiFontCache g_font_cache;
extern MidgardHudState g_hud_state;
extern MidgardSetupConfig g_setup_config;
extern MidgardSurfaceEntry g_surface_pool[64];
extern MidgardAviStream g_avi_overlay;
extern MidgardMenuWindow g_menu_stack[10];
extern s32 g_menu_depth;
extern MidgardSetupDialogState g_setup_dlg;
extern M_IDirect3DRMTexture *g_billboard_textures[4];
extern const s32 g_billboard_sizes[4];
extern const u32 g_billboard_colorkeys[4];
extern void *g_d3d_fx_device;
extern void *g_effect_mesh_builder;
extern char *g_system_status_strs[64];
extern u32 g_joy_button_masks[6];
extern const s32 g_speaker_ids[5];
extern const char *g_speaker_names[5];
extern const s32 g_demo_bgm_tracks[2];
extern const MidgardDriverPreset g_driver_presets[13];
extern MidgardJoyButtonConfig g_joy_button_cfgs[6];
extern const M_LOGFONTA g_logfont_times;
extern const M_LOGFONTA g_logfont_mincho;
extern const M_LOGFONTA g_logfont_gothic;
extern const M_LOGFONTA g_logfont_arial_black;
extern const M_LOGFONTA g_logfont_italic;
extern const char *g_profession_names[5];
extern const char *g_skill_names[MIDGARD_SKILL_COUNT];
extern const s32 g_skill_mp_costs[MIDGARD_SKILL_COUNT];
extern const s32 g_class_model_ids[5];
extern const u16 g_class_equip_masks[17];
extern const MidgardEquipUiSlot g_equip_ui_slots[26];
extern const char *g_town_dialogue_strs[59];
extern MidgardCharClassDef *g_character_classes;
extern s32 g_character_class_count;
extern MidgardAnmCacheEntry g_anim_file_cache[MIDGARD_ANM_CACHE_COUNT];
extern MidgardSfxCacheEntry g_sfx_cache[MIDGARD_SFX_CACHE_COUNT];
extern u32 g_actor_id_counter;
extern s32 g_player_pause_menu_result;
extern s32 g_shadow_quality_mode;
extern s32 g_sfx_volume_enabled;
extern s32 g_combat_cheat_mode;
extern s32 g_enemy_hud_max_hp;
extern s32 g_enemy_hud_hp;
extern f32 g_enemy_hud_timer;
extern void *g_player_pending_hit_ctx;
extern s32 g_player_hit_step_done;
extern f32 g_player_saved_anim_phase;
extern MidgardItemSlot g_pending_pickup_item;
extern const char *g_credits_lines[112];
extern M_IDirectDrawSurface *g_credits_images[16];
extern M_IDirectDrawSurface *g_title_backdrop_surface;
extern MidgardPlayerActor g_town_npc_actor;
extern MidgardTownSceneState g_town_state;
extern const MidgardTownObjectDef g_town_objects[MIDGARD_TOWN_OBJECT_COUNT];
extern const char *g_town_ground_tex[4];
extern const char *g_town_tree_bmps[4];
extern const u8 g_town_tree_map[MIDGARD_TOWN_MAP_DIM][MIDGARD_TOWN_MAP_DIM];
extern const MidgardTownInterior g_town_interiors[MIDGARD_TOWN_INTERIOR_COUNT];
extern const MidgardTownCollisionQuad g_town_interior_quads[MIDGARD_TOWN_INTERIOR_COUNT][20];
extern char g_loading_bg_name[64];
extern const f32 g_ending_cam_presets[7][9];
extern const f32 g_garden_cam_presets[4][9];
extern s32 g_play_timer_slots[16];

extern const M_GUID M_IID_IKsPropertySet;
extern const M_GUID M_IID_IDirectSound3DBuffer;
extern const M_GUID M_IID_IDirectSound3DListener;
extern const M_GUID M_GUID_DS3D_PROPSET_A;
extern const M_GUID M_GUID_DS3D_PROPSET_B;
extern const M_GUID M_IID_IDirectInputDevice2A;
extern const M_GUID M_GUID_SysKeyboard;
extern const M_GUID M_GUID_XAxis;
extern const M_GUID M_GUID_YAxis;
extern const M_GUID M_GUID_ZAxis;
extern const M_GUID M_GUID_RxAxis;
extern const M_GUID M_GUID_RyAxis;
extern const M_GUID M_GUID_RzAxis;
extern const M_GUID M_GUID_Slider;
extern const M_GUID M_GUID_Button;
extern const M_GUID M_GUID_POV;
extern const M_GUID M_IID_IDirectDraw4;
extern const M_GUID M_IID_IDirect3D2;
extern const M_GUID M_IID_IDirect3DRM2;
extern const M_GUID M_IID_IDirect3DRM3;
extern const M_GUID M_IID_IDirect3DRMMeshBuilder2;
extern const M_GUID M_IID_IDirectDrawSurface2;
extern const M_GUID M_IID_IDirect3DTexture2;
extern const char g_c_di_df_keyboard_tag;
extern const char g_c_di_df_joystick_tag;

extern s32 g_item_def_count;
extern s32 g_enemy_template_count;
extern s32 g_status_record_count;
extern s32 g_active_menu_page;
extern s32 g_loading_progress;
extern s32 g_camera_mode;
extern f32 g_camera_distance;
extern f32 g_camera_pitch;
extern f32 g_camera_yaw;
extern MidgardVec3f g_camera_eye;
extern MidgardVec3f g_camera_target;
extern char g_registry_root_buf[260];
extern char g_loading_label[64];

extern MidgardDungeonIdxState g_dungeon_idx;
extern MidgardDungeonMobSpawn g_dungeon_mobs[MIDGARD_MAX_MOB_SPAWNS];
extern s32 g_dungeon_mob_count;
extern s32 g_mob_template_clone_counts[MIDGARD_MAX_MOB_SPAWNS];
extern s32 g_total_mob_clones;
extern MidgardPlayerActor g_mob_actor_cache[32][20];
extern s32 g_mob_actor_in_use[32][20];
extern MidgardDynamicCollider g_dynamic_colliders[MIDGARD_MAX_COLLIDERS];
extern MidgardGroundDrop g_ground_drops[MIDGARD_MAX_GROUND_DROPS];
extern M_IDirect3DRMTexture *g_current_build_texture;
extern M_IDirect3DRMTexture *g_prop_textures[64];
extern const s32 g_cube_face_indices[6][4];
extern const f32 g_cube_wall_uvs[5][4][2];
extern const MidgardDungeonZoneDef g_dungeon_zones[15];
extern const MidgardDungeonFloorDef g_dungeon_floors[34];
extern const MidgardMonsterTemplateDef g_monster_templates[31];

extern M_HGLOBAL g_automap_mem_handle;
extern void *g_automap_verts_ptr;
extern s32 g_automap_tile_px;
extern M_RECT g_automap_rect;
extern M_IDirect3DRMFrame *g_prop_bounds_frame;
extern M_IDirect3DRMFrame *g_room_light_frame;
extern M_IDirect3DRMMeshBuilder *g_room_sector_meshes[100];
extern s32 g_active_sector_index;
extern u32 g_map_hit_door_flag;

extern const M_GUID M_IID_IDirect3DViewport2;
extern s32 g_automap_draw_flag;
extern s32 g_automap_pulse_alpha;
extern s32 g_automap_pulse_step;
extern s32 g_automap_vertex_count;
extern M_IDirect3DRMFrame *g_automap_proj_frame;
extern M_IDirect3DMaterial2 *g_d3d_fx_material;
extern u32 g_d3d_fx_material_handle;
extern s32 g_d3d_alpha_blend_mode;
extern MidgardD3dTextureHolder g_sprite_tex_holders[16];
extern s32 g_sprite_tex_refcounts[16];
extern s32 g_boss_knockback_active;

#endif /* MIDGARD_GAME_GLOBALS_H */
