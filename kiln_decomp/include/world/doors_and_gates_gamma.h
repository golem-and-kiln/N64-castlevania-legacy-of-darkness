#ifndef WORLD_DOORS_AND_GATES_GAMMA_H
#define WORLD_DOORS_AND_GATES_GAMMA_H

#include "common.h"
#include "types/cvl_structs.h"

typedef enum DoorAssetKind {
    DOOR_ASSET_KIND_1 = 1,
    DOOR_ASSET_KIND_2 = 2,
    DOOR_ASSET_KIND_3 = 3
} DoorAssetKind;

typedef struct DoorAssetRef {
    u16 asset_id;
    u8 flags;
    u8 pad_03;
} DoorAssetRef;

typedef struct DoorsAndGatesWorldDoorDesc {
    u8 pad_00[6];
    u8 state_id;
    u8 pad_07;
    u16 flags;
    u16 pad_0A;
    s32 (*check_fn)(void *);
    u16 key_id;
    u16 pad_12;
    s32 prompt_id;
    u8 side_a_room;
    u8 side_b_room;
    u8 pad_1A[4];
    DoorAssetRef primary_asset;
    DoorAssetRef secondary_asset;
    DoorAssetRef tertiary_asset;
} DoorsAndGatesWorldDoorDesc;

typedef struct DoorsAndGatesWorldDoorWork {
    u8 pad_00[8];
    DoorsAndGatesWorldDoorDesc *desc;
    u8 pad_0C[8];
    void *room_ctrl;
    u16 timer;
    u16 pad_1A;
    u16 locked_or_active;
    u8 mode_1e;
    u8 action_type;
    u8 pad_20;
    u8 side_result;
    u8 pad_22;
    u8 override_flag;
    u8 door_id;
    u8 pad_25[0x1B];
    s32 sound_handle;
} DoorsAndGatesWorldDoorWork;

typedef struct WorldDoorObj {
    u8 header[8];
    u8 state_stack[6];
    s16 state_depth;
    u8 reserved_10[0x14];
    CvlObjectNode *owner;
    u8 reserved_28[0x0C];
    DoorsAndGatesWorldDoorWork *door_work;
} WorldDoorObj;

typedef struct DoorFocusState {
    u8 pad_00[0x20];
    void *active_door;
} DoorFocusState;

typedef void *(*DoorStateCallback)(void *);

#endif /* WORLD_DOORS_AND_GATES_GAMMA_H */
