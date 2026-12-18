#ifndef CHAR_CORNELL_B_GAMMA_H
#define CHAR_CORNELL_B_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

struct CornellFigNode;

typedef struct CornellFigColorBytes {
    u8 pad[3];
    u8 alpha;
} CornellFigColorBytes;

typedef union CornellFigSlot1C {
    s32 word;
    CornellFigColorBytes bytes;
} CornellFigSlot1C;

typedef struct CornellFigMatrix {
    Vec3f row0;
    f32 w0;
    Vec3f row1;
    f32 w1;
    Vec3f row2;
    f32 w2;
    Vec3f trans;
    f32 w3;
} CornellFigMatrix;

typedef struct CornellFigTrailAnim {
    s16 pad_00;
    s16 pad_02;
    s16 base_angle;
    s16 timer;
    s16 duration;
    s16 amplitude;
    s16 rot_speed;
} CornellFigTrailAnim;

typedef struct CornellGrappleActor {
    u8 pad_00[0x14];
    struct CornellFigNode *fig;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
} CornellGrappleActor;

typedef struct CornellFigNode {
    s16 kind_flags;
    u16 flags;
    u32 attr_flags;
    struct CornellFigNode *parent;
    void *owner;
    struct CornellFigNode *next_sibling;
    struct CornellFigNode *first_child;
    s32 param_18;
    CornellFigSlot1C slot_1C;
    u32 field_20;
    CornellGrappleActor *actor;
    u8 pad_28[0x1C];
    void *parts[3];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    u32 field_64;
    Vec3f scale;
    u32 field_74;
    union {
        CornellFigMatrix matrix;
        CornellFigTrailAnim anim;
    } extra;
} CornellFigNode;

typedef struct CornellGrappleState {
    u32 pad_00;
    CornellGrappleActor *owner_actor;
    CornellFigNode *hand_fig;
    CornellFigNode *target_fig;
    s32 target_part_idx;
    f32 scale;
    u16 frame_count;
    u16 active_frames;
    u16 pad_1C;
    s16 retract_timer;
    u16 pad_20;
    s16 pitch_angle;
    u16 yaw_angle;
    s16 grapple_kind;
    f32 speed;
    s16 state_param_2C;
    s16 state_param_2E;
    u8 pad_30[0x0C];
    s16 state_param_3C;
    s16 state_param_3E;
    u8 pad_40[4];
    u8 alpha;
    u8 bounce_count;
    s8 sfx_variant;
    u8 sfx_cooldown;
    Vec3f pos_history[5];
    u16 step_count;
    s16 swing_param_86;
    s16 swing_param_88;
    s16 swing_param_8A;
    s16 swing_param_8C;
    s16 arc_step_scaled;
    f32 pull_dist_limit_90;
    f32 pull_dist_limit_94;
    f32 target_rel_y;
    f32 arc_peak_y;
    f32 arc_height_scaled;
    s32 light_handle;
    Vec3f light_pos;
    Vec3f hit_normal;
} CornellGrappleState;

typedef struct CornellGrappleConfig {
    u16 pad_00;
    u16 duration;
    s32 part_index;
    CornellFigNode *target_fig;
    Vec3f target_pos;
    f32 arc_height_scale;
    s16 arc_step_scale;
    s16 max_range;
} CornellGrappleConfig;

typedef struct CornellGrappleHitbox {
    s16 flags;
    u8 pad_02[4];
    s16 range;
    u8 pad_08[0x3E];
    s16 hit_step;
    u8 pad_48[3];
    u8 hit_flag;
} CornellGrappleHitbox;

typedef struct CornellGrappleOwnerWork {
    u8 pad_00[0x40];
    f32 vel_step_40;
    f32 vel_limit_44;
} CornellGrappleOwnerWork;

typedef struct CornellGrappleObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[0x14];
    CornellGrappleActor *actor;
    s16 state_index;
    s16 timer;
    CornellGrappleOwnerWork *owner_work;
    u8 pad_30[0x1C];
    CornellGrappleHitbox *hitbox;
    CornellGrappleState *state;
    CornellGrappleConfig *config;
    u32 pad_58;
    u32 flags_5C;
} CornellGrappleObj;

typedef struct CornellColResult {
    u32 flags;
    u8 pad_04[0x10];
    Vec3f normal;
    u8 pad_20[0x20];
    Vec3f pos;
    u8 pad_4C[0x13C];
} CornellColResult;

#endif /* CHAR_CORNELL_B_GAMMA_H */
