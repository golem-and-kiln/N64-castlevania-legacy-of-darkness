#ifndef STAGE_ROT_STAIRWAY_ALPHA_H
#define STAGE_ROT_STAIRWAY_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Main state machine indices for the rotating stairway door dispatch */
typedef enum StageRotStairwayDoorState {
    STAGE_ROT_DOOR_STATE_INIT = 0,
    STAGE_ROT_DOOR_STATE_UPDATE = 1,
    STAGE_ROT_DOOR_STATE_CALLBACK = 2,
    STAGE_ROT_DOOR_STATE_WAIT_NEAR = 3,
    STAGE_ROT_DOOR_STATE_OPENING = 4,
    STAGE_ROT_DOOR_STATE_WAIT_OPEN = 5,
    STAGE_ROT_DOOR_STATE_CLOSING = 6,
    STAGE_ROT_DOOR_STATE_WAIT_CLOSE = 7
} StageRotStairwayDoorState;

/* Sub-state machine indices for door open/close cycle */
typedef enum StageRotStairwayDoorSubState {
    STAGE_ROT_DOOR_SUB_WAIT_NEAR = 0,
    STAGE_ROT_DOOR_SUB_OPENING = 1,
    STAGE_ROT_DOOR_SUB_WAIT_OPEN = 2,
    STAGE_ROT_DOOR_SUB_CLOSING = 3,
    STAGE_ROT_DOOR_SUB_WAIT_CLOSE = 4
} StageRotStairwayDoorSubState;

/* Door configuration entry in the stage overlay door table (12 bytes) */
typedef struct StageRotStairwayDoorConfig {
    u32 model_seg_addr;
    s16 open_phase;
    s16 close_phase;
    s16 cycle_frames;
    u8 auto_cycle;
    u8 pad_0b;
} StageRotStairwayDoorConfig;

/* Spawn descriptor attached to the door object */
typedef struct StageRotStairwaySpawnDesc {
    u32 header;
    u32 trigger_data[5];
    u16 entry_index;
    u16 pad_1a;
} StageRotStairwaySpawnDesc;

/* Scene figure / model hierarchy node used by the rotating stairway door */
typedef struct StageRotStairwayFigure {
    u16 kind_id;
    u16 flags;
    u32 pad_04[4];
    struct StageRotStairwayFigure *parent;
    u32 render_param_18;
    u32 pad_1c[2];
    u32 render_param_24;
    u32 pad_28[5];
    u32 model_seg_addr;
    s32 material_id;
    u32 pad_44[3];
    Vec3f pos;
    u32 pad_5c;
    Vec3s rot;
    u16 pad_66;
    u32 pad_68[3];
    void *display_handle;
    u32 xform_data[4];
} StageRotStairwayFigure;

/* Door collision / VFX volume descriptor allocated via GfxVfx_Step_0012 */
typedef struct StageRotStairwayCollider {
    s16 flags;
    s16 kind;
    s16 pad_04;
    s16 param_06;
    u16 pad_08;
    u16 attr_flags;
    u8 pad_0c[0x42];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 radius;
    f32 height;
} StageRotStairwayCollider;

/* Main rotating stairway door object */
typedef struct StageRotStairwayObj {
    s16 flags;
    u8 pad_02[6];
    u8 state_stack[6];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 pad_14[0x10];
    StageRotStairwayFigure *root_fig;
    u8 pad_28[0x0C];
    StageRotStairwayDoorConfig *door_cfg;
    StageRotStairwayCollider *collider;
    s32 (*saved_callback)(void *);
    u32 col_work[3];
    s16 col_state;
    u8 pad_4e[0x12];
    s32 (*step_callback)(void *, void *);
    u32 pad_64;
    void *model_asset_ptr;
    u32 pad_6c;
    StageRotStairwaySpawnDesc *spawn_desc;
} StageRotStairwayObj;

#endif /* STAGE_ROT_STAIRWAY_ALPHA_H */
