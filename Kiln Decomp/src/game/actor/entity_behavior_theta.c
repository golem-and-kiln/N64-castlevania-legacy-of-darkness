/*
 * Text box and dialogue glyph rendering actor: manages text box state,
 * 4bpp RLE font glyph decompression, quad vertex setup, and display-list updates.
 */

#include "game_api.h"
#include "actor/entity_behavior_theta.h"

typedef void (*TextBoxDispatchFn)(void *node);

static void TextBox_WritePixelNibble(u8 *tex_buf, u32 byte_idx, u32 odd_nibble, u8 value) {
    if (odd_nibble != 0) {
        tex_buf[byte_idx] |= value & 0xFU;
    } else {
        tex_buf[byte_idx] = (u8)((value & 0xFU) << 4);
    }
}

static void TextBox_AdvanceGlyphCursor(TextBoxState *state, u32 start_x, u32 line_byte_base,
                                       u32 *col, u32 *row, u32 *odd_nibble, u32 *dst_byte_idx) {
    u8 glyph_w = state->glyph_width;

    *col += 1;
    if (*col >= glyph_w) {
        *col = 0;
        if ((glyph_w & 1U) != 0) {
            *odd_nibble += 1;
            if (*odd_nibble >= 2) {
                *odd_nibble = 0;
            }
        }
        *row += 1;
    }
    *odd_nibble += 1;
    *dst_byte_idx = (((state->line_width * (*row)) + (*col) + start_x) >> 1) + line_byte_base;
    if (*odd_nibble >= 2) {
        *odd_nibble = 0;
    }
}

static void TextBox_InvokeNextStateHandler(TextBoxNode *self) {
    s32 slot = self->state_depth * 2;
    u8 fn_idx = self->state_stack[slot + 1];
    void *table_raw = &gStaticData_0420;
    TextBoxDispatchFn const *handlers = table_raw;

    self->state_stack[slot] += 1;
    handlers[fn_idx](self);
}

void ActorCore_Math_0093(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state;
    TextBoxFigure *fig;
    void *parent_fig = NULL;
    s32 use_pool6 = 0;
    s32 idx;

    if ((gWorkMem_0485 == 0xA) || (self->mode == 5)) {
        use_pool6 = 1;
    }

    if (use_pool6 == 0) {
        state = CoreObj_Step_0067(self, 0, 0xA4, 1);
    } else {
        state = CoreObj_Step_0067(self, 6, 0xA4, 1);
    }

    if (state == NULL) {
        self->callback(self);
        return;
    }

    memcpy(&parent_fig, &gStaticData_1628, sizeof(gStaticData_1628));
    fig = CoreObj_Math_0131(4, parent_fig);
    self->figure = fig;
    if (fig == NULL) {
        self->callback(self);
        return;
    }

    state->init_flag_82 = 0;
    state->glyph_color = 0;
    state->phase = 0;
    state->pos_x = 0;
    state->pad_0E = 0;
    state->pos_y = 0;
    state->pad_12 = 0;
    state->pos_z = 0;
    state->pad_16 = 0;
    state->color_7B = 1;
    state->x_offset = 0;

    idx = 0;
    do {
        state->palette_a[idx] = 0;
        state->palette_b[idx] = 0;
        state->arr_60[idx] = 0;
        state->arr_64[idx] = 0;
        state->arr_67[idx] = 0;
        state->arr_6A[idx] = 0;
        idx = (idx + 1) & 0xFF;
    } while (idx < 3);

    state->style_pad_63 = 0;
    fig->flags &= 0x7FFF;
    fig->flags |= (s16)0x8000;
    fig->scale_x = 1.0f;
    fig->scale_y = 1.0f;
    fig->scale_z = 1.0f;
    fig->pos_x = 0.0f;
    fig->pos_y = 0.0f;
    fig->pos_z = 0.0f;
    state->line_width = 0x100;

    if (gWorkMem_0397 == 3) {
        if (state->flags & 2U) {
            state->flags &= ~2U;
        }
    }

    if (self->mode == 1) {
        if (state->flags & 2U) {
            state->flags &= ~2U;
        }
        state->max_lines = 7;
        ActorCore_Leaf_0095(self);
    }
    if (self->mode == 2) {
        state->max_lines = 1;
        state->line_width = 0x40;
        ActorCore_Leaf_0095(self);
    }
    if (self->mode == 3) {
        state->max_lines = 1;
        state->line_width = 0x20;
        ActorCore_Leaf_0095(self);
    }
    if (self->mode == 4) {
        state->max_lines = 1;
        state->line_width = 0x10;
        ActorCore_Leaf_0095(self);
    }
    if (self->mode == 6) {
        if (state->flags & 2U) {
            state->flags &= ~2U;
        }
        state->max_lines = 7;
        ActorCore_Leaf_0095(self);
    }

    CoreObj_Leaf_0039(&self->state_stack, &self->state_depth);
}

