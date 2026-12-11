#ifndef MIDGARD_TYPES_ITEM_H
#define MIDGARD_TYPES_ITEM_H

/* =========================================================================
 * Items, Weapons, Armor, Affixes, Inventory & Shop Types
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/player.h"

#define MIDGARD_ITEM_FLAG_SPECIAL_DROP  0x0040U
#define MIDGARD_ITEM_FLAG_USABLE_IN_DUN 0x0080U
#define MIDGARD_ITEM_FLAG_AFFIX         0x0800U
#define MIDGARD_ITEM_FLAG_CONSUMABLE    0x1000U
#define MIDGARD_ITEM_FLAG_TWO_HANDED    0x2000U
#define MIDGARD_ITEM_FLAG_IDENTIFIED    0x4000U
#define MIDGARD_ITEM_FLAG_UNIQUE        0x8000U

#define MIDGARD_ITEM_CATEGORY_GOLD      0x16

typedef struct MidgardItemDef {
    char name[32];
    char modifier_name[16];
    char model_name[16];
    char ground_mesh[16];
    s32 drop_weight;
    s32 hp_effect;
    s32 hp_bonus;
    f32 mp_effect;
    f32 mp_bonus;
    u32 flags;
    u32 damage_ac;
    u32 req_packed;
    s32 price;
    s32 str_bonus;
    s32 int_bonus;
    s32 agi_bonus;
    s32 res_bonus;
} MidgardItemDef;

typedef MidgardItemDef MidgardItemSlot;

typedef struct MidgardEquipUiSlot {
    s32 label_x;
    s32 label_y;
    M_RECT box;
    const char *label;
} MidgardEquipUiSlot;

typedef struct MidgardShopState {
    s32 shop_mode;
    s32 cursor_index;
    s32 scroll_offset;
    s32 stock_count;
    s32 pending_item_slot;
    s32 pending_price;
    s32 confirm_open;
    s32 item_menu_open;
    s32 shop_submenu_open;
    MidgardItemDef *loaded_item_defs;
    MidgardItemDef empty_item_def;
    s32 regular_stock_ids[30];
    s32 regular_stock_count;
    MidgardItemSlot special_stock[10];
    s32 special_stock_count;
    MidgardItemSlot *list_ptrs[MIDGARD_MAX_INVENTORY_SLOTS];
    s32 equip_candidates[MIDGARD_MAX_INVENTORY_SLOTS];
    s32 saved_equipped_slots[MIDGARD_EQUIP_SLOT_COUNT];
    MidgardComputedStats baseline_stats;
    s32 baseline_damage;
    s32 baseline_ac;
    s32 orig_weapon_slot;
    s32 orig_shield_slot;
    s32 orig_skill_id;
    char item_trait_text[160];
    char item_class_text[16];
    char item_label_buf[64];
    char prof_menu_labels[5][32];
    const char *prof_menu_ptrs[5];
    char floor_menu_labels[6][32];
    const char *floor_menu_ptrs[6];
    s32 menu_results[16];
} MidgardShopState;

#endif /* MIDGARD_TYPES_ITEM_H */
