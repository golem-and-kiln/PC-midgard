#ifndef MIDGARD_TYPES_WIN32_DX_H
#define MIDGARD_TYPES_WIN32_DX_H

/* =========================================================================
 * Portable Win32, GDI, Multimedia, LZ32 & DirectX 3-6 (DDraw/D3DRM/DS/DI)
 * ========================================================================= */

#include "common.h"
#include "types/math.h"

typedef s32   M_HRESULT;
typedef s32   M_BOOL;
typedef u32   M_DWORD;
typedef u16   M_WORD;
typedef u8    M_BYTE;
typedef u32   M_UINT;
typedef s32   M_INT;
typedef s32   M_LONG;
typedef u32   M_ULONG;
typedef u32   M_COLORREF;
typedef u32   M_D3DCOLOR;
typedef intptr_t M_LRESULT;
typedef uintptr_t M_WPARAM;
typedef intptr_t M_LPARAM;
typedef u32   M_MMRESULT;
typedef u32   M_MCIERROR;
typedef u32   M_MCIDEVICEID;
typedef void *M_HANDLE;
typedef void *M_HWND;
typedef void *M_HMENU;
typedef void *M_HDC;
typedef void *M_HINSTANCE;
typedef void *M_HICON;
typedef void *M_HCURSOR;
typedef void *M_HBRUSH;
typedef void *M_HBITMAP;
typedef void *M_HFONT;
typedef void *M_HGDIOBJ;
typedef void *M_HACCEL;
typedef void *M_HLOCAL;
typedef void *M_HGLOBAL;
typedef void *M_HKEY;
typedef void *M_HDRAWDIB;
typedef void *M_PAVISTREAM;
typedef void *M_PGETFRAME;

#define M_INVALID_HANDLE_VALUE ((M_HANDLE)(intptr_t)-1)
#define M_MAKEINTRESOURCEA(id) ((const char *)(uintptr_t)(u16)(id))

#define M_GENERIC_WRITE         0x40000000U
#define M_GENERIC_READ          0x80000000U
#define M_OPEN_ALWAYS           4U
#define M_OPEN_EXISTING         3U
#define M_CREATE_ALWAYS         2U
#define M_FILE_ATTRIBUTE_NORMAL 0x80U
#define M_FILE_BEGIN            0U
#define M_FILE_CURRENT          1U
#define M_FILE_END              2U

#define M_LMEM_FIXED            0x0000U
#define M_LMEM_ZEROINIT         0x0040U
#define M_LHND                  0x0042U
#define M_GMEM_MOVEABLE         0x0002U
#define M_GMEM_ZEROINIT         0x0040U
#define M_GHND                  0x0042U

#define M_HKEY_CURRENT_USER     ((M_HKEY)(uintptr_t)0x80000001U)
#define M_HKEY_LOCAL_MACHINE    ((M_HKEY)(uintptr_t)0x80000002U)
#define M_KEY_READ              0x00020019U
#define M_KEY_ALL_ACCESS        0x000F003FU
#define M_REG_SZ                1U
#define M_REG_DWORD             4U

#define M_WM_CREATE             0x0001U
#define M_WM_DESTROY            0x0002U
#define M_WM_ACTIVATE           0x0006U
#define M_WM_CLOSE              0x0010U
#define M_WM_QUIT               0x0012U
#define M_WM_KEYDOWN            0x0100U
#define M_WM_KEYUP              0x0101U
#define M_WM_CHAR               0x0102U
#define M_WM_COMMAND            0x0111U
#define M_WM_TIMER              0x0113U
#define M_WM_INITDIALOG         0x0110U
#define M_MM_MCINOTIFY          0x03B9U
#define M_WM_USER               0x0400U

#define M_MCI_OPEN              0x0803U
#define M_MCI_PLAY              0x0806U
#define M_MCI_STOP              0x0808U
#define M_MCI_CLOSE             0x0804U
#define M_MCI_SET               0x080DU
#define M_MCI_STATUS            0x0814U

#define M_SW_HIDE               0
#define M_SW_SHOW               5
#define M_MB_OK                 0x00000000U
#define M_MB_ICONHAND           0x00000010U
#define M_MB_ICONEXCLAMATION    0x00000030U

#define M_DDBLT_WAIT            0x01000000U
#define M_DDBLT_COLORFILL       0x00000400U
#define M_DDBLT_KEYSRC          0x00008000U
#define M_D3DRMERR_BADALLOC     ((s32)0x8876030FU)
#define M_DDERR_SURFACELOST     ((s32)0x887601C2U)

#define M_HR_OK                 ((s32)0x00000000U)
#define M_HR_E_FAIL             ((s32)0x80004005U)
#define M_HR_E_NOTIMPL          ((s32)0x80004001U)
#define M_HR_E_OUTOFMEMORY      ((s32)0x8007000EU)
#define M_HR_E_INVALIDARG       ((s32)0x80070057U)
#define M_HR_CLASS_NOAGG        ((s32)0x80040110U)
#define M_HR_DIERR_INPUTLOST    ((s32)0x8007001EU)
#define M_HR_DDERR_BASE(code)   ((s32)(0x88760000U | (u32)(code)))
#define M_HR_DSERR_BASE(code)   ((s32)(0x88780000U | (u32)(code)))
#define M_PM_REMOVE             0x0001U
#define M_TRANSPARENT           1
#define M_SRCCOPY               0x00CC0020U
#define M_IMAGE_BITMAP          0U
#define M_IMAGE_ICON            1U
#define M_LR_LOADFROMFILE       0x0010U
#define M_LR_CREATEDIBSECTION   0x2000U

#define M_WM_SYSCOMMAND         0x0112U
#define M_WM_INITMENUPOPUP      0x0117U
#define M_WM_HSCROLL            0x0114U
#define M_WM_ENTERMENULOOP      0x0211U
#define M_WM_EXITMENULOOP       0x0212U
#define M_WM_NOTIFY             0x004EU

#define M_SC_SCREENSAVE         0xF140U
#define M_SC_CLOSE              0xF060U

#define M_GWL_STYLE             (-16)
#define M_GWL_HINSTANCE         (-6)

#define M_WS_POPUP_WINDOW       0x80CA0000U
#define M_WS_FULLSCREEN_CLEAR   0xFF35FFFFU
#define M_WS_OVERLAPPED_BITS    0x00CF0000U
#define M_WS_EX_WINDOWEDGE      0x00040000U
#define M_CW_USEDEFAULT         ((s32)0x80000000U)
#define M_SWP_NOZORDER_KEEPPOS  0x0027U
#define M_RDW_INTERNALPAINT     0x0400U
#define M_ETO_CLIPPED           0x0004U
#define M_CF_DIB                8U

#define M_MF_ENABLED            0x0000U
#define M_MF_GRAYED             0x0001U
#define M_MF_CHECKED            0x0008U

#define M_BM_GETCHECK           0x00F0U
#define M_BM_SETCHECK           0x00F1U
#define M_BM_SETIMAGE           0x00F7U

#define M_CB_ADDSTRING          0x0143U
#define M_CB_GETCURSEL          0x0147U
#define M_CB_RESETCONTENT       0x014BU
#define M_CB_SETCURSEL          0x014EU
#define M_CB_GETITEMDATA        0x0150U
#define M_CB_SETITEMDATA        0x0151U

#define M_LB_ADDSTRING          0x0180U
#define M_LB_SETCURSEL          0x0186U
#define M_LB_GETCURSEL          0x0188U

#define M_TCM_INSERTITEMA       0x1307U
#define M_TCM_GETCURSEL         0x130BU
#define M_TCM_SETCURSEL         0x130CU
#define M_TCN_SELCHANGE         ((u32)-0x227)

#define M_TBM_GETPOS            0x0400U
#define M_TBM_SETPOS            0x0405U
#define M_TBM_SETRANGE          0x0406U

#define M_D3DRMRENDER_FLAT      0x88U
#define M_D3DRMRENDER_GOURAUD   0x89U
#define M_D3DRMLIGHT_POINT      3U
#define M_D3DRMCOMBINE_BEFORE   1U
#define M_D3DRMCONSTRAIN_Z      0U

#define M_D3D_DRIVER_HARDWARE3D 2U
#define M_D3D_COLOR_RGB         2U
#define M_DDSCAPS_CANWINDOWED   0x0040U
#define M_DDCAPS2_CANRENDERWIN  0x0001U
#define M_D3DDP_ALPHASTENCIL    0x4000U
#define M_D3DDP_FOGTABLE        0x80000U
#define M_D3DPT_DITHER          0x0001U
#define M_D3DPT_BILINEAR        0x0002U
#define M_D3D_BPP_16            0x0400U
#define M_D3D_BPP_24            0x0200U
#define M_D3D_BPP_32            0x0100U
#define M_DI8_DEVCLASS_GAMECTRL 4U
#define M_DIEDFL_ATTACHEDONLY   1U
#define M_DIDFT_BUTTON          4U
#define M_DSSPEAKER_STEREO_RAW  20U
#define M_GDI_BITSPIXEL         12
#define M_GDI_LOGPIXELS_MASK    0

#define M_COLOR_UI_PANEL_ALPHA  0xC04080FFU
#define M_COLOR_UI_PANEL_OPAQUE 0xFF4080D0U
#define M_COLOR_UI_ROW_HL_GRAY  0xFF606060U
#define M_COLOR_UI_WHITE        0x00FFFFFFU
#define M_COLOR_FOG_ENDING      0xFFC4C4C4U
#define M_COLOR_FOG_GARDEN      0xFFEAEAEAU
#define M_COLOR_KEY_SHADOW      0xFF000000U
#define M_D3DRM_PI_F            3.1415927f
#define M_ROT_PI_F              3.1415927f
#define M_ROT_280_F             2.7925267f
#define M_ROT_NEG_HALF_F       (-0.17453292f)
#define M_ROT_POS_078_F         0.7853982f
#define M_ROT_POS_069_F         0.6981317f
#define M_ROT_NEG_017_F        (-0.17453292f)
#define M_ROT_YAW_STEP_A       (-0.006981317f)
#define M_ROT_YAW_STEP_B       (-0.008726646f)
#define M_ROT_YAW_STEP_C       (-0.005235988f)
#define M_ROT_YAW_STEP_D       (-0.0027925268f)
#define M_ROT_YAW_STEP_E       (-0.0017453292f)
#define M_ROT_YAW_STEP_F       (-0.0034906585f)
#define M_ROT_YAW_STEP_G        0.0034906585f
#define M_ROT_ENDING_SPIN_A     0.44505897f
#define M_ROT_ENDING_SPIN_B     0.37524578f
#define M_ROT_ENDING_SPIN_C     0.17453292f

typedef struct M_RECT {
    s32 left;
    s32 top;
    s32 right;
    s32 bottom;
} M_RECT;

typedef struct M_POINT {
    s32 x;
    s32 y;
} M_POINT;

typedef struct M_MSG {
    M_HWND hwnd;
    M_UINT message;
    M_WPARAM wParam;
    M_LPARAM lParam;
    M_DWORD time;
    M_POINT pt;
} M_MSG;

typedef struct M_GUID {
    u32 data1;
    u16 data2;
    u16 data3;
    u8 data4[8];
} M_GUID;

typedef struct M_FILETIME {
    u32 low_date_time;
    u32 high_date_time;
} M_FILETIME;

typedef struct M_WIN32_FIND_DATAA {
    u32 file_attributes;
    M_FILETIME creation_time;
    M_FILETIME last_access_time;
    M_FILETIME last_write_time;
    u32 file_size_high;
    u32 file_size_low;
    u32 reserved0;
    u32 reserved1;
    char file_name[260];
    char alternate_file_name[14];
} M_WIN32_FIND_DATAA;

typedef struct M_OFSTRUCT {
    u8 bytes;
    u8 fixed_disk;
    u16 err_code;
    u16 reserved1;
    u16 reserved2;
    char path_name[128];
} M_OFSTRUCT;

typedef struct M_BITMAPINFOHEADER {
    u32 size;
    s32 width;
    s32 height;
    u16 planes;
    u16 bit_count;
    u32 compression;
    u32 size_image;
    s32 x_pels_per_meter;
    s32 y_pels_per_meter;
    u32 clr_used;
    u32 clr_important;
} M_BITMAPINFOHEADER;

typedef struct M_BITMAP {
    s32 bm_type;
    s32 bm_width;
    s32 bm_height;
    s32 bm_width_bytes;
    u16 bm_planes;
    u16 bm_bits_pixel;
    void *bm_bits;
} M_BITMAP;

typedef struct M_RGBQUAD {
    u8 blue;
    u8 green;
    u8 red;
    u8 reserved;
} M_RGBQUAD;

