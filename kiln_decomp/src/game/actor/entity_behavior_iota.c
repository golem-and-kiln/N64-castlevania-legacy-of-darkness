/* Text and glyph sprite display list builder for 2D and 3D quad rendering. */

#include "game_api.h"
#include "actor/entity_behavior_iota.h"

static s32 EntityBehaviorIota_ReadS16(const void *addr) {
    const s16 *ptr = addr;
    return *ptr;
}

static CvlGfxCmd *EntityBehaviorIota_EmitCmd(CvlGfxCmd *dl, u32 w0, u32 w1) {
    dl->w0 = w0;
    dl->w1 = w1;
    return dl + 1;
}

static CvlGfxCmd *EntityBehaviorIota_EmitTlutLoad(CvlGfxCmd *dl, void *tlut_ptr) {
    dl = EntityBehaviorIota_EmitCmd(dl, 0xFD100000U, osVirtualToPhysical(tlut_ptr));
    dl = EntityBehaviorIota_EmitCmd(dl, 0xE8000000U, 0U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xF5000100U, 0x07000000U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xE6000000U, 0U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xF0000000U, 0x0703C000U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xE7000000U, 0U);
    return dl;
}

static CvlGfxCmd *EntityBehaviorIota_EmitTextureLoad(
    CvlGfxCmd *dl, void *tex_ptr, u16 tex_width, s32 pal_index
) {
    u32 pal_bits = (u32)(pal_index & 0xF) * 0x10U;
    s32 texel_end = (((s32)tex_width * 0x10 + 3) >> 2) - 1;
    u32 lrs = (texel_end < 0x7FF) ? (u32)texel_end : 0x7FFU;
    s32 line_words = (s32)tex_width / 16;
    s32 dxt_num = (line_words <= 0) ? 1 : line_words;
    s32 dxt_den = (line_words <= 0) ? 1 : line_words;
    u32 dxt = (u32)((dxt_num + 0x7FF) / dxt_den) & 0xFFFU;
    u32 tile_line = (u32)((((s32)tex_width >> 1) + 7) >> 3) & 0x1FFU;

    dl = EntityBehaviorIota_EmitCmd(dl, 0xFD500000U, osVirtualToPhysical(tex_ptr));
    dl = EntityBehaviorIota_EmitCmd(dl, 0xF5500000U, pal_bits | 0x07090200U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xE6000000U, 0U);
    dl = EntityBehaviorIota_EmitCmd(dl, 0xF3000000U, dxt | 0x07000000U | ((lrs & 0xFFFU) << 12));
    dl = EntityBehaviorIota_EmitCmd(dl, 0xE7000000U, 0U);
    dl = EntityBehaviorIota_EmitCmd(dl, (tile_line << 9) | 0xF5400000U, pal_bits | 0x00090200U);
    dl = EntityBehaviorIota_EmitCmd(
        dl, 0xF2000000U, ((((u32)(tex_width - 1U) * 4U) & 0xFFFU) << 12) | 0x3CU
    );
    return dl;
}

static s32 EntityBehaviorIota_ResolvePaletteSlot(s32 palette_mode) {
    s32 pal_index = 8;

    if (palette_mode == 2) {
        pal_index = 6;
    }
    if (palette_mode == 3) {
        pal_index = 5;
    }
    if (palette_mode == 4) {
        pal_index = 4;
    }
    return pal_index;
}

static void *EntityBehaviorIota_SelectTlut(
    const CvlTextActor *actor, const CvlTextHeader *header, const CvlGlyphDesc *glyph
) {
    void *pal_raw = &gStaticData_0419;
    u16 *pal_table = pal_raw;

    if ((header->flags & 0x00040000U) != 0U) {
        return actor->tlut_ptr;
    }
    return &pal_table[glyph->palette_offset];
}

