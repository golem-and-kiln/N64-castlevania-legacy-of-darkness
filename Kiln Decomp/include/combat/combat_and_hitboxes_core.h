#ifndef COMBAT_AND_HITBOXES_CORE_H
#define COMBAT_AND_HITBOXES_CORE_H

#include "common.h"

typedef struct TextLineEntry {
    u8 pad_00[4];
    s16 line_width;
    u8 pad_06[8];
} TextLineEntry;

typedef struct TextCursorObject {
    u8 pad_00[0x44];
    u32 flags;
    f32 x;
    f32 y;
    f32 scale_x;
    f32 scale_y;
    u8 pad_58[4];
    s32 frame_mode;
    u8 pad_60[4];
    s32 active;
    s32 render_flags;
} TextCursorObject;

typedef struct TextParentNode {
    u8 pad_00[0x50];
    f32 pos_x;
    f32 pos_y;
} TextParentNode;

typedef struct TextWindowState {
    s16 delay_timer;
    u8 pad_02[4];
    u16 width_chars;
    u8 pad_08[0x18];
    u32 flags;
    u8 line_count;
    u8 pad_25;
    u8 mode;
    u8 pad_27[2];
    u8 remaining_lines;
    u8 cur_line;
    u8 pad_2B[5];
    u16 text_pos;
    u16 cursor_x;
    u16 *script_u16;
    u8 *script_u8;
    u8 pad_3C[0x38];
    TextCursorObject *cursor_obj;
    u16 saved_pos;
    u8 saved_param;
    u8 pad_7B[7];
    u8 choice_target;
    u8 choice_lines[5];
    u8 choice_count;
    u8 pad_89[0x0B];
    u8 palette_base;
} TextWindowState;

typedef struct TextWindowObject {
    u8 pad_00[0x24];
    TextParentNode *parent_node;
    u8 pad_28[0x10];
    TextWindowState *state;
    TextLineEntry *lines;
    u8 *pixel_buf;
} TextWindowObject;

#endif /* COMBAT_AND_HITBOXES_CORE_H */