typedef struct M_BITMAPINFO {
    M_BITMAPINFOHEADER bmi_header;
    M_RGBQUAD bmi_colors[1];
} M_BITMAPINFO;

typedef struct M_TCITEMA {
    u32 mask;
    u32 state;
    u32 state_mask;
    const char *psz_text;
    s32 cch_text_max;
    s32 i_image;
    M_LPARAM lparam;
} M_TCITEMA;

typedef struct M_NMHDR {
    M_HWND hwnd_from;
    uintptr_t id_from;
    u32 code;
} M_NMHDR;

typedef struct M_DDCAPS {
    u32 size;
    u32 caps;
    u32 caps2;
    u32 ckey_caps;
    u32 fx_caps;
    u32 middle[86];
    u32 window_caps_word;
    u32 tail[3];
} M_DDCAPS;

typedef struct M_DSCAPS {
    u32 size;
    u32 raw[23];
} M_DSCAPS;

typedef struct M_D3DPRIMCAPS {
    u32 size;
    u32 misc_caps;
    u32 raster_caps;
    u32 zcmp_caps;
    u32 src_blend_caps;
    u32 dest_blend_caps;
    u32 alpha_cmp_caps;
    u32 shade_caps;
    u32 texture_caps;
    u32 texture_filter_caps;
    u32 texture_blend_caps;
    u32 texture_address_caps;
    u32 stipple_width;
    u32 stipple_height;
} M_D3DPRIMCAPS;

typedef struct M_D3DDEVICEDESC {
    u32 size;
    u32 flags;
    u32 color_model;
    u32 dev_caps;
    u32 transform_caps[2];
    s32 clipping;
    u32 lighting_caps[4];
    M_D3DPRIMCAPS line_caps;
    M_D3DPRIMCAPS tri_caps;
    u32 device_render_bit_depth;
    u32 device_zbuffer_bit_depth;
    u32 max_buffer_size;
    u32 max_vertex_count;
    u32 extra[5];
} M_D3DDEVICEDESC;

typedef struct M_SCREEN_QUAD_VERTEX {
    f32 x;
    f32 y;
    f32 z;
    f32 rhw;
    u32 color;
    u32 specular;
    f32 u;
    f32 v;
} M_SCREEN_QUAD_VERTEX;

typedef struct M_LOGFONTA {
    s32 height;
    s32 width;
    s32 escapement;
    s32 orientation;
    s32 weight;
    u8 italic;
    u8 underline;
    u8 strike_out;
    u8 char_set;
    u8 out_precision;
    u8 clip_precision;
    u8 quality;
    u8 pitch_and_family;
    char face_name[32];
} M_LOGFONTA;

typedef struct M_TEXTMETRIC_SIZE {
    s32 cx;
    s32 cy;
} M_TEXTMETRIC_SIZE;

typedef struct M_WNDCLASSA {
    u32 style;
    void *wnd_proc;
    s32 cls_extra;
    s32 wnd_extra;
    M_HINSTANCE instance;
    M_HICON icon;
    M_HCURSOR cursor;
    M_HBRUSH background;
    const char *menu_name;
    const char *class_name;
} M_WNDCLASSA;

typedef struct M_WNDCLASSEXA {
    u32 size;
    u32 style;
    void *wnd_proc;
    s32 cls_extra;
    s32 wnd_extra;
    M_HINSTANCE instance;
    M_HICON icon;
    M_HCURSOR cursor;
    M_HBRUSH background;
    const char *menu_name;
    const char *class_name;
    M_HICON icon_sm;
} M_WNDCLASSEXA;

typedef struct M_AVISTREAMINFOA {
    u32 fcc_type;
    u32 fcc_handler;
    u32 flags;
    u32 caps;
    u16 priority;
    u16 language;
    u32 scale;
    u32 rate;
    u32 start;
    u32 length;
    u32 initial_frames;
    u32 suggested_buffer_size;
    u32 quality;
    u32 sample_size;
    M_RECT frame_rect;
    u32 edit_count;
    u32 format_change_count;
    char name[64];
} M_AVISTREAMINFOA;

typedef struct M_MCI_OPEN_PARMSA {
    M_DWORD callback;
    M_MCIDEVICEID device_id;
    const char *device_type;
    const char *element_name;
    const char *alias;
} M_MCI_OPEN_PARMSA;

typedef struct M_MCI_SET_PARMS {
    M_DWORD callback;
    M_DWORD time_format;
    M_DWORD audio;
} M_MCI_SET_PARMS;

typedef struct M_MCI_PLAY_PARMS {
    M_DWORD callback;
    M_DWORD from;
    M_DWORD to;
} M_MCI_PLAY_PARMS;

typedef struct M_MCI_STATUS_PARMS {
    M_DWORD callback;
    M_DWORD return_value;
    M_DWORD item;
    M_DWORD track;
} M_MCI_STATUS_PARMS;

typedef struct M_DDSURFACEDESC {
    u32 size;
    u32 flags;
    u32 height;
    u32 width;
    s32 pitch_or_linear_size;
    u32 back_buffer_count;
    u32 mipmap_count_or_refresh;
    u32 alpha_bit_depth;
    u32 reserved;
    void *surface;
    u32 ck_dest_overlay[2];
    u32 ck_dest_blt[2];
    u32 ck_src_overlay[2];
    u32 ck_src_blt[2];
    u32 pixel_format[8];
    u32 dds_caps;
} M_DDSURFACEDESC;

typedef struct M_DDBLTFX {
    u32 size;
    u32 dw_dwrop;
    u32 fill_color_or_pad[22];
} M_DDBLTFX;

typedef struct M_DIDEVCAPS {
    u32 size;
    u32 flags;
    u32 dev_type;
    u32 axes;
    u32 buttons;
    u32 povs;
    u32 ff_sample_period;
    u32 ff_min_time_resolution;
    u32 firmware_revision;
    u32 hardware_revision;
    u32 driver_version;
} M_DIDEVCAPS;

typedef struct M_DIJOYSTATE {
    s32 x;
    s32 y;
    s32 z;
    s32 rx;
    s32 ry;
    s32 rz;
    s32 slider[2];
    u32 pov[4];
    u8 buttons[32];
} M_DIJOYSTATE;

typedef struct M_DSBUFFERDESC {
    u32 size;
    u32 flags;
    u32 buffer_bytes;
    u32 reserved;
    void *wave_format;
} M_DSBUFFERDESC;

typedef struct M_WAVEFORMATEX {
    u16 format_tag;
    u16 channels;
    u32 samples_per_sec;
    u32 avg_bytes_per_sec;
    u16 block_align;
    u16 bits_per_sample;
    u16 cb_size;
} M_WAVEFORMATEX;

/* Opaque COM interfaces with typed function tables when needed */
typedef struct M_IUnknownVtbl {
    M_HRESULT (*QueryInterface)(void *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(void *self);
    M_ULONG (*Release)(void *self);
} M_IUnknownVtbl;

typedef struct M_IUnknown {
    M_IUnknownVtbl *lpVtbl;
} M_IUnknown;

/* DirectDraw / DirectSound / DirectInput / Direct3DRM COM interfaces */
typedef struct M_IDirectDraw M_IDirectDraw;
typedef struct M_IDirectDrawSurface M_IDirectDrawSurface;
typedef struct M_IDirectDrawClipper M_IDirectDrawClipper;
typedef struct M_IDirectDrawPalette M_IDirectDrawPalette;
typedef struct M_IDirectDraw4 M_IDirectDraw4;
typedef struct M_IDirect3D2 M_IDirect3D2;
typedef struct M_IDirect3DDevice2 M_IDirect3DDevice2;
typedef struct M_IDirect3DMaterial2 M_IDirect3DMaterial2;
typedef struct M_IDirect3DViewport M_IDirect3DViewport;
typedef struct M_IDirect3DTexture2 M_IDirect3DTexture2;
typedef struct M_IKsPropertySet M_IKsPropertySet;
typedef struct M_IDirect3DRM M_IDirect3DRM;
typedef struct M_IDirect3DRMObject M_IDirect3DRMObject;
typedef struct M_IDirect3DRMDevice M_IDirect3DRMDevice;
typedef struct M_IDirect3DRMViewport M_IDirect3DRMViewport;
typedef struct M_IDirect3DRMFrame M_IDirect3DRMFrame;
typedef struct M_IDirect3DRMMeshBuilder M_IDirect3DRMMeshBuilder;
typedef struct M_IDirect3DRMLight M_IDirect3DRMLight;
typedef struct M_IDirect3DRMTexture M_IDirect3DRMTexture;
typedef struct M_IDirect3DRMMaterial M_IDirect3DRMMaterial;
typedef struct M_IDirect3DRMFace M_IDirect3DRMFace;
typedef struct M_IDirect3DRMAnimationSet M_IDirect3DRMAnimationSet;
typedef struct M_IDirect3DRMVisual M_IDirect3DRMVisual;
typedef struct M_IDirect3DRMUserVisual M_IDirect3DRMUserVisual;
typedef struct M_IDirect3DRMFrameArray M_IDirect3DRMFrameArray;
typedef struct M_IDirect3DRMVisualArray M_IDirect3DRMVisualArray;
typedef struct M_IDirectSound M_IDirectSound;
typedef struct M_IDirectSoundBuffer M_IDirectSoundBuffer;
typedef struct M_IDirectSound3DListener M_IDirectSound3DListener;
typedef struct M_IDirectSound3DBuffer M_IDirectSound3DBuffer;
typedef struct M_IDirectInput M_IDirectInput;
typedef struct M_IDirectInputDevice M_IDirectInputDevice;

typedef struct M_DIDEVICEINSTANCEA {
    u32 size;
    M_GUID guid_instance;
    M_GUID guid_product;
    u32 dev_type;
    char instance_name[260];
    char product_name[260];
    M_GUID guid_ff_driver;
    u16 usage_page;
    u16 usage;
} M_DIDEVICEINSTANCEA;

typedef struct M_DIDEVICEOBJECTINSTANCEA {
    u32 size;
    M_GUID guid_type;
    u32 ofs;
    u32 type;
    u32 flags;
    char name[260];
    u32 ff_max_force;
    u32 ff_force_resolution;
    u16 collection_number;
    u16 designator_index;
    u16 usage_page;
    u16 usage;
    u32 dimension;
    u16 exponent;
    u16 report_id;
} M_DIDEVICEOBJECTINSTANCEA;

typedef struct M_DIPROPRANGE {
    u32 size;
    u32 header_size;
    u32 obj;
    u32 how;
    s32 min;
    s32 max;
} M_DIPROPRANGE;

typedef struct M_DIPROPDWORD {
    u32 size;
    u32 header_size;
    u32 obj;
    u32 how;
    u32 data;
} M_DIPROPDWORD;

typedef struct M_IDirectDrawVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectDraw *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectDraw *self);
    M_ULONG (*Release)(M_IDirectDraw *self);
    M_HRESULT (*Compact)(M_IDirectDraw *self);
    M_HRESULT (*CreateClipper)(M_IDirectDraw *self, u32 flags, M_IDirectDrawClipper **out_clipper, void *outer);
    M_HRESULT (*CreatePalette)(M_IDirectDraw *self, u32 flags, void *entries, M_IDirectDrawPalette **out_pal, void *outer);
    M_HRESULT (*CreateSurface)(M_IDirectDraw *self, M_DDSURFACEDESC *desc, M_IDirectDrawSurface **out_surf, void *outer);
    M_HRESULT (*DuplicateSurface)(M_IDirectDraw *self, M_IDirectDrawSurface *src, M_IDirectDrawSurface **dst);
    M_HRESULT (*EnumDisplayModes)(M_IDirectDraw *self, u32 flags, M_DDSURFACEDESC *desc, void *ctx, void *cb);
    M_HRESULT (*EnumSurfaces)(M_IDirectDraw *self, u32 flags, M_DDSURFACEDESC *desc, void *ctx, void *cb);
    M_HRESULT (*FlipToGDISurface)(M_IDirectDraw *self);
    M_HRESULT (*GetCaps)(M_IDirectDraw *self, void *driver_caps, void *hel_caps);
    M_HRESULT (*GetDisplayMode)(M_IDirectDraw *self, M_DDSURFACEDESC *desc);
    M_HRESULT (*GetFourCCCodes)(M_IDirectDraw *self, u32 *num, u32 *codes);
    M_HRESULT (*GetGDISurface)(M_IDirectDraw *self, M_IDirectDrawSurface **out_surf);
    M_HRESULT (*GetMonitorFrequency)(M_IDirectDraw *self, u32 *freq);
    M_HRESULT (*GetScanLine)(M_IDirectDraw *self, u32 *scan_line);
    M_HRESULT (*GetVerticalBlankStatus)(M_IDirectDraw *self, M_BOOL *is_in_vb);
    M_HRESULT (*Initialize)(M_IDirectDraw *self, M_GUID *guid);
    M_HRESULT (*RestoreDisplayMode)(M_IDirectDraw *self);
    M_HRESULT (*SetCooperativeLevel)(M_IDirectDraw *self, M_HWND hwnd, u32 flags);
    M_HRESULT (*SetDisplayMode)(M_IDirectDraw *self, u32 width, u32 height, u32 bpp);
    M_HRESULT (*WaitForVerticalBlank)(M_IDirectDraw *self, u32 flags, M_HANDLE event_handle);
    M_HRESULT (*GetAvailableVidMem)(M_IDirectDraw *self, void *caps, u32 *total, u32 *free_mem);
} M_IDirectDrawVtbl;

