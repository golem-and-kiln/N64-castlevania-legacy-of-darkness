/* Text box pixel buffer, line scrolling, control code parsing, and glyph index mapping. */

#include "game_api.h"
#include "combat/combat_and_hitboxes_core.h"

static const f32 sCursorScaleX = 0.300000012f;
static const f32 sCursorScaleY = 0.0700000003f;

s32 CombatCore_Leaf_0001(void *obj_ptr, void *unused) {
    TextWindowObject *obj = obj_ptr;
    TextWindowState *state = obj->state;
    u8 *buf = obj->pixel_buf;
    u32 row_bytes = (u32)((state->width_chars * 16) / 2);
    u32 total = row_bytes * state->line_count;
    u32 i;

    (void)unused;
    i = ((state->flags & 0x20U) != 0) ? row_bytes : 0U;
    for (; i < total; i++) {
        buf[i] = 0;
    }
    return 1;
}

s32 CombatCore_Leaf_0002(void *obj_ptr) {
    TextWindowObject *obj = obj_ptr;
    TextWindowState *state = obj->state;
    TextLineEntry *lines = obj->lines;
    u8 *buf = obj->pixel_buf;
    u32 row_bytes = (u32)((state->width_chars * 16) / 2);
    u32 total = row_bytes * state->line_count;
    s32 keep_first_line = ((state->flags & 0x20U) != 0);
    u32 dst_idx = keep_first_line ? row_bytes : 0U;
    u32 src_idx = keep_first_line ? (row_bytes * 2U) : row_bytes;
    u32 line_idx;

    while (dst_idx < total) {
        buf[dst_idx] = (src_idx < total) ? buf[src_idx] : 0;
        dst_idx++;
        src_idx++;
    }
    for (line_idx = 0; line_idx < state->line_count; line_idx++) {
        if ((line_idx + 1U) == state->line_count) {
            lines[line_idx].line_width = 0;
        } else if (!keep_first_line || line_idx != 0U) {
            lines[line_idx].line_width = lines[line_idx + 1U].line_width;
        }
    }

    return 1;
}

