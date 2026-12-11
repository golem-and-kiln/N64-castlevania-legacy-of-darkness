#ifndef STAGE_OUTER_WALL_EPSILON_H
#define STAGE_OUTER_WALL_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct StageOuterWallCamState {
    u8 pad_00[0x18];
    Vec3f eye_pos;
    Vec3f look_pos;
} StageOuterWallCamState;

typedef struct StageOuterWallCamObj {
    u8 pad_00[0x34];
    StageOuterWallCamState *cam_state;
} StageOuterWallCamObj;

typedef struct StageOuterWallActor {
    u8 pad_00[0x50];
    Vec3f pos;
} StageOuterWallActor;

typedef struct StageOuterWallBossNode {
    u8 pad_00[0x24];
    StageOuterWallActor *actor;
} StageOuterWallBossNode;

#endif /* STAGE_OUTER_WALL_EPSILON_H */
