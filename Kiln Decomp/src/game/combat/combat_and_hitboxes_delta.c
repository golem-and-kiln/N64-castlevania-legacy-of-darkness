/* Combat menu dialogs, input edge polling, and UI window setup/teardown. */

#include <string.h>
#include "game_api.h"
#include "combat/combat_and_hitboxes_delta.h"

static void combat_set_gfx_seg(CombatUiNode *node, u32 seg_addr) {
    node->gfx_data = NULL;
    memcpy(&node->gfx_data, &seg_addr, sizeof(seg_addr));
}

static CombatUiNode *combat_init_ui_node(CombatUiNode *node, u32 seg_addr, f32 x, f32 y, s32 add_type_flag) {
    node->flags |= 0x80U;
    node->render_layer = 0xC6;
    combat_set_gfx_seg(node, seg_addr);
    node->scale_x = 1.0f;
    node->scale_y = 1.0f;
    node->scale_z = 1.0f;
    node->pos_x = x;
    node->pos_y = y;
    node->pos_z = 0.0f;
    if (add_type_flag != 0) {
        node->type_flags |= 0x200U;
    }
    return node;
}

static void combat_attach_callback(void *node, void (*fn)(void *, s32, s32)) {
    void *cb_ptr = NULL;

    memcpy(&cb_ptr, &fn, sizeof(cb_ptr));
    CoreObj_Leaf_0115(node, cb_ptr, 0, 0);
}

static void combat_add_node_offset(CombatUiNode *node, f32 base_x, f32 base_y, f32 base_z, const CombatIntVec3 *delta) {
    node->pos_x += base_x + (f32)delta->x;
    node->pos_y += base_y + (f32)delta->y;
    node->pos_z += base_z + (f32)delta->z;
}

s32 CombatCore_Math_0081(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    u32 pending = obj->pending_flags;
    u32 active;

    if (CoreObj_Step_0056(0x218A) != NULL) {
        return 1;
    }

    if ((pending & 4U) != 0U) {
        if (CoreObj_Step_0056(0x2192) == NULL) {
            CombatChildObj *child = ObjectNode_CreateChild(obj, 0x2192);
            s32 delay_ticks = (s32)((u32)(kFloatConst_0276 * 2.0f) & 0xFFFFU);

            child->child_state = 1;
            active = obj->active_flags & ~1U;
            obj->active_flags = active;
            obj->pending_flags &= ~4U;
            obj->active_flags = active | 4U;
            Archive_Leaf_0011(0x4000, delay_ticks, 0, 0, 0);
            gGameState.state_field_2BD0 |= 1;
            return 1;
        }
        return 0;
    }

    if ((pending & 8U) != 0U) {
        if (CoreObj_Step_0056(0x218A) != NULL) {
            return 1;
        }
        obj->owner_panel->active_flag ^= 1U;
        CoreObj_Leaf_0039(obj->step_state, &obj->state_depth);
        return 1;
    }

    if ((pending & 0x10U) != 0U) {
        if (CoreObj_Step_0056(0x218A) != NULL) {
            return 1;
        }
        CoreObj_Leaf_0039(obj->step_state, &obj->state_depth);
        return 1;
    }

    return 0;
}

s32 CombatCore_Math_0082(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    u32 pending = obj->pending_flags;
    u32 active;

    if ((pending & 1U) != 0U) {
        if (CoreObj_Step_0056(0x218A) == NULL) {
            CombatChildObj *textbox_owner;

            ObjectNode_CreateChild(obj, 0x218A);
            active = obj->active_flags & ~8U;
            obj->active_flags = active;
            obj->pending_flags &= ~1U;
            obj->active_flags = active | 1U;
            textbox_owner = CoreObj_Step_0056(0x219F);
            if ((textbox_owner != NULL) && (textbox_owner->textbox_handle != NULL)) {
                CombatCore_Leaf_0032(textbox_owner->textbox_handle, 0);
            }
            gGameState.state_field_2908 |= 0x04000000;
            obj->owner_panel->active_flag ^= 1U;
            return 1;
        }
        return 0;
    }

    if ((pending & 0x40U) != 0U) {
        if (CoreObj_Step_0056(0x21A9) == NULL) {
            ObjectNode_CreateChild(obj, 0x21A9);
            active = obj->active_flags & ~8U;
            obj->active_flags = active;
            obj->pending_flags &= ~0x40U;
            obj->active_flags = active | 0x40U;
            gGameState.state_field_2908 |= 0x04000000;
            gGameState.state_field_2BD0 |= 1;
        }
    } else if (((pending & 0x20U) != 0U) && (CoreObj_Step_0056(0x2015) == NULL)) {
        ObjectNode_CreateChild(obj, 0x2015);
        obj->pending_flags &= ~0x20U;
        active = obj->active_flags & ~8U;
        obj->active_flags = active;
        obj->active_flags = active | 0x20U;
        if (Archive_Leaf_0012() == 0) {
            s32 delay_ticks = (s32)((u32)(kFloatConst_0276 * 0.5f) & 0xFFFFU);
            Archive_Leaf_0011(0x4000, delay_ticks, 0, 0, 0);
        }
        gGameState.state_field_2BD0 |= 1;
    }

    return 0;
}

