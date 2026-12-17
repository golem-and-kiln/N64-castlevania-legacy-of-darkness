/* Combat target selection, screen fade/overlay geometry, and pause transition handlers. */
#include "game_api.h"
#include "combat/combat_and_hitboxes_gamma.h"

#define COMBAT_TARGET_CTRL_ACTIVE_BIT 0x8000U
#define COMBAT_TARGET_CTRL_DIRTY_BIT  0x0008U
#define COMBAT_TARGET_CTRL_ATTACH_BIT 0x0010U
#define COMBAT_TARGET_CTRL_LOCK_BIT   0x0200U
#define COMBAT_TARGET_CTRL_PULSE_BIT  0x00040000U
#define COMBAT_TARGET_CTRL_COLOR_BIT  0x04000000U
#define COMBAT_TARGET_SLOT_COUNT      3U

static void combat_dispatch_state_table(void *node, const void *table_raw) {
    CombatEffectNode *effect = node;
    const CombatStateHandler *table = table_raw;
    s16 next_depth = effect->state_depth + 1;
    s32 stack_pos = next_depth * 2;
    u8 fn_index;

    effect->state_depth = next_depth;
    effect->state_stack[stack_pos] = (u8)(effect->state_stack[stack_pos] + 1);
    fn_index = effect->state_stack[stack_pos + 1];
    table[fn_index](node);
    effect->state_depth = (s16)(effect->state_depth - 1);
}

static void combat_emit_gfx(CombatGfx **dl_cursor, u32 w0, u32 w1) {
    CombatGfx *cmd = *dl_cursor;

    *dl_cursor = cmd + 1;
    cmd->w0 = w0;
    cmd->w1 = w1;
}

static void combat_set_vtx(CombatVtx *vtx, s16 x, s16 y, u8 r, u8 g, u8 b, u8 a) {
    vtx->x = x;
    vtx->y = y;
    vtx->z = 0;
    vtx->flag = 0;
    vtx->s = 0;
    vtx->t = 0;
    vtx->r = r;
    vtx->g = g;
    vtx->b = b;
    vtx->a = a;
}

s32 CombatCore_Step_0055(void *actor_raw, void *target, u8 slot_index) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;
    void *slot_ptr = NULL;
    u32 target_val = 0;

    if (ctrl == NULL || slot_index >= COMBAT_TARGET_SLOT_COUNT) {
        return 0;
    }
    if ((ctrl->flags & COMBAT_TARGET_CTRL_ACTIVE_BIT) == 0U) {
        return 0;
    }
    if (ctrl->slot_modes[slot_index] != 3U) {
        return 0;
    }

    switch (slot_index) {
    case COMBAT_TARGET_SLOT_0:
        slot_ptr = actor->target_0;
        break;
    case COMBAT_TARGET_SLOT_1:
        slot_ptr = actor->target_1;
        break;
    case COMBAT_TARGET_SLOT_2:
        slot_ptr = actor->target_2;
        break;
    default:
        break;
    }

    if (slot_ptr == NULL) {
        return 0;
    }

    memcpy(&target_val, &target, sizeof(target_val));
    CombatCore_Leaf_0033(actor_raw, slot_ptr, target_val, ctrl->slot_params[slot_index], (u8)(slot_index + 1U));
    ctrl->slots[slot_index] = slot_ptr;
    if ((ctrl->flags & COMBAT_TARGET_CTRL_ATTACH_BIT) == 0U) {
        ctrl->flags |= COMBAT_TARGET_CTRL_ATTACH_BIT;
    }
    return 1;
}

s32 CombatCore_Leaf_0056(void *actor_raw, s32 slot_arg, s32 entry_arg) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;
    s32 slot_idx = slot_arg & 0xFF;
    u8 entry_idx = (u8)(entry_arg & 0xFF);

    if (ctrl == NULL || slot_idx >= (s32)COMBAT_TARGET_SLOT_COUNT) {
        return 0;
    }
    if ((s32)entry_idx >= (s32)ctrl->max_slots) {
        return 0;
    }
    ctrl->slot_indices[slot_idx] = entry_idx;
    return 1;
}

