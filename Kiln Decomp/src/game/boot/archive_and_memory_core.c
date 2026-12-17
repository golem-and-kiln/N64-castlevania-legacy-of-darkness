/*
 * Animation step/frame interpolation, screen fade display-list emission,
 * and object state-machine transition helpers in the boot core segment.
 */

#include "game_api.h"
#include "boot/archive_and_memory_core.h"

static void Archive_InitAnimStep(void *ctrl_ptr, void *node_ptr, u8 mode, f32 rate, u16 mode_flag) {
    ArchiveAnimCtrl *ctrl = ctrl_ptr;
    ArchiveFigNode *node = node_ptr;
    void *table_raw = gWorkMem_0426;
    u8 **bank_table = table_raw;
    void *header_raw = bank_table[node->bank_index] + (node->anim_offset & 0xFFFFFFU);
    ArchiveAnimHeader *header = header_raw;

    CoreMath_Leaf_0202(ctrl_ptr, mode, rate);
    ctrl->state_08 = 0;
    ctrl->flags |= 0x2U;
    ctrl->frame_ctrl = header->frame_info | mode_flag;
}

static void Archive_AdvanceSubStep(ArchiveAnimCtrl *ctrl) {
    if (ctrl->step_cur < ctrl->step_max) {
        ctrl->step_cur++;
    } else {
        ctrl->step_cur = 1;
    }
}

static void Archive_AdvanceObjectStateIf(void *obj_ptr, u8 expected_state) {
    CvlObjectNode *obj = obj_ptr;

    if (obj->state_stack[obj->state_depth * 2] == expected_state) {
        Archive_Leaf_0015(obj_ptr);
    }
}

static void Archive_AdvanceObjectStateAddr(s32 obj_addr) {
    u8 *bytes = NULL;

    memcpy(&bytes, &obj_addr, sizeof(bytes));
    CoreObj_Leaf_0039(bytes + 8, bytes + 0xE);
}

static void Archive_FadeAndAdvanceObjectState(s32 obj_addr, s32 duration) {
    Archive_Leaf_0011(-0x8000, duration, 0, 0, 0);
    Archive_AdvanceObjectStateAddr(obj_addr);
}

void Archive_Step_0001(void *ctrl_ptr, void *node_ptr, u8 mode, f32 rate) {
    Archive_InitAnimStep(ctrl_ptr, node_ptr, mode, rate, 0x6000U);
}

void Archive_Step_0002(void *ctrl_ptr, void *node_ptr, u8 mode, f32 rate) {
    Archive_InitAnimStep(ctrl_ptr, node_ptr, mode, rate, 0x4000U);
}

s32 Archive_Step_0003(void *ctrl_ptr, void *node_ptr) {
    Archive_AdvanceSubStep(ctrl_ptr);
    return Archive_Math_0006(ctrl_ptr, node_ptr);
}

void Archive_Step_0004(void *ctrl_ptr, s32 unused) {
    (void)unused;
    Archive_AdvanceSubStep(ctrl_ptr);
    Archive_Step_0005(ctrl_ptr, NULL, 0);
}

