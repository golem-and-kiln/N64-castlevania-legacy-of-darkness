#ifndef UI_SPRITE_AND_HUD_CORE_H
#define UI_SPRITE_AND_HUD_CORE_H

#include "common.h"
#include "types/cvl_math.h"

struct UiMotionCtrl;

typedef struct UiSpriteNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    s32 (*callback)(void *);
    struct UiSpriteNode *parent;
    struct UiSpriteNode *first_child;
    struct UiSpriteNode *next_sibling;
    void *prev_sibling;
    void *target;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 pad_30;
    struct UiMotionCtrl *ctrl;
} UiSpriteNode;

typedef struct UiSceneNode {
    s16 flags;
    u16 flags_hi;
    u32 attr_flags;
    struct UiSceneNode *parent;
    void *owner_link;
    struct UiSceneNode *next_sibling;
    struct UiSceneNode *first_child;
    u8 pad_18[0x38];
    Vec3f world_pos;
    Vec3s world_rot;
    s16 rot_pad;
    u8 pad_64[4];
    Vec3f scale;
    s32 pad_74;
    Vec3f local_vec;
    u8 pad_84[0x24];
    Vec3f offset_pos;
} UiSceneNode;

typedef struct UiMotionCtrl {
    UiSceneNode *scene_node;
    u32 flags;
    Vec3f cur_pos;
    Vec3f start_pos;
    Vec3f target_pos;
    Vec3f vel;
    UiSpriteNode *owner_node;
    u32 state_flags;
    void *lock_flag;
    f32 duration;
    f32 speed;
    u8 pad_4C[11];
    u8 mode;
    u8 axis_count;
    u8 pad_59;
    u8 step_mask;
    u8 pad_5B[5];
    Vec3f offset_60;
    s16 rot[3];
    s16 rot_vel[3];
    s16 rot_target[3];
    u8 pad_7E[2];
    s32 (*prev_callback)(void *);
} UiMotionCtrl;

typedef struct UiDualBufferEntry {
    u8 header[3];
    u8 data[3];
    u8 tail[22];
} UiDualBufferEntry;

typedef struct UiDualBufferBlock {
    u8 pad_00[16];
    u8 slot_index;
    u8 pad_11[7];
    UiDualBufferEntry slots[2];
} UiDualBufferBlock;

#endif /* UI_SPRITE_AND_HUD_CORE_H */