void ActorCore_Step_0094(void *node, s32 unused) {
    TextBoxNode *self = node;
    TextBoxFigure *fig = self->figure;
    TextBoxState *state = self->state;
    s32 mode;

    (void)unused;

    fig->flags &= 0x7FFF;
    fig->flags |= (s16)0x8000;

    if ((self->mode == 1) || (self->mode == 6)) {
        if (state->max_lines >= 8) {
            state->max_lines = 7;
        }
        if (state->flags & 2U) {
            state->flags &= ~2U;
        }
    }

    if (state->init_done != 0) {
        ActorCore_Step_0105(self, 0, 0);
    }

    state->line_width = 0x100;
    if (self->mode == 2) {
        state->line_width = 0x40;
    }
    if (self->mode == 3) {
        state->line_width = 0x20;
    }
    if (self->mode == 4) {
        state->line_width = 0x10;
    }

    if (state->line_count != 0) {
        if (gWorkMem_0397 == 3) {
            if (state->flags & 2U) {
                state->flags &= ~2U;
            }
        }

        mode = self->mode;
        if ((mode != 1) && (mode != 2) && (mode != 3) && (mode != 4) && (mode != 6)) {
            if (state->init_done != 0) {
                if (state->saved_max_lines < state->max_lines) {
                    state->max_lines = state->saved_max_lines;
                }
                if (state->saved_flag2 != 0) {
                    state->flags |= 2U;
                }
                state->phase = 1;
                state->flags &= 0xEFFFFFFFU;
                CoreObj_Leaf_0039(&self->state_stack, &self->state_depth);
                return;
            }

            if (state->flags & 2U) {
                state->saved_flag2 = 1;
            }
            state->saved_max_lines = state->max_lines;
            if (ActorCore_Leaf_0095(self) != 0) {
                return;
            }
        }

        state->phase = 1;
        state->flags &= 0xEFFFFFFFU;
        CoreObj_Leaf_0039(&self->state_stack, &self->state_depth);
    } else if (state->flags & 4U) {
        self->callback(self);
    }
}

s32 ActorCore_Leaf_0095(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    u8 use_pool6 = 0;
    s32 pool;
    s32 tex_pool;
    s32 line_bytes;
    s32 gfx_size;
    void *gfx_alloc;

    if ((gWorkMem_0485 == 0xA) || (self->mode == 5)) {
        use_pool6 = 1;
    }

    pool = (use_pool6 == 0) ? 0 : 6;
    if (CoreObj_Step_0067(self, pool, state->max_lines * 0xE, 2) == NULL) {
        self->callback(self);
        return 1;
    }

    line_bytes = ((s32)state->line_width * 0x10) / 2;
    if ((use_pool6 == 0) || (gWorkMem_0397 == 3)) {
        tex_pool = 0;
    } else {
        tex_pool = 6;
    }
    if (CoreObj_Step_0067(self, tex_pool, line_bytes * state->max_lines, 3) == NULL) {
        self->callback(self);
        return 1;
    }

    if (CoreObj_Step_0067(self, pool, 0x100, 8) == NULL) {
        self->callback(self);
        return 1;
    }

    if (CoreObj_Step_0067(self, pool, state->max_lines * 4 * 0x10, 6) == NULL) {
        self->callback(self);
        return 1;
    }

    if (state->flags & 2U) {
        gfx_size = (state->max_lines * 0x88) + (line_bytes * state->max_lines) + (state->max_lines << 6) + 0x78;
    } else {
        gfx_size = (state->max_lines * 0x80) + (line_bytes * state->max_lines) + (state->max_lines << 6) + 0x68;
    }
    gfx_alloc = CoreObj_Step_0068(self, (u32)pool, gfx_size, 7);
    if (gfx_alloc == NULL) {
        self->callback(self);
        return 1;
    }
    state->gfx_slots = gfx_alloc;

    if (state->flags & 0x200U) {
        if (CoreObj_Step_0067(self, pool, 0x20, 0xD) == NULL) {
            self->callback(self);
            return 1;
        }
    }

    return 0;
}

