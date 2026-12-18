/* State machine handlers and kinematics for swinging doors and rising gates. */

#include "game_api.h"
#include "world/doors_and_gates_alpha.h"

static void WorldDoor_AdvanceSpeed(WorldDoorSubState *sub, f32 max_speed, f32 accel) {
    if (max_speed <= sub->speed) {
        sub->speed = max_speed;
    } else {
        sub->speed += accel;
    }
}

static void WorldDoor_FinishAngleClose(WorldDoorNode *node, WorldDoorSubState *sub) {
    sub->angle = 0;
    sub->status = 2;
    sub->speed = 0.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

static void WorldDoor_FinishOffsetMove(WorldDoorNode *node, WorldDoorSubState *sub, f32 end_offset, u8 status) {
    sub->offset = end_offset;
    sub->status = status;
    sub->speed = 0.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

static void WorldDoor_DispatchSubAction(WorldDoorNode *node, void *raw_table) {
    const WorldDoorActionFn *actions = raw_table;
    s16 depth = (s16)(node->state_depth + 1);
    WorldDoorStateEntry *entry = &node->state_stack[depth];

    node->state_depth = depth;
    entry->step++;
    actions[entry->mode](node);
    node->state_depth--;
}

static void *WorldDoor_UpdatePosY(WorldDoorNode *node, void *raw_table) {
    WorldDoorWork *work = node->work;
    WorldDoorInitPos *init_pos = node->init_pos;
    WorldDoorFigure *figure = node->figure;

    WorldDoor_DispatchSubAction(node, raw_table);
    figure->pos_y = init_pos->base_y + work->sub.offset;
    return NULL;
}

static void *WorldDoor_UpdatePosZ(WorldDoorNode *node, void *raw_table) {
    WorldDoorWork *work = node->work;
    WorldDoorInitPos *init_pos = node->init_pos;
    WorldDoorFigure *figure = node->figure;

    WorldDoor_DispatchSubAction(node, raw_table);
    figure->pos_z = init_pos->base_z + ((f32)work->sub.direction * work->sub.offset);
    return &work->sub;
}

static s32 WorldDoor_RunStep(WorldDoorNode *node, const WorldDoorStepHandlers *handlers) {
    WorldDoorSubState *sub = &node->work->sub;

    if (sub->cur_state != 0 && sub->cur_state != sub->prev_state) {
        CoreObj_Leaf_0047(node->state_stack, &node->state_depth, 0);
    }

    switch (sub->cur_state) {
    case WORLD_DOOR_STATE_01:
    case WORLD_DOOR_STATE_10:
        handlers->state_01_10(node);
        break;
    case WORLD_DOOR_STATE_02:
        handlers->state_02(node);
        break;
    case WORLD_DOOR_STATE_03:
        handlers->state_03(node);
        break;
    case WORLD_DOOR_STATE_04:
        handlers->state_04(node);
        break;
    case WORLD_DOOR_STATE_11:
        handlers->state_11(node);
        break;
    case WORLD_DOOR_STATE_12:
        WorldDoor_Leaf_0074(node);
        break;
    case WORLD_DOOR_STATE_13:
        WorldDoor_Leaf_0075(node);
        break;
    default:
        break;
    }

    sub->prev_state = sub->cur_state;
    return sub->cur_state;
}

s32 WorldDoor_Leaf_0027(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorWork *work = node->work;

    work->sub.angle = 0x4000;
    work->sub.status = 1;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void WorldDoor_Leaf_0028(void) {
}

void WorldDoor_Leaf_0029(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    WorldDoor_AdvanceSpeed(sub, 546.133362f, 36.4088898f);
    sub->angle = (s16)(sub->angle - (s32)sub->speed);
    if (sub->angle <= 0) {
        WorldDoor_FinishAngleClose(node, sub);
    }
}

s32 WorldDoor_Leaf_0030(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorWork *work = node->work;

    work->sub.angle = 0;
    work->sub.status = 2;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void WorldDoor_Leaf_0031(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    WorldDoor_AdvanceSpeed(sub, 546.133362f, 36.4088898f);
    sub->angle = (s16)(sub->angle - (s32)(sub->speed * 12.0));
    if (sub->angle <= 0) {
        WorldDoor_FinishAngleClose(node, sub);
    }
}

s32 WorldDoor_Step_0032(void *arg) {
    static const WorldDoorStepHandlers s_handlers = {
        WorldDoor_Leaf_0033,
        WorldDoor_Leaf_0034,
        WorldDoor_Leaf_0035,
        WorldDoor_Leaf_0036,
        WorldDoor_Leaf_0037
    };

    return WorldDoor_RunStep(arg, &s_handlers);
}

void *WorldDoor_Leaf_0033(void *arg) {
    return WorldDoor_UpdatePosY(arg, gStaticData_1430);
}

void *WorldDoor_Leaf_0034(void *arg) {
    return WorldDoor_UpdatePosY(arg, gStaticData_1431);
}

void *WorldDoor_Leaf_0035(void *arg) {
    return WorldDoor_UpdatePosY(arg, gStaticData_1432);
}

void *WorldDoor_Leaf_0036(void *arg) {
    return WorldDoor_UpdatePosY(arg, gStaticData_1433);
}

void *WorldDoor_Leaf_0037(void *arg) {
    return WorldDoor_UpdatePosY(arg, gStaticData_1434);
}

void WorldDoor_Leaf_0038(void) {
}

void WorldDoor_Leaf_0039(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    WorldDoor_AdvanceSpeed(sub, 0.933333337f, 0.0311111119f);
    sub->offset += sub->speed;
    if (sub->offset >= 28.0f) {
        WorldDoor_FinishOffsetMove(node, sub, 28.0f, 1);
    }
}

s32 WorldDoor_Leaf_0040(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorWork *work = node->work;

    work->sub.status = 1;
    work->sub.offset = 28.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void WorldDoor_Leaf_0041(void) {
}

void WorldDoor_Leaf_0042(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    WorldDoor_AdvanceSpeed(sub, 0.933333337f, 0.0311111119f);
    sub->offset -= sub->speed;
    if (sub->offset <= 0.0f) {
        WorldDoor_FinishOffsetMove(node, sub, 0.0f, 2);
    }
}

s32 WorldDoor_Leaf_0043(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorWork *work = node->work;

    work->sub.status = 2;
    work->sub.offset = 0.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void WorldDoor_Leaf_0044(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    WorldDoor_AdvanceSpeed(sub, 0.933333337f, 0.0311111119f);
    sub->offset = (f32)(sub->offset - (sub->speed * 6.0));
    if (sub->offset <= 0.0f) {
        WorldDoor_FinishOffsetMove(node, sub, 0.0f, 2);
    }
}

s32 WorldDoor_Step_0045(void *arg) {
    static const WorldDoorStepHandlers s_handlers = {
        WorldDoor_Leaf_0046,
        WorldDoor_Leaf_0047,
        WorldDoor_Leaf_0048,
        WorldDoor_Leaf_0049,
        WorldDoor_Leaf_0050
    };

    return WorldDoor_RunStep(arg, &s_handlers);
}

void *WorldDoor_Leaf_0046(void *arg) {
    return WorldDoor_UpdatePosZ(arg, gStaticData_1435);
}

void *WorldDoor_Leaf_0047(void *arg) {
    return WorldDoor_UpdatePosZ(arg, gStaticData_1436);
}

void *WorldDoor_Leaf_0048(void *arg) {
    return WorldDoor_UpdatePosZ(arg, gStaticData_1437);
}

void *WorldDoor_Leaf_0049(void *arg) {
    return WorldDoor_UpdatePosZ(arg, gStaticData_1438);
}

void *WorldDoor_Leaf_0050(void *arg) {
    return WorldDoor_UpdatePosZ(arg, gStaticData_1439);
}

s32 WorldDoor_Leaf_0051(void *arg) {
    WorldDoorNode *node = arg;
    WorldDoorSubState *sub = &node->work->sub;

    switch (sub->desc->door_type) {
    case WORLD_DOOR_TYPE_03:
        sub->direction = 1;
        break;
    case WORLD_DOOR_TYPE_04:
        sub->direction = -1;
        break;
    default:
        break;
    }

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void WorldDoor_Leaf_0052(void) {
}
