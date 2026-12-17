/* Audio controller slots, sound emitter dispatch, and 3D vector math helpers. */

#include "game_api.h"
#include "boot/archive_and_memory_gamma.h"

static f32 archive_sqrtf(f32 val) {
    f32 guess;
    s32 i;

    if (val <= 0.0f) {
        return 0.0f;
    }
    guess = (val > 1.0f) ? val : 1.0f;
    for (i = 0; i < 24; i++) {
        guess = 0.5f * (guess + (val / guess));
    }
    return guess;
}

static f32 archive_vec3f_length(const Vec3f *vec) {
    return archive_sqrtf((vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z));
}

void Archive_Leaf_0079(s32 unused) {
    (void)unused;
}

void * Archive_Step_0080(void *parent) {
    ArchiveControllerNode *node = CoreObj_Step_0054(parent, 0x8B);
    void *block;
    void *init_raw = &gStaticData_1622;
    void **init_slot = init_raw;

    if (node != NULL) {
        block = CoreObj_Step_0125();
        if (block != NULL) {
            node->audio_handle = CoreObj_Leaf_0127(block, *init_slot);
        } else {
            node->callback(node);
        }
    }
    return node;
}

void Archive_Leaf_0081(void *node_ptr) {
    ArchiveControllerNode *node = node_ptr;
    void *table_raw = &gStaticData_0025;
    ArchiveNodeCallback *table = table_raw;
    s16 depth;

    depth = node->state_depth + 1;
    node->state_depth = depth;
    node->states[depth].step++;
    table[node->states[depth].handler](node);
    node->state_depth--;
}

void Archive_Step_0082(void *node_ptr) {
    ArchiveControllerNode *node = node_ptr;
    void *table_raw = &gStaticData_0025;
    ArchiveNodeCallback *table = table_raw;
    void *init_raw = &gStaticData_1622;
    void **init_slot = init_raw;
    s16 *flags_ptr = node->audio_handle;
    s16 mode;
    s16 depth;

    if (flags_ptr == NULL) {
        flags_ptr = CoreObj_Leaf_0127(CoreObj_Step_0125(), *init_slot);
        node->audio_handle = flags_ptr;
    }
    mode = (*flags_ptr < 0) ? 2 : 1;
    /* Hardware passes &node->states in $a0; game_api.h types param 1 as s32. */
    CoreObj_Leaf_0044(NULL, &node->state_depth, mode);
    depth = node->state_depth;
    node->states[depth].step++;
    table[node->states[depth].handler](node);
}

void Archive_Step_0083(void) {
    /* Hardware tail-forwards $a0 from callback table; game_api.h prototype is void. */
    Archive_Leaf_0086(NULL);
}

void Archive_Leaf_0084(s32 unused) {
    (void)unused;
}

s32 Archive_Leaf_0085(s32 obj_addr, s32 packed_id, s32 value) {
    s32 slot = packed_id & 0xF;
    ArchiveControllerNode *node = NULL;
    void *res;

    (void)obj_addr;
    if (node != NULL && node->slots[slot] != NULL) {
        return 1;
    }
    res = CoreObj_Step_0067(node, 0, (u32)(packed_id >> 16), slot);
    if (res == NULL) {
        return 0;
    }
    (void)value;
    return 1;
}

void Archive_Leaf_0086(void *node_ptr) {
    ArchiveControllerNode *node = node_ptr;
    void *table_raw = &gStaticData_0026;
    ArchiveNodeCallback *table = table_raw;
    s32 i;

    for (i = 0; i < 16; i++) {
        if (node->slots[i] != NULL) {
            table[i](node);
        }
    }
}

void Archive_Step_0087(void *node_ptr) {
    ArchiveControllerNode *node = node_ptr;
    s32 *channels = node->slots[0];
    void *audio_ctx = node->audio_handle;
    void *work_raw = &gWorkMem_0042;
    void **work_ptr = work_raw;
    ArchiveWorkState *work = *work_ptr;
    s32 idx;
    s32 i;

    channels[0] = 0;
    for (i = 0; i < 2; i++) {
        if (channels[i + 1] != 0) {
            Archive_Leaf_0074(audio_ctx, channels[i + 1]);
            channels[i + 1] = 0;
        }
    }

    idx = work->count - 1;
    if (idx >= 2) {
        idx = 1;
    }
    Archive_Leaf_0071(audio_ctx, work->bank_id);
    for (; idx >= 0; idx--) {
        channels[idx + 1] = Archive_Leaf_0073(audio_ctx, work->entries[idx].id, (u8)work->entries[idx].param);
    }
}

