/* Hierarchical bone scale keyframe interpolation and frame-sequence stepping utilities. */

#include "game_api.h"
#include "core/math_and_lists_beta.h"

#define CORE_SCALE_UNIT 0.001
#define CORE_NODE_FLAG_SKIP 0x8
#define CORE_NODE_FLAG_STOP 0x800

#define CORE_SEQ_FLAG_WRAP_CHECK 0x01U
#define CORE_SEQ_FLAG_MODE_U32 0x08U
#define CORE_SEQ_FLAG_LOOPED 0x20U
#define CORE_SEQ_FLAG_HALTED 0x40U
#define CORE_SEQ_FLAG_FINISHED 0x80U

static f32 core_clamp_unit_blend(f32 blend) {
    f64 wide = blend;

    if (wide < 0.0) {
        blend = 0.0f;
        wide = 0.0;
    }
    if (wide > 1.0) {
        blend = 1.0f;
    }
    return blend;
}

static void core_store_global_blend(f32 blend) {
    void *work_raw = &gWorkMem_0418;
    f32 *blend_slot = work_raw;

    *blend_slot = blend;
}

static f32 core_get_global_blend(void) {
    void *gs_raw = &gGameState;
    CoreAnimGameState *gs = gs_raw;

    return gs->anim_blend;
}

static void core_decode_scale_keyframe(const CoreScaleKeyframe *kf, f64 *out_x, f64 *out_y, f64 *out_z) {
    s32 word0 = kf->word0;
    u32 word1 = kf->word1;
    u32 y_bits = (u32)((s32)((u32)word0 << 20) >> 12) | (word1 >> 24);
    f32 y_val = (f32)y_bits;

    *out_x = (f64)(word0 >> 12) * CORE_SCALE_UNIT;
    *out_y = (f64)y_val * CORE_SCALE_UNIT;
    *out_z = (f64)((s32)(word1 << 8) >> 12) * CORE_SCALE_UNIT;
}

static void core_init_scale_pair(void *anim_ptr, CoreScalePairState *pair) {
    CoreScaleAnimHeader *anim = anim_ptr;
    CoreScaleTrackHeader *track = anim->tracks;
    u8 remaining = anim->track_index;
    CoreScaleTrackHeader *next_track;
    void *kf_a_raw;
    void *kf_b_raw;

    while (remaining != 0) {
        remaining--;
        track += track->entry_count;
    }

    kf_a_raw = track + 1;
    pair->kf_a = kf_a_raw;
    pair->hold_a = track->initial_hold;

    next_track = track + track->entry_count;
    kf_b_raw = next_track + 1;
    pair->kf_b = kf_b_raw;
    pair->hold_b = next_track->initial_hold;

    pair->blend = (f32)((f64)anim->frame_num / (f64)anim->frame_den);
}

static void core_eval_scale_pair(CoreScalePairState *pair, Vec3f *out_scale) {
    f32 ax;
    f32 ay;
    f32 az;
    f64 t;

    if (pair->hold_a-- == 0) {
        CoreScaleKeyframe *kf_a = pair->kf_a;
        f64 dx;
        f64 dy;
        f64 dz;

        core_decode_scale_keyframe(kf_a, &dx, &dy, &dz);
        ax = (f32)dx;
        ay = (f32)dy;
        az = (f32)dz;
        pair->hold_a = kf_a->word1 & 0xFU;
        pair->kf_a = kf_a + 1;
    } else {
        ax = 1.0f;
        ay = 1.0f;
        az = 1.0f;
    }

    t = pair->blend;
    if (pair->hold_b-- == 0) {
        CoreScaleKeyframe *kf_b = pair->kf_b;
        f64 bx;
        f64 by;
        f64 bz;

        core_decode_scale_keyframe(kf_b, &bx, &by, &bz);
        out_scale->x = (f32)((f64)ax + ((bx - (f64)ax) * t));
        out_scale->y = (f32)((f64)ay + ((by - (f64)ay) * t));
        out_scale->z = (f32)((f64)az + ((bz - (f64)az) * t));
        pair->hold_b = kf_b->word1 & 0xFU;
        pair->kf_b = kf_b + 1;
    } else {
        out_scale->x = (f32)((f64)ax + ((1.0 - (f64)ax) * t));
        out_scale->y = (f32)((f64)ay + ((1.0 - (f64)ay) * t));
        out_scale->z = (f32)((f64)az + ((1.0 - (f64)az) * t));
    }
}

