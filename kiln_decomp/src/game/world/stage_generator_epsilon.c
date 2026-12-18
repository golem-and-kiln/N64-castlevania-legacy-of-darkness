/* Dynamic RDP texture/combiner display list builder and layer allocator. */

#include "game_api.h"
#include "world/stage_generator_epsilon.h"

s32 WorldGen_Math_0127(void *layer_ptr) {
    WorldGenTexLayer *layer = layer_ptr;
    void *raw_slot = &gWorkMem_0400;
    const s16 *slot_ptr = raw_slot;
    void *raw_wrap = &gStaticData_1391;
    const s32 *wrap_table = raw_wrap;
    s32 slot_idx = slot_ptr[0];
    u8 tex_size_s = layer->tex_size_s;
    u8 tex_size_t = layer->tex_size_t;
    s32 wrap_s = wrap_table[tex_size_s >> 4];
    s32 wrap_t = wrap_table[tex_size_t >> 4];
    s32 log2_w = tex_size_s & 0xF;
    s32 log2_h = tex_size_t & 0xF;
    WorldGenGfxCmd *dl_start = layer->dl_block->slots[slot_idx];
    WorldGenGfxCmd *gfx = dl_start;
    u32 combine_hi;
    u32 combine_lo;
    u32 prim_alpha;
    u32 env_alpha;
    u32 tile_wrap_bits;
    s32 tex_w;
    s32 tex_h;
    s32 lrs;
    s32 row_words;
    s32 dxt;
    u32 tile_line_hi;
    u32 lrs_lrt_coords;
    s32 tile;

    gfx->hi = 0xE7000000U;
    gfx->lo = 0U;
    gfx++;

    gfx->hi = 0xDE000000U;
    gfx->lo = layer->display_list_addr;
    gfx++;

    gfx->hi = 0xD7000002U;
    gfx->lo = 0x80008000U;
    gfx++;

    combine_hi = (layer->combine_type == 1 || layer->combine_type == 3) ? 0xFC151604U : 0xFC151603U;
    combine_lo = (layer->combine_type == 2 || layer->combine_type == 3 || layer->combine_type == 4)
                     ? 0x2F1125FFU
                     : 0x2F1525FFU;
    prim_alpha = (u32)(layer->prim_alpha & 0xFF);
    env_alpha = (u32)(layer->env_alpha & 0xFF);

    gfx->hi = combine_hi;
    gfx->lo = combine_lo;
    gfx++;

    gfx->hi = 0xFA000000U;
    if (layer->combine_type == 1 || layer->combine_type == 3) {
        gfx->lo = prim_alpha;
    } else {
        gfx->lo = ((u32)layer->prim_r << 24) | ((u32)layer->prim_g << 16) |
                  ((u32)layer->prim_b << 8) | prim_alpha;
    }
    gfx++;

    if (layer->combine_type != 2 && layer->combine_type != 4) {
        gfx->hi = 0xFB000000U;
        gfx->lo = env_alpha;
        gfx++;
    }

    tile_wrap_bits = (((u32)wrap_t & 3U) << 18) | (((u32)log2_h & 0xFU) << 14) |
                     (((u32)wrap_s & 3U) << 8) | (((u32)log2_w & 0xFU) << 4);
    tex_w = 1 << log2_w;
    tex_h = 1 << log2_h;
    lrs_lrt_coords = (((u32)((tex_w - 1) * 4) & 0xFFFU) << 12) | ((u32)((tex_h - 1) * 4) & 0xFFFU);

    if (layer->tlut_addr != 0U) {
        gfx->hi = 0xFD500000U;
        gfx->lo = layer->texture_addr;
        gfx++;

        gfx->hi = 0xF5500000U;
        gfx->lo = 0x07000000U | tile_wrap_bits | (((u32)layer->tile_shift_t[0] & 0xFU) << 10) |
                  ((u32)layer->tile_shift_s[0] & 0xFU);
        gfx++;

        lrs = (((tex_w * tex_h) + 3) >> 2) - 1;
        row_words = tex_w / 16;
        tile_line_hi = 0xF5400000U | (((u32)(((tex_w >> 1) + 7) >> 3) & 0x1FFU) << 9);
    } else {
        gfx->hi = 0xFD700000U;
        gfx->lo = layer->texture_addr;
        gfx++;

        gfx->hi = 0xF5700000U;
        gfx->lo = 0x07000000U | tile_wrap_bits | (((u32)layer->tile_shift_t[0] & 0xFU) << 10) |
                  ((u32)layer->tile_shift_s[0] & 0xFU);
        gfx++;

        lrs = (((tex_w * tex_h) + 1) >> 1) - 1;
        row_words = tex_w / 8;
        tile_line_hi = 0xF5680000U | (((u32)((tex_w + 7) >> 3) & 0x1FFU) << 9);
    }

    if (lrs >= 0x7FF) {
        lrs = 0x7FF;
    }
    if (row_words <= 0) {
        row_words = 1;
    }
    dxt = (row_words + 0x7FF) / row_words;

    gfx->hi = 0xE6000000U;
    gfx->lo = 0U;
    gfx++;

    gfx->hi = 0xF3000000U;
    gfx->lo = 0x07000000U | (((u32)lrs & 0xFFFU) << 12) | ((u32)dxt & 0xFFFU);
    gfx++;

    gfx->hi = 0xE7000000U;
    gfx->lo = 0U;
    gfx++;

    for (tile = 0; tile < 2; tile++) {
        s32 uls = (s32)((layer->tile_uls[tile] * 4.0f) + 0.5);
        s32 ult = (s32)((layer->tile_ult[tile] * 4.0f) + 0.5);
        u32 tile_attr = ((u32)layer->tile_mode[tile] & 7U) << 24;

        gfx->hi = tile_line_hi;
        gfx->lo = tile_attr | tile_wrap_bits | (((u32)layer->tile_shift_t[tile] & 0xFU) << 10) |
                  ((u32)layer->tile_shift_s[tile] & 0xFU);
        gfx++;

        gfx->hi = 0xF2000000U | (((u32)uls & 0xFFFU) << 12) | ((u32)ult & 0xFFFU);
        gfx->lo = tile_attr | lrs_lrt_coords;
        gfx++;
    }

    if (layer->tlut_addr != 0U) {
        gfx->hi = 0xE3001001U;
        gfx->lo = 0x00008000U;
        gfx++;

        gfx->hi = 0xFD100000U;
        gfx->lo = layer->tlut_addr;
        gfx++;

        gfx->hi = 0xE8000000U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xF5000100U;
        gfx->lo = 0x07000000U;
        gfx++;

        gfx->hi = 0xE6000000U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xF0000000U;
        gfx->lo = 0x073FC000U;
        gfx++;

        gfx->hi = 0xE7000000U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xE3001801U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xE3001A01U;
        gfx->lo = 0x30U;
        gfx++;
    } else {
        gfx->hi = 0xE3001001U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xE3001801U;
        gfx->lo = 0U;
        gfx++;

        gfx->hi = 0xE3001A01U;
        gfx->lo = 0U;
        gfx++;
    }

    gfx->hi = 0xE3000F00U;
    gfx->lo = 0U;
    gfx++;

    gfx->hi = 0xE3000D01U;
    gfx->lo = 0U;
    gfx++;

    gfx->hi = 0xE3001201U;
    gfx->lo = 0x2000U;
    gfx++;

    gfx->hi = 0xDF000000U;
    gfx->lo = 0U;

    return osVirtualToPhysical(dl_start);
}

