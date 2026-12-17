#ifndef STAGES_STAGE_BRIDGE_SPAN_H
#define STAGES_STAGE_BRIDGE_SPAN_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte nested state machine slot (step counter and state ID) */
typedef struct StageBridgeStateSlot {
    u8 step;
    u8 state;
} StageBridgeStateSlot;

/* Overlay spawn record referenced by stage bridge span actors */
typedef struct StageBridgeSpanSpawnData {
    u8 pad_00[4];
    Vec3f pos;
    u8 pad_10[6];
    u16 rot_y;
    u16 variant;
} StageBridgeSpanSpawnData;

/* 3D model/figure work object allocated for bridge span entities */
typedef struct StageBridgeSpanModel {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    u32 color_18;
    u8 pad_1C[8];
    u32 color_24;
    s16 anim_a;
    s16 anim_b;
    u8 pad_2C[16];
    u32 dlist_id;
    s32 scene_ctx;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[18];
    void *col_handle;
} StageBridgeSpanModel;

/* View of gGameState fields read when initializing bridge span models */
typedef struct StageBridgeGameStateView {
    u8 pad_00[0x7C];
    u32 color_7C;
    u8 pad_80[0x2B0C - 0x80];
    u32 color_2B0C;
    u32 pad_2B10;
    s32 scene_ctx_2B14;
} StageBridgeGameStateView;

/* Static configuration entry for the bridge span statue actor */
typedef struct StageBridgeMinizoConfig {
    u32 dlist_id;
    u16 init_flags;
    u8 default_pos;
    u8 pad_07;
} StageBridgeMinizoConfig;

/* Actor layout for the bridge span statue controller */
typedef struct StageBridgeMinizoActor {
    u16 flags;
    u8 pad_02[6];
    StageBridgeStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[16];
    StageBridgeSpanModel *model;
    u8 pad_28[12];
    const StageBridgeMinizoConfig *config;
    u16 active_flags;
    u8 pos_index;
    u8 pad_3B[44];
    u8 target_pos_index;
    u8 pad_68[8];
    StageBridgeSpanSpawnData *spawn_data;
} StageBridgeMinizoActor;

/* Static configuration descriptor for a sliding bridge hatch door */
typedef struct StageBridgeHatchConfig {
    u32 dlist_id;
    u8 tex_bank;
    u8 tex_idx;
    u8 dir_kind;
    u8 pad_07[17];
    u8 msg_above;
    u8 msg_below;
    u8 pad_1A[2];
} StageBridgeHatchConfig;

/* Trigger state block passed to world door trigger helpers */
typedef struct StageBridgeDoorTrigger {
    Vec3f pos;
    u16 active;
    u16 pad_0E;
} StageBridgeDoorTrigger;

/* Work buffer for a sliding bridge hatch door */
typedef struct StageBridgeHatchWork {
    u8 pad_00[8];
    const StageBridgeHatchConfig *config;
    u8 pad_0C[14];
    u8 coll_active;
    u8 pad_1B[3];
    u8 slide_done;
    u8 state;
    u8 prev_state;
    u8 pad_21[11];
    s16 slide_dir;
    u8 pad_2E[2];
    f32 slide_dist;
    u8 pad_34[8];
    void (*saved_callback)(void *);
    u8 pad_40[4];
    f32 hatch_lift;
    StageBridgeDoorTrigger trigger;
} StageBridgeHatchWork;

/* Actor layout for a sliding bridge hatch door */
typedef struct StageBridgeHatchActor {
    u16 flags;
    u8 pad_02[6];
    StageBridgeStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[16];
    StageBridgeSpanModel *model;
    u8 pad_28[12];
    StageBridgeHatchWork *work;
    u8 pad_38[40];
    s32 (*col_callback)(void *, void *);
    u32 door_state;
    void *col_ctx;
    u8 pad_6C[4];
    StageBridgeSpanSpawnData *spawn_data;
} StageBridgeHatchActor;

/* Axis-aligned bounding box used for hatch activation zones */
typedef struct StageBridgeZoneBox {
    Vec3f min;
    Vec3f max;
} StageBridgeZoneBox;

/* State IDs for the bridge span statue dispatcher */
typedef enum StageBridgeMinizoState {
    BRIDGE_MINIZO_STATE_INIT   = 0,
    BRIDGE_MINIZO_STATE_UPDATE = 1
} StageBridgeMinizoState;

/* Active door movement modes for the sliding bridge hatch */
typedef enum StageBridgeHatchMode {
    BRIDGE_HATCH_MODE_OPEN  = 1,
    BRIDGE_HATCH_MODE_CLOSE = 2
} StageBridgeHatchMode;

/* Sub-step indices for the hatch open/close state tables */
typedef enum StageBridgeDoorStep {
    BRIDGE_DOOR_STEP_0 = 0,
    BRIDGE_DOOR_STEP_1 = 1,
    BRIDGE_DOOR_STEP_2 = 2,
    BRIDGE_DOOR_STEP_3 = 3,
    BRIDGE_DOOR_STEP_4 = 4,
    BRIDGE_DOOR_STEP_5 = 5
} StageBridgeDoorStep;

/* Config direction kinds mapped to +1 / -1 hatch slide direction */
typedef enum StageBridgeDoorDirKind {
    BRIDGE_DOOR_DIR_KIND_POS = 8,
    BRIDGE_DOOR_DIR_KIND_NEG = 9
} StageBridgeDoorDirKind;

#endif /* STAGES_STAGE_BRIDGE_SPAN_H */
