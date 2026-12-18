#ifndef MIDGARD_COMBAT_STATUS_TABLE_H
#define MIDGARD_COMBAT_STATUS_TABLE_H

/* =========================================================================
 * Character Class Status Table Loading & Life/Magic/Enemy HUD Bars
 * ========================================================================= */

#include "common.h"

s32 Status_LoadDataFile(void);
void Status_DrawHudLabels(f32 delta_s);
void Combat_UpdateUiLayoutRects(s32 x, s32 y, s32 width_units, u32 color, s32 layer);
void Status_DrawColoredText(const char *text);

#endif /* MIDGARD_COMBAT_STATUS_TABLE_H */
