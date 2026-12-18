/* Tower Corridor Alpha stage wave spawner, bounds helpers, and state handlers. */
#include "game_api.h"
#include "stages/stage_tower_corridor_alpha.h"
#include <string.h>

#define TOWER_CORRIDOR_SPAWN_POINT_COUNT 6
#define TOWER_CORRIDOR_ACTIVE_CAP 2
#define TOWER_CORRIDOR_SPAWN_DELAY 15
#define TOWER_CORRIDOR_TRIGGER_DIST_SQ 22500.0
#define TOWER_CORRIDOR_SLOT_IN_USE 0x8000U
#define TOWER_CORRIDOR_SLOT_ACTIVE 0x2000U
#define TOWER_CORRIDOR_WAVE_ARCHIVE_ID 0x118
#define TOWER_CORRIDOR_KIND_ENEMY 0x20E8U
#define TOWER_CORRIDOR_PARAM_DEFAULT 0x020CU

static const TowerCorridorSpawnEntry sTowerCorridorSpawnPoints[TOWER_CORRIDOR_SPAWN_POINT_COUNT] = {
    { { 96.0f, 7.0f, -374.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0xC000U },
    { { 156.0f, 7.0f, -374.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0xC000U },
    { { -256.0f, 7.0f, -165.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0x4000U },
    { { -196.0f, 7.0f, -165.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0x4000U },
    { { -96.0f, 7.0f, -165.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0x4000U },
    { { -36.0f, 7.0f, -165.0f }, TOWER_CORRIDOR_KIND_ENEMY, TOWER_CORRIDOR_PARAM_DEFAULT, 0U, 0x4000U },
};

static u32 sTowerCorridorSpawnMask = 0U;
static void *sTowerCorridorActiveActors[TOWER_CORRIDOR_ACTIVE_CAP] = { NULL, NULL };

static void StageTowerCorridor_DispatchSubState(void *node, u8 state_id) {
    switch (state_id) {
        case TOWER_CORRIDOR_SUBSTATE_POLL:
            StageTowerCorridor_Leaf_0034(node);
            break;
        case TOWER_CORRIDOR_SUBSTATE_SPAWN:
            StageTowerCorridor_Math_0035(node);
            break;
        case TOWER_CORRIDOR_SUBSTATE_IDLE: {
            s32 node_bits = 0;
            memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
            StageTowerCorridor_Leaf_0036(node_bits);
            break;
        }
        default:
            break;
    }
}

static void StageTowerCorridor_DispatchState(void *node, u8 state_id) {
    switch (state_id) {
        case TOWER_CORRIDOR_STATE_INIT:
            StageTowerCorridor_Step_0031(node);
            break;
        case TOWER_CORRIDOR_STATE_WAIT_PROXIMITY:
            StageTowerCorridor_Leaf_0032(node);
            break;
        case TOWER_CORRIDOR_STATE_UPDATE_WAVE:
            StageTowerCorridor_Step_0033(node);
            break;
        case TOWER_CORRIDOR_STATE_CALLBACK:
            StageTowerCorridor_Leaf_0037(node);
            break;
        case TOWER_CORRIDOR_STATE_SUB_POLL:
        case TOWER_CORRIDOR_STATE_SUB_SPAWN:
        case TOWER_CORRIDOR_STATE_SUB_IDLE:
            StageTowerCorridor_DispatchSubState(node, state_id - TOWER_CORRIDOR_STATE_SUB_POLL);
            break;
        default:
            break;
    }
}

void StageTowerCorridor_Leaf_0027(void *node) {
    TowerCorridorSpawnerObj *obj = node;

    obj->callback(obj);
}

s32 StageTowerCorridor_Leaf_0028(void *actor_ptr, void *bounds_ptr) {
    TowerCorridorActor *actor = actor_ptr;
    TowerCorridorBounds *bounds = bounds_ptr;

    if (actor->pos.x < bounds->min.x || bounds->max.x < actor->pos.x) {
        return 0;
    }
    if (actor->pos.y < bounds->min.y || bounds->max.y < actor->pos.y) {
        return 0;
    }
    if (actor->pos.z < bounds->min.z || bounds->max.z < actor->pos.z) {
        return 0;
    }
    return 1;
}

s32 StageTowerCorridor_Step_0029(void *node) {
    TowerCorridorDispatchNode *dispatch_node = node;

    WorldGen_Leaf_0125(node);
    return dispatch_node->handler(node);
}

void StageTowerCorridor_Leaf_0030(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    s16 depth;
    s32 stack_offset;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    stack_offset = depth * 2;
    obj->state_stack[stack_offset] += 1;
    StageTowerCorridor_DispatchState(obj, obj->state_stack[stack_offset + 1]);
    obj->state_depth -= 1;
}

void StageTowerCorridor_Step_0031(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    s32 stack_offset;

    if (CoreObj_Step_0067(obj, 0, sizeof(TowerCorridorSpawnSlot) * TOWER_CORRIDOR_ACTIVE_CAP, 0) == 0) {
        obj->callback(obj);
        return;
    }

    sTowerCorridorSpawnMask = 0U;
    obj->spawn_timer = TOWER_CORRIDOR_SPAWN_DELAY;
    obj->owner_param = obj->init_param;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    stack_offset = obj->state_depth * 2;
    obj->state_stack[stack_offset] += 1;
    StageTowerCorridor_DispatchState(obj, obj->state_stack[stack_offset + 1]);
}

void StageTowerCorridor_Leaf_0032(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    void *player_raw = gGameState.state_field_2960;
    TowerCorridorActor *player = player_raw;
    f32 min_dist_sq = 0.0f;
    s32 index;

    for (index = 0; index < TOWER_CORRIDOR_SPAWN_POINT_COUNT; index++) {
        f32 dx = sTowerCorridorSpawnPoints[index].pos.x - player->pos.x;
        f32 dz = sTowerCorridorSpawnPoints[index].pos.z - player->pos.z;
        f32 dist_sq = (dx * dx) + (dz * dz);

        if (index == 0 || dist_sq < min_dist_sq) {
            min_dist_sq = dist_sq;
        }
    }

    if ((f64)min_dist_sq < TOWER_CORRIDOR_TRIGGER_DIST_SQ) {
        for (index = 0; index < TOWER_CORRIDOR_ACTIVE_CAP; index++) {
            obj->active_actors[index] = NULL;
            sTowerCorridorActiveActors[index] = NULL;
        }

        if (gGameState.state_field_2858 & 0x10) {
            gGameState.state_field_2B38 = 2;
        } else {
            gGameState.state_field_2B38 = 6;
        }

        Archive_Step_0184(TOWER_CORRIDOR_WAVE_ARCHIVE_ID);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerCorridor_Step_0033(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    s32 stack_offset;
    s32 index;

    if (WorldGen_Step_0034(obj, &obj->slot_ref->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        stack_offset = obj->state_depth * 2;
        obj->state_stack[stack_offset] += 1;
        StageTowerCorridor_DispatchState(obj, obj->state_stack[stack_offset + 1]);
        return;
    }

    for (index = 0; index < TOWER_CORRIDOR_ACTIVE_CAP; index++) {
        void *actor = obj->active_actors[index];

        if (actor != NULL && (GfxVfx_Step_0069(actor) & 0x10)) {
            gGameState.state_field_2B38 -= 1;
            obj->active_actors[index] = NULL;
            sTowerCorridorActiveActors[index] = NULL;
            if (gGameState.state_field_2B38 == 0) {
                Archive_Step_0184(TOWER_CORRIDOR_WAVE_ARCHIVE_ID);
            }
        }
    }

    obj->state_depth += 1;
    stack_offset = obj->state_depth * 2;
    obj->state_stack[stack_offset] += 1;
    StageTowerCorridor_DispatchSubState(obj, obj->state_stack[stack_offset + 1]);
    obj->state_depth -= 1;
}

void StageTowerCorridor_Leaf_0034(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    s32 active_count;
    s32 index;

    if (gGameState.state_field_2B38 <= 0) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    obj->spawn_timer -= 1;
    if (obj->spawn_timer < 0) {
        obj->spawn_timer = TOWER_CORRIDOR_SPAWN_DELAY;
        active_count = 0;
        for (index = 0; index < TOWER_CORRIDOR_ACTIVE_CAP; index++) {
            if (obj->slots[index].flags & TOWER_CORRIDOR_SLOT_IN_USE) {
                active_count += 1;
            }
        }
        if (active_count < gGameState.state_field_2B38 && active_count < TOWER_CORRIDOR_ACTIVE_CAP) {
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void StageTowerCorridor_Math_0035(void *node) {
    TowerCorridorSpawnerObj *obj = node;
    void *ref_raw = NULL;
    TowerCorridorActor *ref_actor;
    TowerCorridorSpawnSlot *slot;
    TowerCorridorSpawnerObj *child;
    const TowerCorridorSpawnEntry *entry;
    f32 best_dist_sq = 0.0f;
    s32 best_index = 0;
    s32 index;

    memcpy(&ref_raw, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(ref_raw) ? sizeof(gWorkMem_0460) : sizeof(ref_raw));
    ref_actor = ref_raw;

    for (index = 0; index < TOWER_CORRIDOR_SPAWN_POINT_COUNT; index++) {
        f32 dx = sTowerCorridorSpawnPoints[index].pos.x - ref_actor->pos.x;
        f32 dz = sTowerCorridorSpawnPoints[index].pos.z - ref_actor->pos.z;
        u32 mask = 1U << index;

        if (index == best_index) {
            if (!(sTowerCorridorSpawnMask & mask)) {
                best_dist_sq = (dx * dx) + (dz * dz);
            } else {
                best_index += 1;
            }
        } else {
            f32 dist_sq = (dx * dx) + (dz * dz);

            if (dist_sq < best_dist_sq && !(sTowerCorridorSpawnMask & mask)) {
                best_dist_sq = dist_sq;
                best_index = index;
            }
        }
    }

    if (best_index == TOWER_CORRIDOR_SPAWN_POINT_COUNT) {
        obj->callback(obj);
        return;
    }

    slot = StageTowerCorridor_Leaf_0039(obj->slots, TOWER_CORRIDOR_ACTIVE_CAP);
    if (slot != NULL) {
        slot->flags |= TOWER_CORRIDOR_SLOT_ACTIVE;
        entry = &sTowerCorridorSpawnPoints[best_index];
        slot->pos = entry->pos;
        slot->kind_id = entry->kind_id;
        slot->spawn_param = entry->spawn_param;
        slot->rot_x = entry->rot_x;
        slot->rot_y = entry->rot_y;

        void *parent_node = NULL;

        memcpy(&parent_node, &gWorkMem_0455, sizeof(gWorkMem_0455) < sizeof(parent_node) ? sizeof(gWorkMem_0455) : sizeof(parent_node));
        child = ObjectNode_CreateChild(parent_node, (s16)slot->kind_id);
        if (child != NULL) {
            void *stack_ptr = obj->state_stack;
            s32 stack_bits = 0;

            child->callback = StageTowerCorridor_Leaf_0038;
            child->slot_ref = slot;
            child->init_param = obj->owner_param;

            for (index = 0; index < TOWER_CORRIDOR_ACTIVE_CAP; index++) {
                if (slot == &obj->slots[index]) {
                    obj->active_actors[index] = child;
                    sTowerCorridorActiveActors[index] = child;
                    break;
                }
            }

            sTowerCorridorSpawnMask |= 1U << best_index;
            memcpy(&stack_bits, &stack_ptr, sizeof(stack_bits) < sizeof(stack_ptr) ? sizeof(stack_bits) : sizeof(stack_ptr));
            CoreObj_Leaf_0043(stack_bits, &obj->state_depth);
            return;
        }

        slot->flags &= ~TOWER_CORRIDOR_SLOT_IN_USE;
    }
}

void StageTowerCorridor_Leaf_0036(s32 unused) {
    (void)unused;
}

void StageTowerCorridor_Leaf_0037(void *node) {
    TowerCorridorSpawnerObj *obj = node;

    obj->callback(obj);
}

void StageTowerCorridor_Leaf_0038(void *node) {
    TowerCorridorSpawnerObj *obj = node;

    obj->slot_ref->flags = 0;
    CoreObj_Step_0075(obj);
}

void *StageTowerCorridor_Leaf_0039(void *slots_ptr, s32 count) {
    TowerCorridorSpawnSlot *slots = slots_ptr;
    s32 index;

    for (index = 0; index < count; index++) {
        if (!(slots[index].flags & TOWER_CORRIDOR_SLOT_IN_USE)) {
            slots[index].flags |= TOWER_CORRIDOR_SLOT_IN_USE;
            return &slots[index];
        }
    }
    return NULL;
}
