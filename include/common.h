#ifndef MIDGARD_COMMON_H
#define MIDGARD_COMMON_H

/* =========================================================================
 * Midgard (English v1.0) Common Types, Constants & Layout Assertions
 * ========================================================================= */

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t  u8;
typedef int8_t   s8;
typedef uint16_t u16;
typedef int16_t  s16;
typedef uint32_t u32;
typedef int32_t  s32;
typedef uint64_t u64;
typedef int64_t  s64;
typedef float    f32;
typedef double   f64;

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

#ifndef ABS
#define ABS(x) ((x) < 0 ? -(x) : (x))
#endif
#ifndef MIN
#define MIN(a, b) (((a) < (b)) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#endif
#ifndef ARRAY_COUNT
#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))
#endif

#if defined(__i386__) || defined(_M_IX86)
#define MIDGARD_ASSERT_X86_LAYOUT(cond, msg) _Static_assert((cond), msg)
#else
#define MIDGARD_ASSERT_X86_LAYOUT(cond, msg)
#endif

#define MIDGARD_DEG_TO_RAD 0.017453292519943295f
#define MIDGARD_RAD_TO_DEG 57.29577951308232f
#define MIDGARD_PI         3.14159265358979323846f

#endif /* MIDGARD_COMMON_H */
