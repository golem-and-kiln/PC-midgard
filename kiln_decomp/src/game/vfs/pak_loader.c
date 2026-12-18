/* LZ32 packed archive asset loader, registry configuration and path utilities. */

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "game_globals.h"
#include "vfs/pak_loader.h"
#include "audio/bgm_player.h"

static const char *const s_asset_path_formats[12] = {
    "%s",
    "bitmap\\%s.bmp",
    "wave\\%s.wav",
    "model\\creature\\%s.anm",
    "model\\creature\\%s.x",
    "model\\item\\%s.x",
    "music\\bgm%02d.wav",
    "movie\\%s.avi",
    "texture\\%s",
    "town\\%s",
    "%02d\\%s",
    "%s"
};

static s32 Vfs_StrnicmpAscii(const char *lhs, const char *rhs, s32 count)
{
    s32 i;

    for (i = 0; i < count; i++) {
        u8 ca = (u8)lhs[i];
        u8 cb = (u8)rhs[i];

        if (ca == 0 && cb == 0) {
            return 0;
        }
        if (ca >= 'A' && ca <= 'Z') {
            ca = (u8)(ca + ('a' - 'A'));
        }
        if (cb >= 'A' && cb <= 'Z') {
            cb = (u8)(cb + ('a' - 'A'));
        }
        if (ca != cb) {
            return (ca < cb) ? -1 : 1;
        }
        if (ca == 0) {
            return 0;
        }
    }
    return 0;
}

char *Vfs_LoadPackedAsset(const char *asset_path, size_t *out_size)
{
    char resolved_path[260];
    char work_path[260];
    M_WIN32_FIND_DATAA find_data;
    M_OFSTRUCT of_buf;
    M_HANDLE find_handle;
    s32 lz_file = -1;
    s32 from_pak = 0;
    s32 root_len;
    size_t asset_size = 0;
    char *alloc_buf;
    s32 bytes_read;
    const char *base_dir;

    of_buf.bytes = 0x88;
    lstrcpyA(work_path, asset_path);
    base_dir = Vfs_FormatAssetPath(MIDGARD_ASSET_RAW_PATH, "");
    lstrcpyA(resolved_path, base_dir);
    root_len = lstrlenA(resolved_path);

    if (Vfs_StrnicmpAscii(resolved_path, work_path, root_len) == 0) {
        find_handle = FindFirstFileA(work_path, &find_data);
        if (find_handle != M_INVALID_HANDLE_VALUE) {
            FindClose(find_handle);
        }
        if (find_handle == M_INVALID_HANDLE_VALUE || (find_data.file_attributes & 0x10U) != 0) {
            u8 *cursor;

            if (g_vfs_state.index_table_handle == NULL) {
                Vfs_ExtractPackedAsset();
            }
            cursor = (u8 *)LocalLock(g_vfs_state.index_table_handle);
            while (cursor != NULL) {
                MidgardPakIndexEntry *entry = (MidgardPakIndexEntry *)cursor;
                if (entry->record_size == 0) {
                    break;
                }
                root_len = lstrlenA(resolved_path);
                if (lstrcmpiA(work_path + root_len, entry->file_name) == 0) {
                    const char *pak_full_path;
                    wsprintfA(resolved_path, "game%02d.dat", (u32)entry->archive_index);
                    pak_full_path = Vfs_FormatAssetPath(MIDGARD_ASSET_RAW_PATH, resolved_path);
                    lstrcpyA(resolved_path, pak_full_path);
                    lz_file = LZOpenFileA(resolved_path, &of_buf, 0);
                    asset_size = (size_t)entry->uncompressed_size;
                    LZSeek(lz_file, (s32)entry->data_offset, 0);
                    from_pak = 1;
                    break;
                }
                cursor += entry->record_size;
            }
            LocalUnlock(g_vfs_state.index_table_handle);
        }
    }

    if (from_pak == 0) {
        lz_file = LZOpenFileA(work_path, &of_buf, 0);
        if (lz_file < 0) {
            return NULL;
        }
        asset_size = (size_t)LZSeek(lz_file, 0, M_FILE_END);
        LZSeek(lz_file, 0, M_FILE_BEGIN);
    }

    alloc_buf = (char *)LocalAlloc(M_LMEM_ZEROINIT, asset_size);
    if (alloc_buf == NULL) {
        LZClose(lz_file);
        return NULL;
    }

    bytes_read = LZRead(lz_file, alloc_buf, (s32)asset_size);
    LZClose(lz_file);
    if (bytes_read < (s32)asset_size) {
        LocalFree(alloc_buf);
        return NULL;
    }

    if (out_size != NULL) {
        *out_size = asset_size;
    }
    return alloc_buf;
}