struct M_IDirectDraw {
    M_IDirectDrawVtbl *lpVtbl;
};

typedef struct M_IDirectDrawSurfaceVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectDrawSurface *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectDrawSurface *self);
    M_ULONG (*Release)(M_IDirectDrawSurface *self);
    M_HRESULT (*AddAttachedSurface)(M_IDirectDrawSurface *self, M_IDirectDrawSurface *surf);
    M_HRESULT (*AddOverlayDirtyRect)(M_IDirectDrawSurface *self, M_RECT *rc);
    M_HRESULT (*Blt)(M_IDirectDrawSurface *self, M_RECT *dst_rc, M_IDirectDrawSurface *src, M_RECT *src_rc, u32 flags, M_DDBLTFX *fx);
    M_HRESULT (*BltBatch)(M_IDirectDrawSurface *self, void *batch, u32 count, u32 flags);
    M_HRESULT (*BltFast)(M_IDirectDrawSurface *self, u32 x, u32 y, M_IDirectDrawSurface *src, M_RECT *src_rc, u32 trans);
    M_HRESULT (*DeleteAttachedSurface)(M_IDirectDrawSurface *self, u32 flags, M_IDirectDrawSurface *surf);
    M_HRESULT (*EnumAttachedSurfaces)(M_IDirectDrawSurface *self, void *ctx, void *cb);
    M_HRESULT (*EnumOverlayZOrders)(M_IDirectDrawSurface *self, u32 flags, void *ctx, void *cb);
    M_HRESULT (*Flip)(M_IDirectDrawSurface *self, M_IDirectDrawSurface *target, u32 flags);
    M_HRESULT (*GetAttachedSurface)(M_IDirectDrawSurface *self, void *caps, M_IDirectDrawSurface **out_surf);
    M_HRESULT (*GetBltStatus)(M_IDirectDrawSurface *self, u32 flags);
    M_HRESULT (*GetCaps)(M_IDirectDrawSurface *self, void *caps);
    M_HRESULT (*GetClipper)(M_IDirectDrawSurface *self, M_IDirectDrawClipper **out_clipper);
    M_HRESULT (*GetColorKey)(M_IDirectDrawSurface *self, u32 flags, void *key);
    M_HRESULT (*GetDC)(M_IDirectDrawSurface *self, M_HDC *out_hdc);
    M_HRESULT (*GetFlipStatus)(M_IDirectDrawSurface *self, u32 flags);
    M_HRESULT (*GetOverlayPosition)(M_IDirectDrawSurface *self, s32 *x, s32 *y);
    M_HRESULT (*GetPalette)(M_IDirectDrawSurface *self, M_IDirectDrawPalette **out_pal);
    M_HRESULT (*GetPixelFormat)(M_IDirectDrawSurface *self, void *pf);
    M_HRESULT (*GetSurfaceDesc)(M_IDirectDrawSurface *self, M_DDSURFACEDESC *desc);
    M_HRESULT (*Initialize)(M_IDirectDrawSurface *self, M_IDirectDraw *dd, M_DDSURFACEDESC *desc);
    M_HRESULT (*IsLost)(M_IDirectDrawSurface *self);
    M_HRESULT (*Lock)(M_IDirectDrawSurface *self, M_RECT *rc, M_DDSURFACEDESC *desc, u32 flags, M_HANDLE evt);
    M_HRESULT (*ReleaseDC)(M_IDirectDrawSurface *self, M_HDC hdc);
    M_HRESULT (*Restore)(M_IDirectDrawSurface *self);
    M_HRESULT (*SetClipper)(M_IDirectDrawSurface *self, M_IDirectDrawClipper *clipper);
    M_HRESULT (*SetColorKey)(M_IDirectDrawSurface *self, u32 flags, void *key);
    M_HRESULT (*SetOverlayPosition)(M_IDirectDrawSurface *self, s32 x, s32 y);
    M_HRESULT (*SetPalette)(M_IDirectDrawSurface *self, M_IDirectDrawPalette *pal);
    M_HRESULT (*Unlock)(M_IDirectDrawSurface *self, void *ptr);
    M_HRESULT (*UpdateOverlay)(M_IDirectDrawSurface *self, M_RECT *src, M_IDirectDrawSurface *dst, M_RECT *dst_rc, u32 flags, void *fx);
    M_HRESULT (*UpdateOverlayDisplay)(M_IDirectDrawSurface *self, u32 flags);
    M_HRESULT (*UpdateOverlayZOrder)(M_IDirectDrawSurface *self, u32 flags, M_IDirectDrawSurface *ref);
    M_HRESULT (*GetDDInterface)(M_IDirectDrawSurface *self, M_IDirectDraw **out_dd);
    M_HRESULT (*PageLock)(M_IDirectDrawSurface *self, u32 flags);
    M_HRESULT (*PageUnlock)(M_IDirectDrawSurface *self, u32 flags);
} M_IDirectDrawSurfaceVtbl;

struct M_IDirectDrawSurface {
    M_IDirectDrawSurfaceVtbl *lpVtbl;
};

typedef struct M_IDirectDrawClipperVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectDrawClipper *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectDrawClipper *self);
    M_ULONG (*Release)(M_IDirectDrawClipper *self);
    M_HRESULT (*GetClipList)(M_IDirectDrawClipper *self, M_RECT *rc, void *rgn, u32 *size);
    M_HRESULT (*GetHWnd)(M_IDirectDrawClipper *self, M_HWND *hwnd);
    M_HRESULT (*Initialize)(M_IDirectDrawClipper *self, M_IDirectDraw *dd, u32 flags);
    M_HRESULT (*IsClipListChanged)(M_IDirectDrawClipper *self, M_BOOL *changed);
    M_HRESULT (*SetClipList)(M_IDirectDrawClipper *self, void *rgn, u32 flags);
    M_HRESULT (*SetHWnd)(M_IDirectDrawClipper *self, u32 flags, M_HWND hwnd);
} M_IDirectDrawClipperVtbl;

struct M_IDirectDrawClipper {
    M_IDirectDrawClipperVtbl *lpVtbl;
};

typedef struct M_IDirectSoundVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectSound *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectSound *self);
    M_ULONG (*Release)(M_IDirectSound *self);
    M_HRESULT (*CreateSoundBuffer)(M_IDirectSound *self, M_DSBUFFERDESC *desc, M_IDirectSoundBuffer **out_buf, void *outer);
    M_HRESULT (*GetCaps)(M_IDirectSound *self, void *caps);
    M_HRESULT (*DuplicateSoundBuffer)(M_IDirectSound *self, M_IDirectSoundBuffer *orig, M_IDirectSoundBuffer **dup);
    M_HRESULT (*SetCooperativeLevel)(M_IDirectSound *self, M_HWND hwnd, u32 level);
    M_HRESULT (*Compact)(M_IDirectSound *self);
    M_HRESULT (*GetSpeakerConfig)(M_IDirectSound *self, u32 *cfg);
    M_HRESULT (*SetSpeakerConfig)(M_IDirectSound *self, u32 cfg);
    M_HRESULT (*Initialize)(M_IDirectSound *self, M_GUID *guid);
} M_IDirectSoundVtbl;

struct M_IDirectSound {
    M_IDirectSoundVtbl *lpVtbl;
};

typedef struct M_IDirectSoundBufferVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectSoundBuffer *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectSoundBuffer *self);
    M_ULONG (*Release)(M_IDirectSoundBuffer *self);
    M_HRESULT (*GetCaps)(M_IDirectSoundBuffer *self, void *caps);
    M_HRESULT (*GetCurrentPosition)(M_IDirectSoundBuffer *self, u32 *play_pos, u32 *write_pos);
    M_HRESULT (*GetFormat)(M_IDirectSoundBuffer *self, M_WAVEFORMATEX *wfx, u32 allocated, u32 *written);
    M_HRESULT (*GetVolume)(M_IDirectSoundBuffer *self, s32 *vol);
    M_HRESULT (*GetPan)(M_IDirectSoundBuffer *self, s32 *pan);
    M_HRESULT (*GetFrequency)(M_IDirectSoundBuffer *self, u32 *freq);
    M_HRESULT (*GetStatus)(M_IDirectSoundBuffer *self, u32 *status);
    M_HRESULT (*Initialize)(M_IDirectSoundBuffer *self, M_IDirectSound *ds, M_DSBUFFERDESC *desc);
    M_HRESULT (*Lock)(M_IDirectSoundBuffer *self, u32 offset, u32 bytes, void **p1, u32 *sz1, void **p2, u32 *sz2, u32 flags);
    M_HRESULT (*Play)(M_IDirectSoundBuffer *self, u32 reserved1, u32 priority, u32 flags);
    M_HRESULT (*SetCurrentPosition)(M_IDirectSoundBuffer *self, u32 pos);
    M_HRESULT (*SetFormat)(M_IDirectSoundBuffer *self, const M_WAVEFORMATEX *wfx);
    M_HRESULT (*SetVolume)(M_IDirectSoundBuffer *self, s32 vol);
    M_HRESULT (*SetPan)(M_IDirectSoundBuffer *self, s32 pan);
    M_HRESULT (*SetFrequency)(M_IDirectSoundBuffer *self, u32 freq);
    M_HRESULT (*Stop)(M_IDirectSoundBuffer *self);
    M_HRESULT (*Unlock)(M_IDirectSoundBuffer *self, void *p1, u32 sz1, void *p2, u32 sz2);
    M_HRESULT (*Restore)(M_IDirectSoundBuffer *self);
} M_IDirectSoundBufferVtbl;

struct M_IDirectSoundBuffer {
    M_IDirectSoundBufferVtbl *lpVtbl;
};

typedef struct M_IDirectSound3DBufferVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectSound3DBuffer *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectSound3DBuffer *self);
    M_ULONG (*Release)(M_IDirectSound3DBuffer *self);
    M_HRESULT (*GetAllParameters)(M_IDirectSound3DBuffer *self, void *params);
    M_HRESULT (*GetConeAngles)(M_IDirectSound3DBuffer *self, u32 *inside, u32 *outside);
    M_HRESULT (*GetConeOrientation)(M_IDirectSound3DBuffer *self, MidgardVec3f *orient);
    M_HRESULT (*GetConeOutsideVolume)(M_IDirectSound3DBuffer *self, s32 *vol);
    M_HRESULT (*GetMaxDistance)(M_IDirectSound3DBuffer *self, f32 *max_dist);
    M_HRESULT (*GetMinDistance)(M_IDirectSound3DBuffer *self, f32 *min_dist);
    M_HRESULT (*GetMode)(M_IDirectSound3DBuffer *self, u32 *mode);
    M_HRESULT (*GetPosition)(M_IDirectSound3DBuffer *self, MidgardVec3f *pos);
    M_HRESULT (*GetVelocity)(M_IDirectSound3DBuffer *self, MidgardVec3f *vel);
    M_HRESULT (*SetAllParameters)(M_IDirectSound3DBuffer *self, const void *params, u32 apply);
    M_HRESULT (*SetConeAngles)(M_IDirectSound3DBuffer *self, u32 inside, u32 outside, u32 apply);
    M_HRESULT (*SetConeOrientation)(M_IDirectSound3DBuffer *self, f32 x, f32 y, f32 z, u32 apply);
    M_HRESULT (*SetConeOutsideVolume)(M_IDirectSound3DBuffer *self, s32 vol, u32 apply);
    M_HRESULT (*SetMaxDistance)(M_IDirectSound3DBuffer *self, f32 max_dist, u32 apply);
    M_HRESULT (*SetMinDistance)(M_IDirectSound3DBuffer *self, f32 min_dist, u32 apply);
    M_HRESULT (*SetMode)(M_IDirectSound3DBuffer *self, u32 mode, u32 apply);
    M_HRESULT (*SetPosition)(M_IDirectSound3DBuffer *self, f32 x, f32 y, f32 z, u32 apply);
    M_HRESULT (*SetVelocity)(M_IDirectSound3DBuffer *self, f32 x, f32 y, f32 z, u32 apply);
} M_IDirectSound3DBufferVtbl;

