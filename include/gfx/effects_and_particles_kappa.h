#ifndef GFX_EFFECTS_AND_PARTICLES_KAPPA_H
#define GFX_EFFECTS_AND_PARTICLES_KAPPA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*KappaStateCallback)(void);

typedef struct KappaCameraData {
    u32 pad_00[6];
    Vec3f eye;
    Vec3f look;
} KappaCameraData;

typedef struct KappaCameraMgr {
    u32 pad_00[13];
    KappaCameraData *camera;
} KappaCameraMgr;

typedef struct KappaGlobalTarget {
    u32 pad_00[20];
    Vec3f pos;
} KappaGlobalTarget;

typedef struct KappaTargetInfo {
    u32 pad_00;
    Vec3f pos;
    u32 pad_10[2];
    u16 angle;
    u16 pad_1A;
} KappaTargetInfo;

typedef struct KappaEffectNode {
    s16 flags;
    s16 pad_02;
    s32 pad_04;
    s16 life;
    u16 draw_flags;
    u32 pad_0C[6];
    Vec3f pos;
    u32 pad_30[6];
    s16 pad_48;
    s16 decay_step;
    s32 active;
} KappaEffectNode;

typedef struct KappaSubEffectNode {
    u32 pad_00[5];
    s16 pad_14;
    s16 angle_z;
    f32 offset_x;
    u32 pad_1C[2];
    f32 scale_x;
    f32 scale_y;
} KappaSubEffectNode;

typedef struct KappaTreeNode {
    s16 flags;
    u16 pad_02;
    u32 pad_04[3];
    struct KappaTreeNode *next_sibling;
    struct KappaTreeNode *first_child;
    u32 pad_18[8];
    u32 phys_addr;
} KappaTreeNode;

typedef struct KappaActorWork {
    u32 pad_00[20];
    Vec3f base_pos;
    s16 state_id;
    s16 pad_5E_lo;
    u32 pad_60[18];
    Vec3f origin;
} KappaActorWork;

typedef struct KappaEffectSubState {
    u32 flags;
    f32 speed_val;
    f32 blend_val;
    u32 pad_0C[4];
    Vec3f offset_vec;
    f32 attr_28;
    f32 attr_2C;
    s16 attr_30;
    s16 attr_32;
    s16 attr_34;
    s16 pad_36;
} KappaEffectSubState;

typedef struct KappaEffectAnimData {
    u32 pad_00[41];
    u32 flags_a4;
    u32 flags_a8;
    s32 target_ref;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    s16 pad_B6;
    f32 scale_val;
    u32 pad_BC[2];
    f32 param_c4;
    f32 param_c8;
    f32 param_cc;
} KappaEffectAnimData;

typedef struct KappaEffectCtrl {
    u32 pad_00;
    KappaEffectNode *effect_node;
    KappaEffectAnimData anim;
    u32 pad_D8;
    KappaEffectSubState state;
    f32 anim_speed;
    f32 anim_damp;
} KappaEffectCtrl;

typedef struct KappaActor {
    u32 pad_00[9];
    KappaActorWork *work_data;
    u32 pad_28[3];
    KappaEffectCtrl *ctrl;
    u32 pad_38[14];
    KappaTargetInfo *target_info;
} KappaActor;

typedef struct KappaExtraLink {
    u32 pad_00[3];
    Vec3f *target_pos;
    u32 pad_10[7];
    u32 flags_2C;
} KappaExtraLink;

typedef struct KappaEffectParams {
    u32 pad_00;
    f32 val_04;
    f32 val_08;
    f32 dir_mode;
    f32 target_gain;
    f32 lerp_rate;
    f32 blend_thresh;
    f32 val_1C;
    u32 pad_20;
    s32 target_ref;
    KappaExtraLink *extra;
    s16 mode_id;
    s16 pad_2E;
} KappaEffectParams;

typedef struct KappaChainLink {
    s16 flags;
    s16 pad_02;
    u32 pad_04;
    struct KappaChainLink *next;
} KappaChainLink;

typedef struct KappaChainSub {
    u32 pad_00;
    KappaChainLink *target;
    KappaChainLink *override_node;
    KappaChainLink *fallback_node;
    u32 pad_10[5];
    u32 flags;
} KappaChainSub;

typedef struct KappaChainActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct KappaChainActor *parent;
    struct KappaChainActor *first_child;
    struct KappaChainActor *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 pad_30;
    KappaChainSub ctrl;
} KappaChainActor;

#endif /* GFX_EFFECTS_AND_PARTICLES_KAPPA_H */
