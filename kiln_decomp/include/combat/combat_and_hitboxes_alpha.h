#ifndef COMBAT_AND_HITBOXES_ALPHA_H
#define COMBAT_AND_HITBOXES_ALPHA_H

#include "common.h"

/* Character-code to font-glyph mapping entry */
typedef struct CombatGlyphMapEntry {
    u16 code;
    u16 glyph;
} CombatGlyphMapEntry;

/* Text box sprite/model transform node (referenced at +0x24) */
typedef struct CombatSpriteModel {
    s16 flags;
    u8 pad_02[0x4E];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u32 pad_5C;
    s16 rot_x;
    u8 pad_62[0x06];
    f32 scale_x;
    f32 scale_y;
} CombatSpriteModel;

/* Text box window animation controller (referenced at state +0x70) */
typedef struct CombatWindowObj {
    u8 pad_00[0x40];
    s32 status;
    u32 pad_44;
    f32 speed;
    u8 pad_4C[0x0C];
    f32 target_a;
    f32 target_b;
} CombatWindowObj;

/* Text box selection cursor object (referenced at state +0x74) */
typedef struct CombatCursorObj {
    u8 pad_00[0x24];
    CombatSpriteModel *sprite;
    u8 pad_28[0x18];
    u8 *status_flags;
} CombatCursorObj;

/* Per-line text rendering and fade slot (14 bytes each) */
typedef struct CombatTextLine {
    s16 u0;
    s16 x_offset;
    s16 alpha_a;
    s16 alpha_b;
    s16 x_base;
    s16 scroll_y;
    s16 color;
} CombatTextLine;

STATIC_ASSERT(sizeof(CombatTextLine) == 14, "CombatTextLine size");

/* Text box state block (referenced at object +0x38) */
typedef struct CombatTextState {
    u16 scroll_step;
    u16 delay_timer;
    u16 active_flag;
    u16 pad_06;
    u32 pad_08;
    s32 pos_x;
    s32 pos_y;
    u32 pad_14[3];
    u32 flags;
    u8 line_count;
    u8 text_speed;
    u8 phase;
    u8 fade_rate_a;
    u8 fade_rate_b;
    u8 cur_line;
    u8 last_line;
    u8 pad_2B;
    u32 pad_2C;
    s16 text_offset;
    s16 char_delay;
    void *primary_text;
    void *secondary_text;
    u8 alloc_param;
    u8 extra_param;
    u16 pad_3E;
    u32 pad_40[2];
    void *queued_primary[3];
    void *queued_secondary[3];
    u8 queue_kind[3];
    u8 queue_index;
    u8 queue_flags_a[3];
    u8 queue_flags_b[3];
    u8 queue_delay[3];
    u8 pad_6D[3];
    CombatWindowObj *window_obj;
    CombatCursorObj *cursor_obj;
    u16 cursor_state;
    u8 cursor_base;
    u8 cursor_side;
    u8 exit_mode;
    u8 default_color;
    u8 blink_val;
    u8 blink_green;
    u8 blink_blue;
    u8 blink_dir;
    u8 pad_82;
    u8 option_span[6];
    u8 glyph_width;
    u8 glyph_height;
    u8 pad_8B;
    s16 glyph_offset;
    u8 glyph_pixel_count;
    u8 blink_on_frames;
    u8 blink_off_frames;
    u8 blink_timer;
    u8 pad_92[6];
    f32 fade_alpha_a;
    f32 fade_alpha_b;
    f32 fade_alpha_c;
} CombatTextState;

/* Text box parent object */
typedef struct CombatTextBoxObj {
    u8 pad_00[0x10];
    void (*on_alloc_fail)(void *);
    u8 pad_14[0x10];
    CombatSpriteModel *figure;
    u8 pad_28[0x10];
    CombatTextState *text_state;
    CombatTextLine *lines;
    u8 pad_40[0x18];
    void *text_buffer;
    u8 pad_5C[0x0C];
    u16 *palette;
    s32 mode;
} CombatTextBoxObj;

#endif /* COMBAT_AND_HITBOXES_ALPHA_H */
