/*
 * Sprite vertex delta, display list assembly, axis clamping, and HUD pool routines.
 */
#include "game_api.h"
#include "ui/sprite_and_hud_delta.h"

typedef void (*UiStateDispatchFn)(void *obj_arg);

static void ui_scale_vec3f(Vec3f *vec, f32 scale) {
    vec->x *= scale;
    vec->y *= scale;
    vec->z *= scale;
}

static void ui_adjust_vertex_distance(
    UiSpriteVertex *dst_verts,
    s32 src_verts_raw,
    u16 idx_a,
    s32 idx_b_raw,
    const Vec3f *offset
) {
    void *src_ptr = NULL;
    UiSpriteVertex *src_verts;
    UiSpriteVertex *src_a;
    UiSpriteVertex *src_b;
    UiSpriteVertex *dst_a;
    UiSpriteVertex *dst_b;
    u32 slot_a;
    u32 slot_b;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 ref_len;
    f32 cur_len;
    f32 nx;
    f32 ny;
    f32 nz;

    memcpy(&src_ptr, &src_verts_raw, sizeof(src_verts_raw));
    src_verts = src_ptr;

    slot_a = idx_a & 0xFFFFU;
    slot_b = (u32)idx_b_raw & 0xFFFFU;
    src_a = &src_verts[slot_a];
    src_b = &src_verts[slot_b];
    dx = (f32)(src_b->pos.x - src_a->pos.x);
    dy = (f32)(src_b->pos.y - src_a->pos.y);
    dz = (f32)(src_b->pos.z - src_a->pos.z);
    ref_len = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));

    dst_a = &dst_verts[slot_a];
    dst_b = &dst_verts[slot_b];
    if (offset != NULL) {
        nx = (offset->x * 1.0f) + (f32)dst_a->pos.x;
        ny = (offset->y * 1.0f) + (f32)dst_a->pos.y;
        nz = (offset->z * 1.0f) + (f32)dst_a->pos.z;
    } else {
        nx = (f32)dst_a->pos.x;
        ny = (f32)dst_a->pos.y;
        nz = (f32)dst_a->pos.z;
    }

    dx = nx - (f32)dst_b->pos.x;
    dy = ny - (f32)dst_b->pos.y;
    dz = nz - (f32)dst_b->pos.z;
    cur_len = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));
    if (cur_len != 0.0f) {
        f32 ratio = ref_len / cur_len;
        f64 inv_ratio = 1.0 - ratio;

        dst_a->pos.x = (s16)((nx * ratio) + (inv_ratio * (f32)dst_b->pos.x));
        dst_a->pos.y = (s16)((ny * ratio) + (inv_ratio * (f32)dst_b->pos.y));
        dst_a->pos.z = (s16)((nz * ratio) + (inv_ratio * (f32)dst_b->pos.z));
    }
}

static s32 ui_clamp_triad_y(
    void *vtx_buf,
    const u16 *indices,
    const Vec3f *ref_a,
    const Vec3f *ref_b,
    s32 clamp_min,
    const void *factor_sym
) {
    Vec3f pos;
    Vec3f best;
    s32 updated = 0;

    if (indices[0] != 0x8000U) {
        UiSprite_Leaf_0058(vtx_buf, indices[0], &pos);
        if (clamp_min ? (pos.y < ref_a->y) : (ref_a->y < pos.y)) {
            pos.x += ref_a->x;
            pos.y = ref_a->y;
            if (ref_a->z != 0.0f) {
                pos.z = ref_a->z;
            }
            UiSprite_Leaf_0060(vtx_buf, indices[0], &pos);
            updated = 1;
        }
    }

    if (indices[1] != 0x8000U) {
        UiSprite_Leaf_0058(vtx_buf, indices[1], &pos);
        if (clamp_min ? (pos.y < ref_b->y) : (ref_b->y < pos.y)) {
            pos.x += ref_b->x;
            pos.y = ref_b->y;
            if (ref_b->z != 0.0f) {
                pos.z = ref_b->z;
            }
            UiSprite_Leaf_0060(vtx_buf, indices[1], &pos);
            updated |= 2;
        }
    }

    if (indices[2] != 0x8000U) {
        if (clamp_min ? (ref_a->y < ref_b->y) : (ref_b->y < ref_a->y)) {
            best = *ref_b;
        } else {
            best = *ref_a;
        }
        UiSprite_Leaf_0058(vtx_buf, indices[2], &pos);
        if (clamp_min ? (pos.y < best.y) : (best.y < pos.y)) {
            const f64 *factor = factor_sym;

            pos.y = best.y;
            pos.x = (f32)((f64)pos.x + ((f64)best.x * (*factor)));
            if (best.z != 0.0f) {
                pos.z = 0.0f;
            }
            UiSprite_Leaf_0060(vtx_buf, indices[2], &pos);
            updated |= 4;
        }
    }

    return updated;
}

