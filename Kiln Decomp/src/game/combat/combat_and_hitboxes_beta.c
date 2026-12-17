/* Textbox, numeric HUD formatting, and glyph scaling helpers for combat/menu UI. */

#include "game_api.h"
#include "combat/combat_and_hitboxes_beta.h"

static void CombatText_MarkDirty(CombatTextBox *box) {
    if ((box->flags & COMBAT_BOX_FLAG_DIRTY) == 0U) {
        box->flags |= COMBAT_BOX_FLAG_DIRTY;
    }
}

static void CombatText_AdvanceAnimCounter(CombatTextBox *box, u32 char_count) {
    f32 step_scale = 0.0f;
    u16 step;
    u8 counter;

    memcpy(&step_scale, &gWorkMem_0394, sizeof(step_scale));
    step = (u16)(u32)((f32)char_count * step_scale);
    counter = (u8)(box->anim_counter + step);
    if (char_count == 1U) {
        counter = (u8)(counter + 1U);
    }
    if (counter == 0U) {
        counter = 1U;
    }
    box->anim_counter = counter;
}

static s32 CombatText_AssignSlot(void *handle_ptr, s32 text_addr, s32 slot_arg,
                                 s32 char_count_arg, s32 use_secondary) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u32 slot = (u32)slot_arg & 0xFFU;
    u32 char_count = (u32)char_count_arg & 0xFFU;
    void *text_ptr = NULL;

    if ((box == NULL) || (slot >= COMBAT_TEXT_BOX_SLOT_COUNT)) {
        return 0;
    }

    memcpy(&text_ptr, &text_addr, sizeof(text_addr));
    if (use_secondary) {
        box->secondary_slots[slot] = text_ptr;
        box->slot_modes[slot] = COMBAT_TEXT_SLOT_SECONDARY;
    } else {
        box->primary_slots[slot] = text_ptr;
        box->slot_modes[slot] = COMBAT_TEXT_SLOT_PRIMARY;
    }
    CombatText_AdvanceAnimCounter(box, char_count);
    return 1;
}

static s32 CombatText_UpdateSlot(void *handle_ptr, s32 text_addr, s32 slot_arg,
                                 s32 use_secondary) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u32 slot = (u32)slot_arg & 0xFFU;
    u8 expected_mode = use_secondary ? COMBAT_TEXT_SLOT_SECONDARY : COMBAT_TEXT_SLOT_PRIMARY;
    void *text_ptr = NULL;

    if ((box == NULL) || (slot >= COMBAT_TEXT_BOX_SLOT_COUNT)) {
        return 0;
    }
    if ((box->flags & COMBAT_BOX_FLAG_INTERACTIVE) == 0U) {
        return 0;
    }
    if (box->slot_modes[slot] != expected_mode) {
        return 0;
    }

    memcpy(&text_ptr, &text_addr, sizeof(text_addr));
    if (use_secondary) {
        box->secondary_slots[slot] = text_ptr;
    } else {
        box->primary_slots[slot] = text_ptr;
    }
    if ((box->flags & COMBAT_BOX_FLAG_REBUILD_SLOTS) == 0U) {
        box->flags |= COMBAT_BOX_FLAG_REBUILD_SLOTS;
    }
    return 1;
}

static s16 *CombatText_GlyphAxisPtr(CombatTextGlyphEntry *entry, s32 use_row) {
    return use_row ? &entry->row_scale : &entry->col_scale;
}

static void CombatText_AdjustGlyphAxis(void *handle_ptr, s32 step_arg, s32 dir_arg,
                                       s32 use_row) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    CombatTextGlyphEntry *glyphs = handle->glyphs;
    s32 step = step_arg & 0xFF;
    s32 direction = dir_arg & 0xFF;
    s32 count;
    s16 idx;

    if ((box == NULL) || (glyphs == NULL)) {
        return;
    }
    if ((box->mode == 0U) || (box->mode == 1U) || (box->mode == 2U)) {
        return;
    }

    if (step > COMBAT_GLYPH_SCALE_MAX) {
        step = COMBAT_GLYPH_SCALE_MAX;
    }
    count = box->glyph_count;

    if (direction == 0) {
        for (idx = (s16)(count - 1); idx >= 0; idx--) {
            if (((idx + 1) == count) ||
                (*CombatText_GlyphAxisPtr(&glyphs[idx + 1], use_row) == 0)) {
                s16 *axis = CombatText_GlyphAxisPtr(&glyphs[idx], use_row);
                if (*axis >= step) {
                    *axis = (s16)(*axis - step);
                }
            }
        }
    } else if (direction == 1) {
        for (idx = 0; idx < count; idx++) {
            if ((idx == 0) ||
                (*CombatText_GlyphAxisPtr(&glyphs[idx - 1], use_row) == COMBAT_GLYPH_SCALE_MAX)) {
                s16 *axis = CombatText_GlyphAxisPtr(&glyphs[idx], use_row);
                if (*axis <= (COMBAT_GLYPH_SCALE_MAX - step)) {
                    *axis = (s16)(*axis + step);
                }
            }
        }
    }

    CombatText_MarkDirty(box);
}

