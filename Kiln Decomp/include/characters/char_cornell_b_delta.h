#ifndef CHAR_CORNELL_B_DELTA_H
#define CHAR_CORNELL_B_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Directional probe slot selected from (tick_84 & 3) */
enum CornellProbeSlot {
    CORNELL_PROBE_SLOT_0 = 0,
    CORNELL_PROBE_SLOT_1 = 1,
    CORNELL_PROBE_SLOT_2 = 2,
    CORNELL_PROBE_SLOT_3 = 3
};

/* Three-phase sensor schedule selected from (tick_84 % 3) */
enum CornellSensorPhase {
    CORNELL_SENSOR_IDLE = 0,
    CORNELL_SENSOR_CLEARANCE = 1,
    CORNELL_SENSOR_TARGET_RAY = 2
};

/* Evade offset stepping mode */
enum CornellEvadeMode {
    CORNELL_EVADE_RANDOM = 0,
    CORNELL_EVADE_STEP_POS = 1,
    CORNELL_EVADE_STEP_NEG = 2
};

/* Status block attached to a lock-on target object */
typedef struct CornellTargetStatus {
    s32 flags;
    s32 active;
} CornellTargetStatus;

/* Lock-on target object referenced by homing state and lookup table */
typedef struct CornellTargetObj {
    s16 flags;
    u8 pad_02[0x32];
    CornellTargetStatus *status;
} CornellTargetObj;

/* Entry in the global target lookup table (0x1C bytes) */
typedef struct CornellLookupEntry {
    u32 flags;
    u32 part_mask;
    u8 pad_08[0x10];
    CornellTargetObj *target;
} CornellLookupEntry;

/* Scene-graph child node used for Cornell effect visibility chains */
typedef struct CornellDeltaFigNode {
    s16 flags;
    u8 pad_02[0x0E];
    struct CornellDeltaFigNode *next_sibling;
    struct CornellDeltaFigNode *first_child;
    u8 pad_18[0x07];
    u8 trail_alpha_1F;
    u8 pad_20[0x1C];
    u32 dlist_ptr_3C;
} CornellDeltaFigNode;

/* Primary figure node with world position at offset 0x50 */
typedef struct CornellDeltaFigure {
    u8 pad_00[0x14];
    CornellDeltaFigNode *first_child;
    u8 pad_18[0x38];
    Vec3f world_pos;
} CornellDeltaFigure;

/* Secondary trail/position sync node at offset 0x2C of the actor */
typedef struct CornellDeltaTrailNode {
    u8 pad_00[0x34];
    Vec3f pos;
} CornellDeltaTrailNode;

/* Sub-gauge descriptor attached at offset 0x4C of the actor */
typedef struct CornellDeltaGauge {
    s16 flags;
    u8 pad_02[0x04];
    s16 value_06;
    u8 pad_08[0x3E];
    s16 step_46;
    u8 pad_48[0x03];
    u8 active_4B;
} CornellDeltaGauge;

/* Tuning parameters attached at offset 0x54 of the actor */
typedef struct CornellDeltaParams {
    u16 val_00;
    u16 val_02;
    u8 pad_04[0x18];
    s16 val_1C;
    s16 val_1E;
} CornellDeltaParams;

/* Homing and energy tracking state attached at offset 0x50 of the actor */
typedef struct CornellDeltaState {
    u8 pad_00[0x0C];
    CornellTargetObj *target;
    s32 target_part;
    f32 ratio_14;
    s16 val_18;
    u8 pad_1A[0x02];
    u16 val_1C;
    u8 pad_1E[0x04];
    s16 angle_x;
    s16 angle_y;
    s16 index_26;
    f32 speed;
    s16 target_angle_x;
    s16 target_angle_y;
    Vec3f evade_offset;
    s16 evade_angle;
    u16 evade_timer;
    f32 target_dist;
    u8 val_44;
    u8 counter_45;
    u8 evade_mode;
    u8 cooldown_47;
    u8 pad_48[0x3C];
    u16 tick_84;
    u16 probe_idx;
    u16 sensor_flags;
    s16 offset_angle_x;
    s16 offset_angle_y;
    s16 turn_rate;
    f32 left_clear_dist;
    f32 right_clear_dist;
    f32 min_evade_y;
    f32 max_y;
    f32 decel_factor;
} CornellDeltaState;

/* Cornell homing effect actor object */
typedef struct CornellDeltaActor {
    u8 pad_00[0x08];
    u8 slot_08[6];
    u8 slot_0E[6];
    u8 pad_14[0x10];
    CornellDeltaFigure *figure;
    u8 pad_28[0x04];
    CornellDeltaTrailNode *sub_obj;
    u8 pad_30[0x1C];
    CornellDeltaGauge *gauge;
    CornellDeltaState *state;
    CornellDeltaParams *params;
    u32 flags;
} CornellDeltaActor;

/* Environment clearance probe output filled by GfxRender_Math_0090 */
typedef struct CornellRayProbeResult {
    u32 flags;
    u8 pad_04[0x08];
    f32 dist_pos;
    u8 pad_10[0x5C];
    f32 dist_neg;
    u8 pad_70[0x11C];
} CornellRayProbeResult;

#endif /* CHAR_CORNELL_B_DELTA_H */