s32 UiSprite_Leaf_0073(void *mesh_ptr, s32 vtx_index, void *offset_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    const Vec3f *offset = offset_ptr;
    u32 slot = (u32)vtx_index & 0xFFFFU;
    UiSpriteVertex *src_verts = mesh->vtx_buffers->buffers[gGameState.state_field_002E];
    UiSpriteVertex *dst_verts = mesh->vtx_buffers->buffers[gGameState.state_field_002C];
    const UiSpriteVertex *src = &src_verts[slot];
    UiSpriteVertex *dst = &dst_verts[slot];

    dst->pos.x = (s16)((offset->x * 1.0f) + (f32)src->pos.x);
    dst->pos.y = (s16)((offset->y * 1.0f) + (f32)src->pos.y);
    dst->pos.z = (s16)((offset->z * 1.0f) + (f32)src->pos.z);
    return 0;
}

s32 UiSprite_Leaf_0074(void *dst_verts, s32 src_verts, u16 idx_a, s32 idx_b, void *offset_ptr) {
    ui_adjust_vertex_distance(dst_verts, src_verts, idx_a, idx_b, offset_ptr);
    return 0;
}

s32 UiSprite_Leaf_0075(void *dst_verts, s32 src_verts, s32 idx_a, s32 idx_b) {
    ui_adjust_vertex_distance(dst_verts, src_verts, (u16)idx_a, idx_b, NULL);
    return 0;
}

void UiSprite_Math_0076(void *mesh_ptr, void *limb_ptr, f32 scale, void *delta_ptr, u16 anchor_idx) {
    UiSpriteMesh *mesh = mesh_ptr;
    UiSpriteLimb *limb = limb_ptr;
    Vec3f *delta = delta_ptr;
    UiSpriteVertex *base_verts = mesh->base_verts;
    UiSpriteVertex *work_verts = mesh->vtx_buffers->buffers[gWorkMem_0400];
    s32 base_verts_raw = 0;
    const u16 *indices;

    memcpy(&base_verts_raw, &base_verts, sizeof(base_verts_raw));
    ui_scale_vec3f(delta, scale);

    for (indices = limb->indices; *indices != 0x8000U; indices++) {
        UiSprite_Leaf_0073(mesh, *indices, delta);
    }

    if (limb != NULL) {
        UiSprite_Leaf_0071(mesh, limb);
    }

    for (indices = limb->indices; *indices != 0x8000U; indices++) {
        UiSprite_Leaf_0072(*indices, base_verts, work_verts, delta);
        UiSprite_Leaf_0074(work_verts, base_verts_raw, *indices, anchor_idx & 0xFFFFU, delta);
    }
}

s32 UiSprite_Step_0077(void *mesh_ptr, void *limb_ptr, s32 anchor_idx) {
    UiSpriteMesh *mesh = mesh_ptr;
    UiSpriteLimb *limb = limb_ptr;
    UiSpriteVertex *base_verts = mesh->base_verts;
    UiSpriteVertex *work_verts = mesh->vtx_buffers->buffers[gWorkMem_0400];
    s32 base_verts_raw = 0;
    const u16 *indices;

    memcpy(&base_verts_raw, &base_verts, sizeof(base_verts_raw));
    for (indices = limb->indices; *indices != 0x8000U; indices++) {
        UiSprite_Leaf_0075(work_verts, base_verts_raw, *indices, anchor_idx & 0xFFFFU);
    }
    return 0;
}

