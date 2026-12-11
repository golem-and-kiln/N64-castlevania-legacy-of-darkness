#ifndef STAGE_MONSYO_BRIDGE_GAMMA_H
#define STAGE_MONSYO_BRIDGE_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Stage-local figure/model instance used by crest bridge objects. */
typedef struct StageMonsyoBridgeFigure {
    s16 type_id;
    u16 flags;
    u8 pad_04[20];
    u8 color[4];
    u8 pad_1C[8];
    u8 fog_color[4];
    u8 pad_28[20];
    u32 dlist_phys;
    u8 pad_40[16];
    Vec3f pos;
    u8 pad_5C[12];
    Vec3f scale;
} StageMonsyoBridgeFigure;

/* Spawn configuration record referenced by bridge lift/fade objects. */
typedef struct StageMonsyoBridgeSpawnInfo {
    u8 pad_00[4];
    f32 x;
    u8 pad_08[4];
    f32 z;
    u8 pad_10[8];
    u16 state_id;
    u8 pad_1A[2];
} StageMonsyoBridgeSpawnInfo;

/* Workspace overlay for bridge lift, fade, and time-of-day state machines. */
typedef union StageMonsyoBridgeWork {
    s32 (*saved_callback)(void *);
    s32 fade_alpha;
    s32 time_of_day;
    struct {
        u8 pad_00[4];
        f32 speed;
        f32 target_y;
        s16 tick_count;
    } lift;
} StageMonsyoBridgeWork;

/* Stage-local object node extending the standard hierarchical object layout. */
typedef struct StageMonsyoBridgeObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageMonsyoBridgeFigure *figure;
    u8 pad_28[12];
    StageMonsyoBridgeWork work;
    u8 pad_44[44];
    StageMonsyoBridgeSpawnInfo *spawn_info;
} StageMonsyoBridgeObject;

/* Target anchor descriptor referenced by bridge spark/effect state. */
typedef struct StageMonsyoBridgeEffectTarget {
    u8 pad_00[120];
    Vec3f anchor_pos;
} StageMonsyoBridgeEffectTarget;

/* Active sprite-effect tracking record returned by the sprite manager. */
typedef struct StageMonsyoBridgeEffectState {
    u8 pad_00[16];
    StageMonsyoBridgeEffectTarget *target;
    s16 state;
    s16 timer;
    f32 scale;
    f32 target_scale;
    Vec3f offset;
} StageMonsyoBridgeEffectState;

/* State indices for the screen fade root and sub-state machines. */
typedef enum StageMonsyoBridgeFadeRootState {
    BRIDGE_FADE_ROOT_INIT = 0,
    BRIDGE_FADE_ROOT_RUN = 1
} StageMonsyoBridgeFadeRootState;

typedef enum StageMonsyoBridgeFadeStepState {
    BRIDGE_FADE_STEP_ARM = 0,
    BRIDGE_FADE_STEP_IN = 1,
    BRIDGE_FADE_STEP_OUT = 2
} StageMonsyoBridgeFadeStepState;

/* State indices for the time-of-day root and phase state machines. */
typedef enum StageMonsyoBridgeTodRootState {
    BRIDGE_TOD_ROOT_INIT = 0,
    BRIDGE_TOD_ROOT_RUN = 1
} StageMonsyoBridgeTodRootState;

typedef enum StageMonsyoBridgeTodStage {
    BRIDGE_TOD_STAGE_0 = 0,
    BRIDGE_TOD_STAGE_1 = 1,
    BRIDGE_TOD_STAGE_2 = 2,
    BRIDGE_TOD_STAGE_3 = 3
} StageMonsyoBridgeTodStage;

/* State indices for the bridge spark/effect sprite state machine. */
typedef enum StageMonsyoBridgeEffectStateId {
    BRIDGE_EFFECT_STATE_INIT = 0,
    BRIDGE_EFFECT_STATE_GROW = 1,
    BRIDGE_EFFECT_STATE_HOLD = 2,
    BRIDGE_EFFECT_STATE_3 = 3,
    BRIDGE_EFFECT_STATE_4 = 4
} StageMonsyoBridgeEffectStateId;

#endif /* STAGE_MONSYO_BRIDGE_GAMMA_H */
