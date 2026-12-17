#ifndef STAGE_TOWER_ALCOVE_CORE_H
#define STAGE_TOWER_ALCOVE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*StageTowerAlcoveCallback)(void *node);

/* Top-level object state indices for Tower Alcove controllers. */
typedef enum StageTowerAlcoveState {
    ALCOVE_STATE_INIT = 0,
    ALCOVE_STATE_UPDATE = 1,
    ALCOVE_STATE_EXIT = 2
} StageTowerAlcoveState;

/* Sub-state indices dispatched during Tower Alcove active update. */
typedef enum StageTowerAlcoveSubState {
    ALCOVE_SUBSTATE_PHASE_A = 0,
    ALCOVE_SUBSTATE_PHASE_B = 1,
    ALCOVE_SUBSTATE_IDLE = 2
} StageTowerAlcoveSubState;

/* Two-byte hierarchical state slot inside a Tower Alcove object. */
typedef struct StageTowerAlcoveStateSlot {
    u8 counter;
    u8 state;
} StageTowerAlcoveStateSlot;

/* Spawn placement record referenced by Tower Alcove stage objects. */
typedef struct StageTowerAlcoveSpawnData {
    s32 header;
    Vec3f pos;
} StageTowerAlcoveSpawnData;

/* Figure/model instance allocated for Tower Alcove visual elements. */
typedef struct StageTowerAlcoveFigure {
    u16 kind;
    u16 flags;
    u8 pad_04[0x14];
    u32 prim_rgba;
    u32 reserved_1c;
    u32 env_rgba;
    u32 blend_rgba;
    s16 active_flag_a;
    s16 active_flag_b;
    u8 pad_2C[0x10];
    u32 dlist_addr;
    s32 anim_param;
    u8 pad_44[0x0C];
    f32 pos_x;
    f32 pos_y;
    u8 pad_58[0x1C];
    void *anim_handle;
} StageTowerAlcoveFigure;

/* Tower Alcove stage object extending the base hierarchical object layout. */
typedef struct StageTowerAlcoveObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageTowerAlcoveStateSlot state_stack[3];
    s16 state_depth;
    StageTowerAlcoveCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageTowerAlcoveFigure *figure;
    s16 state_index;
    s16 timer;
    void *aux_figure;
    f32 pos_x;
    StageTowerAlcoveCallback saved_callback;
    s32 fade_alpha_fixed;
    u8 pad_3C[0x28];
    s32 state_param;
    u8 pad_68[8];
    StageTowerAlcoveSpawnData *spawn_data;
} StageTowerAlcoveObj;

/* Packed 32-bit color and map parameter view overlaid on gGameState. */
typedef struct StageTowerAlcoveGameStateView {
    u8 pad_00[0x7C];
    u32 blend_rgba;
    u8 pad_80[0x2B0C - 0x80];
    u32 prim_rgba;
    s32 reserved_2b10;
    s32 stage_map_param;
} StageTowerAlcoveGameStateView;

STATIC_ASSERT(sizeof(StageTowerAlcoveStateSlot) == 2, "StageTowerAlcoveStateSlot size");
STATIC_ASSERT(sizeof(StageTowerAlcoveSpawnData) == 16, "StageTowerAlcoveSpawnData size");

#endif /* STAGE_TOWER_ALCOVE_CORE_H */