static void core_update_seq_duration(CoreSeqPlayer *seq, u32 raw_step) {
    s32 scaled = (((s32)(raw_step & 0xFFU) * (s32)seq->speed) + 7) >> 4;
    u8 clamped = (u8)scaled;

    seq->duration = clamped;
    if ((clamped == 1) && ((raw_step & 0xFFU) == 2U)) {
        seq->duration = 2;
    } else if (clamped == 0) {
        seq->duration = 1;
    }
}

void CoreMath_Step_0021(void *track_data, s32 mask) {
    CoreScaleTrackHeader *track = track_data;
    s32 hold = track->initial_hold;

    CoreMath_Math_0020(NULL, track + 1, mask & 0xFFFF, &hold);
}

void CoreMath_Step_0022(void *node_ptr, void *track_data, s32 mask) {
    CoreAnimNode *node = node_ptr;
    CoreScaleTrackHeader *track = track_data;
    s32 hold = track->initial_hold;

    CoreMath_Math_0020(node->first_child, track + 1, mask & 0xFFFF, &hold);
}

void *CoreMath_Math_0023(void *node_ptr, void *kf_ptr, u16 mask, void *hold_ptr) {
    CoreAnimNode *node = node_ptr;
    CoreScaleKeyframe *kf = kf_ptr;
    s32 *hold = hold_ptr;
    u16 filter = mask;

    while (node != NULL) {
        if (!(node->flags & CORE_NODE_FLAG_SKIP) && ((filter == 0) || (node->part_mask & filter))) {
            s32 remaining = *hold;
            f64 blend = core_get_global_blend();

            *hold = remaining - 1;
            if (remaining != 0) {
                f64 sx;
                f64 sy;
                f64 sz;

                core_decode_scale_keyframe(kf, &sx, &sy, &sz);
                node->interp_scale.x = (f32)(node->interp_scale.x + ((sx - node->interp_scale.x) * blend));
                node->interp_scale.y = (f32)(node->interp_scale.y + ((sy - node->interp_scale.y) * blend));
                node->interp_scale.z = (f32)(node->interp_scale.z + ((sz - node->interp_scale.z) * blend));
                *hold = (s32)(kf->word1 & 0xFU);
                kf++;
            } else {
                node->interp_scale.x = (f32)(node->interp_scale.x + ((1.0 - node->interp_scale.x) * blend));
                node->interp_scale.y = (f32)(node->interp_scale.y + ((1.0 - node->interp_scale.y) * blend));
                node->interp_scale.z = (f32)(node->interp_scale.z + ((1.0 - node->interp_scale.z) * blend));
            }
        }

        if (node->first_child != NULL) {
            kf = CoreMath_Math_0023(node->first_child, kf, filter, hold);
        }

        if (node->flags & CORE_NODE_FLAG_STOP) {
            break;
        }
        node = node->next_sibling;
    }

    return kf;
}

void CoreMath_Math_0024(f32 blend, void *track_data, u16 mask) {
    CoreScaleTrackHeader *track = track_data;
    s32 hold = track->initial_hold;

    core_store_global_blend(core_clamp_unit_blend(blend));
    CoreMath_Math_0023(NULL, track + 1, mask, &hold);
}

void CoreMath_Math_0025(void *node_ptr, f32 blend, void *track_data, u16 mask) {
    CoreAnimNode *node = node_ptr;
    CoreScaleTrackHeader *track = track_data;
    s32 hold = track->initial_hold;

    core_store_global_blend(core_clamp_unit_blend(blend));
    CoreMath_Math_0023(node->first_child, track + 1, mask, &hold);
}