s32 CombatCore_Leaf_0083(s32 mask) {
    u32 buttons = 0;
    u32 prev_stick = 0;
    u32 last_tick = 0;
    u32 cur_tick = (u16)gGameState.state_field_052C;

    memcpy(&last_tick, &gStaticData_0425, sizeof(last_tick));
    if (last_tick != cur_tick) {
        u32 stick_dir = 0;
        u32 stick_edge;

        if (gGameState.state_field_053C >= 0x29) {
            stick_dir = 0x800U;
        }
        if (gGameState.state_field_053C < -0x28) {
            stick_dir |= 0x400U;
        }
        if (gGameState.state_field_053A >= 0x29) {
            stick_dir |= 0x100U;
        }
        if (gGameState.state_field_053A < -0x28) {
            stick_dir |= 0x200U;
        }

        memcpy(&prev_stick, &gStaticData_0424, sizeof(prev_stick));
        stick_edge = (prev_stick ^ stick_dir) & stick_dir;
        memcpy(&gStaticData_0424, &stick_dir, sizeof(stick_dir));

        if ((stick_dir & 0xF00U) != 0U) {
            buttons = ((u32)gGameState.state_field_0538 & ~0xF00U) | stick_edge;
        } else {
            buttons = (u32)gGameState.state_field_0538 | stick_edge;
        }

        memcpy(&gStaticData_0423, &buttons, sizeof(buttons));
        memcpy(&gStaticData_0425, &cur_tick, sizeof(cur_tick));
    } else {
        memcpy(&buttons, &gStaticData_0423, sizeof(buttons));
    }

    return (s32)buttons & mask;
}

s32 CombatCore_Leaf_0084(void) {
    CombatWorkObj *work = NULL;

    memcpy(&work, &gWorkMem_0457, sizeof(gWorkMem_0457));
    return work->text_handle;
}

s32 CombatCore_Math_0085(void *obj_ptr, s16 str_idx, f32 x, f32 y, s16 flag) {
    CombatMenuObject *obj = obj_ptr;
    void *raw_labels = &gStaticData_0444;
    CombatLabelEntry *labels = raw_labels;
    s32 result = 0;

    if (obj->display_root == NULL) {
        return 0;
    }

    CombatCore_Leaf_0022(obj, labels[str_idx].text, 0, x, y, 0x10U, 1U);
    if (flag != 0) {
        CombatCore_Leaf_0037(obj, (s32)(flag & 0xFF));
    }

    memcpy(&result, &obj->display_root, sizeof(result));
    return result;
}

s32 CombatCore_Step_0086(void *obj_ptr, s16 str_idx) {
    CombatMenuObject *obj = obj_ptr;
    void *raw_labels = &gStaticData_0444;
    CombatLabelEntry *labels = raw_labels;
    s32 result = 0;

    CombatCore_Leaf_0025(obj, labels[str_idx].text);
    memcpy(&result, &obj->display_root, sizeof(result));
    return result;
}