u32 Vfs_ExtractPackedAsset(void)
{
    char pak_path[260];
    M_OFSTRUCT of_buf;
    s32 archive_index = 0;
    s32 total_bytes = 0;
    s32 chunk_bytes = 0;

    of_buf.bytes = 0x88;
    if (g_vfs_state.index_table_handle != NULL) {
        LocalFree(g_vfs_state.index_table_handle);
        g_vfs_state.index_table_handle = NULL;
    }

    g_vfs_state.index_table_handle = LocalAlloc(M_LHND, 16);
    if (g_vfs_state.index_table_handle == NULL) {
        return 0;
    }

    for (;;) {
        const char *full_path;
        s32 lz_file;
        u8 *base_ptr;
        u8 *cursor;
        M_HLOCAL resized;

        wsprintfA(pak_path, "game%02d.dat", archive_index);
        full_path = Vfs_FormatAssetPath(MIDGARD_ASSET_RAW_PATH, pak_path);
        lstrcpyA(pak_path, full_path);
        lz_file = LZOpenFileA(pak_path, &of_buf, 0);
        if (lz_file < 0) {
            break;
        }

        LZRead(lz_file, (char *)&chunk_bytes, 4);
        resized = LocalReAlloc(g_vfs_state.index_table_handle, (size_t)(total_bytes + 16 + chunk_bytes), M_LMEM_ZEROINIT);
        if (resized == NULL) {
            LZClose(lz_file);
            return 0;
        }
        g_vfs_state.index_table_handle = resized;

        base_ptr = (u8 *)LocalLock(g_vfs_state.index_table_handle);
        cursor = base_ptr + total_bytes;
        LZRead(lz_file, (char *)cursor, chunk_bytes);
        for (;;) {
            MidgardPakIndexEntry *entry = (MidgardPakIndexEntry *)cursor;
            if (entry->record_size == 0) {
                break;
            }
            entry->archive_index = (u16)archive_index;
            cursor += entry->record_size;
        }
        total_bytes += chunk_bytes;
        LocalUnlock(g_vfs_state.index_table_handle);
        LZClose(lz_file);
        archive_index++;
    }

    g_vfs_state.index_total_bytes = (u32)total_bytes;
    return 1;
}

u32 Vfs_WriteRawFile(const char *file_path, const void *data, M_DWORD byte_count)
{
    M_HANDLE file_handle;
    M_DWORD written = 0;
    u32 ok = 0;

    file_handle = CreateFileA(
        file_path, M_GENERIC_WRITE, 0, NULL, M_OPEN_ALWAYS, M_FILE_ATTRIBUTE_NORMAL, NULL);
    if (file_handle != M_INVALID_HANDLE_VALUE) {
        if (WriteFile(file_handle, data, byte_count, &written, NULL) != 0 && written == byte_count) {
            ok = 1;
        }
        CloseHandle(file_handle);
    }
    return ok;
}

