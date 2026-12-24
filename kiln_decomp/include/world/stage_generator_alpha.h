#ifndef WORLD_STAGE_GENERATOR_ALPHA_H
#define WORLD_STAGE_GENERATOR_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*StageStateHandler)(void *node);

typedef struct StageEntityState {
    u8 pad_00[0x38];
    u8 status_flags;
} StageEntityState;

typedef struct StageActorState {
    u8 pad_00[0x50];
    Vec3f pos;
    u16 angle_x;
    s16 yaw;
} StageActorState;

typedef struct StagePlacement {
    u16 kind_flags;
    u16 flags;
    Vec3f pos;
    u32 pad_10;
    u16 id;
    u16 yaw;
    u16 config_index;
} StagePlacement;

typedef struct StageSpawnVariant {
    u16 arg_a;
    u16 arg_b;
    u16 arg_c;
    u16 arg_d;
} StageSpawnVariant;

typedef struct StageSpawnPoint {
    s16 x;
    s16 y;
    s16 z;
    u16 arg_a;
    u16 arg_b;
    u16 arg_c;
    u16 arg_d;
    u16 variant_count;
    StageSpawnVariant *variants;
    u32 pad_14;
} StageSpawnPoint;

typedef struct StageGroupConfig {
    StageSpawnPoint *entries;
    u32 entry_count;
    u16 interval;
    u16 max_active;
} StageGroupConfig;

typedef struct StageAmbientConfig {
    u16 arg_a;
    u16 arg_b;
    u16 arg_c;
    u16 arg_d;
    s16 max_radius;
    s16 height_offset;
    s16 angle_range;
    u8 record_limit;
    u8 max_active;
    s32 interval;
    s32 condition_flags;
} StageAmbientConfig;

typedef struct StageGeneratorAlphaStageStateSlot {
    u8 counter;
    u8 state_id;
} StageGeneratorAlphaStageStateSlot;

typedef struct StageGenNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageGeneratorAlphaStageStateSlot state_slots[3];
    s16 state_depth;
    StageStateHandler callback;
    u8 pad_14[0x28];
    StageStateHandler saved_callback;
    void *active_config;
    u8 pad_44[0x08];
    s32 spawn_timer;
    u8 pad_50[0x04];
    s16 interval;
    s16 max_active;
    s16 record_limit;
    u8 pad_5A[0x0E];
    StageAmbientConfig *custom_config;
    void *owner;
    StagePlacement *placement;
} StageGenNode;

#endif /* WORLD_STAGE_GENERATOR_ALPHA_H */
