/* Text glyph mapping, text box state machine, fade/scroll, and cursor helpers. */

#include "game_api.h"
#include "combat/combat_and_hitboxes_alpha.h"

/* Release an active selection cursor and reset its status byte. */
static void Combat_ReleaseCursor(CombatTextState *state, CombatCursorObj *cursor) {
    u8 status = *cursor->status_flags & (u8)~1U;

    *cursor->status_flags = status | 1U;
    state->cursor_obj = NULL;
    state->cursor_state = 0;
    state->flags &= ~0x1000U;
}

/* Complete closing the text box window and notify the exit handler or cursor. */
static void Combat_FinishWindowClose(CombatTextBoxObj *obj, CombatTextState *state,
                                    CombatCursorObj *cursor) {
    u32 flags;

    state->window_obj = NULL;
    flags = state->flags & ~(0x100U | 0x80U | 0x200000U);
    state->flags = flags;
    if (flags & 0x80000U) {
        CombatCore_Leaf_0017(obj);
    } else if ((flags & 0x1000U) && (cursor != NULL)) {
        Combat_ReleaseCursor(state, cursor);
    }
    state->phase = 4;
}

/* Compute an 8-bit fade step from a window target distance and speed. */
static u8 Combat_ComputeFadeRate(f32 speed, f32 target) {
    u8 rate;

    if ((speed == 0.0f) || (target == 0.0f)) {
        return 0x10;
    }
    rate = (u8)(u32)(target / speed);
    return (rate == 0) ? 1 : rate;
}

/* Clear bit 0x04000000 and reset auxiliary bytes while applying extra_flags. */
static void Combat_ResetFadeFlags(CombatTextState *state, u32 extra_flags) {
    if (state->flags & 0x04000000U) {
        state->flags = (state->flags & ~(0x04000000U | 0x40U)) | extra_flags;
        state->blink_timer = 0;
        state->blink_on_frames = 0;
        state->blink_off_frames = 0;
    }
}

/* Update per-line colors around the highlighted cursor option and align cursor Y. */
static void Combat_UpdateCursorColors(CombatTextState *state, CombatTextLine *lines,
                                      s32 target_line) {
    s32 idx;
    u8 line_count = state->line_count;

    if (target_line >= (s32)line_count) {
        return;
    }
    if (line_count > 0) {
        idx = 0;
        do {
            if (target_line == idx) {
                s32 span_idx = 0;
                u8 span = state->option_span[state->cursor_base];

                if (span > 0) {
                    do {
                        lines[idx + span_idx].color = 0x10;
                        span_idx = (span_idx + 1) & 0xFF;
                        span = state->option_span[state->cursor_base];
                    } while (span_idx < (s32)span);
                }
                if (span >= 2) {
                    idx = (idx + span + 1) & 0xFF;
                }
            } else {
                lines[idx].color = state->default_color;
            }
            idx = (idx + 1) & 0xFF;
        } while (idx < (s32)state->line_count);
    }
    state->flags |= 8U;
}

/* Toggle the high sign flag bit on the cursor sprite according to cursor_side. */
static void Combat_SyncCursorSideFlag(const CombatTextState *state, CombatSpriteModel *sprite) {
    if (state->cursor_side == 0) {
        if (sprite->flags >= 0) {
            sprite->flags |= (s16)0x8000;
        }
    } else {
        sprite->flags &= 0x7FFF;
    }
}