static void CombatText_SetAllGlyphAxis(void *handle_ptr, s32 preset_arg, s32 use_row) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    CombatTextGlyphEntry *glyphs = handle->glyphs;
    s32 preset = preset_arg & 0xFF;
    s16 target;
    s16 idx;

    if ((box == NULL) || (glyphs == NULL)) {
        return;
    }
    if ((box->mode == 0U) || (box->mode == 1U) || (box->mode == 2U)) {
        return;
    }

    if (preset == 0) {
        target = 0;
    } else if (preset == 1) {
        target = COMBAT_GLYPH_SCALE_MAX;
    } else {
        CombatText_MarkDirty(box);
        return;
    }

    for (idx = 0; idx < (s32)box->glyph_count; idx++) {
        *CombatText_GlyphAxisPtr(&glyphs[idx], use_row) = target;
    }
    CombatText_MarkDirty(box);
}

s32 CombatCore_Leaf_0029(void *handle_ptr, f32 x, f32 y) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0;
    }
    box->x_fixed = (s32)(x * 256.0f * 256.0f);
    box->y_fixed = (s32)(y * 256.0f * 256.0f);
    CombatText_MarkDirty(box);
    return 1;
}

/* Note: original MIPS binary returns integer 0/1 in $v0; game_api.h declares f32. */
f32 CombatCore_Leaf_0030(void *handle_ptr, f32 z) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0.0f;
    }
    box->flags |= COMBAT_BOX_FLAG_DIRTY;
    box->z_fixed = (s32)(z * 256.0f * 256.0f);
    return 1.0f;
}

s32 CombatCore_Leaf_0031(void *handle_ptr, f32 scale_x, f32 scale_y) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u32 flags;

    if (box == NULL) {
        return 0;
    }
    box->scale_x = scale_x;
    flags = (box->flags & ~COMBAT_BOX_FLAG_SCALED) | COMBAT_BOX_FLAG_SCALED;
    box->flags = flags;
    box->scale_y = scale_y;
    if (((flags & COMBAT_BOX_FLAG_ACTIVE_TRANSFORM) != 0U) &&
        ((flags & COMBAT_BOX_FLAG_DIRTY) == 0U)) {
        box->flags = flags | COMBAT_BOX_FLAG_DIRTY;
    }
    return 1;
}

s32 CombatCore_Leaf_0032(void *handle_ptr, s32 visible) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0;
    }
    if ((visible & 0xFF) != 0) {
        box->flags &= ~COMBAT_BOX_FLAG_HIDDEN;
    } else if ((box->flags & COMBAT_BOX_FLAG_HIDDEN) == 0U) {
        box->flags |= COMBAT_BOX_FLAG_HIDDEN;
    }
    return 1;
}