static CvlGfxCmd *EntityBehaviorIota_EmitTexRect(
    CvlGfxCmd *dl,
    s32 x0,
    s32 y0,
    s32 x1,
    s32 y1,
    s32 u_start,
    s32 v_start,
    s32 hires_mode
) {
    s16 x1_q16 = (s16)(x1 * 4);
    s16 y1_q16 = (s16)(y1 * 4);
    s16 x0_q16 = (s16)(x0 * 4);
    s32 y0_q32 = y0 * 4;
    s16 y0_q16 = (s16)y0_q32;
    u32 x1_field = (u32)(x1_q16 > 0 ? x1_q16 : 0) & 0xFFFU;
    u32 y1_field = (u32)(y1_q16 > 0 ? y1_q16 : 0) & 0xFFFU;
    u32 x0_field = (u32)(x0_q16 > 0 ? x0_q16 : 0) & 0xFFFU;
    u32 y0_field = (u32)(y0_q16 > 0 ? y0_q16 : 0) & 0xFFFU;
    s32 scale = hires_mode ? 4 : 8;
    s32 ds_adj = 0;
    s32 dt_adj = 0;
    u32 dsdx_dtdy = hires_mode ? 0x02000200U : 0x04000400U;

    if (x0_q16 < 0) {
        s32 adj = (s32)x0_q16 * scale;
        ds_adj = (adj < 0) ? adj : 0;
    }
    if (y0_q32 < 0) {
        s32 adj = (s32)y0_q16 * scale;
        dt_adj = (adj < 0) ? adj : 0;
    }

    dl = EntityBehaviorIota_EmitCmd(
        dl, 0xE4000000U | (x1_field << 12) | y1_field, (x0_field << 12) | y0_field
    );
    dl = EntityBehaviorIota_EmitCmd(
        dl,
        0xE1000000U,
        ((u32)((u_start << 5) - ds_adj) << 16) | ((u32)((v_start << 5) - dt_adj) & 0xFFFFU)
    );
    dl = EntityBehaviorIota_EmitCmd(dl, 0xF1000000U, dsdx_dtdy);
    return dl;
}

static CvlGfxCmd *EntityBehaviorIota_Build2DList(
    CvlGfxCmd *dl,
    const CvlTextActor *actor,
    const CvlTextHeader *header,
    const CvlGlyphDesc *glyphs,
    u8 *tex_base,
    s32 base_x,
    s32 base_y
) {
    u32 glyph_limit = (u32)header->glyph_count_minus_one + 1U;
    s32 glyph_tex_bytes = ((s32)header->tex_width * 0x10) / 2;

    dl = EntityBehaviorIota_EmitCmd(dl, 0xE3000C00U, 0U);
    if (glyph_limit != 0U) {
        const CvlGlyphDesc *glyph = glyphs;
        s32 neg_base_y = -base_y;
        s32 row_y_offset = 0;
        u32 glyph_idx = 0U;

        do {
            s32 draw_tile = 1;
            s32 clip_left = 0;
            s32 clip_top = 0;
            s32 pal_index = 8;
            u32 tex_off;
            s16 glyph_w;
            s16 glyph_h;
            s16 margin_y;
            s32 raw_x0;
            s32 raw_y0;
            s32 raw_x1;
            s32 raw_y1;
            s32 x0;
            s32 y0;
            s32 x1;
            s32 y1;
            s32 u_start;
            s32 v_start;

            dl = EntityBehaviorIota_EmitTlutLoad(
                dl, EntityBehaviorIota_SelectTlut(actor, header, glyph)
            );
            tex_off = (u32)glyph_tex_bytes * glyph_idx;
            if (gWorkMem_0397 != 3) {
                glyph_w = glyph->width;
                glyph_h = glyph->height;
            } else {
                glyph_w = (s16)(u32)(2.0 * (f64)glyph->width);
                glyph_h = (s16)(u32)(2.0 * (f64)glyph->height);
            }
            margin_y = glyph->y_margin;
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE7000000U, 0U);
            pal_index = EntityBehaviorIota_ResolvePaletteSlot(actor->palette_mode);
            dl = EntityBehaviorIota_EmitTextureLoad(
                dl, &tex_base[tex_off], header->tex_width, pal_index
            );

            raw_x0 = base_x + glyph->x_offset + glyph->screen_x;
            raw_y0 = (neg_base_y + row_y_offset + glyph->y_offset) - margin_y;
            raw_x1 = base_x + glyph_w + glyph->screen_x;
            raw_y1 = (neg_base_y + glyph_h + row_y_offset + glyph->y_offset) - margin_y;
            x0 = raw_x0;
            y0 = raw_y0;
            x1 = raw_x1;
            y1 = raw_y1;

            s32 min_x = EntityBehaviorIota_ReadS16(&gWorkMem_0406);
            s32 min_y = EntityBehaviorIota_ReadS16(&gWorkMem_0407);
            s32 max_x = EntityBehaviorIota_ReadS16(&gWorkMem_0408);
            s32 max_y = EntityBehaviorIota_ReadS16(&gWorkMem_0409);

            if (min_x >= raw_x0) {
                clip_left = min_x - raw_x0;
                x0 = min_x;
            }
            if (min_y >= raw_y0) {
                clip_top = min_y - raw_y0;
                y0 = min_y;
            }
            if (min_x >= raw_x1) {
                x1 = min_x;
            }
            if (min_y >= raw_y1) {
                y1 = min_y;
            }
            if (x0 >= max_x) {
                x0 = max_x;
            }
            if (y0 >= max_y) {
                y0 = max_y;
            }
            if (x1 >= max_x) {
                x1 = max_x;
            }
            if (y1 >= max_y) {
                y1 = max_y;
            }

            u_start = clip_left + glyph->x_offset;
            if (u_start >= (s32)header->tex_width) {
                u_start = (s32)header->tex_width;
                draw_tile = 0;
            }
            v_start = clip_top + glyph->y_offset;
            if (v_start >= 0x10) {
                draw_tile = 0;
                v_start = 0x10;
            }
            if (draw_tile != 0) {
                dl = EntityBehaviorIota_EmitTexRect(
                    dl, x0, y0, x1, y1, u_start, v_start, gWorkMem_0397 == 3
                );
            }
            glyph++;
            row_y_offset += 0x10;
            glyph_idx++;
        } while (glyph_idx < glyph_limit);
    }
    return dl;
}

