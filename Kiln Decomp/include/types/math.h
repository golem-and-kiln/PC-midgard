#ifndef MIDGARD_TYPES_MATH_H
#define MIDGARD_TYPES_MATH_H

/* =========================================================================
 * 2D / 3D Math Vectors, Matrices, Bounds & Fixed Helpers
 * ========================================================================= */

#include "common.h"

typedef struct MidgardVec2f {
    f32 x;
    f32 y;
} MidgardVec2f;

typedef struct MidgardVec3f {
    f32 x;
    f32 y;
    f32 z;
} MidgardVec3f;

typedef struct MidgardVec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} MidgardVec4f;

typedef struct MidgardBox3f {
    MidgardVec3f min;
    MidgardVec3f max;
} MidgardBox3f;

typedef struct MidgardMatrix4f {
    f32 m[4][4];
} MidgardMatrix4f;

typedef struct MidgardIntPoint {
    s32 x;
    s32 y;
} MidgardIntPoint;

typedef struct MidgardIntSize {
    s32 w;
    s32 h;
} MidgardIntSize;

MIDGARD_ASSERT_X86_LAYOUT(sizeof(MidgardVec3f) == 12, "MidgardVec3f must be 12 bytes");
MIDGARD_ASSERT_X86_LAYOUT(sizeof(MidgardBox3f) == 24, "MidgardBox3f must be 24 bytes");
MIDGARD_ASSERT_X86_LAYOUT(sizeof(MidgardMatrix4f) == 64, "MidgardMatrix4f must be 64 bytes");

#endif /* MIDGARD_TYPES_MATH_H */