s32 CombatCore_Leaf_0057(void *actor_raw, s32 entry_arg) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;
    u8 entry_idx = (u8)(entry_arg & 0xFF);

    if (ctrl == NULL || (s32)entry_idx >= (s32)ctrl->max_slots) {
        return 0;
    }
    ctrl->selected_slot = entry_idx;
    return 1;
}

s32 CombatCore_Leaf_0058(void *actor_raw, s32 enable_pulse) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;
    u32 flags;
    s32 idx;

    if (ctrl == NULL) {
        return 0;
    }
    flags = ctrl->flags;
    if ((flags & COMBAT_TARGET_CTRL_ACTIVE_BIT) == 0U) {
        return 0;
    }
    if ((flags & COMBAT_TARGET_CTRL_LOCK_BIT) == 0U) {
        return 0;
    }

    if ((enable_pulse & 0xFF) == 0) {
        ctrl->flags = flags & ~COMBAT_TARGET_CTRL_PULSE_BIT;
        for (idx = 0; idx < (s32)ctrl->entry_count; idx = (idx + 1) & 0xFF) {
            actor->entries[idx].target_flag = (s16)ctrl->default_mark;
        }
        flags = ctrl->flags;
    } else if ((flags & COMBAT_TARGET_CTRL_PULSE_BIT) == 0U) {
        flags |= COMBAT_TARGET_CTRL_PULSE_BIT;
        ctrl->flags = flags;
    }

    if ((flags & COMBAT_TARGET_CTRL_DIRTY_BIT) == 0U) {
        ctrl->flags = flags | COMBAT_TARGET_CTRL_DIRTY_BIT;
    }
    return 1;
}

s32 CombatCore_Leaf_0059(void *actor_raw) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;

    if (ctrl == NULL || (ctrl->flags & COMBAT_TARGET_CTRL_ACTIVE_BIT) == 0U) {
        return 0;
    }
    return ctrl->result_val;
}

s32 CombatCore_Leaf_0060(void *actor_raw, s32 param_a, s32 param_b) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;

    if (ctrl != NULL) {
        u32 flags = ctrl->flags;

        if ((flags & COMBAT_TARGET_CTRL_ACTIVE_BIT) != 0U) {
            flags &= ~COMBAT_TARGET_CTRL_COLOR_BIT;
            ctrl->flags = flags;
            ctrl->flags = flags | COMBAT_TARGET_CTRL_COLOR_BIT;
            ctrl->param_a = (u8)(param_a & 0xFF);
            ctrl->param_b = (u8)(param_b & 0xFF);
        }
    }
    return 0;
}

f32 CombatCore_Leaf_0061(void *actor_raw, f32 dx, f32 dy) {
    CombatTargetActor *actor = actor_raw;
    CombatTargetCtrl *ctrl = actor->ctrl;

    if (ctrl == NULL) {
        return 0.0f;
    }
    if (dx > 10.0f || dy > 10.0f) {
        return 1.0f;
    }

    ctrl->delta_x += (s32)(dx * 256.0f * 256.0f);
    ctrl->delta_y += (s32)(dy * 256.0f * 256.0f);
    if ((ctrl->flags & COMBAT_TARGET_CTRL_DIRTY_BIT) == 0U) {
        ctrl->flags |= COMBAT_TARGET_CTRL_DIRTY_BIT;
    }
    return 1.0f;
}

void *CombatCore_Leaf_0062(void *node) {
    combat_dispatch_state_table(node, &gStaticData_0421);
    return NULL;
}

void CombatCore_Step_0063(void *node) {
    CombatEffectNode *effect = node;
    void *gfx_handle = NULL;
    void *fig;
    u8 *ctrl_bytes;

    memcpy(&gfx_handle, &gStaticData_1628, sizeof(gfx_handle));
    fig = CoreObj_Math_0131(4, gfx_handle);
    effect->fig = fig;
    if (fig == NULL) {
        effect->callback(node);
        return;
    }

    ctrl_bytes = CoreObj_Step_0067(node, 0, 0x10U, 3);
    if (ctrl_bytes == NULL) {
        effect->callback(node);
        return;
    }

    if ((effect->init_flags & 8) != 0) {
        ctrl_bytes[0] |= 8U;
        if (CoreObj_Step_0067(node, 0, 0x40U, 1) == NULL) {
            effect->callback(node);
            return;
        }
    } else {
        ctrl_bytes[0] &= (u8)~8U;
        if (CoreObj_Step_0067(node, 0, 0x60U, 1) == NULL) {
            effect->callback(node);
            return;
        }
    }

    CoreObj_Leaf_0039(effect->state_stack, &effect->state_depth);
}

