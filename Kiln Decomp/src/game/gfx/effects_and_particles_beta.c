/* Graphics effects, closest-point segment math, sprite emitters, and path probing. */
#include "game_api.h"
#include "gfx/effects_and_particles_beta.h"

static const s16 sVfxSpriteTable[1][88] = { { 0 } };
static s16 sVfxCycleCounters[16] = { 0 };

/* Classifies a segment projection parameter t: 0 (>=1), 1 (<=0), 2 (interior). */
static s32 Vfx_ClassifySegmentParam(f32 t) {
    s32 cls = 0;

    if ((f64)t < 1.0) {
        cls = 1;
        if ((f64)t > 0.0) {
            cls = 2;
        }
    }
    return cls;
}

/* Advances to the indexed sub-target node inside a primary target header. */
static VfxTargetSubNode *Vfx_GetTargetSubNode(VfxTargetHead *head, s32 index) {
    VfxTargetSubNode *sub = head->sub_list;
    s32 remaining = index - 1;

    if (index != 0 && sub != NULL) {
        do {
            sub = sub->next;
            remaining--;
        } while (remaining != 0 && sub != NULL);
    }
    return sub;
}

/* Selects a sprite ID from a descriptor when mode bits 0x3000 are present. */
static s16 Vfx_ResolveDescSpriteId(const VfxSpriteDataDesc *desc, s16 fallback) {
    if ((desc->flags & 0x3000) == 0) {
        return fallback;
    }
    return ((desc->flags & 0x2000) != 0) ? desc->sprite_id_b : desc->sprite_id_a;
}

/* Triggers archive loading when a masked sprite/archive ID is within [0x100, 0x421). */
static void Vfx_LoadArchiveIfValid(u32 raw_id, Vec3f *pos) {
    u32 archive_id = raw_id & 0x7FFFU;

    if (archive_id != 0U && archive_id >= 0x100U && archive_id < 0x421U) {
        Archive_Math_0176((u16)archive_id, pos);
    }
}

void GfxVfx_Leaf_0046(void *point_ptr, void *segment_ptr, void *dir_ptr) {
    const Vec3f *point = point_ptr;
    const VfxSegment3f *segment = segment_ptr;
    const Vec3f *dir = dir_ptr;
    void *raw_out = &gWorkMem_0170;
    VfxClosestPairResult *out = raw_out;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 denom;
    f32 proj_t;
    s32 mode;

    out->point_a = *point;
    dx = segment->pts[1].x - point->x;
    dy = segment->pts[1].y - point->y;
    dz = segment->pts[1].z - point->z;
    denom = (dir->z * dir->z) + (dir->x * dir->x) + (dir->y * dir->y);
    proj_t = -(((dir->x * dx) + (dir->y * dy) + (dir->z * dz)) / denom);

    mode = Vfx_ClassifySegmentParam(proj_t);
    if (mode != 0) {
        out->point_b = segment->pts[1];
        if (mode == 2) {
            out->point_b.x += dir->x * proj_t;
            out->point_b.y += dir->y * proj_t;
            out->point_b.z += dir->z * proj_t;
        }
    } else {
        out->point_b = segment->pts[0];
    }
}

