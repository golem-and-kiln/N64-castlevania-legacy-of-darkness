/* Core VFX collision trace helpers and 128-slot particle/collider pool management. */

#include "game_api.h"
#include "gfx/effects_and_particles_core.h"

static s32 GfxVfx_CopyShortRayHit(GfxVfxRawTrace *trace, GfxVfxRayHitShort *out) {
    out->status = trace->status;
    if (trace->status < 0) {
        return -1;
    }
    out->hit_id = trace->hit_id_a;
    out->attr = trace->attr_a;
    out->pos = trace->pos;
    return trace->hit_id_a;
}

static f32 GfxVfx_SqrtF(f32 val) {
    return __osSdkHelper_118(val);
}

static void GfxVfx_MtxL2F(void *mtx, void *src) {
    s32 (*sdk_mtx_l2f)(void *, void *) = __osSdkHelper_057;

    sdk_mtx_l2f(mtx, src);
}

static void GfxVfx_TranslateF(void *mtx, f32 x, f32 y, f32 z) {
    s32 (*sdk_translate)(void *, f64, f64, f64) = __osSdkHelper_133;

    sdk_translate(mtx, x, y, z);
}

static s32 GfxVfx_CopyFullRayHit(Vec3f *origin, GfxVfxRawTrace *trace, GfxVfxRayHitFull *out) {
    f32 dx;
    f32 dz;

    out->status = trace->status;
    if (trace->status < 0) {
        return -1;
    }
    out->hit_id = trace->hit_id_a;
    out->attr = trace->attr_a;
    dz = trace->pos.z - origin->z;
    dx = trace->pos.x - origin->x;
    out->dist = GfxVfx_SqrtF((dz * dz) + (dx * dx));
    out->pos = trace->pos;
    return 0;
}

static GfxVfxSlot *GfxVfx_AllocPoolSlot(void) {
    void *pool_raw = gWorkMem_0179;
    GfxVfxSlot *slots = pool_raw;
    s32 idx;

    for (idx = 0; idx < GFX_VFX_POOL_COUNT; idx++) {
        if ((slots[idx].flags & GFX_VFX_KIND_MASK) == 0) {
            return &slots[idx];
        }
    }
    return NULL;
}

static void GfxVfx_LoadFigureMatrix(GfxVfxFigure *fig, CvlMtx4f **out_mtx, CvlMtx4f *scratch_mtx) {
    if ((fig->flags & 0x8000) && (fig->flags & 0x2000)) {
        *out_mtx = &fig->world_mtx;
    } else {
        void *buf_idx_raw = &gWorkMem_0414;
        s16 *buf_idx_ptr = buf_idx_raw;
        s16 buf_idx = *buf_idx_ptr;

        *out_mtx = scratch_mtx;
        GfxVfx_MtxL2F(scratch_mtx, fig->mtx_ptrs[buf_idx]);
    }
}

static f32 GfxVfx_MeasureScaledOffset(CvlMtx4f *mtx_a, CvlMtx4f *mtx_b, Vec3f *origin, f32 x, f32 y, f32 z) {
    f32 dx;
    f32 dy;
    f32 dz;

    GfxVfx_TranslateF(mtx_a, x, y, z);
    CoreMath_Leaf_0099(mtx_a, mtx_b, mtx_a);
    dx = mtx_a->m[3][0] - origin->x;
    dy = mtx_a->m[3][1] - origin->y;
    dz = mtx_a->m[3][2] - origin->z;
    return GfxVfx_SqrtF((dx * dx) + (dy * dy) + (dz * dz));
}

static void GfxVfx_SelectNodeFields(
    GfxVfxSlot *slot,
    s16 is_node_b,
    Vec3s **out_rot,
    Vec3f **out_local_pos,
    Vec2f **out_extent,
    Vec3f **out_pos_a,
    Vec3f **out_pos_b,
    Vec3f **out_delta,
    f32 **out_avg_dist
) {
    if (is_node_b != 0) {
        if (out_rot != NULL) {
            *out_rot = &slot->node_b.rot;
        }
        *out_local_pos = &slot->node_b.local_pos;
        *out_extent = &slot->node_b.extent;
        *out_pos_a = &slot->node_b.pos_a;
        *out_pos_b = &slot->node_b.pos_b;
        if (out_delta != NULL) {
            *out_delta = &slot->node_b.delta;
        }
        *out_avg_dist = &slot->node_b.avg_dist;
    } else {
        if (out_rot != NULL) {
            *out_rot = &slot->node_a.rot;
        }
        *out_local_pos = &slot->node_a.local_pos;
        *out_extent = &slot->node_a.extent;
        *out_pos_a = &slot->node_a.pos_a;
        *out_pos_b = &slot->node_a.pos_b;
        if (out_delta != NULL) {
            *out_delta = &slot->node_a.delta;
        }
        *out_avg_dist = &slot->node_a.avg_dist;
    }
}