void UiSprite_Leaf_0078(void *obj_ptr) {
    CvlObjectNode *obj = obj_ptr;

    CoreObj_Step_0067(obj, 0, 0x5CU, 0xC);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * UiSprite_Step_0079(void *node_ptr, void *data_ptr) {
    UiSpriteFigNode *node = node_ptr;
    s32 *cursor = data_ptr;

    while (node != NULL) {
        node->payload = *cursor++;
        if (node->first_child != NULL) {
            cursor = UiSprite_Step_0079(node->first_child, cursor);
        }
        if (node->flags & 0x800U) {
            break;
        }
        node = node->next_sibling;
    }
    return cursor;
}

void * UiSprite_Step_0080(void *node_ptr, void *data_ptr) {
    UiSpriteFigNode *node = node_ptr;

    return UiSprite_Step_0079(node->first_child, data_ptr);
}

u32 UiSprite_Leaf_0081(void *mesh_ptr, void *pre_dls_ptr, void *post_dls_ptr, void *vtx_counts_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    void **pre_dls = pre_dls_ptr;
    void **post_dls = post_dls_ptr;
    const s32 *vtx_counts = vtx_counts_ptr;
    UiSpriteGfxCmd *dl_start = mesh->dl_buffers->buffers[gWorkMem_0400];
    UiSpriteVertex *vtx_buf = mesh->vtx_buffers->buffers[gWorkMem_0400];
    UiSpriteGfxCmd *dl = dl_start;
    u32 vtx_offset = 0;

    if (*post_dls != NULL && *vtx_counts != 0xFF) {
        while (1) {
            s32 count;

            if (*pre_dls != NULL) {
                dl->w0 = 0xDE000000U;
                dl->w1 = osVirtualToPhysical(*pre_dls);
                dl++;
                pre_dls++;
            }

            count = *vtx_counts;
            if (count == 0xFF) {
                dl->w0 = 0xDF000000U;
                dl->w1 = 0;
                break;
            }

            dl->w0 = ((u32)(count & 0x7F) << 1) | 0x01000000U | ((u32)(count & 0xFF) << 12);
            dl->w1 = osVirtualToPhysical(&vtx_buf[vtx_offset]);
            dl++;
            vtx_offset = (vtx_offset + (u32)*vtx_counts) & 0xFFFFU;
            vtx_counts++;

            if (*post_dls == NULL) {
                dl->w0 = 0xDF000000U;
                dl->w1 = 0;
                break;
            }

            dl->w0 = 0xDE000000U;
            dl->w1 = osVirtualToPhysical(*post_dls);
            dl++;
            post_dls++;
            dl->w0 = 0xDF000000U;
            dl->w1 = 0;

            if (*post_dls == NULL || *vtx_counts == 0xFF) {
                break;
            }
        }
    }

    return osVirtualToPhysical(dl_start);
}

void UiSprite_Step_0082(void *mesh_ptr, void *init_dl, void *post_dls_ptr, void *vtx_counts_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    void **post_dls = post_dls_ptr;
    const s32 *vtx_counts = vtx_counts_ptr;
    UiSpriteGfxCmd *dl_start = mesh->dl_buffers->buffers[gWorkMem_0400];
    UiSpriteVertex *vtx_buf = mesh->vtx_buffers->buffers[gWorkMem_0400];
    UiSpriteGfxCmd *dl = dl_start;
    u32 vtx_offset = 0;

    dl->w0 = 0xDE000000U;
    dl->w1 = osVirtualToPhysical(init_dl);
    dl++;

    if (*post_dls != NULL && *vtx_counts != 0xFF) {
        do {
            s32 count = *vtx_counts;

            dl->w0 = ((u32)(count & 0x7F) << 1) | 0x01000000U | ((u32)(count & 0xFF) << 12);
            dl->w1 = osVirtualToPhysical(&vtx_buf[vtx_offset]);
            dl++;
            dl->w0 = 0xDE000000U;
            dl->w1 = osVirtualToPhysical(*post_dls);
            dl++;
            dl->w0 = 0xDF000000U;
            dl->w1 = 0;
            vtx_offset = (vtx_offset + (u32)*vtx_counts) & 0xFFFFU;
            post_dls++;
            vtx_counts++;
        } while (*post_dls != NULL && *vtx_counts != 0xFF);
    }

    (void)osVirtualToPhysical(dl_start);
}

s32 UiSprite_Leaf_0083(void *mesh_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    const UiSpriteBoneEntry *entry = mesh->bones;
    UiSpriteVertex *dst_verts = mesh->vtx_buffers->buffers[gWorkMem_0400];
    u8 vtx_idx = 0;

    while (entry->tag != 0xFFU) {
        const UiSpriteVertex *src;
        UiSpriteVertex *dst;

        vtx_idx = entry->vertex_index;
        src = &mesh->base_verts[vtx_idx];
        dst = &dst_verts[vtx_idx];
        dst->pos.x = src->pos.x;
        dst->pos.y = src->pos.y;
        dst->pos.z = src->pos.z;
        entry++;
    }
    return UiSprite_Leaf_0043(mesh);
}

void UiSprite_Leaf_0084(
    void *attach_ptr,
    void *target_ptr,
    s32 vtx_idx,
    void *in_mtx,
    void *out_mtx,
    void *out_vec
) {
    UiSpriteMesh *attach = attach_ptr;
    const UiSpriteTarget *target = target_ptr;
    Vec3f pos;

    if ((attach->flags & 0x8000U) && (attach->flags & 0x4000U)) {
        pos.x = target->base_pos.x + attach->cached_pos.x;
        pos.y = target->base_pos.y + attach->cached_pos.y;
        pos.z = target->base_pos.z + attach->cached_pos.z;
    } else {
        void *work_buf = attach->vtx_buffers->buffers[gWorkMem_0401];
        Vec3f vtx_pos;
        Vec3f world_pos;

        UiSprite_Leaf_0058(work_buf, vtx_idx, &vtx_pos);
        UiSprite_Leaf_0044(in_mtx, &vtx_pos, &world_pos);
        pos.x = target->base_pos.x - (world_pos.x - attach->offset_pos.x);
        pos.y = target->base_pos.y - (world_pos.y - attach->offset_pos.y);
        pos.z = target->base_pos.z - (world_pos.z - attach->offset_pos.z);
    }

    UiSprite_Leaf_0044(out_mtx, &pos, out_vec);
}

void UiSprite_Leaf_0085(void *mesh_ptr, f32 scale, void *vec_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    Vec3f *vec = vec_ptr;
    UiSpriteBoneEntry *entry;

    ui_scale_vec3f(vec, scale);
    for (entry = mesh->bones; entry->tag != 0xFFU; entry++) {
        UiSprite_Leaf_0059(mesh, entry, vec);
    }
}

void UiSprite_Leaf_0086(void *mesh_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    UiSpriteBoneEntry *entry = mesh->bones;
    void *base_verts = mesh->base_verts;
    void *work_verts = mesh->vtx_buffers->buffers[gWorkMem_0400];

    while (entry->tag != 0xFFU) {
        UiSprite_Leaf_0061(work_verts, base_verts, entry);
        entry++;
    }
}

s32 UiSprite_Leaf_0087(void *mesh_ptr, void *limb_ptr) {
    if (limb_ptr != NULL) {
        return UiSprite_Leaf_0071(mesh_ptr, limb_ptr);
    }
    return 0;
}

void UiSprite_Leaf_0088(void *mesh_ptr) {
    UiSpriteMesh *mesh = mesh_ptr;
    UiSpriteBoneEntry *entry = mesh->bones;
    void *base_verts = mesh->base_verts;
    void *work_verts = mesh->vtx_buffers->buffers[gWorkMem_0400];
    u8 scratch[24];

    while (entry->tag != 0xFFU) {
        UiSprite_Leaf_0037(entry, base_verts, work_verts, scratch);
        UiSprite_Leaf_0038(work_verts, base_verts, entry, scratch);
        entry++;
    }
}

void UiSprite_Leaf_0089(void *attach_ptr, s32 vtx_idx, void *mtx_ptr) {
    UiSpriteMesh *attach = attach_ptr;
    void *work_buf = attach->vtx_buffers->buffers[gWorkMem_0400];
    Vec3f pos;

    UiSprite_Leaf_0058(work_buf, vtx_idx, &pos);
    UiSprite_Leaf_0044(mtx_ptr, &pos, &attach->offset_pos);
}

void UiSprite_Leaf_0090(s32 clamp_max, s32 axis, void *vtx_buf, void *indices_ptr, f32 limit) {
    const u16 *indices = indices_ptr;
    f32 pos[3];

    while (*indices != 0x8000U) {
        UiSprite_Leaf_0058(vtx_buf, *indices, pos);
        if (clamp_max ? (limit < pos[axis]) : (pos[axis] < limit)) {
            pos[axis] = limit;
            UiSprite_Leaf_0060(vtx_buf, *indices, pos);
        }
        indices++;
    }
}

void UiSprite_Leaf_0091(s32 clamp_max, s32 axis, void *vtx_buf, u16 vtx_idx, f32 limit) {
    f32 pos[3];
    s32 index = vtx_idx & 0xFFFFU;

    UiSprite_Leaf_0058(vtx_buf, index, pos);
    if (clamp_max ? (limit < pos[axis]) : (pos[axis] < limit)) {
        pos[axis] = limit;
        UiSprite_Leaf_0060(vtx_buf, (u16)index, pos);
    }
}

s32 UiSprite_Leaf_0092(void *vtx_buf, void *indices_ptr, void *ref_a_ptr, void *ref_b_ptr) {
    void *factor_raw = &gStaticData_0981;

    return ui_clamp_triad_y(vtx_buf, indices_ptr, ref_a_ptr, ref_b_ptr, 0, factor_raw);
}

void UiSprite_Leaf_0093(void *vtx_buf, s32 idx_raw, void *ref_ptr) {
    const Vec3f *ref = ref_ptr;
    u16 vtx_idx = (u16)(idx_raw & 0xFFFFU);
    Vec3f pos;

    if (vtx_idx != 0x8000U) {
        UiSprite_Leaf_0058(vtx_buf, vtx_idx, &pos);
        if (ref->y < pos.y) {
            pos.x += ref->x;
            pos.y = ref->y;
            if (ref->z != 0.0f) {
                pos.z = ref->z;
            }
            UiSprite_Leaf_0060(vtx_buf, vtx_idx, &pos);
        }
    }
}

s32 UiSprite_Leaf_0094(void *vtx_buf, void *indices_ptr, void *ref_a_ptr, void *ref_b_ptr) {
    void *factor_raw = &gStaticData_0982;

    return ui_clamp_triad_y(vtx_buf, indices_ptr, ref_a_ptr, ref_b_ptr, 1, factor_raw);
}

s32 UiSprite_Leaf_0095(void *vtx_buf, void *indices_ptr, void *rules_ptr) {
    const u16 *indices = indices_ptr;
    const UiSpriteClampRule *rule = rules_ptr;

    while (*indices != 0x8000U) {
        if (rule->axis_mask & 0x01U) {
            UiSprite_Leaf_0091(0, 0, vtx_buf, *indices, rule->min_bounds[0]);
        }
        if (rule->axis_mask & 0x02U) {
            UiSprite_Leaf_0091(0, 1, vtx_buf, *indices, rule->min_bounds[1]);
        }
        if (rule->axis_mask & 0x04U) {
            UiSprite_Leaf_0091(0, 2, vtx_buf, *indices, rule->min_bounds[2]);
        }
        if (rule->axis_mask & 0x08U) {
            UiSprite_Leaf_0091(1, 0, vtx_buf, *indices, rule->max_bounds[0]);
        }
        if (rule->axis_mask & 0x10U) {
            UiSprite_Leaf_0091(1, 1, vtx_buf, *indices, rule->max_bounds[1]);
        }
        if (rule->axis_mask & 0x20U) {
            UiSprite_Leaf_0091(1, 2, vtx_buf, *indices, rule->max_bounds[2]);
        }
        indices++;
        rule++;
    }
    return 0;
}

void UiSprite_Leaf_0096(void *obj_ptr) {
    CvlObjectNode *obj = obj_ptr;
    void *table_raw = &gStaticData_0308;
    const UiStateDispatchFn *dispatch_table = table_raw;
    s16 depth;
    u8 func_idx;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    func_idx = obj->state_stack[(depth * 2) + 1];
    dispatch_table[func_idx](obj);
    obj->state_depth -= 1;
}

void UiSprite_Step_0097(void *obj_ptr) {
    UiSpritePoolObj *obj = obj_ptr;
    void *raw_1622 = gStaticData_1622;
    void *const *arg_slot = raw_1622;
    void *pool_mem;
    UiSpritePoolEntry *entries;
    u32 i;

    pool_mem = CoreObj_Math_0131(0x1000, *arg_slot);
    obj->pool_mem = pool_mem;
    if (pool_mem != NULL) {
        obj->callback = UiSprite_Leaf_0100;
        gWorkMem_0202 = obj;
        entries = CoreObj_Step_0066(obj, 0, obj->pool_hdr.capacity * 0x78U, 0xF);
        gPoolObjectBasePtr = entries;
        if (entries != NULL) {
            for (i = 0; i < obj->pool_hdr.capacity; i++) {
                CoreObj_Leaf_0010(&entries[i], 0x78U);
            }
            obj->pool_hdr.active_count = 0;
            obj->pool_hdr.head_primary = NULL;
            obj->pool_hdr.head_secondary = NULL;
            obj->pool_hdr.work_mem = obj->pool_mem;
            gPoolObjectCountPtr = &obj->pool_hdr;
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void UiSprite_Step_0098(s32 unused_arg) {
    UiSpritePoolHeader *pool_hdr = gPoolObjectCountPtr;

    (void)unused_arg;
    UiSprite_Step_0099(pool_hdr->head_primary);
}