s32 Archive_Step_0005(void *ctrl_ptr, void *node_ptr, s32 mask) {
    ArchiveFigNode *node = node_ptr;
    u16 filtered_mask = (u16)(mask & 0xFFFF);
    s32 result = 0;

    while (node != NULL) {
        if ((filtered_mask == 0) || (node->flags & filtered_mask)) {
            result = Archive_Math_0006(ctrl_ptr, node);
        }
        if (result == 0x8000) {
            break;
        }
        if (node->first_child != NULL) {
            Archive_Step_0005(ctrl_ptr, node->first_child, filtered_mask);
        }
        if (node->type_id & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
    return result;
}

s32 Archive_Math_0006(void *ctrl_ptr, void *node_ptr) {
    ArchiveAnimCtrl *ctrl = ctrl_ptr;
    ArchiveFigNode *node = node_ptr;
    f64 inv_step_max = 1.0 / (f64)ctrl->step_max;
    f32 progress = (f32)(inv_step_max * (f64)ctrl->step_cur);
    s32 result;

    if ((f64)progress >= 1.0) {
        u16 frame_ctrl;
        s32 frame_limit;

        progress = 0.0f;
        node->frame_index++;
        node->frame_accum++;
        frame_ctrl = ctrl->frame_ctrl;
        if (frame_ctrl & 0x2000U) {
            frame_limit = (s32)(frame_ctrl & ~0x6000U) - 1;
            if ((s32)node->frame_index >= frame_limit) {
                node->frame_accum = 0;
                node->frame_index = 0;
            }
            result = (s32)node->frame_index;
        } else {
            frame_limit = (s32)(frame_ctrl & ~0x4000U) - 1;
            if ((s32)node->frame_index >= frame_limit) {
                result = 0x8000;
            } else {
                result = (s32)node->frame_index;
            }
        }
    } else {
        result = (s32)node->frame_index;
    }

    if (ctrl->flags & 0x2U) {
        u32 blend_weight = (u32)(s32)((1.0 - (f64)progress) * 255.0);
        s32 blend_arg = (s32)((node->anim_data & ~0xFFU) | (blend_weight & 0xFFU));

        CoreMath_Leaf_0187(node_ptr, 0, blend_arg);
    }

    return result;
}

void Archive_Leaf_0007(s16 value) {
    void *raw = &gWorkMem_0411;
    s16 *target = raw;

    *target = value;
}

void Archive_Leaf_0008(s16 flags) {
    gGameState.state_field_008E |= flags;
}

void Archive_Leaf_0009(s16 flags) {
    gGameState.state_field_008E &= ~flags;
}

void Archive_Leaf_0010(s8 red, s8 green, s8 blue) {
    gGameState.state_field_0090 = (u8)red;
    gGameState.state_field_0091 = (u8)green;
    gGameState.state_field_0092 = (u8)blue;
}

void Archive_Leaf_0011(s16 flags, s32 duration, s32 red, s32 green, u8 blue) {
    u16 clamped_duration = (u16)(duration & 0xFFFF);

    gGameState.state_field_008E = flags;
    gGameState.state_field_0096 = (s16)clamped_duration;
    if ((u16)flags & 0x8000U) {
        gGameState.state_field_0094 = 1;
    } else {
        gGameState.state_field_0094 = (s16)(clamped_duration - 1U);
    }
    gGameState.state_field_0090 = (u8)(red & 0xFF);
    gGameState.state_field_0091 = (u8)(green & 0xFF);
    gGameState.state_field_0092 = blue;
}

s32 Archive_Leaf_0012(void) {
    s16 fade_flags = gGameState.state_field_008E;

    if (fade_flags != 0) {
        if ((fade_flags & 0x8000) &&
            ((u16)gGameState.state_field_0096 == (u16)gGameState.state_field_0094)) {
            return 0;
        }
        return (s32)((u16)fade_flags & 0xC000U);
    }
    return 0;
}

void Archive_Leaf_0013(void) {
    s16 fade_flags = gGameState.state_field_008E;
    u16 fade_cur = (u16)gGameState.state_field_0094;

    if ((fade_flags != 0) && (fade_cur != 0)) {
        u16 fade_max = (u16)gGameState.state_field_0096;
        f32 ratio = (f32)fade_cur / (f32)fade_max;
        void *head_slot_raw = gWorkMem_0059;
        ArchiveGfxCmd **head_slot = head_slot_raw;
        ArchiveGfxCmd *cmd;
        u32 color_word;
        void *dl_ptr;

        if ((u16)fade_flags & 0x8000U) {
            if (fade_cur < fade_max) {
                gGameState.state_field_0094 = (s16)(fade_cur + 1U);
            }
        } else {
            u16 next_cur = fade_cur - 1U;
            gGameState.state_field_0094 = (s16)next_cur;
            if (next_cur == 0) {
                gGameState.state_field_008E = 0;
            }
        }

        gGameState.state_field_0093 = (u8)(s32)((f64)ratio * 255.999999);
        color_word = ((u32)gGameState.state_field_0090 << 24) |
                     ((u32)gGameState.state_field_0091 << 16) |
                     ((u32)gGameState.state_field_0092 << 8) |
                     (u32)gGameState.state_field_0093;

        cmd = (*head_slot)++;
        if (fade_flags & 1) {
            cmd->w0 = 0xF8000000U;
            cmd->w1 = color_word;
            dl_ptr = gStaticData_0015;
        } else {
            cmd->w0 = 0xFA000000U;
            cmd->w1 = color_word;
            dl_ptr = gStaticData_0014;
        }

        cmd = (*head_slot)++;
        cmd->w0 = 0xDE000000U;
        memcpy(&cmd->w1, &dl_ptr, sizeof(cmd->w1));

        cmd = (*head_slot)++;
        cmd->w0 = (((u32)gGameState.state_field_0054 & 0x3FFU) << 14) |
                  0xF6000000U |
                  (((u32)gGameState.state_field_0056 & 0x3FFU) * 4U);
        cmd->w1 = (((u32)gGameState.state_field_0050 & 0x3FFU) << 14) |
                  (((u32)gGameState.state_field_0052 & 0x3FFU) * 4U);
    }
}

void Archive_Leaf_0014(s32 unused) {
    (void)unused;
}

void Archive_Leaf_0015(void *obj_ptr) {
    CvlObjectNode *obj = obj_ptr;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void Archive_Leaf_0016(void *obj_ptr) {
    Archive_AdvanceObjectStateIf(obj_ptr, 2);
}

void Archive_Leaf_0017(void *obj_ptr) {
    Archive_AdvanceObjectStateIf(obj_ptr, 3);
}

void Archive_Leaf_0018(void *obj_ptr) {
    Archive_AdvanceObjectStateIf(obj_ptr, 4);
}

void Archive_Leaf_0019(void *obj_ptr) {
    Archive_AdvanceObjectStateIf(obj_ptr, 5);
}

void Archive_Leaf_0020(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 9);
}

void Archive_Leaf_0021(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 0xF);
}

void Archive_Leaf_0022(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 0x15);
}

void Archive_Leaf_0023(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 0x1E);
}

void Archive_Leaf_0024(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 0x2D);
}

void Archive_Leaf_0025(s32 obj_addr) {
    Archive_FadeAndAdvanceObjectState(obj_addr, 0x3C);
}

void Archive_Leaf_0026(s32 obj_addr) {
    if (Archive_Leaf_0012() == 0) {
        Archive_AdvanceObjectStateAddr(obj_addr);
    }
}
