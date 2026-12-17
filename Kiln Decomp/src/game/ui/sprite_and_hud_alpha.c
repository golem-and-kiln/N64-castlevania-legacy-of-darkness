/* RDP texture display-list builders, probability rolls, particle spawning, and skeletal constraint/matrix helpers. */

#include "game_api.h"
#include "ui/sprite_and_hud_alpha.h"

static UiGfxCmd *UiSprite_EmitBaseTileLoad(UiGfxCmd *cmd, s32 timg, s32 fmt, u32 width, s32 height, s32 pal0,
                                           s32 cms0, s32 cmt0, s32 masks, s32 maskt, s32 shifts0, s32 shiftt0,
                                           s32 uls0, s32 ult0, u32 *out_settile_hi) {
    u32 fmt_bits = (u32)(fmt & 7) << 21;
    u32 settimg_hi = fmt_bits | 0xFD100000U;
    u32 settile_hi = fmt_bits | 0xF5000000U;
    u32 texel_count = ((((u32)width * (u32)height) + 3U) >> 2) - 1U;
    u32 line_words = width >> 4;
    u32 dxt_denom = (line_words == 0U) ? 1U : line_words;
    u32 tile_line = (((((width >> 1) + 7U) >> 3) & 0x1FFU) << 9);
    u32 tile_mode_bits = ((u32)(cmt0 & 3) << 18) | ((u32)(maskt & 0xF) << 14) | ((u32)(shiftt0 & 0xF) << 10) |
                         ((u32)(cms0 & 3) << 8) | ((u32)(masks & 0xF) << 4) | (u32)(shifts0 & 0xF);
    u32 tile_settile_hi = settile_hi | tile_line;

    if (texel_count >= 0x7FFU) {
        texel_count = 0x7FFU;
    }

    cmd[0].w0 = settimg_hi;
    cmd[0].w1 = (u32)timg;

    cmd[1].w0 = settile_hi | 0x00100000U;
    cmd[1].w1 = 0x07000000U | tile_mode_bits;

    cmd[2].w0 = 0xE6000000U;
    cmd[2].w1 = 0U;

    cmd[3].w0 = 0xF3000000U;
    cmd[3].w1 = 0x07000000U | ((texel_count & 0xFFFU) << 12) | (((dxt_denom + 0x7FFU) / dxt_denom) & 0xFFFU);

    cmd[4].w0 = 0xE7000000U;
    cmd[4].w1 = 0U;

    cmd[5].w0 = tile_settile_hi;
    cmd[5].w1 = ((u32)(pal0 & 0xF) << 20) | tile_mode_bits;

    cmd[6].w0 = 0xF2000000U | ((u32)(uls0 & 0xFFF) << 12) | (u32)(ult0 & 0xFFF);
    cmd[6].w1 = ((((width - 1U) * 4U) & 0xFFFU) << 12) | ((u32)((height - 1) * 4) & 0xFFFU);

    *out_settile_hi = tile_settile_hi;
    return &cmd[7];
}

static s32 UiSprite_CountTrailingZeros(u32 value) {
    s32 bit_index = 0;

    if ((value & 1U) == 0U) {
        do {
            bit_index += 1;
        } while (((1U << bit_index) & value) == 0U);
    }
    return bit_index;
}