s32 CombatCore_Math_0087(s32 item_id) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;
    CombatMenuItem *menu_item;
    void *text_ptr;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    if (CombatCore_Leaf_0043(handle_ptr) != 0) {
        CombatCore_Leaf_0039(handle_ptr);
        return 0;
    }

    if (UiMenu_Leaf_0057(item_id, 1) < 0) {
        s32 duration = (s32)((u32)(kFloatConst_0276 * 2.0f) & 0xFFFFU);

        text_ptr = CombatCore_Leaf_0038(&gStaticData_0426, 0);
        CombatCore_Leaf_0021(handle_ptr, text_ptr, 2, -120.0f, -50.0f, 0xCU, 2U);
        CombatCore_Leaf_0034(handle_ptr, 220.0f, 24.0f);
        CombatCore_Leaf_0042(handle_ptr, duration, 1);
        return -1;
    }

    menu_item = UiMenu_Leaf_0051(item_id);
    text_ptr = CombatCore_Leaf_0038(&gStaticData_0447, (s32)menu_item->text_index);

    if (item_id == 1) {
        CombatCore_Leaf_0021(handle_ptr, text_ptr, 2, -120.0f, -20.0f, 4U, 4U);
    } else {
        s16 counter = 0;

        memcpy(&counter, &gWorkMem_0488, sizeof(counter));
        if ((item_id == 0xC) && (counter >= 3)) {
            counter = 2;
            memcpy(&gWorkMem_0488, &counter, sizeof(counter));
        } else {
            s32 duration = (s32)((u32)(kFloatConst_0276 * 2.0f) & 0xFFFFU);

            CombatCore_Leaf_0021(handle_ptr, text_ptr, 2, -120.0f, -70.0f, 0xCU, 1U);
            CombatCore_Leaf_0034(handle_ptr, 150.0f, 2.0f);
            CombatCore_Leaf_0035(handle_ptr, 1.0f);
            CombatCore_Leaf_0042(handle_ptr, duration, 1);
        }
    }

    return handle;
}

s32 CombatCore_Math_0088(u16 entry_idx) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;
    s16 bank_idx = 0;
    void *raw_banks = &gStaticData_0449;
    const u32 *bank_table = raw_banks;
    void *bank_ptr = NULL;
    void *text_ptr;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    if (CombatCore_Leaf_0043(handle_ptr) != 0) {
        CombatCore_Leaf_0039(handle_ptr);
        return 0;
    }

    memcpy(&bank_idx, &gWorkMem_0445, sizeof(bank_idx));
    memcpy(&bank_ptr, &bank_table[bank_idx], sizeof(bank_table[bank_idx]));
    text_ptr = CombatCore_Leaf_0038(bank_ptr, (s32)entry_idx);
    CombatCore_Leaf_0021(handle_ptr, text_ptr, 3, -120.0f, -20.0f, 8U, 4U);
    return handle;
}

s32 CombatCore_Step_0089(void) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    CombatCore_Leaf_0024(handle_ptr, &gStaticData_0448);
    return handle;
}

s32 CombatCore_Step_0090(void) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    switch (CombatCore_Leaf_0043(handle_ptr)) {
        case COMBAT_TEXT_STATE_4:
            return 0;
        case COMBAT_TEXT_STATE_6:
            return 2;
        default:
            return 1;
    }
}

s32 CombatCore_Step_0091(void) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    return CombatCore_Leaf_0027(handle_ptr);
}

s32 CombatCore_Step_0092(void) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    return CombatCore_Leaf_0036(handle_ptr);
}

s32 CombatCore_Step_0093(u8 flag) {
    s32 handle = CombatCore_Leaf_0084();
    void *handle_ptr = NULL;

    memcpy(&handle_ptr, &handle, sizeof(handle));
    return CombatCore_Leaf_0040(handle_ptr, (s32)flag);
}

