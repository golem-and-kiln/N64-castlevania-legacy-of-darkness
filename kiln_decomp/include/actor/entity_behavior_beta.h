#ifndef ACTOR_ENTITY_BEHAVIOR_BETA_H
#define ACTOR_ENTITY_BEHAVIOR_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct EffectBoltState {
    s32 count;
    Vec3f pos;
    f32 scale;
    f32 scale_decay;
    s32 branch_count;
    s32 dir_y;
    f32 spread_xz;
    f32 spread_y;
    f32 duration;
    f32 age;
} EffectBoltState;

typedef struct EffectParticleState {
    s32 reserved_78;
    Vec3f vel;
    Vec3f scale_vel;
    Vec3s rot_vel;
    s16 flags;
    f32 min_y;
    f32 gravity;
    f32 y_accel;
    f32 drag;
} EffectParticleState;

typedef struct EffectWorldState {
    u8 pad_78[0x30];
    Vec3f world_pos;
} EffectWorldState;

typedef struct EffectFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 color_primary;
    u32 color_secondary;
    u8 pad_20[0x08];
    s16 param_28;
    u8 pad_2A[0x0A];
    u32 palette_offset;
    u8 pad_38[0x04];
    u32 model_seg_addr;
    s32 param_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u8 pad_74[0x04];
    union {
        EffectBoltState bolt;
        EffectParticleState particle;
        EffectWorldState world;
    } ext;
} EffectFigure;

typedef struct EffectObject {
    u8 pad_00[0x04];
    u32 flags;
    u8 pad_08[0x14];
    EffectFigure *fig;
    u8 pad_20[0x2C];
    u16 alpha_param;
    u8 pad_4E[0x04];
    u16 palette_param;
    u8 pad_54[0x20];
    u8 step_phase;
} EffectObject;

typedef struct TrailEffectWork {
    u8 pad_00[0x04];
    s16 trail_id;
    s16 pad_06;
    f32 y_offset;
    f32 prev_dir_sign;
    f32 same_dir_count;
    f32 prev_x;
    f32 prev_z;
    s16 pad_1C[2];
    f32 param_20;
    f32 param_24;
    f32 angle_bias;
    f32 base_scale;
    f32 spread_x;
    f32 spread_y;
} TrailEffectWork;

typedef struct BurstEmitterWork {
    u8 pad_00[0x04];
    s16 spawn_a;
    s16 spawn_b;
    f32 scale_rate;
    s32 count;
    f32 duration;
    f32 speed;
    f32 gravity;
    s32 mode;
    Vec3f dir;
    s32 angle_range;
} BurstEmitterWork;

typedef void (*EffectPhaseHandler)(void *node);

typedef struct EffectGameStateView {
    u32 pad_00;
    f32 scale_num;
    f32 scale_den;
} EffectGameStateView;

#endif /* ACTOR_ENTITY_BEHAVIOR_BETA_H */
