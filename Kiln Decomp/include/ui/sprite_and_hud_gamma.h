#ifndef UI_SPRITE_AND_HUD_GAMMA_H
#define UI_SPRITE_AND_HUD_GAMMA_H

#include "common.h"

/* 16-byte N64 vertex entry manipulated by ripple/wave deformation routines */
typedef struct UiRippleVertex {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} UiRippleVertex;

/* Double-buffered vertex array holder referenced by UiRippleMesh */
typedef struct UiRippleMeshBuffers {
    u32 reserved;
    UiRippleVertex *buffers[2];
} UiRippleMeshBuffers;

/* Mesh descriptor holding source vertices and double-buffered destination vertices */
typedef struct UiRippleMesh {
    UiRippleVertex *src_vertices;
    u8 pad_04[12];
    UiRippleMeshBuffers *dst_buffers;
} UiRippleMesh;

/* Parameters driving radial ripple wave vertex deformation */
typedef struct UiRippleParams {
    u16 mode;
    u16 pad_02;
    f32 center_x;
    f32 center_y;
    f32 center_z;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    s16 pad_1C;
    s16 phase_step;
    s16 phase;
    s16 angle_scale;
    u16 *vertex_indices;
} UiRippleParams;

#endif /* UI_SPRITE_AND_HUD_GAMMA_H */
