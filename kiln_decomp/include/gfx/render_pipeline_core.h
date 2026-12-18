#ifndef GFX_RENDER_PIPELINE_CORE_H
#define GFX_RENDER_PIPELINE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Scene figure node layout used by render-pipeline actor tracking (0xB8 bytes) */
typedef struct RenderFigureNode {
    s16 flags;
    u8 pad_02[14];
    struct RenderFigureNode *sibling;
    struct RenderFigureNode *child;
    u8 pad_18[56];
    Vec3f pos;
    s16 pitch_or_pad;
    s16 yaw;
    u8 pad_60[8];
    Vec3f look_pos;
    u8 pad_74[52];
    Vec3f world_pos;
    u8 pad_b4[4];
} RenderFigureNode;

/* Actor motion and targeting state embedded at offset 0x08 of RenderActorCtrl */
typedef struct RenderMotionState {
    u32 flags_main;
    u32 flags_aux;
    u16 state_bits;
    u16 reserved_0a;
    u16 anim_req_flags;
    u16 anim_ack_flags;
    s32 next_state;
    Vec3f pos;
    u8 pad_20[12];
    Vec3f vel;
    u8 pad_38[24];
    u8 model_pose_buf[64];
    u16 limb_flags;
    u8 pad_92[4];
    s16 anim_id;
    u8 anim_slot[64];
    s16 turn_step_count;
    s16 pad_da;
    s16 move_yaw;
    s16 pad_de;
    s16 pad_e0;
    s16 fallback_anim_id;
    u8 pad_e4[12];
    s16 lock_counter;
    u8 pad_f2[54];
    s16 resolved_anim_id;
    u8 pad_12a[170];
    u32 track_mask_a;
    u8 pad_1d8[28];
    u32 track_buf_a;
    u8 pad_1f8[44];
    u32 track_mask_b;
    u8 pad_228[28];
    u32 track_buf_b;
    u8 pad_248[64];
    f32 move_speed_scale;
    f32 dist_threshold;
    f32 chase_speed_scale;
    f32 max_range_threshold;
} RenderMotionState;

/* Outer actor control block referenced at offset 0x34 of RenderActorObject */
typedef struct RenderActorCtrl {
    u32 control_flags;
    void *model_ref;
    RenderMotionState motion;
} RenderActorCtrl;

/* Renderable actor object with hierarchical state stack */
typedef struct RenderActorObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[20];
    RenderFigureNode *figure;
    u8 pad_28[12];
    RenderActorCtrl *ctrl;
} RenderActorObject;

/* Global environment/camera tracking state block */
typedef struct RenderEnvState {
    u8 pad_00[4];
    u16 active_flag;
    u16 mode_flags;
    u16 extra_flags;
    u8 pad_0a[24];
    s16 target_yaw;
    u8 pad_24[16];
    f32 metric;
} RenderEnvState;

STATIC_ASSERT(sizeof(RenderMotionState) == 0x298, "RenderMotionState size");
STATIC_ASSERT(sizeof(RenderEnvState) == 0x38, "RenderEnvState size");

#endif /* GFX_RENDER_PIPELINE_CORE_H */
