/* Types shared by the generated meshes, the game core and every platform layer. */
#ifndef CR_TYPES_H
#define CR_TYPES_H
#include <stdint.h>
#include <stdbool.h>

typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t s16;

typedef int8_t s8;

/* 24 bytes. n: normal, 127 = 1. nw: shading (0 matte, 1 gloss, 2 metal, 3 unlit), or line weight in an outline.
 * a >= 250 && a < 255 marks a repaintable vertex (250 + tone). u, v: 2048 = the whole texture. */
typedef struct { float x, y, z; s8 nx, ny, nz, nw; u8 r, g, b, a; s16 u, v; } Vtx;
typedef struct { const Vtx *v; const u16 *i; int nv, ni, no, page; } Mesh; /* ni indices of body, then no of ink outline; page: its picture, 0 atlas, 1 cars, 2 and more: place_*.png in the order of PlaceId */
typedef struct { u8 r, g, b; } Rgb;
typedef struct { float m[3][4]; } Mat34; /* p' = m * (p, 1) */
#endif