void CombatCore_Math_0064(void *node) {
    CombatEffectNode *effect = node;
    CombatEffectCtrl *ctrl = effect->ctrl;
    CombatEffectFig *fig = effect->fig;
    u32 dl_alloc_size;
    void *dl_mem;

    fig->pos_x = (effect->pos_x != 0.0f) ? effect->pos_x : 0.0f;
    fig->pos_y = (effect->pos_y != 0.0f) ? effect->pos_y : 0.0f;
    fig->pos_z = 0.0f;
    fig->scale_x = (effect->scale_x != 0.0f) ? effect->scale_x : 1.0f;
    fig->scale_y = (effect->scale_y != 0.0f) ? effect->scale_y : 1.0f;
    fig->scale_z = 1.0f;
    fig->type_id |= 0x8200U;
    fig->flags |= 0x1880U;

    dl_alloc_size = ((ctrl->flags & 8U) != 0U) ? 0xA8U : 0xD8U;
    dl_mem = CoreObj_Step_0068(node, 0U, (s32)dl_alloc_size, 2);
    if (dl_mem == NULL) {
        effect->callback(node);
        return;
    }
    ctrl->dl_slots = dl_mem;

    ctrl->rate = (effect->rate != 0) ? (s16)effect->rate : 0x71C;
    if (effect->fade_step_a != 0) {
        effect->fade_step_b = (effect->fade_step_a * 8) & 0xFF;
    } else {
        effect->fade_step_a = 2;
        effect->fade_step_b = 0x10;
    }

    if (effect->init_flags != 0) {
        ctrl->flags |= (u8)effect->init_flags;
    }
    if (effect->hide_flag != 0) {
        fig->type_id &= 0x7FFFU;
    }
    if (effect->fig_param != 0) {
        fig->param_60 = (s16)effect->fig_param;
    }

    fig->draw_mode = ((ctrl->flags & 8U) != 0U) ? 0xFFFFFF77U : 0xFF000077U;
    if ((ctrl->flags & 8U) != 0U) {
        CombatCore_Step_0069(node);
        ctrl->alpha_max = 0xFF;
        ctrl->alpha = 0;
        ctrl->timer_0A = 0;
    } else {
        CombatCore_Step_0066(node);
    }

    CoreObj_Leaf_0039(effect->state_stack, &effect->state_depth);
}

void CombatCore_Step_0065(void *node) {
    CombatEffectNode *effect = node;
    CombatEffectFig *fig = effect->fig;
    CombatEffectCtrl *ctrl = effect->ctrl;
    CombatVtx *vtx_buf = effect->vtx_buf;
    s16 buf_idx;
    u8 flags = ctrl->flags;
    s32 idx;

    if ((flags & 8U) != 0U) {
        if (ctrl->phase == 0U) {
            u16 next_alpha = (u16)(ctrl->alpha + 8U);

            ctrl->alpha = next_alpha;
            if (next_alpha >= 0xF7U) {
                ctrl->alpha = 0xFFU;
                ctrl->phase = 1U;
            }
        } else {
            u16 next_alpha = (u16)(ctrl->alpha - 8U);

            ctrl->alpha = next_alpha;
            if (next_alpha < 8U) {
                ctrl->alpha = 0U;
                ctrl->phase = 0U;
            }
        }

        for (idx = 0; idx < 4; idx = (idx + 1) & 0xFF) {
            vtx_buf[idx].g = (u8)ctrl->alpha;
        }
        buf_idx = (s16)gWorkMem_0400;
        CoreObj_Leaf_0011(vtx_buf, ctrl->dl_slots->bufs[buf_idx] + 13, 0x40U);
    } else {
        if ((flags & 4U) != 0U) {
            CombatCore_Leaf_0068(node);
            flags = ctrl->flags;
        }
        if ((flags & 2U) != 0U) {
            fig->rot_y = (s16)(fig->rot_y + ctrl->rate);
        }
        buf_idx = (s16)gWorkMem_0400;
        CoreObj_Leaf_0011(vtx_buf, ctrl->dl_slots->bufs[buf_idx] + 15, 0x60U);
    }

    if ((ctrl->flags & 1U) != 0U) {
        effect->callback(node);
        return;
    }

    buf_idx = (s16)gWorkMem_0400;
    fig->phys_addr = osVirtualToPhysical(ctrl->dl_slots->bufs[buf_idx]);
}

