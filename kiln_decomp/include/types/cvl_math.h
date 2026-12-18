#ifndef CVL_MATH_H
#define CVL_MATH_H

#include "common.h"

typedef struct Vec2f {
    f32 x;
    f32 y;
} Vec2f;

typedef struct Vec3f {
    f32 x;
    f32 y;
    f32 z;
} Vec3f;

typedef struct Vec3s {
    s16 x;
    s16 y;
    s16 z;
} Vec3s;

typedef struct Vec4f {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
} Vec4f;

typedef struct CvlMtx4f {
    f32 m[4][4];
} CvlMtx4f;

typedef struct CvlRgb16 {
    u16 red;
    u16 green;
    u16 blue;
} CvlRgb16;

typedef struct CvlRgba8 {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} CvlRgba8;

STATIC_ASSERT(sizeof(Vec3f) == 12, "Vec3f must be 12 bytes");
STATIC_ASSERT(sizeof(Vec3s) == 6, "Vec3s must be 6 bytes");
STATIC_ASSERT(sizeof(CvlRgb16) == 6, "CvlRgb16 must be 6 bytes");
STATIC_ASSERT(sizeof(CvlRgba8) == 4, "CvlRgba8 must be 4 bytes");

#endif /* CVL_MATH_H */
