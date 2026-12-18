#ifndef STAGES_STAGE_OUTER_WALL_GAMMA_H
#define STAGES_STAGE_OUTER_WALL_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef s32 (*StageOuterWallActionFn)(void *);

/* Root outer wall state-machine indices. */
typedef enum StageOuterWallRootState {
    WALL_ROOT_INIT = 0,
    WALL_ROOT_LOOP = 1,
    WALL_ROOT_CLEANUP = 2,
    WALL_ROOT_SCAN_SLOTS = 3,
    WALL_ROOT_SPAWN_TARGET = 4,
    WALL_ROOT_ACTIVATE_STAGE = 5,
    WALL_ROOT_WAIT_TRIGGER = 6,
    WALL_ROOT_CUTSCENE = 7,
    WALL_ROOT_COMPLETE = 8,
    WALL_ROOT_ALL_DONE = 9,
    WALL_ROOT_IDLE_NOP = 10,
    WALL_ROOT_ALT_MODE = 11
} StageOuterWallRootState;

/* Cutscene camera sub-states for the outer wall sequence. */
typedef enum StageOuterWallCutsceneState {
    WALL_CUTSCENE_FADE_OUT = 0,
    WALL_CUTSCENE_AIM_CAMERA = 1,
    WALL_CUTSCENE_FADE_IN = 2,
    WALL_CUTSCENE_HOLD_TIMER = 3,
    WALL_CUTSCENE_IDLE_CAMERA = 4
} StageOuterWallCutsceneState;

/* Post-trigger completion sub-states. */
typedef enum StageOuterWallCompleteState {
    WALL_COMPLETE_RECORD_BIT = 0,
    WALL_COMPLETE_CHECK_BOUNDS = 1,
    WALL_COMPLETE_RESET_CHECK = 2
} StageOuterWallCompleteState;

/* Alternate mode sub-states when global bit 0 is set. */
typedef enum StageOuterWallAltState {
    WALL_ALT_FIND_TARGET = 0,
    WALL_ALT_WAIT_STATE = 1,
    WALL_ALT_MARK_ACTIVE = 2,
    WALL_ALT_IDLE_NOP = 3
} StageOuterWallAltState;

/* Two-byte entry in the hierarchical object state stack. */
typedef struct StageOuterWallStateSlot {
    u8 step;
    u8 state;
} StageOuterWallStateSlot;

/* Spawn configuration for each outer wall puzzle target slot. */
typedef struct StageOuterWallSpawnConfig {
    Vec3f pos;
    s16 kind_id;
    u16 spawn_param;
    u16 rot_x;
    u16 rot_y;
} StageOuterWallSpawnConfig;

/* Active visual/collision parameters attached at offset 0x34 of StageOuterWallNode. */
typedef struct StageOuterWallParams {
    u8 pad_00[2];
    u16 flags;
    Vec3f pos;
    s16 kind_id;
    u8 pad_12[2];
    u16 rot_x;
    u16 rot_y;
    u16 spawn_param;
} StageOuterWallParams;

/* Spawned child object referenced by StageOuterWallNode::target_obj. */
typedef struct StageOuterWallChildNode {
    u8 pad_00[0x10];
    void (*callback)(void *);
    u8 pad_14[0x20];
    u32 *status_flags;
    u8 pad_38[0x38];
    StageOuterWallParams *params;
} StageOuterWallChildNode;

/* Main outer wall puzzle/cutscene state-machine object. */
typedef struct StageOuterWallNode {
    u8 pad_00[8];
    StageOuterWallStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy)(void *);
    u8 pad_14[0x20];
    StageOuterWallParams *params;
    StageOuterWallChildNode *target_obj;
    s16 selected_slot;
    s16 timer;
    u8 pad_40[0x24];
    s32 progress_state;
} StageOuterWallNode;

/* Stage prop node updated by StageOuterWall_Step_0080. */
typedef struct StageOuterWallPropNode {
    u16 flags;
    u8 pad_02[0x32];
    StageOuterWallActionFn action;
    u8 pad_38[0x10];
    s32 archive_handle;
} StageOuterWallPropNode;

/* Minimal view of player/work entity with world position at offset 0x50. */
typedef struct StageOuterWallEntityPos {
    u8 pad_00[0x50];
    Vec3f pos;
} StageOuterWallEntityPos;

STATIC_ASSERT(sizeof(StageOuterWallStateSlot) == 2, "StageOuterWallStateSlot size");
STATIC_ASSERT(sizeof(StageOuterWallSpawnConfig) == 20, "StageOuterWallSpawnConfig size");

#endif /* STAGES_STAGE_OUTER_WALL_GAMMA_H */