struct M_IDirectSound3DBuffer {
    M_IDirectSound3DBufferVtbl *lpVtbl;
};

typedef struct M_IDirectSound3DListenerVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectSound3DListener *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectSound3DListener *self);
    M_ULONG (*Release)(M_IDirectSound3DListener *self);
    M_HRESULT (*GetAllParameters)(M_IDirectSound3DListener *self, void *params);
    M_HRESULT (*GetDistanceFactor)(M_IDirectSound3DListener *self, f32 *factor);
    M_HRESULT (*GetDopplerFactor)(M_IDirectSound3DListener *self, f32 *factor);
    M_HRESULT (*GetOrientation)(M_IDirectSound3DListener *self, MidgardVec3f *front, MidgardVec3f *top);
    M_HRESULT (*GetPosition)(M_IDirectSound3DListener *self, MidgardVec3f *pos);
    M_HRESULT (*GetRolloffFactor)(M_IDirectSound3DListener *self, f32 *factor);
    M_HRESULT (*GetVelocity)(M_IDirectSound3DListener *self, MidgardVec3f *vel);
    M_HRESULT (*SetAllParameters)(M_IDirectSound3DListener *self, const void *params, u32 apply);
    M_HRESULT (*SetDistanceFactor)(M_IDirectSound3DListener *self, f32 factor, u32 apply);
    M_HRESULT (*SetDopplerFactor)(M_IDirectSound3DListener *self, f32 factor, u32 apply);
    M_HRESULT (*SetOrientation)(M_IDirectSound3DListener *self, f32 fx, f32 fy, f32 fz, f32 tx, f32 ty, f32 tz, u32 apply);
    M_HRESULT (*SetPosition)(M_IDirectSound3DListener *self, f32 x, f32 y, f32 z, u32 apply);
    M_HRESULT (*SetRolloffFactor)(M_IDirectSound3DListener *self, f32 factor, u32 apply);
    M_HRESULT (*SetVelocity)(M_IDirectSound3DListener *self, f32 x, f32 y, f32 z, u32 apply);
    M_HRESULT (*CommitDeferredSettings)(M_IDirectSound3DListener *self);
} M_IDirectSound3DListenerVtbl;

struct M_IDirectSound3DListener {
    M_IDirectSound3DListenerVtbl *lpVtbl;
};

typedef struct M_IDirectInputVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectInput *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectInput *self);
    M_ULONG (*Release)(M_IDirectInput *self);
    M_HRESULT (*CreateDevice)(M_IDirectInput *self, const M_GUID *guid, M_IDirectInputDevice **out_dev, void *outer);
    M_HRESULT (*EnumDevices)(M_IDirectInput *self, u32 dev_type, void *cb, void *ctx, u32 flags);
    M_HRESULT (*GetDeviceStatus)(M_IDirectInput *self, const M_GUID *guid);
    M_HRESULT (*RunControlPanel)(M_IDirectInput *self, M_HWND hwnd, u32 flags);
    M_HRESULT (*Initialize)(M_IDirectInput *self, M_HINSTANCE hinst, u32 version);
} M_IDirectInputVtbl;

struct M_IDirectInput {
    M_IDirectInputVtbl *lpVtbl;
};

typedef struct M_IDirectInputDeviceVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectInputDevice *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectInputDevice *self);
    M_ULONG (*Release)(M_IDirectInputDevice *self);
    M_HRESULT (*GetCapabilities)(M_IDirectInputDevice *self, M_DIDEVCAPS *caps);
    M_HRESULT (*EnumObjects)(M_IDirectInputDevice *self, void *cb, void *ctx, u32 flags);
    M_HRESULT (*GetProperty)(M_IDirectInputDevice *self, const void *prop_guid, void *hdr);
    M_HRESULT (*SetProperty)(M_IDirectInputDevice *self, const void *prop_guid, const void *hdr);
    M_HRESULT (*Acquire)(M_IDirectInputDevice *self);
    M_HRESULT (*Unacquire)(M_IDirectInputDevice *self);
    M_HRESULT (*GetDeviceState)(M_IDirectInputDevice *self, u32 cb_data, void *data);
    M_HRESULT (*GetDeviceData)(M_IDirectInputDevice *self, u32 cb_obj, void *data, u32 *in_out, u32 flags);
    M_HRESULT (*SetDataFormat)(M_IDirectInputDevice *self, const void *df);
    M_HRESULT (*SetEventNotification)(M_IDirectInputDevice *self, M_HANDLE evt);
    M_HRESULT (*SetCooperativeLevel)(M_IDirectInputDevice *self, M_HWND hwnd, u32 flags);
    M_HRESULT (*GetObjectInfo)(M_IDirectInputDevice *self, M_DIDEVICEOBJECTINSTANCEA *obj, u32 obj_id, u32 how);
    M_HRESULT (*GetDeviceInfo)(M_IDirectInputDevice *self, M_DIDEVICEINSTANCEA *inst);
    M_HRESULT (*RunControlPanel)(M_IDirectInputDevice *self, M_HWND hwnd, u32 flags);
    M_HRESULT (*Initialize)(M_IDirectInputDevice *self, M_HINSTANCE hinst, u32 version, const M_GUID *guid);
    M_HRESULT (*CreateEffect)(M_IDirectInputDevice *self, const M_GUID *guid, const void *eff, void **out_eff, void *outer);
    M_HRESULT (*EnumEffects)(M_IDirectInputDevice *self, void *cb, void *ctx, u32 eff_type);
    M_HRESULT (*GetEffectInfo)(M_IDirectInputDevice *self, void *info, const M_GUID *guid);
    M_HRESULT (*GetForceFeedbackState)(M_IDirectInputDevice *self, u32 *state);
    M_HRESULT (*SendForceFeedbackCommand)(M_IDirectInputDevice *self, u32 flags);
    M_HRESULT (*EnumCreatedEffectObjects)(M_IDirectInputDevice *self, void *cb, void *ctx, u32 flags);
    M_HRESULT (*Escape)(M_IDirectInputDevice *self, void *esc);
    M_HRESULT (*Poll)(M_IDirectInputDevice *self);
} M_IDirectInputDeviceVtbl;

struct M_IDirectInputDevice {
    M_IDirectInputDeviceVtbl *lpVtbl;
};

typedef struct M_IDirectDrawPaletteVtbl {
    M_HRESULT (*QueryInterface)(M_IDirectDrawPalette *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectDrawPalette *self);
    M_ULONG (*Release)(M_IDirectDrawPalette *self);
    M_HRESULT (*GetCaps)(M_IDirectDrawPalette *self, u32 *caps);
    M_HRESULT (*GetEntries)(M_IDirectDrawPalette *self, u32 flags, u32 start, u32 count, void *entries);
    M_HRESULT (*Initialize)(M_IDirectDrawPalette *self, M_IDirectDraw *dd, u32 flags, void *entries);
    M_HRESULT (*SetEntries)(M_IDirectDrawPalette *self, u32 flags, u32 start, u32 count, void *entries);
} M_IDirectDrawPaletteVtbl;

struct M_IDirectDrawPalette {
    M_IDirectDrawPaletteVtbl *lpVtbl;
};

typedef struct M_IKsPropertySetVtbl {
    M_HRESULT (*QueryInterface)(M_IKsPropertySet *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IKsPropertySet *self);
    M_ULONG (*Release)(M_IKsPropertySet *self);
    M_HRESULT (*Get)(M_IKsPropertySet *self, const M_GUID *prop_set, u32 prop_id, void *inst, u32 inst_len, void *data, u32 data_len, u32 *returned);
    M_HRESULT (*Set)(M_IKsPropertySet *self, const M_GUID *prop_set, u32 prop_id, void *inst, u32 inst_len, void *data, u32 data_len);
    M_HRESULT (*QuerySupport)(M_IKsPropertySet *self, const M_GUID *prop_set, u32 prop_id, u32 *support);
} M_IKsPropertySetVtbl;

struct M_IKsPropertySet {
    M_IKsPropertySetVtbl *lpVtbl;
};

typedef struct M_IDirect3D2Vtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3D2 *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3D2 *self);
    M_ULONG (*Release)(M_IDirect3D2 *self);
    M_HRESULT (*EnumDevices)(M_IDirect3D2 *self, void *cb, void *ctx);
    M_HRESULT (*CreateLight)(M_IDirect3D2 *self, void **out_light, void *outer);
    M_HRESULT (*CreateMaterial)(M_IDirect3D2 *self, void **out_mat, void *outer);
    M_HRESULT (*CreateViewport)(M_IDirect3D2 *self, void **out_vp, void *outer);
    M_HRESULT (*FindDevice)(M_IDirect3D2 *self, void *search, void *result);
    M_HRESULT (*CreateDevice)(M_IDirect3D2 *self, const M_GUID *rclsid, M_IDirectDrawSurface *target, M_IDirect3DDevice2 **out_dev);
} M_IDirect3D2Vtbl;

struct M_IDirect3D2 {
    M_IDirect3D2Vtbl *lpVtbl;
};

typedef struct M_IDirect3DDevice2Vtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DDevice2 *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DDevice2 *self);
    M_ULONG (*Release)(M_IDirect3DDevice2 *self);
    M_HRESULT (*GetCaps)(M_IDirect3DDevice2 *self, void *hw_desc, void *hel_desc);
    M_HRESULT (*SwapTextureHandles)(M_IDirect3DDevice2 *self, M_IDirect3DTexture2 *t1, M_IDirect3DTexture2 *t2);
    M_HRESULT (*GetStats)(M_IDirect3DDevice2 *self, void *stats);
    M_HRESULT (*AddViewport)(M_IDirect3DDevice2 *self, void *vp);
    M_HRESULT (*DeleteViewport)(M_IDirect3DDevice2 *self, void *vp);
    M_HRESULT (*NextViewport)(M_IDirect3DDevice2 *self, void *ref_vp, void **out_vp, u32 flags);
    M_HRESULT (*EnumTextureFormats)(M_IDirect3DDevice2 *self, void *cb, void *ctx);
    M_HRESULT (*BeginScene)(M_IDirect3DDevice2 *self);
    M_HRESULT (*EndScene)(M_IDirect3DDevice2 *self);
    M_HRESULT (*GetDirect3D)(M_IDirect3DDevice2 *self, M_IDirect3D2 **out_d3d);
    M_HRESULT (*SetCurrentViewport)(M_IDirect3DDevice2 *self, void *vp);
    M_HRESULT (*GetCurrentViewport)(M_IDirect3DDevice2 *self, void **out_vp);
    M_HRESULT (*SetRenderTarget)(M_IDirect3DDevice2 *self, M_IDirectDrawSurface *surf, u32 flags);
    M_HRESULT (*GetRenderTarget)(M_IDirect3DDevice2 *self, M_IDirectDrawSurface **out_surf);
    M_HRESULT (*Begin)(M_IDirect3DDevice2 *self, u32 prim_type, u32 vert_type, u32 flags);
    M_HRESULT (*BeginIndexed)(M_IDirect3DDevice2 *self, u32 prim_type, u32 vert_type, void *verts, u32 vert_count, u32 flags);
    M_HRESULT (*Vertex)(M_IDirect3DDevice2 *self, void *vert);
    M_HRESULT (*Index)(M_IDirect3DDevice2 *self, u16 idx);
    M_HRESULT (*End)(M_IDirect3DDevice2 *self, u32 flags);
    M_HRESULT (*GetRenderState)(M_IDirect3DDevice2 *self, u32 state, u32 *value);
    M_HRESULT (*SetRenderState)(M_IDirect3DDevice2 *self, u32 state, u32 value);
    M_HRESULT (*GetLightState)(M_IDirect3DDevice2 *self, u32 state, u32 *value);
    M_HRESULT (*SetLightState)(M_IDirect3DDevice2 *self, u32 state, u32 value);
    M_HRESULT (*SetTransform)(M_IDirect3DDevice2 *self, u32 state, void *mat);
    M_HRESULT (*GetTransform)(M_IDirect3DDevice2 *self, u32 state, void *mat);
    M_HRESULT (*MultiplyTransform)(M_IDirect3DDevice2 *self, u32 state, void *mat);
    M_HRESULT (*DrawPrimitive)(M_IDirect3DDevice2 *self, u32 prim_type, u32 vert_type, void *verts, u32 vert_count, u32 flags);
    M_HRESULT (*DrawIndexedPrimitive)(M_IDirect3DDevice2 *self, u32 prim_type, u32 vert_type, void *verts, u32 vert_count, u16 *indices, u32 index_count, u32 flags);
    M_HRESULT (*SetClipStatus)(M_IDirect3DDevice2 *self, void *clip_status);
    M_HRESULT (*GetClipStatus)(M_IDirect3DDevice2 *self, void *clip_status);
} M_IDirect3DDevice2Vtbl;

