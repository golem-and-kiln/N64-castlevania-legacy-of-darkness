/* Castle Gate stage object logic, vertical door motion, smoke particles, and bounds setup. */

#include "game_api.h"
#include "stages/stage_castle_gate_alpha.h"
#include <string.h>

static const StageGateColPreset sGateColPresets[2] = {
    { 0x18000000U, 0U, 3.0f, 86.0f, 0x0027, 0, 0x001DU, 0x0004U, 0x0031U, 0U, 0U },
    { 0x00000000U, 0U, 3.0f, -36.0f, 0x0027, 0, 0x001DU, 0x0004U, 0x0032U, 0U, 0U },
};

static StageGateBoundsWork sGateBoundsWork;

static void StageCastleGate_UpdateSubtimer(StageGateObject *gate, u32 period) {
    gate->timer++;
    gate->timer %= period;
    if (gate->timer == 0U) {
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

static void StageCastleGate_StepVerticalMotion(StageGateObject *gate, s32 opening) {
    StageGateSpawnInfo *spawn_info = gate->spawn_info;
    const StageGateConfig *config = gate->config;
    f32 max_height;
    f32 smoke_pos[3];
    u32 work_counter = 0U;
    void *sprite;
    u16 height_range;
    u32 rand_val;

    if (gate->velocity >= config->speed) {
        gate->velocity = config->speed;
    } else {
        gate->velocity += config->accel;
    }

    if (opening != 0) {
        gate->height_offset += gate->velocity;
    } else {
        gate->height_offset -= gate->velocity;
    }

    memcpy(&work_counter, &gWorkMem_0421, sizeof(u16));
    if ((work_counter % 6U) == 0U) {
        if (CoreObj_Leaf_0102(2) != 0U) {
            smoke_pos[0] = (f32)(spawn_info->pos.x + 32.0);
        } else {
            smoke_pos[0] = (f32)(spawn_info->pos.x - 32.0);
        }

        max_height = config->max_height;
        if (max_height < 0.0f) {
            height_range = 0xFFFFU;
        } else {
            height_range = (u16)((u32)max_height & 0xFFFFU);
        }

        rand_val = CoreObj_Leaf_0102((s32)height_range);
        smoke_pos[1] = (f32)rand_val + (spawn_info->pos.y + gate->height_offset);
        smoke_pos[2] = spawn_info->pos.z;

        sprite = UiSprite_Step_0114(0, 0x1E, 0x1E, smoke_pos, 0, 0x20800000);
        if (sprite != NULL) {
            smoke_pos[0] = 0.2f;
            smoke_pos[1] = 0.2f;
            smoke_pos[2] = 0.2f;
            UiSprite_Math_0138(sprite, smoke_pos, 0x8000);
            UiSprite_Step_0152(sprite, StageCastleGate_Leaf_0046);
        }
    }

    if (opening != 0) {
        max_height = config->max_height;
        if (gate->height_offset >= max_height) {
            gate->height_offset = max_height;
            gate->phase_done = 1U;
            gate->velocity = 0.0f;
            CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
        }
    } else {
        if (gate->height_offset <= 0.0) {
            gate->phase_done = 2U;
            gate->height_offset = 0.0f;
            gate->velocity = 0.0f;
            CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
        }
    }
}

static void StageCastleGate_RunMotionPhase(StageGateObject *gate, StageGatePhase phase) {
    StageGateSpawnInfo *spawn_info = gate->spawn_info;
    StageGateFigure *figure = gate->figure;
    StageGateStateSlot *slot;

    gate->state_depth++;
    slot = &gate->state_slots[gate->state_depth];
    slot->substate++;

    switch (phase) {
    case STAGE_GATE_PHASE_RAISE:
        switch (slot->action) {
        case STAGE_GATE_SUB_ACT_0:
            WorldDoor_Step_0163(gate);
            break;
        case STAGE_GATE_SUB_ACT_1:
            StageCastleGate_Leaf_0042(gate);
            break;
        case STAGE_GATE_SUB_ACT_2:
            WorldDoor_Step_0164(gate);
            break;
        case STAGE_GATE_SUB_ACT_3:
            WorldDoor_Leaf_0168(gate);
            break;
        }
        break;
    case STAGE_GATE_PHASE_LOWER:
        switch (slot->action) {
        case STAGE_GATE_SUB_ACT_0:
            WorldDoor_Step_0165(gate);
            break;
        case STAGE_GATE_SUB_ACT_1:
            StageCastleGate_Leaf_0043(gate);
            break;
        case STAGE_GATE_SUB_ACT_2:
            WorldDoor_Step_0166(gate);
            break;
        case STAGE_GATE_SUB_ACT_3:
            WorldDoor_Step_0167(gate);
            break;
        case STAGE_GATE_SUB_ACT_4:
            WorldDoor_Leaf_0168(gate);
            break;
        }
        break;
    case STAGE_GATE_PHASE_SET_HIGH:
        switch (slot->action) {
        case STAGE_GATE_SUB_ACT_0:
            StageCastleGate_Leaf_0044(gate);
            break;
        case STAGE_GATE_SUB_ACT_1:
            WorldDoor_Step_0164(gate);
            break;
        case STAGE_GATE_SUB_ACT_2:
            WorldDoor_Leaf_0168(gate);
            break;
        }
        break;
    case STAGE_GATE_PHASE_SET_LOW:
        switch (slot->action) {
        case STAGE_GATE_SUB_ACT_0:
            StageCastleGate_Leaf_0045(gate);
            break;
        case STAGE_GATE_SUB_ACT_1:
            WorldDoor_Step_0166(gate);
            break;
        case STAGE_GATE_SUB_ACT_2:
            WorldDoor_Leaf_0168(gate);
            break;
        }
        break;
    case STAGE_GATE_PHASE_NONE:
    default:
        break;
    }

    gate->state_depth--;
    figure->pos.y = spawn_info->pos.y + gate->height_offset;
    UiHud_Leaf_0011(gate->col_child, figure->pos.x, figure->pos.y, figure->pos.z);
}

void * StageCastleGate_Leaf_0027(void *node) {
    StageGateObject *gate = node;
    StageGateSpawnInfo *spawn_info = gate->spawn_info;
    StageGateFigure *figure = gate->figure;
    StageGateStateSlot *slot;

    gate->state_depth++;
    slot = &gate->state_slots[gate->state_depth];
    slot->substate++;

    switch (slot->action) {
    case STAGE_GATE_SUB_ACT_0:
        StageCastleGate_Leaf_0034(gate);
        break;
    case STAGE_GATE_SUB_ACT_1:
        WorldDoor_Step_0164(gate);
        break;
    case STAGE_GATE_SUB_ACT_2:
        StageCastleGate_Leaf_0035(gate);
        break;
    }

    gate->state_depth--;
    figure->pos.y = spawn_info->pos.y + gate->height_offset;
    return NULL;
}

void StageCastleGate_Leaf_0028(void *node) {
    StageGateObject *gate = node;
    StageCastleGate_UpdateSubtimer(gate, 45U);
}

void StageCastleGate_Leaf_0029(void *node) {
    StageGateObject *gate = node;
    gate->height_offset += gate->config->speed;
    if (gate->height_offset >= 8.30000019f) {
        gate->height_offset = 8.30000019f;
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

void StageCastleGate_Leaf_0030(void *node) {
    StageGateObject *gate = node;
    StageCastleGate_UpdateSubtimer(gate, 57U);
}

void StageCastleGate_Leaf_0031(void *node) {
    StageGateObject *gate = node;
    gate->height_offset += gate->config->speed;
    if (gate->height_offset >= 12.0f) {
        gate->height_offset = 12.0f;
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

void StageCastleGate_Leaf_0032(void *node) {
    StageGateObject *gate = node;
    StageCastleGate_UpdateSubtimer(gate, 11U);
}

void StageCastleGate_Leaf_0033(void *node) {
    StageGateObject *gate = node;
    const StageGateConfig *config = gate->config;

    gate->height_offset = (f32)(gate->height_offset + (config->speed * 1.6));
    if (gate->height_offset >= config->max_height) {
        gate->phase_done = 1U;
        gate->height_offset = config->max_height;
        CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
    }
}

void StageCastleGate_Leaf_0034(void *node) {
    StageGateObject *gate = node;
    gate->phase_done = 1U;
    gate->height_offset = gate->config->max_height;
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
}

void StageCastleGate_Leaf_0035(void *node) {
    StageGateObject *gate = node;
    gate->callback(gate);
}

s32 StageCastleGate_Math_0036(void *node) {
    StageGateObject *gate = node;
    StageGateSpawnInfo *spawn_info = gate->spawn_info;
    s32 work_param = 0;
    u32 flags_2b0c = 0U;
    u32 flags_007c = 0U;
    StageGateFigure *figure;
    StageGateColChild *col_child;
    StageGateColData *col_data;
    const StageGateColPreset *preset;
    u16 preset_idx;

    figure = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    gate->figure = figure;
    if (figure == NULL) {
        return 0;
    }

    memcpy(&work_param, &gWorkMem_0473,
           sizeof(work_param) < sizeof(gWorkMem_0473) ? sizeof(work_param) : sizeof(gWorkMem_0473));
    figure->work_param = work_param;
    figure->flags |= 0x800U;
    figure->flags |= 0x100U;
    figure->model_desc = gate->config->model_desc;
    figure->world_link = WorldGen_Step_0104(figure->model_desc, work_param, 1);

    memcpy(&flags_2b0c, &gGameState.state_field_2B0C, sizeof(flags_2b0c));
    memcpy(&flags_007c, &gGameState.state_field_007C, sizeof(flags_007c));
    figure->render_flags_18 = flags_2b0c;
    figure->render_flags_24 = flags_007c;

    WorldGen_Leaf_0036(gate, figure);
    gate->flags |= 0x1000;
    gate->world_handle = WorldGen_Step_0103(figure->model_desc, figure->work_param);
    WorldGen_Step_0123(gate);

    preset_idx = 0U;
    if ((spawn_info->gate_type != 1U) && (spawn_info->gate_type == 2U)) {
        preset_idx = 1U;
    }

    col_child = ObjectNode_CreateChild(gate, 0x27);
    gate->col_child = col_child;
    if (col_child == NULL) {
        if (gate->figure != NULL) {
            CoreObj_Step_0117(gate->figure, 0U);
            gate->figure = NULL;
        }
        return 0;
    }

    col_data = CoreObj_Step_0067(col_child, 0, 0x20, 0xF);
    if (col_data == NULL) {
        if (gate->figure != NULL) {
            CoreObj_Step_0117(gate->figure, 0U);
            gate->figure = NULL;
        }
        if (gate->col_child != NULL) {
            gate->col_child->callback(gate);
            gate->col_child = NULL;
        }
        return 0;
    }

    preset = &sGateColPresets[preset_idx];
    col_data->pos.x = figure->pos.x;
    col_data->pos.y = figure->pos.y;
    col_data->pos.z = figure->pos.z;
    col_data->object_id = preset->object_id;
    col_data->trigger_id = preset->trigger_id;
    col_data->spawn_param_a = preset->spawn_param_a;
    col_data->spawn_param_b = preset->spawn_param_b;

    gate->saved_callback = gate->callback;
    gate->callback = WorldDoor_Step_0114;
    return 1;
}

void StageCastleGate_Step_0037(void *node) {
    StageGateObject *gate = node;
    u8 state;

    if ((gate->state != 0U) && (gate->state != gate->prev_state)) {
        CoreObj_Leaf_0047(gate->state_slots, &gate->state_depth, 0);
    }

    state = gate->state;
    switch (state) {
    case STAGE_GATE_PHASE_RAISE:
        StageCastleGate_Math_0038(gate);
        state = gate->state;
        break;
    case STAGE_GATE_PHASE_LOWER:
        StageCastleGate_Math_0039(gate);
        state = gate->state;
        break;
    case STAGE_GATE_PHASE_SET_HIGH:
        StageCastleGate_Math_0040(gate);
        state = gate->state;
        break;
    case STAGE_GATE_PHASE_SET_LOW:
        StageCastleGate_Math_0041(gate);
        state = gate->state;
        break;
    }
    gate->prev_state = state;
}

void * StageCastleGate_Math_0038(void *node) {
    StageCastleGate_RunMotionPhase(node, STAGE_GATE_PHASE_RAISE);
    return NULL;
}

void * StageCastleGate_Math_0039(void *node) {
    StageCastleGate_RunMotionPhase(node, STAGE_GATE_PHASE_LOWER);
    return NULL;
}

void * StageCastleGate_Math_0040(void *node) {
    StageCastleGate_RunMotionPhase(node, STAGE_GATE_PHASE_SET_HIGH);
    return NULL;
}

void * StageCastleGate_Math_0041(void *node) {
    StageCastleGate_RunMotionPhase(node, STAGE_GATE_PHASE_SET_LOW);
    return NULL;
}

void StageCastleGate_Leaf_0042(void *node) {
    StageCastleGate_StepVerticalMotion(node, 1);
}

void StageCastleGate_Leaf_0043(void *node) {
    StageCastleGate_StepVerticalMotion(node, 0);
}

void StageCastleGate_Leaf_0044(void *node) {
    StageGateObject *gate = node;
    gate->phase_done = 1U;
    gate->height_offset = gate->config->max_height;
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
}

void StageCastleGate_Leaf_0045(void *node) {
    StageGateObject *gate = node;
    gate->phase_done = 2U;
    gate->height_offset = 0.0f;
    CoreObj_Leaf_0039(gate->state_slots, &gate->state_depth);
}

void * StageCastleGate_Leaf_0046(void *node) {
    StageGateSmokeWork *smoke;
    smoke = UiSprite_Step_0160(node);
    smoke->pos.y = (f32)(smoke->pos.y - 0.2);
    return smoke;
}

s32 StageCastleGate_Math_0047(void) {
    void *target = NULL;

    sGateBoundsWork.state_00 = 0.0f;
    sGateBoundsWork.flags_04 = 0x3F00;
    sGateBoundsWork.top_y = 321.0f;
    sGateBoundsWork.alt_top_y = 321.0f;
    sGateBoundsWork.bottom_y = 104.5f;
    sGateBoundsWork.alt_bottom_y = 104.5f;
    sGateBoundsWork.min_x = 100.0f;
    sGateBoundsWork.max_x = 378.0f;
    sGateBoundsWork.mid_x = 278.0f;

    memcpy(&target, &gWorkMem_0490,
           sizeof(target) < sizeof(gWorkMem_0490) ? sizeof(target) : sizeof(gWorkMem_0490));
    return PlayerCore_Leaf_0088(target, 0x12);
}