u16 GfxVfx_Math_0001(void *step_ctx, void *target) {
    GfxVfxTimingCtx *ctx = step_ctx;
    GfxVfxTimerTarget *dst = target;
    u16 result = GfxRender_Math_0113(step_ctx, target);

    if (dst->active_a != 0) {
        dst->accum_a += ctx->step;
    }
    if (dst->active_b != 0) {
        dst->accum_b += ctx->step;
    }
    return result;
}

s32 GfxVfx_Math_0002(void *origin, void *dir, void *result_out) {
    GfxVfxRawTrace trace;
    GfxVfxRayHitShort *out = result_out;

    CoreObj_Leaf_0010(out, sizeof(*out));
    GfxRender_Math_0094(origin, dir, &trace);
    return GfxVfx_CopyShortRayHit(&trace, out);
}

s32 GfxVfx_Math_0003(void *origin, void *dir, void *result_out) {
    GfxVfxRawTrace trace;
    GfxVfxRayHitShort *out = result_out;

    CoreObj_Leaf_0010(out, sizeof(*out));
    GfxRender_Math_0093(origin, dir, &trace);
    return GfxVfx_CopyShortRayHit(&trace, out);
}

s32 GfxVfx_Math_0004(void *origin, void *dir, s32 param_a, s32 param_b, void *result_out) {
    GfxVfxRawTrace trace;
    Vec3f *org = origin;
    GfxVfxRayHitFull *out = result_out;

    CoreObj_Leaf_0010(out, sizeof(*out));
    GfxRender_Math_0092(origin, dir, param_a, param_b, &trace);
    if (GfxVfx_CopyFullRayHit(org, &trace, out) < 0) {
        return -1;
    }
    out->surface_id = trace.surface_id;
    out->surface_attr = trace.surface_attr;
    out->surface_height = trace.surface_height;
    return out->hit_id;
}

s32 GfxVfx_Math_0005(void *origin, void *dir, s32 param_a, s32 param_b, void *result_out) {
    GfxVfxRawTrace trace;
    Vec3f *org = origin;
    GfxVfxRayHitFull *out = result_out;

    CoreObj_Leaf_0010(out, sizeof(*out));
    GfxRender_Math_0095(origin, dir, param_a, param_b, &trace);
    if (GfxVfx_CopyFullRayHit(org, &trace, out) < 0) {
        return -1;
    }
    return out->hit_id;
}

s32 GfxVfx_Math_0006(void *origin, s32 param_a, s32 param_b, s32 dir_arg, void *result_out) {
    GfxVfxRawTrace trace;
    GfxVfxDualHit *out = result_out;

    CoreObj_Leaf_0010(out, sizeof(*out));
    GfxRender_Math_0096(origin, dir_arg, param_a, param_b, &trace);
    out->status = trace.status;
    if (trace.status < 0) {
        return -1;
    }
    out->hit_id_a = trace.hit_id_a;
    out->attr_a = trace.attr_a;
    out->value_a0 = trace.value_a0;
    out->value_a1 = trace.value_a1;
    out->value_a2 = trace.value_a2;
    out->hit_id_b = trace.surface_id;
    out->attr_b = trace.surface_attr;
    out->value_b0 = trace.surface_height;
    out->value_b1 = trace.value_b1;
    out->value_b2 = trace.value_b2;
    if (trace.status & 0x400000) {
        return 2;
    }
    return (trace.status & 0x800000) ? 1 : 0;
}

void GfxVfx_Leaf_0007(void) {
    void *pool_raw = gWorkMem_0179;
    GfxVfxSlot *slots = pool_raw;
    s32 idx;

    for (idx = GFX_VFX_POOL_COUNT - 1; idx >= 0; idx--) {
        slots[idx].flags = 0;
    }
}

