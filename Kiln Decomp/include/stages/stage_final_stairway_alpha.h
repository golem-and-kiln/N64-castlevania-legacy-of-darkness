#ifndef STAGE_FINAL_STAIRWAY_ALPHA_H
#define STAGE_FINAL_STAIRWAY_ALPHA_H

#include "types/cvl_structs.h"

typedef enum StairwayDoorAction {
    STAIRWAY_DOOR_ACT_INIT = 0,
    STAIRWAY_DOOR_ACT_OPEN_WAIT,
    STAIRWAY_DOOR_ACT_SET_OPEN,
    STAIRWAY_DOOR_ACT_OPEN_IDLE,
    STAIRWAY_DOOR_ACT_OPEN_FINISH,
    STAIRWAY_DOOR_ACT_SET_CLOSED_A,
    STAIRWAY_DOOR_ACT_CLOSE_WAIT_A,
    STAIRWAY_DOOR_ACT_CLOSE_STEP_A,
    STAIRWAY_DOOR_ACT_CLOSE_FINISH_A,
    STAIRWAY_DOOR_ACT_CLOSE_START_B,
    STAIRWAY_DOOR_ACT_CLOSE_FAST,
    STAIRWAY_DOOR_ACT_CLOSE_STEP_B,
    STAIRWAY_DOOR_ACT_CLOSE_WAIT_B,
    STAIRWAY_DOOR_ACT_CLOSE_HOLD_B,
    STAIRWAY_DOOR_ACT_CLOSE_FINISH_B
} StairwayDoorAction;

typedef struct StairwayDoorTarget {
    u8 pad_00[6];
    u8 door_mode;
} StairwayDoorTarget;

typedef struct StairwayDoorInner {
    StairwayDoorTarget *target;
    u8 pad_04[0x12];
    u8 phase_done;
    u8 pad_17[0x0D];
    s16 dir;
    u8 pad_26[2];
    f32 offset;
    u8 pad_2C[4];
    f32 speed;
} StairwayDoorInner;

typedef struct StairwayDoorState {
    u8 pad_00[8];
    StairwayDoorInner inner;
} StairwayDoorState;

typedef struct StairwayCameraWork {
    u8 pad_00[0x18];
    Vec3f eye_offset;
    Vec3f look_offset;
} StairwayCameraWork;

typedef struct StairwayActorEntity {
    u8 pad_00[0x50];
    Vec3f pos;
} StairwayActorEntity;

typedef struct StairwayNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct StairwayNode *parent;
    struct StairwayNode *first_child;
    struct StairwayNode *next_sibling;
    void *prev_sibling;
    StairwayActorEntity *entity;
    s16 state_index;
    s16 timer;
    void *figure;
    f32 base_x;
    void *work_data;
    u8 pad_38[0x38];
    Vec3f *origin;
} StairwayNode;

typedef struct StairwayCamBoss40 {
    u16 pitch_angle;
    s16 yaw_offset;
    f32 dist_scale;
    f32 turn_speed;
    s32 mode_active;
    StairwayNode *target_obj;
    Vec3f saved_pos;
} StairwayCamBoss40;

typedef struct StairwayCamBoss17 {
    u16 pitch_angle;
    s16 yaw_offset;
    f32 dist_scale;
    f32 turn_speed;
    s32 mode_active;
    s16 smoothed_yaw;
    s16 pad_12;
    Vec3f saved_pos;
} StairwayCamBoss17;

typedef struct StairwayBossIntroState {
    void *target;
    s16 state_id;
    s16 flags;
    f32 param_08;
    f32 param_0c;
    f32 param_10;
    f32 param_14;
    f32 param_18;
    f32 param_1c;
    f32 param_20;
    f32 param_24;
    s32 counter;
} StairwayBossIntroState;

#endif /* STAGE_FINAL_STAIRWAY_ALPHA_H */
