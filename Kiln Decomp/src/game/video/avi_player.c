/* AVI cutscene stream opener, DirectDraw frame renderer and cleanup helpers. */

#include <string.h>

#include "game_globals.h"
#include "video/avi_player.h"
#include "render/ddraw_surface.h"

#define MIDGARD_AVI_STREAMTYPE_VIDEO 0x73646976U

s32 Video_OpenAviStream(const char *avi_path, M_IDirectDrawSurface *target_surface, MidgardAviStream *out_stream)
{
    M_DDSURFACEDESC surf_desc;
    s32 format_size = 0;
    s32 result = 1;
    s32 opened_ok = 0;

    memset(out_stream, 0, sizeof(*out_stream));
    if (g_render_ctx.ddraw == NULL) {
        return result;
    }

    result = AVIStreamOpenFromFileA(
        &out_stream->stream, avi_path, MIDGARD_AVI_STREAMTYPE_VIDEO, 0, 0x10U, NULL);
    if (result == 0 &&
        AVIStreamReadFormat(out_stream->stream, 0, NULL, &format_size) == 0 &&
        AVIStreamReadFormat(out_stream->stream, 0, &out_stream->stream_format, &format_size) == 0 &&
        AVIStreamInfoA(out_stream->stream, &out_stream->info, sizeof(out_stream->info)) == 0) {
        result = 1;
        memcpy(&out_stream->header, &out_stream->stream_format, (size_t)format_size);
        out_stream->owns_surface = (target_surface == NULL) ? 1 : 0;

        if (out_stream->owns_surface != 0) {
            out_stream->surface = Gfx_CreateOffscreenSurface(
                (u32)out_stream->header.width, (u32)out_stream->header.height, 0x40U);
        } else {
            out_stream->surface = target_surface;
        }

        if (out_stream->surface != NULL) {
            memset(&surf_desc, 0, sizeof(surf_desc));
            surf_desc.size = (u32)sizeof(surf_desc);
            out_stream->surface->lpVtbl->GetSurfaceDesc(out_stream->surface, &surf_desc);

            out_stream->header.bit_count = (u16)surf_desc.pixel_format[3];
            out_stream->header.compression = 0;
            out_stream->header.size_image = (u32)(
                out_stream->header.width *
                out_stream->header.height *
                ((s32)out_stream->header.bit_count >> 3));

            out_stream->get_frame = AVIStreamGetFrameOpen(out_stream->stream, NULL);
            if (out_stream->get_frame != NULL) {
                out_stream->total_frames = AVIStreamLength(out_stream->stream);
                out_stream->draw_dib = DrawDibOpen();
                opened_ok = 1;
                result = 0;
            }
        }
    }

    if (opened_ok == 0 && out_stream->stream != NULL) {
        Video_CloseAviStream(out_stream);
    }
    return result;
}

u32 Video_DrawAviFrame(MidgardAviStream *avi_stream, s32 frame_index)
{
    M_HDC surface_dc = NULL;
    void *frame_dib;

    if (frame_index > avi_stream->total_frames) {
        frame_index = avi_stream->total_frames;
    }

    frame_dib = AVIStreamGetFrame(avi_stream->get_frame, frame_index);
    avi_stream->surface->lpVtbl->GetDC(avi_stream->surface, &surface_dc);
    DrawDibDraw(
        avi_stream->draw_dib,
        surface_dc,
        0,
        0,
        avi_stream->header.width,
        avi_stream->header.height,
        (M_BITMAPINFOHEADER *)frame_dib,
        NULL,
        0,
        0,
        avi_stream->stream_format.width,
        avi_stream->stream_format.height,
        0);
    avi_stream->surface->lpVtbl->ReleaseDC(avi_stream->surface, surface_dc);
    return 0;
}

u32 Video_CloseAviStream(MidgardAviStream *avi_stream)
{
    if (avi_stream->owns_surface != 0 && avi_stream->surface != NULL) {
        if (avi_stream->surface->lpVtbl->Release(avi_stream->surface) == 0) {
            avi_stream->surface = NULL;
        }
    }

    AVIStreamGetFrameClose(avi_stream->get_frame);
    DrawDibClose(avi_stream->draw_dib);
    AVIStreamRelease(avi_stream->stream);
    avi_stream->stream = NULL;
    return 1;
}