void *UiSprite_Step_0027(void *dl, s32 timg, s32 fmt, s32 siz, u32 width, s32 height, s32 pal0, s32 pal1,
                         s32 shifts0, s32 shiftt0, s32 shifts1, s32 shiftt1, s32 uls0, s32 ult0, s32 uls1, s32 ult1,
                         s32 flags) {
    UiGfxCmd *cmd = dl;
    s32 cms0 = ((flags & 2) != 0) ? 1 : 0;
    s32 cmt0 = ((flags & 4) != 0) ? 1 : 0;
    s32 masks = UiSprite_CountTrailingZeros(width);
    s32 maskt = UiSprite_CountTrailingZeros((u32)height);

    if ((flags & 0x20) == 0) {
        cmd->w0 = 0xE7000000U;
        cmd->w1 = 0U;
        cmd += 1;
    }

    if ((flags & 1) != 0) {
        if (siz != 0) {
            cmd = UiSprite_Leaf_0035(cmd, timg, 0, fmt, siz, (s32)width, height, pal0, cms0, cmt0, masks, maskt,
                                     shifts0, shiftt0, uls0, ult0);
        } else {
            u32 unused_hi = 0U;
            cmd = UiSprite_EmitBaseTileLoad(cmd, timg, fmt, width, height, pal0, cms0, cmt0, masks, maskt, shifts0,
                                            shiftt0, uls0, ult0, &unused_hi);
        }
    } else {
        s32 cms1 = ((flags & 8) != 0) ? 1 : 0;
        s32 cmt1 = ((flags & 0x10) != 0) ? 1 : 0;

        if (siz != 0) {
            cmd = UiSprite_Leaf_0036(cmd, timg, 0, 1, fmt, siz, (s32)width, height, pal0, pal1, cms0, cmt0, cms1,
                                     cmt1, masks, maskt, shifts0, shiftt0, shifts1, shiftt1, uls0, ult0, uls1, ult1);
        } else {
            u32 settile_hi = 0U;
            cmd = UiSprite_EmitBaseTileLoad(cmd, timg, fmt, width, height, pal0, cms0, cmt0, masks, maskt, shifts0,
                                            shiftt0, uls0, ult0, &settile_hi);
            cmd[0].w0 = settile_hi;
            cmd[0].w1 = ((u32)(pal1 & 0xF) << 20) | 0x01000000U | ((u32)(cmt1 & 3) << 18) |
                        ((u32)(maskt & 0xF) << 14) | ((u32)(shiftt1 & 0xF) << 10) | ((u32)(cms1 & 3) << 8) |
                        ((u32)(masks & 0xF) << 4) | (u32)(shifts1 & 0xF);
            cmd[1].w0 = 0xF2000000U | ((u32)(uls1 & 0xFFF) << 12) | (u32)(ult1 & 0xFFF);
            cmd[1].w1 = ((((width - 1U) * 4U) & 0xFFFU) << 12) | 0x01000000U | ((u32)((height - 1) * 4) & 0xFFFU);
            cmd += 2;
        }
    }

    if ((flags & 0x40) == 0) {
        cmd->w0 = 0xDF000000U;
        cmd->w1 = 0U;
        cmd += 1;
    }

    return cmd;
}

s32 UiSprite_Step_0028(s8 denom) {
    u8 val = (u8)denom;
    u8 invert;
    u8 ones;
    s32 res;

    if (val == 0U) {
        return 0;
    }
    if (val >= 0x10U) {
        return 1;
    }

    invert = (val >= 9U) ? 1U : 0U;
    if (invert != 0U) {
        val = (u8)(0x10U - val);
    }

    ones = (u8)UiSprite_Leaf_0029(CoreObj_Leaf_0102(0x8000));
    res = UiSprite_Step_0030((s8)val, ones) & 0xFF;
    if (invert != 0U) {
        res = (res == 0) ? 1 : 0;
    }
    return res;
}

s32 UiSprite_Leaf_0029(s32 mask) {
    s32 ones = 0;
    s32 bit = 0x8000;

    do {
        if ((bit & mask) != 0) {
            ones = (ones + 1) & 0xFF;
        }
        bit = (bit >> 1) & 0xFFFF;
    } while (bit != 0);

    return (ones + 1) & 0xFF;
}

