#ifndef STAGE_CASTLE_KEEP_GAMMA_H
#define STAGE_CASTLE_KEEP_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct StageKeepPosBlock {
    u8 pad_00[0x50];
    Vec3f pos;
} StageKeepPosBlock;

typedef struct StageKeepMotionInfo {
    u16 flags;
    u8 pad_02[6];
    s16 health;
    u8 pad_0A[6];
    f32 push_x;
    f32 push_y;
    f32 push_z;
    u8 pad_1C[0x2A];
    s16 damage;
    u8 pad_48[2];
    u8 hit_active;
} StageKeepMotionInfo;

typedef struct StageKeepVelocity {
    f32 pad_00;
    f32 vx;
    f32 vy;
    f32 vz;
    u8 pad_10[0x10];
    f32 speed;
} StageKeepVelocity;

typedef struct StageKeepActorData {
    u32 flags;
    StageKeepMotionInfo *motion;
    StageKeepVelocity vel;
} StageKeepActorData;

typedef struct StageKeepActor {
    u8 pad_00[0x24];
    StageKeepPosBlock *pos_block;
    u8 pad_28[0x0C];
    StageKeepActorData *data;
} StageKeepActor;

typedef struct StageKeepHitSlot {
    u8 pad_00[8];
    f32 offset;
    u8 pad_0C[0x54];
} StageKeepHitSlot;

typedef struct StageKeepHitProbe {
    u32 flags;
    StageKeepHitSlot primary;
    StageKeepHitSlot secondary;
} StageKeepHitProbe;

#endif /* STAGE_CASTLE_KEEP_GAMMA_H */
