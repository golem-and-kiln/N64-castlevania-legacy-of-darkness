#ifndef WORLD_SCENE_AND_COLLISION_THETA_H
#define WORLD_SCENE_AND_COLLISION_THETA_H

#include "common.h"

typedef void (*WorldColStateHandler)(void *);

typedef struct WorldColSpriteInit {
    u32 flags;
    u32 data[9];
} WorldColSpriteInit;

typedef struct WorldColSubLink {
    u8 reserved_00[0x28];
    void *sprite_node;
} WorldColSubLink;

typedef struct WorldColEffectParams {
    u32 reserved_00;
    s32 param_a;
    s32 param_b;
    s32 param_c;
    s32 param_d;
    s32 param_e;
    s32 param_f;
    f32 base_scale;
    f32 scaled_rate;
    u8 effect_type;
    u8 pad_25[3];
    f32 target_scale;
    u8 reserved_2c[0x10];
    u32 color_outer_a;
    u32 color_outer_b;
    u32 color_inner;
    u32 color_accent;
} WorldColEffectParams;

typedef struct WorldColColorState {
    u8 reserved_00[0x18];
    u32 color_inner;
    u32 color_accent;
} WorldColColorState;

typedef struct WorldColDispatchNode {
    u8 reserved_00[0x74];
    u8 state_index;
} WorldColDispatchNode;

STATIC_ASSERT(sizeof(WorldColSpriteInit) == 0x28, "WorldColSpriteInit size");
STATIC_ASSERT(sizeof(WorldColEffectParams) == 0x4C, "WorldColEffectParams size");
STATIC_ASSERT(sizeof(WorldColColorState) == 0x20, "WorldColColorState size");

#endif /* WORLD_SCENE_AND_COLLISION_THETA_H */
