#ifndef STAGE_FINAL_STAIRWAY_GAMMA_H
#define STAGE_FINAL_STAIRWAY_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Camera state payload referenced by the final stairway boss camera object. */
typedef struct StageFinalStairwayCameraData {
    u8 pad_00[0x18];
    Vec3f ref_pos;
} StageFinalStairwayCameraData;

/* Spatial transform block holding world position at offset 0x50. */
typedef struct StageFinalStairwaySpatial {
    u8 pad_00[0x50];
    Vec3f pos;
} StageFinalStairwaySpatial;

/* Boss camera target and corner-selection control sub-block. */
typedef struct StageFinalStairwayBossSubWork {
    u8 pad_00[0xC4];
    f32 bound_x;
    u32 angle;
    u8 pad_cc[0x04];
    f32 bound_z;
    s16 corner_idx;
    u16 jitter_amp;
    u32 flags;
} StageFinalStairwayBossSubWork;

/* Boss work block containing the camera control sub-block at offset 0xDC. */
typedef struct StageFinalStairwayBossWork {
    u8 pad_00[0xDC];
    StageFinalStairwayBossSubWork cam_ctrl;
} StageFinalStairwayBossWork;

/* Generic object header used by the stairway camera and boss objects. */
typedef struct StageFinalStairwayObject {
    u8 pad_00[0x08];
    u8 state_values[6];
    s16 state_depth;
    u8 pad_10[0x14];
    StageFinalStairwaySpatial *spatial;
    u8 pad_28[0x0C];
    void *data;
} StageFinalStairwayObject;

#endif /* STAGE_FINAL_STAIRWAY_GAMMA_H */