/* Shared initializer for primary (mode_bit=0x10000) and secondary (0x20000) text displays. */
static s32 Combat_InitTextDisplay(void *node, void *text, s32 flags_in, f32 x, f32 y,
                                  u8 rate, u8 line_count, int is_secondary) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    u32 flags = (u32)flags_in & 0xFFU;
    f32 frame_scale = 0.0f;
    u8 lines;

    if (state == NULL) {
        return 0;
    }
    if (state->flags & 0x8000U) {
        return 0;
    }
    state->flags |= 0x8000U;
    if (is_secondary) {
        state->flags = (state->flags | 0x20000U) & ~1U;
        state->secondary_text = text;
    } else {
        state->flags |= 0x10000U | 1U;
        state->primary_text = text;
    }
    if (flags & 2U) {
        state->flags |= 0x100U;
    }
    if (flags & 4U) {
        state->flags |= 0x200U;
    }

    memcpy(&frame_scale, &gWorkMem_0394, sizeof(frame_scale));
    state->pos_x = (s32)(x * 256.0f * 256.0f);
    state->text_offset = 0;
    state->pos_y = (s32)(y * 256.0f * 256.0f);
    state->text_speed = (rate == 0) ? 1 : (u8)(u32)((f32)rate * frame_scale);
    if (state->text_speed == 0) {
        state->text_speed = 1;
    }

    if (((obj->mode == 1) || (obj->mode == 6)) && (state->active_flag != 0)) {
        lines = line_count;
        if (lines >= 0x33) {
            lines = 0x32;
        }
        if (lines == 0) {
            lines = 1;
        }
        if (lines >= 8) {
            lines = 7;
        }
        state->line_count = lines;
    } else {
        if (flags & 1U) {
            state->flags &= ~2U;
        } else {
            state->flags |= 2U;
        }
        lines = line_count;
        if (lines >= 0x33) {
            lines = 0x32;
        }
        if (lines == 0) {
            lines = 1;
        }
        state->line_count = lines;
    }

    state->fade_alpha_a = 250.0f;
    state->fade_alpha_b = (f32)(lines * 0x10);
    state->fade_alpha_c = 8.0f;
    Combat_ResetFadeFlags(state, 0x40U);
    return 1;
}

/* Look up a character code in a fixed glyph mapping table. */
static s32 Combat_LookupGlyph(const CombatGlyphMapEntry *table, size_t count, u16 code) {
    size_t idx;

    for (idx = 0; idx < count; idx++) {
        if (table[idx].code == code) {
            return table[idx].glyph;
        }
    }
    return 0;
}

s32 CombatCore_Leaf_0007(u8 code) {
    static const CombatGlyphMapEntry s_kana_glyph_map[] = {
        { 0x49, 0x01 }, { 0x68, 0x02 }, { 0x90, 0x04 }, { 0x93, 0x05 },
        { 0x95, 0x06 }, { 0x7B, 0x0B }, { 0x48, 0x1F }, { 0x5E, 0x0F },
        { 0x81, 0x1E }, { 0x97, 0x20 }, { 0x4F, 0x3F }, { 0x5B, 0x40 },
        { 0x62, 0x5D }, { 0x41, 0x70 }, { 0x75, 0x60 }, { 0x76, 0x61 },
        { 0x42, 0x64 }, { 0x87, 0x72 }, { 0x45, 0x63 }, { 0x44, 0x63 },
    };

    return Combat_LookupGlyph(s_kana_glyph_map,
                              sizeof(s_kana_glyph_map) / sizeof(s_kana_glyph_map[0]),
                              code);
}

s32 CombatCore_Leaf_0008(s32 char_code) {
    static const CombatGlyphMapEntry s_ascii_punct_map[] = {
        { '!', 0x01 }, { '"', 0x02 }, { '#', 0x03 }, { '$', 0x04 },
        { '%', 0x05 }, { '&', 0x06 }, { '+', 0x0B }, { '?', 0x1F },
        { '/', 0x0F }, { '=', 0x1E }, { '@', 0x20 }, { '^', 0x3F },
        { '-', 0x40 }, { '|', 0x5D }, { ',', 0x6E }, { '.', 0x64 },
        { ':', 0x1A }, { ';', 0x1B },
    };
    u16 code = (u16)char_code;

    if (((code >= 'a') && (code <= 'z')) || ((code >= 'A') && (code <= 'Z')) ||
        ((code >= '0') && (code <= '9'))) {
        return (code - 0x20U) & 0xFFU;
    }
    return Combat_LookupGlyph(s_ascii_punct_map,
                              sizeof(s_ascii_punct_map) / sizeof(s_ascii_punct_map[0]),
                              code);
}

