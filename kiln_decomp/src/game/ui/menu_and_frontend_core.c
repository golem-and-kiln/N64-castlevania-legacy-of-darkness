/* Nine-slice menu window animation, resizing, and display-list builder. */

#include "game_api.h"
#include "ui/menu_and_frontend_core.h"

#define UI_MENU_MODE_SCISSORED_BOX  2
#define UI_MENU_MODE_OVERLAY_BOX    4

#define UI_MENU_STATE_IDLE          0U
#define UI_MENU_STATE_OPEN          2U
#define UI_MENU_STATE_CLOSING_3     3U
#define UI_MENU_STATE_CLOSING_4     4U
#define UI_MENU_STATE_CALLBACK      5U
#define UI_MENU_STATE_DONE_CLOSE    6U
#define UI_MENU_STATE_DONE_OPEN     7U
#define UI_MENU_STATE_CLOSING_8     8U
#define UI_MENU_STATE_HIDDEN        9U

#define UI_MENU_FLAG_MOVE_DOWN      0x0001U
#define UI_MENU_FLAG_MOVE_UP        0x0002U
#define UI_MENU_FLAG_MOVE_RIGHT     0x0004U
#define UI_MENU_FLAG_MOVE_LEFT      0x0008U
#define UI_MENU_FLAG_MOVE_MASK      0x000FU

#define UI_MENU_FLAG_GROW_RIGHT     0x0100U
#define UI_MENU_FLAG_SHRINK_RIGHT   0x0200U
#define UI_MENU_FLAG_GROW_DOWN      0x0400U
#define UI_MENU_FLAG_SHRINK_DOWN    0x0800U
#define UI_MENU_FLAG_RESIZE_MASK    0x0F00U

#define UI_MENU_SCREEN_HALF_W       160.0
#define UI_MENU_SCREEN_HALF_H       120.0
#define UI_MENU_CENTER_SCALE_X      0.00390625
#define UI_MENU_CENTER_SCALE_Y      50.0
#define UI_MENU_OWNER_OBJ_ID        0x188

static const UiMenuGfxCmd sMenuBoxDlPrologue[14] = {
    { 0xE7000000U, 0x00000000U },
    { 0xE3000A01U, 0x00000000U },
    { 0xE200001CU, 0x00504240U },
    { 0xE3001801U, 0x000000C0U },
    { 0xD9F0F9FFU, 0x00000000U },
    { 0xD9FFFFFFU, 0x00220004U },
    { 0xE3000F00U, 0x00000000U },
    { 0xE3000D01U, 0x00000000U },
    { 0xE3001001U, 0x00000000U },
    { 0xE3001A01U, 0x00000020U },
    { 0xD7000002U, 0x80008000U },
    { 0xFC11B823U, 0xFF73FFFFU },
    { 0xFA000000U, 0xFFFFFFFFU },
    { 0xE3001201U, 0x00000000U },
};

static s32 UiMenu_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

static void UiMenu_StepBoxGeometry(UiMenuNode *obj, UiMenuBox *box, f32 dir) {
    void *raw_dims = &gStaticData_0428;
    const s32 *base_dims = raw_dims;
    f32 step_scale_x = dir * ((obj->target_w / (f32)base_dims[0]) / obj->duration);
    f32 step_scale_y = dir * ((obj->target_h / (f32)base_dims[1]) / obj->duration);
    f32 step_x = dir * (obj->target_w / obj->duration);
    f32 step_y = dir * (obj->target_h / obj->duration);
    f64 center_step_x = (f64)dir * (((f64)obj->target_w * UI_MENU_CENTER_SCALE_X) / (f64)obj->duration);
    f64 center_step_y = (f64)dir * (((f64)obj->target_h / UI_MENU_CENTER_SCALE_Y) / (f64)obj->duration);

    box->edge_top->scale_x += step_scale_x;
    box->edge_bottom->scale_x += step_scale_x;
    box->edge_left->scale_y += step_scale_y;
    box->edge_right->scale_y += step_scale_y;
    box->corner_tr->pos.x += step_x;
    box->corner_br->pos.x += step_x;
    box->corner_bl->pos.y -= step_y;
    box->corner_br->pos.y -= step_y;
    box->center->scale_x = (f32)((f64)box->center->scale_x + center_step_x);
    box->center->scale_y = (f32)((f64)box->center->scale_y + center_step_y);
}

static void UiMenu_ShiftBoxCorners(UiMenuNode *obj, UiMenuBox *box, f32 delta_x, f32 delta_y, f32 anchor_delta) {
    box->corner_tl->pos.x += delta_x;
    box->corner_bl->pos.x += delta_x;
    box->corner_tr->pos.x += delta_x;
    box->corner_br->pos.x += delta_x;
    box->corner_tl->pos.y += delta_y;
    box->corner_bl->pos.y += delta_y;
    box->corner_tr->pos.y += delta_y;
    box->corner_br->pos.y += delta_y;
    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        box->text_anchor->pos.x += delta_x;
        box->text_anchor->pos.y += anchor_delta;
    }
}