s32 CombatCore_Leaf_0033(void *handle_ptr, void *out_buf, u32 value,
                         u8 digit_count, u8 slot_plus_one) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u16 *out = out_buf;
    s32 max_pos = (s32)digit_count + 1;
    s32 exp_steps = (s32)digit_count - 1;
    s32 out_idx = 0;
    u32 divisor = 1U;
    u32 remaining = value;
    u8 use_alt_font;

    if (box == NULL) {
        return 0;
    }

    if (exp_steps > 0) {
        do {
            divisor *= 10U;
            out_idx = (out_idx + 1) & 0xFF;
        } while (out_idx < exp_steps);
        out_idx = 0;
    }

    if (slot_plus_one == 0U) {
        use_alt_font = box->alt_font_default;
    } else {
        use_alt_font = box->slot_alt_font[slot_plus_one - 1U];
    }

    do {
        u32 digit = remaining / divisor;
        u16 glyph_base;

        if (digit >= 10U) {
            digit = 0U;
        }
        if (out_idx >= max_pos) {
            out_idx = (s32)digit_count;
        }
        glyph_base = (use_alt_font != 0U) ? COMBAT_GLYPH_DIGIT_ALT_BASE
                                          : COMBAT_GLYPH_DIGIT_STD_BASE;
        out[out_idx] = (u16)(digit + glyph_base);
        out_idx = (out_idx + 1) & 0xFF;
        remaining -= digit * divisor;
        divisor /= 10U;
    } while (divisor != 0U);

    if (out_idx >= max_pos) {
        out_idx = (s32)digit_count;
    }
    out[out_idx] = COMBAT_GLYPH_END_OF_STRING;
    return 1;
}

s32 CombatCore_Leaf_0034(void *handle_ptr, f32 val_x, f32 val_y) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0;
    }
    box->float_98 = val_x;
    box->float_9C = val_y;
    return 1;
}

s32 CombatCore_Leaf_0035(void *handle_ptr, f32 val_z) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0;
    }
    box->float_A0 = val_z;
    return 1;
}

s32 CombatCore_Leaf_0036(void *handle_ptr) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u32 flags;

    if ((box == NULL) || (box->mode == 6U)) {
        return 0;
    }
    flags = box->flags;
    if (((flags & COMBAT_BOX_FLAG_CAN_EXPAND) != 0U) &&
        ((flags & COMBAT_BOX_FLAG_EXPANDED) == 0U)) {
        s16 integer_x = (s16)(box->x_fixed >> 16);

        box->flags = flags | COMBAT_BOX_FLAG_EXPANDED;
        box->float_9C = 0.0f;
        box->float_98 += (f32)(integer_x + 0xA0);
    }
    return 1;
}

s32 CombatCore_Leaf_0037(void *handle_ptr, s32 alpha_arg) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    u8 scaled;

    if (box == NULL) {
        return 0;
    }
    scaled = (u8)((alpha_arg & 0xFF) * 0x10);
    if (scaled == box->alpha_step) {
        return 0;
    }
    box->alpha_step = (scaled >= 0xB1U) ? 0xB0U : scaled;
    CombatText_MarkDirty(box);
    if ((box->flags & COMBAT_BOX_FLAG_ALPHA_DIRTY) == 0U) {
        box->flags |= COMBAT_BOX_FLAG_ALPHA_DIRTY;
    }
    return 1;
}

void *CombatCore_Leaf_0038(void *text_buf, s32 line_index) {
    u16 *cursor = text_buf;
    s32 current_line = 0;

    if (line_index == 0) {
        return text_buf;
    }
    while (*cursor != COMBAT_GLYPH_END_OF_STRING) {
        if (*cursor == COMBAT_GLYPH_LINE_BREAK) {
            current_line++;
            if (current_line == line_index) {
                return cursor + 1;
            }
        }
        cursor++;
    }
    return NULL;
}

s32 CombatCore_Leaf_0039(void *handle_ptr) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if ((box == NULL) || ((box->flags & COMBAT_BOX_FLAG_INTERACTIVE) == 0U)) {
        return 0;
    }
    box->flags |= COMBAT_BOX_FLAG_CONFIRMED;
    return 1;
}

s32 CombatCore_Leaf_0040(void *handle_ptr, s32 value_arg) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    s32 value = value_arg & 0xFF;

    if ((box == NULL) || (box->child_node == 0)) {
        return 0;
    }
    if (value >= 6) {
        value = 4;
    }
    box->cursor_base = (u8)value;
    return 1;
}

s32 CombatCore_Leaf_0041(void *handle_ptr, s32 value_arg) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box != NULL) {
        box->cursor_side = (u8)(value_arg & 0xFF);
    }
    return 0;
}

s32 CombatCore_Leaf_0042(void *handle_ptr, s32 style_id, s32 param) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if ((box == NULL) || ((box->flags & COMBAT_BOX_FLAG_STYLE_LOCKED) != 0U)) {
        return 0;
    }
    box->flags |= COMBAT_BOX_FLAG_STYLE_LOCKED;
    box->style_id = (u16)(style_id & 0xFFFF);
    box->exit_mode = (u8)(param & 0xFF);
    return 1;
}

