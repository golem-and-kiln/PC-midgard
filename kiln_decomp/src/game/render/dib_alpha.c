/* D3D2 texture loading, palette conversion, mipmap copy and billboard mesh quad generation. */

#include <string.h>

#include "game_globals.h"
#include "render/dib_alpha.h"
#include "render/d3drm_scene.h"

u32 Dib_ParseAlphaHeader(const M_DDSURFACEDESC *surf_desc, u32 *out_ctx)
{
    MidgardD3dPixelFormat pf;
    u32 wanted_bpp = out_ctx[0];

    memcpy(&pf, surf_desc->pixel_format, sizeof(pf));
    if ((pf.flags & 3U) == 0 &&
        (pf.rgb_bit_count > 8U || (pf.flags & 0x28U) != 0) &&
        (pf.rgb_bit_count < 9U || (pf.flags & 0x40U) != 0) &&
        pf.rgb_bit_count >= 8U) {
        if (out_ctx[4] == 0 ||
            (wanted_bpp <= pf.rgb_bit_count && (pf.rgb_bit_count - wanted_bpp) < (out_ctx[4] - wanted_bpp))) {
            memcpy(&out_ctx[1], &pf, sizeof(pf));
        }
    }
    return 1;
}

void Dib_FindTextureFormat(M_IDirect3DDevice2 *d3d_dev, u32 wanted_bpp, MidgardD3dPixelFormat *out_pf)
{
    u32 query_ctx[9];

    memset(query_ctx, 0, sizeof(query_ctx));
    query_ctx[0] = wanted_bpp;
    d3d_dev->lpVtbl->EnumTextureFormats(d3d_dev, (void *)Dib_ParseAlphaHeader, query_ctx);
    memcpy(out_pf, &query_ctx[1], sizeof(*out_pf));
}

u32 Dib_LoadBitmapResource(MidgardD3dTextureHolder *holder, M_IDirect3DDevice2 *d3d_dev, const char *res_name)
{
    M_IDirectDraw *dd;
    M_HINSTANCE inst;
    M_HBITMAP bmp;
    M_BITMAP bm;
    M_DDSURFACEDESC surf_desc;
    MidgardD3dPixelFormat tex_pf;
    MidgardD3dDeviceDesc hw_desc;
    MidgardD3dDeviceDesc hel_desc;
    u32 colorkey[2];
    M_IDirect3DTexture2 *tex_intf = NULL;

    dd = Dib_GetDirectDrawFromDevice(d3d_dev);
    if (dd == NULL) {
        return 0;
    }

    inst = GetModuleHandleA(NULL);
    bmp = (M_HBITMAP)LoadImageA(inst, res_name, M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION);
    if (bmp == NULL) {
        bmp = (M_HBITMAP)LoadImageA(NULL, res_name, M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION | M_LR_LOADFROMFILE);
    }
    if (bmp == NULL) {
        return 0;
    }

    Dib_ReleaseTextureHolder(holder);
    GetObjectA(bmp, sizeof(bm), &bm);
    memset(&surf_desc, 0, sizeof(surf_desc));
    surf_desc.size = (u32)sizeof(surf_desc);
    Dib_FindTextureFormat(d3d_dev, bm.bm_bits_pixel, &tex_pf);
    memcpy(surf_desc.pixel_format, &tex_pf, sizeof(tex_pf));
    surf_desc.flags = 0x1007U;
    surf_desc.width = (u32)bm.bm_width;
    surf_desc.height = (u32)bm.bm_height;

    memset(&hw_desc, 0, sizeof(hw_desc));
    hw_desc.size = (u32)sizeof(hw_desc);
    memset(&hel_desc, 0, sizeof(hel_desc));
    hel_desc.size = (u32)sizeof(hel_desc);
    d3d_dev->lpVtbl->GetCaps(d3d_dev, &hw_desc, &hel_desc);

    surf_desc.dds_caps = (hw_desc.color_model == 0) ? 0x1800U : 0x04005000U;
    if (dd->lpVtbl->CreateSurface(dd, &surf_desc, &holder->sys_surface, NULL) == 0) {
        if (hw_desc.color_model == 0) {
            holder->vid_surface = holder->sys_surface;
            holder->sys_surface->lpVtbl->AddRef(holder->sys_surface);
        } else {
            surf_desc.dds_caps = 0x1800U;
            if (dd->lpVtbl->CreateSurface(dd, &surf_desc, &holder->vid_surface, NULL) != 0) {
                DeleteObject(bmp);
                Dib_ReleaseTextureHolder(holder);
                return 0;
            }
        }

        if (tex_pf.rgb_bit_count < 9U) {
            colorkey[0] = 0xFDU;
            colorkey[1] = 0xFDU;
        } else {
            colorkey[0] = tex_pf.r_bit_mask | tex_pf.b_bit_mask;
            colorkey[1] = colorkey[0];
        }
        holder->sys_surface->lpVtbl->SetColorKey(holder->sys_surface, 8U, colorkey);

        if (tex_pf.rgb_bit_count < 9U) {
            holder->palette = Dib_CreatePaletteFromBitmap(dd, bmp);
            holder->vid_surface->lpVtbl->SetPalette(holder->vid_surface, holder->palette);
            holder->sys_surface->lpVtbl->SetPalette(holder->sys_surface, holder->palette);
        }

        if (Dib_CopyBitmapToHolder(holder, bmp) != 0) {
            holder->sys_surface->lpVtbl->QueryInterface(
                holder->sys_surface, &M_IID_IDirect3DTexture2, (void **)&tex_intf);
            tex_intf->lpVtbl->GetHandle(tex_intf, d3d_dev, &holder->tex_handle);
            tex_intf->lpVtbl->Release(tex_intf);
            DeleteObject(bmp);
            return 1;
        }
    }

    DeleteObject(bmp);
    Dib_ReleaseTextureHolder(holder);
    return 0;
}