void GfxVfx_Math_0047(void *seg_a_ptr, void *dir_a_ptr, void *seg_b_ptr, void *dir_b_ptr) {
    const VfxSegment3f *seg_a = seg_a_ptr;
    const Vec3f *dir_a = dir_a_ptr;
    const VfxSegment3f *seg_b = seg_b_ptr;
    const Vec3f *dir_b = dir_b_ptr;
    void *raw_out = &gWorkMem_0170;
    VfxClosestPairResult *out = raw_out;
    void *raw_fallback = &gStaticData_0913;
    const f32 *fallback_cos = raw_fallback;
    void *raw_thresh = &gStaticData_0914;
    const f32 *parallel_thresh = raw_thresh;
    f32 len_a;
    f32 len_b;
    f32 len_prod;
    f32 cos_theta;
    f32 abs_cos;
    f32 parallel_err;
    f32 t_a[2];
    f32 t_b[2];
    s32 idx_a;
    s32 idx_b;
    s32 i;

    len_a = __osSdkHelper_118((dir_a->z * dir_a->z) + (dir_a->x * dir_a->x) + (dir_a->y * dir_a->y));
    len_b = __osSdkHelper_118((dir_b->z * dir_b->z) + (dir_b->x * dir_b->x) + (dir_b->y * dir_b->y));
    len_prod = len_a * len_b;

    if (len_prod != 0.0f) {
        cos_theta = ((dir_b->z * dir_a->z) + (dir_a->x * dir_b->x) + (dir_a->y * dir_b->y)) / len_prod;
    } else {
        cos_theta = *fallback_cos;
    }

    abs_cos = (cos_theta >= 0.0f) ? cos_theta : -cos_theta;
    if ((f64)abs_cos >= 1.0) {
        parallel_err = (f32)((f64)abs_cos - 1.0);
    } else {
        parallel_err = (f32)(-((f64)abs_cos - 1.0));
    }

    if ((f64)parallel_err < (f64)(*parallel_thresh)) {
        f32 denom_a = (dir_a->z * dir_a->z) + (dir_a->x * dir_a->x) + (dir_a->y * dir_a->y);
        f32 denom_b = (dir_b->z * dir_b->z) + (dir_b->x * dir_b->x) + (dir_b->y * dir_b->y);

        for (i = 1; i >= 0; i--) {
            t_a[i] = -(((dir_a->x * (seg_a->pts[1].x - seg_b->pts[i].x)) +
                        (dir_a->y * (seg_a->pts[1].y - seg_b->pts[i].y)) +
                        (dir_a->z * (seg_a->pts[1].z - seg_b->pts[i].z))) /
                       denom_a);
            t_b[i] = -(((dir_b->x * (seg_b->pts[1].x - seg_a->pts[i].x)) +
                        (dir_b->y * (seg_b->pts[1].y - seg_a->pts[i].y)) +
                        (dir_b->z * (seg_b->pts[1].z - seg_a->pts[i].z))) /
                       denom_b);
        }

        idx_a = 0;
        idx_b = 0;
        if (((f64)t_a[0] > 0.0 && (f64)t_a[0] < 1.0) || ((f64)t_a[1] > 0.0 && (f64)t_a[1] < 1.0)) {
            s32 in_range = ((f64)t_a[1] > 0.0 && (f64)t_a[1] < 1.0) ? 1 : 0;
            idx_b = in_range;
            idx_a = in_range | 2;
        } else if (((f64)t_b[0] > 0.0 && (f64)t_b[0] < 1.0) || ((f64)t_b[1] > 0.0 && (f64)t_b[1] < 1.0)) {
            s32 in_range = ((f64)t_b[1] > 0.0 && (f64)t_b[1] < 1.0) ? 1 : 0;
            idx_a = in_range;
            idx_b = in_range | 2;
        }

        if (idx_a == 0 && idx_b == 0) {
            if ((f64)t_a[0] < 0.0) {
                idx_a = 1;
            }
            if ((f64)t_b[0] < 0.0) {
                idx_b = 1;
            }
        }
    } else {
        f32 ab_x = dir_a->x * dir_b->x;
        f32 ab_y = dir_a->y * dir_b->y;
        f32 ab_z = dir_a->z * dir_b->z;
        f32 bb_x = dir_b->x * dir_b->x;
        f32 bb_y = dir_b->y * dir_b->y;
        f32 bb_z = dir_b->z * dir_b->z;
        f32 bb_yz = bb_y + bb_z;
        f32 bb_xz = bb_x + bb_z;
        f32 bb_xy = bb_x + bb_y;
        f32 diff_x = seg_a->pts[1].x - seg_b->pts[1].x;
        f32 diff_y = seg_a->pts[1].y - seg_b->pts[1].y;
        f32 diff_z = seg_a->pts[1].z - seg_b->pts[1].z;
        f32 num_x = (((ab_y + ab_z) * dir_b->x) - (bb_yz * dir_a->x)) * diff_x;
        f32 num_y = (((ab_x + ab_z) * dir_b->y) - (bb_xz * dir_a->y)) * diff_y;
        f32 num_z = (((ab_x + ab_y) * dir_b->z) - (bb_xy * dir_a->z)) * diff_z;
        f32 denom = ((dir_a->x * dir_a->x * bb_yz) + (dir_a->y * dir_a->y * bb_xz) + (dir_a->z * dir_a->z * bb_xy)) -
                    (((dir_b->z * (ab_y * dir_a->z)) + (ab_x * (ab_y + ab_z))) * 2.0f);
        s32 prev_idx_b;

        t_a[0] = (num_x + num_y + num_z) / denom;
        t_b[0] = (((((dir_b->x * dir_a->x) + (dir_b->y * dir_a->y) + (dir_b->z * dir_a->z)) * t_a[0]) +
                   (dir_b->x * diff_x) + (dir_b->y * diff_y) + (dir_b->z * diff_z)) /
                  (bb_x + bb_y + bb_z));

        idx_a = Vfx_ClassifySegmentParam(t_a[0]);
        idx_b = Vfx_ClassifySegmentParam(t_b[0]);

        if (idx_a < 2 || idx_b < 2) {
            prev_idx_b = idx_b;
            if (idx_a < 2) {
                const Vec3f *pt_a = &seg_a->pts[idx_a];
                t_b[0] = -(((dir_b->x * (seg_b->pts[1].x - pt_a->x)) +
                            (dir_b->y * (seg_b->pts[1].y - pt_a->y)) +
                            (dir_b->z * (seg_b->pts[1].z - pt_a->z))) /
                           (bb_x + bb_y + bb_z));
                idx_b = Vfx_ClassifySegmentParam(t_b[0]);
            }
            if (prev_idx_b < 2) {
                const Vec3f *pt_b = &seg_b->pts[prev_idx_b];
                t_a[0] = -(((dir_a->x * (seg_a->pts[1].x - pt_b->x)) +
                            (dir_a->y * (seg_a->pts[1].y - pt_b->y)) +
                            (dir_a->z * (seg_a->pts[1].z - pt_b->z))) /
                           ((dir_a->x * dir_a->x) + (dir_a->y * dir_a->y) + (dir_a->z * dir_a->z)));
                idx_a = Vfx_ClassifySegmentParam(t_a[0]);
            }
        }
    }

    if (idx_a < 2) {
        out->point_a = seg_a->pts[idx_a];
    } else {
        f32 param = t_a[idx_a & 1];
        out->point_a.x = seg_a->pts[1].x + (param * dir_a->x);
        out->point_a.y = seg_a->pts[1].y + (param * dir_a->y);
        out->point_a.z = seg_a->pts[1].z + (param * dir_a->z);
    }

    if (idx_b < 2) {
        out->point_b = seg_b->pts[idx_b];
    } else {
        f32 param = t_b[idx_b & 1];
        out->point_b.x = seg_b->pts[1].x + (param * dir_b->x);
        out->point_b.y = seg_b->pts[1].y + (param * dir_b->y);
        out->point_b.z = seg_b->pts[1].z + (param * dir_b->z);
    }
}

