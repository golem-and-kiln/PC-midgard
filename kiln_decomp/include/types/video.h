#ifndef MIDGARD_TYPES_VIDEO_H
#define MIDGARD_TYPES_VIDEO_H

/* =========================================================================
 * AVIFIL32 & DrawDib Cutscene Video Playback Stream Struct
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef struct MidgardAviStream {
    M_PAVISTREAM stream;
    M_BITMAPINFOHEADER stream_format;
    M_BITMAPINFOHEADER header;
    M_HDRAWDIB draw_dib;
    M_AVISTREAMINFOA info;
    s32 total_frames;
    s32 owns_surface;
    M_IDirectDrawSurface *surface;
    M_PGETFRAME get_frame;
} MidgardAviStream;

#endif /* MIDGARD_TYPES_VIDEO_H */