M_IDirectDrawPalette *Dib_CreatePaletteFromBitmap(M_IDirectDraw *dd, M_HBITMAP bitmap)
{
    M_RGBQUAD dib_colors[256];
    M_RGBQUAD pal_entries[256];
    M_IDirectDrawPalette *pal = NULL;
    M_HDC mem_dc;
    u32 count;
    s32 i;
    u32 pal_flags;

    mem_dc = CreateCompatibleDC(NULL);
    SelectObject(mem_dc, bitmap);
    count = GetDIBColorTable(mem_dc, 0, 256U, dib_colors);
    DeleteDC(mem_dc);

    if (count != 0) {
        for (i = 0; i < (s32)count; i++) {
            pal_entries[i].blue = dib_colors[i].red;
            pal_entries[i].green = dib_colors[i].green;
            pal_entries[i].red = dib_colors[i].blue;
            pal_entries[i].reserved = 0;
        }
        pal_flags = (count > 16U) ? 4U : 1U;
        dd->lpVtbl->CreatePalette(dd, pal_flags, pal_entries, &pal, NULL);
    }
    return pal;
}

M_IDirectDraw *Dib_GetDirectDrawFromDevice(M_IDirect3DDevice2 *d3d_dev)
{
    M_IDirectDrawSurface *rt = NULL;
    M_IDirectDrawSurface *rt2 = NULL;
    M_IDirectDraw *dd = NULL;

    if (d3d_dev == NULL || d3d_dev->lpVtbl->GetRenderTarget(d3d_dev, &rt) != 0) {
        return NULL;
    }
    if (rt->lpVtbl->QueryInterface(rt, &M_IID_IDirectDrawSurface2, (void **)&rt2) == 0) {
        rt->lpVtbl->Release(rt);
        rt2->lpVtbl->GetDDInterface(rt2, &dd);
        rt2->lpVtbl->Release(rt2);
        dd->lpVtbl->Release(dd);
        return dd;
    }
    return NULL;
}

