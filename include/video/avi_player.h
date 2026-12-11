#ifndef MIDGARD_VIDEO_AVI_PLAYER_H
#define MIDGARD_VIDEO_AVI_PLAYER_H

/* =========================================================================
 * Cutscene AVI Video Opening, Frame Decoding & DirectDraw Blit Helpers
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/video.h"

s32 Video_OpenAviStream(const char *avi_path, M_IDirectDrawSurface *target_surface, MidgardAviStream *out_stream);
u32 Video_DrawAviFrame(MidgardAviStream *avi_stream, s32 frame_index);
u32 Video_CloseAviStream(MidgardAviStream *avi_stream);

#endif /* MIDGARD_VIDEO_AVI_PLAYER_H */