void Archive_Math_0088(void *node_ptr) {
    ArchiveControllerNode *node = node_ptr;
    void **emitters = node->slots[1];
    void *audio_ctx = node->audio_handle;
    Vec3f *listener_pos = emitters[0];
    ArchiveSoundEmitter *ent;
    s32 i;

    for (i = 0; i < 7; i++) {
        if (emitters[i + 1] != NULL) {
            emitters[i + 1] = NULL;
            Archive_Leaf_0074(audio_ctx, i + 1);
        }
    }

    ent = CoreObj_Step_0056(0x8C);
    while (ent != NULL) {
        if ((ent->flags & CVL_FLAG_HIGH_BIT16) == 0 && (ent->sound_id & ~0xFF) != 0) {
            f32 dx = ent->pos.x - listener_pos->x;
            f32 dy = ent->pos.y - listener_pos->y;
            f32 dz = ent->pos.z - listener_pos->z;
            f32 dist = archive_sqrtf((dx * dx) + (dy * dy) + (dz * dz));

            if (dist < ent->outer_radius) {
                s32 sound_param = ent->sound_id;
                f32 inner = ent->inner_radius;

                if (inner < dist) {
                    CoreMath_Leaf_0182(&sound_param, (dist - inner) / (ent->outer_radius - inner), 0);
                }
                if ((f64)dist != 0.0) {
                    f32 scale = 127.0f / dist;
                    s32 dir_x = (s32)(dx * scale);
                    s32 dir_y = (s32)(dy * scale);
                    s32 dir_z = (s32)(dz * scale);
                    u32 dir_packed = (((u32)dir_x & 0xFFU) << 24)
                                   | (((u32)dir_y & 0xFFU) << 16)
                                   | (((u32)dir_z & 0xFFU) << 8);
                    s8 slot = Archive_Leaf_0073(audio_ctx, sound_param, (u8)dir_packed);

                    emitters[slot] = ent;
                }
            }
        }
        ent = CoreObj_Leaf_0055(0x8C, ent);
    }
}

void Archive_Leaf_0089(s32 unused) {
    (void)unused;
}

s16 Archive_Math_0090(f32 val) {
    f32 sq = val * val;
    f32 opp = (sq > 1.0f) ? 0.0f : archive_sqrtf(1.0f - sq);

    return CoreObj_Math_0112(opp, val);
}

void Archive_Math_0091(f32 val) {
    f32 sq = val * val;
    f32 adj = (sq > 1.0f) ? 0.0f : archive_sqrtf(1.0f - sq);

    CoreObj_Math_0112(val, adj);
}

f32 Archive_Step_0092(void *a_ptr, void *b_ptr) {
    Vec3f diff;

    Archive_Leaf_0096(&diff, a_ptr, b_ptr);
    Archive_Math_0093(&diff);
    return archive_vec3f_length(&diff);
}

f32 Archive_Math_0093(void *vec_ptr) {
    const Vec3f *vec = vec_ptr;

    return archive_vec3f_length(vec);
}

f32 Archive_Math_0094(void *dst_ptr, void *src_ptr, f32 target_len) {
    const Vec3f *src = src_ptr;
    f32 len = archive_vec3f_length(src);

    if (len != 0.0f) {
        Archive_Leaf_0099(dst_ptr, src_ptr, target_len / len);
    } else {
        Archive_Leaf_0106(dst_ptr, 0.0f, 0.0f, 0.0f);
    }
    return len;
}

void Archive_Leaf_0095(void *dst_ptr, void *a_ptr, void *b_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *a = a_ptr;
    const Vec3f *b = b_ptr;

    dst->x = b->x + a->x;
    dst->y = b->y + a->y;
    dst->z = b->z + a->z;
}

void Archive_Leaf_0096(void *dst_ptr, void *a_ptr, void *b_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *a = a_ptr;
    const Vec3f *b = b_ptr;

    dst->x = a->x - b->x;
    dst->y = a->y - b->y;
    dst->z = a->z - b->z;
}

void Archive_Leaf_0097(void *dst_ptr, void *src_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *src = src_ptr;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

void Archive_Step_0098(void *a_ptr, void *b_ptr) {
    Vec3f temp;

    Archive_Leaf_0097(&temp, a_ptr);
    Archive_Leaf_0097(a_ptr, b_ptr);
    Archive_Leaf_0097(b_ptr, &temp);
}

void Archive_Leaf_0099(void *dst_ptr, void *src_ptr, f32 scale) {
    Vec3f *dst = dst_ptr;
    const Vec3f *src = src_ptr;

    dst->x = src->x * scale;
    dst->y = src->y * scale;
    dst->z = src->z * scale;
}

void Archive_Leaf_0100(void *dst_ptr, void *src_ptr, f32 divisor) {
    Vec3f *dst = dst_ptr;
    const Vec3f *src = src_ptr;
    f32 inv = 1.0f / divisor;

    dst->x = src->x * inv;
    dst->y = src->y * inv;
    dst->z = src->z * inv;
}

void Archive_Leaf_0101(void *dst_ptr, void *src_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *src = src_ptr;

    dst->x = -src->x;
    dst->y = -src->y;
    dst->z = -src->z;
}

f32 Archive_Math_0102(void *dst_ptr, void *src_ptr) {
    const Vec3f *src = src_ptr;
    f32 len = archive_vec3f_length(src);

    if (len != 0.0f) {
        Archive_Leaf_0100(dst_ptr, src_ptr, len);
    }
    return len;
}

f32 Archive_Leaf_0103(void *a_ptr, void *b_ptr) {
    const Vec3f *a = a_ptr;
    const Vec3f *b = b_ptr;

    return (b->z * a->z) + ((a->x * b->x) + (a->y * b->y));
}

void Archive_Leaf_0104(void *dst_ptr, void *a_ptr, void *b_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *a = a_ptr;
    const Vec3f *b = b_ptr;
    f32 ax = a->x;
    f32 ay = a->y;
    f32 az = a->z;
    f32 bx = b->x;
    f32 by = b->y;
    f32 bz = b->z;

    dst->x = (ay * bz) - (by * az);
    dst->y = (az * bx) - (bz * ax);
    dst->z = (ax * by) - (bx * ay);
}