void *GfxVfx_Step_0008(void *root_figure) {
    GfxVfxSlot *slot = GfxVfx_AllocPoolSlot();

    if (slot != NULL) {
        GfxVfx_Leaf_0009(slot, root_figure);
    }
    return slot;
}

void GfxVfx_Leaf_0009(void *node, void *root_figure) {
    GfxVfxSlot *slot = node;
    GfxVfxEmitter *em = &slot->emitter;

    em->flags = GFX_VFX_KIND_EMITTER;
    em->param_02 = 0;
    em->param_04 = 0;
    em->param_06 = 0;
    em->param_08 = 0;
    em->flags_0a = 0;
    em->param_0d = 0;
    em->frame_param_0e = 0;
    em->param_1c = 0;
    em->param_20 = 0;
    em->active_mask_44 = 0;
    em->prev_mask_46 = 0;
    em->frame_param_48 = 0;
    em->frame_param_4a = 0;
    em->frame_param_4c = 0;
    em->frame_param_50 = 0;
    em->frame_param_54 = 0;
    em->root_figure.ptr = root_figure;
    em->channel_head[0] = NULL;
    em->channel_tail[0] = NULL;
    em->channel_head[1] = NULL;
    em->channel_tail[1] = NULL;
    em->channel_head[2] = NULL;
    em->channel_tail[2] = NULL;
    em->channel_head[3] = NULL;
    em->channel_tail[3] = NULL;
    em->channel_count[0] = 0;
    em->channel_count[1] = 0;
    em->channel_count[2] = 0;
    em->channel_count[3] = 0;
    em->vec_10.x = 0.0f;
    em->vec_10.y = 0.0f;
    em->vec_10.z = 0.0f;
    em->vec_24.x = 0.0f;
    em->vec_24.y = 0.0f;
    em->vec_24.z = 0.0f;
    em->vec_30.x = 0.0f;
    em->vec_30.y = 0.0f;
    em->vec_30.z = 0.0f;
}

void *GfxVfx_Step_0010(void *figure, s16 kind_flags) {
    GfxVfxSlot *slot = GfxVfx_AllocPoolSlot();

    if (slot != NULL) {
        GfxVfx_Leaf_0011(slot, figure, kind_flags);
    }
    return slot;
}

void GfxVfx_Leaf_0011(void *node, void *figure, s16 kind_flags) {
    GfxVfxSlot *slot = node;
    GfxVfxNodeA *na = &slot->node_a;

    na->flags = kind_flags + GFX_VFX_KIND_NODE_A;
    na->hit_type = 0;
    na->param_04 = 0;
    na->damage = 0;
    na->param_08 = 0;
    na->param_0c = 0;
    na->rot.x = 0;
    na->rot.y = 0;
    na->rot.z = 0;
    na->figure.ptr = figure;
    na->channel_next[0] = NULL;
    na->channel_next[1] = NULL;
    na->channel_next[2] = NULL;
    na->channel_next[3] = NULL;
    na->param_6c = 0;
    na->tail_90 = 0;
    na->tail_92 = 0;
    na->tail_94 = 0;
    na->tail_96 = 0;
    na->local_pos.x = 0.0f;
    na->local_pos.y = 0.0f;
    na->local_pos.z = 0.0f;
    na->extent.x = 0.0f;
    na->extent.y = 0.0f;
    na->param_70 = 0.0f;
    na->param_74 = 0.0f;
    na->param_78 = 0.0f;
    na->param_7c = 0.0f;
    na->param_80 = 0.0f;
    na->param_84 = 0.0f;
}

void *GfxVfx_Step_0012(void *figure, s16 base_kind, s32 extra_flags) {
    GfxVfxSlot *slot = GfxVfx_AllocPoolSlot();

    if (slot != NULL) {
        GfxVfx_Leaf_0013(slot, figure, base_kind, extra_flags & 0xFFFF);
    }
    return slot;
}