void *GfxVfx_Math_0048(void *obj_ptr, void *out_ptr) {
    VfxOwnerObj *obj = obj_ptr;
    VfxFigureWrapper *fig;
    VfxTargetHead *head;
    VfxTargetSubNode *sub;
    const Vec3f *pos_a;
    const Vec3f *pos_b;
    Vec3f *out = out_ptr;
    s16 flags;

    if (Memory_IsInArenaBounds(obj_ptr) == 0) {
        return NULL;
    }

    fig = obj->target;
    if (fig == NULL) {
        return NULL;
    }

    head = fig->head;
    if (head == NULL) {
        return NULL;
    }

    flags = head->flags;
    if ((flags & 0x3000) == 0) {
        return NULL;
    }

    if ((flags & 0x1000) != 0) {
        if ((flags & 0x60) == 0) {
            return NULL;
        }
        pos_a = &head->pos_a;
        pos_b = &head->pos_b;
    } else {
        sub = head->sub_list;
        if (sub == NULL) {
            return NULL;
        }
        flags = sub->flags;
        if ((flags & 0x60) == 0) {
            return NULL;
        }
        pos_a = &sub->pos_a;
        pos_b = &sub->pos_b;
    }

    if (out == NULL) {
        void *raw = &gWorkMem_0178;
        out = raw;
    }

    *out = *pos_a;
    if ((flags & 7) == 1) {
        out->x += (pos_b->x - pos_a->x) / 2.0f;
        out->y += (pos_b->y - pos_a->y) / 2.0f;
        out->z += (pos_b->z - pos_a->z) / 2.0f;
    }

    return out;
}

