#ifndef STAGE_DESTRUCT_WALL_CORE_H
#define STAGE_DESTRUCT_WALL_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WallNodeCallback)(void *node);
typedef s32 (*WallNodeS32Callback)(void *node);

typedef enum WallCutsceneCamMode {
    WALL_CAM_MODE_0 = 0,
    WALL_CAM_MODE_1 = 1
} WallCutsceneCamMode;

/* Camera look-at and eye offset vectors referenced by destructible-wall cameras */
typedef struct WallCamData {
    u8 pad_00[24];
    Vec3f look_pos;
    Vec3f eye_pos;
} WallCamData;

/* Allocated destructible-wall display work descriptor */
typedef struct WallModelWork {
    u16 kind_id;
    u16 flags;
    u8 pad_04[20];
    u32 state_color;
    u8 pad_1C[8];
    u32 render_attr;
    u8 pad_28[20];
    s32 display_flags;
    s32 asset_param;
    u8 pad_44[48];
    void *dlist_handle;
} WallModelWork;

/* Destructible-wall actor node extending the base object layout */
typedef struct WallActorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    WallNodeCallback callback;
    struct WallActorNode *parent;
    struct WallActorNode *first_child;
    struct WallActorNode *next_sibling;
    void *prev_sibling;
    void *child_work;
    s16 state_index;
    s16 timer;
    void *figure;
    f32 pos_x;
    WallNodeCallback saved_callback;
    u8 pad_38[56];
    u8 *stage_data;
} WallActorNode;

/* Camera controller node referencing WallCamData at offset 0x34 */
typedef struct WallCamNode {
    u8 pad_00[52];
    WallCamData *cam_data;
} WallCamNode;

/* Scene figure node holding world position at 0x50 and child bone height at 0xAC */
typedef struct WallTargetFigure {
    u8 pad_00[20];
    struct WallTargetFigure *first_child;
    u8 pad_18[56];
    Vec3f world_pos;
    u8 pad_5C[80];
    f32 bone_y;
} WallTargetFigure;

/* Status record returned for player/target destructible-wall actors */
typedef struct WallStatusRecord {
    u32 flags;
    u8 pad_04[12];
    u8 mode;
} WallStatusRecord;

/* Collision ray/floor query buffer used during wall camera tracking */
typedef struct WallCamRayResult {
    u32 flags;
    u8 pad_04[8];
    f32 floor_height_hi;
    u8 pad_10[92];
    f32 floor_height_lo;
    u8 pad_70[32];
} WallCamRayResult;

#endif /* STAGE_DESTRUCT_WALL_CORE_H */