void GfxVfx_Leaf_0013(void *node, void *figure, s16 base_kind, s32 extra_flags) {
    GfxVfxSlot *slot = node;
    GfxVfxNodeB *nb = &slot->node_b;

    nb->flags = (s16)(base_kind + extra_flags + GFX_VFX_KIND_NODE_B);
    nb->param_02 = 0;
    nb->param_04 = 0;
    nb->param_06 = 0;
    nb->param_08 = 0;
    nb->param_0a = 0;
    nb->param_0d = 0;
    nb->param_0e = 0;
    nb->param_1c = 0;
    nb->state_4a = 0;
    nb->state_4b = 0;
    nb->val_40 = 0;
    nb->val_42 = 0;
    nb->val_44 = 0;
    nb->val_46 = 0;
    nb->val_48 = 0;
    nb->val_4c = 0;
    nb->rot.x = 0;
    nb->rot.y = 0;
    nb->rot.z = 0;
    nb->figure.ptr = figure;
    nb->vec_10.x = 0.0f;
    nb->vec_10.y = 0.0f;
    nb->vec_10.z = 0.0f;
    nb->vec_20.x = 0.0f;
    nb->vec_20.y = 0.0f;
    nb->vec_20.z = 0.0f;
    nb->vec_2c.x = 0.0f;
    nb->vec_2c.y = 0.0f;
    nb->vec_2c.z = 0.0f;
    nb->local_pos.x = 0.0f;
    nb->local_pos.y = 0.0f;
    nb->local_pos.z = 0.0f;
    nb->extent.x = 0.0f;
    nb->extent.y = 0.0f;
}

s32 GfxVfx_Leaf_0014(void *parent_ptr, void *child_ptr, s32 mask_arg) {
    GfxVfxSlot *parent = parent_ptr;
    GfxVfxSlot *child = child_ptr;
    u16 orig_mask = mask_arg & 0xFFFF;
    u16 remaining = orig_mask;
    u16 bit = 1;
    u16 failed_mask = 0;
    u8 ch = 0;
    s16 attach_flags;

    do {
        if (remaining & bit) {
            if (parent->emitter.channel_count[ch] < GFX_VFX_CHANNEL_LIMIT) {
                if (parent->emitter.channel_count[ch] != 0) {
                    parent->emitter.channel_tail[ch]->node_a.channel_next[ch] = child;
                } else {
                    parent->emitter.channel_head[ch] = child;
                }
                parent->emitter.channel_tail[ch] = child;
                child->node_a.channel_next[ch] = parent;
                parent->emitter.channel_count[ch] += 1;
            } else {
                failed_mask |= bit;
            }
        }
        remaining = remaining & ~bit;
        bit = (bit * 2) & 0xFFFF;
        ch = (ch + 1) & 0xFF;
    } while (remaining != 0);

    attach_flags = (s16)((orig_mask & ~failed_mask) << 8);
    parent->flags |= attach_flags;
    child->flags |= attach_flags;
    return failed_mask;
}

void Flags_SetHighBit16(void *target) {
    s16 *flags_ptr = target;

    *flags_ptr |= (s16)0x8000;
}

void GfxVfx_Leaf_0015(void *node) {
    GfxVfxSlot *slot = node;
    s16 flags = slot->flags;
    s32 ch;

    slot->flags = 0;
    if (!(flags & GFX_VFX_KIND_NODE_A)) {
        for (ch = 3; ch >= 0; ch--) {
            GfxVfxSlot *child = slot->emitter.channel_head[ch];

            if (child != NULL) {
                do {
                    child->flags = 0;
                    child = child->node_a.channel_next[ch];
                } while (child != slot);
            }
        }
    }
}

void GfxVfx_Leaf_0016(void) {
    void *pool_raw = gWorkMem_0179;
    GfxVfxSlot *slots = pool_raw;
    s32 idx;

    for (idx = 0; idx < GFX_VFX_POOL_COUNT; idx++) {
        if (slots[idx].flags & GFX_VFX_KIND_EMITTER) {
            slots[idx].emitter.flags_0a &= ~4;
        }
        if (slots[idx].flags & GFX_VFX_KIND_NODE_A) {
            slots[idx].flags &= ~0x28;
        }
    }
}

void GfxVfx_Step_0017(void) {
    void *pool_raw = gWorkMem_0179;
    GfxVfxSlot *slots = pool_raw;
    s32 idx;

    for (idx = GFX_VFX_POOL_COUNT - 1; idx >= 0; idx--) {
        if ((u16)slots[idx].flags & 0x8000) {
            GfxVfx_Leaf_0015(&slots[idx]);
        }
    }
    GfxVfx_Leaf_0018();
    GfxVfx_Step_0027();
    GfxVfx_Math_0040();
}

