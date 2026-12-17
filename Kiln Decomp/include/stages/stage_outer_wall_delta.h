#ifndef STAGE_OUTER_WALL_DELTA_H
#define STAGE_OUTER_WALL_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Axis-aligned trigger zone bounds for outer wall area checks */
typedef struct OuterWallZoneBounds {
    f32 min_x;
    f32 min_y;
    f32 min_z;
    f32 max_x;
    f32 max_y;
    f32 max_z;
} OuterWallZoneBounds;

/* Hierarchical object state stack entry (2 bytes) */
typedef struct OuterWallStateFrame {
    u8 timer;
    u8 state;
} OuterWallStateFrame;

/* Scene model/figure block with position at 0x50 and scale at 0x68 */
typedef struct OuterWallModel {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u8 color_18[4];
    u8 pad_1C[0x08];
    u8 color_24[4];
    u8 pad_28[0x14];
    u32 dlist_addr;
    s32 render_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} OuterWallModel;

/* Debris particle inline data starting at offset 0x34 */
typedef struct OuterWallDebrisData {
    Vec3f origin;
    s16 fall_frame;
    s16 spawn_count;
} OuterWallDebrisData;

/* Debris spawner object layout */
typedef struct OuterWallDebrisObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    OuterWallStateFrame state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    OuterWallModel *model;
    u8 pad_28[0x0C];
    OuterWallDebrisData debris;
} OuterWallDebrisObj;

/* Target info record referenced at offset 0x70 by cleanup trampoline */
typedef struct OuterWallTargetInfo {
    s16 kind;
    s16 active_flag;
} OuterWallTargetInfo;

/* Object layout with target info pointer at offset 0x70 */
typedef struct OuterWallTargetObj {
    u8 pad_00[0x70];
    OuterWallTargetInfo *target_info;
} OuterWallTargetObj;

/* Sprite particle velocity record returned by sprite user-data getter */
typedef struct OuterWallParticleVel {
    f32 vx;
    f32 pad_04;
    f32 vy;
} OuterWallParticleVel;

/* Camera controller work block */
typedef struct OuterWallCameraWork {
    u8 pad_00[0x18];
    Vec3f cam_pos;
    Vec3f look_at;
} OuterWallCameraWork;

/* Camera controller object node */
typedef struct OuterWallCameraObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    OuterWallStateFrame state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    u8 pad_14[0x20];
    OuterWallCameraWork *work;
} OuterWallCameraObj;

/* Boss 13 camera context block stored at offset 0xDC inside boss work data */
typedef struct OuterWallBoss13CamCtx {
    f32 dist_primary;
    u32 yaw_angle;
    u8 pad_08[0x04];
    f32 dist_secondary;
    u8 pad_10[0x08];
    f32 min_player_dist;
    f32 min_boss_dist;
    s16 corner_index;
    u16 shake_param;
    u8 flags_24;
    u8 pad_25[3];
} OuterWallBoss13CamCtx;

/* Boss work block containing boss 13 camera context at offset 0xDC */
typedef struct OuterWallBossWork {
    u8 pad_00[0xDC];
    OuterWallBoss13CamCtx cam_ctx;
} OuterWallBossWork;

/* Boss actor object node */
typedef struct OuterWallBossObj {
    u8 pad_00[0x24];
    OuterWallModel *model;
    u8 pad_28[0x0C];
    OuterWallBossWork *work;
} OuterWallBossObj;

/* 4x4 row-major floating-point transform matrix */
typedef struct OuterWallMtx4f {
    f32 m[4][4];
} OuterWallMtx4f;

/* Debris state machine primary dispatch states */
typedef enum OuterWallDebrisMainState {
    OUTER_WALL_DEBRIS_STATE_INIT = 0,
    OUTER_WALL_DEBRIS_STATE_ACTIVE = 1,
    OUTER_WALL_DEBRIS_STATE_DESTROY = 2,
    OUTER_WALL_DEBRIS_STATE_SPAWN = 3,
    OUTER_WALL_DEBRIS_STATE_FALL = 4
} OuterWallDebrisMainState;

/* Debris state machine active sub-states */
typedef enum OuterWallDebrisSubState {
    OUTER_WALL_DEBRIS_SUB_SPAWN = 0,
    OUTER_WALL_DEBRIS_SUB_FALL = 1
} OuterWallDebrisSubState;

#endif /* STAGE_OUTER_WALL_DELTA_H */