s32 UiSprite_Step_0030(s8 denom, u8 target) {
    s32 d = (u8)denom;
    u8 step = (u8)(0x10 / d);
    s32 rand_val;
    s32 offset;
    u8 count;
    s32 matched;

    if (d >= 2) {
        rand_val = CoreObj_Leaf_0102((s32)step);
    } else {
        rand_val = CoreObj_Leaf_0102(0x10);
    }

    offset = (s32)(s8)(-rand_val);
    count = (u8)d;
    do {
        s32 candidate = ((s32)step * (s32)count) + offset;
        count = (u8)(count - 1U);
        matched = (candidate == (s32)target) ? 1 : 0;
    } while ((matched == 0) && (count != 0U));

    return matched;
}

s32 UiSprite_Math_0031(f32 percent) {
    return UiSprite_Math_0032(percent, CoreObj_Leaf_0102(0x8000), 0x8000);
}

s32 UiSprite_Math_0032(f32 percent, s32 offset, s32 scale) {
    f64 pct = (f64)percent;
    s32 invert = 0;
    s32 sample;
    s32 hit;

    if (pct >= 100.0) {
        return 1;
    }
    if (pct <= 0.0) {
        return 0;
    }

    if (pct > 50.0) {
        invert = 1;
        percent = (f32)(100.0 - pct);
    }

    sample = offset + CoreObj_Leaf_0102(scale & 0xFFFF);
    if (sample >= scale) {
        sample -= scale;
    }

    hit = (sample < (s32)(((f64)((f32)scale * percent)) / 100.0)) ? 1 : 0;
    if (invert != 0) {
        hit = (hit == 0) ? 1 : 0;
    }
    return hit;
}

void UiSprite_Math_0033(void *pos_ptr, s32 mode, f32 chance) {
    Vec3f *pos = pos_ptr;
    UiRenderQuery query;

    GfxRender_Math_0090(pos, &query);
    if ((query.flags & 0x800U) != 0U) {
        f32 abs_delta = (query.delta_y < 0.0f) ? -query.delta_y : query.delta_y;
        if (abs_delta < 50.0f) {
            s16 *surface_flags = query.surface_flags;
            if (((query.flags & 0x200U) == 0U) || (surface_flags == NULL) ||
                (Memory_IsInArenaBounds(surface_flags) == 0) || ((*surface_flags & 0x800) == 0)) {
                UiSprite_Math_0034(pos->x, pos->y, pos->z, query.surface_y, mode, chance);
            }
        }
    }
}

void UiSprite_Math_0034(f32 x, f32 y, f32 z, f32 threshold_y, s32 type_arg, f32 chance) {
    s16 effect_id;
    s32 roll;
    void *raw_432 = &gWorkMem_0432;
    void *raw_201 = &gWorkMem_0201;
    void *raw_488 = &gWorkMem_0488;
    void *raw_421 = &gWorkMem_0421;
    void *raw_tbl = &gStaticData_0273;
    const u32 *work_flags = raw_432;
    u32 *cycle_counter = raw_201;
    const s16 *phase_state = raw_488;
    const u16 *table_base = raw_421;
    const s16 *effect_table = raw_tbl;

    if (y < threshold_y) {
        return;
    }

    effect_id = (s16)(type_arg & 0x7FFFFFFF);
    roll = CoreObj_Leaf_0102(100);
    if ((effect_id != 0) && ((f64)chance < 100.0) && (chance < (f32)roll)) {
        effect_id = 0;
    }

    if (effect_id == 0) {
        if (CoreObj_Leaf_0102(100) < 5) {
            if (((*work_flags & 0x40U) != 0U) && ((*cycle_counter & 3U) >= 2U) && (CoreObj_Leaf_0102(100) < 0x4B)) {
                effect_id = 0x10;
                *cycle_counter += 1U;
            } else {
                effect_id = (s16)(0x10U - (*cycle_counter & 3U));
                *cycle_counter += 1U;
            }
        }
    }

    if ((effect_id == 0) && (*phase_state < 2)) {
        s32 limit = (*phase_state != 0) ? 6 : 0xF;
        if (CoreObj_Leaf_0102(100) < limit) {
            effect_id = 0xC;
        }
    }

    if (effect_id == 0) {
        s32 thresh;
        if ((type_arg == 0) && (chance != 0.0f)) {
            thresh = (s32)chance;
        } else {
            thresh = ((GfxVfx_Leaf_0198() & 1) != 0) ? 0x14 : 0x32;
        }
        if (roll < thresh) {
            effect_id = effect_table[(*table_base + (u32)roll) & 0xFU];
        }
    }

    if (effect_id != 0) {
        CvlObjectNode *obj = ObjectNode_CreateChild(CoreObj_Step_0056(0x1AE), 0x27);
        if (obj != NULL) {
            UiEffectSpriteNode *fx = CoreObj_Step_0067(obj, 0, 0x20U, 0xF);
            if (fx != NULL) {
                fx->effect_id = effect_id;
                fx->pos.x = x;
                fx->pos.y = y;
                fx->pos.z = z;
                fx->state_flags = 0x4001;
                obj->pos.y = threshold_y;
                return;
            }
            obj->callback(obj);
        }
    }
}