void *CoreMath_Math_0026(void *node_ptr, void *kf_a_handle, void *kf_b_ptr, u16 mask, void *holds_ptr) {
    CoreAnimNode *node = node_ptr;
    CoreScaleKeyframe **kf_a_cursor = kf_a_handle;
    CoreScaleKeyframe *kf_b = kf_b_ptr;
    CoreScaleHoldPair *holds = holds_ptr;
    u16 filter = mask;

    while (node != NULL) {
        if (!(node->flags & CORE_NODE_FLAG_SKIP) && ((filter == 0) || (node->part_mask & filter))) {
            f32 ax;
            f32 ay;
            f32 az;
            f64 blend;

            if (holds->hold_a-- == 0) {
                CoreScaleKeyframe *kf_a = *kf_a_cursor;
                f64 dx;
                f64 dy;
                f64 dz;

                core_decode_scale_keyframe(kf_a, &dx, &dy, &dz);
                ax = (f32)dx;
                ay = (f32)dy;
                az = (f32)dz;
                holds->hold_a = kf_a->word1 & 0xFU;
                *kf_a_cursor = kf_a + 1;
            } else {
                ax = 1.0f;
                ay = 1.0f;
                az = 1.0f;
            }

            blend = core_get_global_blend();
            if (holds->hold_b-- == 0) {
                f64 bx;
                f64 by;
                f64 bz;

                core_decode_scale_keyframe(kf_b, &bx, &by, &bz);
                node->interp_scale.x = (f32)((f64)ax + ((bx - (f64)ax) * blend));
                node->interp_scale.y = (f32)((f64)ay + ((by - (f64)ay) * blend));
                node->interp_scale.z = (f32)((f64)az + ((bz - (f64)az) * blend));
                holds->hold_b = kf_b->word1 & 0xFU;
                kf_b++;
            } else {
                node->interp_scale.x = (f32)((f64)ax + ((1.0 - (f64)ax) * blend));
                node->interp_scale.y = (f32)((f64)ay + ((1.0 - (f64)ay) * blend));
                node->interp_scale.z = (f32)((f64)az + ((1.0 - (f64)az) * blend));
            }
        }

        if (node->first_child != NULL) {
            kf_b = CoreMath_Math_0026(node->first_child, kf_a_cursor, kf_b, filter, holds);
        }

        if (node->flags & CORE_NODE_FLAG_STOP) {
            break;
        }
        node = node->next_sibling;
    }

    return kf_b;
}

void CoreMath_Math_0027(void *track_a_ptr, f32 blend, void *track_b_ptr, u16 mask) {
    CoreScaleTrackHeader *track_a = track_a_ptr;
    CoreScaleTrackHeader *track_b = track_b_ptr;
    void *kf_a_raw = track_a + 1;
    CoreScaleKeyframe *kf_a = kf_a_raw;
    CoreScaleHoldPair holds;

    holds.hold_a = track_a->initial_hold;
    holds.hold_b = track_b->initial_hold;
    core_store_global_blend(core_clamp_unit_blend(blend));
    CoreMath_Math_0026(NULL, &kf_a, track_b + 1, mask, &holds);
}

void CoreMath_Math_0028(void *node_ptr, void *track_a_ptr, f32 blend, void *track_b_ptr, u16 mask) {
    CoreAnimNode *node = node_ptr;
    CoreScaleTrackHeader *track_a = track_a_ptr;
    CoreScaleTrackHeader *track_b = track_b_ptr;
    void *kf_a_raw = track_a + 1;
    CoreScaleKeyframe *kf_a = kf_a_raw;
    CoreScaleHoldPair holds;

    holds.hold_a = track_a->initial_hold;
    holds.hold_b = track_b->initial_hold;
    core_store_global_blend(core_clamp_unit_blend(blend));
    CoreMath_Math_0026(node->first_child, &kf_a, track_b + 1, mask, &holds);
}

void CoreMath_Math_0029(void *anim_ptr, s32 mask) {
    CoreScaleAnimHeader *anim = anim_ptr;
    CoreScaleTrackHeader *track = anim->tracks;
    u8 remaining = anim->track_index;
    CoreScaleTrackHeader *next_track;
    void *kf_a_raw;
    CoreScaleKeyframe *kf_a;
    CoreScaleHoldPair holds;

    core_store_global_blend((f32)((f64)anim->frame_num / (f64)anim->frame_den));
    while (remaining != 0) {
        remaining--;
        track += track->entry_count;
    }

    kf_a_raw = track + 1;
    kf_a = kf_a_raw;
    next_track = track + track->entry_count;
    holds.hold_a = track->initial_hold;
    holds.hold_b = next_track->initial_hold;
    CoreMath_Math_0026(NULL, &kf_a, next_track + 1, (u16)(mask & 0xFFFF), &holds);
}

void CoreMath_Step_0030(void *node_ptr, s32 mask) {
    CoreAnimNode *node = node_ptr;

    CoreMath_Math_0029(node->first_child, mask & 0xFFFF);
}