static CvlGfxCmd *EntityBehaviorIota_Build3DList(
    CvlGfxCmd *dl,
    CvlTextActor *actor,
    const CvlTextHeader *header,
    const CvlGlyphDesc *glyphs,
    u8 *tex_base,
    u8 *vtx_base
) {
    u32 glyph_limit = (u32)header->glyph_count_minus_one + 1U;
    s32 glyph_tex_bytes = ((s32)header->tex_width * 0x10) / 2;
    u8 *vtx_cur = vtx_base;

    if (glyph_limit != 0U) {
        u32 glyph_idx = 0U;

        do {
            s32 pal_index = 8;
            CvlGfxCmd *active_dl;
            u32 count;
            void *active_tex_raw;
            u8 *active_tex;
            void *active_vtx_raw;
            u32 vtx_word = 0U;
            u32 tex_off;

            ActorCore_Leaf_0103(actor);
            active_dl = header->buf_table->buffers[gWorkMem_0400];
            count = header->tex_count;
            active_tex_raw = &active_dl[13U + (count * 16U)];
            active_tex = active_tex_raw;
            active_vtx_raw = &active_tex[(u32)glyph_tex_bytes * count];
            CoreObj_Leaf_0011(actor->vertex_src, active_vtx_raw, count << 6);

            dl = EntityBehaviorIota_EmitTlutLoad(
                dl, EntityBehaviorIota_SelectTlut(actor, header, &glyphs[glyph_idx])
            );

            memcpy(&vtx_word, &vtx_cur, sizeof(vtx_word));
            dl = EntityBehaviorIota_EmitCmd(dl, 0x01004008U, vtx_word);
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE7000000U, 0U);

            tex_off = (u32)glyph_tex_bytes * glyph_idx;
            pal_index = EntityBehaviorIota_ResolvePaletteSlot(actor->palette_mode);
            vtx_cur += 0x40;
            dl = EntityBehaviorIota_EmitTextureLoad(
                dl, &tex_base[tex_off], header->tex_width, pal_index
            );
            dl = EntityBehaviorIota_EmitCmd(dl, 0x06000402U, 0x00000604U);
            glyph_idx++;
        } while (glyph_idx < glyph_limit);
    }
    return dl;
}

