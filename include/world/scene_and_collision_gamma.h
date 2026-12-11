#ifndef WORLD_SCENE_AND_COLLISION_GAMMA_H
#define WORLD_SCENE_AND_COLLISION_GAMMA_H

#include "common.h"
#include "types/cvl_constants.h"
#include "types/cvl_math.h"

#define WORLD_COL_GAMMA_RGBA(r, g, b, a) \
    (((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a))

typedef struct WorldColGammaSpriteTemplate {
    u32 words[10];
} WorldColGammaSpriteTemplate;

typedef struct WorldColGammaVfx {
    u16 pad_00;
    s16 kind_02;
    u16 pad_04;
    s16 timer_06;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[0x42];
    s16 angle_4E;
    u16 pad_50;
    s16 angle_52;
    f32 scale_54;
    u8 pad_58[0x08];
    f32 radius_60;
    f32 height_64;
} WorldColGammaVfx;

typedef struct WorldColGammaSubState {
    f32 inner_radius;
    f32 outer_radius;
    f32 pad_08;
    f32 max_height_delta;
    f32 min_height_delta;
    u32 color_a;
    s16 state_18;
    s16 state_1A;
    s16 state_1C;
    s16 mode;
    f32 step_dist;
    f32 max_dist;
    WorldColGammaVfx *vfx_secondary;
    WorldColGammaVfx *vfx_tertiary;
} WorldColGammaSubState;

typedef struct WorldColGammaContext {
    u32 pad_00;
    WorldColGammaVfx *vfx_primary;
    WorldColGammaSubState sub;
} WorldColGammaContext;

typedef struct WorldColGammaModel {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    u32 color_a;
    u32 color_b;
    u8 pad_20;
    u8 alpha_21;
    u8 param_22;
    u8 param_23;
    u8 active_flag_24;
    u8 pad_25[0x03];
    s16 param_28;
    u8 pad_2A[0x26];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x06];
    Vec3f scale;
    u8 pad_74;
    u8 pad_75[0x17];
    s32 work_8C;
    f32 duration_90;
    s16 timer_94;
    s16 timer_96;
    void *hit_ref_98;
    f32 range_9C;
    s16 mode_A0;
    u8 pad_A2[0x16E];
} WorldColGammaModel;

typedef struct WorldColGammaSprite {
    u8 pad_00[0x1C];
    WorldColGammaModel *model;
} WorldColGammaSprite;

typedef struct WorldColGammaHitNode {
    s16 flags;
} WorldColGammaHitNode;

typedef struct WorldColGammaCollisionResult {
    u32 flags;
    u8 pad_04[0x08];
    f32 dy_primary;
    WorldColGammaHitNode *hit_primary;
    u8 pad_14[0x58];
    f32 dy_secondary;
    WorldColGammaHitNode *hit_secondary;
} WorldColGammaCollisionResult;

typedef struct WorldColGammaParentData {
    u8 pad_00[0x40];
    f32 scale_x;
    f32 scale_y;
    u8 pad_48[0x14];
    void *owner;
} WorldColGammaParentData;

typedef struct WorldColGammaObject {
    u8 pad_00[0x18];
    WorldColGammaParentData *parent_data;
    WorldColGammaModel *model;
    u8 pad_20[0x28];
    void (*callback)(void *);
    u8 pad_4C[0x28];
    u8 step_counter;
} WorldColGammaObject;

typedef struct WorldColGammaSeg06Table {
    u8 seg06_prefix[CVL_SEG06_OFF_03D850 & 0x00FFFFFFU];
    u8 entry_pad[6];
    u16 item_count;
} WorldColGammaSeg06Table;

#endif /* WORLD_SCENE_AND_COLLISION_GAMMA_H */
