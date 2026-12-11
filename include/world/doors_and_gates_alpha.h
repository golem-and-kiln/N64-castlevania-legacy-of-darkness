#ifndef WORLD_DOORS_AND_GATES_ALPHA_H
#define WORLD_DOORS_AND_GATES_ALPHA_H

#include "common.h"

typedef struct WorldDoorStateEntry {
    u8 step;
    u8 mode;
} WorldDoorStateEntry;

typedef struct WorldDoorDesc {
    u8 pad_00[6];
    u8 door_type;
} WorldDoorDesc;

typedef struct WorldDoorSubState {
    WorldDoorDesc *desc;
    u8 pad_04[18];
    u8 status;
    u8 cur_state;
    u8 prev_state;
    u8 pad_19[11];
    s16 direction;
    u8 pad_26[2];
    f32 offset;
    s16 angle;
    u8 pad_2E[2];
    f32 speed;
} WorldDoorSubState;

typedef struct WorldDoorWork {
    u8 pad_00[8];
    WorldDoorSubState sub;
} WorldDoorWork;

typedef struct WorldDoorFigure {
    u8 pad_00[0x54];
    f32 pos_y;
    f32 pos_z;
} WorldDoorFigure;

typedef struct WorldDoorInitPos {
    u8 pad_00[8];
    f32 base_y;
    f32 base_z;
} WorldDoorInitPos;

typedef struct WorldDoorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    WorldDoorStateEntry state_stack[3];
    s16 state_depth;
    u8 pad_10[0x14];
    WorldDoorFigure *figure;
    u8 pad_28[0x0C];
    WorldDoorWork *work;
    u8 pad_38[0x38];
    WorldDoorInitPos *init_pos;
} WorldDoorNode;

typedef void (*WorldDoorActionFn)(void *);
typedef void *(*WorldDoorStateHandlerFn)(void *);

typedef enum WorldDoorState {
    WORLD_DOOR_STATE_01 = 1,
    WORLD_DOOR_STATE_02 = 2,
    WORLD_DOOR_STATE_03 = 3,
    WORLD_DOOR_STATE_04 = 4,
    WORLD_DOOR_STATE_10 = 10,
    WORLD_DOOR_STATE_11 = 11,
    WORLD_DOOR_STATE_12 = 12,
    WORLD_DOOR_STATE_13 = 13
} WorldDoorState;

typedef enum WorldDoorType {
    WORLD_DOOR_TYPE_03 = 3, /* sets positive movement direction */
    WORLD_DOOR_TYPE_04 = 4  /* sets negative movement direction */
} WorldDoorType;

typedef struct WorldDoorStepHandlers {
    WorldDoorStateHandlerFn state_01_10;
    WorldDoorStateHandlerFn state_02;
    WorldDoorStateHandlerFn state_03;
    WorldDoorStateHandlerFn state_04;
    WorldDoorStateHandlerFn state_11;
} WorldDoorStepHandlers;

STATIC_ASSERT(sizeof(WorldDoorStateEntry) == 2, "WorldDoorStateEntry size");
STATIC_ASSERT(sizeof(WorldDoorDesc) == 7, "WorldDoorDesc size");
STATIC_ASSERT(sizeof(WorldDoorFigure) == 0x5C, "WorldDoorFigure size");
STATIC_ASSERT(sizeof(WorldDoorInitPos) == 0x10, "WorldDoorInitPos size");

#endif /* WORLD_DOORS_AND_GATES_ALPHA_H */