void *GfxVfx_Step_0049(void *obj_ptr, s32 index, void *is_primary_ptr) {
    VfxOwnerObj *obj = obj_ptr;
    VfxFigureWrapper *fig;
    VfxTargetHead *head;
    VfxTargetSubNode *sub;
    s32 *is_primary = is_primary_ptr;

    if (Memory_IsInArenaBounds(obj_ptr) == 0) {
        return NULL;
    }

    fig = obj->target;
    if (((u32)(size_t)fig >> 28) != 8U) {
        return NULL;
    }

    head = fig->head;
    if (((u32)(size_t)head >> 28) != 8U) {
        return NULL;
    }

    if ((head->flags & 0x3000) == 0) {
        return NULL;
    }

    if ((head->flags & 0x1000) != 0) {
        if (is_primary != NULL) {
            *is_primary = 1;
        }
        return head;
    }

    sub = Vfx_GetTargetSubNode(head, index);
    if (is_primary != NULL) {
        *is_primary = 0;
    }
    return sub;
}

void *GfxVfx_Math_0050(void *obj_ptr, void *out_ptr, s32 index) {
    VfxOwnerObj *obj = obj_ptr;
    VfxFigureWrapper *fig;
    VfxTargetHead *head;
    VfxTargetSubNode *sub;
    const Vec3f *pos_a;
    const Vec3f *pos_b;
    Vec3f *out = out_ptr;
    s16 flags;

    if (Memory_IsInArenaBounds(obj_ptr) == 0) {
        return NULL;
    }

    fig = obj->target;
    if (((u32)(size_t)fig >> 28) != 8U) {
        return NULL;
    }

    head = fig->head;
    if (((u32)(size_t)head >> 28) != 8U) {
        return NULL;
    }

    flags = head->flags;
    if ((flags & 0x3000) == 0) {
        return NULL;
    }

    if ((flags & 0x1000) != 0) {
        if ((flags & 0x60) == 0) {
            return NULL;
        }
        pos_a = &head->pos_a;
        pos_b = &head->pos_b;
    } else {
        sub = Vfx_GetTargetSubNode(head, index);
        if (sub == NULL) {
            return NULL;
        }
        flags = sub->flags;
        if ((flags & 0x60) == 0) {
            return NULL;
        }
        pos_a = &sub->pos_a;
        pos_b = &sub->pos_b;
    }

    if (out == NULL) {
        void *raw = &gWorkMem_0182;
        out = raw;
    }

    if ((flags & 7) == 1) {
        out->x = (pos_b->x + pos_a->x) * 0.5f;
        out->y = (pos_b->y + pos_a->y) * 0.5f;
        out->z = (pos_b->z + pos_a->z) * 0.5f;
    } else {
        *out = *pos_a;
    }

    return out;
}

void GfxVfx_Step_0051(void *emitter_ptr) {
    VfxEffectEmitter *emitter = emitter_ptr;

    if ((emitter->flags_00 & 0x2000) != 0) {
        if ((emitter->flags_00 & 0x1000) != 0) {
            GfxVfx_Step_0056(emitter);
            return;
        }
        GfxVfx_Step_0052(emitter);
    }
}

void GfxVfx_Step_0052(void *emitter_ptr) {
    VfxEffectEmitter *emitter = emitter_ptr;

    if ((emitter->mode_flags & 0x600U) == 0) {
        GfxVfx_Math_0053(emitter, 0);
        return;
    }
    GfxVfx_Math_0054(emitter, 0);
}

