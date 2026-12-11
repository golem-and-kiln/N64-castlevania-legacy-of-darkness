#ifndef WORLD_SCENE_AND_COLLISION_ALPHA_H
#define WORLD_SCENE_AND_COLLISION_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Callback table entry for multi-phase world collision effects */
typedef void (*WorldColStateFn)(void *ctx);

/* Scene figure / particle node manipulated by world collision effects */
typedef struct WorldColFigure {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[12];
    struct WorldColFigure *next_sibling;
    struct WorldColFigure *first_child;
    u32 color_18;
    u32 color_1C;
    u32 counter_20;
    s32 delay_24;
    s16 frame_28;
    u8 pad_2A[10];
    u32 dlist_34;
    u8 pad_38[4];
    u32 flags_3C;
    s32 param_40;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
    u8 pad_74[52];
    Vec3f world_pos;
} WorldColFigure;

/* Top-level effect controller object passed to world collision handlers */
typedef struct WorldColEffect {
    u8 pad_00[4];
    u32 flags_04;
    u8 pad_08[4];
    u16 timer_0C;
    u16 timer_0E;
    u8 pad_10[12];
    WorldColFigure *figure;
    u8 pad_20[4];
    void *work_data;
    u8 pad_28[28];
    void *callback;
    u8 pad_48[10];
    u16 decay_52;
    u16 duration_54;
    u8 pad_56[30];
    u8 state;
} WorldColEffect;

/* Sub-figure bundle returned when initializing multi-part blade effects */
typedef struct WorldColBladeWork {
    u8 pad_00[4];
    void *ptr_04;
    void *ptr_08;
    WorldColFigure *part_0C;
    WorldColFigure *part_10;
    WorldColFigure *part_14;
    WorldColFigure *part_18;
    u8 pad_1C[12];
    s16 count_28;
    s16 count_2A;
} WorldColBladeWork;

/* Trail / motion update state attached to an effect's work_data */
typedef struct WorldColMotionWork {
    u8 pad_00[8];
    u32 flags;
    f32 gravity;
    f32 step_scale;
    Vec3f pos;
    f32 speed;
} WorldColMotionWork;

/* Scale/alpha fade state attached to an effect's work_data */
typedef struct WorldColScaleWork {
    u8 pad_00[8];
    Vec3f base_scale;
    Vec3f scaled_delta;
    u8 alpha;
    u8 pad_21[3];
} WorldColScaleWork;

/* Radius bounds descriptor returned by sprite trail setup */
typedef struct WorldColTrailConfig {
    u8 pad_00[12];
    f32 min_radius;
    f32 max_radius;
} WorldColTrailConfig;

/* 40-byte emitter configuration copied from static data */
typedef struct WorldColEmitterConfig {
    u32 flags;
    u32 param_04;
    u32 param_08;
    Vec3f scale;
    u32 param_18;
    s16 param_1C;
    s16 life;
    u32 param_20;
    u32 param_24;
} WorldColEmitterConfig;

/* Segment 0x06 resource header exposing frame count at offset 0x06 */
typedef struct WorldColSeg06Header {
    u8 pad_00[6];
    u16 count;
} WorldColSeg06Header;

/* Prefix of gGameState exposing the frame delta float at offset 0x08 */
typedef struct WorldColGameStateHeader {
    s16 field_00;
    s16 field_02;
    s16 field_04;
    s16 pad_06;
    f32 frame_time;
} WorldColGameStateHeader;

#endif /* WORLD_SCENE_AND_COLLISION_ALPHA_H */