void *UiSprite_Leaf_0035(void *dl, s32 timg, s32 tile, s32 fmt, s32 siz, s32 width, s32 height, s32 pal, s32 cms,
                         s32 cmt, s32 masks, s32 maskt, s32 shifts, s32 shiftt, s32 uls, s32 ult) {
    UiGfxCmd *cmd = dl;
    void *raw_50 = &gStaticData_0274;
    void *raw_54 = &gStaticData_0275;
    void *raw_5c = &gStaticData_0276;
    void *raw_60 = &gStaticData_0277;
    void *raw_64 = &gStaticData_0278;
    void *raw_68 = &gStaticData_0279;
    const u8 *tbl_50 = raw_50;
    const u8 *tbl_54 = raw_54;
    const u8 *tbl_5c = raw_5c;
    const u8 *tbl_60 = raw_60;
    const u8 *tbl_64 = raw_64;
    const u8 *tbl_68 = raw_68;
    u32 load_siz_bits = (u32)(tbl_60[siz] & 3U) << 19;
    u32 fmt_bits = (u32)(fmt & 7) << 21;
    u32 tile_mode_bits = ((u32)(cmt & 3) << 18) | ((u32)(maskt & 0xF) << 14) | ((u32)(shiftt & 0xF) << 10) |
                         ((u32)(cms & 3) << 8) | ((u32)(masks & 0xF) << 4) | (u32)(shifts & 0xF);
    u32 texel_count = ((((u32)(width * height) + tbl_68[siz]) >> tbl_64[siz]) - 1U);
    u32 line_words = ((u32)tbl_54[siz] * (u32)width) >> 3;
    u32 dxt_denom = (line_words == 0U) ? 1U : line_words;
    u32 tile_bits = (u32)(tile & 7) << 24;

    if (texel_count >= 0x7FFU) {
        texel_count = 0x7FFU;
    }

    cmd[0].w0 = load_siz_bits | 0xFD000000U | fmt_bits;
    cmd[0].w1 = (u32)timg;

    cmd[1].w0 = load_siz_bits | 0xF5000000U | fmt_bits;
    cmd[1].w1 = 0x07000000U | tile_mode_bits;

    cmd[2].w0 = 0xE6000000U;
    cmd[2].w1 = 0U;

    cmd[3].w0 = 0xF3000000U;
    cmd[3].w1 = (((dxt_denom + 0x7FFU) / dxt_denom) & 0xFFFU) | 0x07000000U | ((texel_count & 0xFFFU) << 12);

    cmd[4].w0 = 0xE7000000U;
    cmd[4].w1 = 0U;

    cmd[5].w0 = ((((((u32)tbl_5c[siz] * (u32)width) + 7U) >> 3) & 0x1FFU) << 9) | 0xF5000000U | fmt_bits |
                ((u32)(tbl_50[siz] & 3U) << 19);
    cmd[5].w1 = tile_bits | ((u32)(pal & 0xF) << 20) | tile_mode_bits;

    cmd[6].w0 = ((u32)(uls & 0xFFF) << 12) | 0xF2000000U | (u32)(ult & 0xFFF);
    cmd[6].w1 = tile_bits | ((((u32)(width - 1) * 4U) & 0xFFFU) << 12) | (((u32)(height - 1) * 4U) & 0xFFFU);

    return &cmd[7];
}

