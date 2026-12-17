#ifndef STAGE_ROOM_WATCH_H
#define STAGE_ROOM_WATCH_H

#include "common.h"

#define STAGE_ROOM_WATCH_COUNT 6

typedef enum StageRoomWatchState {
    ROOM_WATCH_STATE_INIT = 0,
    ROOM_WATCH_STATE_SETUP = 1,
    ROOM_WATCH_STATE_WAIT_ACTIVE = 2,
    ROOM_WATCH_STATE_WAIT_INACTIVE = 3
} StageRoomWatchState;

typedef struct StageRoomWatchWork {
    u8 header[8];
    void *rooms[STAGE_ROOM_WATCH_COUNT];
    s16 prev_states[STAGE_ROOM_WATCH_COUNT];
} StageRoomWatchWork;

typedef struct StageRoomWatchObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30;
    StageRoomWatchWork *work;
} StageRoomWatchObject;

#endif /* STAGE_ROOM_WATCH_H */