s32 CombatCore_Step_0066(void *node) {
    CombatEffectNode *effect = node;
    CombatEffectCtrl *ctrl = effect->ctrl;
    CombatVtx *vtx_buf = effect->vtx_buf;
    CombatGfx *dl_ptrs[3];
    s32 buf_count;
    s32 i;

    dl_ptrs[0] = ctrl->dl_slots->bufs[gGameState.state_field_002C];
    dl_ptrs[1] = ctrl->dl_slots->bufs[gGameState.state_field_002E];
    if (gGameState.state_field_0024 == 3) {
        dl_ptrs[2] = ctrl->dl_slots->bufs[gGameState.state_field_0030];
    }

    buf_count = gGameState.state_field_0024 & 0xFF;
    if ((ctrl->flags & 0x10U) != 0U) {
        buf_count = 1;
    }
    ctrl->flags = (u8)((ctrl->flags & ~0x10U) | 0x10U);

    CombatCore_Leaf_0067(node);
    CoreObj_Leaf_0011(vtx_buf, ctrl->dl_slots->bufs[gGameState.state_field_002C] + 15, 0x60U);

    for (i = 0; i < buf_count; i = (i + 1) & 0xFF) {
        CombatGfx *base_dl = dl_ptrs[i];
        CombatGfx *vtx_ptr = base_dl + 15;
        u32 vtx_addr = 0;

        memcpy(&vtx_addr, &vtx_ptr, sizeof(vtx_addr));

        combat_emit_gfx(&dl_ptrs[i], 0xE7000000U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xE3000A01U, 0x00100000U);
        combat_emit_gfx(&dl_ptrs[i], 0xE200001CU, 0x0C184240U);
        combat_emit_gfx(&dl_ptrs[i], 0xD9F0F9FFU, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xD9FFFFFFU, 0x00010000U);
        combat_emit_gfx(&dl_ptrs[i], 0xD7000000U, 0x80008000U);
        combat_emit_gfx(&dl_ptrs[i], 0xFC327FFFU, 0xFFFFF638U);
        combat_emit_gfx(&dl_ptrs[i], 0x0100600CU, vtx_addr);
        combat_emit_gfx(&dl_ptrs[i], 0xE7000000U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x05000A08U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x050A0406U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x05080602U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x050A0608U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xDF000000U, 0U);
    }

    return 0;
}

s32 CombatCore_Leaf_0067(void *node) {
    CombatEffectNode *effect = node;
    CombatVtx *vtx = effect->vtx_buf;

    combat_set_vtx(&vtx[0], 0, 0x3C, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[1], 0x3C, -0x3C, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[2], -0x3C, -0x3C, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[3], 0, -0x3C, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[4], 3, 0, 0U, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[5], -3, 0, 0U, 0U, 0U, 0xFFU);
    return 0;
}