typedef struct M_D3DMATERIAL {
    u32 size;
    f32 diffuse[4];
    f32 ambient[4];
    f32 specular[4];
    f32 emissive[4];
    f32 power;
    u32 tex_handle;
    u32 ramp_size;
} M_D3DMATERIAL;

typedef struct M_D3DCLIPSTATUS {
    u32 flags;
    u32 status;
    f32 minx;
    f32 maxx;
    f32 miny;
    f32 maxy;
    f32 minz;
    f32 maxz;
} M_D3DCLIPSTATUS;

typedef struct M_IDirect3DMaterial2Vtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DMaterial2 *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DMaterial2 *self);
    M_ULONG (*Release)(M_IDirect3DMaterial2 *self);
    M_HRESULT (*SetMaterial)(M_IDirect3DMaterial2 *self, M_D3DMATERIAL *mat);
    M_HRESULT (*GetMaterial)(M_IDirect3DMaterial2 *self, M_D3DMATERIAL *mat);
    M_HRESULT (*GetHandle)(M_IDirect3DMaterial2 *self, M_IDirect3DDevice2 *dev, u32 *out_handle);
    M_HRESULT (*Reserve)(M_IDirect3DMaterial2 *self);
} M_IDirect3DMaterial2Vtbl;

struct M_IDirect3DMaterial2 {
    M_IDirect3DMaterial2Vtbl *lpVtbl;
};

typedef struct M_IDirect3DViewportVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DViewport *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DViewport *self);
    M_ULONG (*Release)(M_IDirect3DViewport *self);
} M_IDirect3DViewportVtbl;

struct M_IDirect3DViewport {
    M_IDirect3DViewportVtbl *lpVtbl;
};

struct M_IDirect3DDevice2 {
    M_IDirect3DDevice2Vtbl *lpVtbl;
};

typedef struct M_IDirect3DTexture2Vtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DTexture2 *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DTexture2 *self);
    M_ULONG (*Release)(M_IDirect3DTexture2 *self);
    M_HRESULT (*GetHandle)(M_IDirect3DTexture2 *self, M_IDirect3DDevice2 *dev, u32 *out_handle);
    M_HRESULT (*PaletteChanged)(M_IDirect3DTexture2 *self, u32 start, u32 count);
    M_HRESULT (*Load)(M_IDirect3DTexture2 *self, M_IDirect3DTexture2 *src_tex);
} M_IDirect3DTexture2Vtbl;

struct M_IDirect3DTexture2 {
    M_IDirect3DTexture2Vtbl *lpVtbl;
};

typedef struct M_IDirect3DRMTextureVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMTexture *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMTexture *self);
    M_ULONG (*Release)(M_IDirect3DRMTexture *self);
    M_HRESULT (*Clone)(M_IDirect3DRMTexture *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMTexture *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMTexture *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMTexture *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMTexture *self);
    M_HRESULT (*SetName)(M_IDirect3DRMTexture *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMTexture *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMTexture *self, u32 *size, char *name);
    M_HRESULT (*InitFromFile)(M_IDirect3DRMTexture *self, const char *filename);
    M_HRESULT (*InitFromSurface)(M_IDirect3DRMTexture *self, M_IDirectDrawSurface *surface);
    M_HRESULT (*InitFromImage)(M_IDirect3DRMTexture *self, void *image);
    M_HRESULT (*Changed)(M_IDirect3DRMTexture *self, M_BOOL pixels, M_BOOL palette);
    M_HRESULT (*SetColors)(M_IDirect3DRMTexture *self, u32 max_colors);
    M_HRESULT (*SetShades)(M_IDirect3DRMTexture *self, u32 max_shades);
    M_HRESULT (*SetDecalSize)(M_IDirect3DRMTexture *self, f32 width, f32 height);
    M_HRESULT (*SetDecalOrigin)(M_IDirect3DRMTexture *self, s32 x, s32 y);
    M_HRESULT (*SetDecalScale)(M_IDirect3DRMTexture *self, u32 scale);
    M_HRESULT (*SetDecalTransparency)(M_IDirect3DRMTexture *self, M_BOOL trans);
    M_HRESULT (*SetDecalTransparentColor)(M_IDirect3DRMTexture *self, M_D3DCOLOR color);
    M_HRESULT (*GetDecalSize)(M_IDirect3DRMTexture *self, f32 *w, f32 *h);
    M_HRESULT (*GetDecalOrigin)(M_IDirect3DRMTexture *self, s32 *x, s32 *y);
    void *(*GetImage)(M_IDirect3DRMTexture *self);
    u32 (*GetShades)(M_IDirect3DRMTexture *self);
    u32 (*GetColors)(M_IDirect3DRMTexture *self);
    M_BOOL (*GetDecalScale)(M_IDirect3DRMTexture *self);
    M_BOOL (*GetDecalTransparency)(M_IDirect3DRMTexture *self);
    M_D3DCOLOR (*GetDecalTransparentColor)(M_IDirect3DRMTexture *self);
} M_IDirect3DRMTextureVtbl;

struct M_IDirect3DRMTexture {
    M_IDirect3DRMTextureVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMFaceVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMFace *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMFace *self);
    M_ULONG (*Release)(M_IDirect3DRMFace *self);
    M_HRESULT (*Clone)(M_IDirect3DRMFace *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMFace *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMFace *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMFace *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMFace *self);
    M_HRESULT (*SetName)(M_IDirect3DRMFace *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMFace *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMFace *self, u32 *size, char *name);
    M_HRESULT (*AddVertex)(M_IDirect3DRMFace *self, f32 x, f32 y, f32 z);
    M_HRESULT (*AddVertexAndNormalIndexed)(M_IDirect3DRMFace *self, u32 vertex, u32 normal);
    M_HRESULT (*SetColorRGB)(M_IDirect3DRMFace *self, f32 r, f32 g, f32 b);
    M_HRESULT (*SetColor)(M_IDirect3DRMFace *self, M_D3DCOLOR color);
    M_HRESULT (*SetTexture)(M_IDirect3DRMFace *self, M_IDirect3DRMTexture *tex);
    M_HRESULT (*SetTextureCoordinates)(M_IDirect3DRMFace *self, u32 vertex, f32 u, f32 v);
    M_HRESULT (*SetMaterial)(M_IDirect3DRMFace *self, M_IDirect3DRMMaterial *mat);
    M_HRESULT (*SetTextureTopology)(M_IDirect3DRMFace *self, M_BOOL wrap_u, M_BOOL wrap_v);
    M_HRESULT (*GetVertex)(M_IDirect3DRMFace *self, u32 idx, MidgardVec3f *vert, MidgardVec3f *norm);
    M_HRESULT (*GetVertices)(M_IDirect3DRMFace *self, u32 *count, MidgardVec3f *verts, MidgardVec3f *norms);
    M_HRESULT (*GetTextureCoordinates)(M_IDirect3DRMFace *self, u32 vertex, f32 *u, f32 *v);
    M_HRESULT (*GetTextureTopology)(M_IDirect3DRMFace *self, M_BOOL *wrap_u, M_BOOL *wrap_v);
    M_HRESULT (*GetNormal)(M_IDirect3DRMFace *self, MidgardVec3f *norm);
    M_HRESULT (*GetTexture)(M_IDirect3DRMFace *self, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*GetMaterial)(M_IDirect3DRMFace *self, M_IDirect3DRMMaterial **out_mat);
    s32 (*GetVertexCount)(M_IDirect3DRMFace *self);
    s32 (*GetVertexIndex)(M_IDirect3DRMFace *self, u32 which);
    s32 (*GetTextureCoordinateIndex)(M_IDirect3DRMFace *self, u32 which);
    M_D3DCOLOR (*GetColor)(M_IDirect3DRMFace *self);
} M_IDirect3DRMFaceVtbl;

struct M_IDirect3DRMFace {
    M_IDirect3DRMFaceVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMMeshBuilderVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMMeshBuilder *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMMeshBuilder *self);
    M_ULONG (*Release)(M_IDirect3DRMMeshBuilder *self);
    M_HRESULT (*Clone)(M_IDirect3DRMMeshBuilder *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMMeshBuilder *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMMeshBuilder *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMMeshBuilder *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMMeshBuilder *self);
    M_HRESULT (*SetName)(M_IDirect3DRMMeshBuilder *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMMeshBuilder *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMMeshBuilder *self, u32 *size, char *name);
    M_HRESULT (*Load)(M_IDirect3DRMMeshBuilder *self, void *obj, void *id, u32 flags, void *cb, void *arg);
    M_HRESULT (*Save)(M_IDirect3DRMMeshBuilder *self, const char *file, u32 fmt, u32 flags);
    M_HRESULT (*Scale)(M_IDirect3DRMMeshBuilder *self, f32 sx, f32 sy, f32 sz);
    M_HRESULT (*Translate)(M_IDirect3DRMMeshBuilder *self, f32 tx, f32 ty, f32 tz);
    M_HRESULT (*SetColorSource)(M_IDirect3DRMMeshBuilder *self, u32 source);
    M_HRESULT (*GetBox)(M_IDirect3DRMMeshBuilder *self, void *box);
    M_HRESULT (*GenerateNormals)(M_IDirect3DRMMeshBuilder *self);
    u32 (*GetColorSource)(M_IDirect3DRMMeshBuilder *self);
    M_HRESULT (*AddMesh)(M_IDirect3DRMMeshBuilder *self, void *mesh);
    M_HRESULT (*AddMeshBuilder)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMMeshBuilder *mb);
    M_HRESULT (*AddFrame)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMFrame *frame);
    M_HRESULT (*AddFace)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMFace *face);
    M_HRESULT (*AddFaces)(M_IDirect3DRMMeshBuilder *self, u32 vcount, MidgardVec3f *verts, u32 ncount, MidgardVec3f *norms, u32 *data, void **out_faces);
    M_HRESULT (*ReserveSpace)(M_IDirect3DRMMeshBuilder *self, u32 verts, u32 norms, u32 faces);
    M_HRESULT (*SetColorRGB)(M_IDirect3DRMMeshBuilder *self, f32 r, f32 g, f32 b);
    M_HRESULT (*SetColor)(M_IDirect3DRMMeshBuilder *self, M_D3DCOLOR color);
    M_HRESULT (*SetTexture)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMTexture *tex);
    M_HRESULT (*SetMaterial)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMMaterial *mat);
    M_HRESULT (*SetTextureTopology)(M_IDirect3DRMMeshBuilder *self, M_BOOL wrap_u, M_BOOL wrap_v);
    M_HRESULT (*SetQuality)(M_IDirect3DRMMeshBuilder *self, u32 quality);
    M_HRESULT (*SetPerspective)(M_IDirect3DRMMeshBuilder *self, M_BOOL persp);
    M_HRESULT (*SetVertex)(M_IDirect3DRMMeshBuilder *self, u32 idx, f32 x, f32 y, f32 z);
    M_HRESULT (*SetNormal)(M_IDirect3DRMMeshBuilder *self, u32 idx, f32 x, f32 y, f32 z);
    M_HRESULT (*SetTextureCoordinates)(M_IDirect3DRMMeshBuilder *self, u32 idx, f32 u, f32 v);
    M_HRESULT (*SetVertexColor)(M_IDirect3DRMMeshBuilder *self, u32 idx, M_D3DCOLOR color);
    M_HRESULT (*SetVertexColorRGB)(M_IDirect3DRMMeshBuilder *self, u32 idx, f32 r, f32 g, f32 b);
    M_HRESULT (*GetFaces)(M_IDirect3DRMMeshBuilder *self, void **out_faces);
    M_HRESULT (*GetVertices)(M_IDirect3DRMMeshBuilder *self, u32 *vc, MidgardVec3f *v, u32 *nc, MidgardVec3f *n, u32 *fc, u32 *f);
    M_HRESULT (*GetTextureCoordinates)(M_IDirect3DRMMeshBuilder *self, u32 idx, f32 *u, f32 *v);
    s32 (*AddVertex)(M_IDirect3DRMMeshBuilder *self, f32 x, f32 y, f32 z);
    s32 (*AddNormal)(M_IDirect3DRMMeshBuilder *self, f32 x, f32 y, f32 z);
    M_HRESULT (*CreateFace)(M_IDirect3DRMMeshBuilder *self, M_IDirect3DRMFace **out_face);
    u32 (*GetQuality)(M_IDirect3DRMMeshBuilder *self);
    M_BOOL (*GetPerspective)(M_IDirect3DRMMeshBuilder *self);
    s32 (*GetFaceCount)(M_IDirect3DRMMeshBuilder *self);
    s32 (*GetVertexCount)(M_IDirect3DRMMeshBuilder *self);
    M_D3DCOLOR (*GetVertexColor)(M_IDirect3DRMMeshBuilder *self, u32 idx);
    M_HRESULT (*CreateMesh)(M_IDirect3DRMMeshBuilder *self, void **out_mesh);
} M_IDirect3DRMMeshBuilderVtbl;

