#ifndef MIDGARD_GAMEPLAY_ITEM_SYSTEM_H
#define MIDGARD_GAMEPLAY_ITEM_SYSTEM_H

/* =========================================================================
 * Item Database Loading, Drop Generation, Stat Calculation & Equipment Meshes
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/item.h"
#include "types/player.h"
#include "types/ui.h"

s32 Item_BuildDisplayName(u32 tier, MidgardItemSlot *item);
u32 Item_GenerateDrop(u32 unused_arg, u32 tier, s32 roll_affix, MidgardItemSlot *out_item);
void Item_ComputeEffectiveStats(
    const MidgardPlayerStats *stats, MidgardComputedStats *out_stats,
    s32 *out_damage, s32 *out_ac);
const MidgardItemDef *Item_FindDefByName(const char *name);
const char *Item_GetDisplayLabel(const MidgardItemSlot *item);
s32 Item_GiveToPlayer(MidgardPlayerStats *stats, const MidgardItemSlot *item);
u32 Item_ApplyConsumableEffect(MidgardItemSlot *item);
u32 Item_OpenUseItemMenu(MidgardMenuWindow *menu, s32 event_code);
u32 Item_CanEquipItem(u32 unused_arg, const MidgardComputedStats *stats, const MidgardItemSlot *item);
u32 Item_LoadItemDat(void);
u32 Item_AttachEquipmentVisual(MidgardPlayerActor *actor, const MidgardItemSlot *item, s32 slot_kind);
void Item_WeaponFrameResetCallback(M_IDirect3DRMFrame *frame, void *parent_frame);
void Item_WeaponLoadTextureCallback(const char *tex_name, void *context_arg, M_IDirect3DRMTexture **out_tex);
s32 Item_BindWeaponEdgeHiltFrameCallback(M_IDirect3DRMFrame *frame, void *ctx);
s32 Item_BindShieldFrameCallback(M_IDirect3DRMFrame *unused_frame, void *visual, void *ctx);
void Item_DetachEquipmentVisual(MidgardPlayerActor *actor, s32 slot_kind);
s32 Item_HasWeaponEquipped(void);
void Item_OpenInventoryMenu(s32 *active_flag_out);

#endif /* MIDGARD_GAMEPLAY_ITEM_SYSTEM_H */