u8 CombatCore_Leaf_0043(void *handle_ptr) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box == NULL) {
        return 0U;
    }
    return box->mode;
}

s32 CombatCore_Leaf_0044(void *handle_ptr, s32 value_arg) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    s32 value = value_arg & 0xFF;

    if ((box == NULL) || (value >= 3)) {
        return 0;
    }
    box->init_flag_82 = (u8)value;
    return 1;
}

s32 CombatCore_Leaf_0045(void *handle_ptr, s32 step, s32 direction) {
    CombatText_AdjustGlyphAxis(handle_ptr, step, direction, 1);
    return 0;
}

s32 CombatCore_Leaf_0046(void *handle_ptr, s32 step, s32 direction) {
    CombatText_AdjustGlyphAxis(handle_ptr, step, direction, 0);
    return 0;
}

s32 CombatCore_Leaf_0047(void *handle_ptr, s32 preset) {
    CombatText_SetAllGlyphAxis(handle_ptr, preset, 1);
    return 0;
}

s32 CombatCore_Leaf_0048(void *handle_ptr, s32 preset) {
    CombatText_SetAllGlyphAxis(handle_ptr, preset, 0);
    return 0;
}

s32 CombatCore_Leaf_0049(void *handle_ptr, s32 enable) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;

    if (box != NULL) {
        if ((enable & 0xFF) != 0) {
            box->flags &= ~COMBAT_BOX_FLAG_DISABLED;
        } else if ((box->flags & COMBAT_BOX_FLAG_DISABLED) == 0U) {
            box->flags |= COMBAT_BOX_FLAG_DISABLED;
        }
    }
    return 0;
}

s32 CombatCore_Leaf_0050(void *handle_ptr, s32 text_addr, s32 slot, s32 char_count) {
    return CombatText_AssignSlot(handle_ptr, text_addr, slot, char_count, 0);
}

s32 CombatCore_Leaf_0051(void *handle_ptr, s32 text_addr, s32 slot, s32 char_count) {
    return CombatText_AssignSlot(handle_ptr, text_addr, slot, char_count, 1);
}

s32 CombatCore_Math_0052(void *handle_ptr, u32 value, u8 digit_count,
                         u8 alt_font, u8 slot) {
    CombatTextHandle *handle = handle_ptr;
    CombatTextBox *box = handle->box;
    s32 pool_id;
    s32 alloc_kind;
    u32 total_chars;
    u32 slot_flag;
    void *text_buf;

    if (box == NULL) {
        return 0;
    }
    pool_id = ((gWorkMem_0485 == 0xA) || (gWorkMem_0485 == 9)) ? 6 : 0;

    switch (slot) {
    case 0U:
        alloc_kind = 0xA;
        slot_flag = COMBAT_BOX_FLAG_SLOT0_FORMATTED;
        break;
    case 1U:
        alloc_kind = 0xB;
        slot_flag = COMBAT_BOX_FLAG_SLOT1_FORMATTED;
        break;
    case 2U:
        alloc_kind = 0xC;
        slot_flag = COMBAT_BOX_FLAG_SLOT2_FORMATTED;
        break;
    default:
        return 0;
    }

    text_buf = CoreObj_Step_0067(handle_ptr, pool_id,
                                 ((u32)digit_count * 2U) + 2U, alloc_kind);
    if (text_buf == NULL) {
        return 0;
    }

    if ((box->flags & slot_flag) == 0U) {
        box->flags |= slot_flag;
    }
    box->slot_alt_font[slot] = alt_font;
    box->slot_digits[slot] = digit_count;

    CombatCore_Leaf_0033(handle_ptr, text_buf, value, digit_count, (u8)(slot + 1U));
    box->primary_slots[slot] = text_buf;
    box->slot_modes[slot] = COMBAT_TEXT_SLOT_FORMATTED;

    total_chars = (u32)digit_count + 1U;
    CombatText_AdvanceAnimCounter(box, total_chars);
    return 1;
}

s32 CombatCore_Leaf_0053(void *handle_ptr, s32 text_addr, s32 slot) {
    return CombatText_UpdateSlot(handle_ptr, text_addr, slot, 0);
}

s32 CombatCore_Leaf_0054(void *handle_ptr, s32 text_addr, s32 slot) {
    return CombatText_UpdateSlot(handle_ptr, text_addr, slot, 1);
}