u32 Dib_LoadAlphaBitmapResource(
    MidgardD3dTextureHolder *holder, M_IDirect3DDevice2 *d3d_dev, const char **res_names, s32 mip_count)
{
    M_IDirectDraw *dd;
    M_HINSTANCE inst;
    M_HBITMAP bmp = NULL;
    M_BITMAP bm;
    M_DDSURFACEDESC surf_desc;
    MidgardD3dPixelFormat tex_pf;
    MidgardD3dDeviceDesc hw_desc;
    MidgardD3dDeviceDesc hel_desc;
    u32 colorkey[2];
    M_IDirect3DTexture2 *tex_intf = NULL;
    M_IDirectDrawSurface *mip_surf;
    s32 i;

    dd = Dib_GetDirectDrawFromDevice(d3d_dev);
    if (dd == NULL) {
        return 0;
    }

    inst = GetModuleHandleA(NULL);
    bmp = (M_HBITMAP)LoadImageA(inst, res_names[0], M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION);
    if (bmp == NULL) {
        bmp = (M_HBITMAP)LoadImageA(NULL, res_names[0], M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION | M_LR_LOADFROMFILE);
    }
    if (bmp == NULL) {
        return 0;
    }

    Dib_ReleaseTextureHolder(holder);
    GetObjectA(bmp, sizeof(bm), &bm);
    memset(&surf_desc, 0, sizeof(surf_desc));
    surf_desc.size = (u32)sizeof(surf_desc);
    Dib_FindTextureFormat(d3d_dev, bm.bm_bits_pixel, &tex_pf);
    memcpy(surf_desc.pixel_format, &tex_pf, sizeof(tex_pf));
    surf_desc.flags = 0x21007U;
    surf_desc.mipmap_count_or_refresh = (u32)mip_count;
    surf_desc.width = (u32)bm.bm_width;
    surf_desc.height = (u32)bm.bm_height;

    memset(&hw_desc, 0, sizeof(hw_desc));
    hw_desc.size = (u32)sizeof(hw_desc);
    memset(&hel_desc, 0, sizeof(hel_desc));
    hel_desc.size = (u32)sizeof(hel_desc);
    d3d_dev->lpVtbl->GetCaps(d3d_dev, &hw_desc, &hel_desc);

    surf_desc.dds_caps = (hw_desc.color_model == 0) ? 0x00401808U : 0x04405008U;
    if (dd->lpVtbl->CreateSurface(dd, &surf_desc, &holder->sys_surface, NULL) == 0) {
        if (hw_desc.color_model == 0) {
            holder->vid_surface = holder->sys_surface;
            holder->sys_surface->lpVtbl->AddRef(holder->sys_surface);
        } else {
            surf_desc.dds_caps = 0x00401808U;
            if (dd->lpVtbl->CreateSurface(dd, &surf_desc, &holder->vid_surface, NULL) != 0) {
                DeleteObject(bmp);
                Dib_ReleaseTextureHolder(holder);
                return 0;
            }
        }

        if (tex_pf.rgb_bit_count < 9U) {
            colorkey[0] = 0x11U;
            colorkey[1] = 0x11U;
        } else {
            colorkey[0] = tex_pf.r_bit_mask | tex_pf.b_bit_mask;
            colorkey[1] = colorkey[0];
        }
        holder->sys_surface->lpVtbl->SetColorKey(holder->sys_surface, 8U, colorkey);

        if (tex_pf.rgb_bit_count < 9U) {
            holder->palette = Dib_CreatePaletteFromBitmap(dd, bmp);
            holder->vid_surface->lpVtbl->SetPalette(holder->vid_surface, holder->palette);
            holder->sys_surface->lpVtbl->SetPalette(holder->sys_surface, holder->palette);
        }

        if (Dib_CopyBitmapToHolder(holder, bmp) != 0) {
            holder->sys_surface->lpVtbl->QueryInterface(
                holder->sys_surface, &M_IID_IDirect3DTexture2, (void **)&tex_intf);
            tex_intf->lpVtbl->GetHandle(tex_intf, d3d_dev, &holder->tex_handle);
            tex_intf->lpVtbl->Release(tex_intf);
            DeleteObject(bmp);
            bmp = NULL;

            mip_surf = holder->vid_surface;
            for (i = 1; i < mip_count; i++) {
                u32 mip_caps = 0x400000U;
                inst = GetModuleHandleA(NULL);
                bmp = (M_HBITMAP)LoadImageA(inst, res_names[i], M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION);
                if (bmp == NULL) {
                    bmp = (M_HBITMAP)LoadImageA(
                        NULL, res_names[i], M_IMAGE_BITMAP, 0, 0, M_LR_CREATEDIBSECTION | M_LR_LOADFROMFILE);
                }
                if (bmp == NULL) {
                    return 0;
                }
                if (mip_surf->lpVtbl->GetAttachedSurface(mip_surf, &mip_caps, &mip_surf) != 0) {
                    break;
                }
                if (tex_pf.rgb_bit_count < 9U) {
                    holder->palette = Dib_CreatePaletteFromBitmap(dd, bmp);
                    mip_surf->lpVtbl->SetPalette(mip_surf, holder->palette);
                }
                if (Dib_CopyBitmapToMipSurface(0, bmp, mip_surf) == 0) {
                    break;
                }
                DeleteObject(bmp);
                bmp = NULL;
            }
            if (i >= mip_count) {
                return 1;
            }
        }
    }

    if (bmp != NULL) {
        DeleteObject(bmp);
    }
    Dib_ReleaseTextureHolder(holder);
    return 0;
}

