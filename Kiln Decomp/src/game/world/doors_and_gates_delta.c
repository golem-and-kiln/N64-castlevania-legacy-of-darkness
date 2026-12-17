/* World door and gate state handlers, flag triggers, and swing/slide motion. */

#include "game_api.h"
#include "world/doors_and_gates_delta.h"

#include <string.h>

static void WorldDoor_StepSwing(DoorActor *actor, const void *table_raw) {
    const DoorStateFunc *table = table_raw;
    DoorSpawnParams *params = actor->spawn_params;
    DoorFigure *fig = actor->figure;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_stack[depth].step++;
    table[actor->state_stack[depth].kind](actor);
    actor->state_depth--;
    fig->rot_y = (s16)(params->base_angle + ((s32)actor->dir * (s32)actor->angle_delta));
}

static void WorldDoor_StepSlide(DoorActor *actor, const void *table_raw) {
    const DoorStateFunc *table = table_raw;
    DoorSpawnParams *params = actor->spawn_params;
    DoorFigure *fig = actor->figure;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_stack[depth].step++;
    table[actor->state_stack[depth].kind](actor);
    actor->state_depth--;
    fig->pos_y = params->pos.y + actor->slide_offset;
}

static void WorldDoor_UpdateSpeed(DoorActor *actor) {
    const DoorEntry *entry = actor->entry;

    if (entry->max_speed <= actor->speed) {
        actor->speed = entry->max_speed;
    } else {
        actor->speed += entry->accel;
    }
}

u8 WorldDoor_Leaf_0105(void *obj) {
    DoorTriggerObj *trigger = obj;
    DoorTriggerState *state;

    if (trigger == NULL) {
        return 0;
    }
    state = trigger->state;
    state->timer = 0;
    state->status = 9;
    return state->config->result_code;
}

u8 WorldDoor_Step_0106(void *obj) {
    DoorTriggerObj *trigger = obj;
    DoorTriggerState *state;
    DoorTriggerConfig *cfg;
    s32 triggered;
    s32 is_set;
    u16 flag_bit;

    if (trigger == NULL) {
        return 0;
    }
    state = trigger->state;
    triggered = 0;
    cfg = state->config;
    if (cfg->flags & 0x4000) {
        flag_bit = cfg->flag_bit;
        is_set = 0;
        if (flag_bit != 0) {
            is_set = CoreObj_Leaf_0106(&gWorkMem_0431, flag_bit);
        }
        if (is_set == 0) {
            Bitset_SetBit(&gWorkMem_0431, state->config->flag_bit);
            triggered = 1;
        }
    }
    cfg = state->config;
    if (cfg->flags & 0x8000) {
        flag_bit = cfg->flag_bit;
        is_set = 0;
        if (flag_bit != 0) {
            is_set = CoreObj_Leaf_0106(&gWorkMem_0431, flag_bit);
            cfg = state->config;
        }
        if (is_set != 0) {
            triggered = 1;
            Bitset_ClearBit(&gWorkMem_0431, cfg->flag_bit);
            cfg = state->config;
        }
    }
    if ((cfg->flags & 0x0100) && (state->pending_ui == 1)) {
        triggered = 1;
        UiMenu_Leaf_0058(cfg->ui_arg, 1);
        state->pending_ui = 0;
    }
    if (triggered == 1) {
        state->status = 0xD;
        state->value = state->config->triggered_value;
    } else {
        state->status = 0xA;
    }
    if (state->status == 0xA) {
        void *slot_raw = gWorkMem_0312;
        DoorTriggerObj **slot = slot_raw;

        *slot = trigger;
    }
    state->timer = 0;
    return state->config->result_code;
}

u8 WorldDoor_Leaf_0107(void *obj) {
    DoorTriggerObj *trigger = obj;
    DoorTriggerState *state;

    if (trigger == NULL) {
        return 0;
    }
    state = trigger->state;
    state->status = 0xB;
    state->timer = 0;
    return state->config->result_code;
}

u8 WorldDoor_Leaf_0108(void *obj) {
    DoorTriggerObj *trigger = obj;
    DoorTriggerState *state;

    if (trigger == NULL) {
        return 0;
    }
    state = trigger->state;
    if (state->value == 0x80) {
        if (state->alt_mode == 1) {
            state->alt_mode = 0;
            state->value = state->config->alt_value;
        } else {
            state->value = state->config->default_value;
        }
    }
    if (state->value != 0x80) {
        state->status = 0xC;
        state->timer = 0;
        return state->config->result_code;
    }
    return 0;
}

