#ifndef WORLD_SCENE_AND_COLLISION_LAMBDA_H
#define WORLD_SCENE_AND_COLLISION_LAMBDA_H

#include "common.h"
#include "types/cvl_math.h"

/* Frame timing view overlaid on gGameState offsets 0x04 and 0x08 */
typedef struct WorldGameTimingView {
    u32 word_00;
    f32 step_num;
    f32 step_den;
} WorldGameTimingView;

/* 40-byte sprite spawn descriptor entry in the effect preset table */
typedef struct WorldSpriteSpawnDesc {
    u32 flags;
    u32 words[9];
} WorldSpriteSpawnDesc;

/* Color/pointer slot at offset 0x1C of WorldEffectVisual (alpha byte at 0x1F) */
typedef union WorldEffectColorSlot {
    void *raw;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } rgba;
} WorldEffectColorSlot;

typedef struct WorldEffectVisual WorldEffectVisual;

/* Phase-specific parameters embedded at offset 0x78 of WorldEffectVisual */
typedef struct WorldEffectParams {
    WorldEffectVisual *target;
    f32 duration_or_y_step;
    f32 accel_or_xz_scale;
    f32 vel_y_or_y_scale;
    f32 speed_or_total_frames;
    union {
        struct {
            u16 angle;
            u16 pad_16;
        } polar;
        f32 blend_ratio;
    } mode;
    f32 base_y;
} WorldEffectParams;

/* Visual/transform sub-object attached to an effect node (0x00..0xB7) */
struct WorldEffectVisual {
    u8 pad_00[0x1C];
    WorldEffectColorSlot color;
    u8 pad_20[0x30];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    u8 pad_74[4];
    WorldEffectParams params;
    u8 pad_94[0x1C];
    s16 param_b0;
    u8 param_b2;
    u8 param_b3;
    s32 param_b4;
};

/* Effect object node passed to WorldCol_Math_0113..0117 and returned by 0118 */
typedef struct WorldEffectNode {
    u8 pad_00[0x0E];
    u16 timer;
    u8 pad_10[0x0C];
    WorldEffectVisual *visual;
    u8 pad_20[0x54];
    u8 phase;
} WorldEffectNode;

typedef void (*WorldEffectPhaseFn)(void *);

#define WORLD_EFFECT_COLOR_LOW_ALPHA  ((s32)0xE0FF0020U)
#define WORLD_EFFECT_COLOR_ZERO_ALPHA ((s32)0xE0FF0000U)
#define WORLD_EFFECT_COLOR_HIGH_ALPHA ((s32)0xE0FF0080U)

#endif /* WORLD_SCENE_AND_COLLISION_LAMBDA_H */
