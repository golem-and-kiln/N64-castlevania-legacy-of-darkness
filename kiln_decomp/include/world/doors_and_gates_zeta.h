#ifndef WORLD_DOORS_AND_GATES_ZETA_H
#define WORLD_DOORS_AND_GATES_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorStateFunc)(void *);

typedef enum DoorSfxMode {
    DOOR_SFX_MODE_SIMPLE = 1,
    DOOR_SFX_MODE_POS = 2,
    DOOR_SFX_MODE_HANDLE = 3
} DoorSfxMode;

typedef enum DoorStageId {
    DOOR_STAGE_ID_02 = 2,
    DOOR_STAGE_ID_06 = 6,
    DOOR_STAGE_ID_07 = 7,
    DOOR_STAGE_ID_08 = 8,
    DOOR_STAGE_ID_17 = 17,
    DOOR_STAGE_ID_18 = 18,
    DOOR_STAGE_ID_19 = 19,
    DOOR_STAGE_ID_20 = 20,
    DOOR_STAGE_ID_25 = 25,
    DOOR_STAGE_ID_30 = 30,
    DOOR_STAGE_ID_32 = 32,
    DOOR_STAGE_ID_33 = 33,
    DOOR_STAGE_ID_41 = 41,
    DOOR_STAGE_ID_42 = 42
} DoorStageId;

typedef struct DoorsAndGatesDoorStateSlotV3 {
    u8 step;
    u8 handler_id;
} DoorsAndGatesDoorStateSlotV3;

typedef struct DoorSfxEntry {
    u16 sound_id;
    u8 flags;
    u8 pad_03;
} DoorSfxEntry;

typedef struct DoorMotionConfig {
    u8 pad_00[12];
    f32 target_pos;
    f32 max_speed;
    f32 accel;
} DoorMotionConfig;

typedef struct DoorHeaderConfig {
    u8 pad_00[4];
    u8 state_byte;
    u8 pad_05;
    u16 warp_id;
} DoorHeaderConfig;

typedef struct DoorSoundConfig {
    u8 pad_00[0x18];
    DoorSfxEntry sfx_open;
    DoorSfxEntry sfx_close;
    DoorSfxEntry sfx_move;
} DoorSoundConfig;

typedef struct DoorTriggerBox {
    u8 pad_00[8];
    s16 max_x;
    s16 max_y;
    s16 max_z;
    s16 min_x;
    s16 min_y;
    s16 min_z;
} DoorTriggerBox;

typedef struct DoorsAndGatesDoorStageEntry {
    u8 bytes[0x14];
} DoorsAndGatesDoorStageEntry;

typedef struct DoorsAndGatesDoorWarpEntry {
    u16 next_stage_id;
    u16 warp_flag;
    s32 check_param;
} DoorsAndGatesDoorWarpEntry;

typedef struct DoorsAndGatesDoorFigure {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5c[0x18];
    void *bound_data;
} DoorsAndGatesDoorFigure;

typedef struct DoorPlacement {
    u8 pad_00[4];
    u8 trigger_data[0x14];
    u16 variant_id;
    u16 pad_1a;
} DoorPlacement;

typedef struct DoorTargetPos {
    u8 pad_00[0x50];
    Vec3f pos;
} DoorTargetPos;

typedef struct DoorPlayerConfig {
    u8 pad_00[4];
    s32 state_val;
} DoorPlayerConfig;

typedef struct DoorPlayerNode {
    u8 pad_00[0x34];
    const DoorPlayerConfig *config;
} DoorPlayerNode;

typedef struct DoorCamState {
    u8 pad_00[0x2C];
    f32 vel_x;
    u8 pad_30[4];
    f32 vel_y;
} DoorCamState;

typedef struct DoorGameStateFlagView {
    u8 pad_0000[0x2964];
    const s32 *flag_ptr;
} DoorGameStateFlagView;

typedef struct DoorGameStateCamView {
    u8 pad_0000[0x2968];
    DoorCamState *cam_ptr;
} DoorGameStateCamView;

typedef struct DoorGameStatePlayerView {
    u8 pad_0000[0x2B6C];
    DoorPlayerNode *player_ptr;
} DoorGameStatePlayerView;

typedef union DoorStatusPair {
    u16 raw;
    struct {
        u8 active;
        u8 door_state;
    } parts;
} DoorStatusPair;

typedef union DoorActionPair {
    u16 raw;
    struct {
        u8 command;
        u8 pad;
    } parts;
} DoorActionPair;

typedef struct DoorObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    DoorsAndGatesDoorStateSlotV3 state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    DoorsAndGatesDoorFigure *figure_root;
    u8 pad_28[12];
    void *config;
    DoorStatusPair status;
    DoorActionPair action;
    f32 speed;
    u8 anim_flags;
    u8 pad_41[7];
    f32 progress;
    u8 pad_4c[12];
    s32 sound_handle;
    u8 pad_5c[20];
    DoorPlacement *placement;
} DoorObject;

#endif /* WORLD_DOORS_AND_GATES_ZETA_H */
