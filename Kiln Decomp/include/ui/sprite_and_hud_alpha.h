#ifndef UI_SPRITE_AND_HUD_ALPHA_H
#define UI_SPRITE_AND_HUD_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct UiGfxCmd {
    u32 w0;
    u32 w1;
} UiGfxCmd;

typedef struct UiRenderQuery {
    u32 flags;
    u8 pad_04[0x68];
    f32 delta_y;
    s16 *surface_flags;
    u8 pad_74[0x30];
    f32 surface_y;
    u8 pad_a8[0xE0];
} UiRenderQuery;

typedef struct UiEffectSpriteNode {
    u32 pad_00;
    Vec3f pos;
    u32 pad_10;
    s16 pad_14;
    s16 state_flags;
    s16 effect_id;
} UiEffectSpriteNode;

typedef struct UiJointSample {
    s16 x;
    s16 y;
    s16 z;
    u8 pad_06[10];
} UiJointSample;

typedef struct UiConstraintEntry {
    u8 src_index;
    u8 dst_index;
    u8 pad_02[2];
    f32 scale;
} UiConstraintEntry;

typedef struct UiCopyPair {
    u8 src_index;
    u8 dst_index;
} UiCopyPair;

typedef struct UiFrameBufferTable {
    u32 header;
    UiJointSample *frames[4];
} UiFrameBufferTable;

typedef struct UiDeformState {
    UiJointSample *base_samples;
    UiConstraintEntry *constraints;
    UiCopyPair *copy_pairs;
    void *work_buf;
    UiFrameBufferTable *frame_table;
} UiDeformState;

typedef struct UiMat4 {
    f32 m[4][4];
} UiMat4;

typedef struct UiRotationParam {
    s16 data[4];
} UiRotationParam;

typedef struct UiTransformTarget {
    u8 pad_00[0x78];
    UiMat4 matrix;
} UiTransformTarget;

#endif /* UI_SPRITE_AND_HUD_ALPHA_H */