s32 Dib_SetTextureColorKey(MidgardD3dTextureHolder *holder, u32 colorkey)
{
    u32 ck[2];

    if (holder->sys_surface != NULL) {
        ck[0] = colorkey;
        ck[1] = colorkey;
        holder->sys_surface->lpVtbl->SetColorKey(holder->sys_surface, 8U, ck);
        return 1;
    }
    return 0;
}

u32 Dib_CopyBitmapToHolder(MidgardD3dTextureHolder *holder, M_HBITMAP bitmap)
{
    M_BITMAP bm;
    M_HDC mem_dc;
    M_HDC surf_dc = NULL;
    u32 ok = 0;

    GetObjectA(bitmap, sizeof(bm), &bm);
    mem_dc = CreateCompatibleDC(NULL);
    SelectObject(mem_dc, bitmap);
    if (holder->vid_surface->lpVtbl->GetDC(holder->vid_surface, &surf_dc) == 0) {
        BitBlt(surf_dc, 0, 0, bm.bm_width, bm.bm_height, mem_dc, 0, 0, M_SRCCOPY);
        holder->vid_surface->lpVtbl->ReleaseDC(holder->vid_surface, surf_dc);
        ok = (u32)Dib_UploadTextureHolder(holder);
    }
    DeleteDC(mem_dc);
    return ok;
}

u32 Dib_CopyBitmapToMipSurface(u32 unused_flag, M_HBITMAP bitmap, M_IDirectDrawSurface *mip_surf)
{
    M_BITMAP bm;
    M_HDC mem_dc;
    M_HDC surf_dc = NULL;
    u32 ok = 0;

    (void)unused_flag;
    GetObjectA(bitmap, sizeof(bm), &bm);
    mem_dc = CreateCompatibleDC(NULL);
    SelectObject(mem_dc, bitmap);
    if (mip_surf->lpVtbl->GetDC(mip_surf, &surf_dc) == 0) {
        BitBlt(surf_dc, 0, 0, bm.bm_width, bm.bm_height, mem_dc, 0, 0, M_SRCCOPY);
        mip_surf->lpVtbl->ReleaseDC(mip_surf, surf_dc);
        ok = (u32)Dib_UploadTextureHolder(NULL);
    }
    DeleteDC(mem_dc);
    return ok;
}

s32 Dib_UploadTextureHolder(MidgardD3dTextureHolder *holder)
{
    M_IDirect3DTexture2 *sys_tex = NULL;
    M_IDirect3DTexture2 *vid_tex = NULL;
    M_HRESULT hr;

    if (holder == NULL || holder->sys_surface == NULL || holder->vid_surface == NULL) {
        return 0;
    }
    if (holder->sys_surface == holder->vid_surface) {
        return 1;
    }
    if (holder->sys_surface->lpVtbl->Restore(holder->sys_surface) != 0) {
        return 0;
    }
    holder->sys_surface->lpVtbl->QueryInterface(
        holder->sys_surface, &M_IID_IDirect3DTexture2, (void **)&sys_tex);
    holder->vid_surface->lpVtbl->QueryInterface(
        holder->vid_surface, &M_IID_IDirect3DTexture2, (void **)&vid_tex);
    hr = sys_tex->lpVtbl->Load(sys_tex, vid_tex);
    sys_tex->lpVtbl->Release(sys_tex);
    vid_tex->lpVtbl->Release(vid_tex);
    return (hr == 0) ? 1 : 0;
}

void Dib_ReleaseTextureHolder(MidgardD3dTextureHolder *holder)
{
    if (holder->vid_surface != NULL) {
        holder->vid_surface->lpVtbl->Release(holder->vid_surface);
        holder->vid_surface = NULL;
    }
    if (holder->sys_surface != NULL) {
        holder->sys_surface->lpVtbl->Release(holder->sys_surface);
        holder->sys_surface = NULL;
    }
    if (holder->palette != NULL) {
        holder->palette->lpVtbl->Release(holder->palette);
        holder->palette = NULL;
    }
    holder->tex_handle = 0;
}

