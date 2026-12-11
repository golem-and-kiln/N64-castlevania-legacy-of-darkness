#ifndef STAGE_CASTLE_GATE_BETA_H
#define STAGE_CASTLE_GATE_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CastleGateCamRig {
    u8 pad_00[0x18];
    Vec3f eye_offset;
    Vec3f target_offset;
} CastleGateCamRig;

typedef struct CastleGateCamActor {
    u8 pad_00[0x34];
    CastleGateCamRig *rig;
} CastleGateCamActor;

typedef struct CastleGateModuleStatus {
    u8 pad_00[0x09];
    u8 stage_phase;
    u8 pad_0A[0x1A];
    s32 active;
} CastleGateModuleStatus;

typedef struct CastleGatePlayerState {
    u8 pad_00[0x50];
    Vec3f pos;
} CastleGatePlayerState;

typedef struct CastleGateCamState {
    s32 mode;
    s16 yaw;
    s16 pad_06;
    f32 dist;
    Vec3f eye;
    Vec3f target;
} CastleGateCamState;

#endif /* STAGE_CASTLE_GATE_BETA_H */