void UiMenu_Math_0001(void *node) {
    UiMenuNode *obj = node;
    UiMenuBox *box = obj->box;
    u32 total_frames;

    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        box->owner_tag = obj->owner_node->info->tag;
    }
    UiMenu_StepBoxGeometry(obj, box, 1.0f);

    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        u32 total_w_frames = (u32)obj->duration;
        u32 total_h_frames = (u32)obj->duration;
        box->cur_w = (u16)(u32)((f32)obj->elapsed * (obj->target_w / (f32)total_w_frames));
        box->cur_h = (u16)(u32)((f32)obj->elapsed * (obj->target_h / (f32)total_h_frames));
    }

    if (obj->state == UI_MENU_STATE_CALLBACK) {
        obj->callback(obj);
    }

    total_frames = (u32)obj->duration;
    obj->elapsed++;
    if (obj->elapsed >= total_frames) {
        box->cur_w = (u16)(u32)obj->target_w;
        box->cur_h = (u16)(u32)obj->target_h;
        obj->state = UI_MENU_STATE_OPEN;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        UiMenu_Math_0009(obj);
    }
}

void UiMenu_Step_0002(void *node) {
    UiMenuNode *obj = node;
    u32 flags = obj->pending_flags;

    if (flags & UI_MENU_FLAG_MOVE_MASK) {
        UiMenu_Leaf_0006(obj, obj->step_x);
        flags = obj->pending_flags;
    }
    if (flags & UI_MENU_FLAG_RESIZE_MASK) {
        UiMenu_Leaf_0005(obj, obj->step_x);
    }

    switch (obj->state) {
        case UI_MENU_STATE_CLOSING_3:
            if (CoreObj_Step_0056(UI_MENU_OWNER_OBJ_ID) != NULL) {
                obj->owner_node->info->flags |= 1U;
            }
            return;
        case UI_MENU_STATE_CLOSING_4:
            obj->elapsed = 0U;
            if ((obj->mode == UI_MENU_MODE_SCISSORED_BOX) && (CoreObj_Step_0056(UI_MENU_OWNER_OBJ_ID) != NULL)) {
                obj->owner_node->info->flags |= 1U;
            }
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
            return;
        case UI_MENU_STATE_CLOSING_8:
            obj->elapsed = 0U;
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
            return;
        case UI_MENU_STATE_CALLBACK:
            obj->callback(obj);
            return;
        default:
            if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
                UiMenu_Math_0009(obj);
            }
            break;
    }
}

void UiMenu_Math_0003(void *node) {
    UiMenuNode *obj = node;
    UiMenuBox *box = obj->box;
    u32 total_frames;

    switch (obj->state) {
        case UI_MENU_STATE_CLOSING_3:
        case UI_MENU_STATE_CLOSING_4:
        case UI_MENU_STATE_CLOSING_8:
            UiMenu_StepBoxGeometry(obj, box, -1.0f);
            if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
                u32 total_w_frames = (u32)obj->duration;
                u32 remaining_w = total_w_frames - obj->elapsed;
                u32 total_h_frames = (u32)obj->duration;
                u32 remaining_h = total_h_frames - obj->elapsed;
                box->cur_w = (u16)(u32)((f32)remaining_w * (obj->target_w / (f32)total_w_frames));
                box->cur_h = (u16)(u32)((f32)remaining_h * (obj->target_h / (f32)total_h_frames));
            }
            break;
        case UI_MENU_STATE_DONE_CLOSE:
            obj->state = UI_MENU_STATE_IDLE;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
            return;
        case UI_MENU_STATE_DONE_OPEN:
            obj->state = UI_MENU_STATE_OPEN;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
            return;
        case UI_MENU_STATE_CALLBACK:
        default:
            break;
    }

    total_frames = (u32)obj->duration;
    obj->elapsed++;
    if (obj->elapsed >= total_frames) {
        if (obj->mode == UI_MENU_MODE_OVERLAY_BOX) {
            obj->state = UI_MENU_STATE_HIDDEN;
            box->corner_tl->flags |= CVL_FLAG_HIGH_BIT16;
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    if (obj->state == UI_MENU_STATE_CALLBACK) {
        obj->callback(obj);
    }

    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        UiMenu_Math_0009(obj);
    }
}

void UiMenu_Leaf_0004(void *node) {
    UiMenuNode *obj = node;

    if (((obj->mode != UI_MENU_MODE_OVERLAY_BOX) || (obj->state != UI_MENU_STATE_HIDDEN)) &&
        ((obj->mode != UI_MENU_MODE_SCISSORED_BOX) || (CoreObj_Step_0056(UI_MENU_OWNER_OBJ_ID) == NULL))) {
        obj->callback(obj);
    }
}