void CoreMath_Math_0031(void *node_ptr, void *pair_ptr, s32 mask) {
    CoreAnimNode *node = node_ptr;
    CoreScalePairState *pair = pair_ptr;
    u16 filter = (u16)(mask & 0xFFFF);

    while (node != NULL) {
        if (!(node->flags & CORE_NODE_FLAG_SKIP) && ((filter == 0) || (node->part_mask & filter))) {
            Vec3f target;
            f32 blend = core_get_global_blend();

            core_eval_scale_pair(pair, &target);
            node->interp_scale.x += (target.x - node->interp_scale.x) * blend;
            node->interp_scale.y += (target.y - node->interp_scale.y) * blend;
            node->interp_scale.z += (target.z - node->interp_scale.z) * blend;
        }

        if (node->first_child != NULL) {
            CoreMath_Math_0031(node->first_child, pair, filter);
        }

        if (node->flags & CORE_NODE_FLAG_STOP) {
            break;
        }
        node = node->next_sibling;
    }
}

void CoreMath_Math_0032(f32 blend, void *anim_ptr, s32 mask) {
    CoreScalePairState pair;

    core_store_global_blend(core_clamp_unit_blend(blend));
    core_init_scale_pair(anim_ptr, &pair);
    CoreMath_Math_0031(NULL, &pair, mask & 0xFFFF);
}

void CoreMath_Step_0033(void *node_ptr, f32 blend, s32 mask) {
    CoreAnimNode *node = node_ptr;

    CoreMath_Math_0032(blend, node->first_child, mask & 0xFFFF);
}

void CoreMath_Math_0034(void *node_ptr, void *pair_a_ptr, void *pair_b_ptr, u16 mask) {
    CoreAnimNode *node = node_ptr;
    CoreScalePairState *pair_a = pair_a_ptr;
    CoreScalePairState *pair_b = pair_b_ptr;
    u16 filter = mask;

    while (node != NULL) {
        if (!(node->flags & CORE_NODE_FLAG_SKIP) && ((filter == 0) || (node->part_mask & filter))) {
            Vec3f scale_a;
            Vec3f scale_b;
            f32 blend = core_get_global_blend();

            core_eval_scale_pair(pair_a, &scale_a);
            core_eval_scale_pair(pair_b, &scale_b);
            node->interp_scale.x = scale_a.x + ((scale_b.x - scale_a.x) * blend);
            node->interp_scale.y = scale_a.y + ((scale_b.y - scale_a.y) * blend);
            node->interp_scale.z = scale_a.z + ((scale_b.z - scale_a.z) * blend);
        }

        if (node->first_child != NULL) {
            CoreMath_Math_0034(node->first_child, pair_a, pair_b, filter);
        }

        if (node->flags & CORE_NODE_FLAG_STOP) {
            break;
        }
        node = node->next_sibling;
    }
}

void CoreMath_Math_0035(void *anim_a_ptr, f32 blend, void *anim_b_ptr, u16 mask) {
    CoreScalePairState pair_a;
    CoreScalePairState pair_b;

    core_store_global_blend(core_clamp_unit_blend(blend));
    core_init_scale_pair(anim_a_ptr, &pair_a);
    core_init_scale_pair(anim_b_ptr, &pair_b);
    CoreMath_Math_0034(NULL, &pair_a, &pair_b, mask);
}

void CoreMath_Step_0036(void *node_ptr, void *anim_b_ptr, u16 mask) {
    CoreAnimNode *node = node_ptr;

    CoreMath_Math_0035(node->first_child, 0.0f, anim_b_ptr, mask);
}

s32 CoreMath_Leaf_0037(void *seq_ptr, s32 table_unused, s32 stride) {
    CoreSeqPlayer *seq = seq_ptr;
    const s16 *table = seq->seq_u16;
    u8 flags = seq->flags;
    s32 row_base;
    s32 col_offset;
    s32 entry_idx;
    s16 entry;
    s32 event = 0;
    u8 next_tick;
    s32 next_idx;
    s16 next_entry;

    (void)table_unused;

    if (flags & CORE_SEQ_FLAG_FINISHED) {
        return -1;
    }
    if (flags & CORE_SEQ_FLAG_HALTED) {
        return -2;
    }

    col_offset = stride - 1;
    row_base = (s32)seq->frame_index * stride;
    entry_idx = row_base + col_offset;

    if (flags & CORE_SEQ_FLAG_WRAP_CHECK) {
        u8 cleared = (u8)(flags & ~CORE_SEQ_FLAG_WRAP_CHECK);
        s16 check_entry;

        seq->flags = cleared;
        check_entry = table[entry_idx];
        if (check_entry & 0x4000) {
            if (check_entry == 0x4000) {
                seq->flags = (u8)(cleared | CORE_SEQ_FLAG_FINISHED);
                return -1;
            }
            seq->flags |= CORE_SEQ_FLAG_HALTED;
            return -2;
        }
        seq->flags |= CORE_SEQ_FLAG_LOOPED;
    } else {
        seq->flags = (u8)(flags & ~CORE_SEQ_FLAG_LOOPED);
    }

    entry = table[entry_idx];
    if (entry == 0x4000) {
        seq->flags |= CORE_SEQ_FLAG_FINISHED;
        return -1;
    }

    if ((seq->tick == 0) && (entry & 0x1000)) {
        event = (entry & 0xF00) >> 8;
    }

    next_tick = (u8)(seq->tick + 1);
    if (next_tick < seq->duration) {
        seq->tick = next_tick;
        return event;
    }

    seq->tick = 0;
    if (entry & 0x2000) {
        seq->frame_index = 0;
        seq->flags |= CORE_SEQ_FLAG_WRAP_CHECK;
        next_idx = col_offset;
    } else {
        seq->frame_index = (u8)(seq->frame_index + 1);
        next_idx = entry_idx + 1 + col_offset;
        if ((table[next_idx] & 0x6000) == 0x4000) {
            seq->flags |= CORE_SEQ_FLAG_WRAP_CHECK;
        }
    }

    next_entry = table[next_idx];
    core_update_seq_duration(seq, (u32)(s32)next_entry);
    return event;
}