s32 CombatCore_Math_0009(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatTextLine *lines = obj->lines;
    CombatWindowObj *window = state->window_obj;
    CombatCursorObj *cursor = state->cursor_obj;
    f32 step_a;
    s32 done_count;
    s16 idx;

    if (window == NULL) {
        Combat_FinishWindowClose(obj, state, cursor);
        return 1;
    }

    state->flags |= 8U;
    if (!(state->flags & 0x200000U)) {
        window->status = 4;
        state->flags |= 0x200000U;
        state->fade_rate_a = Combat_ComputeFadeRate(window->speed, window->target_a);
        state->fade_rate_b = Combat_ComputeFadeRate(window->speed, window->target_b);
    }

    done_count = 0;
    step_a = (f32)state->fade_rate_a;
    if (step_a <= state->fade_alpha_a) {
        state->fade_alpha_a -= step_a;
    } else {
        state->fade_alpha_a = 0.0f;
    }

    for (idx = 0; idx < (s16)state->line_count; idx++) {
        if (state->fade_alpha_a <= (f32)lines[idx].alpha_a) {
            lines[idx].alpha_a = (s16)state->fade_alpha_a;
        }
        if (lines[idx].alpha_a == 0) {
            done_count++;
        }
    }

    for (idx = (s16)state->line_count - 1; idx >= 0; idx--) {
        if (((idx + 1) == (s16)state->line_count) || (lines[idx + 1].alpha_b == 0)) {
            if (lines[idx].alpha_b >= state->fade_rate_b) {
                lines[idx].alpha_b -= state->fade_rate_b;
            } else {
                lines[idx].alpha_b = 0;
            }
        }
        if (lines[idx].alpha_b == 0) {
            done_count++;
        }
    }

    if (done_count == ((s32)state->line_count * 2)) {
        Combat_FinishWindowClose(obj, state, cursor);
        return 1;
    }
    return 0;
}

s32 CombatCore_Step_0010(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatTextLine *lines = obj->lines;
    s32 idx;

    if (!(state->flags & 0x400U)) {
        return 1;
    }

    state->flags |= 8U;
    if (state->scroll_step < 0x10U) {
        if (state->flags & 0x20U) {
            for (idx = 1; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
                lines[idx].scroll_y += 1;
            }
            lines[1].x_offset += 1;
        } else {
            for (idx = 0; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
                lines[idx].scroll_y += 1;
            }
            lines[0].x_offset += 1;
        }
        state->scroll_step += 1;
        return 0;
    }

    if (state->flags & 0x20U) {
        for (idx = 1; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
            lines[idx].scroll_y = 0;
        }
        lines[1].x_offset = 0;
    } else {
        for (idx = 0; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
            lines[idx].scroll_y = 0;
        }
        lines[0].x_offset = 0;
    }

    state->scroll_step = 0;
    state->flags &= ~0x400U;
    state->last_line = (u8)(state->line_count - 1U);
    state->cur_line = 0;
    CombatCore_Leaf_0002(obj);
    state->flags &= ~8U;
    if ((state->cursor_obj != NULL) && (((s32)state->cursor_state >> 8) > 0)) {
        state->option_span[state->cursor_base] -= 1;
        state->cursor_state -= 0x100U;
    }
    return 1;
}

