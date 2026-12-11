#ifndef STAGE_EVENT_GATE_H
#define STAGE_EVENT_GATE_H

#include "common.h"
#include "types/cvl_math.h"

/* Camera sequence phases stored in gWorkMem_0198 */
typedef enum StageEventGatePhase {
    STAGE_EVENT_GATE_PHASE_0 = 0, /* orbit offset from angle 0x5700; advances to 1 when actor state_flag == 2 and player y > 20.0f */
    STAGE_EVENT_GATE_PHASE_1 = 1, /* midpoint eye/target with (+7, 0, -7) offset; resets to 0 when player y < 20.0f */
    STAGE_EVENT_GATE_PHASE_2 = 2, /* direct model target anchor with speed 2.0f and (+10, +10, -20) eye offset */
    STAGE_EVENT_GATE_PHASE_3 = 3  /* midpoint eye/target with (-2+7, 0, -5) offset; resets to 0 when player y < 20.0f */
} StageEventGatePhase;

/* Event gate camera sub-state controlling active mode and interpolation offsets */
typedef struct StageEventGateCameraSub {
    u8 pad_00[0x04];
    s32 mode;
    u8 pad_08[0x10];
    Vec3f eye_offset;
    Vec3f target_offset;
} StageEventGateCameraSub;

/* Event gate camera controller root */
typedef struct StageEventGateCtrl {
    u8 pad_00[0x34];
    StageEventGateCameraSub *sub;
} StageEventGateCtrl;

/* Event gate actor model transform and target anchor */
typedef struct StageEventGateActorModel {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x4C];
    f32 target_x;
    u8 pad_AC[0x04];
    f32 target_z;
} StageEventGateActorModel;

/* Event gate actor state header */
typedef struct StageEventGateActor {
    u8 pad_00[0x0B];
    u8 state_flag;
    u8 pad_0C[0x18];
    StageEventGateActorModel *model_info;
} StageEventGateActor;

/* Active player position record */
typedef struct StageEventGatePlayer {
    u8 pad_00[0x50];
    Vec3f pos;
} StageEventGatePlayer;

/* Camera field-of-view and aspect parameters */
typedef struct StageEventGateFovInfo {
    f32 fov_deg;
    f32 aspect;
} StageEventGateFovInfo;

/* Active camera view target descriptor */
typedef struct StageEventGateViewState {
    u8 pad_00[0x3C];
    StageEventGateFovInfo *fov_info;
    u8 pad_40[0x10];
    Vec3f eye;
    u8 pad_5C[0x0C];
    Vec3f at;
} StageEventGateViewState;

#endif /* STAGE_EVENT_GATE_H */
