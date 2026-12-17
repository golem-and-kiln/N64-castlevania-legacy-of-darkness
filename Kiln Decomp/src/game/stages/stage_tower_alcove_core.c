/* Tower Alcove stage object controllers, figure setup, and state dispatchers. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_tower_alcove_core.h"

static void *StageTowerAlcove_SegAddrToPtr(u32 seg_addr) {
    void *ptr = NULL;

    memcpy(&ptr, &seg_addr, sizeof(seg_addr) < sizeof(ptr) ? sizeof(seg_addr) : sizeof(ptr));
    return ptr;
}

static void StageTowerAlcove_AdvanceAndDispatchPrimaryA(StageTowerAlcoveObj *obj);
static void StageTowerAlcove_AdvanceAndDispatchPrimaryB(StageTowerAlcoveObj *obj);
static void StageTowerAlcove_AdvanceAndDispatchPrimaryC(StageTowerAlcoveObj *obj);
static void StageTowerAlcove_AdvanceAndDispatchPrimaryD(StageTowerAlcoveObj *obj);

static void StageTowerAlcove_DispatchPrimaryA(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_STATE_INIT:
            StageTowerAlcove_Step_0002(obj);
            break;
        case ALCOVE_STATE_UPDATE:
            StageTowerAlcove_Leaf_0003(obj);
            break;
        case ALCOVE_STATE_EXIT:
            StageTowerAlcove_Leaf_0007(obj);
            break;
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchSubA(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_SUBSTATE_PHASE_A:
            StageTowerAlcove_Leaf_0004(obj);
            break;
        case ALCOVE_SUBSTATE_PHASE_B:
            StageTowerAlcove_Leaf_0005(obj);
            break;
        case ALCOVE_SUBSTATE_IDLE: {
            s32 bits = 0;

            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            StageTowerAlcove_Leaf_0006(bits);
            break;
        }
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchPrimaryB(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_STATE_INIT:
            StageTowerAlcove_Math_0010(obj);
            break;
        case ALCOVE_STATE_UPDATE:
            StageTowerAlcove_Step_0011(obj);
            break;
        case ALCOVE_STATE_EXIT:
            StageTowerAlcove_Leaf_0015(obj);
            break;
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchSubB(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_SUBSTATE_PHASE_A:
            StageTowerAlcove_Leaf_0012(obj);
            break;
        case ALCOVE_SUBSTATE_PHASE_B:
            StageTowerAlcove_Step_0013(obj);
            break;
        case ALCOVE_SUBSTATE_IDLE: {
            s32 bits = 0;

            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            StageTowerAlcove_Leaf_0014(bits);
            break;
        }
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchPrimaryC(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_STATE_INIT:
            StageTowerAlcove_Math_0018(obj);
            break;
        case ALCOVE_STATE_UPDATE:
            StageTowerAlcove_Leaf_0019(obj);
            break;
        case ALCOVE_STATE_EXIT:
            StageTowerAlcove_Leaf_0023(obj);
            break;
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchSubC(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_SUBSTATE_PHASE_A:
            StageTowerAlcove_Leaf_0020(obj);
            break;
        case ALCOVE_SUBSTATE_PHASE_B:
            StageTowerAlcove_Leaf_0021(obj);
            break;
        case ALCOVE_SUBSTATE_IDLE: {
            s32 bits = 0;

            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            StageTowerAlcove_Leaf_0022(bits);
            break;
        }
        default:
            break;
    }
}

static void StageTowerAlcove_DispatchPrimaryD(StageTowerAlcoveObj *obj, u8 state) {
    switch (state) {
        case ALCOVE_STATE_INIT:
            StageTowerAlcove_Math_0025(obj);
            break;
        case ALCOVE_STATE_UPDATE:
            StageTowerAlcove_Leaf_0026(obj);
            break;
        case ALCOVE_STATE_EXIT:
            StageTowerAlcove_Leaf_0027(obj);
            break;
        default:
            break;
    }
}

static void StageTowerAlcove_AdvanceAndDispatchPrimaryA(StageTowerAlcoveObj *obj) {
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[obj->state_depth];

    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryA(obj, slot->state);
}

static void StageTowerAlcove_AdvanceAndDispatchPrimaryB(StageTowerAlcoveObj *obj) {
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[obj->state_depth];

    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryB(obj, slot->state);
}

static void StageTowerAlcove_AdvanceAndDispatchPrimaryC(StageTowerAlcoveObj *obj) {
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[obj->state_depth];

    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryC(obj, slot->state);
}

static void StageTowerAlcove_AdvanceAndDispatchPrimaryD(StageTowerAlcoveObj *obj) {
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[obj->state_depth];

    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryD(obj, slot->state);
}

void * StageTowerAlcove_Leaf_0001(void *node) {
    StageTowerAlcoveObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryA(obj, slot->state);
    obj->state_depth -= 1;
    return NULL;
}

void * StageTowerAlcove_Step_0002(void *node) {
    StageTowerAlcoveObj *obj = node;
    void *gs_raw = &gGameState;
    StageTowerAlcoveGameStateView *gs = gs_raw;
    StageTowerAlcoveFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u32 dlist_addr;
    void *dlist_ptr;
    void **anim_entry;
    StageTowerAlcoveCallback prev_callback;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    dlist_addr = CVL_SEG06_OFF_011880 | 0x40000000U;
    dlist_ptr = StageTowerAlcove_SegAddrToPtr(dlist_addr);
    fig->dlist_addr = dlist_addr;
    fig->flags |= 0x900U;
    fig->anim_param = gs->stage_map_param;
    fig->prim_rgba = gs->prim_rgba;
    fig->blend_rgba = gs->blend_rgba;

    anim_entry = WorldGen_Leaf_0139(dlist_ptr, gs->stage_map_param);
    fig->anim_handle = WorldGen_Step_0104(*anim_entry, fig->anim_param, 8);

    prev_callback = obj->callback;
    obj->callback = StageTowerAlcove_Leaf_0008;
    obj->saved_callback = prev_callback;
    WorldGen_Leaf_0039(obj);

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x104) != 0) {
        fig->active_flag_b = 1;
        fig->active_flag_a = 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    } else {
        fig->active_flag_b = 0;
        fig->active_flag_a = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    StageTowerAlcove_AdvanceAndDispatchPrimaryA(obj);
    return NULL;
}

void * StageTowerAlcove_Leaf_0003(void *node) {
    StageTowerAlcoveObj *obj = node;
    void *gs_raw = &gGameState;
    StageTowerAlcoveGameStateView *gs = gs_raw;
    StageTowerAlcoveFigure *fig = obj->figure;
    s16 depth;
    StageTowerAlcoveStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        StageTowerAlcove_AdvanceAndDispatchPrimaryA(obj);
        return NULL;
    }

    fig->prim_rgba = gs->prim_rgba;
    fig->blend_rgba = gs->blend_rgba;
    depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[depth];
    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchSubA(obj, slot->state);
    obj->state_depth -= 1;
    return NULL;
}

void StageTowerAlcove_Leaf_0004(void *node) {
    StageTowerAlcoveObj *obj = node;

    if ((gWorkMem_0496 & 1U) != 0U) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Leaf_0005(void *node) {
    StageTowerAlcoveObj *obj = node;
    StageTowerAlcoveFigure *fig = obj->figure;

    if ((gWorkMem_0496 & 1U) == 0U) {
        fig->active_flag_b = 1;
        fig->active_flag_a = 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Leaf_0006(s32 unused) {
    (void)unused;
}

void StageTowerAlcove_Leaf_0007(void *node) {
    StageTowerAlcoveObj *obj = node;

    obj->callback(obj);
}

void StageTowerAlcove_Leaf_0008(void *node) {
    StageTowerAlcoveObj *obj = node;

    obj->saved_callback(obj);
}

void * StageTowerAlcove_Leaf_0009(void *node) {
    StageTowerAlcoveObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryB(obj, slot->state);
    obj->state_depth -= 1;
    return NULL;
}

void * StageTowerAlcove_Math_0010(void *node) {
    StageTowerAlcoveObj *obj = node;
    StageTowerAlcoveFigure *fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    void *dlist_ptr;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->pos_x = (f32)((f64)fig->pos_x + (-0.1));
    dlist_ptr = StageTowerAlcove_SegAddrToPtr(CVL_SEG06_OFF_011210);
    fig->dlist_addr = CVL_SEG06_OFF_011210;
    fig->flags |= 0xB00U;
    fig->env_rgba = 0x00FF0000U;
    fig->prim_rgba = 0x3F0000FFU;
    fig->blend_rgba = 0xBFU;
    fig->anim_param = (s32)gWorkMem_0473;
    fig->anim_handle = WorldGen_Step_0104(dlist_ptr, (s32)gWorkMem_0473, 8);

    obj->state_param = 0;
    WorldGen_Leaf_0039(obj);

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x104) != 0) {
        obj->fade_alpha_fixed = 0x80000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    } else {
        obj->fade_alpha_fixed = 0xFF0000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    StageTowerAlcove_AdvanceAndDispatchPrimaryB(obj);
    return NULL;
}

void * StageTowerAlcove_Step_0011(void *node) {
    StageTowerAlcoveObj *obj = node;
    StageTowerAlcoveFigure *fig = obj->figure;
    s16 depth;
    StageTowerAlcoveStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        StageTowerAlcove_AdvanceAndDispatchPrimaryB(obj);
        return NULL;
    }

    if (obj->state_param == -1) {
        obj->state_param = 0;
        obj->fade_alpha_fixed = 0x80000;
        if (StageTowerAlcove_Step_0016(0x209, 0, -1) == NULL) {
            obj->callback(obj);
            return NULL;
        }
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    }

    depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[depth];
    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchSubB(obj, slot->state);
    obj->state_depth -= 1;

    fig->env_rgba = (u32)(obj->fade_alpha_fixed >> 16);
    fig->blend_rgba = (gWorkMem_0410 & ~0xFFU) | 0xBFU;
    return NULL;
}

void StageTowerAlcove_Leaf_0012(void *node) {
    StageTowerAlcoveObj *obj = node;

    if (obj->state_param == 6) {
        obj->state_param = 0;
        obj->fade_alpha_fixed = 0xFF0000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Step_0013(void *node) {
    StageTowerAlcoveObj *obj = node;
    s32 next_alpha = obj->fade_alpha_fixed - 0x1B333;

    obj->fade_alpha_fixed = next_alpha;
    if (next_alpha < 0x80000) {
        obj->fade_alpha_fixed = 0x80000;
        if (StageTowerAlcove_Step_0016(0x209, 0, 6) == NULL) {
            obj->callback(obj);
            return;
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Leaf_0014(s32 unused) {
    (void)unused;
}

void StageTowerAlcove_Leaf_0015(void *node) {
    StageTowerAlcoveObj *obj = node;

    obj->callback(obj);
}

void * StageTowerAlcove_Step_0016(s16 kind_id, s32 param, s32 state_param) {
    s32 masked_param = (s32)((u32)param & 0xFFFFU);
    StageTowerAlcoveObj *obj = WorldGen_Step_0137((s32)kind_id, masked_param);

    if (obj == NULL) {
        return NULL;
    }
    obj->state_param = state_param;
    return obj;
}

void * StageTowerAlcove_Leaf_0017(void *node) {
    StageTowerAlcoveObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryC(obj, slot->state);
    obj->state_depth -= 1;
    return NULL;
}

void * StageTowerAlcove_Math_0018(void *node) {
    StageTowerAlcoveObj *obj = node;
    StageTowerAlcoveFigure *fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    void *dlist_ptr;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->pos_x = (f32)((f64)fig->pos_x + (-0.1));
    fig->pos_y = (f32)((f64)fig->pos_y + 0.2);
    dlist_ptr = StageTowerAlcove_SegAddrToPtr(CVL_SEG06_OFF_011378);
    fig->dlist_addr = CVL_SEG06_OFF_011378;
    fig->flags |= 0xB00U;
    fig->env_rgba = 0x00FF0000U;
    fig->prim_rgba = 0x3F000000U;
    fig->blend_rgba = 0xBFU;
    fig->anim_param = (s32)gWorkMem_0473;
    fig->anim_handle = WorldGen_Step_0104(dlist_ptr, (s32)gWorkMem_0473, 8);

    obj->state_param = 0;
    WorldGen_Leaf_0039(obj);

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x104) != 0) {
        obj->fade_alpha_fixed = 0x80000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    } else {
        obj->fade_alpha_fixed = 0xFF0000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    StageTowerAlcove_AdvanceAndDispatchPrimaryC(obj);
    return NULL;
}

void * StageTowerAlcove_Leaf_0019(void *node) {
    StageTowerAlcoveObj *obj = node;
    StageTowerAlcoveFigure *fig = obj->figure;
    s16 depth;
    StageTowerAlcoveStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        StageTowerAlcove_AdvanceAndDispatchPrimaryC(obj);
        return NULL;
    }

    if (obj->state_param == -1) {
        obj->state_param = 0;
        obj->fade_alpha_fixed = 0x80000;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    }

    depth = (s16)(obj->state_depth + 1);
    slot = &obj->state_stack[depth];
    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchSubC(obj, slot->state);
    obj->state_depth -= 1;

    fig->env_rgba = (u32)(obj->fade_alpha_fixed >> 16);
    fig->blend_rgba = (gWorkMem_0410 & ~0xFFU) | 0xBFU;
    return NULL;
}

void StageTowerAlcove_Leaf_0020(void *node) {
    StageTowerAlcoveObj *obj = node;

    if (obj->state_param == 6) {
        obj->state_param = 0;
        obj->fade_alpha_fixed = 0xFF0000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Leaf_0021(void *node) {
    StageTowerAlcoveObj *obj = node;
    s32 next_alpha = obj->fade_alpha_fixed - 0xD999;

    obj->fade_alpha_fixed = next_alpha;
    if (next_alpha < 0x80000) {
        obj->fade_alpha_fixed = 0x80000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageTowerAlcove_Leaf_0022(s32 unused) {
    (void)unused;
}

void StageTowerAlcove_Leaf_0023(void *node) {
    StageTowerAlcoveObj *obj = node;

    obj->callback(obj);
}

void * StageTowerAlcove_Leaf_0024(void *node) {
    StageTowerAlcoveObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageTowerAlcoveStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->counter += 1;
    StageTowerAlcove_DispatchPrimaryD(obj, slot->state);
    obj->state_depth -= 1;
    return NULL;
}

void * StageTowerAlcove_Math_0025(void *node) {
    StageTowerAlcoveObj *obj = node;
    Vec3f spawn_pos;

    WorldGen_Leaf_0039(obj);
    spawn_pos = obj->spawn_data->pos;
    UiSprite_Step_0113(0x15, 0x15, &spawn_pos, 0x20000000);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    StageTowerAlcove_AdvanceAndDispatchPrimaryD(obj);
    return NULL;
}

void * StageTowerAlcove_Leaf_0026(void *node) {
    StageTowerAlcoveObj *obj = node;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        StageTowerAlcove_AdvanceAndDispatchPrimaryD(obj);
    }
    return NULL;
}
