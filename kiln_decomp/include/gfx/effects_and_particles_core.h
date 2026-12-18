#ifndef GFX_EFFECTS_AND_PARTICLES_CORE_H
#define GFX_EFFECTS_AND_PARTICLES_CORE_H

#include "common.h"
#include "types/cvl_math.h"

#define GFX_VFX_POOL_COUNT 128
#define GFX_VFX_KIND_MASK 0x3000
#define GFX_VFX_KIND_NODE_A 0x1000
#define GFX_VFX_KIND_EMITTER 0x2000
#define GFX_VFX_KIND_NODE_B 0x3000
#define GFX_VFX_CHANNEL_LIMIT 0x20

typedef s16 (*GfxVfxUpdateFn)(void *, s16);

typedef struct GfxVfxTimingCtx {
    u32 reserved_00;
    f32 step;
} GfxVfxTimingCtx;

typedef struct GfxVfxTimerTarget {
    u32 reserved_00;
    s32 active_a;
    u32 reserved_08;
    f32 accum_a;
    s32 active_b;
    u32 reserved_14;
    f32 accum_b;
} GfxVfxTimerTarget;

typedef struct GfxVfxRayHitShort {
    s32 status;
    s32 hit_id;
    s32 attr;
    Vec3f pos;
} GfxVfxRayHitShort;

typedef struct GfxVfxRayHitFull {
    s32 status;
    s32 hit_id;
    s32 attr;
    f32 dist;
    s32 surface_id;
    s32 surface_attr;
    f32 surface_height;
    Vec3f pos;
    u32 reserved_28[3];
} GfxVfxRayHitFull;

typedef struct GfxVfxDualHit {
    s32 status;
    s32 hit_id_a;
    s32 attr_a;
    f32 value_a0;
    f32 value_a1;
    f32 value_a2;
    s32 hit_id_b;
    s32 attr_b;
    f32 value_b0;
    f32 value_b1;
    f32 value_b2;
} GfxVfxDualHit;

typedef struct GfxVfxRawTrace {
    s32 status;
    s32 hit_id_a;
    u32 reserved_08;
    f32 value_a0;
    s32 attr_a;
    f32 value_a1;
    u32 reserved_18;
    f32 value_a2;
    u8 reserved_20[0x20];
    Vec3f pos;
    u8 reserved_4c[0x18];
    s32 surface_id;
    u32 reserved_68;
    f32 surface_height;
    s32 surface_attr;
    f32 value_b1;
    u32 reserved_78;
    f32 value_b2;
    u8 reserved_80[0x108];
} GfxVfxRawTrace;

typedef struct GfxVfxFigure {
    s16 type_id;
    u16 flags;
    u32 attr_flags;
    struct GfxVfxFigure *parent;
    u8 body_0c[0x38];
    void *mtx_ptrs[2];
    u8 body_4c[0x2C];
    CvlMtx4f world_mtx;
} GfxVfxFigure;

typedef union GfxVfxFigureRef {
    GfxVfxFigure *ptr;
    s32 id;
} GfxVfxFigureRef;

typedef union GfxVfxSlot GfxVfxSlot;

typedef struct GfxVfxEmitter {
    s16 flags;
    s16 param_02;
    s16 param_04;
    s16 param_06;
    s16 param_08;
    u16 flags_0a;
    u8 pad_0c;
    u8 param_0d;
    s16 frame_param_0e;
    Vec3f vec_10;
    s32 param_1c;
    s32 param_20;
    Vec3f vec_24;
    Vec3f vec_30;
    s32 pad_3c;
    u32 pad_40;
    u16 active_mask_44;
    u16 prev_mask_46;
    u16 frame_param_48;
    u16 frame_param_4a;
    s32 frame_param_4c;
    s32 frame_param_50;
    s32 frame_param_54;
    GfxVfxFigureRef root_figure;
    u32 pad_5c;
    GfxVfxSlot *channel_head[4];
    GfxVfxSlot *channel_tail[4];
    u8 channel_count[4];
    u8 pad_84[0x18];
} GfxVfxEmitter;

typedef struct GfxVfxNodeA {
    s16 flags;
    s16 hit_type;
    s16 param_04;
    s16 damage;
    s16 param_08;
    s16 pad_0a;
    s16 param_0c;
    s16 pad_0e;
    s16 pad_10;
    Vec3s rot;
    Vec3f local_pos;
    Vec2f extent;
    GfxVfxFigureRef figure;
    GfxVfxSlot *channel_next[4];
    Vec3f pos_a;
    Vec3f pos_b;
    Vec3f delta;
    f32 avg_dist;
    u32 pad_68;
    s32 param_6c;
    f32 param_70;
    f32 param_74;
    f32 param_78;
    f32 param_7c;
    f32 param_80;
    f32 param_84;
    u32 pad_88[2];
    s16 tail_90;
    s16 tail_92;
    s16 tail_94;
    s16 tail_96;
    u32 pad_98;
} GfxVfxNodeA;

typedef struct GfxVfxNodeB {
    s16 flags;
    s16 param_02;
    s16 param_04;
    s16 param_06;
    s16 param_08;
    s16 param_0a;
    u8 pad_0c;
    u8 param_0d;
    s16 param_0e;
    Vec3f vec_10;
    s32 param_1c;
    Vec3f vec_20;
    Vec3f vec_2c;
    u32 pad_38[2];
    u16 val_40;
    u16 val_42;
    u16 val_44;
    u16 val_46;
    u16 val_48;
    u8 state_4a;
    u8 state_4b;
    s16 val_4c;
    Vec3s rot;
    Vec3f local_pos;
    Vec2f extent;
    GfxVfxFigureRef figure;
    u32 pad_6c;
    Vec3f pos_a;
    Vec3f pos_b;
    Vec3f delta;
    f32 avg_dist;
    u32 pad_98;
} GfxVfxNodeB;

union GfxVfxSlot {
    s16 flags;
    GfxVfxEmitter emitter;
    GfxVfxNodeA node_a;
    GfxVfxNodeB node_b;
};

#endif /* GFX_EFFECTS_AND_PARTICLES_CORE_H */
