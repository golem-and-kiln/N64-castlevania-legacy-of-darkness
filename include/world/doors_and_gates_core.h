#ifndef WORLD_DOORS_AND_GATES_CORE_H
#define WORLD_DOORS_AND_GATES_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorCoreActionFn)(void *);

typedef enum DoorCoreType {
    DOOR_CORE_TYPE_01 = 1,
    DOOR_CORE_TYPE_02 = 2,
    DOOR_CORE_TYPE_03 = 3,
    DOOR_CORE_TYPE_04 = 4,
    DOOR_CORE_TYPE_05 = 5,
    DOOR_CORE_TYPE_06 = 6,
    DOOR_CORE_TYPE_07 = 7,
    DOOR_CORE_TYPE_08 = 8,
    DOOR_CORE_TYPE_09 = 9,
    DOOR_CORE_TYPE_14 = 14
} DoorCoreType;

typedef enum DoorCoreCmd {
    DOOR_CORE_CMD_NONE = 0,
    DOOR_CORE_CMD_CLOSE = 1,
    DOOR_CORE_CMD_OPEN = 2,
    DOOR_CORE_CMD_3 = 3,
    DOOR_CORE_CMD_4 = 4
} DoorCoreCmd;

typedef enum DoorCoreState {
    DOOR_CORE_STATE_01 = 1,
    DOOR_CORE_STATE_02 = 2,
    DOOR_CORE_STATE_03 = 3,
    DOOR_CORE_STATE_04 = 4,
    DOOR_CORE_STATE_08 = 8,
    DOOR_CORE_STATE_09 = 9,
    DOOR_CORE_STATE_10 = 10,
    DOOR_CORE_STATE_11 = 11,
    DOOR_CORE_STATE_12 = 12,
    DOOR_CORE_STATE_13 = 13
} DoorCoreState;

typedef struct DoorZoneBounds {
    u8 pad_00[0x18];
    f32 half_x;
    u32 pad_1C;
    f32 half_z;
} DoorZoneBounds;

typedef struct DoorZoneEntry {
    DoorZoneBounds *bounds;
    u8 pad_04[8];
    Vec3f center;
    u8 pad_18[0x3C];
} DoorZoneEntry;

typedef struct DoorCoreStateEntry {
    u8 step;
    u8 mode;
} DoorCoreStateEntry;

typedef struct DoorCoreDesc {
    u32 model_seg_word;
    u8 seg_index;
    u8 sub_variant;
    u8 door_type;
    u8 pad_07[0x11];
    u8 side_a_room;
    u8 side_b_room;
    u8 pad_1A[0x12];
} DoorCoreDesc;

typedef struct DoorCoreSubState {
    DoorCoreDesc *desc;
    void *room_a;
    void *room_b;
    u8 pad_0C[6];
    u8 coll_active;
    u8 pad_13;
    s16 active_flag;
    u8 status;
    u8 cur_state;
    u8 prev_state;
    u8 pad_19[3];
    u8 door_slot_id;
    u8 pad_1D[7];
    s16 direction;
    u8 pad_26[2];
    f32 offset;
    s16 angle;
    u8 pad_2E[2];
    f32 speed;
    void (*saved_callback)(void *);
    s32 archive_handle;
} DoorCoreSubState;

typedef struct DoorCoreWork {
    u8 pad_00[8];
    DoorCoreSubState sub;
} DoorCoreWork;

typedef struct DoorCoreFigure {
    u16 flags_00;
    u16 flags;
    u32 attributes;
    u8 pad_08[8];
    struct DoorCoreFigure *next_sibling;
    struct DoorCoreFigure *first_child;
    u32 color_18;
    u8 pad_1C[8];
    u32 color_24;
    s16 seg_index;
    s16 sub_variant;
    u8 pad_2C[0x10];
    void *model_id;
    s32 level_id;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[2];
    s16 rot_y;
    u8 pad_60[0x14];
    void *draw_data;
} DoorCoreFigure;

typedef struct DoorCoreInitPos {
    u32 kind_flags;
    Vec3f pos;
    u8 pad_10[6];
    u16 base_yaw;
    u16 entry_index;
    u16 pad_1A;
} DoorCoreInitPos;

typedef struct DoorCoreObj {
    u16 flags;
    u16 pad_02;
    u32 attributes;
    DoorCoreStateEntry state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    DoorCoreFigure *figure;
    u8 pad_28[0x0C];
    DoorCoreWork *work;
    u8 pad_38[0x2C];
    u32 pending_cmd;
    void *coll_handle;
    u32 pad_6C;
    DoorCoreInitPos *init_pos;
} DoorCoreObj;

STATIC_ASSERT(sizeof(DoorZoneBounds) == 0x24, "DoorZoneBounds size");
STATIC_ASSERT(sizeof(DoorCoreStateEntry) == 2, "DoorCoreStateEntry size");
STATIC_ASSERT(sizeof(DoorCoreDesc) == 0x2C, "DoorCoreDesc size");
STATIC_ASSERT(sizeof(DoorCoreInitPos) == 0x1C, "DoorCoreInitPos size");

#endif /* WORLD_DOORS_AND_GATES_CORE_H */
