/* Types shared by the generated meshes, the game core and every platform layer. */
#ifndef CR_TYPES_H
#define CR_TYPES_H
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;

/* 16 bytes. a >= 250 && a < 255 marks a repaintable vertex (250 + tone). */
typedef struct { float x, y, z; u8 r, g, b, a; } Vtx;
typedef struct { const Vtx *v; const u16 *i; int nv, ni; } Mesh;
typedef struct { u8 r, g, b; } Rgb;
typedef struct { float m[3][4]; } Mat34; /* p' = m * (p, 1) */
#endif