void *WorldGen_Step_0128(void *arena, void *tex_desc, s32 flags) {
    WorldGenTexLayer *layer = CoreObj_Step_0066(arena, 0, 0x30, flags);
    WorldGenDisplayListBlock *dl_block;

    if (layer == NULL) {
        return NULL;
    }

    dl_block = CoreObj_Step_0068(arena, 0, 0x100, flags + 1);
    layer->dl_block = dl_block;
    if (dl_block == NULL) {
        return NULL;
    }

    WorldGen_Leaf_0130(layer, tex_desc);
    return layer;
}

void WorldGen_Step_0129(void *layer_ptr) {
    WorldGenTexLayer *layer = layer_ptr;

    CoreObj_Leaf_0023(layer->dl_block);
    CoreObj_Leaf_0022(layer);
}

void WorldGen_Leaf_0130(void *dst, void *src) {
    WorldGenTexLayer *layer = dst;
    const WorldGenTexDesc *desc = src;
    s32 i;

    layer->display_list_addr = desc->display_list_addr;
    layer->texture_addr = desc->texture_addr;
    layer->tlut_addr = desc->tlut_addr;
    layer->tex_size_s = desc->tex_size_s;
    layer->prim_alpha = 0x80;
    layer->env_alpha = 0xFF;
    layer->combine_type = 0;
    layer->tex_size_t = desc->tex_size_t;

    for (i = 0; i < 2; i++) {
        layer->tile_mode[i] = desc->tile_mode[i];
        layer->tile_shift_s[i] = desc->tile_shift_s[i];
        layer->tile_shift_t[i] = desc->tile_shift_t[i];
        layer->tile_uls[i] = 0.0f;
        layer->tile_ult[i] = 0.0f;
    }
}

s32 WorldGen_Leaf_0131(s32 value) {
    void *raw;
    s32 *slot;

    if (value == 0) {
        return 1;
    }

    raw = &gWorkMem_0478;
    slot = raw;
    *slot = value;
    return 0;
}

s32 WorldGen_Leaf_0132(s32 value) {
    (void)value;
    return 0;
}