void ActorCore_Math_0096(void *node, s32 unused) {
    TextBoxNode *self = node;
    TextBoxFigure *fig = self->figure;
    TextBoxState *state = self->state;
    u32 flags;
    s32 has_text;

    (void)unused;

    fig->flags &= 0x7FFF;
    fig->flags |= (s16)0x8000;

    if (state->init_done != 0) {
        ActorCore_Step_0105(self, 0, 0);
    }

    flags = state->flags;
    if (flags & 1U) {
        has_text = (state->text_u16 != NULL);
    } else {
        has_text = (state->text_u8 != NULL);
    }

    if (has_text) {
        if (flags & 0x100U) {
            TextBoxChildNode *child = ObjectNode_CreateChild(self, 0x186);

            state->child = child;
            child->state = 1;
            child->pos_x = (f32)(state->pos_x + 0xA0);
            child->pos_y = (f32)(0x82 - state->pos_y);
            child->param_58 = state->child_param_98;
            child->param_5C = state->child_param_9C;
            child->param_48 = state->child_param_A0;
            flags = state->flags;
        }

        state->phase = 2;
        if (!(flags & 0x10000000U)) {
            if (fig->flags >= 0) {
                fig->flags |= (s16)0x8000;
            }
        }
        CoreObj_Leaf_0039(&self->state_stack, &self->state_depth);
    }
}

void *ActorCore_Math_0097(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    TextBoxFigure *fig = self->figure;
    TextBoxChildNode *child = state->child;
    u32 flags = state->flags;

    if (!(flags & 0x10000000U)) {
        if (fig->flags >= 0) {
            fig->flags |= (s16)0x8000;
        }
        flags = state->flags;
    }

    if ((flags & 0x100U) && (child != NULL)) {
        TextBoxFigure *child_fig = child->figure;

        if (child_fig == NULL) {
            return NULL;
        }
        child_fig->pos_z = (f32)(state->pos_z - 1);
        flags = state->flags;
    }

    if (flags & 0x2000U) {
        if (CombatCore_Step_0012(self) != 0) {
            CombatCore_Leaf_0013(self);
            CombatCore_Leaf_0014(self);
            state->flags = 0;
            state->phase = 0;
            fig->flags &= 0x7FFF;
            fig->flags |= (s16)0x8000;
            CoreObj_Leaf_0044(&self->state_stack, &self->state_depth, 1);
            TextBox_InvokeNextStateHandler(self);
            return NULL;
        }
        self->callback(self);
        return NULL;
    }

    if (!(flags & 0x100U) || (child->ready_flag == 2)) {
        if (flags & 0x40U) {
            fig->flags &= 0x7FFF;
            fig->flags |= (s16)0x8000;
        } else {
            fig->flags &= 0x7FFF;
        }

        fig->flags |= 0x200;
        fig->flags2 |= 0x1080;
        fig->pos_x = (f32)(state->pos_x + state->x_offset);
        fig->pos_y = (f32)state->pos_y;
        fig->rot_x = 0;
        fig->rot_y = 0;
        fig->rot_z = 0;
        fig->pos_z = (f32)state->pos_z;

        CombatCore_Leaf_0013(self);
        CombatCore_Leaf_0014(self);
        state->phase = 3;

        if (!(state->flags & 0x10000000U)) {
            if (fig->flags >= 0) {
                fig->flags |= (s16)0x8000;
            }
        }
        CoreObj_Leaf_0039(&self->state_stack, &self->state_depth);
    }

    return NULL;
}

