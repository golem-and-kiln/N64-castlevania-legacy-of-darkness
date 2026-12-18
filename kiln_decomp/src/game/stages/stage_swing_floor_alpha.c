/* Swinging floor, gear obstacle, and environment sound manager callbacks. */

#include "game_api.h"
#include "stages/stage_swing_floor_alpha.h"

#define SWING_FLOOR_DLIST_MAIN_A   0x06030010U
#define SWING_FLOOR_DLIST_MAIN_B   0x06030060U
#define SWING_FLOOR_DLIST_GEAR     0x0602F938U
#define SWING_FLOOR_DLIST_FLOOR    0x0602EE40U

#define SWING_FLOOR_FIG_FLAG_A     0x0800U
#define SWING_FLOOR_FIG_FLAG_B     0x0100U
#define SWING_FLOOR_ENV_FLAG_MASK  0x10000000U

enum {
    SWING_FLOOR_STEP_0 = 0,
    SWING_FLOOR_STEP_1 = 1,
    SWING_FLOOR_STEP_2 = 2,
    SWING_FLOOR_STEP_3 = 3
};

enum {
    SWING_FLOOR_ENV_STEP_0 = 0,
    SWING_FLOOR_ENV_STEP_1 = 1,
    SWING_FLOOR_ENV_STEP_2 = 2
};

enum {
    SWING_FLOOR_SFX_MODE_0 = 0,
    SWING_FLOOR_SFX_MODE_1 = 1,
    SWING_FLOOR_SFX_MODE_2 = 2
};

static const StageSwingFloorConfig sSwingFloorConfigs[] = {
    { SWING_FLOOR_DLIST_GEAR, 2, 0 },
    { SWING_FLOOR_DLIST_FLOOR, 60, 0 },
};

static void *StageSwingFloor_SegToPtr(u32 seg_addr) {
    void *ptr = NULL;
    memcpy(&ptr, &seg_addr, sizeof(seg_addr) < sizeof(ptr) ? sizeof(seg_addr) : sizeof(ptr));
    return ptr;
}

static void StageSwingFloor_DestroyObject(void *node) {
    s32 node_bits = 0;
    memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
    WorldDoor_Leaf_0004(node_bits);
}

