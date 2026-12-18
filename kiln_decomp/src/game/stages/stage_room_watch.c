/*
 * Stage room watch controller: monitors two room groups and triggers
 * activation or deactivation when a room's state transitions.
 */

#include "game_api.h"
#include "stages/stage_room_watch.h"

static s32 StageRoomWatch_UpdateGroup(StageRoomWatchWork *work, s32 start, s32 end,
                                      s32 target_state) {
    s32 i;
    s32 j;

    for (i = start; i < end; i++) {
        s32 state = WorldGen_Leaf_0028(work->rooms[i]);

        if (state == target_state && state != work->prev_states[i]) {
            for (j = start; j < end; j++) {
                if (target_state != 0) {
                    WorldGen_Leaf_0026(work->rooms[j]);
                } else {
                    WorldGen_Leaf_0027(work->rooms[j]);
                }
                work->prev_states[j] = (s16)target_state;
            }
            return 1;
        }
        work->prev_states[i] = (s16)state;
    }
    return 0;
}

void *StageRoomWatch_Leaf_0001(void *node) {
    StageRoomWatchObject *obj = node;
    s16 depth = obj->state_depth + 1;
    s32 stack_offset = depth * 2;
    u8 fn_index;

    obj->state_depth = depth;
    obj->state_stack[stack_offset]++;
    fn_index = obj->state_stack[stack_offset + 1];

    switch (fn_index) {
        case ROOM_WATCH_STATE_INIT:
            StageRoomWatch_Leaf_0002(obj);
            break;
        case ROOM_WATCH_STATE_SETUP:
            StageRoomWatch_Step_0003(obj);
            break;
        case ROOM_WATCH_STATE_WAIT_ACTIVE:
            StageRoomWatch_Step_0004(obj);
            break;
        case ROOM_WATCH_STATE_WAIT_INACTIVE:
            StageRoomWatch_Step_0005(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

void StageRoomWatch_Leaf_0002(void *node) {
    StageRoomWatchObject *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x2C, 0) == 0) {
        obj->callback(obj);
        return;
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageRoomWatch_Step_0003(void *node) {
    static const u16 kRoomIds[STAGE_ROOM_WATCH_COUNT] = { 0, 9, 15, 24, 18, 19 };
    StageRoomWatchObject *obj = node;
    StageRoomWatchWork *work = obj->work;
    s32 i;

    for (i = 0; i < STAGE_ROOM_WATCH_COUNT; i++) {
        work->rooms[i] = WorldGen_Step_0030(kRoomIds[i]);
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

void StageRoomWatch_Step_0004(void *node) {
    StageRoomWatchObject *obj = node;
    StageRoomWatchWork *work = obj->work;

    if (StageRoomWatch_UpdateGroup(work, 0, 4, 1)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }
    if (StageRoomWatch_UpdateGroup(work, 4, STAGE_ROOM_WATCH_COUNT, 1)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoomWatch_Step_0005(void *node) {
    StageRoomWatchObject *obj = node;
    StageRoomWatchWork *work = obj->work;

    if (StageRoomWatch_UpdateGroup(work, 0, 4, 0)) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, ROOM_WATCH_STATE_WAIT_ACTIVE);
        return;
    }
    if (StageRoomWatch_UpdateGroup(work, 4, STAGE_ROOM_WATCH_COUNT, 0)) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, ROOM_WATCH_STATE_WAIT_ACTIVE);
    }
}