s32 CombatCore_Leaf_0011(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatTextLine *lines = obj->lines;
    CombatSpriteModel *panel_fig = obj->figure;
    u16 cursor_state = state->cursor_state;
    CombatCursorObj *cursor = state->cursor_obj;
    s32 target_line;

    if (cursor == NULL) {
        return 0;
    }

    target_line = (s32)(((cursor_state >> 8) + state->cursor_base) & 0xFFU);
    if ((cursor_state & 0xFFU) == 0U) {
        CombatSpriteModel *cursor_fig = cursor->sprite;

        cursor_fig->rot_x = -0x4000;
        cursor_fig->scale_x = gStaticData_1307;
        cursor_fig->scale_y = gStaticData_1308;
        cursor_fig->pos_x = panel_fig->pos_x + 3.0f;
        cursor_fig->pos_z = panel_fig->pos_z;
        Combat_SyncCursorSideFlag(state, cursor_fig);
        Combat_UpdateCursorColors(state, lines, target_line);
        cursor_fig->pos_y = panel_fig->pos_y - (f32)((target_line * 0x10) + 8);
        *cursor->status_flags = *cursor->status_flags | 4U | 2U;
        state->cursor_state += 1;
    } else if ((cursor_state & 0xFFU) == 1U) {
        CombatSpriteModel *cursor_fig = cursor->sprite;

        Combat_UpdateCursorColors(state, lines, target_line);
        cursor_fig->pos_y = panel_fig->pos_y - (f32)((target_line * 0x10) + 8);
        Combat_SyncCursorSideFlag(state, cursor_fig);
        if (state->flags & (0x80U | 0x10U)) {
            Combat_ReleaseCursor(state, cursor);
        }
    }
    return 0;
}

s32 CombatCore_Step_0012(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatSpriteModel *panel_fig = obj->figure;
    size_t mode_val = 1;
    void *mode_ptr = NULL;
    s32 idx;

    state->text_speed = 0;
    state->delay_timer = 0;
    for (idx = 0; idx < 3; idx++) {
        state->queued_primary[idx] = NULL;
        state->queued_secondary[idx] = NULL;
        state->queue_kind[idx] = 0;
        state->queue_flags_a[idx] = 0;
        state->queue_flags_b[idx] = 0;
        state->queue_delay[idx] = 0;
    }
    state->active_flag = 1;

    memcpy(&mode_ptr, &mode_val, sizeof(mode_ptr));
    CombatCore_Leaf_0001(obj, mode_ptr);

    if ((state->flags & 0x100U) && (state->window_obj != NULL) &&
        !(state->flags & 0x200000U)) {
        state->window_obj->status = 5;
        state->window_obj = NULL;
    }
    if (state->cursor_obj != NULL) {
        u8 status = *state->cursor_obj->status_flags & (u8)~1U;

        *state->cursor_obj->status_flags = status | 1U;
        state->cursor_obj = NULL;
    }
    if (state->flags & 0x04000000U) {
        state->flags &= ~0x04000000U;
        state->blink_timer = 0;
        state->blink_on_frames = 0;
        state->blink_off_frames = 0;
    }
    panel_fig->flags &= 0x7FFF;
    panel_fig->flags |= (s16)0x8000;
    return 1;
}

s32 CombatCore_Leaf_0013(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;

    state->fade_rate_a = 1;
    state->fade_rate_b = 1;
    state->scroll_step = 0;
    state->last_line = 0;
    state->blink_val = 0;
    state->blink_green = 0x1F;
    state->blink_blue = 0;
    state->blink_dir = 0;
    state->text_offset = 0;
    state->char_delay = 0;
    state->cur_line = 0;
    state->cursor_state = 0;
    state->cursor_base = 0;
    state->glyph_width = 0;
    state->glyph_height = 0;
    state->glyph_offset = 0;
    state->glyph_pixel_count = 0;
    return 0;
}

s32 CombatCore_Leaf_0014(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatTextLine *lines = obj->lines;
    s32 idx;

    for (idx = 0; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
        lines[idx].u0 = 0;
        lines[idx].x_offset = 0;
        lines[idx].alpha_a = 0;
        lines[idx].alpha_b = 0x10;
        lines[idx].x_base = 0;
        lines[idx].scroll_y = 0;
        lines[idx].color = state->default_color;
    }
    return 0;
}