s32 Util_NextRandomRange(s32 modulus)
{
    s32 roll;

    if (g_vfs_state.has_seeded_rng == 0) {
        g_vfs_state.rng_seed = timeGetTime();
        g_vfs_state.has_seeded_rng = 1;
    }
    g_vfs_state.rng_seed = g_vfs_state.rng_seed * 214013U + 2531011U;
    roll = (s32)((g_vfs_state.rng_seed >> 16) & 0x7FFFU);
    return (modulus > 0) ? (roll % modulus) : 0;
}

u32 Config_ReadRegistryValue(const char *sub_key, const char *value_name, void *out_data)
{
    M_HKEY reg_key = NULL;
    M_DWORD value_size = 0;
    char key_path[256];

    wsprintfA(key_path, "Software\\%s\\%s", "BAROQUE", "Midgard");
    if (sub_key != NULL && sub_key[0] != '\0') {
        lstrcatA(key_path, "\\");
        lstrcatA(key_path, sub_key);
    }

    if (RegOpenKeyExA(M_HKEY_CURRENT_USER, key_path, 0, M_KEY_ALL_ACCESS, &reg_key) != 0) {
        return 0;
    }

    if (RegQueryValueExA(reg_key, value_name, NULL, NULL, NULL, &value_size) == 0) {
        RegQueryValueExA(reg_key, value_name, NULL, NULL, (u8 *)out_data, &value_size);
        RegCloseKey(reg_key);
        return 1;
    }

    RegCloseKey(reg_key);
    return 0;
}

u32 Config_ReadRegistryDword(const char *sub_key, const char *value_name)
{
    u32 value = 0;

    if (Config_ReadRegistryValue(sub_key, value_name, &value) == 0) {
        value = 0;
    }
    return value;
}

u32 Config_WriteRegistryValue(const char *sub_key, const char *value_name, M_DWORD value_type, const void *data, M_DWORD byte_count)
{
    M_HKEY reg_key = NULL;
    M_DWORD disposition = 0;
    char key_path[256];
    const u8 *bytes = (const u8 *)data;
    u32 ok = 0;

    wsprintfA(key_path, "Software\\%s\\%s", "BAROQUE", "Midgard");
    if (sub_key != NULL && sub_key[0] != '\0') {
        lstrcatA(key_path, "\\");
        lstrcatA(key_path, sub_key);
    }

    if (RegCreateKeyExA(M_HKEY_CURRENT_USER, key_path, 0, NULL, 0, M_KEY_ALL_ACCESS, NULL, &reg_key, &disposition) != 0) {
        return 0;
    }

    if (byte_count == 0) {
        if (value_type == M_REG_SZ) {
            byte_count = (M_DWORD)(lstrlenA((const char *)bytes) + 1);
        } else if (value_type == M_REG_DWORD) {
            byte_count = 4;
        } else if (value_type == 7U) {
            while (!(bytes[byte_count] == 0 && bytes[byte_count + 1] == 0)) {
                byte_count++;
            }
            byte_count += 2;
        }
    }

    if (RegSetValueExA(reg_key, value_name, 0, value_type, bytes, byte_count) == 0) {
        ok = 1;
    }
    RegCloseKey(reg_key);
    return ok;
}

void Config_WriteRegistryDword(const char *sub_key, const char *value_name, u32 value)
{
    u8 raw[4];

    raw[0] = (u8)(value & 0xFFU);
    raw[1] = (u8)((value >> 8) & 0xFFU);
    raw[2] = (u8)((value >> 16) & 0xFFU);
    raw[3] = (u8)((value >> 24) & 0xFFU);
    Config_WriteRegistryValue(sub_key, value_name, M_REG_DWORD, raw, 0);
}

M_HFONT Gdi_CreateFontSized(const M_LOGFONTA *log_font, s32 height)
{
    M_LOGFONTA sized_font = *log_font;

    sized_font.height = height;
    return CreateFontIndirectA(&sized_font);
}