s32 CoreMath_Leaf_0038(void *seq_ptr, u8 table_unused, s32 stride) {
    CoreSeqPlayer *seq = seq_ptr;
    const s32 *table = seq->seq_u32;
    u8 flags = seq->flags;
    s32 row_base;
    s32 col_offset;
    s32 entry_idx;
    s32 entry;
    s32 event = 0;
    u8 next_tick;
    s32 next_idx;
    s32 next_entry;

    (void)table_unused;

    if (flags & CORE_SEQ_FLAG_FINISHED) {
        return -1;
    }
    if (flags & CORE_SEQ_FLAG_HALTED) {
        return -2;
    }

    col_offset = stride - 1;
    row_base = (s32)seq->frame_index * stride;
    entry_idx = row_base + col_offset;

    if (flags & CORE_SEQ_FLAG_WRAP_CHECK) {
        u8 cleared = (u8)(flags & ~CORE_SEQ_FLAG_WRAP_CHECK);
        s32 check_entry;

        seq->flags = cleared;
        check_entry = table[entry_idx];
        if (check_entry & 0x40000000) {
            if (check_entry == 0x40000000) {
                seq->flags = (u8)(cleared | CORE_SEQ_FLAG_FINISHED);
                return -1;
            }
            seq->flags |= CORE_SEQ_FLAG_HALTED;
            return -2;
        }
        seq->flags |= CORE_SEQ_FLAG_LOOPED;
    } else {
        seq->flags = (u8)(flags & ~CORE_SEQ_FLAG_LOOPED);
    }

    entry = table[entry_idx];
    if (entry == 0x40000000) {
        seq->flags |= CORE_SEQ_FLAG_FINISHED;
        return -1;
    }

    if ((seq->tick == 0) && (entry & 0x10000000)) {
        event = (entry & 0xFF0000) >> 16;
    }

    next_tick = (u8)(seq->tick + 1);
    if (next_tick < seq->duration) {
        seq->tick = next_tick;
        return event;
    }

    seq->tick = 0;
    if (entry & 0x20000000) {
        seq->frame_index = 0;
        seq->flags |= CORE_SEQ_FLAG_WRAP_CHECK;
        next_idx = col_offset;
    } else {
        seq->frame_index = (u8)(seq->frame_index + 1);
        next_idx = entry_idx + 1 + col_offset;
        if ((table[next_idx] & 0x60000000) == 0x40000000) {
            seq->flags |= CORE_SEQ_FLAG_WRAP_CHECK;
        }
    }

    next_entry = table[next_idx];
    core_update_seq_duration(seq, (u32)next_entry);
    return event;
}

s32 CoreMath_Step_0039(void *seq_ptr) {
    CoreSeqPlayer *seq = seq_ptr;

    if (seq->flags & CORE_SEQ_FLAG_MODE_U32) {
        if (seq->seq_u32 != NULL) {
            return CoreMath_Leaf_0041(seq, 0, seq->track_count);
        }
        return CoreMath_Leaf_0040(seq, 0, 4);
    }

    if (seq->seq_u32 != NULL) {
        return CoreMath_Leaf_0038(seq, 0, seq->track_count);
    }
    return CoreMath_Leaf_0037(seq, 0, 4);
}