s32 CombatCore_Leaf_0068(void *node) {
    CombatEffectNode *effect = node;
    CombatEffectCtrl *ctrl = effect->ctrl;
    CombatVtx *vtx = effect->vtx_buf;
    s8 y_coord;

    switch (ctrl->phase) {
    case COMBAT_FADE_PHASE_0: {
        u8 width = ctrl->width;
        s32 next_width = (s32)width - (effect->fade_step_a & 0xFF);

        y_coord = (s8)((-(s32)width * 2) + 0x3C);
        vtx[4].x = (s16)width;
        vtx[5].x = (s16)(-(s32)width);
        vtx[4].y = y_coord;
        vtx[5].y = y_coord;
        if (next_width >= 0) {
            ctrl->width = (u8)next_width;
            return 0;
        }
        ctrl->width = 0U;
        ctrl->phase = (u8)(ctrl->phase + 1U);
        vtx[4].x = 0;
        vtx[4].y = y_coord;
        vtx[5].y = y_coord;
        vtx[5].x = (s16)(-(s32)ctrl->width);
        return 0;
    }
    case COMBAT_FADE_PHASE_1: {
        s32 next_r = (effect->fade_step_b & 0xFF) + (s32)vtx[4].r;

        if (next_r < 0x100) {
            vtx[4].r = (u8)next_r;
            vtx[5].r = (u8)(vtx[5].r + (u8)(effect->fade_step_b & 0xFF));
            return 0;
        }
        ctrl->phase = (u8)(ctrl->phase + 1U);
        ctrl->width = 0x3CU;
        vtx[4].x = 0x3C;
        y_coord = (s8)((-0x3C * 2) + 0x3C);
        vtx[5].x = (s16)(-(s32)ctrl->width);
        vtx[4].y = y_coord;
        vtx[5].y = y_coord;
        vtx[4].r = 0xFFU;
        vtx[5].r = 0xFFU;
        return 0;
    }
    case COMBAT_FADE_PHASE_2: {
        s32 next_r = (s32)vtx[4].r - (effect->fade_step_b & 0xFF);

        if (next_r >= 0) {
            vtx[4].r = (u8)next_r;
            vtx[5].r = (u8)(vtx[5].r - (u8)(effect->fade_step_b & 0xFF));
            return 0;
        }
        ctrl->phase = 0U;
        vtx[4].r = 0U;
        vtx[5].r = 0U;
        return 0;
    }
    default:
        return 0;
    }
}

s32 CombatCore_Step_0069(void *node) {
    CombatEffectNode *effect = node;
    CombatEffectCtrl *ctrl = effect->ctrl;
    CombatVtx *vtx_buf = effect->vtx_buf;
    CombatGfx *dl_ptrs[3];
    s32 buf_count;
    s32 i;

    dl_ptrs[0] = ctrl->dl_slots->bufs[gGameState.state_field_002C];
    dl_ptrs[1] = ctrl->dl_slots->bufs[gGameState.state_field_002E];
    if (gGameState.state_field_0024 == 3) {
        dl_ptrs[2] = ctrl->dl_slots->bufs[gGameState.state_field_0030];
    }

    buf_count = gGameState.state_field_0024 & 0xFF;
    if ((ctrl->flags & 0x10U) != 0U) {
        buf_count = 1;
    }
    ctrl->flags = (u8)((ctrl->flags & ~0x10U) | 0x10U);

    CombatCore_Leaf_0070(node);
    CoreObj_Leaf_0011(vtx_buf, ctrl->dl_slots->bufs[gGameState.state_field_002C] + 13, 0x40U);

    for (i = 0; i < buf_count; i = (i + 1) & 0xFF) {
        CombatGfx *base_dl = dl_ptrs[i];
        CombatGfx *vtx_ptr = base_dl + 13;
        u32 vtx_addr = 0;

        memcpy(&vtx_addr, &vtx_ptr, sizeof(vtx_addr));

        combat_emit_gfx(&dl_ptrs[i], 0xE7000000U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xE3000A01U, 0x00100000U);
        combat_emit_gfx(&dl_ptrs[i], 0xE200001CU, 0x0C184240U);
        combat_emit_gfx(&dl_ptrs[i], 0xD9F0F9FFU, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xD9FFFFFFU, 0x00010000U);
        combat_emit_gfx(&dl_ptrs[i], 0xD7000000U, 0x80008000U);
        combat_emit_gfx(&dl_ptrs[i], 0xFC327FFFU, 0xFFFFF638U);
        combat_emit_gfx(&dl_ptrs[i], 0x01004008U, vtx_addr);
        combat_emit_gfx(&dl_ptrs[i], 0xE7000000U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x05000602U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0x05020604U, 0U);
        combat_emit_gfx(&dl_ptrs[i], 0xDF000000U, 0U);
    }

    return 0;
}

