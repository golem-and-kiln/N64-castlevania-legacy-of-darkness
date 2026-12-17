#ifndef STAGES_STAGE_SCIENCE_WING_ALPHA_H
#define STAGES_STAGE_SCIENCE_WING_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Sub-state indices for StageScienceWing_Step_0027 */
typedef enum StageSciencePhaseState {
    STAGE_SCIENCE_PHASE_RISE = 0,
    STAGE_SCIENCE_PHASE_WAIT = 1,
    STAGE_SCIENCE_PHASE_EXPAND = 2,
    STAGE_SCIENCE_PHASE_DOOR = 3
} StageSciencePhaseState;

/* Sub-state indices for StageScienceWing_Leaf_0033 */
typedef enum StageScienceGateState {
    STAGE_SCIENCE_GATE_INIT = 0,
    STAGE_SCIENCE_GATE_STEP = 1
} StageScienceGateState;

/* Sub-state indices for StageScienceWing_Step_0035 */
typedef enum StageScienceDoorState {
    STAGE_SCIENCE_DOOR_WAIT = 0,
    STAGE_SCIENCE_DOOR_EXIT = 1
} StageScienceDoorState;

/* Sub-state indices for StageScienceWing_Leaf_0037 */
typedef enum StageScienceBeamState {
    STAGE_SCIENCE_BEAM_INIT = 0,
    STAGE_SCIENCE_BEAM_STEP = 1
} StageScienceBeamState;

typedef void *(*StageScienceSpriteCb)(void *);

/* Two-byte hierarchical state stack entry on stage object nodes */
typedef struct StageScienceStateEntry {
    u8 sub_state;
    u8 state;
} StageScienceStateEntry;

/* Read-only 32-bit word view of gGameState fields copied into figure slots */
typedef struct StageScienceGameStateView {
    u8 pad_0000[0x7C];
    u32 fog_color;
    u8 pad_0080[0x2A8C];
    u32 ambient_color;
} StageScienceGameStateView;

/* Material/color and vertex oscillation block updated by StageScienceWing_Math_0031 */
typedef struct StageScienceModelData {
    u8 pad_00[0x18];
    f32 cos_vals[2];
    f32 sin_vals[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2B;
    s16 alpha;
    s16 env_alpha;
} StageScienceModelData;

/* Glow / door sub-object work block attached to node->aux_data */
typedef struct StageScienceGlowWork {
    u8 pad_00[0x08];
    StageScienceModelData *model;
    u8 pad_0C[0x0C];
    s32 (*step_fn)(void *);
} StageScienceGlowWork;

/* Beam / flame effect work block (0x14 bytes) allocated via CoreObj_Step_0067 */
typedef struct StageScienceBeamWork {
    u8 pad_00[0x08];
    u32 timer;
    void *vfx_handle;
    s32 (*orig_callback)(void *);
} StageScienceBeamWork;

/* Scene-graph figure node used by Science Wing stage actors */
typedef struct StageScienceFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x10];
    struct StageScienceFigure *child;
    u32 ambient_color;
    u8 pad_1C[0x08];
    u32 fog_color;
    u8 pad_28[0x10];
    s32 col_handle;
    u32 dlist_offset;
    u32 extra_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_y;
    u8 pad_5E[0x16];
    void *anim_ctx;
    u8 pad_78[0x30];
    Vec3f world_pos;
} StageScienceFigure;

/* VFX descriptor block returned by GfxVfx_Step_0012 */
typedef struct StageScienceVfxWork {
    u8 pad_00[0x02];
    u16 flags_02;
    u8 pad_04[0x02];
    u16 param_06;
    u8 pad_08[0x02];
    u16 flags_0A;
    u8 pad_0C[0x42];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f pos;
    f32 scale_60;
} StageScienceVfxWork;

/* Sprite transform block returned by UiSprite_Step_0160 */
typedef struct StageScienceSpriteWork {
    u8 pad_00[0x54];
    f32 pos_y;
} StageScienceSpriteWork;

/* Science Wing stage object node */
typedef struct StageScienceNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageScienceStateEntry state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 pad_14[0x10];
    StageScienceFigure *figure;
    u8 pad_28[0x0C];
    void *aux_data;
    u8 pad_38[0x2C];
    s32 anim_state;
} StageScienceNode;

#endif /* STAGES_STAGE_SCIENCE_WING_ALPHA_H */
