#ifndef CORE_MATH_AND_LISTS_ALPHA_H
#define CORE_MATH_AND_LISTS_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

#define CVL_CULL_VISIBLE 0x40000000U
#define CVL_CULL_CULLED  0x80000000U

#define CVL_NODE_FLAG_USE_BOUNDS    0x0001
#define CVL_NODE_FLAG_USE_TARGET    0x0002
#define CVL_NODE_FLAG_SKIP_SCALE    0x0008
#define CVL_NODE_FLAG_LIGHT_GROUP   0x0020
#define CVL_NODE_FLAG_CAMERA_ALT    0x0040
#define CVL_NODE_FLAG_CAMERA_MASK   0x00C0
#define CVL_NODE_FLAG_SORT_PRIORITY 0x0200
#define CVL_NODE_FLAG_STOP_SIBLINGS 0x0800

#define CVL_DRAW_FLAG_FORCE_VISIBLE 0x0080U
#define CVL_DRAW_FLAG_RENDERABLE    0x1000U
#define CVL_DRAW_FLAG_USE_ALT_POS   0x8000U

typedef struct CvlCameraClipInfo {
    u32 header[3];
    f32 near_dist;
    f32 reserved_10;
    f32 far_dist;
} CvlCameraClipInfo;

typedef struct CvlNodeBoundsInfo {
    u8 pad_00[24];
    s16 min_y;
    s16 max_y;
    s16 radius;
    s16 pad_1e;
} CvlNodeBoundsInfo;

typedef struct CvlNodeTargetInfo {
    u8 pad_00[12];
    Vec3f pos;
} CvlNodeTargetInfo;

typedef struct CvlRenderNode {
    s16 type_flags;
    u16 draw_flags;
    u8 pad_04[12];
    struct CvlRenderNode *next_sibling;
    struct CvlRenderNode *first_child;
    u8 pad_18[32];
    struct CvlRenderNode *prev_light;
    CvlCameraClipInfo *clip_info;
    s32 light_index;
    u8 pad_44[12];
    Vec3f pos;
    u8 pad_5c[12];
    Vec3f target_or_scale;
    CvlNodeBoundsInfo *bounds_info;
    CvlNodeTargetInfo *target_info;
    u8 pad_7c[44];
    Vec3f alt_pos;
} CvlRenderNode;

typedef union CvlCullLink {
    struct CvlCullEntry *next_group;
    void *light_node;
} CvlCullLink;

typedef struct CvlCullEntry {
    u32 cull_flags;
    CvlRenderNode *node;
    f32 dist;
    f32 dist_extra;
    CvlCullLink link;
    struct CvlCullEntry *next_item;
} CvlCullEntry;

typedef struct CvlScaleKeyFrame {
    s32 word0;
    u32 word1;
} CvlScaleKeyFrame;

typedef union CvlArgPtr {
    void *ptr;
    u32 u32_val;
    s32 s32_val;
} CvlArgPtr;

#endif /* CORE_MATH_AND_LISTS_ALPHA_H */
