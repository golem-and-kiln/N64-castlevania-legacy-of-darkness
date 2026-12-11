#ifndef STAGES_STAGE_OUTER_WALL_ALPHA_H
#define STAGES_STAGE_OUTER_WALL_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Binary-angle cardinal orientations (0x10000 = 360 deg) for falling slabs */
typedef enum OuterWallCardinalYaw {
    OUTER_WALL_YAW_POS_Z = 0x0000U,
    OUTER_WALL_YAW_POS_X = 0x4000U,
    OUTER_WALL_YAW_NEG_Z = 0x8000U,
    OUTER_WALL_YAW_NEG_X = 0xC000U
} OuterWallCardinalYaw;

/* Perimeter edge selector for gate impact dust bursts */
typedef enum OuterWallDustSide {
    OUTER_WALL_SIDE_POS_Z = 0,
    OUTER_WALL_SIDE_NEG_Z = 1,
    OUTER_WALL_SIDE_POS_X = 2,
    OUTER_WALL_SIDE_NEG_X = 3
} OuterWallDustSide;

/* Top-level state indices for Outer Wall lowering gates */
typedef enum OuterWallGateMainState {
    OUTER_WALL_GATE_MAIN_INIT = 0,
    OUTER_WALL_GATE_MAIN_UPDATE = 1,
    OUTER_WALL_GATE_MAIN_DESTROY = 2
} OuterWallGateMainState;

/* Sub-state indices for Outer Wall lowering gates */
typedef enum OuterWallGateSubState {
    OUTER_WALL_GATE_SUB_WAIT_TRIGGER = 0,
    OUTER_WALL_GATE_SUB_RUMBLE_WAIT = 1,
    OUTER_WALL_GATE_SUB_RUMBLE_STEP = 2,
    OUTER_WALL_GATE_SUB_WAIT_DROP = 3,
    OUTER_WALL_GATE_SUB_DROP = 4,
    OUTER_WALL_GATE_SUB_SPAWN_DUST = 5,
    OUTER_WALL_GATE_SUB_IDLE = 6
} OuterWallGateSubState;

/* Top-level state indices for Outer Wall collapsing slabs */
typedef enum OuterWallSlabMainState {
    OUTER_WALL_SLAB_MAIN_INIT = 0,
    OUTER_WALL_SLAB_MAIN_UPDATE = 1,
    OUTER_WALL_SLAB_MAIN_DESTROY = 2
} OuterWallSlabMainState;

/* Sub-state indices for Outer Wall collapsing slabs */
typedef enum OuterWallSlabSubState {
    OUTER_WALL_SLAB_SUB_WAIT_TRIGGER = 0,
    OUTER_WALL_SLAB_SUB_LOWER = 1,
    OUTER_WALL_SLAB_SUB_WAIT_COLLAPSE = 2,
    OUTER_WALL_SLAB_SUB_COLLAPSE = 3,
    OUTER_WALL_SLAB_SUB_IDLE = 4
} OuterWallSlabSubState;

/* Nested collapse sub-state indices for falling Outer Wall slabs */
typedef enum OuterWallSlabCollapseState {
    OUTER_WALL_SLAB_COLLAPSE_TIP = 0,
    OUTER_WALL_SLAB_COLLAPSE_FALL = 1
} OuterWallSlabCollapseState;

/* Two-byte nested state slot stored in object headers */
typedef struct OuterWallStateSlot {
    u8 step_count;
    u8 state_id;
} OuterWallStateSlot;

/* Stage actor placement parameters linked from object offset 0x70 */
typedef struct OuterWallSpawnParams {
    s32 header_flags;
    Vec3f pos;
    u8 pad_10[6];
    u16 yaw;
    u16 variant;
} OuterWallSpawnParams;

/* Configuration entry for Outer Wall lowering gates */
typedef struct OuterWallGateConfig {
    f32 min_y;
    u16 event_flag;
    u16 pad_06;
} OuterWallGateConfig;

/* Configuration entry for Outer Wall lift targets */
typedef struct OuterWallLiftConfig {
    f32 start_y;
    f32 target_y;
} OuterWallLiftConfig;

/* Scene-graph figure node layout used by Outer Wall stage props */
typedef struct OuterWallFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *owner_link;
    struct OuterWallFigure *parent;
    struct OuterWallFigure *next_sibling;
    struct OuterWallFigure *first_child;
    u32 ambient_color;
    u8 pad_1C[8];
    u32 diffuse_color;
    u8 pad_28[20];
    void *display_list;
    s32 asset_table;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u8 pad_70[4];
    void *extra_data;
    f32 transform_mtx[4][4];
} OuterWallFigure;

/* Child dust particle object spawned during gate rumble */
typedef struct OuterWallDustObj {
    u16 flags;
    u8 pad_02[50];
    Vec3f pos;
} OuterWallDustObj;

/* Outer Wall rising/lowering lift prop object */
typedef struct OuterWallLiftObj {
    u16 flags;
    u8 pad_02[6];
    OuterWallStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    u8 pad_14[16];
    OuterWallFigure *figure;
    u8 pad_28[12];
    s32 (*saved_destroy_fn)(void *);
    const OuterWallLiftConfig *config;
    s32 collision_work;
} OuterWallLiftObj;

/* Outer Wall lowering gate object */
typedef struct OuterWallGateObj {
    u16 flags;
    u8 pad_02[6];
    OuterWallStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    u8 pad_14[16];
    OuterWallFigure *figure;
    u8 pad_28[12];
    void (*saved_destroy_fn)(void *);
    const OuterWallGateConfig *config;
    s16 wait_timer;
    s16 pad_3E;
    f32 step_start_y;
    f32 current_y;
    s32 sound_handle;
    u8 pad_4C[28];
    void *collision_data;
    u8 pad_6C[4];
    OuterWallSpawnParams *spawn_params;
} OuterWallGateObj;

/* Outer Wall collapsing wall slab object */
typedef struct OuterWallSlabObj {
    u16 flags;
    u8 pad_02[6];
    OuterWallStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    u8 pad_14[16];
    OuterWallFigure *figure;
    u8 pad_28[12];
    s32 (*saved_destroy_fn)(void *);
    const u16 *event_flag_ptr;
    s16 angular_vel;
    s16 fall_frame;
    u8 pad_40[40];
    void *collision_data;
    u8 pad_6C[4];
    OuterWallSpawnParams *spawn_params;
} OuterWallSlabObj;

#endif /* STAGES_STAGE_OUTER_WALL_ALPHA_H */