static void UiMenu_ResizeVertical(UiMenuNode *obj, UiMenuBox *box, const s32 *base_dims, f32 delta) {
    f32 scale_y = (obj->target_h + delta) / (f32)base_dims[1];

    box->edge_left->scale_y = scale_y;
    box->edge_right->scale_y = scale_y;
    box->corner_bl->pos.y -= delta;
    box->corner_br->pos.y -= delta;
    box->center->scale_y = (f32)(((f64)(obj->target_h + delta) / UI_MENU_CENTER_SCALE_Y) + 0.5);
    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        box->cur_h = (u16)(u32)(obj->target_h + delta);
    }
    obj->target_h += delta;
}

static void UiMenu_ResizeHorizontal(UiMenuNode *obj, UiMenuBox *box, const s32 *base_dims, f32 delta) {
    f32 scale_x = (obj->target_w - delta) / (f32)base_dims[0];

    box->edge_top->scale_x = scale_x;
    box->edge_bottom->scale_x = scale_x;
    box->corner_tr->pos.x += delta;
    box->corner_br->pos.x += delta;
    box->center->scale_x = (f32)(((f64)(obj->target_w + delta) * UI_MENU_CENTER_SCALE_X) + 0.1);
    if (obj->mode == UI_MENU_MODE_SCISSORED_BOX) {
        box->cur_w = (u16)(u32)(obj->target_w + delta);
    }
    obj->target_w += delta;
}

s32 UiMenu_Leaf_0005(void *node, f32 step) {
    UiMenuNode *obj = node;
    UiMenuBox *box = obj->box;
    void *raw_dims = &gStaticData_0428;
    const s32 *base_dims = raw_dims;
    u32 flags = obj->pending_flags;

    if (flags & UI_MENU_FLAG_SHRINK_DOWN) {
        UiMenu_ResizeVertical(obj, box, base_dims, -step);
    }
    if (flags & UI_MENU_FLAG_SHRINK_RIGHT) {
        UiMenu_ResizeHorizontal(obj, box, base_dims, -step);
    }
    if (flags & UI_MENU_FLAG_GROW_DOWN) {
        UiMenu_ResizeVertical(obj, box, base_dims, step);
    }
    if (flags & UI_MENU_FLAG_GROW_RIGHT) {
        UiMenu_ResizeHorizontal(obj, box, base_dims, step);
    }

    obj->pending_flags &= ~UI_MENU_FLAG_RESIZE_MASK;
    obj->step_x = 0.0f;
    obj->step_y = 0.0f;
    return 0;
}

s32 UiMenu_Leaf_0006(void *node, f32 step) {
    UiMenuNode *obj = node;
    UiMenuBox *box = obj->box;
    u32 flags = obj->pending_flags;

    if (flags & UI_MENU_FLAG_MOVE_DOWN) {
        UiMenu_ShiftBoxCorners(obj, box, 0.0f, obj->step_y, step);
        box->anchor_x += step;
    }
    if (flags & UI_MENU_FLAG_MOVE_UP) {
        UiMenu_ShiftBoxCorners(obj, box, 0.0f, -obj->step_y, -step);
        box->anchor_x -= step;
    }
    if (flags & UI_MENU_FLAG_MOVE_RIGHT) {
        UiMenu_ShiftBoxCorners(obj, box, step, 0.0f, 0.0f);
        box->anchor_y -= step;
    }
    if (flags & UI_MENU_FLAG_MOVE_LEFT) {
        UiMenu_ShiftBoxCorners(obj, box, -step, 0.0f, 0.0f);
        box->anchor_y += step;
    }

    obj->pending_flags &= ~UI_MENU_FLAG_MOVE_MASK;
    obj->step_x = 0.0f;
    obj->step_y = 0.0f;
    return 0;
}

s32 UiMenu_Leaf_0007(void *node) {
    UiMenuNode *obj = node;
    s32 total_frames = (s32)obj->duration;

    if (obj->elapsed == 0U) {
        obj->state = UI_MENU_STATE_DONE_OPEN;
        return 0;
    }
    obj->elapsed = (u32)(total_frames - (s32)obj->elapsed);
    obj->state = UI_MENU_STATE_DONE_CLOSE;
    return 0;
}