void StageSwingFloor_Math_0027(void *node) {
    StageSwingFloorObj *obj = node;
    StageSwingFloorOwnerData *owner = obj->owner_data;
    StageSwingFloorFigure *fig;
    u32 color_primary = 0;
    u32 color_secondary = 0;
    s32 work_mem = 0;

    obj->config = &sSwingFloorConfigs[owner->variant];
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        return;
    }

    memcpy(&work_mem, &gWorkMem_0473, sizeof(work_mem));
    fig->work_mem = work_mem;
    fig->flags |= SWING_FLOOR_FIG_FLAG_A;
    fig->flags |= SWING_FLOOR_FIG_FLAG_B;
    fig->dlist_addr = obj->config->dlist_addr;
    fig->draw_obj = WorldGen_Step_0104(StageSwingFloor_SegToPtr(fig->dlist_addr), fig->work_mem, 8);

    memcpy(&color_primary, &gGameState.state_field_2B0C, sizeof(color_primary));
    memcpy(&color_secondary, &gGameState.state_field_007C, sizeof(color_secondary));
    fig->primary_color = color_primary;
    fig->secondary_color = color_secondary;
    WorldGen_Leaf_0036(obj, fig);

    if (owner->variant == 1) {
        fig = CoreObj_Math_0131(1, fig);
        if (fig == NULL) {
            if (obj->fig != NULL) {
                CoreObj_Step_0117(obj->fig, 0);
                obj->fig = NULL;
            }
            return;
        }
        fig->draw_obj = WorldGen_Step_0104(StageSwingFloor_SegToPtr(SWING_FLOOR_DLIST_MAIN_A), work_mem, 1);
        WorldGen_Leaf_0035(obj, fig);
        WorldGen_Step_0123(obj);
    }

    obj->prev_callback = obj->callback;
    obj->callback = StageSwingFloor_Step_0032;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x258) != 0) {
        obj->is_activated = 1;
        if (owner->variant == 1) {
            fig->draw_obj = WorldGen_Step_0104(StageSwingFloor_SegToPtr(SWING_FLOOR_DLIST_MAIN_B), work_mem, 1);
            fig->sub_height = 316.0f;
        }
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *StageSwingFloor_Step_0028(void *node) {
    StageSwingFloorObj *obj = node;
    StageSwingFloorFigure *fig = obj->fig;
    u32 color_primary = 0;
    u32 color_secondary = 0;
    s16 depth;
    u8 substate;

    if (WorldGen_Step_0034(obj, obj->owner_data->active_state) != 0) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&color_primary, &gGameState.state_field_2B0C, sizeof(color_primary));
    memcpy(&color_secondary, &gGameState.state_field_007C, sizeof(color_secondary));
    fig->primary_color = color_primary;
    fig->secondary_color = color_secondary;

    if (obj->is_activated == 0) {
        if (obj->phase_timer == -1) {
            obj->phase_timer = 0;
            CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        }
        depth = obj->state_depth + 1;
        obj->state_depth = depth;
        substate = obj->state_stack[depth * 2 + 1];
        obj->state_stack[depth * 2] += 1;
        switch (substate) {
            case SWING_FLOOR_STEP_0:
                StageSwingFloor_Leaf_0029(obj);
                break;
            case SWING_FLOOR_STEP_1:
                StageSwingFloor_Leaf_0030(obj);
                break;
            case SWING_FLOOR_STEP_2:
                StageSwingFloor_Leaf_0031(obj);
                break;
            case SWING_FLOOR_STEP_3:
                StageSwingFloor_DestroyObject(obj);
                break;
        }
        obj->state_depth -= 1;
        return NULL;
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    substate = obj->state_stack[depth * 2 + 1];
    obj->state_stack[depth * 2] += 1;
    switch (substate) {
        case SWING_FLOOR_STEP_0:
            StageSwingFloor_Leaf_0031(obj);
            break;
        case SWING_FLOOR_STEP_1:
            StageSwingFloor_DestroyObject(obj);
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageSwingFloor_Leaf_0029(void *node) {
    StageSwingFloorObj *obj = node;

    if (obj->phase_timer == 6) {
        obj->phase_timer = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageSwingFloor_Leaf_0030(void *node) {
    StageSwingFloorObj *obj = node;
    StageSwingFloorFigure *fig = obj->fig;
    s16 angle = fig->swing_angle;
    s16 step = obj->config->swing_step;

    if (angle >= -step) {
        fig->swing_angle = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }
    fig->swing_angle = angle + step;
}

void StageSwingFloor_Leaf_0031(void *node) {
    StageSwingFloorObj *obj = node;

    obj->fig->swing_angle = 0;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageSwingFloor_Step_0032(void *node) {
    StageSwingFloorObj *obj = node;

    if (obj->owner_data->variant == 1) {
        WorldGen_Leaf_0125(obj);
    }
    obj->prev_callback(obj);
}

void *StageSwingFloor_Leaf_0033(void *node) {
    StageSwingFloorEnvObj *obj = node;
    s16 depth = obj->state_depth + 1;
    u8 substate;

    obj->state_depth = depth;
    substate = obj->state_stack[depth * 2 + 1];
    obj->state_stack[depth * 2] += 1;

    switch (substate) {
        case SWING_FLOOR_ENV_STEP_0:
            StageSwingFloor_Step_0034(obj);
            break;
        case SWING_FLOOR_ENV_STEP_1:
            StageSwingFloor_Step_0035(obj);
            break;
        case SWING_FLOOR_ENV_STEP_2:
            StageSwingFloor_Step_0036(obj);
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageSwingFloor_Step_0034(void *node) {
    StageSwingFloorEnvObj *obj = node;
    void *raw_tables = gStaticData_1420;
    const StageSwingFloorAreaEntry *const *stage_tables = raw_tables;
    const StageSwingFloorAreaEntry *entries = stage_tables[gGameState.stage_overlay_index];
    u16 sound_id = entries[gGameState.state_field_28D2].sound_id;

    StageSwingFloor_Step_0037(obj, sound_id);
    obj->sound_id = sound_id;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageSwingFloor_Step_0035(void *node) {
    StageSwingFloorEnvObj *obj = node;
    u32 env_flags = 0;

    memcpy(&env_flags, gWorkMem_0447, sizeof(env_flags));
    if ((env_flags & SWING_FLOOR_ENV_FLAG_MASK) != 0) {
        obj->sound_id = WorldGen_Step_0024();
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageSwingFloor_Step_0036(void *node) {
    StageSwingFloorEnvObj *obj = node;
    u16 sound_id = WorldGen_Step_0024();

    if (obj->sound_id != sound_id) {
        StageSwingFloor_Step_0037(obj, sound_id);
        obj->sound_id = sound_id;
    }
    if ((sound_id == 2) && (Archive_Step_0136(0x1BF) == 0)) {
        Archive_Step_0184(0x1BF);
    }
}

void StageSwingFloor_Step_0037(void *node, u16 sound_id) {
    StageSwingFloorEnvObj *obj = node;

    switch (sound_id) {
        case SWING_FLOOR_SFX_MODE_0:
        case SWING_FLOOR_SFX_MODE_1:
            if (obj->sound_id == SWING_FLOOR_SFX_MODE_2) {
                Archive_Step_0184(0x416);
                return;
            }
            if (Archive_Step_0136(0x188) == 0) {
                Archive_Step_0184(0x188);
            }
            Archive_Step_0184(0x3EC);
            return;
        case SWING_FLOOR_SFX_MODE_2:
            Archive_Step_0184(0x415);
            return;
        default:
            if (Archive_Step_0136(0x188) == 0) {
                Archive_Step_0184(0x188);
            }
            Archive_Step_0184(0x3ED);
            return;
    }
}