void *UiSprite_Leaf_0036(void *dl, s32 timg, s32 tile0, s32 tile1, s32 fmt, s32 siz, s32 width, s32 height, s32 pal0,
                         s32 pal1, s32 cms0, s32 cmt0, s32 cms1, s32 cmt1, s32 masks0, s32 maskt0, s32 shifts0,
                         s32 shiftt0, s32 shifts1, s32 shiftt1, s32 uls0, s32 ult0, s32 uls1, s32 ult1) {
    UiGfxCmd *cmd = dl;
    void *raw_50 = &gStaticData_0274;
    void *raw_54 = &gStaticData_0275;
    void *raw_5c = &gStaticData_0276;
    void *raw_60 = &gStaticData_0277;
    void *raw_64 = &gStaticData_0278;
    void *raw_68 = &gStaticData_0279;
    const u8 *tbl_50 = raw_50;
    const u8 *tbl_54 = raw_54;
    const u8 *tbl_5c = raw_5c;
    const u8 *tbl_60 = raw_60;
    const u8 *tbl_64 = raw_64;
    const u8 *tbl_68 = raw_68;
    u32 load_siz_bits = (u32)(tbl_60[siz] & 3U) << 19;
    u32 fmt_bits = (u32)(fmt & 7) << 21;
    u32 mask_bits = ((u32)(maskt0 & 0xF) << 14) | ((u32)(masks0 & 0xF) << 4);
    u32 tile0_mode_bits = ((u32)(cmt0 & 3) << 18) | ((u32)(shiftt0 & 0xF) << 10) | ((u32)(cms0 & 3) << 8) |
                          (u32)(shifts0 & 0xF) | mask_bits;
    u32 texel_count = ((((u32)(width * height) + tbl_68[siz]) >> tbl_64[siz]) - 1U);
    u32 line_words = ((u32)tbl_54[siz] * (u32)width) >> 3;
    u32 dxt_denom = (line_words == 0U) ? 1U : line_words;
    u32 tile_settile_w0 = ((((((u32)tbl_5c[siz] * (u32)width) + 7U) >> 3) & 0x1FFU) << 9) | 0xF5000000U | fmt_bits |
                          ((u32)(tbl_50[siz] & 3U) << 19);
    u32 tile0_bits = (u32)(tile0 & 7) << 24;
    u32 tile1_bits = (u32)(tile1 & 7) << 24;
    u32 size_s = (((u32)(width - 1) * 4U) & 0xFFFU) << 12;
    u32 size_t = ((u32)(height - 1) * 4U) & 0xFFFU;

    if (texel_count >= 0x7FFU) {
        texel_count = 0x7FFU;
    }

    cmd[0].w0 = load_siz_bits | 0xFD000000U | fmt_bits;
    cmd[0].w1 = (u32)timg;

    cmd[1].w0 = load_siz_bits | 0xF5000000U | fmt_bits;
    cmd[1].w1 = 0x07000000U | tile0_mode_bits;

    cmd[2].w0 = 0xE6000000U;
    cmd[2].w1 = 0U;

    cmd[3].w0 = 0xF3000000U;
    cmd[3].w1 = (((dxt_denom + 0x7FFU) / dxt_denom) & 0xFFFU) | 0x07000000U | ((texel_count & 0xFFFU) << 12);

    cmd[4].w0 = 0xE7000000U;
    cmd[4].w1 = 0U;

    cmd[5].w0 = tile_settile_w0;
    cmd[5].w1 = tile0_bits | ((u32)(pal0 & 0xF) << 20) | tile0_mode_bits;

    cmd[6].w0 = ((u32)(uls0 & 0xFFF) << 12) | 0xF2000000U | (u32)(ult0 & 0xFFF);
    cmd[6].w1 = tile0_bits | size_s | size_t;

    cmd[7].w0 = tile_settile_w0;
    cmd[7].w1 = tile1_bits | ((u32)(pal1 & 0xF) << 20) | ((u32)(cmt1 & 3) << 18) | ((u32)(shiftt1 & 0xF) << 10) |
                ((u32)(cms1 & 3) << 8) | (u32)(shifts1 & 0xF) | mask_bits;

    cmd[8].w0 = ((u32)(uls1 & 0xFFF) << 12) | 0xF2000000U | (u32)(ult1 & 0xFFF);
    cmd[8].w1 = tile1_bits | size_s | size_t;

    return &cmd[9];
}