struct M_IDirect3DRMMeshBuilder {
    M_IDirect3DRMMeshBuilderVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMArrayVtbl {
    M_HRESULT (*QueryInterface)(void *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(void *self);
    M_ULONG (*Release)(void *self);
    u32 (*GetSize)(void *self);
    M_HRESULT (*GetElement)(void *self, u32 index, void **out_elem);
} M_IDirect3DRMArrayVtbl;

struct M_IDirect3DRMFrameArray {
    M_IDirect3DRMArrayVtbl *lpVtbl;
};
struct M_IDirect3DRMVisualArray {
    M_IDirect3DRMArrayVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRM *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRM *self);
    M_ULONG (*Release)(M_IDirect3DRM *self);
    M_HRESULT (*CreateObject)(M_IDirect3DRM *self, const M_GUID *rclsid, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*CreateFrame)(M_IDirect3DRM *self, M_IDirect3DRMFrame *parent, M_IDirect3DRMFrame **out_frame);
    M_HRESULT (*CreateMesh)(M_IDirect3DRM *self, void **out_mesh);
    M_HRESULT (*CreateMeshBuilder)(M_IDirect3DRM *self, M_IDirect3DRMMeshBuilder **out_mb);
    M_HRESULT (*CreateFace)(M_IDirect3DRM *self, M_IDirect3DRMFace **out_face);
    M_HRESULT (*CreateAnimation)(M_IDirect3DRM *self, void **out_anim);
    M_HRESULT (*CreateAnimationSet)(M_IDirect3DRM *self, void **out_animset);
    M_HRESULT (*CreateTexture)(M_IDirect3DRM *self, void *image, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*CreateLight)(M_IDirect3DRM *self, u32 type, f32 r, f32 g, f32 b, M_IDirect3DRMLight **out_light);
    M_HRESULT (*CreateLightRGB)(M_IDirect3DRM *self, u32 type, f32 r, f32 g, f32 b, M_IDirect3DRMLight **out_light);
    M_HRESULT (*CreateMaterial)(M_IDirect3DRM *self, f32 power, M_IDirect3DRMMaterial **out_mat);
    M_HRESULT (*CreateDeviceFromSurface)(M_IDirect3DRM *self, const M_GUID *guid, M_IDirectDraw *dd, M_IDirectDrawSurface *surf, M_IDirect3DRMDevice **out_dev);
    M_HRESULT (*CreateDeviceFromClipper)(M_IDirect3DRM *self, M_IDirectDrawClipper *clipper, const M_GUID *guid, s32 w, s32 h, M_IDirect3DRMDevice **out_dev);
    M_HRESULT (*CreateDeviceFromD3D)(M_IDirect3DRM *self, M_IDirect3D2 *d3d, M_IDirect3DDevice2 *d3d_dev, M_IDirect3DRMDevice **out_dev);
    M_HRESULT (*CreateTextureFromSurface)(M_IDirect3DRM *self, M_IDirectDrawSurface *surf, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*CreateClippedVisual)(M_IDirect3DRM *self, void *vis, void **out_vis);
    M_HRESULT (*CreateShadow)(M_IDirect3DRM *self, void *vis, M_IDirect3DRMLight *light, f32 px, f32 py, f32 pz, f32 nx, f32 ny, f32 nz, void **out_vis);
    M_HRESULT (*CreateViewport)(M_IDirect3DRM *self, M_IDirect3DRMDevice *dev, M_IDirect3DRMFrame *cam, s32 x, s32 y, u32 w, u32 h, M_IDirect3DRMViewport **out_vp);
    M_HRESULT (*CreateWrap)(M_IDirect3DRM *self, u32 type, M_IDirect3DRMFrame *ref, f32 ox, f32 oy, f32 oz, f32 dx, f32 dy, f32 dz, f32 ux, f32 uy, f32 uz, f32 uoff, f32 voff, f32 uscale, f32 vscale, void **out_wrap);
    M_HRESULT (*CreateUserVisual)(M_IDirect3DRM *self, void *cb, void *arg, void **out_vis);
    M_HRESULT (*LoadTexture)(M_IDirect3DRM *self, const char *filename, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*LoadTextureFromResource)(M_IDirect3DRM *self, void *res, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*SetSearchPath)(M_IDirect3DRM *self, const char *path);
    M_HRESULT (*AddSearchPath)(M_IDirect3DRM *self, const char *path);
    M_HRESULT (*GetSearchPath)(M_IDirect3DRM *self, u32 *len, char *path);
    M_HRESULT (*SetDefaultTextureColors)(M_IDirect3DRM *self, u32 colors);
    M_HRESULT (*SetDefaultTextureShades)(M_IDirect3DRM *self, u32 shades);
} M_IDirect3DRMVtbl;

struct M_IDirect3DRM {
    M_IDirect3DRMVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMViewportVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMViewport *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMViewport *self);
    M_ULONG (*Release)(M_IDirect3DRMViewport *self);
    M_HRESULT (*Clone)(M_IDirect3DRMViewport *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMViewport *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMViewport *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMViewport *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMViewport *self);
    M_HRESULT (*SetName)(M_IDirect3DRMViewport *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMViewport *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMViewport *self, u32 *size, char *name);
    M_HRESULT (*Init)(M_IDirect3DRMViewport *self, M_IDirect3DRMDevice *dev, M_IDirect3DRMFrame *cam, s32 x, s32 y, u32 w, u32 h);
    M_HRESULT (*Clear)(M_IDirect3DRMViewport *self);
    M_HRESULT (*Render)(M_IDirect3DRMViewport *self, M_IDirect3DRMFrame *scene);
    M_HRESULT (*SetFront)(M_IDirect3DRMViewport *self, f32 front);
    M_HRESULT (*SetBack)(M_IDirect3DRMViewport *self, f32 back);
    M_HRESULT (*SetField)(M_IDirect3DRMViewport *self, f32 field);
    M_HRESULT (*SetUniformScaling)(M_IDirect3DRMViewport *self, M_BOOL flag);
    M_HRESULT (*SetCamera)(M_IDirect3DRMViewport *self, M_IDirect3DRMFrame *cam);
    M_HRESULT (*SetProjection)(M_IDirect3DRMViewport *self, u32 proj);
    M_HRESULT (*Transform)(M_IDirect3DRMViewport *self, void *screen_pt, void *world_pt);
    M_HRESULT (*InverseTransform)(M_IDirect3DRMViewport *self, void *world_pt, void *screen_pt);
    M_HRESULT (*ForceUpdate)(M_IDirect3DRMViewport *self, u32 x1, u32 y1, u32 x2, u32 y2);
    M_HRESULT (*Configure)(M_IDirect3DRMViewport *self, s32 x, s32 y, u32 width, u32 height);
    M_HRESULT (*GetDevices)(M_IDirect3DRMViewport *self, M_IDirect3DRMDevice **out_dev);
    M_HRESULT (*Pick)(M_IDirect3DRMViewport *self, s32 x, s32 y, void **out_arr);
    M_HRESULT (*SetPlane)(M_IDirect3DRMViewport *self, f32 l, f32 r, f32 b, f32 t);
    M_HRESULT (*GetPlane)(M_IDirect3DRMViewport *self, f32 *l, f32 *r, f32 *b, f32 *t);
    M_HRESULT (*GetCamera)(M_IDirect3DRMViewport *self, M_IDirect3DRMFrame **out_cam);
    M_BOOL (*GetUniformScaling)(M_IDirect3DRMViewport *self);
    u32 (*GetX)(M_IDirect3DRMViewport *self);
    u32 (*GetY)(M_IDirect3DRMViewport *self);
    u32 (*GetWidth)(M_IDirect3DRMViewport *self);
    u32 (*GetHeight)(M_IDirect3DRMViewport *self);
    f32 (*GetFront)(M_IDirect3DRMViewport *self);
    f32 (*GetBack)(M_IDirect3DRMViewport *self);
    f32 (*GetField)(M_IDirect3DRMViewport *self);
    u32 (*GetProjection)(M_IDirect3DRMViewport *self);
    M_HRESULT (*GetDirect3DViewport)(M_IDirect3DRMViewport *self, M_IDirect3DViewport **out_vp);
} M_IDirect3DRMViewportVtbl;

struct M_IDirect3DRMViewport {
    M_IDirect3DRMViewportVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMDeviceVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMDevice *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMDevice *self);
    M_ULONG (*Release)(M_IDirect3DRMDevice *self);
    M_HRESULT (*Clone)(M_IDirect3DRMDevice *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMDevice *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMDevice *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMDevice *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMDevice *self);
    M_HRESULT (*SetName)(M_IDirect3DRMDevice *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMDevice *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMDevice *self, u32 *size, char *name);
    M_HRESULT (*Init)(M_IDirect3DRMDevice *self, u32 w, u32 h);
    M_HRESULT (*InitFromD3D)(M_IDirect3DRMDevice *self, void *d3d, void *d3d_dev);
    M_HRESULT (*InitFromClipper)(M_IDirect3DRMDevice *self, M_IDirectDrawClipper *clipper, const M_GUID *guid, s32 w, s32 h);
    M_HRESULT (*Update)(M_IDirect3DRMDevice *self);
    M_HRESULT (*AddUpdateCallback)(M_IDirect3DRMDevice *self, void *cb, void *arg);
    M_HRESULT (*DeleteUpdateCallback)(M_IDirect3DRMDevice *self, void *cb, void *arg);
    M_HRESULT (*SetBufferCount)(M_IDirect3DRMDevice *self, u32 count);
    u32 (*GetBufferCount)(M_IDirect3DRMDevice *self);
    M_HRESULT (*SetDither)(M_IDirect3DRMDevice *self, M_BOOL dither);
    M_HRESULT (*SetShades)(M_IDirect3DRMDevice *self, u32 shades);
    M_HRESULT (*SetQuality)(M_IDirect3DRMDevice *self, u32 quality);
    M_HRESULT (*SetTextureQuality)(M_IDirect3DRMDevice *self, u32 tq);
    M_HRESULT (*GetViewports)(M_IDirect3DRMDevice *self, void **out_vps);
    M_BOOL (*GetDither)(M_IDirect3DRMDevice *self);
    u32 (*GetShades)(M_IDirect3DRMDevice *self);
    u32 (*GetWidth)(M_IDirect3DRMDevice *self);
    u32 (*GetHeight)(M_IDirect3DRMDevice *self);
    u32 (*GetTrianglesDrawn)(M_IDirect3DRMDevice *self);
    u32 (*GetWireframeOptions)(M_IDirect3DRMDevice *self);
    u32 (*GetQuality)(M_IDirect3DRMDevice *self);
    u32 (*GetColorModel)(M_IDirect3DRMDevice *self);
    u32 (*GetTextureQuality)(M_IDirect3DRMDevice *self);
} M_IDirect3DRMDeviceVtbl;