void *ActorCore_Math_0098(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    TextGlyphQuad *glyphs = self->glyphs;
    TextBoxChildNode *child = state->child;
    TextBoxFigure *fig = self->figure;
    u32 flags;

    if (state->flags & 0x40000000U) {
        fig->scale_x = state->scale_x;
        fig->scale_y = state->scale_y;
    }

    if (state->flags & 0x80000U) {
        CombatCore_Math_0016(self);
    }

    if (state->phase == 5) {
        u16 timer = state->wait_timer;

        if (timer > 0) {
            timer = (u16)(timer - 1);
            state->wait_timer = timer;
        }
        if (timer == 0) {
            state->wait_timer = 0;
            state->phase = 3;
        }
    }

    flags = state->flags;
    if (flags & 0x2000U) {
        if (CombatCore_Step_0012(self) != 0) {
            CombatCore_Leaf_0013(self);
            CombatCore_Leaf_0014(self);
            state->flags = 0;
            state->phase = 0;
            fig->flags &= 0x7FFF;
            fig->flags |= (s16)0x8000;
            CoreObj_Leaf_0044(&self->state_stack, &self->state_depth, 1);
            TextBox_InvokeNextStateHandler(self);
            return NULL;
        }
        self->callback(self);
        return NULL;
    }

    if ((flags & 0x100U) && (flags & 8U) && !(flags & 0x200000U)) {
        UiMenu_Leaf_0008(child, (f32)(state->pos_x + 0xA0), (f32)(0x82 - state->pos_y));
    }

    if (state->flags & 0x100000U) {
        s32 idx;

        state->flags &= 0xFFEFFFFFU;
        for (idx = 0; idx < (s32)state->max_lines; idx = (idx + 1) & 0xFF) {
            glyphs[idx].color = state->glyph_color;
        }
    }

    if (state->flags & 0x40000U) {
        CombatCore_Leaf_0019(self);
    }
    if (state->flags & 0x10U) {
        CombatCore_Step_0015(self);
    }
    if (state->flags & 0x1000U) {
        CombatCore_Leaf_0011(self);
    }

    if (state->flags & 0x40U) {
        fig->flags &= 0x7FFF;
        fig->flags |= (s16)0x8000;
    } else {
        fig->flags &= 0x7FFF;
    }

    if (state->phase == 3) {
        while (ActorCore_Step_0099(self) != 0) {
        }
    }

    flags = state->flags;
    if ((flags & 0x100U) && (flags & 0x80U)) {
        CombatCore_Math_0009(self);
    }

    if (state->flags & 0x04000000U) {
        u8 on_frames = state->blink_on_frames;
        u8 next_timer = (u8)(state->blink_timer + 1);

        state->blink_timer = next_timer;
        if (on_frames >= next_timer) {
            fig->flags &= 0x7FFF;
            fig->flags |= (s16)0x8000;
        } else if ((on_frames + state->blink_off_frames) >= (s32)next_timer) {
            fig->flags &= 0x7FFF;
        } else {
            state->blink_timer = 0;
        }
    }

    if (state->flags & 4U) {
        self->callback(self);
        return NULL;
    }

    ActorCore_Step_0104(self, 0, 0);
    ActorCore_Math_0106(self, 0, 0, 0);

    if (!(state->flags & 0x10000000U)) {
        if (fig->flags >= 0) {
            fig->flags |= (s16)0x8000;
        }
    }

    fig->dl_phys_addr = (u32)osVirtualToPhysical(state->gfx_slots->frame_buf[gWorkMem_0400]);
    return NULL;
}

s32 ActorCore_Step_0099(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    s32 step_idx = 0;
    s32 limit;

    if (CombatCore_Step_0010(self) == 0) {
        return 0;
    }

    limit = (state->remaining_lines != 0) ? state->remaining_lines : state->line_count;
    if (limit > 0) {
        do {
            u16 cmd = ActorCore_Step_0100(self);

            if (cmd != 0) {
                if (cmd == 2) {
                    return 0;
                }
                state->remaining_lines = (u8)(limit - step_idx);
                return CombatCore_Math_0003(self, (s32)cmd);
            }

            ActorCore_Leaf_0102(self);
            step_idx = (step_idx + 1) & 0xFF;
        } while (step_idx < limit);
    }

    state->remaining_lines = 0;
    return 0;
}

u16 ActorCore_Step_0100(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    void *offset_raw = &gStaticData_0418;
    const u16 *glyph_offsets = offset_raw;
    s32 hi;
    s32 lo;
    s32 res;

    if (state->flags & 1U) {
        u16 *text_u16 = state->text_u16;

        hi = 0xB6;
        lo = 0;
        if (text_u16 != NULL) {
            u16 ch = text_u16[state->text_cursor];
            hi = (ch >> 8) & 0xFF;
            lo = ch & 0xFF;
        }
        if (hi >= 0xA0) {
            state->text_cursor += 1;
            return (u16)((hi << 8) | lo);
        }
    } else {
        u8 *text_u8 = state->text_u8;
        u8 ch = 0;
        s32 code;

        if (text_u8 != NULL) {
            ch = text_u8[state->text_cursor];
        }
        if (ch == 0) {
            u16 ret = 0;

            state->phase = 4;
            if (CombatCore_Leaf_0018(self) != 0) {
                ret = 0xB800U;
            }
            return ret;
        }

        code = CombatCore_Step_0004(self, ch);
        hi = (code >> 8) & 0xFF;
        lo = code & 0xFF;
        if (code == 0) {
            hi = 0xB7;
            lo = 0;
        }
        if (hi >= 0xA0) {
            state->text_cursor += 1;
            return (u16)((hi << 8) | lo);
        }
    }

    state->glyph_offset = glyph_offsets[lo];
    res = ActorCore_Leaf_0101(self, &gWorkMem_0379);
    if (res != 0) {
        return (u16)res;
    }
    return 0;
}

