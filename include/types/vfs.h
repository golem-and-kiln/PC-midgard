#ifndef MIDGARD_TYPES_VFS_H
#define MIDGARD_TYPES_VFS_H

/* =========================================================================
 * LZ32 Packed Archive (game%02d.dat) & Registry Config Types
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"

typedef struct MidgardPakIndexEntry {
    u16 record_size;
    u16 archive_index;
    u32 data_offset;
    u32 uncompressed_size;
    char file_name[64];
} MidgardPakIndexEntry;

typedef struct MidgardVfsState {
    M_HLOCAL index_table_handle;
    u32 index_total_bytes;
    u32 rng_seed;
    s32 has_seeded_rng;
    char exe_dir[260];
    char formatted_path_buf[260];
    char exe_rel_path_buf[260];
} MidgardVfsState;

#endif /* MIDGARD_TYPES_VFS_H */
