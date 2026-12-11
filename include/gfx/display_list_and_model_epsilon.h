#ifndef GFX_DISPLAY_LIST_AND_MODEL_EPSILON_H
#define GFX_DISPLAY_LIST_AND_MODEL_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*GfxModelStateFn)(void *);

typedef struct GfxModelTargetTransform {
    u8 pad_00[0x50];
    Vec3f pos;
    s16 rot_x;
    s16 yaw;
    s16 rot_z;
} GfxModelTargetTransform;

typedef struct GfxModelActorSub {
    u32 sub_flags;
    u32 ctrl_flags;
    u16 field_08;
    u16 state_flags;
    u8 pad_0C[0x20];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    f32 field_38;
    f32 speed_scale;
    u8 pad_40[0x10];
    u8 transform_block[0x88];
    s16 step_timer;
    u8 pad_DA[4];
    s16 target_yaw;
    s16 anim_id;
    s16 motion_status;
    u8 pad_E4[0x28];
    s16 mode_10C;
    s16 aim_yaw;
    s32 lock_target;
    s32 field_114;
    f32 charge_ratio;
    f32 move_vec_x;
    f32 move_vec_y;
    f32 move_vec_z;
    u8 pad_128[0xCC];
    s32 target_node_ref;
} GfxModelActorSub;

typedef struct GfxModelActorState {
    u32 flags;
    u32 reserved_04;
    GfxModelActorSub sub;
} GfxModelActorState;

typedef struct GfxModelCtrlNode {
    s16 obj_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *target;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 param_30;
    void *actor;
} GfxModelCtrlNode;

typedef struct GfxModelAnimTable {
    s32 prefix[90];
    s32 group_a[5];
    s32 group_b[5];
    s32 group_c[5];
} GfxModelAnimTable;

typedef struct GfxGameStateView {
    s32 frame_counter;
    u8 pad_0004[4];
    f32 time_scale;
} GfxGameStateView;

typedef struct GfxGameStatePtr2B3C {
    u8 pad_0000[0x2B3C];
    s16 *ptr;
} GfxGameStatePtr2B3C;

typedef struct GfxGameStatePtr2B40 {
    u8 pad_0000[0x2B40];
    s16 *ptr;
} GfxGameStatePtr2B40;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_EPSILON_H */