s32 ActorCore_Leaf_0101(void *node, void *font_data) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    TextGlyphQuad *glyphs = self->glyphs;
    const u8 *font = font_data;
    u32 offset = (u32)(state->glyph_offset + 1) & 0xFFFFU;
    u8 header = font[offset];
    u8 width = (u8)(0x10 - (header >> 4));
    u8 height;
    u16 next_x;
    u8 pixel_count;

    state->glyph_width = width;
    if (width == 0) {
        width = 0x10;
        state->glyph_width = 0x10;
    }

    next_x = (u16)(state->line_cursor_x + width);
    state->line_cursor_x = next_x;
    if (next_x >= (state->line_width - 1)) {
        u8 next_line = (u8)(state->cur_line + 1);

        state->line_cursor_x = 0;
        state->cur_line = next_line;
        if (next_line >= state->max_lines) {
            state->cur_line = (u8)(state->max_lines - 1);
            if (!(state->flags & 0x400U)) {
                state->flags |= 0x400U;
            }
            return 2;
        }
        return 1;
    }

    height = (u8)(0x10 - (header & 0xFU));
    state->glyph_height = height;
    if (height == 0) {
        state->glyph_height = 0x10;
    }

    state->text_cursor += 1;
    glyphs[state->cur_line].u1 = (s16)state->line_cursor_x;

    pixel_count = (u8)(state->glyph_width * state->glyph_height);
    state->glyph_bitmap = &font[(offset + 1) & 0xFFFFU];
    state->glyph_pixel_count = pixel_count;
    if (pixel_count == 0) {
        state->glyph_pixel_count = 0xFF;
    }
    return 0;
}

s32 ActorCore_Leaf_0102(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    u8 *tex_buf = self->tex_buf;
    u32 pixel_idx = 1;
    u32 line_stride;
    u32 line_byte_base;
    u32 max_buf_bytes;
    u32 total_pixels;
    u32 start_x;
    u32 dst_byte_idx;
    u32 odd_nibble = 0;
    u32 col = 0;
    u32 row = 0;
    s32 src_byte_idx = 0;
    u32 src_nibble_idx = 0;
    u32 prev_nibble = 0xFF;

    if (!(state->flags & 8U)) {
        state->flags |= 8U;
    }

    line_stride = (u32)(((s32)state->line_width * 0x10) / 2);
    line_byte_base = line_stride * state->cur_line;
    max_buf_bytes = line_stride * state->max_lines;
    total_pixels = (u32)state->glyph_width * 0x10U;
    if (total_pixels == 0) {
        total_pixels = 0xFF;
    }

    start_x = (u32)(state->line_cursor_x - state->glyph_width);
    dst_byte_idx = (start_x >> 1) + line_byte_base;
    if (start_x & 1U) {
        odd_nibble = 1;
    }

    while (pixel_idx <= total_pixels) {
        u8 active_pixels = state->glyph_pixel_count;
        u32 cur_nibble;

        if (src_nibble_idx >= 2) {
            src_nibble_idx = 0;
            src_byte_idx += 1;
        }

        if (pixel_idx <= active_pixels) {
            if (src_nibble_idx != 0) {
                cur_nibble = state->glyph_bitmap[src_byte_idx] & 0xFU;
            } else {
                cur_nibble = (state->glyph_bitmap[src_byte_idx] >> 4) & 0xFU;
            }
        } else {
            cur_nibble = 0;
        }

        if (prev_nibble == cur_nibble) {
            u32 run_raw;
            u32 run_len;
            u32 run_i = 0;

            if (src_nibble_idx != 0) {
                run_raw = (state->glyph_bitmap[src_byte_idx + 1] >> 4) & 0xFU;
            } else {
                run_raw = state->glyph_bitmap[src_byte_idx] & 0xFU;
            }
            src_nibble_idx += 1;
            run_len = (run_raw == 0) ? 0xFU : (run_raw - 1);

            while (run_i < run_len) {
                pixel_idx += 1;
                if (dst_byte_idx >= max_buf_bytes) {
                    dst_byte_idx = max_buf_bytes - 1;
                }
                TextBox_WritePixelNibble(tex_buf, dst_byte_idx, odd_nibble,
                                         (u8)(cur_nibble + state->palette_base));
                TextBox_AdvanceGlyphCursor(state, start_x, line_byte_base,
                                           &col, &row, &odd_nibble, &dst_byte_idx);
                run_i += 1;
                if (pixel_idx > total_pixels) {
                    return 0;
                }
            }

            prev_nibble = 0xFF;
            if (src_nibble_idx >= 2) {
                src_nibble_idx = 0;
                src_byte_idx += 1;
            }
        } else {
            if (pixel_idx > total_pixels) {
                return 0;
            }

            prev_nibble = cur_nibble;
            if (dst_byte_idx >= max_buf_bytes) {
                dst_byte_idx = max_buf_bytes - 1;
            }
            TextBox_WritePixelNibble(tex_buf, dst_byte_idx, odd_nibble,
                                     (u8)(cur_nibble + state->palette_base));
            pixel_idx += 1;
            TextBox_AdvanceGlyphCursor(state, start_x, line_byte_base,
                                       &col, &row, &odd_nibble, &dst_byte_idx);
        }

        src_nibble_idx += 1;
    }

    return 0;
}