void GfxVfx_Math_0053(void *emitter_ptr, s32 param) {
    VfxEffectEmitter *emitter = emitter_ptr;
    s16 sprite_id = Vfx_ResolveDescSpriteId(emitter->desc, 0);
    u32 archive_id;

    (void)param;
    UiSprite_Math_0172(0, emitter->holder->payload, &emitter->pos, &emitter->rot, 0, 0, emitter->draw_flags & 0x807F, emitter->param_04, 0, &param, emitter->param_44);
    archive_id = (sprite_id != 0) ? ((u16)sprite_id) : 0x2B0U;
    Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
}

void GfxVfx_Math_0054(void *emitter_ptr, s32 param) {
    VfxEffectEmitter *emitter = emitter_ptr;
    s16 root_flags = emitter->flags_00;
    s16 sprite_id = 0;
    u32 primary_mask = emitter->primary_mask;
    u32 secondary_mask = emitter->secondary_mask;
    VfxPartNode *part = emitter->primary_list;
    VfxPartNode *alt_part = emitter->secondary_list;
    u8 slot_idx = emitter->slot_idx;

    (void)param;
    if (primary_mask != 0U && part != NULL) {
        do {
            if ((primary_mask & 1U) != 0U && ((part->flags & root_flags) & 0x400) == 0) {
                u32 archive_id;

                sprite_id = Vfx_ResolveDescSpriteId(part->desc, sprite_id);
                UiSprite_Math_0172(0, part->payload, &part->pos, &part->rot, 0, 0, part->draw_flags & 0x807F, part->anim_id, 0, &param, emitter->param_44);
                archive_id = (u16)sprite_id;
                if (archive_id == 0U) {
                    s16 mask_bits = (s16)(part->anim_id & 0x7FFU);
                    if (mask_bits != 0) {
                        sprite_id = GfxVfx_Leaf_0055(mask_bits);
                        if (slot_idx >= 4U) {
                            slot_idx = 0;
                        }
                        archive_id = (u16)GfxVfx_Leaf_0061();
                        Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
                    }
                } else {
                    Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
                }
            }
            primary_mask >>= 1;
            part = part->next_primary;
        } while (primary_mask != 0U && part != NULL);
    }

    if (secondary_mask != 0U && alt_part != NULL) {
        do {
            if ((secondary_mask & 1U) != 0U) {
                UiSprite_Step_0173(emitter->ctx_58, alt_part->payload, &alt_part->pos,
                                   &alt_part->rot, 0, 0, 0U, 0U, 0, NULL);
            }
            secondary_mask >>= 1;
            alt_part = alt_part->next_secondary;
        } while (secondary_mask != 0U && alt_part != NULL);
    }
}

s16 GfxVfx_Leaf_0055(s16 mask) {
    s32 bit = 1;
    s16 idx;

    for (idx = 0; idx < 16; idx += 4) {
        if ((mask & bit) != 0) {
            return idx;
        }
        bit <<= 1;
        if ((mask & bit) != 0) {
            return idx + 1;
        }
        bit <<= 1;
        if ((mask & bit) != 0) {
            return idx + 2;
        }
        bit <<= 1;
        if ((mask & bit) != 0) {
            return idx + 3;
        }
        bit <<= 1;
    }

    return -1;
}

void GfxVfx_Step_0056(void *emitter_ptr) {
    VfxEffectEmitterAlt *emitter = emitter_ptr;

    if ((emitter->mode_flags & 0x600U) == 0) {
        GfxVfx_Math_0057(emitter, 0);
        return;
    }
    GfxVfx_Math_0058(emitter, 0);
}

void GfxVfx_Math_0057(void *emitter_ptr, s32 param) {
    VfxEffectEmitterAlt *emitter = emitter_ptr;
    s16 sprite_id = Vfx_ResolveDescSpriteId(emitter->desc, 0);
    u32 archive_id;

    (void)param;
    UiSprite_Math_0172(0, emitter->ctx_68, &emitter->pos, &emitter->rot, 0, 0, emitter->draw_flags & 0x807F, emitter->param_04, 0, &param, 0);
    archive_id = (sprite_id != 0) ? ((u16)sprite_id) : 0x2B0U;
    Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
}

