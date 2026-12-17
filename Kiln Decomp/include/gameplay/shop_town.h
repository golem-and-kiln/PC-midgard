#ifndef MIDGARD_GAMEPLAY_SHOP_TOWN_H
#define MIDGARD_GAMEPLAY_SHOP_TOWN_H

/* =========================================================================
 * Merchant Shop, Item Use/Drop Prompts, Class Change & Dungeon Portal UI
 * ========================================================================= */

#include "common.h"
#include "types/ui.h"

u32 Shop_OpenUseItemSelectMenu(s32 *active_flag_out);
u32 Shop_RenderMerchantMenu(MidgardMenuWindow *menu, f32 delta_time);
u32 Shop_UseItemSelectEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_OpenDropItemSelectMenu(s32 *active_flag_out);
u32 Shop_DropItemSelectEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_DropConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Town_TryInteractWithMerchantNpc(s32 skip_prompt_flag);
void Shop_OpenMerchantMainMenu(s32 *active_flag_out);
u32 Shop_HandleBuySellMenu(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_SellItemListEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_SellConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_BuyItemListEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_BuyConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_IdentifyItemListEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Shop_IdentifyConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
void Town_OpenClassChangePrompt(s32 *active_flag_out);
u32 Town_ClassChangeSelectEvent(MidgardMenuWindow *menu, s32 event_code);
u32 Town_ClassChangeConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
void Town_ApplyProfessionChange(s32 used_love_potion);
u32 Town_LovePotionConfirmEvent(MidgardMenuWindow *menu, s32 event_code);
void Town_OpenDungeonEntryPrompt(s32 *active_flag_out);
u32 Town_DungeonEntrySelectEvent(MidgardMenuWindow *menu, s32 event_code);

#endif /* MIDGARD_GAMEPLAY_SHOP_TOWN_H */