s32 UiMenu_Leaf_0008(void *node, f32 x, f32 y) {
    UiMenuNode *obj = node;

    if (obj->state >= UI_MENU_STATE_OPEN) {
        UiMenuBox *box = obj->box;
        void *raw_offsets = &gStaticData_0427;
        const UiMenuPartOffset *offsets = raw_offsets;

        box->anchor_x = x;
        box->anchor_y = -y;
        box->corner_tl->pos.x = (f32)((f64)offsets[0].x + ((f64)x - UI_MENU_SCREEN_HALF_W));
        box->corner_bl->pos.x = (f32)((f64)offsets[1].x + ((f64)box->anchor_x - UI_MENU_SCREEN_HALF_W));
        box->corner_tr->pos.x = (f32)((f64)obj->target_w + (((f64)box->anchor_x - UI_MENU_SCREEN_HALF_W) + (f64)offsets[2].x));
        box->corner_br->pos.x = (f32)((f64)obj->target_w + (((f64)box->anchor_x - UI_MENU_SCREEN_HALF_W) + (f64)offsets[3].x));
        box->corner_tl->pos.y = (f32)((f64)offsets[0].y + ((f64)box->anchor_y + UI_MENU_SCREEN_HALF_H));
        box->corner_bl->pos.y = (f32)((((f64)box->anchor_y + UI_MENU_SCREEN_HALF_H) + (f64)offsets[1].y) - (f64)obj->target_h);
        box->corner_tr->pos.y = (f32)((f64)offsets[2].y + ((f64)box->anchor_y + UI_MENU_SCREEN_HALF_H));
        box->corner_br->pos.y = (f32)((((f64)box->anchor_y + UI_MENU_SCREEN_HALF_H) + (f64)offsets[3].y) - (f64)obj->target_h);
        box->edge_top->pos.x = (f32)offsets[4].x;
        box->edge_top->pos.y = (f32)offsets[4].y;
        box->edge_left->pos.x = (f32)offsets[5].x;
        box->edge_left->pos.y = (f32)offsets[5].y;
        box->edge_right->pos.x = (f32)offsets[6].x;
        box->edge_right->pos.y = (f32)offsets[6].y;
        box->edge_bottom->pos.x = (f32)offsets[7].x;
        box->edge_bottom->pos.y = (f32)offsets[7].y;
        box->extra_part->pos.x = (f32)offsets[8].x;
        box->extra_part->pos.y = (f32)offsets[8].y;
        box->center->pos.x = -18.0f;
        box->center->pos.y = 16.0f;
    }
    return 0;
}

void * UiMenu_Math_0009(void *node) {
    UiMenuNode *obj = node;
    UiMenuBox *box = obj->box;
    void *raw_frame_idx = &gWorkMem_0400;
    const s16 *frame_idx_ptr = raw_frame_idx;
    void *raw_offsets = &gStaticData_0427;
    const UiMenuPartOffset *offsets = raw_offsets;
    void *dl_base = obj->dl_table->ptrs[*frame_idx_ptr];
    u8 *dl_bytes = dl_base;
    void *dl_sub = &dl_bytes[box->dl_offset];
    UiMenuGfxCmd *cmd = dl_base;
    UiMenuGfxCmd *end_dl;
    s32 abs_left_x = UiMenu_AbsS32(offsets[5].x);
    s32 abs_right_x = UiMenu_AbsS32(offsets[6].x);
    s32 abs_top_y = UiMenu_AbsS32(offsets[4].y);
    s32 abs_bottom_y = UiMenu_AbsS32(offsets[7].y);
    u16 scissor_x;
    u16 scissor_y;
    f32 tl_x;
    f32 tl_y;
    s32 i;

    box->box_w = (s16)((abs_right_x / 2) + (s32)box->cur_w + abs_left_x);
    box->box_h = (s16)(abs_bottom_y + (s32)box->cur_h + abs_top_y + 1);
    box->text_anchor->pos.x = (f32)offsets[5].x + (box->corner_tl->pos.x + (f32)(box->box_w / 2));
    box->text_anchor->pos.y = (f32)offsets[4].y + (box->corner_tl->pos.y - (f32)(box->box_h / 2));
    box->text_anchor->pos.z = 0.0f;

    scissor_x = (u16)(((s32)box->text_anchor->pos.x - (box->box_w / 2)) + 160);
    scissor_y = (u16)((-(s32)box->text_anchor->pos.y - (box->box_h / 2)) + 120);

    tl_x = box->corner_tl->pos.x;
    if ((f64)(tl_x - (f32)(s32)tl_x) > 0.0) {
        scissor_x = (u16)(scissor_x + 1U);
    }
    tl_y = box->corner_tl->pos.y;
    if ((f64)(tl_y - (f32)(s32)tl_y) > 0.0) {
        scissor_y = (u16)(scissor_y + 1U);
    }

    UiMenu_Math_0010(obj, scissor_x, scissor_y);

    for (i = 0; i < 14; i++) {
        cmd[i] = sMenuBoxDlPrologue[i];
    }

    end_dl = UiMenu_Leaf_0011(obj, &cmd[14], dl_sub);
    end_dl->w0 = 0xDF000000U;
    end_dl->w1 = 0x00000000U;
    return end_dl;
}