s32 CombatCore_Math_0003(void *obj_ptr, s32 code) {
    TextWindowObject *obj = obj_ptr;
    TextWindowState *state = obj->state;
    TextParentNode *parent = obj->parent_node;
    u8 *buf = obj->pixel_buf;
    u16 ret_code = (u16)code;
    u8 opcode = (u8)(ret_code >> 8);
    u8 param = (u8)(ret_code & 0xFFU);

    switch (opcode) {
        case 0x02U:
            ret_code = 0;
            state->remaining_lines = 0;
            break;

        case 0xA2U:
            if ((state->flags & 0x80000000U) != 0) {
                state->flags &= ~0x80000000U;
                state->palette_base = 0;
            } else {
                state->flags |= 0x80000000U;
                state->palette_base = 8;
            }
            break;

        case 0xA3U:
            if (param != 0U) {
                f32 scale;
                memcpy(&scale, &gWorkMem_0394, sizeof(scale));
                state->delay_timer = (s16)(u32)((f32)param * scale);
                state->mode = 5;
            } else {
                u32 work_flag;
                state->mode = 6;
                memcpy(&work_flag, &gWorkMem_0494, sizeof(work_flag));
                if ((work_flag == 0U && state->cursor_obj == NULL) ||
                    (state->flags & 0x08000000U) != 0) {
                    TextCursorObject *cursor = ObjectNode_CreateChild(obj, 0x1A8);
                    state->cursor_obj = cursor;
                    cursor->flags |= 4U;
                    cursor->x = parent->pos_x + (f32)((s32)state->width_chars / 2);
                    cursor->y = parent->pos_y - (f32)((state->line_count << 4) + 8);
                    cursor->scale_x = sCursorScaleX;
                    cursor->scale_y = sCursorScaleY;
                    cursor->frame_mode = 8;
                    cursor->active = 1;
                    cursor->render_flags = 0x8000;
                }
            }
            ret_code = 0;
            break;

        case 0xA7U:
            if (param != 0U) {
                state->flags |= 0x20U;
            } else {
                state->flags &= ~0x20U;
            }
            break;

        case 0xAAU: {
            u16 i;
            f32 scale;

            state->cursor_obj = ObjectNode_CreateChild(obj, 0x1A8);
            state->saved_pos |= (u16)(state->cur_line << 8);
            if (param < state->line_count && state->line_count < 6U) {
                state->saved_param = param;
            } else {
                state->saved_param = 0;
            }
            state->choice_count = 0;
            for (i = 0; i < 5U; i++) {
                state->choice_lines[i] = 0;
            }
            memcpy(&scale, &gWorkMem_0394, sizeof(scale));
            if (state->saved_param != 0U) {
                state->delay_timer = (s16)(u32)(5.0f * scale);
            } else {
                state->delay_timer = 1;
            }
            state->mode = 5;
            ret_code = 0;
            break;
        }

        case 0xABU: {
            u32 buf_size = (u32)(state->width_chars << 4) * state->line_count;
            u16 base_offset = (u16)((state->width_chars << 4) * state->cur_line);
            s32 width_limit = (s32)state->width_chars - 1;
            u16 max_x = (width_limit < 17) ? (u16)width_limit : 16U;
            u16 row;

            if (state->choice_count == 0U) {
                state->choice_lines[0] = state->cur_line;
            } else {
                state->choice_lines[state->choice_count - 1U] =
                    (u8)(state->cur_line - state->choice_lines[state->choice_count - 1U]);
                state->choice_lines[state->choice_count] = state->cur_line;
            }
            if ((u8)(state->choice_count + 1U) < 6U) {
                state->choice_count++;
            } else {
                state->choice_count = 4;
            }

            for (row = 0; row < 16U; row++) {
                u16 row_off = (u16)(state->width_chars * row);
                u16 start_nibble = (u16)(row_off + base_offset);
                u16 end_nibble = (u16)(max_x + row_off + base_offset);
                u16 start_byte;
                u16 end_byte;
                u16 byte_idx;

                if ((u32)start_nibble >= buf_size) {
                    start_nibble = (u16)(buf_size - 1U);
                }
                start_byte = (u16)(start_nibble / 2U);

                if ((u32)end_nibble >= buf_size) {
                    end_nibble = (u16)(buf_size - 1U);
                }
                end_byte = (u16)(end_nibble / 2U);

                for (byte_idx = start_byte; byte_idx < end_byte; byte_idx++) {
                    buf[byte_idx] = 0;
                }
            }
            state->cursor_x = 16U;
            ret_code = 0;
            break;
        }

        case 0xACU:
            state->flags |= 0x1000U;
            if (state->choice_count != 0U) {
                state->choice_lines[state->choice_count - 1U] =
                    (u8)((state->cur_line - state->choice_lines[state->choice_count - 1U]) + 1U);
            }
            break;

        case 0xADU: {
            u16 pos = state->text_pos;
            if (state->choice_target == param) {
                u16 target = (u16)(0xAD00U | state->choice_target);
                if (pos != 0U && state->script_u16[pos - 1U] == target) {
                    break;
                }
                while (state->script_u16[pos] != target) {
                    if (state->script_u16[pos] == 0xB500U) {
                        if (CombatCore_Leaf_0018(obj) != 0) {
                            ret_code = 0xFFFFU;
                        }
                        pos = state->text_pos;
                        break;
                    }
                    pos++;
                    state->text_pos = pos;
                }
                state->text_pos = (u16)(pos + 1U);
            } else {
                while (state->script_u16[pos] != 0xAE00U) {
                    if (state->script_u16[pos] == 0xB500U) {
                        if (CombatCore_Leaf_0018(obj) != 0) {
                            ret_code = 0xFFFFU;
                        }
                        break;
                    }
                    pos++;
                    state->text_pos = pos;
                }
            }
            break;
        }

        case 0xAFU: {
            f32 scale;
            state->cur_line++;
            state->cursor_x = 0;
            memcpy(&scale, &gWorkMem_0394, sizeof(scale));
            if (param != 0U) {
                state->delay_timer = (s16)(u32)((f32)param * scale);
            } else {
                state->delay_timer = 1;
            }
            state->mode = 5;
            ret_code = 0;
            state->remaining_lines = 0;
            if (state->cur_line >= state->line_count) {
                state->cur_line = (u8)(state->line_count - 1U);
                state->flags |= 0x400U;
            }
            break;
        }

        case 0xB2U: {
            u32 clear_val = 1;
            void *clear_arg = NULL;
            memcpy(&clear_arg, &clear_val, sizeof(clear_val));
            CombatCore_Leaf_0001(obj, clear_arg);
            state->cursor_x = 0;
            if ((state->flags & 0x20U) != 0) {
                state->cur_line = 1;
            } else {
                state->cur_line = 0;
            }
            break;
        }

        case 0xB5U:
        case 0xFFU:
            state->flags |= 8U;
            state->mode = 4;
            ret_code = 0;
            if (CombatCore_Leaf_0018(obj) != 0) {
                ret_code = 0xFFFFU;
            }
            break;

        case 0xB6U:
            state->cursor_x = 0;
            state->cur_line++;
            if (state->cur_line >= state->line_count) {
                state->cur_line = (u8)(state->line_count - 1U);
                state->flags |= 0x400U;
                ret_code = 0;
            }
            break;

        case 0xB7U: {
            u32 buf_size = (u32)(state->width_chars << 4) * state->line_count;
            u16 base_offset = (u16)((state->width_chars << 4) * state->cur_line);
            s32 width_limit = (s32)state->width_chars - 1;
            u16 end_x_target = (u16)(state->cursor_x + 8U);
            u16 max_x = ((s32)end_x_target < width_limit) ? end_x_target : (u16)width_limit;
            u16 row;

            for (row = 0; row < 16U; row++) {
                u16 row_off = (u16)(state->width_chars * row);
                u16 start_nibble = (u16)(row_off + state->cursor_x + base_offset);
                u16 end_nibble = (u16)(max_x + row_off + base_offset);
                u16 start_byte;
                u16 end_byte;
                u16 byte_idx;
                s32 is_odd;

                if ((u32)start_nibble >= buf_size) {
                    start_nibble = (u16)(buf_size - 1U);
                }
                is_odd = (start_nibble & 1U) != 0;
                start_byte = (u16)(start_nibble / 2U);

                if ((u32)end_nibble >= buf_size) {
                    end_nibble = (u16)(buf_size - 1U);
                }
                end_byte = (u16)((end_nibble / 2U) + 1U);

                for (byte_idx = start_byte; byte_idx < end_byte; byte_idx++) {
                    if (byte_idx == start_byte && is_odd) {
                        buf[byte_idx] &= (u8)~0x0FU;
                    } else {
                        buf[byte_idx] = 0;
                    }
                }
            }
            if ((s32)end_x_target < width_limit) {
                state->cursor_x = end_x_target;
            } else {
                state->cursor_x = (u16)width_limit;
            }
            break;
        }

        default:
            break;
    }

    return ret_code;
}