struct M_IDirect3DRMDevice {
    M_IDirect3DRMDeviceVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMFrameVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMFrame *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMFrame *self);
    M_ULONG (*Release)(M_IDirect3DRMFrame *self);
    M_HRESULT (*Clone)(M_IDirect3DRMFrame *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMFrame *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMFrame *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMFrame *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMFrame *self);
    M_HRESULT (*SetName)(M_IDirect3DRMFrame *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMFrame *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMFrame *self, u32 *size, char *name);
    M_HRESULT (*AddChild)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *child);
    M_HRESULT (*AddLight)(M_IDirect3DRMFrame *self, M_IDirect3DRMLight *light);
    M_HRESULT (*AddMoveCallback)(M_IDirect3DRMFrame *self, void *cb, void *arg);
    M_HRESULT (*AddTransform)(M_IDirect3DRMFrame *self, u32 combine, void *mat);
    M_HRESULT (*AddTranslation)(M_IDirect3DRMFrame *self, u32 combine, f32 x, f32 y, f32 z);
    M_HRESULT (*AddScale)(M_IDirect3DRMFrame *self, u32 combine, f32 sx, f32 sy, f32 sz);
    M_HRESULT (*AddRotation)(M_IDirect3DRMFrame *self, u32 combine, f32 x, f32 y, f32 z, f32 theta);
    M_HRESULT (*AddVisual)(M_IDirect3DRMFrame *self, void *visual);
    M_HRESULT (*GetChildren)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrameArray **out_arr);
    M_D3DCOLOR (*GetColor)(M_IDirect3DRMFrame *self);
    M_HRESULT (*GetLights)(M_IDirect3DRMFrame *self, void **out_arr);
    u32 (*GetMaterialMode)(M_IDirect3DRMFrame *self);
    M_HRESULT (*GetParent)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame **out_parent);
    M_HRESULT (*GetPosition)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, MidgardVec3f *pos);
    M_HRESULT (*GetRotation)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, MidgardVec3f *axis, f32 *theta);
    M_HRESULT (*GetScene)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame **out_scene);
    u32 (*GetSortMode)(M_IDirect3DRMFrame *self);
    M_HRESULT (*GetTexture)(M_IDirect3DRMFrame *self, M_IDirect3DRMTexture **out_tex);
    M_HRESULT (*GetTransform)(M_IDirect3DRMFrame *self, void *mat);
    M_HRESULT (*GetVelocity)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, MidgardVec3f *vel, M_BOOL rot);
    M_HRESULT (*GetOrientation)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, MidgardVec3f *dir, MidgardVec3f *up);
    M_HRESULT (*GetVisuals)(M_IDirect3DRMFrame *self, M_IDirect3DRMVisualArray **out_arr);
    M_HRESULT (*GetTextureTopology)(M_IDirect3DRMFrame *self, M_BOOL *u, M_BOOL *v);
    M_HRESULT (*InverseTransform)(M_IDirect3DRMFrame *self, MidgardVec3f *dst, MidgardVec3f *src);
    M_HRESULT (*Load)(M_IDirect3DRMFrame *self, void *obj, void *id, u32 flags, void *cb, void *arg);
    M_HRESULT (*LookAt)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *target, M_IDirect3DRMFrame *ref, u32 constraint);
    M_HRESULT (*Move)(M_IDirect3DRMFrame *self, f32 delta);
    M_HRESULT (*DeleteChild)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *child);
    M_HRESULT (*DeleteLight)(M_IDirect3DRMFrame *self, M_IDirect3DRMLight *light);
    M_HRESULT (*DeleteMoveCallback)(M_IDirect3DRMFrame *self, void *cb, void *arg);
    M_HRESULT (*DeleteVisual)(M_IDirect3DRMFrame *self, void *vis);
    M_D3DCOLOR (*GetSceneBackground)(M_IDirect3DRMFrame *self);
    M_HRESULT (*GetSceneBackgroundDepth)(M_IDirect3DRMFrame *self, M_IDirectDrawSurface **out_surf);
    M_D3DCOLOR (*GetSceneFogColor)(M_IDirect3DRMFrame *self);
    M_BOOL (*GetSceneFogEnable)(M_IDirect3DRMFrame *self);
    u32 (*GetSceneFogMode)(M_IDirect3DRMFrame *self);
    M_HRESULT (*GetSceneFogParams)(M_IDirect3DRMFrame *self, f32 *start, f32 *end, f32 *density);
    M_HRESULT (*SetSceneBackground)(M_IDirect3DRMFrame *self, M_D3DCOLOR color);
    M_HRESULT (*SetSceneBackgroundRGB)(M_IDirect3DRMFrame *self, f32 r, f32 g, f32 b);
    M_HRESULT (*SetSceneBackgroundDepth)(M_IDirect3DRMFrame *self, M_IDirectDrawSurface *surf);
    M_HRESULT (*SetSceneBackgroundImage)(M_IDirect3DRMFrame *self, M_IDirect3DRMTexture *tex);
    M_HRESULT (*SetSceneFogEnable)(M_IDirect3DRMFrame *self, M_BOOL enable);
    M_HRESULT (*SetSceneFogColor)(M_IDirect3DRMFrame *self, M_D3DCOLOR color);
    M_HRESULT (*SetSceneFogMode)(M_IDirect3DRMFrame *self, u32 mode);
    M_HRESULT (*SetSceneFogParams)(M_IDirect3DRMFrame *self, f32 start, f32 end, f32 density);
    M_HRESULT (*SetColor)(M_IDirect3DRMFrame *self, M_D3DCOLOR color);
    M_HRESULT (*SetColorRGB)(M_IDirect3DRMFrame *self, f32 r, f32 g, f32 b);
    u32 (*GetZbufferMode)(M_IDirect3DRMFrame *self);
    M_HRESULT (*SetMaterialMode)(M_IDirect3DRMFrame *self, u32 mode);
    M_HRESULT (*SetOrientation)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, f32 dx, f32 dy, f32 dz, f32 ux, f32 uy, f32 uz);
    M_HRESULT (*SetPosition)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z);
    M_HRESULT (*SetRotation)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, f32 x, f32 y, f32 z, f32 theta);
    M_HRESULT (*SetSortMode)(M_IDirect3DRMFrame *self, u32 mode);
    M_HRESULT (*SetTexture)(M_IDirect3DRMFrame *self, M_IDirect3DRMTexture *tex);
    M_HRESULT (*SetTextureTopology)(M_IDirect3DRMFrame *self, M_BOOL wrap_u, M_BOOL wrap_v);
    M_HRESULT (*SetVelocity)(M_IDirect3DRMFrame *self, M_IDirect3DRMFrame *ref, f32 vx, f32 vy, f32 vz, M_BOOL rot);
    M_HRESULT (*SetZbufferMode)(M_IDirect3DRMFrame *self, u32 mode);
    M_HRESULT (*Transform)(M_IDirect3DRMFrame *self, MidgardVec3f *dst, MidgardVec3f *src);
} M_IDirect3DRMFrameVtbl;

struct M_IDirect3DRMFrame {
    M_IDirect3DRMFrameVtbl *lpVtbl;
};

typedef struct M_D3DRMLOADMEMORY {
    void *memory;
    u32 size;
} M_D3DRMLOADMEMORY;

typedef struct M_DDDEVICEIDENTIFIER {
    char driver[512];
    char description[552];
} M_DDDEVICEIDENTIFIER;

typedef struct M_IDirectDraw4Vtbl {
    M_HRESULT (*QueryInterface)(M_IDirectDraw4 *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirectDraw4 *self);
    M_ULONG (*Release)(M_IDirectDraw4 *self);
    void *pad_slots[24];
    M_HRESULT (*GetDeviceIdentifier)(M_IDirectDraw4 *self, M_DDDEVICEIDENTIFIER *ident, u32 flags);
} M_IDirectDraw4Vtbl;

struct M_IDirectDraw4 {
    M_IDirectDraw4Vtbl *lpVtbl;
};

typedef struct M_IDirect3DRMAnimationSetVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMAnimationSet *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMAnimationSet *self);
    M_ULONG (*Release)(M_IDirect3DRMAnimationSet *self);
    void *pad_obj[8];
    M_HRESULT (*AddAnimation)(M_IDirect3DRMAnimationSet *self, void *anim);
    M_HRESULT (*Load)(M_IDirect3DRMAnimationSet *self, void *obj, void *id, u32 flags, void *cb, void *arg, M_IDirect3DRMFrame *root);
    M_HRESULT (*DeleteAnimation)(M_IDirect3DRMAnimationSet *self, void *anim);
    M_HRESULT (*SetTime)(M_IDirect3DRMAnimationSet *self, f32 time);
} M_IDirect3DRMAnimationSetVtbl;

struct M_IDirect3DRMAnimationSet {
    M_IDirect3DRMAnimationSetVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMUserVisualVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMUserVisual *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMUserVisual *self);
    M_ULONG (*Release)(M_IDirect3DRMUserVisual *self);
    M_HRESULT (*Clone)(M_IDirect3DRMUserVisual *self, void *outer, const M_GUID *riid, void **ppv);
    M_HRESULT (*AddDestroyCallback)(M_IDirect3DRMUserVisual *self, void *cb, void *arg);
    M_HRESULT (*DeleteDestroyCallback)(M_IDirect3DRMUserVisual *self, void *cb, void *arg);
    M_HRESULT (*SetAppData)(M_IDirect3DRMUserVisual *self, uintptr_t data);
    uintptr_t (*GetAppData)(M_IDirect3DRMUserVisual *self);
    M_HRESULT (*SetName)(M_IDirect3DRMUserVisual *self, const char *name);
    M_HRESULT (*GetName)(M_IDirect3DRMUserVisual *self, u32 *size, char *name);
    M_HRESULT (*GetClassName)(M_IDirect3DRMUserVisual *self, u32 *size, char *name);
    M_HRESULT (*Init)(M_IDirect3DRMUserVisual *self, void *fn, void *arg);
} M_IDirect3DRMUserVisualVtbl;

struct M_IDirect3DRMUserVisual {
    M_IDirect3DRMUserVisualVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMLightVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMLight *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMLight *self);
    M_ULONG (*Release)(M_IDirect3DRMLight *self);
    void *pad_obj[8];
    M_HRESULT (*SetType)(M_IDirect3DRMLight *self, u32 type);
    M_HRESULT (*SetColor)(M_IDirect3DRMLight *self, M_D3DCOLOR color);
    M_HRESULT (*SetColorRGB)(M_IDirect3DRMLight *self, f32 r, f32 g, f32 b);
    M_HRESULT (*SetRange)(M_IDirect3DRMLight *self, f32 range);
    M_HRESULT (*SetUmbra)(M_IDirect3DRMLight *self, f32 angle);
    M_HRESULT (*SetPenumbra)(M_IDirect3DRMLight *self, f32 angle);
    M_HRESULT (*SetConstantAttenuation)(M_IDirect3DRMLight *self, f32 att);
    M_HRESULT (*SetLinearAttenuation)(M_IDirect3DRMLight *self, f32 att);
    M_HRESULT (*SetQuadraticAttenuation)(M_IDirect3DRMLight *self, f32 att);
} M_IDirect3DRMLightVtbl;

struct M_IDirect3DRMLight {
    M_IDirect3DRMLightVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMShadow M_IDirect3DRMShadow;

typedef struct M_IDirect3DRMShadowVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMShadow *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMShadow *self);
    M_ULONG (*Release)(M_IDirect3DRMShadow *self);
    void *pad_obj[8];
    void *pad_visual[7];
    M_HRESULT (*Update)(M_IDirect3DRMShadow *self);
} M_IDirect3DRMShadowVtbl;

struct M_IDirect3DRMShadow {
    M_IDirect3DRMShadowVtbl *lpVtbl;
};

typedef struct M_IDirect3DRMMaterialVtbl {
    M_HRESULT (*QueryInterface)(M_IDirect3DRMMaterial *self, const M_GUID *riid, void **ppv);
    M_ULONG (*AddRef)(M_IDirect3DRMMaterial *self);
    M_ULONG (*Release)(M_IDirect3DRMMaterial *self);
    void *pad_obj[8];
    M_HRESULT (*SetPower)(M_IDirect3DRMMaterial *self, f32 power);
    M_HRESULT (*SetSpecular)(M_IDirect3DRMMaterial *self, f32 r, f32 g, f32 b);
    M_HRESULT (*SetEmissive)(M_IDirect3DRMMaterial *self, f32 r, f32 g, f32 b);
} M_IDirect3DRMMaterialVtbl;

struct M_IDirect3DRMMaterial {
    M_IDirect3DRMMaterialVtbl *lpVtbl;
};

s32 GetDeviceCaps(M_HDC hdc, s32 index);

/* Win32 / GDI / Multimedia / LZ32 / DirectX API declarations (resolved via IAT in symbol_addrs.txt) */
M_DWORD timeGetTime(void);
M_MMRESULT auxGetVolume(M_UINT device_id, M_DWORD *volume);
M_MMRESULT auxSetVolume(M_UINT device_id, M_DWORD volume);
M_MCIERROR mciSendCommandA(M_MCIDEVICEID device_id, M_UINT msg, uintptr_t cmd_param, uintptr_t param);
M_BOOL mciGetErrorStringA(M_MCIERROR error_code, char *text, M_UINT len);

s32 LZOpenFileA(char *file_name, M_OFSTRUCT *reopen_buf, M_WORD style);
s32 LZSeek(s32 hfile, s32 offset, s32 origin);
s32 LZRead(s32 hfile, char *buf, s32 len);
void LZClose(s32 hfile);

void AVIFileInit(void);
void AVIFileExit(void);
M_HRESULT AVIStreamOpenFromFileA(M_PAVISTREAM *avi, const char *file, u32 fcc_type, s32 param, M_UINT mode, void *clsid);
u32 AVIStreamRelease(M_PAVISTREAM avi);
M_HRESULT AVIStreamInfoA(M_PAVISTREAM avi, M_AVISTREAMINFOA *info, s32 size);
s32 AVIStreamLength(M_PAVISTREAM avi);
M_HRESULT AVIStreamReadFormat(M_PAVISTREAM avi, s32 pos, void *format, s32 *format_size);
M_PGETFRAME AVIStreamGetFrameOpen(M_PAVISTREAM avi, M_BITMAPINFOHEADER *wanted_fmt);
void *AVIStreamGetFrame(M_PGETFRAME pgf, s32 pos);
M_HRESULT AVIStreamGetFrameClose(M_PGETFRAME pgf);

