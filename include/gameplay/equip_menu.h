#ifndef MIDGARD_GAMEPLAY_EQUIP_MENU_H
#define MIDGARD_GAMEPLAY_EQUIP_MENU_H

/* =========================================================================
 * Inventory & Equipment Inspection Menu and Shop Stock Generator
 * ========================================================================= */

#include "common.h"
#include "types/item.h"
#include "types/ui.h"

u32 Equip_RenderInventoryMenu(MidgardMenuWindow *menu, f32 delta_time);
u32 Equip_HandleMainMenuEvent(MidgardMenuWindow *menu, s32 event_code);
void Equip_BuildItemTraitText(const MidgardItemSlot *item);
u32 Equip_HandleSlotSelectEvent(MidgardMenuWindow *menu, s32 event_code);
void Shop_GenerateMerchantStock(s32 player_level);

#endif /* MIDGARD_GAMEPLAY_EQUIP_MENU_H */