void GfxVfx_Math_0058(void *emitter_ptr, s32 param) {
    VfxEffectEmitterAlt *emitter = emitter_ptr;
    s16 sprite_id = Vfx_ResolveDescSpriteId(emitter->desc, 0);
    u32 archive_id;

    (void)param;
    UiSprite_Math_0172(0, emitter->ctx_68, &emitter->pos, &emitter->rot, 0, 0, emitter->draw_flags & 0x807F, emitter->param_04, 0, &param, 0);
    archive_id = (u16)sprite_id;
    if (archive_id == 0U) {
        s16 mask_bits = (s16)(emitter->anim_id & 0x7FFU);
        if (mask_bits != 0) {
            u8 slot_idx = emitter->slot_idx;
            (void)GfxVfx_Leaf_0055(mask_bits);
            if (slot_idx >= 4U) {
                slot_idx = 0;
            }
            archive_id = (u16)GfxVfx_Leaf_0061();
            Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
        }
    } else {
        Vfx_LoadArchiveIfValid(archive_id, &emitter->pos);
    }
}

s32 GfxVfx_Leaf_0059(void *input_ptr) {
    const VfxInputState *input = input_ptr;

    if ((input->flags & 0x2000) != 0) {
        u16 current;
        u16 previous;

        if ((input->flags & 0x1000) != 0) {
            current = input->held_a;
            previous = input->prev_a;
        } else {
            current = input->held_b;
            previous = input->prev_b;
        }
        return (s32)((current ^ previous) & current);
    }

    return 0;
}

s16 GfxVfx_Leaf_0060(f32 value) {
    void *raw = &gStaticData_0915;
    const f32 *scale = raw;
    s16 result = (s16)(s32)(((f64)(*scale * value)) / 100.0);

    if (result == 0) {
        result = 1;
    }
    return result;
}

s32 GfxVfx_Leaf_0061(void) {
    s16 row_idx = 0;
    s16 col_idx = 0;
    const s16 *row = sVfxSpriteTable[row_idx];
    s16 base_slot = (s16)(col_idx * 8);
    s16 slot = base_slot;
    VfxSpriteSlotMode mode = (VfxSpriteSlotMode)row[base_slot + 6];

    switch (mode) {
    case VFX_SLOT_MODE_1:
        slot = (s16)(base_slot + (gGameState.state_field_2B62 * 2));
        break;
    case VFX_SLOT_MODE_2:
        slot = (s16)(base_slot + (gGameState.state_field_2B62 * 2) + 1);
        break;
    case VFX_SLOT_MODE_3:
        if (gGameState.char_overlay_index == 2) {
            slot = (s16)(base_slot + (gGameState.state_field_2B62 * 2) + 1);
        }
        break;
    case VFX_SLOT_MODE_4:
        if (gGameState.char_overlay_index == 3) {
            slot = (s16)(base_slot + (gGameState.state_field_2B62 * 2) + 1);
        }
        break;
    case VFX_SLOT_MODE_5: {
        s16 cycle = sVfxCycleCounters[col_idx];
        sVfxCycleCounters[col_idx] = (s16)(cycle + 1);
        slot = (s16)(base_slot + (cycle & 1) + (gGameState.state_field_2B66 * 2));
        break;
    }
    default:
        break;
    }

    return row[slot];
}

s32 GfxVfx_Leaf_0062(void *tracker_ptr, s16 param_0e, s16 flags, f32 step_dist, f32 probe_height, s32 start_pos_addr,
                     s32 target_pos_addr) {
    VfxPathTracker *tracker = tracker_ptr;

    if (start_pos_addr == 0 || target_pos_addr == 0) {
        return 0;
    }

    tracker->state = 0;
    tracker->param_0e = param_0e;
    tracker->flags = flags;
    tracker->step_dist = step_dist;
    tracker->step_dist_sq = step_dist * step_dist;
    tracker->probe_height = probe_height;
    tracker->initialized = 0;
    tracker->count = 0;
    CoreObj_Leaf_0011(&start_pos_addr, &tracker->start_pos, sizeof(start_pos_addr));
    CoreObj_Leaf_0011(&target_pos_addr, &tracker->target_pos, sizeof(target_pos_addr));
    return 1;
}