void *WorldDoor_Leaf_0109(void *obj) {
    DoorActor *actor = obj;
    const void *table_raw = &gStaticData_1453;
    const DoorStateFunc *table = table_raw;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_stack[depth].step++;
    table[actor->state_stack[depth].kind](actor);
    actor->state_depth--;
    return NULL;
}

void *WorldDoor_Leaf_0110(void *obj) {
    DoorActor *actor = obj;
    DoorSpawnParams *params = actor->spawn_params;
    const void *table_raw = NULL;
    const DoorEntry *entries;
    const void *fn_table_raw = &gStaticData_1453;
    const DoorStateFunc *fn_table = fn_table_raw;
    u16 stage_id = 0;

    memcpy(&stage_id, &gWorkMem_0445, sizeof(stage_id));
    switch (stage_id) {
    case DOOR_STAGE_00:
        table_raw = &gStageOvlData_065;
        break;
    case DOOR_STAGE_02:
        table_raw = &gStageOvlData_050;
        break;
    case DOOR_STAGE_03:
        table_raw = &gStageOvlData_036;
        break;
    case DOOR_STAGE_08:
        table_raw = &gStageOvlData_032;
        break;
    case DOOR_STAGE_09:
        table_raw = &gStageOvlData_048;
        break;
    case DOOR_STAGE_18:
        table_raw = &gStageOvlData_046;
        break;
    case DOOR_STAGE_20:
        table_raw = &gStageOvlData_054;
        break;
    case DOOR_STAGE_21:
        table_raw = &gStageOvlData_023;
        break;
    case DOOR_STAGE_23:
        table_raw = &gStageOvlData_025;
        break;
    case DOOR_STAGE_25:
        table_raw = &gStageOvlData_001;
        break;
    case DOOR_STAGE_26:
        table_raw = &gStageOvlData_039;
        break;
    case DOOR_STAGE_27:
        table_raw = &gStageOvlData_007;
        break;
    case DOOR_STAGE_34:
        table_raw = &gStageOvlData_068;
        break;
    case DOOR_STAGE_35:
        table_raw = &gStageOvlData_011;
        break;
    case DOOR_STAGE_41:
        table_raw = &gStageOvlData_043;
        break;
    default:
        break;
    }

    entries = table_raw;
    actor->entry = &entries[params->entry_index];
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    actor->state_stack[actor->state_depth].step++;
    fn_table[actor->state_stack[actor->state_depth].kind](actor);
    return NULL;
}

void *WorldDoor_Math_0111(void *obj) {
    DoorActor *actor = obj;
    s32 ready = 0;

    switch (actor->entry->door_type) {
    case DOOR_TYPE_1:
    case DOOR_TYPE_2:
    case DOOR_TYPE_3:
    case DOOR_TYPE_4:
    case DOOR_TYPE_5:
    case DOOR_TYPE_6:
    case DOOR_TYPE_7:
    case DOOR_TYPE_9:
        ready = WorldDoor_Step_0113(actor);
        break;
    case DOOR_TYPE_8:
        ready = StageCastleGate_Math_0036(actor);
        break;
    default:
        break;
    }
    if (ready != 0) {
        const void *table_raw = &gStaticData_1453;
        const DoorStateFunc *table = table_raw;

        actor->sub_state = 1;
        actor->door_status = 2;
        actor->dir = 0;
        actor->angle_delta = 0;
        actor->slide_offset = 0.0f;
        WorldDoor_Step_0115(actor);
        WorldGen_Leaf_0039(actor);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        actor->state_stack[actor->state_depth].step++;
        table[actor->state_stack[actor->state_depth].kind](actor);
    }
    return NULL;
}

void WorldDoor_Step_0112(void *obj) {
    DoorActor *actor = obj;
    const void *gs_raw = &gGameState;
    const DoorGameStateView *gs = gs_raw;
    DoorSpawnParams *params = actor->spawn_params;
    DoorFigure *fig = actor->figure;

    if (gGameState.stage_overlay_index != 0x1A) {
        if (WorldGen_Step_0034(actor, &params->pos) != 0) {
            actor->callback(actor);
            return;
        }
    }
    fig->ambient_color = gs->ambient_color;
    fig->fog_color = gs->fog_color;
    WorldDoor_Step_0116(actor);
    WorldDoor_Leaf_0117(actor);
    switch (actor->entry->door_type) {
    case DOOR_TYPE_1:
    case DOOR_TYPE_2:
        WorldDoor_Step_0118(actor);
        break;
    case DOOR_TYPE_3:
        WorldDoor_Step_0128(actor);
        break;
    case DOOR_TYPE_4:
    case DOOR_TYPE_5:
        WorldDoor_Step_0137(actor);
        break;
    case DOOR_TYPE_6:
        WorldDoor_Step_0147(actor);
        break;
    case DOOR_TYPE_7:
        StageCastleGate_Step_0025(actor);
        break;
    case DOOR_TYPE_8:
        StageCastleGate_Step_0037(actor);
        break;
    case DOOR_TYPE_9:
        WorldDoor_Step_0152(actor);
        break;
    default:
        break;
    }
}

