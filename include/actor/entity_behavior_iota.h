#ifndef ACTOR_ENTITY_BEHAVIOR_IOTA_H
#define ACTOR_ENTITY_BEHAVIOR_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Single 64-bit RDP/RSP display list command word pair */
typedef struct CvlGfxCmd {
    u32 w0;
    u32 w1;
} CvlGfxCmd;

/* Per-frame display list buffer table referenced by text sprite headers */
typedef struct CvlDisplayBufferTable {
    u32 meta;
    void *buffers[3];
} CvlDisplayBufferTable;

/* Transform state holding world-space position for text sprite actors */
typedef struct CvlTextTransformState {
    u8 pad_00[0x50];
    Vec3f pos;
} CvlTextTransformState;

/* Per-glyph layout and palette descriptor (14 bytes) */
typedef struct CvlGlyphDesc {
    s16 x_offset;
    s16 y_offset;
    s16 width;
    s16 height;
    s16 screen_x;
    s16 y_margin;
    u16 palette_offset;
} CvlGlyphDesc;

/* Text/glyph sprite rendering header */
typedef struct CvlTextHeader {
    u8 pad_00[6];
    u16 tex_width;
    CvlDisplayBufferTable *buf_table;
    s16 pos_x;
    u8 pad_0E[2];
    s16 pos_y;
    u8 pad_12[2];
    s16 pos_z;
    u8 pad_16[10];
    u32 flags;
    u8 tex_count;
    u8 pad_25[5];
    u8 glyph_count_minus_one;
    u8 x_offset;
    u8 pad_2C[20];
    void *pending_data;
    void *active_data;
} CvlTextHeader;

/* Text/glyph sprite actor instance */
typedef struct CvlTextActor {
    u8 pad_00[0x24];
    CvlTextTransformState *xform;
    u8 pad_28[0x10];
    CvlTextHeader *header;
    CvlGlyphDesc *glyphs;
    u8 pad_40[0x0C];
    void *vertex_src;
    u8 pad_50[0x18];
    void *tlut_ptr;
    s32 palette_mode;
} CvlTextActor;

#endif /* ACTOR_ENTITY_BEHAVIOR_IOTA_H */