void UiSprite_Leaf_0037(void *constraint_ptr, void *samples_a_ptr, void *samples_b_ptr, void *out_vec_ptr) {
    const UiConstraintEntry *entry = constraint_ptr;
    const UiJointSample *samples_a = samples_a_ptr;
    const UiJointSample *samples_b = samples_b_ptr;
    Vec3f *out = out_vec_ptr;
    u8 idx = entry->dst_index;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 len;

    out->x = (f32)(samples_a[idx].x - samples_b[idx].x);
    dx = out->x;
    out->y = (f32)(samples_a[idx].y - samples_b[idx].y);
    dy = out->y;
    out->z = (f32)(samples_a[idx].z - samples_b[idx].z);
    dz = out->z;
    len = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));
    if (len != 0.0f) {
        f32 mag;
        if (len < 100.0f) {
            u16 angle = (u16)(u32)(((f64)len / 100.0) * 16384.0);
            mag = (f32)(((f64)((f32)sins(angle) / 32768.0f)) * 7.0);
        } else {
            mag = 15.0f;
        }
        out->x = ((out->x / len) * mag) * 1.0f;
        out->y = ((out->y / len) * mag) * 1.0f;
        out->z = ((out->z / len) * mag) * 1.0f;
    }
}

void UiSprite_Leaf_0038(void *dst_ptr, void *src_ptr, void *constraint_ptr, void *delta_ptr) {
    UiJointSample *dst_samples = dst_ptr;
    const UiJointSample *src_samples = src_ptr;
    const UiConstraintEntry *entry = constraint_ptr;
    const Vec3f *delta = delta_ptr;
    u8 idx0 = entry->src_index;
    u8 idx1 = entry->dst_index;
    f32 scale = entry->scale;
    f32 rest_dx = (f32)(src_samples[idx0].x - src_samples[idx1].x);
    f32 rest_dy = (f32)(src_samples[idx0].y - src_samples[idx1].y);
    f32 rest_dz = (f32)(src_samples[idx0].z - src_samples[idx1].z);
    f32 rest_len = __osSdkHelper_118((rest_dz * rest_dz) + ((rest_dx * rest_dx) + (rest_dy * rest_dy)));
    f32 nx = (delta->x * scale) + (f32)dst_samples[idx1].x;
    f32 ny = (delta->y * scale) + (f32)dst_samples[idx1].y;
    f32 nz = (delta->z * scale) + (f32)dst_samples[idx1].z;
    f32 cur_dx = nx - (f32)dst_samples[idx0].x;
    f32 cur_dy = ny - (f32)dst_samples[idx0].y;
    f32 cur_dz = nz - (f32)dst_samples[idx0].z;
    f32 cur_len = __osSdkHelper_118((cur_dz * cur_dz) + ((cur_dx * cur_dx) + (cur_dy * cur_dy)));

    if (cur_len != 0.0f) {
        f32 ratio = rest_len / cur_len;
        f64 inv_ratio = 1.0 - (f64)ratio;
        dst_samples[idx1].x = (s16)((f64)(nx * ratio) + (inv_ratio * (f64)(f32)dst_samples[idx0].x));
        dst_samples[idx1].y = (s16)((f64)(ny * ratio) + (inv_ratio * (f64)(f32)dst_samples[idx0].y));
        dst_samples[idx1].z = (s16)((f64)(nz * ratio) + (inv_ratio * (f64)(f32)dst_samples[idx0].z));
    }
}