void GfxVfx_Leaf_0018(void) {
    void *pool_raw = gWorkMem_0179;
    GfxVfxSlot *slots = pool_raw;
    void *table_raw = gStaticData_0258;
    GfxVfxUpdateFn *handlers = table_raw;
    s32 idx;

    for (idx = 0; idx < GFX_VFX_POOL_COUNT; idx++) {
        GfxVfxSlot *slot = &slots[idx];
        s16 flags = slot->flags;
        s32 has_emitter = flags & GFX_VFX_KIND_EMITTER;

        if (has_emitter != 0) {
            if (flags & GFX_VFX_KIND_NODE_A) {
                u16 saved = slot->node_b.val_40;

                slot->node_b.val_40 = 0;
                slot->node_b.val_44 = 0;
                slot->node_b.state_4a = 0;
                slot->node_b.state_4b = 0;
                slot->node_b.val_46 = 0;
                slot->node_b.param_0e = 0;
                slot->node_b.vec_10.x = 0.0f;
                slot->node_b.vec_10.y = 0.0f;
                slot->node_b.vec_10.z = 0.0f;
                slot->node_b.val_42 = saved;
            } else {
                u16 saved = slot->emitter.active_mask_44;

                slot->emitter.active_mask_44 = 0;
                slot->emitter.frame_param_48 = 0;
                slot->emitter.frame_param_4c = 0;
                slot->emitter.frame_param_50 = 0;
                slot->emitter.frame_param_54 = 0;
                slot->emitter.frame_param_4a = 0;
                slot->emitter.frame_param_0e = 0;
                slot->emitter.vec_10.x = 0.0f;
                slot->emitter.vec_10.y = 0.0f;
                slot->emitter.vec_10.z = 0.0f;
                slot->emitter.prev_mask_46 = saved;
            }
        }
        flags &= ~0x40;
        if (flags & GFX_VFX_KIND_NODE_A) {
            if (has_emitter == 0) {
                slot->node_a.tail_90 = 0;
                slot->node_a.tail_92 = 0;
                slot->node_a.tail_94 = 0;
            }
            if (!(flags & 0x60)) {
                slot->flags = handlers[flags & 7](slot, flags);
            }
        }
    }
}

s16 GfxVfx_Leaf_0019(void *node) {
    GfxVfxSlot *slot = node;
    s16 flags = slot->flags;
    s16 result = 0;
    s16 masked_flags = flags & ~0x60;
    void *table_raw = gStaticData_0258;
    GfxVfxUpdateFn *handlers = table_raw;

    if (flags & GFX_VFX_KIND_NODE_A) {
        s16 updated = handlers[masked_flags & 7](slot, masked_flags);

        slot->flags = updated;
        if (updated & 0x40) {
            slot->flags |= 0x60;
        }
        result = updated & 0x60;
    }
    return result;
}

s32 GfxVfx_Leaf_0020(void *node, void *figure, s16 flags) {
    GfxVfxSlot *cur = node;
    GfxVfxFigure *fig = figure;

    if (fig == NULL) {
        return 0;
    }
    if (fig->type_id < 0) {
        return 0;
    }
    if (!(flags & GFX_VFX_KIND_EMITTER)) {
        s16 parent_flags;
        u8 ch = 0;

        while (cur->node_a.channel_next[ch] == NULL) {
            ch = (ch + 1) & 0xFF;
        }
        do {
            cur = cur->node_a.channel_next[ch];
            parent_flags = cur->flags;
        } while (!(parent_flags & GFX_VFX_KIND_EMITTER));
        flags &= parent_flags;
    }
    if (!(flags & 0xF00)) {
        return 0;
    }
    if (!(flags & GFX_VFX_KIND_EMITTER)) {
        GfxVfxFigure *root_fig = cur->emitter.root_figure.ptr;

        if (fig != root_fig) {
            fig = fig->parent;
            for (;;) {
                if (fig->type_id < 0) {
                    return 0;
                }
                if (fig == root_fig) {
                    break;
                }
                fig = fig->parent;
            }
        }
    }
    return 1;
}

