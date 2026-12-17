#ifndef COMBAT_AND_HITBOXES_BETA_H
#define COMBAT_AND_HITBOXES_BETA_H

#include "common.h"

#define COMBAT_TEXT_BOX_SLOT_COUNT 3

/* Box state flags (offset 0x20) */
#define COMBAT_BOX_FLAG_ACTIVE_TRANSFORM 0x00000002U
#define COMBAT_BOX_FLAG_DIRTY            0x00000008U
#define COMBAT_BOX_FLAG_REBUILD_SLOTS    0x00000010U
#define COMBAT_BOX_FLAG_HIDDEN           0x00000040U
#define COMBAT_BOX_FLAG_EXPANDED         0x00000080U
#define COMBAT_BOX_FLAG_CAN_EXPAND       0x00000100U
#define COMBAT_BOX_FLAG_CONFIRMED        0x00002000U
#define COMBAT_BOX_FLAG_INTERACTIVE      0x00008000U
#define COMBAT_BOX_FLAG_STYLE_LOCKED     0x00080000U
#define COMBAT_BOX_FLAG_ALPHA_DIRTY      0x00100000U
#define COMBAT_BOX_FLAG_DISABLED         0x00400000U
#define COMBAT_BOX_FLAG_SLOT0_FORMATTED  0x00800000U
#define COMBAT_BOX_FLAG_SLOT1_FORMATTED  0x01000000U
#define COMBAT_BOX_FLAG_SLOT2_FORMATTED  0x02000000U
#define COMBAT_BOX_FLAG_SCALED           0x40000000U

/* Text slot modes (offset 0x60) */
#define COMBAT_TEXT_SLOT_PRIMARY         1U
#define COMBAT_TEXT_SLOT_SECONDARY       2U
#define COMBAT_TEXT_SLOT_FORMATTED       3U

/* Glyph formatting markers */
#define COMBAT_GLYPH_DIGIT_ALT_BASE      0x10U
#define COMBAT_GLYPH_DIGIT_STD_BASE      0x66U
#define COMBAT_GLYPH_LINE_BREAK          0xFFFFU
#define COMBAT_GLYPH_END_OF_STRING       0xB500U
#define COMBAT_GLYPH_SCALE_MAX           0x10

/* Per-glyph animation scale entry (0x0E bytes) */
typedef struct CombatTextGlyphEntry {
    s16 reserved_00;
    s16 col_scale;
    s16 reserved_04;
    s16 row_scale;
    s16 reserved_08[3];
} CombatTextGlyphEntry;

STATIC_ASSERT(sizeof(CombatTextGlyphEntry) == 14, "CombatTextGlyphEntry size");

/* Textbox / HUD numeric display state (pointed to by handle->box) */
typedef struct CombatTextBox {
    u16 reserved_00;
    u16 style_id;
    u8 reserved_04[8];
    s32 x_fixed;
    s32 y_fixed;
    s32 z_fixed;
    f32 scale_x;
    f32 scale_y;
    u32 flags;
    u8 glyph_count;
    u8 anim_counter;
    u8 mode;
    u8 reserved_27[22];
    u8 alt_font_default;
    u8 reserved_3E[10];
    void *primary_slots[COMBAT_TEXT_BOX_SLOT_COUNT];
    void *secondary_slots[COMBAT_TEXT_BOX_SLOT_COUNT];
    u8 slot_modes[COMBAT_TEXT_BOX_SLOT_COUNT];
    u8 reserved_63;
    u8 slot_digits[COMBAT_TEXT_BOX_SLOT_COUNT];
    u8 slot_alt_font[COMBAT_TEXT_BOX_SLOT_COUNT];
    u8 reserved_6A[10];
    s32 child_node;
    u8 reserved_78[2];
    u8 cursor_base;
    u8 cursor_side;
    u8 exit_mode;
    u8 alpha_step;
    u8 reserved_7E[4];
    u8 init_flag_82;
    u8 reserved_83[21];
    f32 float_98;
    f32 float_9C;
    f32 float_A0;
} CombatTextBox;

/* Outer handle object holding the textbox state and glyph array */
typedef struct CombatTextHandle {
    u8 reserved_00[0x38];
    CombatTextBox *box;
    CombatTextGlyphEntry *glyphs;
} CombatTextHandle;

#endif /* COMBAT_AND_HITBOXES_BETA_H */
