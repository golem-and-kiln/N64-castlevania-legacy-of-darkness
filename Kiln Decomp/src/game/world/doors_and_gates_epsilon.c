/* Sliding door and gate state-machine handlers, motion steppers, and transform updaters. */
#include "game_api.h"
#include "world/doors_and_gates_epsilon.h"

#define DOOR_FLAG_ACTIVE      0x1000U
#define DOOR_STATE_OPEN       1U
#define DOOR_STATE_CLOSED     2U
#define DOOR_MODE_POS_DIR     4U
#define DOOR_MODE_NEG_DIR     5U

typedef enum WorldDoorPhase {
    DOOR_PHASE_NONE = 0,
    DOOR_PHASE_1 = 1,
    DOOR_PHASE_2 = 2,
    DOOR_PHASE_3 = 3,
    DOOR_PHASE_4 = 4
} WorldDoorPhase;

typedef void (*WorldDoorDispatchFn)(void *node);

/* Push one state-stack level, invoke the indexed handler in table_raw, then pop. */
static void WorldDoor_DispatchState(WorldDoorObject *obj, void *table_raw) {
    const WorldDoorDispatchFn *table = table_raw;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 fn_index;

    obj->state_depth = depth;
    obj->state_slots[depth].counter++;
    fn_index = obj->state_slots[depth].fn_index;
    table[fn_index](obj);
    obj->state_depth--;
}