s32 UiSprite_Step_0039(void *state_ptr) {
    UiDeformState *state = state_ptr;
    const UiConstraintEntry *entry = state->constraints;
    void *raw_400 = &gWorkMem_0400;
    const s16 *frame_idx = raw_400;
    UiJointSample *dst_samples = state->frame_table->frames[*frame_idx];

    while (entry->src_index != 0xFFU) {
        u8 idx = entry->dst_index;
        dst_samples[idx].x = state->base_samples[idx].x;
        dst_samples[idx].y = state->base_samples[idx].y;
        dst_samples[idx].z = state->base_samples[idx].z;
        entry += 1;
    }

    return UiSprite_Leaf_0043(state);
}

s32 UiSprite_Step_0040(void *state_ptr, void *delta_ptr) {
    UiDeformState *state = state_ptr;
    UiConstraintEntry *entry = state->constraints;
    UiJointSample *src_samples = state->base_samples;
    void *raw_400 = &gWorkMem_0400;
    const s16 *frame_idx = raw_400;
    UiJointSample *dst_samples = state->frame_table->frames[*frame_idx];

    while (entry->src_index != 0xFFU) {
        UiSprite_Leaf_0038(dst_samples, src_samples, entry, delta_ptr);
        entry += 1;
    }

    return UiSprite_Leaf_0043(state);
}

s32 UiSprite_Step_0041(void *state_ptr) {
    UiDeformState *state = state_ptr;
    UiConstraintEntry *entry = state->constraints;
    UiJointSample *src_samples = state->base_samples;
    void *raw_400 = &gWorkMem_0400;
    const s16 *frame_idx = raw_400;
    UiJointSample *dst_samples = state->frame_table->frames[*frame_idx];
    Vec3f delta;

    while (entry->src_index != 0xFFU) {
        UiSprite_Leaf_0037(entry, src_samples, dst_samples, &delta);
        UiSprite_Leaf_0038(dst_samples, src_samples, entry, &delta);
        entry += 1;
    }

    return UiSprite_Leaf_0043(state);
}

void *UiSprite_Step_0042(void *owner, void *state_ptr, void *src_samples, s32 sample_bytes, s32 work_bytes) {
    UiDeformState *state = state_ptr;
    void *raw_400 = &gWorkMem_0400;
    void *raw_401 = &gWorkMem_0401;
    const s16 *frame_cur = raw_400;
    const s16 *frame_prev = raw_401;
    void *table_raw;

    table_raw = CoreObj_Step_0068(owner, 0U, sample_bytes, 0xD);
    state->frame_table = table_raw;
    if (table_raw == NULL) {
        return NULL;
    }

    CoreObj_Leaf_0011(src_samples, state->frame_table->frames[*frame_prev], (u32)sample_bytes);
    CoreObj_Leaf_0011(src_samples, state->frame_table->frames[*frame_cur], (u32)sample_bytes);
    if (gGameState.state_field_0024 == 3) {
        CoreObj_Leaf_0011(src_samples, state->frame_table->frames[gGameState.state_field_0030], (u32)sample_bytes);
    }

    state->work_buf = CoreObj_Step_0068(owner, 0U, work_bytes, 0xE);
    if (state->work_buf == NULL) {
        return NULL;
    }

    return state;
}