s32 WorldDoor_Step_0113(void *obj) {
    DoorActor *actor = obj;
    const void *gs_raw = &gGameState;
    const DoorGameStateView *gs = gs_raw;
    void *parent_fig = gWorkMem_0319[0];
    DoorFigure *fig;
    s32 bank_id = 0;

    fig = CoreObj_Math_0131(1, parent_fig);
    actor->figure = fig;
    if (fig == NULL) {
        return 0;
    }
    memcpy(&bank_id, &gWorkMem_0473, sizeof(bank_id));
    fig->bank_id = bank_id;
    fig->flags |= 0x800;
    fig->flags |= 0x100;
    fig->model_id = actor->entry->model_id;
    fig->draw_data = WorldGen_Step_0104(actor->entry->model_id, bank_id, 1);
    fig->ambient_color = gs->ambient_color;
    fig->fog_color = gs->fog_color;
    WorldGen_Leaf_0036(actor, fig);
    actor->flags |= 0x1000;
    actor->coll_data = WorldGen_Step_0103(fig->model_id, fig->bank_id);
    WorldGen_Step_0123(actor);
    actor->saved_callback = actor->callback;
    actor->callback = WorldDoor_Step_0114;
    return 1;
}

void WorldDoor_Step_0114(void *obj) {
    DoorActor *actor = obj;

    WorldGen_Leaf_0125(actor);
    if (Archive_Step_0220(actor->archive_handle) != 0) {
        Archive_Step_0211(actor->archive_handle);
        actor->archive_handle = 0;
    }
    actor->saved_callback(actor);
}

void WorldDoor_Step_0115(void *obj) {
    DoorActor *actor = obj;
    const DoorEntry *entry = actor->entry;
    u8 flag_active = 0;
    s32 is_set;

    if ((entry->initial_state != 0) && (entry->initial_state != 1)) {
        return;
    }
    if (entry->flag_bit != 0) {
        is_set = CoreObj_Leaf_0106(&gWorkMem_0431, entry->flag_bit);
        if (is_set != 0) {
            flag_active = 1;
        }
    }
    switch (actor->entry->trigger_mode) {
    case DOOR_TRIGGER_MODE_0:
    case DOOR_TRIGGER_MODE_2:
        if (flag_active != 0) {
            WorldDoor_Leaf_0173(actor);
        }
        break;
    case DOOR_TRIGGER_MODE_1:
        if (flag_active == 0) {
            WorldDoor_Leaf_0173(actor);
        }
        break;
    default:
        break;
    }
    if (entry->initial_state == 1) {
        actor->last_flag_state = flag_active;
    }
}

void WorldDoor_Step_0116(void *obj) {
    DoorActor *actor = obj;
    const DoorEntry *entry = actor->entry;
    u8 flag_active = 0;
    s32 is_set;

    if (entry->initial_state != 1) {
        return;
    }
    if (entry->flag_bit != 0) {
        is_set = CoreObj_Leaf_0106(&gWorkMem_0431, entry->flag_bit);
        if (is_set != 0) {
            flag_active = 1;
        }
    }
    switch (actor->entry->trigger_mode) {
    case DOOR_TRIGGER_MODE_0:
    case DOOR_TRIGGER_MODE_2:
        if (flag_active != actor->last_flag_state) {
            if (flag_active != 0) {
                WorldDoor_Leaf_0171(actor);
            } else {
                WorldDoor_Leaf_0172(actor);
            }
        }
        break;
    case DOOR_TRIGGER_MODE_1:
        if (flag_active != actor->last_flag_state) {
            if (flag_active != 0) {
                WorldDoor_Leaf_0172(actor);
            } else {
                WorldDoor_Leaf_0171(actor);
            }
        }
        break;
    default:
        break;
    }
    actor->last_flag_state = flag_active;
}

