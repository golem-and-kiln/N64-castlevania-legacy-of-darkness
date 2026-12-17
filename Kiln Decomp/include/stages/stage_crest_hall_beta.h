#ifndef STAGE_CREST_HALL_BETA_H
#define STAGE_CREST_HALL_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Model hierarchy node with base position, facing yaw, and resolved world position. */
typedef struct StageCrestModelNode {
    u8 pad_00[0x14];
    struct StageCrestModelNode *first_child;
    u8 pad_18[0x38];
    Vec3f base_pos;
    s16 pad_5C;
    s16 yaw;
    u8 pad_60[0x48];
    Vec3f world_pos;
} StageCrestModelNode;

/* Camera extension block holding primary and secondary target/anchor vectors. */
typedef struct StageCrestCamExt {
    u8 pad_00[0x18];
    Vec3f pos_a;
    Vec3f pos_b;
} StageCrestCamExt;

/* Actor extension block exposing the current action state index. */
typedef struct StageCrestActorExt {
    u8 pad_00[0x18E];
    s16 action_state;
} StageCrestActorExt;

/* Scene object header referencing its model tree and extension block. */
typedef struct StageCrestObject {
    u8 pad_00[0x0B];
    u8 mode;
    u8 pad_0C[0x18];
    StageCrestModelNode *model;
    u8 pad_28[0x0C];
    void *ext;
} StageCrestObject;

#endif /* STAGE_CREST_HALL_BETA_H */
