#ifndef GFX_RENDER_PIPELINE_EPSILON_H
#define GFX_RENDER_PIPELINE_EPSILON_H

#include <math.h>
#include "common.h"
#include "types/cvl_math.h"

#define GFX_COLOR_IMPACT_PRIMARY   0xFF8000FFU
#define GFX_COLOR_IMPACT_SECONDARY (((u32)0x80U << 24) | 0x0000FFU)

typedef void (*GfxRenderStateHandler)(void *);

typedef struct GfxLookupEntry {
    u32 flags;
    u8 pad_04[0x14];
    void *owner;
} GfxLookupEntry;

typedef struct GfxTargetEntry {
    u8 pad_00[0x08];
    u16 mask_flags;
    u16 pad_0A;
    u32 pad_0C;
    u32 pad_10;
    u32 pad_14;
    void *owner;
} GfxTargetEntry;

typedef struct GfxTargetHitInfo {
    u32 flags;
    u32 pad_04;
    void *target_obj;
    u32 target_part_id;
    Vec3f hit_pos;
    f32 distance;
} GfxTargetHitInfo;

typedef struct GfxVfxTarget {
    u16 pad_00;
    u16 mode;
    u16 pad_04;
    s16 length_06;
    u16 pad_08;
    u16 flags;
    u8 pad_0C[0x10];
    s32 hit_id;
    u8 pad_20[0x2B];
    u8 finished;
    u8 pad_4C[0x08];
    f32 radius_54;
    f32 radius_58;
    f32 pad_5C;
    f32 scale_60;
} GfxVfxTarget;

typedef struct GfxTransformBlock {
    u32 flags;
    u32 words[8];
} GfxTransformBlock;

typedef struct GfxProjMotion {
    u8 pad_00[4];
    s16 param_04;
    s16 type_id;
    s16 style_id;
    s16 pad_0A;
    GfxTransformBlock transform;
    s32 last_hit_id;
    u32 pad_34;
    s16 step_timer;
    s16 total_steps;
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f vel;
    f32 pad_60;
    f32 gravity;
    f32 pad_68;
    s16 spin_angle;
    s16 pad_6E;
    s16 ray_step;
    s16 impact_kind;
    Vec3f trail_pos[3];
    Vec3f hit_pos;
    Vec3f hit_normal;
} GfxProjMotion;

typedef struct GfxProjContext {
    u32 pad_00;
    GfxVfxTarget *vfx;
    GfxProjMotion motion;
} GfxProjContext;

typedef struct GfxSubTarget {
    u8 pad_00[0x60];
    u8 mode_60;
    u8 pad_61[2];
    u8 param_63;
    u8 param_64;
    u8 param_65;
    u8 param_66;
    u8 param_67;
    u16 flags_68;
} GfxSubTarget;

typedef struct GfxFigureModel {
    u8 pad_00[0x3C];
    u32 display_list;
    u32 segment_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x1C];
    u8 vfx_buf[16];
} GfxFigureModel;

typedef struct GfxRenderNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    GfxSubTarget *sub_target;
    void *prev_sibling;
    GfxFigureModel *model;
    u8 pad_28[0x0C];
    GfxProjContext *ctx;
    u8 pad_38[0x18];
    s32 spawn_param;
} GfxRenderNode;

typedef struct GfxBoneNode {
    u8 pad_00[0x10];
    struct GfxBoneNode *child_10;
    struct GfxBoneNode *next_14;
    u8 pad_18[0x38];
    Vec3f pos;
    u8 pad_5C[2];
    u16 yaw;
    u8 pad_60[0x48];
    Vec3f world_pos;
} GfxBoneNode;

typedef struct GfxSubRange {
    u32 pad_00;
    u32 pad_04;
    f32 range_08;
} GfxSubRange;

typedef struct GfxControllerInfo {
    u8 pad_00[0x0E];
    u16 flags_0E;
    u8 pad_10[0x1C];
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    f32 pad_38;
    f32 gravity;
    u8 pad_40[0x110];
    GfxSubRange *range_info;
    u8 pad_154[0x120];
    f32 height_274;
} GfxControllerInfo;

typedef struct RenderPipelineEpsilonGfxGameStateView {
    u8 pad_00[0x08];
    f32 time_scale;
    u8 pad_0C[0x286A];
    s16 speed_tier;
    u8 pad_2878[0xE8];
    GfxBoneNode *player_actor;
    u32 pad_2964;
    GfxControllerInfo *player_ctrl;
    u8 pad_296C[0x1AC];
    u32 stage_seg_base;
    u8 pad_2B1C[0x4A];
    s16 active_style;
} RenderPipelineEpsilonGfxGameStateView;

typedef struct GfxImpactSpriteState {
    u8 pad_00[0x28];
    s16 style_28;
    u8 pad_2A[0x34];
    s16 yaw_5E;
} GfxImpactSpriteState;

#endif /* GFX_RENDER_PIPELINE_EPSILON_H */