void Dib_CreateBillboardQuad(s32 index_arg, s32 pos_x, s32 pos_y, s32 pos_z, s32 tex_slot)
{
    M_IDirect3DRMMeshBuilder *mb = NULL;
    M_IDirect3DRMFace *face = NULL;
    M_IDirect3DRMFrame *frame = NULL;
    M_IDirect3DRMTexture *tex = g_billboard_textures[tex_slot];
    f32 size = (f32)g_billboard_sizes[tex_slot];
    s32 norm_idx;
    s32 v_idx[4];
    s32 i;

    tex->lpVtbl->SetDecalTransparency(tex, 1);
    tex->lpVtbl->SetDecalTransparentColor(tex, g_billboard_colorkeys[tex_slot]);

    D3drm_CreateMeshBuilder(&mb);
    norm_idx = mb->lpVtbl->AddNormal(mb, 0.0f, 0.0f, 1.0f);

    /* Right-half quad */
    D3drm_CreateFace(&face);
    v_idx[0] = mb->lpVtbl->AddVertex(mb, 0.0f, 0.0f, 0.0f);
    v_idx[1] = mb->lpVtbl->AddVertex(mb, 0.0f, size, 0.0f);
    v_idx[2] = mb->lpVtbl->AddVertex(mb, size * -0.5f, size, 0.0f);
    v_idx[3] = mb->lpVtbl->AddVertex(mb, size * -0.5f, 0.0f, 0.0f);
    face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
    mb->lpVtbl->AddFace(mb, face);

    for (i = 0; i < 4; i++) {
        face->lpVtbl->AddVertexAndNormalIndexed(face, (u32)v_idx[i], (u32)norm_idx);
        if (g_render_ctx.d3drm_device != NULL) {
            face->lpVtbl->SetTextureTopology(face, 0, 0);
            if (i == 0) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.5f, 0.0f);
            } else if (i == 1) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.5f, 1.0f);
            } else if (i == 2) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 1.0f, 1.0f);
            } else {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 1.0f, 0.0f);
            }
        }
    }
    face->lpVtbl->SetTexture(face, tex);
    face->lpVtbl->Release(face);
    face = NULL;

    /* Left-half quad */
    D3drm_CreateFace(&face);
    v_idx[3] = mb->lpVtbl->AddVertex(mb, 0.0f, 0.0f, 0.0f);
    v_idx[2] = mb->lpVtbl->AddVertex(mb, 0.0f, size, 0.0f);
    v_idx[1] = mb->lpVtbl->AddVertex(mb, size * 0.5f, size, 0.0f);
    v_idx[0] = mb->lpVtbl->AddVertex(mb, size * 0.5f, 0.0f, 0.0f);
    face->lpVtbl->SetColorRGB(face, 1.0f, 1.0f, 1.0f);
    mb->lpVtbl->AddFace(mb, face);

    for (i = 0; i < 4; i++) {
        face->lpVtbl->AddVertexAndNormalIndexed(face, (u32)v_idx[i], (u32)norm_idx);
        if (g_render_ctx.d3drm_device != NULL) {
            face->lpVtbl->SetTextureTopology(face, 0, 0);
            if (i == 0) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.0f, 0.0f);
            } else if (i == 1) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.0f, 1.0f);
            } else if (i == 2) {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.5f, 1.0f);
            } else {
                face->lpVtbl->SetTextureCoordinates(face, (u32)i, 0.5f, 0.0f);
            }
        }
    }
    face->lpVtbl->SetTexture(face, tex);
    face->lpVtbl->Release(face);

    D3drm_CreateFrame(&frame, (M_IDirect3DRMFrame *)(uintptr_t)index_arg);
    D3drm_SetFramePosition(frame, NULL, (f32)pos_x, (f32)(pos_y - 5), (f32)pos_z);
    frame->lpVtbl->AddVisual(frame, mb);
    frame->lpVtbl->AddMoveCallback(frame, (void *)Dib_OrientBillboardToCamera, NULL);
    mb->lpVtbl->SetQuality(mb, 1U);

    mb->lpVtbl->Release(mb);
    if (frame != NULL) {
        frame->lpVtbl->Release(frame);
    }
}

void Dib_OrientBillboardToCamera(M_IDirect3DRMFrame *frame)
{
    MidgardVec3f dir;
    MidgardVec3f up;

    memset(&dir, 0, sizeof(dir));
    memset(&up, 0, sizeof(up));
    D3drm_GetFrameOrientation(g_render_ctx.camera_frame, NULL, &dir, &up);
    D3drm_SetFrameOrientation(frame, NULL, -dir.x, 0.0f, -dir.z, 0.0f, 1.0f, 0.0f);
}
