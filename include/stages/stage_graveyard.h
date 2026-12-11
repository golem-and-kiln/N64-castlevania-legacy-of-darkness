#ifndef STAGE_GRAVEYARD_H
#define STAGE_GRAVEYARD_H

#include "common.h"
#include "types/cvl_math.h"

/*
 * Stage graveyard overlay structures for mist/torch effects, time-of-day sky
 * transitions, and child spawner setup.
 */

typedef void *(*GraveyardSpriteUpdateFn)(void *);

typedef enum GraveyardActorStep {
    GRAVEYARD_STEP_INIT = 0,
    GRAVEYARD_STEP_UPDATE = 1
} GraveyardActorStep;

typedef enum GraveyardSkyStep {
    GRAVEYARD_SKY_DAWN_WAIT = 0,
    GRAVEYARD_SKY_DAY_WAIT = 1,
    GRAVEYARD_SKY_DUSK_WAIT = 2,
    GRAVEYARD_SKY_NIGHT_WAIT = 3
} GraveyardSkyStep;

typedef struct GraveyardStateSlot {
    u8 counter;
    u8 step;
} GraveyardStateSlot;

typedef struct GraveyardSpawnInfo {
    u32 reserved_00;
    Vec3f pos;
    u16 actor_id;
    u16 pad_12;
    u16 param_14;
    u16 param_16;
    u16 variant_id;
    u16 pad_1A;
} GraveyardSpawnInfo;

typedef struct GraveyardMistNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    GraveyardStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[32];
    s32 initialized;
    u8 pad_38[56];
    GraveyardSpawnInfo *spawn_info;
} GraveyardMistNode;

typedef struct GraveyardTorchNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    GraveyardStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[32];
    void *fire_sprite;
    void *light_handle;
    u8 pad_3C[52];
    GraveyardSpawnInfo *spawn_info;
} GraveyardTorchNode;

typedef struct GraveyardSkyNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    GraveyardStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[32];
    s32 time_of_day;
    s32 wait_timer;
} GraveyardSkyNode;

typedef struct GraveyardSpawnerNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    GraveyardStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[16];
    void *alloc_buf;
    u8 pad_28[12];
    GraveyardSpawnInfo child_spawn;
    u32 pad_50;
    void *spark_sprite;
    u8 pad_58[24];
    GraveyardSpawnInfo *spawn_info;
} GraveyardSpawnerNode;

typedef struct GraveyardMistEmitter {
    s16 x;
    s16 y;
    s16 z;
    u16 angle;
} GraveyardMistEmitter;

typedef struct GraveyardChildSpawnDesc {
    s16 x;
    s16 y;
    s16 z;
    u16 variant_id;
    u16 param_a;
    u16 param_b;
} GraveyardChildSpawnDesc;

typedef struct GraveyardLightState {
    u32 pad_00;
    u32 flags;
    u8 pad_08[32];
    f32 scale;
} GraveyardLightState;

typedef struct GraveyardTargetPos {
    u8 pad_00[80];
    f32 x;
    f32 y;
    f32 z;
} GraveyardTargetPos;

typedef struct GraveyardTargetHolder {
    GraveyardTargetPos *target;
} GraveyardTargetHolder;

typedef struct GraveyardCameraState {
    u8 pad_00[84];
    f32 pos_y;
} GraveyardCameraState;

#endif /* STAGE_GRAVEYARD_H */