s32 UiSprite_Leaf_0043(void *state_ptr) {
    UiDeformState *state = state_ptr;
    const UiCopyPair *pair = state->copy_pairs;
    void *raw_400 = &gWorkMem_0400;
    const s16 *frame_idx = raw_400;

    if (pair != NULL) {
        UiJointSample *samples = state->frame_table->frames[*frame_idx];
        while (pair->src_index != 0xFFU) {
            u8 src = pair->src_index;
            u8 dst = pair->dst_index;
            samples[dst].x = samples[src].x;
            samples[dst].y = samples[src].y;
            samples[dst].z = samples[src].z;
            pair += 1;
        }
    }

    return 0;
}

void UiSprite_Leaf_0044(void *mtx_ptr, void *in_vec_ptr, void *out_vec_ptr) {
    const UiMat4 *mtx = mtx_ptr;
    const Vec3f *in_vec = in_vec_ptr;
    Vec3f *out_vec = out_vec_ptr;

    out_vec->x = mtx->m[3][0] + ((mtx->m[0][0] * in_vec->x) + (mtx->m[1][0] * in_vec->y) + (mtx->m[2][0] * in_vec->z));
    out_vec->y = mtx->m[3][1] + ((mtx->m[0][1] * in_vec->x) + (mtx->m[1][1] * in_vec->y) + (mtx->m[2][1] * in_vec->z));
    out_vec->z = mtx->m[3][2] + ((mtx->m[0][2] * in_vec->x) + (mtx->m[1][2] * in_vec->y) + (mtx->m[2][2] * in_vec->z));
}

void UiSprite_Math_0045(void *mtx_ptr) {
    UiMat4 *mtx = mtx_ptr;
    UiMat4 copy;
    s32 row;
    s32 col;

    CoreObj_Leaf_0011(mtx, &copy, (u32)sizeof(copy));
    for (row = 0; row < 4; row++) {
        for (col = 0; col < 4; col++) {
            mtx->m[row][col] = copy.m[col][row];
        }
    }
}

void UiSprite_Step_0046(void *mtx_ptr, void *target_ptr) {
    UiTransformTarget *target = target_ptr;

    CoreObj_Leaf_0011(&target->matrix, mtx_ptr, (u32)sizeof(UiMat4));
}

void *UiSprite_Math_0047(void *out_mtx_ptr, void *target_ptr) {
    UiTransformTarget *target = target_ptr;
    Vec3f trans;
    Vec3f scale;
    UiRotationParam rot;
    UiMat4 inv_mtx;
    void *raw_977 = &gStaticData_0977;
    void *raw_978 = &gStaticData_0978;
    const f32 *eps_x = raw_977;
    const f32 *eps_yz = raw_978;

    CoreObj_Math_0088(&target->matrix, &trans, &rot, &scale);

    trans.x = -trans.x;
    trans.y = -trans.y;
    trans.z = -trans.z;

    if (scale.x == 0.0f) {
        scale.x += *eps_x;
    }
    scale.x = 1.0f / scale.x;

    if (scale.y == 0.0f) {
        scale.y += *eps_yz;
    }
    scale.y = 1.0f / scale.y;

    if (scale.z == 0.0f) {
        scale.z += *eps_yz;
    }
    scale.z = 1.0f / scale.z;

    CoreObj_Math_0085(&inv_mtx, &rot, &scale);
    UiSprite_Math_0045(&inv_mtx);
    return CoreObj_Math_0081(&trans, &inv_mtx, out_mtx_ptr);
}

void UiSprite_Step_0048(void *fwd_mtx_ptr, void *inv_mtx_ptr, void *target_ptr) {
    UiSprite_Step_0046(fwd_mtx_ptr, target_ptr);
    UiSprite_Math_0047(inv_mtx_ptr, target_ptr);
}