s16 GfxVfx_Math_0021(void *node, s16 flags) {
    GfxVfxSlot *slot = node;
    GfxVfxFigure *fig = (flags & GFX_VFX_KIND_EMITTER) ? slot->node_b.figure.ptr : slot->node_a.figure.ptr;
    void *mtx_a_raw = gWorkMem_0170;
    void *mtx_b_raw = gWorkMem_0173;
    void *mtx_tmp_raw = gWorkMem_0177;
    CvlMtx4f *mtx_a = mtx_a_raw;
    CvlMtx4f *mtx_b = mtx_b_raw;
    CvlMtx4f *mtx_tmp = mtx_tmp_raw;
    CvlMtx4f *fig_mtx;
    Vec3f *local_pos;
    Vec2f *extent;
    Vec3f *pos_a;
    Vec3f *pos_b;
    f32 *avg_dist_out;
    Vec3f center;
    f32 sum_dist;

    if (GfxVfx_Leaf_0020(slot, fig, flags) == 0) {
        return flags;
    }
    flags |= 0x60;
    GfxVfx_SelectNodeFields(slot, flags & GFX_VFX_KIND_EMITTER, NULL, &local_pos, &extent, &pos_a, &pos_b, NULL, &avg_dist_out);
    GfxVfx_LoadFigureMatrix(fig, &fig_mtx, mtx_tmp);

    GfxVfx_TranslateF(mtx_b, local_pos->x, local_pos->y, local_pos->z);
    CoreMath_Leaf_0099(mtx_b, fig_mtx, mtx_b);

    center.x = mtx_b->m[3][0];
    center.y = mtx_b->m[3][1];
    center.z = mtx_b->m[3][2];
    *pos_a = center;
    *pos_b = center;

    sum_dist = GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &center, extent->x, 0.0f, 0.0f);
    sum_dist += GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &center, 0.0f, extent->x, 0.0f);
    sum_dist += GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &center, 0.0f, 0.0f, extent->x);
    *avg_dist_out = (f32)(sum_dist / 3.0);
    return flags;
}

s16 GfxVfx_Math_0022(void *node, s16 flags) {
    GfxVfxSlot *slot = node;
    GfxVfxFigure *fig = (flags & GFX_VFX_KIND_EMITTER) ? slot->node_b.figure.ptr : slot->node_a.figure.ptr;
    void *mtx_a_raw = gWorkMem_0170;
    void *mtx_b_raw = gWorkMem_0173;
    void *mtx_tmp_raw = gWorkMem_0177;
    CvlMtx4f *mtx_a = mtx_a_raw;
    CvlMtx4f *mtx_b = mtx_b_raw;
    CvlMtx4f *mtx_tmp = mtx_tmp_raw;
    CvlMtx4f *fig_mtx;
    Vec3s *rot;
    Vec3f *local_pos;
    Vec2f *extent;
    Vec3f *pos_a;
    Vec3f *pos_b;
    Vec3f *delta_out;
    f32 *avg_dist_out;
    Vec3f base;
    Vec3f tip;
    Vec3f diff;
    f32 axis_len;
    f32 rad_sum;

    if (GfxVfx_Leaf_0020(slot, fig, flags) == 0) {
        return flags;
    }
    flags |= 0x60;
    GfxVfx_SelectNodeFields(slot, flags & GFX_VFX_KIND_EMITTER, &rot, &local_pos, &extent, &pos_a, &pos_b, &delta_out, &avg_dist_out);
    GfxVfx_LoadFigureMatrix(fig, &fig_mtx, mtx_tmp);

    GfxVfx_TranslateF(mtx_b, local_pos->x, local_pos->y, local_pos->z);
    CoreMath_Leaf_0099(mtx_b, fig_mtx, mtx_b);
    base.x = mtx_b->m[3][0];
    base.y = mtx_b->m[3][1];
    base.z = mtx_b->m[3][2];

    CoreObj_Math_0083(mtx_a, rot);
    CoreMath_Leaf_0099(mtx_a, mtx_b, mtx_b);
    GfxVfx_TranslateF(mtx_a, 0.0f, extent->y, 0.0f);
    CoreMath_Leaf_0099(mtx_a, mtx_b, mtx_a);
    tip.x = mtx_a->m[3][0];
    tip.y = mtx_a->m[3][1];
    tip.z = mtx_a->m[3][2];

    diff.x = tip.x - base.x;
    diff.y = tip.y - base.y;
    diff.z = tip.z - base.z;
    axis_len = GfxVfx_SqrtF((diff.x * diff.x) + (diff.y * diff.y) + (diff.z * diff.z));

    rad_sum = GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &base, extent->x, 0.0f, 0.0f);
    rad_sum += GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &base, 0.0f, 0.0f, extent->x);

    if (axis_len <= rad_sum) {
        Vec3f mid;

        mid.x = (f32)(tip.x - (diff.x * 0.5));
        mid.y = (f32)(tip.y - (diff.y * 0.5));
        mid.z = (f32)(tip.z - (diff.z * 0.5));
        *pos_a = mid;
        *pos_b = mid;
        *avg_dist_out = axis_len / 2.0f;
        return (s16)(flags | 8);
    } else {
        f32 half_rad = (f32)(rad_sum * 0.5);
        Vec3f inset;
        Vec3f end_a;
        Vec3f end_b;

        *avg_dist_out = half_rad;
        inset.x = (diff.x * half_rad) / axis_len;
        inset.y = (diff.y * half_rad) / axis_len;
        inset.z = (diff.z * half_rad) / axis_len;

        end_b.x = base.x + inset.x;
        end_b.y = base.y + inset.y;
        end_b.z = base.z + inset.z;
        end_a.x = tip.x - inset.x;
        end_a.y = tip.y - inset.y;
        end_a.z = tip.z - inset.z;

        *pos_b = end_b;
        *pos_a = end_a;
        delta_out->x = end_a.x - end_b.x;
        delta_out->y = end_a.y - end_b.y;
        delta_out->z = end_a.z - end_b.z;
    }
    return flags;
}