void WorldDoor_Leaf_0117(void *obj) {
    DoorActor *actor = obj;

    switch (actor->pending_action) {
    case DOOR_CMD_1:
        actor->active_mode = DOOR_MODE_2;
        actor->pending_action = 0;
        break;
    case DOOR_CMD_2:
        actor->active_mode = DOOR_MODE_1;
        actor->pending_action = 0;
        break;
    case DOOR_CMD_3:
        actor->active_mode = DOOR_MODE_3;
        actor->pending_action = 0;
        break;
    case DOOR_CMD_4:
        actor->active_mode = DOOR_MODE_4;
        actor->pending_action = 0;
        break;
    default:
        break;
    }
}

void WorldDoor_Step_0118(void *obj) {
    DoorActor *actor = obj;

    if ((actor->active_mode != DOOR_MODE_0) && (actor->active_mode != actor->prev_mode)) {
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 0);
    }
    switch (actor->active_mode) {
    case DOOR_MODE_1:
        WorldDoor_Leaf_0119(actor);
        break;
    case DOOR_MODE_2:
        WorldDoor_Leaf_0120(actor);
        break;
    case DOOR_MODE_3:
        WorldDoor_Leaf_0121(actor);
        break;
    case DOOR_MODE_4:
        WorldDoor_Leaf_0122(actor);
        break;
    default:
        break;
    }
    actor->prev_mode = actor->active_mode;
}

void *WorldDoor_Leaf_0119(void *obj) {
    WorldDoor_StepSwing(obj, &gStaticData_1454);
    return NULL;
}

void *WorldDoor_Leaf_0120(void *obj) {
    WorldDoor_StepSwing(obj, &gStaticData_1455);
    return NULL;
}

void *WorldDoor_Leaf_0121(void *obj) {
    WorldDoor_StepSwing(obj, &gStaticData_1456);
    return NULL;
}

void *WorldDoor_Leaf_0122(void *obj) {
    WorldDoor_StepSwing(obj, &gStaticData_1457);
    return NULL;
}

s32 WorldDoor_Leaf_0123(void *obj) {
    DoorActor *actor = obj;

    switch (actor->entry->door_type) {
    case DOOR_TYPE_1:
        actor->dir = 1;
        break;
    case DOOR_TYPE_2:
        actor->dir = -1;
        break;
    default:
        break;
    }
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    return 0;
}

void WorldDoor_Leaf_0124(void *obj) {
    DoorActor *actor = obj;

    WorldDoor_UpdateSpeed(actor);
    actor->angle_delta = (s16)(actor->angle_delta + (s32)actor->speed);
    if (actor->angle_delta >= 0x4000) {
        actor->angle_delta = 0x4000;
        actor->door_status = 1;
        actor->speed = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void WorldDoor_Leaf_0125(void *obj) {
    DoorActor *actor = obj;

    WorldDoor_UpdateSpeed(actor);
    actor->angle_delta = (s16)(actor->angle_delta - (s32)actor->speed);
    if (actor->angle_delta <= 0) {
        actor->angle_delta = 0;
        actor->door_status = 2;
        actor->speed = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void WorldDoor_Leaf_0126(void *obj) {
    DoorActor *actor = obj;

    actor->angle_delta = 0x4000;
    actor->door_status = 1;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void WorldDoor_Leaf_0127(void *obj) {
    DoorActor *actor = obj;

    actor->angle_delta = 0;
    actor->door_status = 2;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void WorldDoor_Step_0128(void *obj) {
    DoorActor *actor = obj;

    if ((actor->active_mode != DOOR_MODE_0) && (actor->active_mode != actor->prev_mode)) {
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 0);
    }
    switch (actor->active_mode) {
    case DOOR_MODE_1:
        WorldDoor_Leaf_0129(actor);
        break;
    case DOOR_MODE_2:
        WorldDoor_Leaf_0130(actor);
        break;
    case DOOR_MODE_3:
        WorldDoor_Leaf_0131(actor);
        break;
    case DOOR_MODE_4:
        WorldDoor_Leaf_0132(actor);
        break;
    default:
        break;
    }
    actor->prev_mode = actor->active_mode;
}

void *WorldDoor_Leaf_0129(void *obj) {
    WorldDoor_StepSlide(obj, &gStaticData_1458);
    return NULL;
}

void *WorldDoor_Leaf_0130(void *obj) {
    WorldDoor_StepSlide(obj, &gStaticData_1459);
    return NULL;
}
