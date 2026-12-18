#ifndef ACTOR_ENTITY_BEHAVIOR_DELTA_H
#define ACTOR_ENTITY_BEHAVIOR_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Leading header of gGameState where frame timing fields are read as f32 */
typedef struct CvlGameStateFloatHeader {
    s16 pad_00;
    s16 pad_02;
    f32 frame_delta;
    f32 frame_scale;
} CvlGameStateFloatHeader;

/* Motion payload at offset 0x78 of figure nodes for spark/ring particles */
typedef struct CvlSparkWork {
    u32 pad_00;
    Vec3f vel;
    u8 pad_10[0x18];
    f32 scale_rate;
    f32 vel_decay;
    f32 drag;
    u8 pad_34[0x0C];
} CvlSparkWork;

/* Motion payload at offset 0x78 of figure nodes for debris particles */
typedef struct CvlDebrisWork {
    u32 pad_00;
    s32 mode;
    f32 gravity;
    f32 gravity_vel;
    Vec3f vel;
    Vec3f ang_vel;
    f32 drag;
    u32 max_frames;
    u32 rand_range;
    u8 pad_34[0x0C];
} CvlDebrisWork;

/* Parent figure payload at offset 0x78 holding world origin at 0x30 (0xA8) */
typedef struct CvlParentFigWork {
    u8 pad_00[0x30];
    Vec3f world_pos;
    u8 pad_3C[4];
} CvlParentFigWork;

/* Scene/figure node layout used by delta burst and debris effects */
typedef struct CvlDeltaFigNode {
    s16 type_id;
    u16 flags;
    u8 pad_04[12];
    struct CvlDeltaFigNode *next_sibling;
    struct CvlDeltaFigNode *first_child;
    u8 pad_18[7];
    u8 alpha;
    u8 pad_20[8];
    s16 rand_param;
    u8 pad_2A[10];
    u32 data_addr;
    u32 pad_38;
    u32 dlist_addr;
    u32 dlist_param;
    u8 pad_44[12];
    Vec3f pos;
    u32 pad_5C;
    s16 angle_z;
    u8 pad_62[6];
    Vec3f rot_f;
    u32 pad_74;
    u32 work[16];
} CvlDeltaFigNode;

/* Effect object node returned by sprite spawner */
typedef struct CvlDeltaObj {
    u32 kind_flags;
    u32 flags;
    u32 pad_08;
    u16 frame_timer;
    u16 state;
    u8 pad_10[12];
    CvlDeltaFigNode *figure;
    u8 pad_20[0x32];
    s16 lifetime;
} CvlDeltaObj;

/* Emitter configuration block attached to debris spawner objects */
typedef struct CvlDebrisConfig {
    u32 pad_00;
    s32 color_primary;
    s32 color_secondary;
    u32 pad_0C;
    s16 emit_param_10;
    s16 count;
    s16 emit_param_14;
    s16 emit_param_16;
    f32 gravity;
    f32 drag;
    Vec3f dir;
    s32 spread_angle;
    f32 speed;
    s32 lifetime;
} CvlDebrisConfig;

STATIC_ASSERT(sizeof(CvlGameStateFloatHeader) == 12, "CvlGameStateFloatHeader size");
STATIC_ASSERT(sizeof(CvlSparkWork) == 0x40, "CvlSparkWork size");
STATIC_ASSERT(sizeof(CvlDebrisWork) == 0x40, "CvlDebrisWork size");
STATIC_ASSERT(sizeof(CvlParentFigWork) == 0x40, "CvlParentFigWork size");
STATIC_ASSERT(sizeof(CvlDebrisConfig) == 0x38, "CvlDebrisConfig size");

#endif /* ACTOR_ENTITY_BEHAVIOR_DELTA_H */