s32 CombatCore_Step_0015(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatTextLine *lines = obj->lines;
    CombatCursorObj *cursor;

    state->flags &= ~(0x10U | 0x20U | 0x400U);
    state->phase = 3;
    cursor = state->cursor_obj;
    if (state->flags & 0x1000U) {
        s32 idx;

        if (cursor != NULL) {
            Combat_ReleaseCursor(state, cursor);
        }
        for (idx = 0; idx < (s32)state->line_count; idx = (idx + 1) & 0xFF) {
            lines[idx].color = state->default_color;
        }
    }
    state->queue_index = 0;
    CombatCore_Leaf_0013(obj);
    CombatCore_Leaf_0014(obj);
    CombatCore_Leaf_0001(obj, NULL);
    return 0;
}

void CombatCore_Math_0016(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    u16 timer = state->delay_timer;

    if (timer > 0) {
        timer -= 1;
        state->delay_timer = timer;
    }
    if (timer == 0) {
        if (!(state->flags & 0x100U)) {
            CombatCore_Leaf_0017(obj);
            return;
        }
        if (!(state->flags & 0x80U)) {
            state->flags |= 0x80U;
            state->fade_alpha_b = 0.0f;
            state->fade_alpha_a += (f32)((s16)(state->pos_x >> 16) + 0xA0);
        }
    }
}

s32 CombatCore_Leaf_0017(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;

    if (state->exit_mode == 0) {
        state->flags |= 0x10U;
    } else if (state->exit_mode == 1) {
        state->flags |= 0x2000U;
    } else if (state->exit_mode == 2) {
        state->flags |= 4U;
    }
    return 0;
}

s32 CombatCore_Leaf_0018(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    u8 idx = state->queue_index;
    u8 kind = state->queue_kind[idx];

    if ((kind == 1) || (kind == 3)) {
        if (idx < 3U) {
            state->flags |= 1U;
            state->text_offset = 0;
            state->phase = 3;
            state->primary_text = state->queued_primary[idx];
            if (state->queue_delay[idx] != 0) {
                state->char_delay = state->queue_delay[idx];
            }
            state->queue_index = (u8)(idx + 1U);
        }
        return 1;
    }
    if (kind == 2) {
        if (idx < 3U) {
            state->flags &= ~1U;
            state->text_offset = 0;
            state->phase = 3;
            state->secondary_text = state->queued_secondary[idx];
            if (state->queue_delay[idx] != 0) {
                state->char_delay = state->queue_delay[idx];
            }
            state->queue_index = (u8)(idx + 1U);
        }
        return 1;
    }
    return 0;
}

s32 CombatCore_Leaf_0019(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    u16 *palette = obj->palette;
    u16 color;
    s32 idx;

    if (state->blink_dir != 0) {
        if (state->blink_val <= 1U) {
            state->blink_val = 0;
            state->blink_dir = 0;
        } else {
            state->blink_val -= 1;
        }
    } else {
        state->blink_val += 1;
        if (state->blink_val >= 0x1FU) {
            state->blink_val = 0x1F;
            state->blink_dir = 1;
        }
    }

    palette[1] = 1;
    color = (u16)(((u32)(state->blink_blue & 0x1FU) << 1) |
                  ((u32)state->blink_val << 11) |
                  ((u32)(state->blink_green & 0x1FU) << 6) | 1U);
    for (idx = 2; idx < 7; idx++) {
        palette[idx] = color;
    }
    return 0;
}

void *CombatCore_Leaf_0020(void *parent) {
    return ObjectNode_CreateChild(parent, 0x1A7);
}

s32 CombatCore_Leaf_0021(void *node, void *text, s32 flags, f32 x, f32 y, u8 rate,
                         u8 line_count) {
    return Combat_InitTextDisplay(node, text, flags, x, y, rate, line_count, 0);
}