s32 CombatCore_Leaf_0070(void *node) {
    CombatEffectNode *effect = node;
    CombatVtx *vtx = effect->vtx_buf;

    combat_set_vtx(&vtx[0], 0, 0xA, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[1], 0xA, 0, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[2], 0, -0xA, 0xFFU, 0U, 0U, 0xFFU);
    combat_set_vtx(&vtx[3], -0xA, 0, 0xFFU, 0U, 0U, 0xFFU);
    return 0;
}

void *CombatCore_Leaf_0071(void *node) {
    combat_dispatch_state_table(node, &gStaticData_0422);
    return NULL;
}

void CombatCore_Step_0072(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    CombatPauseChildObj *child;
    s16 mode_435 = 0;

    if (CoreObj_Step_0056(0x187) == NULL) {
        ObjectNode_CreateChild(node, 0x187);
    }
    child = CombatCore_Leaf_0020(node);
    ctrl->child = child;
    child->active_flag = 1;

    mode_435 = (s16)gWorkMem_0435;
    if (mode_435 == 3) {
        ObjectNode_CreateChild(node, 0x21A2);
    }
    CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
}

void CombatCore_Math_0073(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    void *gs_raw = &gGameState;
    const CombatGameStateHead *gs_head = gs_raw;
    f32 scale = 0.0f;
    u32 threshold;
    u8 elapsed;

    memcpy(&scale, &gStaticData_1309, sizeof(scale));
    threshold = (u32)(gs_head->float_08 * scale);
    elapsed = ctrl->state_stack[ctrl->state_depth * 2];

    if ((u32)elapsed >= threshold && gGameState.state_field_2968 != 0) {
        CombatPauseChildObj *found;

        ctrl->state_flags = 0U;
        ctrl->pending_flags = 0U;
        found = CoreObj_Step_0056(0x187);
        ctrl->timer_50 = 0;
        ctrl->state_flags |= 8U;
        ctrl->child_status = found->status_flags;
        CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
    }
}

void CombatCore_Step_0074(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    void *boot_raw = NULL;
    CombatBootEntry *boot;
    void *sub_raw = NULL;
    CombatState295C *sub_295C;

    ctrl->menu_mode = gGameState.state_field_2B4E;

    memcpy(&boot_raw, &gBootEntryHandle, sizeof(boot_raw));
    boot = boot_raw;
    memcpy(&sub_raw, &gGameState.state_field_295C, sizeof(sub_raw));
    sub_295C = sub_raw;

    if ((gGameState.state_field_0538 & 0x1080U) != 0U &&
        boot->mode == 3 &&
        (gGameState.state_field_2BD0 & 1) == 0 &&
        (gGameState.state_field_2BD0 & 0x20) == 0 &&
        (gGameState.state_field_2BD0 & 0x10) == 0 &&
        gGameState.state_field_2B10 != 0 &&
        (gGameState.state_field_2908 & 0x40) == 0 &&
        (gGameState.state_field_2908 & 0x200) == 0 &&
        (sub_295C->state_09 == 1U || sub_295C->state_09 == 0xAU)) {
        gGameState.state_field_2B4E = 9;
    }

    if (ctrl->menu_mode != 0) {
        if (CombatCore_Leaf_0043(ctrl->child) != 0) {
            CombatCore_Leaf_0039(ctrl->child);
        }
        CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
    }
}

void CombatCore_Leaf_0075(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    void *gs_raw = &gGameState;
    CombatGameStateHead *gs_head = gs_raw;

    switch (ctrl->menu_mode) {
    case COMBAT_MENU_MODE_9:
        ctrl->pending_flags |= 1U;
        break;
    case COMBAT_MENU_MODE_10:
        ctrl->pending_flags |= 0x40U;
        if (ctrl->child_status != NULL) {
            *ctrl->child_status |= 0x40U;
        }
        break;
    case COMBAT_MENU_MODE_14:
        ctrl->pending_flags |= 0x20U;
        if (ctrl->child_status != NULL) {
            *ctrl->child_status |= 0x40U;
        }
        break;
    default:
        gGameState.state_field_2B4E = 0;
        CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 2);
        return;
    }

    ctrl->saved_flag_7C = gs_head->fog_color;
    gs_head->fog_color = 0xFF;
    CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
}

