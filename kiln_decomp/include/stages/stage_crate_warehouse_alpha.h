#ifndef STAGE_CRATE_WAREHOUSE_ALPHA_H
#define STAGE_CRATE_WAREHOUSE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CvlCrateMainPhase {
    CRATE_PHASE_INIT = 0,
    CRATE_PHASE_UPDATE = 1
} CvlCrateMainPhase;

typedef enum CvlCrateSubState {
    CRATE_SUBSTATE_WAIT_FLAG = 0,
    CRATE_SUBSTATE_SINK = 1,
    CRATE_SUBSTATE_DOOR = 2
} CvlCrateSubState;

typedef enum CvlCrateSinkStep {
    CRATE_SINK_SLOW_DOWN = 0,
    CRATE_SINK_SPLASH_RING = 1,
    CRATE_SINK_SPLASH_DROP_0 = 2,
    CRATE_SINK_SPLASH_DROP_1 = 3,
    CRATE_SINK_SPLASH_DROP_2 = 4,
    CRATE_SINK_SPLASH_DROP_3 = 5,
    CRATE_SINK_SPLASH_DROP_4 = 6,
    CRATE_SINK_SPLASH_DROP_5 = 7,
    CRATE_SINK_DONE = 8
} CvlCrateSinkStep;

typedef enum CvlRipplePhase {
    RIPPLE_PHASE_ALLOC = 0,
    RIPPLE_PHASE_SETUP = 1,
    RIPPLE_PHASE_BOB = 2
} CvlRipplePhase;

typedef struct CvlCrateStateSlot {
    u8 counter;
    u8 func_idx;
} CvlCrateStateSlot;

typedef struct CvlCrateSpawnParams {
    u8 pad_00[4];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 pad_10[8];
    u16 type_index;
} CvlCrateSpawnParams;

typedef struct CvlCrateFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x10];
    struct CvlCrateFigure *child;
    s32 scene_flag_a;
    u8 pad_1C[8];
    s32 scene_flag_b;
    u8 pad_28[0x14];
    void *model_offset;
    s32 work_mem;
    u8 pad_44[0xC];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *dlist_handle;
    u8 pad_78[0x30];
    Vec3f world_pos;
} CvlCrateFigure;

typedef struct CvlCrateWork {
    u8 pad_00[8];
    union {
        const s32 *flag_entry;
        const u32 *model_seg_entry;
    } table;
    s32 rand_variant;
    f32 sink_speed;
    f32 sink_offset;
    u8 pad_18[4];
    Vec3f col_bounds;
    s32 (*prev_callback)(void *);
    s16 hit_flag;
    u16 pad_2E;
} CvlCrateWork;

typedef struct CvlCrateChildObj {
    u8 pad_00[0x38];
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u8 active;
    u8 pad_3F;
} CvlCrateChildObj;

typedef struct CvlCrateNode {
    s16 flags;
    u16 kind_id;
    u8 pad_04[4];
    CvlCrateStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 pad_14[0x10];
    CvlCrateFigure *figure;
    u8 pad_28[0xC];
    CvlCrateWork *work_data;
    s32 bob_phase;
    f32 bob_offset;
    u8 pad_40[0x20];
    s32 (*hit_cb)(void *, void *);
    u32 pad_64;
    void *col_work;
    u32 pad_6C;
    CvlCrateSpawnParams *spawn_params;
} CvlCrateNode;

typedef struct CvlCameraWork {
    u32 pad_00;
    s32 mode;
    u8 pad_08[0x10];
    Vec3f cam_smooth;
} CvlCameraWork;

typedef struct CvlCameraNode {
    u8 pad_00[0x34];
    CvlCameraWork *work_data;
} CvlCameraNode;

typedef struct CvlSerpentBossWork {
    u8 pad_00[0x112];
    s16 timer;
    s16 pad_114;
    s16 phase;
} CvlSerpentBossWork;

typedef struct CvlSerpentBossNode {
    u8 pad_00[0x0B];
    u8 sub_state;
    u8 pad_0C[0x18];
    CvlCrateFigure *figure;
    u8 pad_28[0x0C];
    CvlSerpentBossWork *work_data;
} CvlSerpentBossNode;

#endif /* STAGE_CRATE_WAREHOUSE_ALPHA_H */