s32 CombatCore_Leaf_0022(void *node, void *text, s32 flags, f32 x, f32 y, u8 rate,
                         u8 line_count) {
    return Combat_InitTextDisplay(node, text, flags, x, y, rate, line_count, 1);
}

s32 CombatCore_Math_0023(void *node, u32 value, u8 flags, f32 x, f32 y, u8 count,
                         u8 extra) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    s32 count_plus_one;
    s32 alloc_kind;
    void *buf;

    if (state == NULL) {
        return 0;
    }
    if (state->flags & 0x8000U) {
        return 0;
    }

    alloc_kind = ((gWorkMem_0485 == 0xA) || (gWorkMem_0485 == 9)) ? 6 : 0;
    state->flags |= 0x8000U;
    count_plus_one = (s32)count + 1;
    buf = CoreObj_Step_0067(obj, alloc_kind, (u32)(count_plus_one * 2), 9);
    if (buf == NULL) {
        obj->on_alloc_fail(obj);
        return 0;
    }

    state->extra_param = extra;
    state->alloc_param = count;
    CombatCore_Leaf_0033(obj, buf, value, count, 0);
    state->primary_text = buf;
    state->flags |= 1U;
    if (flags & 1U) {
        state->flags &= ~2U;
    } else {
        state->flags |= 2U;
    }
    if (flags & 2U) {
        state->flags |= 0x100U;
    }
    if (flags & 4U) {
        state->flags |= 0x200U;
    }

    state->pos_x = (s32)(x * 256.0f * 256.0f);
    state->text_offset = 0;
    state->pos_y = (s32)(y * 256.0f * 256.0f);
    state->line_count = 1;
    state->fade_alpha_b = 16.0f;
    state->fade_alpha_a = 250.0f;
    state->fade_alpha_c = 8.0f;
    state->text_speed = (u8)count_plus_one;
    Combat_ResetFadeFlags(state, 0x40U);
    return 1;
}

s32 CombatCore_Leaf_0024(void *node, void *text) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;

    if (state == NULL) {
        return 0;
    }
    if (!(state->flags & 0x8000U) && (state->flags & 0x10000U)) {
        return 0;
    }
    state->primary_text = text;
    state->flags |= 1U | 0x10U;
    Combat_ResetFadeFlags(state, 0x40U);
    return 1;
}

s32 CombatCore_Leaf_0025(void *node, void *text) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;

    if (state == NULL) {
        return 0;
    }
    if (!(state->flags & 0x8000U) && (state->flags & 0x20000U)) {
        return 0;
    }
    state->secondary_text = text;
    state->flags = (state->flags & ~1U) | 0x10U;
    Combat_ResetFadeFlags(state, 0x40U);
    return 1;
}

s32 CombatCore_Step_0026(void *node, s32 value) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    void *text_buf = obj->text_buffer;

    if ((state == NULL) || (text_buf == NULL)) {
        return 0;
    }
    if (!(state->flags & 0x8000U) && (state->flags & 0x4000U)) {
        return 0;
    }
    CombatCore_Leaf_0033(obj, text_buf, (u32)value, state->alloc_param, 0);
    state->primary_text = text_buf;
    state->flags |= 1U | 0x10U;
    Combat_ResetFadeFlags(state, 0x40U);
    return 1;
}

s32 CombatCore_Leaf_0027(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;
    CombatCursorObj *cursor;

    if (state == NULL) {
        return 0;
    }
    if (state->phase != 6) {
        return 0;
    }

    cursor = state->cursor_obj;
    state->phase = 3;
    if ((cursor != NULL) && (cursor->status_flags != NULL)) {
        u8 status = *cursor->status_flags & (u8)~1U;

        *cursor->status_flags = status | 1U;
        state->cursor_obj = NULL;
    }
    return 1;
}

s32 CombatCore_Leaf_0028(void *node) {
    CombatTextBoxObj *obj = node;
    CombatTextState *state = obj->text_state;

    if (state == NULL) {
        return 0;
    }
    state->flags |= 4U;
    return 1;
}
