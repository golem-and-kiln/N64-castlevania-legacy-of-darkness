#ifndef WORLD_SCENE_AND_COLLISION_EPSILON_H
#define WORLD_SCENE_AND_COLLISION_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct ColAttachedPart {
    u8 pad_00[0x60];
    s16 angle;
} ColAttachedPart;

typedef struct ColSceneActor {
    s16 flags;
    u8 pad_02[0x12];
    ColAttachedPart *part;
    u8 pad_18[0x46];
    s16 yaw;
    u8 pad_60[0x8];
    f32 extents[3];
    u8 pad_74[0x34];
    Vec3f pos;
    f32 active_scale;
} ColSceneActor;

typedef struct ColRenderInfo {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x30];
    u32 *state_flags;
} ColRenderInfo;

typedef struct ColSpriteModelNode {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0xC];
    Vec3f center;
    u8 pad_74[0x4];
    f32 matrix[4][4];
} ColSpriteModelNode;

typedef struct ColSpriteNode {
    u8 pad_00[0x1C];
    ColSpriteModelNode *model_node;
} ColSpriteNode;

typedef struct ColShadowWork {
    u32 header;
    u32 flags;
    Vec3f pos;
    ColSceneActor *owner;
    ColSceneActor *attached;
    ColRenderInfo *render_info;
    f32 scale_x;
    f32 scale_z;
    u8 alpha_step;
    u8 fixed_alpha;
    u8 max_alpha_ratio;
    u8 pad_2B;
    f32 scale;
    f32 ground_y;
    Vec3f normal;
} ColShadowWork;

typedef struct ColHitSlot {
    u16 *surface_ptr;
    s32 state_04;
    f32 hit_dist;
    s32 state_0C;
    Vec3f normal;
    u8 pad_1C[0x24];
    f32 ground_y;
    u8 pad_44[0x1C];
} ColHitSlot;

typedef struct ColHitInfo {
    u32 flags;
    ColHitSlot primary;
    ColHitSlot secondary;
} ColHitInfo;

#endif /* WORLD_SCENE_AND_COLLISION_EPSILON_H */