/* Advance door opening motion toward target_offset and pop state when complete. */
static void WorldDoor_StepOpenMotion(WorldDoorObject *obj) {
    WorldDoorConfig *config = obj->motion.config;

    if (config->max_speed <= obj->motion.speed) {
        obj->motion.speed = config->max_speed;
    } else {
        obj->motion.speed += config->accel;
    }

    obj->motion.offset += obj->motion.speed;
    if (config->target_offset <= obj->motion.offset) {
        obj->motion.offset = config->target_offset;
        obj->motion.door_state = DOOR_STATE_OPEN;
        obj->motion.speed = 0.0f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

/* Advance door closing motion toward zero and pop state when complete. */
static void WorldDoor_StepCloseMotion(WorldDoorObject *obj) {
    WorldDoorConfig *config = obj->motion.config;

    if (config->max_speed <= obj->motion.speed) {
        obj->motion.speed = config->max_speed;
    } else {
        obj->motion.speed += config->accel;
    }

    obj->motion.offset -= obj->motion.speed;
    if (obj->motion.offset <= 0.0f) {
        obj->motion.door_state = DOOR_STATE_CLOSED;
        obj->motion.offset = 0.0f;
        obj->motion.speed = 0.0f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

/* Snap door immediately to the open position and pop state. */
static void WorldDoor_SnapOpen(WorldDoorObject *obj) {
    obj->motion.door_state = DOOR_STATE_OPEN;
    obj->motion.offset = obj->motion.config->target_offset;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

/* Snap door immediately to the closed position and pop state. */
static void WorldDoor_SnapClosed(WorldDoorObject *obj) {
    obj->motion.door_state = DOOR_STATE_CLOSED;
    obj->motion.offset = 0.0f;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

/* Dispatch a positive-X sliding door substate and update transform->pos_x. */
static void WorldDoor_UpdatePosXDoor(WorldDoorObject *obj, void *table_raw) {
    WorldDoorAnchor *anchor = obj->anchor;
    WorldDoorTransform *transform = obj->transform;

    WorldDoor_DispatchState(obj, table_raw);
    transform->pos_x = anchor->base_x + obj->motion.offset;
}

/* Dispatch a negative-X sliding door substate and update transform->pos_x. */
static void WorldDoor_UpdateNegXDoor(WorldDoorObject *obj, void *table_raw) {
    WorldDoorAnchor *anchor = obj->anchor;
    WorldDoorTransform *transform = obj->transform;

    WorldDoor_DispatchState(obj, table_raw);
    transform->pos_x = anchor->base_x - obj->motion.offset;
}

/* Dispatch a directional Y sliding gate substate and update transform->pos_y. */
static void WorldDoor_UpdateYGate(WorldDoorObject *obj, void *table_raw) {
    WorldDoorAnchor *anchor = obj->anchor;
    WorldDoorTransform *transform = obj->transform;

    WorldDoor_DispatchState(obj, table_raw);
    transform->pos_y = anchor->base_y + ((f32)obj->motion.direction * obj->motion.offset);
}

void * WorldDoor_Leaf_0131(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdatePosXDoor(obj, gStaticData_1460);
    return NULL;
}

void * WorldDoor_Leaf_0132(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdatePosXDoor(obj, gStaticData_1461);
    return NULL;
}

void WorldDoor_Leaf_0133(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_StepOpenMotion(obj);
}

void WorldDoor_Leaf_0134(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_StepCloseMotion(obj);
}

void WorldDoor_Leaf_0135(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_SnapOpen(obj);
}

void WorldDoor_Leaf_0136(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_SnapClosed(obj);
}

void WorldDoor_Step_0137(void *node) {
    WorldDoorObject *obj = node;

    if ((obj->motion.phase != 0) && (obj->motion.phase != obj->motion.prev_phase)) {
        CoreObj_Leaf_0047(obj->state_slots, &obj->state_depth, 0);
    }

    switch (obj->motion.phase) {
        case DOOR_PHASE_1:
            WorldDoor_Leaf_0138(obj);
            break;
        case DOOR_PHASE_2:
            WorldDoor_Leaf_0139(obj);
            break;
        case DOOR_PHASE_3:
            WorldDoor_Leaf_0140(obj);
            break;
        case DOOR_PHASE_4:
            WorldDoor_Leaf_0141(obj);
            break;
    }

    obj->motion.prev_phase = obj->motion.phase;
}

void * WorldDoor_Leaf_0138(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateYGate(obj, gStaticData_1462);
    return NULL;
}

void * WorldDoor_Leaf_0139(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateYGate(obj, gStaticData_1463);
    return NULL;
}

void * WorldDoor_Leaf_0140(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateYGate(obj, gStaticData_1464);
    return NULL;
}

void * WorldDoor_Leaf_0141(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateYGate(obj, gStaticData_1465);
    return NULL;
}

s32 WorldDoor_Leaf_0142(void *node) {
    WorldDoorObject *obj = node;

    switch (obj->motion.config->mode) {
        case DOOR_MODE_POS_DIR:
            obj->motion.direction = 1;
            break;
        case DOOR_MODE_NEG_DIR:
            obj->motion.direction = -1;
            break;
    }

    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return 0;
}

void WorldDoor_Leaf_0143(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_StepOpenMotion(obj);
}

void WorldDoor_Leaf_0144(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_StepCloseMotion(obj);
}

void WorldDoor_Leaf_0145(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_SnapOpen(obj);
}

void WorldDoor_Leaf_0146(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_SnapClosed(obj);
}

void WorldDoor_Step_0147(void *node) {
    WorldDoorObject *obj = node;

    if ((obj->motion.phase != 0) && (obj->motion.phase != obj->motion.prev_phase)) {
        CoreObj_Leaf_0047(obj->state_slots, &obj->state_depth, 0);
    }

    switch (obj->motion.phase) {
        case DOOR_PHASE_1:
        case DOOR_PHASE_3:
            WorldDoor_Leaf_0148(obj);
            break;
        case DOOR_PHASE_2:
        case DOOR_PHASE_4:
            WorldDoor_Leaf_0149(obj);
            break;
    }

    obj->motion.prev_phase = obj->motion.phase;
}

void * WorldDoor_Leaf_0148(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_DispatchState(obj, gStaticData_1466);
    return NULL;
}

void * WorldDoor_Leaf_0149(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_DispatchState(obj, gStaticData_1467);
    return NULL;
}

s32 WorldDoor_Leaf_0150(void *node) {
    WorldDoorObject *obj = node;
    WorldDoorTransform *transform = obj->transform;

    transform->gate_handle = NULL;
    transform->flags |= CVL_FLAG_HIGH_BIT16;
    obj->world_handle = NULL;
    obj->motion.door_state = DOOR_STATE_OPEN;
    obj->flags &= (u16)~DOOR_FLAG_ACTIVE;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return 0;
}

void * WorldDoor_Step_0151(void *node) {
    WorldDoorObject *obj = node;
    WorldDoorTransform *transform = obj->transform;

    transform->flags &= (u16)~CVL_FLAG_HIGH_BIT16;
    transform->gate_handle = WorldGen_Step_0104(transform->scene_ctx, transform->entry_id, 1);
    obj->flags |= DOOR_FLAG_ACTIVE;
    obj->world_handle = WorldGen_Step_0103(transform->scene_ctx, transform->entry_id);
    obj->motion.door_state = DOOR_STATE_CLOSED;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return NULL;
}

void WorldDoor_Step_0152(void *node) {
    WorldDoorObject *obj = node;

    if ((obj->motion.phase != 0) && (obj->motion.phase != obj->motion.prev_phase)) {
        CoreObj_Leaf_0047(obj->state_slots, &obj->state_depth, 0);
    }

    switch (obj->motion.phase) {
        case DOOR_PHASE_1:
            WorldDoor_Leaf_0153(obj);
            break;
        case DOOR_PHASE_2:
            WorldDoor_Leaf_0154(obj);
            break;
        case DOOR_PHASE_3:
            WorldDoor_Leaf_0155(obj);
            break;
        case DOOR_PHASE_4:
            WorldDoor_Leaf_0156(obj);
            break;
    }

    obj->motion.prev_phase = obj->motion.phase;
}

void * WorldDoor_Leaf_0153(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateNegXDoor(obj, gStaticData_1468);
    return NULL;
}

void * WorldDoor_Leaf_0154(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateNegXDoor(obj, gStaticData_1469);
    return NULL;
}

void * WorldDoor_Leaf_0155(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateNegXDoor(obj, gStaticData_1470);
    return NULL;
}

void * WorldDoor_Leaf_0156(void *node) {
    WorldDoorObject *obj = node;

    WorldDoor_UpdateNegXDoor(obj, gStaticData_1471);
    return NULL;
}
