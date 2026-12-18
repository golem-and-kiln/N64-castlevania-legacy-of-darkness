#ifndef STAGE_CASTLE_GATE_ALPHA_H
#define STAGE_CASTLE_GATE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum StageGatePhase {
    STAGE_GATE_PHASE_NONE = 0,
    STAGE_GATE_PHASE_RAISE = 1,
    STAGE_GATE_PHASE_LOWER = 2,
    STAGE_GATE_PHASE_SET_HIGH = 3,
    STAGE_GATE_PHASE_SET_LOW = 4
} StageGatePhase;

typedef enum StageGateSubAction {
    STAGE_GATE_SUB_ACT_0 = 0,
    STAGE_GATE_SUB_ACT_1 = 1,
    STAGE_GATE_SUB_ACT_2 = 2,
    STAGE_GATE_SUB_ACT_3 = 3,
    STAGE_GATE_SUB_ACT_4 = 4
} StageGateSubAction;

typedef struct StageGateStateSlot {
    u8 substate;
    u8 action;
} StageGateStateSlot;

typedef struct StageGateConfig {
    void *model_desc;
    s32 pad_04;
    s32 pad_08;
    f32 max_height;
    f32 speed;
    f32 accel;
} StageGateConfig;

typedef struct StageGateSpawnInfo {
    s32 pad_00;
    Vec3f pos;
    s32 pad_10;
    s32 pad_14;
    u16 gate_type;
} StageGateSpawnInfo;

typedef struct StageGateFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u32 render_flags_18;
    void *draw_list;
    s32 pad_20;
    u32 render_flags_24;
    u8 pad_28[0x14];
    void *model_desc;
    s32 work_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *world_link;
} StageGateFigure;

typedef struct StageGateColChild {
    u8 pad_00[0x10];
    void (*callback)(void *);
} StageGateColChild;

typedef struct StageGateColData {
    s32 pad_00;
    Vec3f pos;
    s16 object_id;
    s16 pad_12;
    u16 spawn_param_a;
    u16 spawn_param_b;
    u16 trigger_id;
    u16 pad_1A;
    s32 pad_1C;
} StageGateColData;

typedef struct StageGateColPreset {
    u32 flags_00;
    u32 pad_04;
    f32 param_08;
    f32 param_0C;
    s16 object_id;
    s16 pad_12;
    u16 spawn_param_a;
    u16 spawn_param_b;
    u16 trigger_id;
    u16 pad_1A;
    u32 pad_1C;
} StageGateColPreset;

typedef struct StageGateObject {
    s16 flags;
    s16 kind_pad;
    u32 attributes;
    StageGateStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageGateFigure *figure;
    u8 pad_28[0x0C];
    const StageGateConfig *config;
    u8 pad_38;
    u8 phase_done;
    u8 state;
    u8 prev_state;
    f32 velocity;
    u32 timer;
    s32 pad_44;
    f32 height_offset;
    s32 pad_4C;
    void (*saved_callback)(void *);
    s32 pad_54;
    s32 pad_58;
    StageGateColChild *col_child;
    u8 pad_60[0x08];
    void *world_handle;
    s32 pad_6C;
    StageGateSpawnInfo *spawn_info;
} StageGateObject;

typedef struct StageGateSmokeWork {
    u8 pad_00[0x50];
    Vec3f pos;
} StageGateSmokeWork;

typedef struct StageGateBoundsWork {
    f32 state_00;
    s16 flags_04;
    s16 pad_06;
    f32 min_x;
    f32 max_x;
    f32 top_y;
    f32 bottom_y;
    f32 mid_x;
    f32 alt_top_y;
    f32 alt_bottom_y;
} StageGateBoundsWork;

#endif /* STAGE_CASTLE_GATE_ALPHA_H */