s32 GfxVfx_Math_0023(void *node, s16 flags) {
    GfxVfxSlot *slot = node;
    s16 is_node_b = flags & GFX_VFX_KIND_EMITTER;
    GfxVfxFigure *fig = (is_node_b != 0) ? slot->node_b.figure.ptr : slot->node_a.figure.ptr;
    void *mtx_a_raw = gWorkMem_0170;
    void *mtx_b_raw = gWorkMem_0173;
    void *mtx_tmp_raw = gWorkMem_0177;
    CvlMtx4f *mtx_a = mtx_a_raw;
    CvlMtx4f *mtx_b = mtx_b_raw;
    CvlMtx4f *mtx_tmp = mtx_tmp_raw;
    CvlMtx4f *fig_mtx;
    Vec3f *local_pos;
    Vec2f *extent;
    Vec3f *pos_a;
    Vec3f *pos_b;
    Vec3f *delta_out;
    f32 *avg_dist_out;
    Vec3f prev_pos;
    Vec3f cur_pos;
    Vec3f delta;
    f32 sum_dist;
    s32 has_prev;

    if (GfxVfx_Leaf_0020(slot, fig, flags) == 0) {
        return (s16)(flags & ~0x10);
    }
    GfxVfx_SelectNodeFields(slot, is_node_b, NULL, &local_pos, &extent, &pos_a, &pos_b, &delta_out, &avg_dist_out);
    GfxVfx_LoadFigureMatrix(fig, &fig_mtx, mtx_tmp);

    has_prev = flags & 0x10;
    if (has_prev != 0) {
        prev_pos = *pos_a;
        *pos_b = prev_pos;
    }

    GfxVfx_TranslateF(mtx_b, local_pos->x, local_pos->y, local_pos->z);
    CoreMath_Leaf_0099(mtx_b, fig_mtx, mtx_b);
    cur_pos.x = mtx_b->m[3][0];
    cur_pos.y = mtx_b->m[3][1];
    cur_pos.z = mtx_b->m[3][2];
    *pos_a = cur_pos;

    sum_dist = GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &cur_pos, extent->x, 0.0f, 0.0f);
    sum_dist += GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &cur_pos, 0.0f, extent->x, 0.0f);
    sum_dist += GfxVfx_MeasureScaledOffset(mtx_a, mtx_b, &cur_pos, 0.0f, 0.0f, extent->x);
    *avg_dist_out = (f32)(sum_dist / 3.0);

    if (has_prev != 0) {
        delta.x = cur_pos.x - prev_pos.x;
        delta.y = cur_pos.y - prev_pos.y;
        delta.z = cur_pos.z - prev_pos.z;
    } else {
        *pos_b = cur_pos;
        delta.x = 0.0f;
        delta.y = 0.0f;
        delta.z = 0.0f;
    }
    *delta_out = delta;
    if ((delta.x + delta.y + delta.z) == 0.0f) {
        flags |= 8;
    }
    return (s16)(flags | 0x70);
}

s16 GfxVfx_Leaf_0024(s32 unused, s16 flags) {
    (void)unused;
    return flags;
}

s16 GfxVfx_Leaf_0025(s32 unused, s16 flags) {
    (void)unused;
    return flags;
}
