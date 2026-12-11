#ifndef MIDGARD_VFS_PAK_LOADER_H
#define MIDGARD_VFS_PAK_LOADER_H

/* =========================================================================
 * Packed Archive (game%02d.dat) Loader, Registry Config & Path Helpers
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/vfs.h"

typedef enum MidgardAssetPathCategory {
    MIDGARD_ASSET_RAW_PATH = 0,
    MIDGARD_ASSET_BITMAP = 1,
    MIDGARD_ASSET_WAVE = 2,
    MIDGARD_ASSET_CREATURE_ANM = 3,
    MIDGARD_ASSET_CREATURE_MESH = 4,
    MIDGARD_ASSET_ITEM_MESH = 5,
    MIDGARD_ASSET_MUSIC_BGM = 6,
    MIDGARD_ASSET_MOVIE = 7,
    MIDGARD_ASSET_TEXTURE = 8,
    MIDGARD_ASSET_TOWN = 9,
    MIDGARD_ASSET_STAGE_SUBDIR = 10,
    MIDGARD_ASSET_DIRECT_NAME = 11
} MidgardAssetPathCategory;

char *Vfs_LoadPackedAsset(const char *asset_path, size_t *out_size);
u32 Vfs_ExtractPackedAsset(void);
u32 Vfs_WriteRawFile(const char *file_path, const void *data, M_DWORD byte_count);
s32 Util_NextRandomRange(s32 modulus);
u32 Config_ReadRegistryValue(const char *sub_key, const char *value_name, void *out_data);
u32 Config_ReadRegistryDword(const char *sub_key, const char *value_name);
u32 Config_WriteRegistryValue(const char *sub_key, const char *value_name, M_DWORD value_type, const void *data, M_DWORD byte_count);
void Config_WriteRegistryDword(const char *sub_key, const char *value_name, u32 value);
M_HFONT Gdi_CreateFontSized(const M_LOGFONTA *log_font, s32 height);
u32 Audio_FindMusicDrivePath(M_HWND hwnd, s32 interactive);
void Audio_FormatBgmTrackPath(s32 track_id, u32 loop_flag, u32 start_paused_flag);
void Audio_PlayBgmTrackDefault(s32 track_id, u32 loop_flag);
char *Vfs_FormatAssetPath(s32 category, ...);
char *Vfs_BuildExeRelativePath(const char *path);

#endif /* MIDGARD_VFS_PAK_LOADER_H */