void CombatCore_Step_0076(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    u32 flags;

    if (Archive_Leaf_0012() != 0) {
        return;
    }

    flags = ctrl->state_flags;
    if ((flags & 8U) != 0U) {
        CombatCore_Math_0082(node);
    } else if ((flags & 1U) != 0U) {
        CombatCore_Math_0081(node);
    } else if ((flags & 4U) != 0U) {
        CombatCore_Math_0080(node);
    } else if ((flags & 0x40U) != 0U) {
        CombatCore_Step_0079(node);
    } else if ((flags & 0x20U) != 0U) {
        CombatCore_Step_0078(node);
    }
}

void CombatCore_Math_0077(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    void *gs_raw = &gGameState;
    CombatGameStateHead *gs_head = gs_raw;
    u32 pending;

    if (Archive_Leaf_0012() != 0) {
        return;
    }

    pending = ctrl->pending_flags;
    if ((pending & 8U) != 0U) {
        ctrl->state_flags = (ctrl->state_flags & ~1U) | 8U;
        ctrl->pending_flags = pending & ~8U;
        gGameState.state_field_2B4E = gGameState.state_field_2B4C;
        gGameState.state_field_2BD0 &= ~1;
        gs_head->fog_color = ctrl->saved_flag_7C;
        CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 2);
        return;
    }

    if ((pending & 0x10U) != 0U) {
        ctrl->state_flags = (ctrl->state_flags & ~1U) | 0x10U;
        ctrl->pending_flags = pending & ~0x10U;
        gGameState.state_field_28C4 = 0;
        gGameState.state_field_287A = 0x2710;
        gGameState.state_field_2876 = 0;
        Archive_Step_0184(0xA);
        gGameState.state_field_2904 = 0;
        gGameState.state_field_2BBC = 0U;
        gGameState.state_field_2BBD = 0U;
        gGameState.state_field_2BBE = 0U;
        gGameState.state_field_2BC0 = 0xF;
        gGameState.state_field_2BC2 = 0xF;
        CoreObj_Leaf_0002(1);
        Archive_Leaf_0011(0x4000, (s32)((u32)(gs_head->float_08 * 1.0f) & 0xFFFFU), 0, 0, 0U);
        gGameState.state_field_2B4E = gGameState.state_field_2B4C;
        return;
    }

    CoreObj_Leaf_0044(ctrl->state_stack, &ctrl->state_depth, 2);
}

s32 CombatCore_Step_0078(void *node) {
    CombatPauseCtrlNode *ctrl = node;
    u32 pending = ctrl->pending_flags;

    if ((pending & 8U) != 0U || (pending & 0x10U) != 0U) {
        if (CoreObj_Step_0056(0x218A) != NULL) {
            return 1;
        }
        CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
        return 1;
    }
    return 0;
}

s32 CombatCore_Step_0079(void *node) {
    CombatPauseCtrlNode *ctrl = node;

    if ((ctrl->pending_flags & 8U) != 0U) {
        if (CoreObj_Step_0056(0x21A9) != NULL) {
            return 1;
        }
        if (ctrl->child_status != NULL) {
            *ctrl->child_status &= (u8)~0x40U;
        }
        CoreObj_Leaf_0039(ctrl->state_stack, &ctrl->state_depth);
        return 1;
    }
    return 0;
}

s32 CombatCore_Math_0080(void *node) {
    CombatPauseCtrlNode *ctrl = node;

    if ((ctrl->pending_flags & 1U) != 0U) {
        if (CoreObj_Step_0056(0x2192) != NULL) {
            return 1;
        }
        if (CoreObj_Step_0056(0x218A) == NULL) {
            f32 delay_val = 0.0f;

            ObjectNode_CreateChild(node, 0x218A);
            ctrl->state_flags = (ctrl->state_flags & ~4U) | 1U;
            ctrl->pending_flags &= ~1U;
            memcpy(&delay_val, &kFloatConst_0276, sizeof(delay_val));
            Archive_Leaf_0011(0x4000, (s32)((u32)(delay_val * 0.5f) & 0xFFFFU), 0, 0, 0U);
            return 1;
        }
    }
    return 0;
}
