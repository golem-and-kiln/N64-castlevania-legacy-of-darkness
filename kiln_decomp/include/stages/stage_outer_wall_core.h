#ifndef STAGES_STAGE_OUTER_WALL_CORE_H
#define STAGES_STAGE_OUTER_WALL_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Stage-local object, figure, VFX, and spawn structures for Outer Wall core actors. */

typedef void (*OuterWallSpriteCallback)(void *);

typedef enum OuterWallGearStep {
    OUTER_WALL_GEAR_STEP_0 = 0,
    OUTER_WALL_GEAR_STEP_1 = 1,
    OUTER_WALL_GEAR_STEP_2 = 2
} OuterWallGearStep;

typedef enum OuterWallTrackerStep {
    OUTER_WALL_TRACKER_STEP_0 = 0,
    OUTER_WALL_TRACKER_STEP_1 = 1,
    OUTER_WALL_TRACKER_STEP_2 = 2,
    OUTER_WALL_TRACKER_STEP_3 = 3
} OuterWallTrackerStep;

typedef enum OuterWallDoorStep {
    OUTER_WALL_DOOR_STEP_0 = 0,
    OUTER_WALL_DOOR_STEP_1 = 1,
    OUTER_WALL_DOOR_STEP_2 = 2
} OuterWallDoorStep;

typedef enum OuterWallDoorSubStep {
    OUTER_WALL_DOOR_SUB_0 = 0,
    OUTER_WALL_DOOR_SUB_1 = 1,
    OUTER_WALL_DOOR_SUB_2 = 2
} OuterWallDoorSubStep;

typedef enum OuterWallGateStep {
    OUTER_WALL_GATE_STEP_0 = 0,
    OUTER_WALL_GATE_STEP_1 = 1,
    OUTER_WALL_GATE_STEP_2 = 2
} OuterWallGateStep;

typedef enum OuterWallGateSubStep {
    OUTER_WALL_GATE_SUB_0 = 0,
    OUTER_WALL_GATE_SUB_1 = 1,
    OUTER_WALL_GATE_SUB_2 = 2
} OuterWallGateSubStep;

typedef struct StageOuterWallOuterWallStateSlotV2 {
    u8 call_count;
    u8 state_index;
} StageOuterWallOuterWallStateSlotV2;

typedef struct StageOuterWallOuterWallGateConfig {
    f32 closed_y;
    f32 open_y;
    u16 flag_id;
    u16 pad_0a;
} StageOuterWallOuterWallGateConfig;

typedef struct OuterWallSpawnData {
    u32 header;
    Vec3f pos;
    u32 pad_10[2];
    u16 kind;
    u16 pad_1a;
} OuterWallSpawnData;

typedef struct OuterWallVfx {
    u16 type_flags;
    u16 pad_02[4];
    u16 render_flags;
} OuterWallVfx;

typedef struct OuterWallVfxPart {
    u16 type_id;
    u16 flags;
    u16 pad_04;
    s16 lifetime;
    u16 pad_08[5];
    s16 angle_z;
    u32 pad_14[2];
    f32 offset_x;
    f32 offset_z;
    f32 speed_y;
    f32 range;
} OuterWallVfxPart;

typedef struct StageOuterWallOuterWallFigureV2 {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u8 color_18[4];
    void *draw_list;
    f32 pad_20;
    u8 color_24[4];
    u32 pad_28[5];
    void *seg_asset;
    s32 asset_bank;
    u32 pad_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 pad_64[4];
    void *anim_or_col;
} StageOuterWallOuterWallFigureV2;

typedef struct OuterWallObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageOuterWallOuterWallStateSlotV2 state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageOuterWallOuterWallFigureV2 *fig;
    u32 reserved_28[3];
    union {
        struct {
            s32 (*saved_callback)(void *);
            OuterWallVfx *vfx;
            const s16 *angles;
            s16 angle_step;
            s16 pad_0e;
            s32 frame_count;
            s32 sound_handle;
        } gear;
        struct {
            StageOuterWallOuterWallFigureV2 *targets[6];
            OuterWallVfx *vfx;
            void (*post_vfx_callback)(void *);
            s16 active_index;
            s16 pad_22;
        } tracker;
        struct {
            s32 (*saved_callback)(void *);
            const u16 *flag_ptr;
            Vec3f base_pos;
            s32 sound_handle;
        } door;
        struct {
            s32 (*saved_callback)(void *);
            const StageOuterWallOuterWallGateConfig *cfg;
            Vec3f base_pos;
        } gate;
    } u;
    u32 reserved_58[2];
    s32 (*col_callback)(void *, void *);
    u32 reserved_64;
    void *col_data;
    u32 reserved_6c;
    OuterWallSpawnData *spawn_data;
} OuterWallObject;

#endif /* STAGES_STAGE_OUTER_WALL_CORE_H */