s32 CoreMath_Leaf_0040(void *seq_ptr, s32 table_unused, s32 stride) {
    CoreSeqPlayer *seq = seq_ptr;
    const s16 *table = seq->seq_u16;
    u8 prev_index;
    s32 col_offset;
    s16 entry;
    s32 event = 0;
    u8 new_index;
    s16 prev_entry;

    (void)table_unused;

    if ((seq->frame_index == 0) && (seq->tick == 0)) {
        return -1;
    }

    seq->tick = (u8)(seq->tick - 1);
    seq->flags &= (u8)~(CORE_SEQ_FLAG_FINISHED | CORE_SEQ_FLAG_LOOPED);
    if ((s8)seq->tick >= 0) {
        return 0;
    }

    prev_index = seq->frame_index;
    col_offset = stride - 1;
    entry = table[((s32)prev_index * stride) + col_offset];
    if (entry & 0x1000) {
        event = (entry & 0xF00) >> 8;
    }

    new_index = (u8)(prev_index - 1);
    seq->frame_index = new_index;
    prev_entry = table[((s32)new_index * stride) + col_offset];
    core_update_seq_duration(seq, (u32)(s32)prev_entry);
    seq->tick = (u8)(seq->duration - 1);
    return event;
}

s32 CoreMath_Leaf_0041(void *seq_ptr, u8 table_unused, s32 stride) {
    CoreSeqPlayer *seq = seq_ptr;
    const s32 *table = seq->seq_u32;
    u8 prev_index;
    s32 col_offset;
    s32 entry;
    s32 event = 0;
    u8 new_index;
    s32 prev_entry;

    (void)table_unused;

    if ((seq->frame_index == 0) && (seq->tick == 0)) {
        return -1;
    }

    seq->tick = (u8)(seq->tick - 1);
    seq->flags &= (u8)~(CORE_SEQ_FLAG_FINISHED | CORE_SEQ_FLAG_LOOPED);
    if ((s8)seq->tick >= 0) {
        return 0;
    }

    prev_index = seq->frame_index;
    col_offset = stride - 1;
    entry = table[((s32)prev_index * stride) + col_offset];
    if (entry & 0x10000000) {
        event = (entry & 0xFF0000) >> 16;
    }

    new_index = (u8)(prev_index - 1);
    seq->frame_index = new_index;
    prev_entry = table[((s32)new_index * stride) + col_offset];
    core_update_seq_duration(seq, (u32)prev_entry);
    seq->tick = (u8)(seq->duration - 1);
    return event;
}

s32 CoreMath_Step_0042(void *seq_ptr) {
    CoreSeqPlayer *seq = seq_ptr;

    if (seq->seq_u32 != NULL) {
        return CoreMath_Leaf_0041(seq, 0, seq->track_count);
    }
    return CoreMath_Leaf_0040(seq, 0, 4);
}

void CoreMath_Step_0043(void *seq_ptr, s32 track_count, u16 seq_id) {
    CoreSeqPlayer *seq = seq_ptr;

    CoreObj_Leaf_0010(seq, 0x1C);
    seq->track_count = (u8)track_count;
    seq->seq_id = (u8)seq_id;
}

void CoreMath_Leaf_0044(void *seq_ptr, f32 rate) {
    CoreSeqPlayer *seq = seq_ptr;

    seq->speed = (u8)(s32)(rate * 16.0f);
}

void CoreMath_Leaf_0045(void *seq_ptr, f32 scale) {
    CoreSeqPlayer *seq = seq_ptr;
    u8 new_speed = (u8)(s32)((f32)seq->speed * scale);
    s32 dur = (((s32)seq->duration * (s32)new_speed) + 7) >> 4;

    seq->speed = new_speed;
    seq->duration = (u8)dur;
    if ((dur & 0xFF) <= 0) {
        seq->duration = 1;
    }
}

static s32 core_ptr_matches_s32(const void *ptr, s32 target) {
    s32 raw_addr = 0;

    if (ptr == NULL) {
        return target == 0;
    }
    memcpy(&raw_addr, &ptr, sizeof(raw_addr));
    return raw_addr == target;
}

s32 CoreMath_Leaf_0046(void *seq_ptr, s32 target, s32 mode) {
    CoreSeqPlayer *seq = seq_ptr;

    if (mode & 0x1000) {
        return core_ptr_matches_s32(seq->seq_u16, target);
    }
    if (mode & 0x2000) {
        return core_ptr_matches_s32(seq->seq_alt, target);
    }
    return core_ptr_matches_s32(seq->seq_u32, target);
}
