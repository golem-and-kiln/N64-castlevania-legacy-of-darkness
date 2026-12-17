/* Upper alcove stage bridge and chain figure initialization and animation updates. */

#include "game_api.h"
#include "stages/stage_upper_alcove.h"
#include <string.h>

static void *read_seg06_ptr(u32 seg_offset) {
    void *ptr = NULL;
    size_t copy_size = sizeof(seg_offset) < sizeof(ptr) ? sizeof(seg_offset) : sizeof(ptr);

    memcpy(&ptr, &seg_offset, copy_size);
    return ptr;
}

static u32 read_packed_u32(const void *src) {
    u32 value = 0;

    memcpy(&value, src, sizeof(value));
    return value;
}

static void dispatch_chain_step(StageUpperAlcoveObj *obj, u8 step_id) {
    switch (step_id) {
    case ALCOVE_CHAIN_SETUP:
        StageUpperAlcove_Step_0006(obj);
        break;
    case ALCOVE_CHAIN_INIT:
        StageUpperAlcove_Step_0007(obj);
        break;
    case ALCOVE_CHAIN_UPDATE:
        StageUpperAlcove_Math_0008(obj);
        break;
    default:
        break;
    }
}

void *StageUpperAlcove_Leaf_0001(void *node) {
    StageUpperAlcoveObj *obj = node;
    s16 depth;
    s32 slot_base;
    u8 step_id;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] = (u8)(obj->state_stack[slot_base] + 1);
    step_id = obj->state_stack[slot_base + 1];

    switch (step_id) {
    case ALCOVE_STATE_BRIDGE_INIT:
        StageUpperAlcove_Step_0002(obj);
        break;
    case ALCOVE_STATE_BRIDGE_UPDATE:
        StageUpperAlcove_Step_0003(obj);
        break;
    case ALCOVE_STATE_CHAIN_SETUP:
        StageUpperAlcove_Step_0006(obj);
        break;
    case ALCOVE_STATE_CHAIN_INIT:
        StageUpperAlcove_Step_0007(obj);
        break;
    case ALCOVE_STATE_CHAIN_UPDATE:
        StageUpperAlcove_Math_0008(obj);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageUpperAlcove_Step_0002(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveSpawnInfo *spawn_info = obj->spawn_info;
    StageUpperAlcoveFigure *fig;
    StageUpperAlcoveCallback prev_cb;
    u32 seg_off;
    u16 fig_flags;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    fig->model_param = gGameState.state_field_2B14;
    if ((s32)gGameState.char_overlay_index == (s32)spawn_info->character_id) {
        seg_off = CVL_SEG06_OFF_009AF0;
    } else {
        seg_off = CVL_SEG06_OFF_009E10;
    }
    fig->seg_offset = read_seg06_ptr(seg_off);

    fig_flags = (u16)(fig->flags | 0x800U);
    fig->flags = fig_flags;
    fig->flags = (u16)(fig_flags | 0x100U);

    fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->model_param, 1);
    fig->primary_rgba = read_packed_u32(&gGameState.state_field_2B0C);
    fig->env_rgba = read_packed_u32(&gGameState.state_field_007C);
    WorldGen_Leaf_0036(obj, fig);

    obj->flags = (s16)(obj->flags | 0x1000);
    obj->world_handle = WorldGen_Step_0103(fig->seg_offset, fig->model_param);
    WorldGen_Step_0123(obj);

    prev_cb = obj->callback;
    obj->callback = StageUpperAlcove_Step_0004;
    memcpy(&obj->extra_ref, &prev_cb, sizeof(obj->extra_ref));

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageUpperAlcove_Step_0003(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveFigure *fig = obj->figure;

    if (WorldGen_Step_0034(obj, &fig->anim_state) != 0) {
        obj->callback(obj);
        return;
    }

    fig->primary_rgba = read_packed_u32(&gGameState.state_field_2B0C);
    fig->env_rgba = read_packed_u32(&gGameState.state_field_007C);
}

s32 StageUpperAlcove_Step_0004(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveCallback prev_cb = NULL;

    WorldGen_Leaf_0125(obj);
    memcpy(&prev_cb, &obj->extra_ref, sizeof(prev_cb));
    return prev_cb(obj);
}

void *StageUpperAlcove_Leaf_0005(void *node) {
    StageUpperAlcoveObj *obj = node;
    s16 depth;
    s32 slot_base;
    u8 step_id;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] = (u8)(obj->state_stack[slot_base] + 1);
    step_id = obj->state_stack[slot_base + 1];

    dispatch_chain_step(obj, step_id);

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageUpperAlcove_Step_0006(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveObj *target;
    s32 slot_base;
    u8 step_id;

    target = CoreObj_Step_0056(0x1C2);
    if ((target != NULL) && (target->figure != NULL)) {
        obj->extra_ref = target->figure;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot_base = obj->state_depth * 2;
        step_id = obj->state_stack[slot_base + 1];
        obj->state_stack[slot_base] = (u8)(obj->state_stack[slot_base] + 1);
        dispatch_chain_step(obj, step_id);
    }

    return NULL;
}

void StageUpperAlcove_Step_0007(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveFigure *fig;
    u16 fig_flags;
    s32 model_param = 0;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    fig_flags = (u16)(fig->flags | 0x800U);
    fig->flags = fig_flags;
    fig_flags = (u16)(fig_flags | 0x100U);
    fig->flags = fig_flags;
    fig->seg_offset = read_seg06_ptr(CVL_SEG06_OFF_009918);
    fig->flags = (u16)(fig_flags | 0x40U);

    memcpy(&model_param, &gWorkMem_0473, sizeof(model_param) < sizeof(gWorkMem_0473) ? sizeof(model_param) : sizeof(gWorkMem_0473));
    fig->model_param = model_param;

    fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->model_param, 8);
    fig->primary_rgba = read_packed_u32(&gGameState.state_field_2B0C);
    fig->env_rgba = read_packed_u32(&gGameState.state_field_007C);

    WorldGen_Leaf_0036(obj, fig);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageUpperAlcove_Math_0008(void *node) {
    StageUpperAlcoveObj *obj = node;
    StageUpperAlcoveFigure *fig = obj->figure;
    StageUpperAlcoveFigure *ref_fig;

    if (WorldGen_Step_0034(obj, &fig->anim_state) != 0) {
        return obj->callback(obj);
    }

    fig->primary_rgba = read_packed_u32(&gGameState.state_field_2B0C);
    fig->env_rgba = read_packed_u32(&gGameState.state_field_007C);

    ref_fig = obj->extra_ref;
    if (ref_fig->type_id != 0) {
        fig->anim_frame = ref_fig->anim_frame + 1.0f;
        return 0;
    }

    return obj->callback(obj);
}
