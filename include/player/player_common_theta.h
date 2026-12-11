#ifndef PLAYER_COMMON_THETA_H
#define PLAYER_COMMON_THETA_H

#include "common.h"

/*
 * Flag bits on PlayerThetaState.flags: when set, the corresponding axis skips
 * the 0.75x damping factor and writes its updated value to PlayerThetaOutput.
 */
#define THETA_FLAG_RADIUS_OUT 0x01U
#define THETA_FLAG_PITCH_OUT  0x04U
#define THETA_FLAG_YAW_OUT    0x08U

typedef struct PlayerThetaState {
    f32 reserved_00[6];
    f32 radius;
    f32 radius_vel;
    f32 radius_accel;
    f32 radius_min;
    f32 radius_max;
    f32 reserved_2C;
    f32 pitch;
    f32 pitch_vel;
    f32 pitch_accel;
    f32 yaw;
    f32 yaw_vel;
    f32 yaw_accel;
    f32 reserved_48;
    f32 radius_target;
    u8 flags;
    u8 pad_51[3];
} PlayerThetaState;

typedef struct PlayerThetaOutput {
    f32 radius;
    f32 reserved_04;
    f32 pitch;
    f32 yaw;
} PlayerThetaOutput;

typedef struct PlayerThetaOffset {
    f32 yaw_vel;
    f32 yaw_accel;
    f32 pitch;
    f32 pitch_next;
} PlayerThetaOffset;

#endif /* PLAYER_COMMON_THETA_H */