u32 Audio_FindMusicDrivePath(M_HWND hwnd, s32 interactive)
{
    char probe_path[260];
    M_WIN32_FIND_DATAA find_data;

    for (;;) {
        while (Config_ReadRegistryDword("Main", "MusicDevice") != 0) {
            s32 created;
            if (interactive == 0) {
                g_bgm_state.music_root_dir[0] = '@';
                return 1;
            }
            created = Audio_CreateBgmWindow(g_app_state.main_hwnd, 0);
            if (created != 0 ||
                MessageBoxA(hwnd, "Please insert the Midgard music CD.", "Warning!", 0x35U) != 4) {
                Audio_SetBgmVolume(100U);
                g_bgm_state.music_root_dir[0] = '@';
                return 1;
            }
        }

        g_bgm_state.music_root_dir[0] = '\0';
        {
            s32 drive_idx;
            M_DWORD drives_mask = GetLogicalDrives();
            for (drive_idx = 0; drive_idx < 25; drive_idx++) {
                if ((drives_mask & (1U << ((u32)drive_idx & 0x1FU))) != 0) {
                    wsprintfA(probe_path, "%<local-path>", 'a' + drive_idx);
                    if (GetDriveTypeA(probe_path) == 5U) {
                        M_HANDLE find_handle;
                        wsprintfA(probe_path, "%<path/to/bgm??.wav>", 'a' + drive_idx);
                        find_handle = FindFirstFileA(probe_path, &find_data);
                        if (find_handle != M_INVALID_HANDLE_VALUE) {
                            FindClose(find_handle);
                            wsprintfA(g_bgm_state.music_root_dir, "%<path/to/music>", 'a' + drive_idx);
                            break;
                        }
                    }
                }
            }
        }

        if (g_bgm_state.music_root_dir[0] != '\0' ||
            MessageBoxA(hwnd, "Please insert the Midgard game CD.", "Warning!", 0x35U) != 4) {
            if (interactive == 0) {
                return 1;
            }
            Audio_CreateBgmWindow(g_app_state.main_hwnd, 1);
            Audio_SetBgmVolume(100U);
            return 1;
        }
    }
}

void Audio_FormatBgmTrackPath(s32 track_id, u32 loop_flag, u32 start_paused_flag)
{
    char wav_path[260];

    if (g_bgm_state.music_root_dir[0] != '\0') {
        wsprintfA(wav_path, "%s\\bgm%02d.wav", g_bgm_state.music_root_dir, track_id);
        Audio_PlayBgm(track_id + 1, wav_path, loop_flag, (s32)start_paused_flag);
    }
}

void Audio_PlayBgmTrackDefault(s32 track_id, u32 loop_flag)
{
    Audio_FormatBgmTrackPath(track_id, loop_flag, 1U);
}

char *Vfs_FormatAssetPath(s32 category, ...)
{
    va_list args;
    const char *fmt = s_asset_path_formats[category];

    va_start(args, category);
    vsnprintf(g_vfs_state.formatted_path_buf, sizeof(g_vfs_state.formatted_path_buf), fmt, args);
    va_end(args);

    return Vfs_BuildExeRelativePath(g_vfs_state.formatted_path_buf);
}

char *Vfs_BuildExeRelativePath(const char *path)
{
    const char *scan;

    if (path[1] == ':') {
        return (char *)path;
    }

    if (g_vfs_state.exe_dir[0] == '\0') {
        s32 len;
        GetModuleFileNameA(NULL, g_vfs_state.exe_dir, sizeof(g_vfs_state.exe_dir));
        len = lstrlenA(g_vfs_state.exe_dir);
        scan = g_vfs_state.exe_dir + len;
        while (scan > g_vfs_state.exe_dir && *scan != '\\') {
            scan = CharPrevA(g_vfs_state.exe_dir, scan);
        }
        g_vfs_state.exe_dir[(s32)(scan - g_vfs_state.exe_dir)] = '\0';
    }

    wsprintfA(g_vfs_state.exe_rel_path_buf, "%s\\%s", g_vfs_state.exe_dir, path);
    return g_vfs_state.exe_rel_path_buf;
}