void CombatCore_Math_0094(s32 unused) {
    u32 flags;
    void *player_ptr = NULL;
    CombatPlayerState *player_state = NULL;

    (void)unused;
    flags = (u32)gGameState.state_field_2908 & ~0x40U;
    gGameState.state_field_2908 = (s32)flags;
    flags &= ~8U;
    gGameState.state_field_2908 = (s32)flags;
    flags &= ~0x10U;
    gGameState.state_field_2908 = (s32)flags;

    memcpy(&player_ptr, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
    PlayerCore_Leaf_0089(player_ptr, 0);

    memcpy(&player_state, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    player_state->timer_f0 = (s16)(u32)(kFloatConst_0276 * gStaticData_1310);
}

void *CombatCore_Leaf_0095(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 fn_idx;
    void *raw_table = &gStaticData_0429;
    const u32 *fn_table = raw_table;
    CombatStepFn step_fn = NULL;

    obj->state_depth = depth;
    obj->step_state[depth * 2] += 1U;
    fn_idx = obj->step_state[depth * 2 + 1];
    memcpy(&step_fn, &fn_table[fn_idx], sizeof(fn_table[fn_idx]));
    step_fn(obj);
    obj->state_depth -= 1;
    return NULL;
}

void CombatCore_Leaf_0096(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    CombatMenuLayout *layout = CoreObj_Step_0067(obj, 0, 0x60U, 1);

    switch (obj->mode) {
        case COMBAT_WINDOW_MODE_2:
        case COMBAT_WINDOW_MODE_3: {
            s16 active = 0;

            memcpy(&active, &gWorkMem_0402, sizeof(active));
            if (active != 0) {
                obj->mode = 1;
            } else {
                obj->owner_panel = ObjectNode_CreateChild(obj, 0x188);
            }
            break;
        }
        default:
            break;
    }

    layout->offset_x = obj->pos_x;
    layout->offset_y = -obj->pos_y;
    CoreObj_Leaf_0039(obj->step_state, &obj->state_depth);
}

void CombatCore_Math_0097(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    CombatMenuLayout *layout = obj->layout;
    void *root_node = NULL;
    CombatUiNode *node;

    if ((obj->mode == 2) || (obj->mode == 3)) {
        CombatPanelInfo *panel_info = obj->owner_panel->panel_info;

        if (CoreObj_Step_0056(0x188) != NULL) {
            panel_info = obj->owner_panel->panel_info;
            panel_info->flags_1A |= 2U;
        }
        panel_info->flags_1A |= 0x80U;

        if (obj->mode == 2) {
            layout->cols = 6U;
            layout->rows = 6U;
            layout->scale_x = 1.0f;
            layout->scale_y = 0.5f;
        } else {
            layout->cols = 8U;
            layout->rows = 8U;
            layout->scale_x = 1.0f;
            layout->scale_y = 1.0f;
            obj->mode = 2;
        }

        layout->panel_data = panel_info->data_14;
        layout->aligned_width = (s16)((((s32)(u32)(obj->width_58 + 24.0f + 7.0f)) >> 3) * 8);
        layout->aligned_height = (s16)((((s32)(u32)(obj->height_5C + 24.0f + 7.0f)) >> 3) * 8);

        {
            u8 cols = layout->cols;
            u8 rows = layout->rows;
            s16 stride = (s16)(((((rows * 8) + ((cols * 0x48 - 0x48) * (rows - 1))) + 0x7F) >> 4) * 0x10);
            s16 alloc_size;

            layout->dl_stride = stride;
            alloc_size = (s16)((((u32)(stride + (cols * rows * 0x10) + 0xF)) >> 4) * 0x10);
            layout->alloc_size = alloc_size;
            layout->dl_set = CoreObj_Step_0068(obj, 0U, (u16)alloc_size, 4);
        }

        {
            CombatDlCmd *cmd = layout->dl_set->lists[gGameState.state_field_002C];
            cmd->w0 = 0xDF000000U;
            cmd->w1 = 0U;
            cmd = layout->dl_set->lists[gGameState.state_field_002E];
            cmd->w0 = 0xDF000000U;
            cmd->w1 = 0U;
            if (gGameState.state_field_0024 == 3) {
                cmd = layout->dl_set->lists[gGameState.state_field_0030];
                cmd->w0 = 0xDF000000U;
                cmd->w1 = 0U;
            }
        }
    }

    memcpy(&root_node, &gStaticData_1628, sizeof(gStaticData_1628));
    node = combat_init_ui_node(CoreObj_Math_0131(4, root_node), CVL_SEG06_OFF_009BC0, -160.0f, 120.0f, 1);
    obj->display_root = node;
    layout->frame_tl = node;

    layout->frame_tr = combat_init_ui_node(CoreObj_Math_0131(4, layout->frame_tl), CVL_SEG06_OFF_009DC0, -160.0f, 120.0f, 1);
    layout->frame_bl = combat_init_ui_node(CoreObj_Math_0131(4, layout->frame_tr), CVL_SEG06_OFF_009CC0, -160.0f, 120.0f, 1);
    layout->frame_br = combat_init_ui_node(CoreObj_Math_0131(4, layout->frame_bl), CVL_SEG06_OFF_009EC0, -160.0f, 120.0f, 1);

    node = combat_init_ui_node(CoreObj_Math_0132(4, obj->display_root), CVL_SEG06_OFF_00A5C0, 0.0f, 0.0f, 0);
    layout->bg_panel = node;
    node->flags |= 0x800U;
    node->color_rgba = (s32)0xA0A0A060U;
    node->pos_x = (f32)(node->pos_x - 19.0);
    node->pos_y = (f32)(node->pos_y + 17.0);
    node->pos_z = -1.0f;
    node->scale_x = gStaticData_1311;
    node->scale_y = 0.5f;
    node->scale_z = gStaticData_1311;

    layout->edge_top = combat_init_ui_node(CoreObj_Math_0132(4, obj->display_root), CVL_SEG06_OFF_009FC0, 0.0f, 0.0f, 1);
    layout->edge_left = combat_init_ui_node(CoreObj_Math_0132(4, layout->frame_tl), CVL_SEG06_OFF_00A0C0, 0.0f, 0.0f, 1);
    layout->edge_right = combat_init_ui_node(CoreObj_Math_0132(4, layout->frame_bl), CVL_SEG06_OFF_00A1C0, 0.0f, 0.0f, 1);
    layout->edge_bottom = combat_init_ui_node(CoreObj_Math_0132(4, layout->frame_tr), CVL_SEG06_OFF_00A2C0, 0.0f, 0.0f, 1);

    node = combat_init_ui_node(CoreObj_Math_0132(4, layout->frame_bl), CVL_SEG06_OFF_00A3C0, 0.0f, 0.0f, 1);
    layout->accent = node;
    node->flags |= 0x800U;
    node->scale_z = gStaticData_1312;
    node->scale_y = node->scale_z;
    node->scale_x = node->scale_z;
    node->color_rgba = -0xB0;

    if (obj->mode == 2) {
        node = combat_init_ui_node(CoreObj_Math_0131(4, obj->display_root), 0U, -160.0f, 120.0f, 0);
        layout->grid_node = node;
        node->gfx_data = layout->dl_set;
        node->pos_z = 0.0f;
        node->pos_y = 0.0f;
        node->pos_x = 0.0f;
        node->scale_z = 1.0f;
        node->scale_y = 1.0f;
        node->scale_x = 1.0f;
        combat_attach_callback(node, CoreObj_Leaf_0138);
    }

    combat_attach_callback(obj->display_root, CoreObj_Leaf_0136);
    CoreObj_Leaf_0039(obj->step_state, &obj->state_depth);
}

void CombatCore_Leaf_0098(void *obj_ptr) {
    CombatMenuObject *obj = obj_ptr;
    CombatMenuLayout *layout = obj->layout;
    void *raw_offsets = &gStaticData_0427;
    const CombatIntVec3 *offsets = raw_offsets;

    combat_add_node_offset(layout->frame_tl, layout->offset_x, layout->offset_y, layout->offset_z, &offsets[0]);
    combat_add_node_offset(layout->frame_tr, layout->offset_x, layout->offset_y, layout->offset_z, &offsets[1]);
    combat_add_node_offset(layout->frame_bl, layout->offset_x, layout->offset_y, layout->offset_z, &offsets[2]);
    combat_add_node_offset(layout->frame_br, layout->offset_x, layout->offset_y, layout->offset_z, &offsets[3]);

    combat_add_node_offset(layout->edge_top, 0.0f, 0.0f, 0.0f, &offsets[4]);
    layout->edge_top->scale_x = 0.0f;

    combat_add_node_offset(layout->edge_left, 0.0f, 0.0f, 0.0f, &offsets[5]);
    layout->edge_left->scale_y = 0.0f;

    combat_add_node_offset(layout->edge_right, 0.0f, 0.0f, 0.0f, &offsets[6]);
    layout->edge_right->scale_y = 0.0f;

    combat_add_node_offset(layout->edge_bottom, 0.0f, 0.0f, 0.0f, &offsets[7]);
    layout->edge_bottom->scale_x = 0.0f;

    combat_add_node_offset(layout->accent, 0.0f, 0.0f, 0.0f, &offsets[8]);

    combat_attach_callback(obj->display_root, CoreObj_Leaf_0138);
    obj->timer_4C = 0;
    CoreObj_Leaf_0039(obj->step_state, &obj->state_depth);
}
