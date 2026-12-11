#ifndef MIDGARD_DUNGEON_DUNGEON_STAGE_H
#define MIDGARD_DUNGEON_DUNGEON_STAGE_H

/* =========================================================================
 * Stage Props Placement, Prop Bounds Testing, Automap Allocation & Cleanup
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/dungeon.h"

void Dungeon_SetupStageProps(void *idx_ptr, s32 room_idx, M_IDirect3DRMFrame **out_frame);
u32 DungeonStage_IsPropEnabled(s32 prop_idx);
u32 DungeonStage_TestPointInPropBounds(
    const MidgardDungeonRoom *room, s32 cell_x, s32 cell_z, f32 margin, f32 test_x, f32 test_z);
void Dungeon_ClearStageActors(void);
void Dungeon_CleanupCachedFloorFiles(void);
char *DungeonStage_BuildExeRelativePath(char *path);
void Dungeon_ResetStageProgress(void);
void Dungeon_FreeFloorData(void);

#endif /* MIDGARD_DUNGEON_DUNGEON_STAGE_H */