s32 ActorCore_Math_0106(void *node, s32 unused1, s32 unused2, s32 unused3) {
    CvlTextActor *actor = node;
    CvlTextHeader *header = actor->header;
    CvlGlyphDesc *glyphs = actor->glyphs;
    CvlTextTransformState *xform = actor->xform;
    u32 flags = header->flags;
    s32 base_x;
    s32 base_y;
    CvlGfxCmd *dl_list[3];
    s32 buf_count;
    s32 buf_idx;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    if ((flags & 0x20000000U) == 0U) {
        return 0;
    }
    header->flags = flags & ~0x20000000U;
    if (header->pending_data == NULL) {
        return 0;
    }

    header->active_data = header->pending_data;
    header->pending_data = NULL;

    xform->pos.x = (f32)(header->pos_x + header->x_offset);
    xform->pos.y = (f32)header->pos_y;
    xform->pos.z = (f32)header->pos_z;

    if (gGameState.state_field_0024 != 3) {
        base_x = (s32)(xform->pos.x + 160.0f);
        base_y = (s32)(xform->pos.y + -120.0f);
    } else {
        base_x = (s32)(((f64)xform->pos.x * 1.5) + 320.0);
        base_y = (s32)(((f64)xform->pos.y * 1.5) + -240.0);
    }

    dl_list[0] = header->buf_table->buffers[gGameState.state_field_002C];
    dl_list[1] = header->buf_table->buffers[gGameState.state_field_002E];
    if (gGameState.state_field_0024 == 3) {
        dl_list[2] = header->buf_table->buffers[gGameState.state_field_0030];
    }

    buf_count = gGameState.state_field_0024;
    if ((header->flags & 0x10000000U) != 0U) {
        buf_count = 1;
    }
    header->flags |= 0x10000000U;

    for (buf_idx = 0; buf_idx < buf_count; buf_idx++) {
        CvlGfxCmd *dl = dl_list[buf_idx];
        u32 count = header->tex_count;
        s32 glyph_tex_bytes = ((s32)header->tex_width * 0x10) / 2;
        u8 *tex_base;
        u8 *vtx_base;

        if ((header->flags & 2U) != 0U) {
            void *tex_raw = &dl[15U + (count * 17U)];
            void *vtx_raw;
            tex_base = tex_raw;
            vtx_raw = &tex_base[(u32)glyph_tex_bytes * count];
            vtx_base = vtx_raw;
        } else {
            void *tex_raw = &dl[13U + (count * 16U)];
            void *vtx_raw;
            tex_base = tex_raw;
            vtx_raw = &tex_base[(u32)glyph_tex_bytes * count];
            vtx_base = vtx_raw;
        }

        dl = EntityBehaviorIota_EmitCmd(dl, 0xE7000000U, 0U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xE3000A01U, 0x00100000U);
        if ((header->flags & 0x00400000U) != 0U) {
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE200001CU, 0x0C184A50U);
        } else {
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE200001CU, 0x0C184240U);
        }
        dl = EntityBehaviorIota_EmitCmd(dl, 0xD9F1F9FFU, 0U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xD9FFFFFFU, 0x00010000U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xD7000002U, 0x80008000U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xE3000D01U, 0U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xFCFFFFFFU, 0xFFFCF238U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xE3001001U, 0x00008000U);
        if (gWorkMem_0397 != 3) {
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE3001201U, 0U);
        } else {
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE3001201U, 0x00002000U);
        }
        dl = EntityBehaviorIota_EmitCmd(dl, 0xE3001A01U, 0x00000030U);

        if ((header->flags & 2U) != 0U) {
            dl = EntityBehaviorIota_Build2DList(dl, actor, header, glyphs, tex_base, base_x, base_y);
        } else {
            dl = EntityBehaviorIota_Build3DList(dl, actor, header, glyphs, tex_base, vtx_base);
        }

        if ((header->flags & 2U) != 0U) {
            dl = EntityBehaviorIota_EmitCmd(dl, 0xE3000C00U, 0x00080000U);
        }
        dl = EntityBehaviorIota_EmitCmd(dl, 0xE2001E01U, 0U);
        dl = EntityBehaviorIota_EmitCmd(dl, 0xDF000000U, 0U);
        dl_list[buf_idx] = dl;
    }

    return 1;
}
