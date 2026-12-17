#ifndef ACTOR_ENTITY_BEHAVIOR_THETA_H
#define ACTOR_ENTITY_BEHAVIOR_THETA_H

#include "common.h"

/* Double-buffered RSP/RDP display list and texture payload slots */
typedef struct TextBoxGfxSlots {
    u32 header;
    u8 *frame_buf[2];
} TextBoxGfxSlots;

/* Figure/transform node attached to text box objects */
typedef struct TextBoxFigure {
    s16 flags;
    u16 flags2;
    u8 pad_04[0x38];
    u32 dl_phys_addr;
    u8 pad_40[0x10];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 pad_62[6];
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} TextBoxFigure;

/* Child frame/backdrop object node spawned when bit 0x100 is set */
typedef struct TextBoxChildNode {
    u8 pad_00[0x24];
    TextBoxFigure *figure;
    u8 pad_28[0x14];
    s32 state;
    s32 ready_flag;
    u8 pad_44[4];
    f32 param_48;
    u8 pad_4C[4];
    f32 pos_x;
    f32 pos_y;
    f32 param_58;
    f32 param_5C;
} TextBoxChildNode;

/* Per-line glyph quad coordinates and color */
typedef struct TextGlyphQuad {
    s16 u0;
    s16 v0;
    s16 u1;
    s16 v1;
    s16 x_offset;
    s16 y_offset;
    s16 color;
} TextGlyphQuad;

/* N64 Vtx-compatible vertex entry for rendered text quads */
typedef struct TextBoxVertex {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 u;
    s16 v;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} TextBoxVertex;

/* Text box state block (size 0xA4, allocated in work slot 1) */
typedef struct TextBoxState {
    u16 wait_timer;
    u8 pad_02[2];
    u16 init_done;
    u16 line_width;
    TextBoxGfxSlots *gfx_slots;
    s16 pos_x;
    s16 pad_0E;
    s16 pos_y;
    s16 pad_12;
    s16 pos_z;
    s16 pad_16;
    f32 scale_x;
    f32 scale_y;
    u32 flags;
    u8 max_lines;
    u8 line_count;
    u8 phase;
    u8 pad_27;
    u8 pad_28;
    u8 remaining_lines;
    u8 cur_line;
    u8 x_offset;
    const u8 *glyph_bitmap;
    u16 text_cursor;
    u16 line_cursor_x;
    u16 *text_u16;
    u8 *text_u8;
    u32 pad_3C;
    u8 *tex_buf;
    u32 pad_44;
    u32 palette_a[3];
    u32 palette_b[3];
    u8 arr_60[3];
    u8 style_pad_63;
    u8 arr_64[3];
    u8 arr_67[3];
    u8 arr_6A[3];
    u8 pad_6D[3];
    TextBoxChildNode *child;
    u8 pad_74[7];
    u8 color_7B;
    u8 pad_7C;
    u8 glyph_color;
    u8 pad_7E[4];
    u8 init_flag_82;
    u8 pad_83[6];
    u8 glyph_width;
    u8 glyph_height;
    u8 pad_8B;
    u16 glyph_offset;
    u8 glyph_pixel_count;
    u8 blink_on_frames;
    u8 blink_off_frames;
    u8 blink_timer;
    u8 saved_flag2;
    u8 saved_max_lines;
    u8 palette_base;
    u8 pad_95[3];
    f32 child_param_98;
    f32 child_param_9C;
    f32 child_param_A0;
} TextBoxState;

/* Text box actor node */
typedef struct TextBoxNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    u8 pad_14[0x10];
    TextBoxFigure *figure;
    u8 pad_28[0x10];
    TextBoxState *state;
    TextGlyphQuad *glyphs;
    u8 *tex_buf;
    u8 pad_44[8];
    TextBoxVertex *vertices;
    u8 pad_50[0x1C];
    s32 mode;
} TextBoxNode;

#endif /* ACTOR_ENTITY_BEHAVIOR_THETA_H */
