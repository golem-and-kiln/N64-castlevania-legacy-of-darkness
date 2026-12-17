#ifndef STAGE_FINAL_STAIRWAY_BETA_H
#define STAGE_FINAL_STAIRWAY_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct StageStairwayCamData {
    u8 pad_00[0x18];
    Vec3f eye_pos;
    Vec3f look_at;
} StageStairwayCamData;

typedef struct StageStairwayCamObj {
    u8 pad_00[0x34];
    StageStairwayCamData *cam_data;
} StageStairwayCamObj;

typedef struct StageStairwayTransform {
    u8 pad_00[0xA8];
    Vec3f offset;
} StageStairwayTransform;

typedef struct StageStairwayLimb {
    u8 pad_00[0x10];
    StageStairwayTransform *transform;
    struct StageStairwayLimb *child;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
} StageStairwayLimb;

typedef struct StageStairwayBossParams {
    u32 flags;
    u8 pad_04[0x118];
    f32 phase_timer;
} StageStairwayBossParams;

typedef struct StageStairwayBossObj {
    u16 flags;
    u8 pad_02[7];
    u8 active_state;
    u8 pad_0A[0x1A];
    StageStairwayLimb *root_limb;
    u8 pad_28[0x0C];
    StageStairwayBossParams *params;
} StageStairwayBossObj;

typedef struct StageStairwayPlayerExtra {
    u8 pad_00[0x274];
    f32 cam_height_offset;
} StageStairwayPlayerExtra;

typedef struct StageStairwayWorkFlags {
    u8 pad_00[4];
    u16 lock_target_active;
    u16 lock_target_flags;
} StageStairwayWorkFlags;

typedef struct StageStairwayCamState {
    StageStairwayBossObj *target_obj;
    s16 target_id;
    s16 target_yaw;
    Vec3f offset_vec;
    Vec3f center_pos;
    f32 min_y;
    f32 height_threshold;
    s32 mode;
} StageStairwayCamState;

#endif /* STAGE_FINAL_STAIRWAY_BETA_H */