s16 GfxVfx_Math_0063(void *tracker_ptr) {
    VfxPathTracker *tracker = tracker_ptr;
    Vec3f *start_pos = tracker->start_pos;
    Vec3f *target_pos = tracker->target_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_sq;
    s16 i;

    if (GfxVfx_Math_0065(start_pos, target_pos, tracker->probe_height, tracker->flags) == 0) {
        tracker->current_pos = *target_pos;
        tracker->waypoints[0] = *target_pos;
        tracker->waypoints[1] = *target_pos;
        tracker->count = 2;
        GfxVfx_Leaf_0066(start_pos, 0.0f, tracker->probe_height, (s32)0xFF1010FFU);
        tracker->state = 1;
        tracker->initialized = 0;
        return tracker->state;
    }

    if (tracker->state == 0 || tracker->state == 3) {
        return tracker->state;
    }

    if (tracker->initialized == 0) {
        GfxVfx_Math_0064(start_pos, &tracker->waypoints[0], tracker->probe_height, tracker->step_dist, tracker->flags);
        tracker->initialized = 1;
    }

    dx = tracker->waypoints[0].x - start_pos->x;
    dy = tracker->waypoints[0].y - start_pos->y;
    dz = tracker->waypoints[0].z - start_pos->z;
    if ((tracker->flags & 5) != 0) {
        dist_sq = (dx * dx) + (dy * dy) + (dz * dz);
    } else {
        dist_sq = (dx * dx) + (dz * dz);
    }

    if (dist_sq <= tracker->step_dist_sq) {
        tracker->count--;
        if (tracker->count == 0) {
            tracker->state = 3;
            return tracker->state;
        }
        CoreObj_Leaf_0011(&tracker->waypoints[1], &tracker->waypoints[0], (u32)(tracker->count * 12));
    }

    if (tracker->count < 8) {
        s16 check_idx = (tracker->count == 1) ? 2 : tracker->count;
        Vec3f *probe_pos = &tracker->waypoints[check_idx - 2];

        if (GfxVfx_Math_0065(probe_pos, target_pos, tracker->probe_height, tracker->flags) == 0) {
            CoreObj_Leaf_0011(target_pos, &tracker->waypoints[check_idx - 1], 0xCU);
        } else {
            GfxVfx_Math_0064(probe_pos, &tracker->waypoints[check_idx - 1], tracker->probe_height, tracker->step_dist,
                             tracker->flags);
            CoreObj_Leaf_0011(target_pos, &tracker->waypoints[check_idx], 0xCU);
            tracker->count++;
        }
    }

    for (i = 0; i < tracker->count; i++) {
        Vec3f *prev_pt = (i == 0) ? start_pos : &tracker->waypoints[i - 1];
        GfxVfx_Leaf_0066(prev_pt, 0.0f, tracker->probe_height, (s32)0xFFFF10FFU);
    }

    CoreObj_Leaf_0011(&tracker->waypoints[0], &tracker->current_pos, 0xCU);
    tracker->state = 2;
    return tracker->state;
}

void GfxVfx_Math_0064(void *origin_ptr, void *pos_ptr, f32 probe_height, f32 step_dist, s32 flags) {
    Vec3f *pos = pos_ptr;
    Vec3f offset;
    Vec3f probe_plus;
    Vec3f probe_minus;
    s16 angle = GfxVfx_Math_0128(origin_ptr, pos_ptr);

    GfxVfx_Math_0131(&offset, (s16)(angle + 0x4000), step_dist);

    if ((flags & 2) != 0) {
        s32 hit_plus;
        s32 hit_minus;

        probe_plus.x = offset.x + pos->x;
        probe_plus.y = pos->y;
        probe_plus.z = offset.z + pos->z;
        hit_plus = GfxVfx_Math_0065(origin_ptr, &probe_plus, probe_height, (s16)(flags & 2));

        probe_minus.x = pos->x - offset.x;
        probe_minus.y = pos->y;
        probe_minus.z = pos->z - offset.z;
        hit_minus = GfxVfx_Math_0065(origin_ptr, &probe_minus, probe_height, (s16)(flags & 2));

        if (hit_plus != hit_minus) {
            CoreObj_Leaf_0011((hit_plus != 0) ? &probe_minus : &probe_plus, pos, 0xCU);
        }
    }

    if ((flags & 5) != 0) {
        s32 hit_plus;
        s32 hit_minus;

        probe_plus.x = pos->x;
        probe_plus.y = pos->y + step_dist;
        probe_plus.z = pos->z;
        hit_plus = GfxVfx_Math_0065(origin_ptr, &probe_plus, probe_height, (s16)(flags & 5));

        probe_minus.x = pos->x;
        probe_minus.y = pos->y - step_dist;
        probe_minus.z = pos->z;
        hit_minus = GfxVfx_Math_0065(origin_ptr, &probe_minus, probe_height, (s16)(flags & 5));

        if (hit_plus != hit_minus) {
            CoreObj_Leaf_0011((hit_plus != 0) ? &probe_minus : &probe_plus, pos, 0xCU);
        }
    }
}

