#ifndef STAGE_BOSS_CAMERA_H
#define STAGE_BOSS_CAMERA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct StageBossCameraRig {
    u8 pad_00[0x18];
    Vec3f eye_pos;
    Vec3f look_pos;
} StageBossCameraRig;

typedef struct StageBossCameraObj {
    u8 pad_00[0x34];
    StageBossCameraRig *rig;
} StageBossCameraObj;

typedef struct StageBossActor {
    u8 pad_00[0x50];
    Vec3f pos;
} StageBossActor;

typedef struct StageBossCameraState {
    u16 pitch_angle;
    s16 yaw_offset;
    f32 dist_scale;
    f32 yaw_speed;
    s32 initialized;
    s16 prev_angle;
    s16 pad_12;
} StageBossCameraState;

#endif /* STAGE_BOSS_CAMERA_H */
