#ifndef MIDGARD_ACTORS_NPC_DIALOGUE_H
#define MIDGARD_ACTORS_NPC_DIALOGUE_H

/* =========================================================================
 * Billboard Sprite Visuals & Dungeon Monster / Boss AI State Machine
 * ========================================================================= */

#include "common.h"
#include "types/win32_dx.h"
#include "types/math.h"
#include "types/actor.h"

void NpcEvent_TransformWorldToScreen(
    M_IDirect3DRMFrame *frame, MidgardVec4f *out_proj, f32 x, f32 y, f32 z);
void NpcEvent_BuildSpriteVertex(
    M_IDirect3DRMFrame *frame, M_SCREEN_QUAD_VERTEX *out_vert,
    f32 x, f32 y, f32 z, u32 color, u32 specular, f32 u, f32 v);
void *Npc_LoadPortraitSurface(void *out_frame, void *parent_frame, s32 portrait_id);
void NpcEvent_BillboardMoveCallback(M_IDirect3DRMFrame *frame, void *ctx, f32 delta_s);
void NpcEvent_BillboardParentDestroyCb(void *obj, void *ctx);
void NpcEvent_BillboardSelfDestroyCb(void *obj, void *ctx);
void *NpcEvent_ClearQuadHelper(MidgardD3dTextureHolder *holder);
void NpcEvent_RepeatCallback(void *array_base, u32 elem_size, s32 count, void (*cb)(void *elem));
u32 NpcEvent_GetD3dTextureHandle(MidgardD3dTextureHolder *holder);
void NpcEvent_UpdateBossMonsterAi(MidgardNpcActor *npc);
u32 NpcEvent_SelectMonsterAiAction(MidgardNpcActor *npc, s32 ai_behavior);
void Npc_UpdateDungeonMonsterAi(void *npc_actor, s32 ai_behavior, const MidgardVec3f *home_pos);

#endif /* MIDGARD_ACTORS_NPC_DIALOGUE_H */
