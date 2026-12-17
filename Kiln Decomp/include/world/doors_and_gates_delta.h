#ifndef WORLD_DOORS_AND_GATES_DELTA_H
#define WORLD_DOORS_AND_GATES_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorStateFunc)(void *);

enum DoorStageId {
    DOOR_STAGE_00 = 0,
    DOOR_STAGE_02 = 2,
    DOOR_STAGE_03 = 3,
    DOOR_STAGE_08 = 8,
    DOOR_STAGE_09 = 9,
    DOOR_STAGE_18 = 18,
    DOOR_STAGE_20 = 20,
    DOOR_STAGE_21 = 21,
    DOOR_STAGE_23 = 23,
    DOOR_STAGE_25 = 25,
    DOOR_STAGE_26 = 26,
    DOOR_STAGE_27 = 27,
    DOOR_STAGE_34 = 34,
    DOOR_STAGE_35 = 35,
    DOOR_STAGE_41 = 41
};

enum DoorType {
    DOOR_TYPE_1 = 1,
    DOOR_TYPE_2 = 2,
    DOOR_TYPE_3 = 3,
    DOOR_TYPE_4 = 4,
    DOOR_TYPE_5 = 5,
    DOOR_TYPE_6 = 6,
    DOOR_TYPE_7 = 7,
    DOOR_TYPE_8 = 8,
    DOOR_TYPE_9 = 9
};

enum DoorTriggerMode {
    DOOR_TRIGGER_MODE_0 = 0,
    DOOR_TRIGGER_MODE_1 = 1,
    DOOR_TRIGGER_MODE_2 = 2
};

enum DoorActionCmd {
    DOOR_CMD_1 = 1,
    DOOR_CMD_2 = 2,
    DOOR_CMD_3 = 3,
    DOOR_CMD_4 = 4
};

enum DoorActiveMode {
    DOOR_MODE_0 = 0,
    DOOR_MODE_1 = 1,
    DOOR_MODE_2 = 2,
    DOOR_MODE_3 = 3,
    DOOR_MODE_4 = 4
};

typedef struct DoorTriggerConfig {
    u8 pad_00[6];
    u8 result_code;
    u8 pad_07;
    u16 flags;
    u8 pad_0A[6];
    u16 flag_bit;
    u8 pad_12[2];
    s32 ui_arg;
    u8 pad_18[2];
    u8 default_value;
    u8 triggered_value;
    u8 alt_value;
    u8 pad_1D[3];
} DoorTriggerConfig;

typedef struct DoorTriggerState {
    u8 pad_00[8];
    DoorTriggerConfig *config;
    u8 pad_0C[16];
    s16 timer;
    u8 pad_1E;
    u8 status;
    u8 pad_20;
    u8 pending_ui;
    u8 pad_22;
    u8 alt_mode;
    u8 value;
    u8 pad_25[3];
} DoorTriggerState;

typedef struct DoorTriggerObj {
    u8 pad_00[0x34];
    DoorTriggerState *state;
} DoorTriggerObj;

typedef struct DoorEntry {
    void *model_id;
    u8 door_type;
    u8 trigger_mode;
    u8 initial_state;
    u8 pad_07;
    u16 flag_bit;
    u8 pad_0A[6];
    f32 max_speed;
    f32 accel;
    u8 pad_18[12];
} DoorEntry;

typedef struct DoorSpawnParams {
    u32 kind_flags;
    Vec3f pos;
    u8 pad_10[6];
    u16 base_angle;
    u16 entry_index;
    u8 pad_1A[2];
} DoorSpawnParams;

typedef struct DoorFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 ambient_color;
    u8 pad_1C[8];
    u32 fog_color;
    u8 pad_28[0x14];
    void *model_id;
    s32 bank_id;
    u8 pad_44[0x10];
    f32 pos_y;
    u8 pad_58[6];
    s16 rot_y;
    u8 pad_60[0x14];
    void *draw_data;
} DoorFigure;

typedef struct DoorStateSlot {
    u8 step;
    u8 kind;
} DoorStateSlot;

typedef struct DoorActor {
    u16 flags;
    u8 pad_02[6];
    DoorStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    DoorFigure *figure;
    u8 pad_28[0x0C];
    const DoorEntry *entry;
    u8 sub_state;
    u8 door_status;
    u8 active_mode;
    u8 prev_mode;
    f32 speed;
    u8 pad_40[4];
    s8 dir;
    u8 pad_45[3];
    f32 slide_offset;
    s16 angle_delta;
    u8 pad_4E[2];
    void (*saved_callback)(void *);
    u8 last_flag_state;
    u8 pad_55[3];
    s32 archive_handle;
    u8 pad_5C[8];
    u32 pending_action;
    void *coll_data;
    u8 pad_6C[4];
    DoorSpawnParams *spawn_params;
} DoorActor;

typedef struct DoorGameStateView {
    u8 pad_00[0x7C];
    u32 fog_color;
    u8 pad_80[0x2B0C - 0x80];
    u32 ambient_color;
} DoorGameStateView;

#endif /* WORLD_DOORS_AND_GATES_DELTA_H */