M_HDRAWDIB DrawDibOpen(void);
M_BOOL DrawDibClose(M_HDRAWDIB hdd);
M_BOOL DrawDibDraw(
    M_HDRAWDIB hdd, M_HDC hdc, s32 x_dst, s32 y_dst, s32 dx_dst, s32 dy_dst,
    M_BITMAPINFOHEADER *bmi, void *bits, s32 x_src, s32 y_src, s32 dx_src, s32 dy_src, M_UINT flags);

M_HRESULT DirectInputCreateA(M_HINSTANCE hinst, M_DWORD version, M_IDirectInput **out_di, void *outer);
M_HRESULT DirectDrawEnumerateA(void *callback, void *context);
M_HRESULT DirectDrawCreate(M_GUID *guid, M_IDirectDraw **out_dd, void *outer);
M_HRESULT DirectSoundEnumerateA(void *callback, void *context);
M_HRESULT DirectSoundCreate(M_GUID *guid, M_IDirectSound **out_ds, void *outer);
M_HRESULT Direct3DRMCreate(M_IDirect3DRM **out_d3drm);

MidgardVec3f *D3DRMVectorAdd(MidgardVec3f *dst, const MidgardVec3f *a, const MidgardVec3f *b);
MidgardVec3f *D3DRMVectorSubtract(MidgardVec3f *dst, const MidgardVec3f *a, const MidgardVec3f *b);
MidgardVec3f *D3DRMVectorRandom(MidgardVec3f *dst);
f32 D3DRMVectorModulus(const MidgardVec3f *v);
M_D3DCOLOR D3DRMCreateColorRGB(f32 r, f32 g, f32 b);

M_HINSTANCE GetModuleHandleA(const char *module_name);
M_DWORD GetModuleFileNameA(M_HINSTANCE hmod, char *buf, M_DWORD size);
M_HANDLE CreateFileA(const char *name, M_DWORD access, M_DWORD share, void *sec, M_DWORD disp, M_DWORD flags, M_HANDLE tmpl);
M_BOOL WriteFile(M_HANDLE file, const void *buf, M_DWORD bytes_to_write, M_DWORD *bytes_written, void *overlapped);
M_BOOL ReadFile(M_HANDLE file, void *buf, M_DWORD bytes_to_read, M_DWORD *bytes_read, void *overlapped);
M_DWORD SetFilePointer(M_HANDLE file, s32 dist, s32 *dist_high, M_DWORD move_method);
M_DWORD GetFileSize(M_HANDLE file, M_DWORD *high);
M_BOOL CloseHandle(M_HANDLE handle);
M_BOOL DeleteFileA(const char *file_name);
M_HANDLE FindFirstFileA(const char *pattern, M_WIN32_FIND_DATAA *data);
M_BOOL FindNextFileA(M_HANDLE find_handle, M_WIN32_FIND_DATAA *data);
M_BOOL FindClose(M_HANDLE find_handle);
M_DWORD GetLogicalDrives(void);
M_UINT GetDriveTypeA(const char *root_path);
M_HANDLE CreateThread(void *sec, size_t stack_size, void *start_addr, void *param, M_DWORD flags, M_DWORD *thread_id);
void ExitThread(M_DWORD exit_code);
M_BOOL TerminateThread(M_HANDLE thread, M_DWORD exit_code);
M_BOOL GetExitCodeThread(M_HANDLE thread, M_DWORD *exit_code);
M_DWORD WaitForSingleObject(M_HANDLE handle, M_DWORD ms);
void Sleep(M_DWORD ms);

M_HLOCAL LocalAlloc(M_UINT flags, size_t bytes);
M_HLOCAL LocalReAlloc(M_HLOCAL mem, size_t bytes, M_UINT flags);
void *LocalLock(M_HLOCAL mem);
M_BOOL LocalUnlock(M_HLOCAL mem);
M_HLOCAL LocalFree(M_HLOCAL mem);
M_HGLOBAL GlobalAlloc(M_UINT flags, size_t bytes);
void *GlobalLock(M_HGLOBAL mem);
M_BOOL GlobalUnlock(M_HGLOBAL mem);
M_HGLOBAL GlobalFree(M_HGLOBAL mem);

char *lstrcpyA(char *dst, const char *src);
char *lstrcpynA(char *dst, const char *src, s32 max_chars);
char *lstrcatA(char *dst, const char *src);
s32 lstrlenA(const char *str);
s32 lstrcmpA(const char *a, const char *b);
s32 lstrcmpiA(const char *a, const char *b);

s32 RegOpenKeyExA(M_HKEY key, const char *sub_key, M_DWORD options, M_DWORD sam, M_HKEY *out_key);
s32 RegCreateKeyExA(M_HKEY key, const char *sub_key, M_DWORD reserved, char *cls, M_DWORD opts, M_DWORD sam, void *sec, M_HKEY *out_key, M_DWORD *disp);
s32 RegQueryValueExA(M_HKEY key, const char *value_name, M_DWORD *reserved, M_DWORD *type, u8 *data, M_DWORD *cb_data);
s32 RegSetValueExA(M_HKEY key, const char *value_name, M_DWORD reserved, M_DWORD type, const u8 *data, M_DWORD cb_data);
s32 RegCloseKey(M_HKEY key);

s32 wsprintfA(char *out, const char *fmt, ...);
s32 wvsprintfA(char *out, const char *fmt, void *arglist);
char *CharNextA(const char *p);
char *CharPrevA(const char *start, const char *current);
M_BOOL SetRect(M_RECT *rc, s32 left, s32 top, s32 right, s32 bottom);
M_BOOL CopyRect(M_RECT *dst, const M_RECT *src);
M_BOOL OffsetRect(M_RECT *rc, s32 dx, s32 dy);
M_BOOL IntersectRect(M_RECT *dst, const M_RECT *src1, const M_RECT *src2);
M_BOOL GetClientRect(M_HWND hwnd, M_RECT *rc);
M_BOOL GetWindowRect(M_HWND hwnd, M_RECT *rc);
M_BOOL ClientToScreen(M_HWND hwnd, M_POINT *pt);
M_BOOL AdjustWindowRectEx(M_RECT *rc, M_DWORD style, M_BOOL menu, M_DWORD ex_style);
M_LONG GetWindowLongA(M_HWND hwnd, s32 index);
M_LONG SetWindowLongA(M_HWND hwnd, s32 index, M_LONG value);
M_BOOL SetWindowPos(M_HWND hwnd, M_HWND insert_after, s32 x, s32 y, s32 cx, s32 cy, M_UINT flags);
M_BOOL ShowWindow(M_HWND hwnd, s32 cmd);
M_BOOL UpdateWindow(M_HWND hwnd);
M_BOOL RedrawWindow(M_HWND hwnd, const M_RECT *rc, M_HANDLE rgn, M_UINT flags);
M_BOOL DestroyWindow(M_HWND hwnd);
M_HWND GetActiveWindow(void);
M_HMENU GetMenu(M_HWND hwnd);
M_BOOL CheckMenuItem(M_HMENU menu, M_UINT id, M_UINT check);
M_BOOL EnableMenuItem(M_HMENU menu, M_UINT id, M_UINT enable);
M_BOOL DrawMenuBar(M_HWND hwnd);
M_BOOL IsIconic(M_HWND hwnd);
M_INT ShowCursor(M_BOOL show);
s32 GetSystemMetrics(s32 index);
M_HICON LoadIconA(M_HINSTANCE inst, const char *name);
M_HCURSOR LoadCursorA(M_HINSTANCE inst, const char *name);
M_HBITMAP LoadBitmapA(M_HINSTANCE inst, const char *name);
M_HANDLE LoadImageA(M_HINSTANCE inst, const char *name, M_UINT type, s32 cx, s32 cy, M_UINT load_flags);
M_HACCEL LoadAcceleratorsA(M_HINSTANCE inst, const char *table_name);
u16 RegisterClassA(const M_WNDCLASSA *wc);
u16 RegisterClassExA(const M_WNDCLASSEXA *wc);
M_BOOL UnregisterClassA(const char *class_name, M_HINSTANCE inst);
M_HWND CreateWindowExA(M_DWORD ex_style, const char *cls, const char *title, M_DWORD style, s32 x, s32 y, s32 w, s32 h, M_HWND parent, M_HMENU menu, M_HINSTANCE inst, void *param);
M_LRESULT DefWindowProcA(M_HWND hwnd, M_UINT msg, M_WPARAM wp, M_LPARAM lp);
M_LRESULT SendMessageA(M_HWND hwnd, M_UINT msg, M_WPARAM wp, M_LPARAM lp);
void PostQuitMessage(s32 exit_code);
M_BOOL GetMessageA(M_MSG *msg, M_HWND hwnd, M_UINT min_f, M_UINT max_f);
M_BOOL PeekMessageA(M_MSG *msg, M_HWND hwnd, M_UINT min_f, M_UINT max_f, M_UINT remove);
M_BOOL TranslateMessage(const M_MSG *msg);
M_LRESULT DispatchMessageA(const M_MSG *msg);
s32 TranslateAcceleratorA(M_HWND hwnd, M_HACCEL acc, M_MSG *msg);
M_UINT SetTimer(M_HWND hwnd, size_t id, M_UINT elapse_ms, void *timer_proc);
M_BOOL KillTimer(M_HWND hwnd, size_t id);
s32 MessageBoxA(M_HWND hwnd, const char *text, const char *caption, M_UINT type);
s32 DialogBoxParamA(M_HINSTANCE inst, const char *tmpl, M_HWND parent, void *dlg_proc, M_LPARAM init_param);
M_HWND CreateDialogParamA(M_HINSTANCE inst, const char *tmpl, M_HWND parent, void *dlg_proc, M_LPARAM init_param);
M_BOOL EndDialog(M_HWND dlg, s32 result);
M_HWND GetDlgItem(M_HWND dlg, s32 id);
s32 GetDlgCtrlID(M_HWND ctrl);
M_LRESULT SendDlgItemMessageA(M_HWND dlg, s32 id, M_UINT msg, M_WPARAM wp, M_LPARAM lp);
M_BOOL SetDlgItemTextA(M_HWND dlg, s32 id, const char *text);
M_BOOL EnableWindow(M_HWND hwnd, M_BOOL enable);
M_BOOL CheckRadioButton(M_HWND dlg, s32 first_id, s32 last_id, s32 check_id);
M_UINT IsDlgButtonChecked(M_HWND dlg, s32 id);
M_BOOL OpenClipboard(M_HWND hwnd);
M_BOOL EmptyClipboard(void);
M_HANDLE SetClipboardData(M_UINT fmt, M_HANDLE mem);
M_BOOL CloseClipboard(void);
M_HDC GetDC(M_HWND hwnd);
s32 ReleaseDC(M_HWND hwnd, M_HDC hdc);

M_HDC CreateCompatibleDC(M_HDC hdc);
M_BOOL DeleteDC(M_HDC hdc);
M_HBITMAP CreateCompatibleBitmap(M_HDC hdc, s32 w, s32 h);
M_HGDIOBJ SelectObject(M_HDC hdc, M_HGDIOBJ obj);
M_BOOL DeleteObject(M_HGDIOBJ obj);
s32 GetObjectA(M_HGDIOBJ obj, s32 size, void *buf);
M_BOOL BitBlt(M_HDC dst, s32 x, s32 y, s32 w, s32 h, M_HDC src, s32 sx, s32 sy, M_DWORD rop);
M_BOOL StretchBlt(M_HDC dst, s32 dx, s32 dy, s32 dw, s32 dh, M_HDC src, s32 sx, s32 sy, s32 sw, s32 sh, M_DWORD rop);
s32 GetDIBits(M_HDC hdc, M_HBITMAP bmp, M_UINT start, M_UINT lines, void *bits, void *bmi, M_UINT usage);
M_UINT GetDIBColorTable(M_HDC hdc, M_UINT start, M_UINT entries, M_RGBQUAD *colors);
M_HFONT CreateFontIndirectA(const M_LOGFONTA *lf);
s32 SetBkMode(M_HDC hdc, s32 mode);
M_COLORREF SetTextColor(M_HDC hdc, M_COLORREF color);
M_COLORREF GetTextColor(M_HDC hdc);
M_BOOL GetTextExtentPoint32A(M_HDC hdc, const char *str, s32 len, M_TEXTMETRIC_SIZE *out_sz);
M_BOOL ExtTextOutA(M_HDC hdc, s32 x, s32 y, M_UINT opts, const M_RECT *rc, const char *str, M_UINT count, const s32 *dx);

#endif /* MIDGARD_TYPES_WIN32_DX_H */