s32 CombatCore_Step_0004(void *obj_ptr, u16 code) {
    TextWindowObject *obj = obj_ptr;
    TextWindowState *state = obj->state;

    if (code == 0x81U) {
        state->text_pos++;
        return CombatCore_Leaf_0007(state->script_u8[state->text_pos]) & 0xFFFF;
    }
    if (code == 0x82U) {
        state->text_pos++;
        return (CombatCore_Leaf_0005(state->script_u8[state->text_pos]) | 0x1000) & 0xFFFF;
    }
    if (code == 0x83U) {
        state->text_pos++;
        return (CombatCore_Leaf_0006(state->script_u8[state->text_pos]) | 0x2000) & 0xFFFF;
    }
    if (code < 0x81U) {
        return CombatCore_Leaf_0008(code) & 0xFFFF;
    }
    return 0;
}

s32 CombatCore_Leaf_0005(u8 glyph_code) {
    if (glyph_code >= 0xA0U && glyph_code < 0xECU) {
        return (glyph_code - 0xA0U) & 0xFF;
    }
    if (glyph_code == 0x9FU) {
        return 0x4F;
    }
    if (glyph_code == 0xEDU) {
        return 0x4C;
    }
    if (glyph_code == 0xF0U) {
        return 0x4D;
    }
    if (glyph_code == 0xF1U) {
        return 0x4E;
    }
    return 0;
}

s32 CombatCore_Leaf_0006(u8 glyph_code) {
    if (glyph_code >= 0x40U && glyph_code < 0x7FU) {
        return (glyph_code - 0x40U) & 0xFF;
    }
    if (glyph_code >= 0x80U && glyph_code < 0x8EU) {
        return (glyph_code - 0x41U) & 0xFF;
    }
    if (glyph_code == 0x8FU) {
        return 0x4D;
    }
    if (glyph_code == 0x92U) {
        return 0x4E;
    }
    if (glyph_code == 0x93U) {
        return 0x4F;
    }
    return 0;
}