s32 ActorCore_Leaf_0103(void *node) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    TextGlyphQuad *glyphs = self->glyphs;
    TextBoxVertex *verts = self->vertices;
    s32 line_idx = 0;

    while (line_idx < state->max_lines) {
        TextGlyphQuad *g = &glyphs[line_idx];
        s32 vtx_base = line_idx * 4;
        s16 y_step = (s16)(line_idx * 0x10);
        s16 x_left = (s16)(g->u0 + g->x_offset);
        s16 x_right = (s16)(g->u1 + g->x_offset);
        s16 y_top = (s16)((-g->v0 - y_step) + g->y_offset);
        s16 y_bot = (s16)((-g->v1 - y_step) + g->y_offset);
        s16 tex_u0 = (s16)(g->u0 << 6);
        s16 tex_v0 = (s16)(g->v0 << 6);
        s16 tex_u1 = (s16)(g->u1 << 6);
        s16 tex_v1 = (s16)(g->v1 << 6);
        s16 quad_x[4];
        s16 quad_y[4];
        s16 quad_u[4];
        s16 quad_v[4];
        s32 corner;

        quad_x[0] = x_left;  quad_y[0] = y_top; quad_u[0] = tex_u0; quad_v[0] = tex_v0;
        quad_x[1] = x_right; quad_y[1] = y_top; quad_u[1] = tex_u1; quad_v[1] = tex_v0;
        quad_x[2] = x_right; quad_y[2] = y_bot; quad_u[2] = tex_u1; quad_v[2] = tex_v1;
        quad_x[3] = x_left;  quad_y[3] = y_bot; quad_u[3] = tex_u0; quad_v[3] = tex_v1;

        for (corner = 0; corner < 4; corner++) {
            TextBoxVertex *v = &verts[(vtx_base + corner) & 0xFF];

            v->x = quad_x[corner];
            v->y = quad_y[corner];
            v->z = 0;
            v->flag = 0;
            v->u = quad_u[corner];
            v->v = quad_v[corner];
            v->r = 0xFF;
            v->g = 0xFF;
            v->b = 0xFF;
            v->a = 0;
        }

        line_idx = (line_idx + 1) & 0xFF;
    }

    return 1;
}

void ActorCore_Step_0104(void *node, s32 unused1, s32 unused2) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;

    (void)unused1;
    (void)unused2;

    state->tex_buf = self->tex_buf;
    state->flags |= 0x20000000U;
    ActorCore_Step_0105(self, 0, 0);
}

void ActorCore_Step_0105(void *node, s32 unused1, s32 unused2) {
    TextBoxNode *self = node;
    TextBoxState *state = self->state;
    u8 *dst_base = state->gfx_slots->frame_buf[gWorkMem_0400];
    s32 max_lines = state->max_lines;
    s32 copy_size = (((s32)state->line_width * 0x10) / 2) * max_lines;

    (void)unused1;
    (void)unused2;

    if (state->flags & 2U) {
        CoreObj_Leaf_0011(self->tex_buf, dst_base + (max_lines * 0x88) + 0x78, (u32)copy_size);
    } else {
        CoreObj_Leaf_0011(self->tex_buf, dst_base + (max_lines * 0x80) + 0x68, (u32)copy_size);
    }
}
