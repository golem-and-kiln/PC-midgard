#ifndef MIDGARD_UI_GDI_TEXT_H
#define MIDGARD_UI_GDI_TEXT_H

/* =========================================================================
 * GDI Shadowed Loading/HUD Text & Health Progress Overlay Renderer
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

void Ui_DrawShadowedGdiText(u32 unused_mode, const char *bg_name, s32 progress_percent, const char *label_fmt);

#endif /* MIDGARD_UI_GDI_TEXT_H */