s32 GfxVfx_Math_0065(void *origin_ptr, void *target_ptr, f32 probe_height, s16 flags) {
    const Vec3f *origin = origin_ptr;
    const Vec3f *target = target_ptr;
    Vec3f ray_origin;
    Vec3f ray_dir;
    void *raw_hits;
    VfxRayHitBuffer *hits;
    s32 i;

    (void)flags;
    ray_origin.x = origin->x;
    ray_origin.y = origin->y + probe_height;
    ray_origin.z = origin->z;

    ray_dir.x = target->x - origin->x;
    ray_dir.y = target->y - origin->y;
    ray_dir.z = target->z - origin->z;

    raw_hits = WorldMech_Math_0181(&ray_origin, &ray_dir, 0);
    hits = raw_hits;

    for (i = 0; i < 3; i++) {
        if (hits->entries[i].hit_flag != 0) {
            return 1;
        }
    }

    return 0;
}

void GfxVfx_Leaf_0066(void *a, f32 b, f32 c, s32 d) {
    (void)a;
    (void)b;
    (void)c;
    (void)d;
}

void GfxVfx_Step_0067(void) {
    CoreObj_Leaf_0010(&gLookupRecordCount, 0x308U);
}

void *GfxVfx_Step_0068(void *key, u16 flags) {
    void *raw_cnt = &gLookupRecordCount;
    s32 *count = raw_cnt;
    void *raw_tbl = &gLookupRecordTable;
    VfxLookupEntry *table = raw_tbl;
    s32 i;

    if (*count >= 0x18) {
        return NULL;
    }

    for (i = 0; i < *count; i++) {
        if (table[i].key == key) {
            break;
        }
    }

    if (i == *count) {
        GfxVfx_Step_0095();
        table[i].flags = (table[i].flags & ~0xFFU) | flags;
        table[i].key = key;
        (*count)++;
    } else {
        table[i].flags = (table[i].flags & ~0xFFU) | flags;
    }

    return &table[i];
}

void *LookupTable_FindByKey(s32 key) {
    void *raw_cnt = &gLookupRecordCount;
    const s32 *count = raw_cnt;
    void *raw_tbl = &gLookupRecordTable;
    VfxLookupEntry *table = raw_tbl;
    s32 i;

    for (i = 0; i < *count; i++) {
        if ((s32)(size_t)table[i].key == key) {
            return &table[i];
        }
    }

    return NULL;
}

s32 GfxVfx_Step_0069(void *key_ptr) {
    s32 key = 0;
    size_t copy_size = sizeof(key) < sizeof(key_ptr) ? sizeof(key) : sizeof(key_ptr);
    void *raw;
    const s32 *entry_flags;

    memcpy(&key, &key_ptr, copy_size);
    raw = LookupTable_FindByKey(key);
    entry_flags = raw;

    if (entry_flags == NULL) {
        return 0;
    }

    return *entry_flags;
}

void *GfxVfx_Step_0070(s32 flags) {
    void *raw = LookupTable_FindByKey(flags);
    s32 *entry_flags = raw;

    if (entry_flags != NULL) {
        *entry_flags |= flags;
    }

    return entry_flags;
}
