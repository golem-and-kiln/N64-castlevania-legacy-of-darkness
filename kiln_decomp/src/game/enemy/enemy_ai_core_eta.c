/* 3x3 matrix/vector math, enemy pool node lifecycle, and distance-sorted enemy buckets. */

#include "game_api.h"
#include "enemy/enemy_ai_core_eta.h"

#define ENEMY_ANGLE_NORM 32767.0f
#define ENEMY_SORT_BUCKET_COUNT 15

static void *enemy_status_ptr(s32 status) {
    void *result = NULL;

    memcpy(&result, &status, sizeof(status));
    return result;
}

static void *enemy_dispatch_state_table(void *obj_ptr, void *table_raw) {
    EnemyCtrlObject *obj = obj_ptr;
    const EnemyStateHandler *handlers = table_raw;
    s16 depth;
    u8 handler_idx;
    void *result;

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_slots[depth].counter += 1U;
    handler_idx = obj->state_slots[depth].handler_index;
    result = handlers[handler_idx](obj_ptr);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return result;
}

static void enemy_compute_trig(const u16 *angles, f32 *sin_vals, f32 *cos_vals) {
    s32 i;

    for (i = 0; i < 3; i++) {
        sin_vals[i] = (f32)sins(angles[i]) / ENEMY_ANGLE_NORM;
        cos_vals[i] = (f32)coss(angles[i]) / ENEMY_ANGLE_NORM;
    }
}

void EnemyCore_Leaf_0087(void *mat_ptr) {
    EnemyMat3f *mat = mat_ptr;
    s32 row;
    s32 col;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            mat->m[row][col] = (row == col) ? 1.0f : 0.0f;
        }
    }
}

void EnemyCore_Leaf_0088(void *lhs_ptr, s32 rhs_addr, void *out_ptr) {
    const EnemyMat3f *lhs = lhs_ptr;
    void *rhs_raw = NULL;
    const EnemyMat3f *rhs;
    EnemyMat3f *out = out_ptr;
    EnemyMat3f product;
    s32 row;
    s32 col;
    s32 k;

    memcpy(&rhs_raw, &rhs_addr, sizeof(rhs_addr));
    rhs = rhs_raw;

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            f32 sum = 0.0f;

            for (k = 0; k < 3; k++) {
                sum += lhs->m[row][k] * rhs->m[k][col];
            }
            product.m[row][col] = sum;
        }
    }

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            out->m[row][col] = product.m[row][col];
        }
    }
}

void EnemyCore_Leaf_0089(void *mat_ptr, f32 x, f32 y, f32 z, void *out_x_ptr, void *out_y_ptr, void *out_z_ptr) {
    const EnemyMat3f *mat = mat_ptr;
    f32 *out_x = out_x_ptr;
    f32 *out_y = out_y_ptr;
    f32 *out_z = out_z_ptr;

    *out_x = (mat->m[2][0] * z) + ((mat->m[0][0] * x) + (mat->m[1][0] * y));
    *out_y = (mat->m[2][1] * z) + ((mat->m[0][1] * x) + (mat->m[1][1] * y));
    *out_z = (mat->m[2][2] * z) + ((mat->m[0][2] * x) + (mat->m[1][2] * y));
}

void EnemyCore_Leaf_0090(void *mat_ptr, void *in_vec_ptr, void *out_vec_ptr) {
    const EnemyMat3f *mat = mat_ptr;
    const Vec3f *in_vec = in_vec_ptr;
    Vec3f *out_vec = out_vec_ptr;

    out_vec->x = (in_vec->z * mat->m[2][0]) + ((mat->m[0][0] * in_vec->x) + (mat->m[1][0] * in_vec->y));
    out_vec->y = (in_vec->z * mat->m[2][1]) + ((mat->m[0][1] * in_vec->x) + (mat->m[1][1] * in_vec->y));
    out_vec->z = (in_vec->z * mat->m[2][2]) + ((mat->m[0][2] * in_vec->x) + (mat->m[1][2] * in_vec->y));
}

void EnemyCore_Math_0091(void *mat_ptr, void *angles_ptr) {
    EnemyMat3f *mat = mat_ptr;
    const u16 *angles = angles_ptr;
    f32 sin_vals[3];
    f32 cos_vals[3];

    enemy_compute_trig(angles, sin_vals, cos_vals);

    mat->m[0][0] = cos_vals[1] * cos_vals[2];
    mat->m[0][1] = (cos_vals[0] * sin_vals[2]) + (cos_vals[2] * (-sin_vals[1]) * (-sin_vals[0]));
    mat->m[0][2] = (sin_vals[0] * sin_vals[2]) + (cos_vals[2] * (-sin_vals[1]) * cos_vals[0]);
    mat->m[1][0] = cos_vals[1] * (-sin_vals[2]);
    mat->m[1][1] = (cos_vals[0] * cos_vals[2]) + ((-sin_vals[2]) * (-sin_vals[1]) * (-sin_vals[0]));
    mat->m[1][2] = (sin_vals[0] * cos_vals[2]) + ((-sin_vals[2]) * (-sin_vals[1]) * cos_vals[0]);
    mat->m[2][0] = sin_vals[1];
    mat->m[2][1] = (-sin_vals[0]) * cos_vals[1];
    mat->m[2][2] = cos_vals[0] * cos_vals[1];
}

void EnemyCore_Math_0092(void *mat_ptr, void *angles_ptr) {
    EnemyMat3f *mat = mat_ptr;
    const u16 *angles = angles_ptr;
    f32 sin_vals[3];
    f32 cos_vals[3];

    enemy_compute_trig(angles, sin_vals, cos_vals);

    mat->m[0][0] = cos_vals[2] * cos_vals[1];
    mat->m[0][1] = sin_vals[2] * cos_vals[1];
    mat->m[0][2] = -sin_vals[1];
    mat->m[1][0] = (cos_vals[2] * (sin_vals[0] * sin_vals[1])) + (cos_vals[0] * (-sin_vals[2]));
    mat->m[1][1] = (sin_vals[2] * (sin_vals[0] * sin_vals[1])) + (cos_vals[0] * cos_vals[2]);
    mat->m[1][2] = cos_vals[1] * sin_vals[0];
    mat->m[2][0] = (cos_vals[2] * (cos_vals[0] * sin_vals[1])) + ((-sin_vals[0]) * (-sin_vals[2]));
    mat->m[2][1] = (sin_vals[2] * (cos_vals[0] * sin_vals[1])) + ((-sin_vals[0]) * cos_vals[2]);
    mat->m[2][2] = cos_vals[1] * cos_vals[0];
}

void EnemyCore_Math_0093(void *mat_ptr, s16 angle) {
    EnemyMat3f *mat = mat_ptr;
    u16 masked_angle = (u16)angle;
    f32 sin_a = (f32)sins(masked_angle) / ENEMY_ANGLE_NORM;
    f32 cos_a = (f32)coss(masked_angle) / ENEMY_ANGLE_NORM;

    EnemyCore_Leaf_0087(mat);
    mat->m[1][2] = sin_a;
    mat->m[2][1] = -sin_a;
    mat->m[1][1] = cos_a;
    mat->m[2][2] = cos_a;
}

void EnemyCore_Math_0094(void *mat_ptr, s16 angle) {
    EnemyMat3f *mat = mat_ptr;
    u16 masked_angle = (u16)angle;
    f32 sin_a = (f32)sins(masked_angle) / ENEMY_ANGLE_NORM;
    f32 cos_a = (f32)coss(masked_angle) / ENEMY_ANGLE_NORM;

    EnemyCore_Leaf_0087(mat);
    mat->m[2][0] = sin_a;
    mat->m[0][2] = -sin_a;
    mat->m[0][0] = cos_a;
    mat->m[2][2] = cos_a;
}

void EnemyCore_Math_0095(void *mat_ptr, s16 angle) {
    EnemyMat3f *mat = mat_ptr;
    u16 masked_angle = (u16)angle;
    f32 sin_a = (f32)sins(masked_angle) / ENEMY_ANGLE_NORM;
    f32 cos_a = (f32)coss(masked_angle) / ENEMY_ANGLE_NORM;

    EnemyCore_Leaf_0087(mat);
    mat->m[0][1] = sin_a;
    mat->m[1][0] = -sin_a;
    mat->m[0][0] = cos_a;
    mat->m[1][1] = cos_a;
}

void EnemyCore_Math_0096(void *mat_ptr, f32 sx, f32 sy, f32 sz) {
    EnemyMat3f *mat = mat_ptr;

    EnemyCore_Leaf_0087(mat);
    mat->m[0][0] = sx;
    mat->m[1][1] = sy;
    mat->m[2][2] = sz;
}

void EnemyCore_Math_0097(void *mat_ptr, f32 sx) {
    EnemyMat3f *mat = mat_ptr;

    EnemyCore_Leaf_0087(mat);
    mat->m[0][0] = sx;
}

void EnemyCore_Math_0098(void *mat_ptr, f32 sy) {
    EnemyMat3f *mat = mat_ptr;

    EnemyCore_Leaf_0087(mat);
    mat->m[1][1] = sy;
}

void EnemyCore_Math_0099(void *mat_ptr, f32 sz) {
    EnemyMat3f *mat = mat_ptr;

    EnemyCore_Leaf_0087(mat);
    mat->m[2][2] = sz;
}

void EnemyCore_Leaf_0100(void *out_ptr, void *in_ptr) {
    const EnemyMat3f *in_mat = in_ptr;
    EnemyMat3f *out_mat = out_ptr;
    EnemyMat3f transposed;
    s32 row;
    s32 col;

    for (col = 0; col < 3; col++) {
        for (row = 0; row < 3; row++) {
            transposed.m[col][row] = in_mat->m[row][col];
        }
    }

    for (row = 0; row < 3; row++) {
        for (col = 0; col < 3; col++) {
            out_mat->m[row][col] = transposed.m[row][col];
        }
    }
}

void *EnemyCore_Leaf_0101(void *obj_ptr) {
    void *table_raw = &gStaticData_1594;

    return enemy_dispatch_state_table(obj_ptr, table_raw);
}

void EnemyCore_Step_0102(void *ctrl_ptr) {
    EnemyCtrlObject *ctrl = ctrl_ptr;
    void *created;

    created = CoreObj_Math_0131(0x1000, gWorkMem_0319[0]);
    ctrl->pool_root = created;
    memcpy(&gWorkMem_0307, &created, sizeof(gWorkMem_0307));
    CoreObj_Leaf_0039(ctrl->state_slots, &ctrl->state_depth);
}

void EnemyCore_Step_0103(void *ctrl_ptr) {
    EnemyCtrlObject *ctrl = ctrl_ptr;
    EnemyPoolNode *node = ctrl->pool_root->first_child;

    while (node != NULL) {
        EnemySpawnSpec *spec = node->spec;

        ctrl->cur_spec = spec;
        ctrl->cur_ctx = node->spawn_ctx;
        if (WorldGen_Step_0034(ctrl, node->transform_data) != 0) {
            EnemyCore_Step_0104(node);
        } else {
            node->tint.r = gGameState.state_field_2B0C;
            node->tint.g = gGameState.state_field_2B0D;
            node->tint.b = gGameState.state_field_2B0E;
            node->tint.a = gGameState.pad_gs_2B0F[0];
            node->alt_tint.r = gGameState.state_field_007C;
            node->alt_tint.g = gGameState.state_field_007D;
            node->alt_tint.b = gGameState.state_field_007E;
            node->alt_tint.a = gGameState.state_field_007F;
            if (spec->attr_flags & 0x1000U) {
                node->tint.a = 0x80U;
            }
            if ((spec->attr_flags & 0x1800U) == 0x1800U) {
                WorldGen_Math_0136(node);
            }
        }
        node = node->next_sibling;
    }
}

void EnemyCore_Step_0104(void *node_ptr) {
    EnemyPoolNode *node = node_ptr;
    EnemySpawnSpec *spec = node->spec;
    u16 flags = spec->flags_02;
    void *spawn_ctx = node->spawn_ctx;
    void *counters_raw = &kFloatConst_0270;
    EnemyPoolCounters *counters = counters_raw;

    if (flags & 0x2000U) {
        spec->flags_02 = (u16)(flags & 0x7FFFU);
        if (WorldGen_Leaf_0028(spawn_ctx) != 0) {
            spec->flags_02 |= 0x1000U;
        }
        spec->flags_02 &= 0xDFFFU;
    } else {
        spec->flags_02 = (u16)(flags & 0x7FFFU);
        if (WorldGen_Leaf_0011(spec->payload) == 0) {
            spec->flags_02 |= 0x1000U;
        }
    }
    counters->spawn_count -= 1;
    CoreObj_Step_0117(node, 0U);
}

void *EnemyCore_Leaf_0105(void *obj_ptr) {
    void *table_raw = &gStaticData_1595;

    return enemy_dispatch_state_table(obj_ptr, table_raw);
}

void EnemyCore_Step_0106(void *ctrl_ptr) {
    EnemyCtrlObject *ctrl = ctrl_ptr;
    EnemySpawnSpec *spec = ctrl->cur_spec;
    void *pool_ptr = NULL;
    s16 alloc_flags;
    EnemyPoolNode *spawned;
    void *stage_tables_raw = &gStaticData_1376;
    const EnemyStageAssetTable *stage_tables = stage_tables_raw;
    const EnemyStageAssetEntry *stage_entries;
    void *model_data;
    void *counters_raw = &kFloatConst_0270;
    EnemyPoolCounters *counters = counters_raw;
    s16 work_mode;

    memcpy(&pool_ptr, &gWorkMem_0307, sizeof(gWorkMem_0307));
    if (pool_ptr == NULL) {
        ctrl->callback(ctrl);
        return;
    }

    alloc_flags = 1;
    if (!(spec->flags_00 & 0x200U) && !(spec->flags_00 & 0x100U)) {
        alloc_flags = 0x2001;
    }
    if (spec->attr_flags & 0x1000U) {
        alloc_flags |= 0x200;
    }

    spawned = CoreObj_Math_0131(alloc_flags, pool_ptr);
    if (spawned == NULL) {
        ctrl->callback(ctrl);
        return;
    }

    spawned->spec = spec;
    spawned->spawn_ctx = ctrl->cur_ctx;
    spawned->anim_param = gGameState.state_field_2B14;

    stage_entries = stage_tables[gGameState.stage_overlay_index].entries;
    model_data = stage_entries[spec->attr_flags & 0xFFU].model_data;
    spawned->model_phys = osVirtualToPhysical(&gStaticData_1416);
    spawned->model_data = model_data;

    if (spec->attr_flags & 0x800U) {
        spawned->flags |= 0x800U;
    }
    if (spec->attr_flags & 0x200U) {
        spawned->flags |= 0x20U;
    }
    if (spec->attr_flags & 0x100U) {
        spawned->flags |= 0x40U;
    }

    spawned->anim_state = WorldGen_Step_0104(model_data, spawned->anim_param, 8);
    spawned->flags |= 0x100U;
    spawned->tint.r = gGameState.state_field_2B0C;
    spawned->tint.g = gGameState.state_field_2B0D;
    spawned->tint.b = gGameState.state_field_2B0E;
    spawned->tint.a = gGameState.pad_gs_2B0F[0];
    spawned->alt_tint.r = gGameState.state_field_007C;
    spawned->alt_tint.g = gGameState.state_field_007D;
    spawned->alt_tint.b = gGameState.state_field_007E;
    spawned->alt_tint.a = gGameState.state_field_007F;
    if (spec->attr_flags & 0x1000U) {
        spawned->tint.a = 0x80U;
    }

    WorldGen_Leaf_0036(ctrl, spawned);
    work_mode = (s16)gWorkMem_0445;
    if (work_mode == 0x2D) {
        spawned->type_id &= 0xFFFEU;
        spawned->flags |= 0x80U;
        spawned->type_id |= 0x10U;
    }

    WorldGen_Leaf_0039(ctrl);
    counters->spawn_count += 1;
    CoreObj_Leaf_0039(ctrl->state_slots, &ctrl->state_depth);
}

void EnemyCore_Step_0107(void *obj_ptr) {
    void *counters_raw = &kFloatConst_0270;
    EnemyPoolCounters *counters = counters_raw;

    counters->active_count -= 1;
    CoreObj_Step_0075(obj_ptr);
}

void *EnemyCore_Leaf_0108(void *obj_ptr) {
    void *table_raw = &gStaticData_1596;

    return enemy_dispatch_state_table(obj_ptr, table_raw);
}

void EnemyCore_Step_0109(void *ctrl_ptr) {
    EnemyCtrlObject *ctrl = ctrl_ptr;

    CoreObj_Leaf_0010(&gWorkMem_0372, 0x78U);
    CoreObj_Leaf_0039(ctrl->state_slots, &ctrl->state_depth);
}

void EnemyCore_Math_0110(s32 unused_arg) {
    void *buckets_raw = &gWorkMem_0372;
    EnemySortBucket *buckets = buckets_raw;
    void *cam_raw = gGameState.state_field_2960;
    EnemyPoolNode *cam_node = cam_raw;
    s32 bucket_idx;

    (void)unused_arg;

    for (bucket_idx = 0; bucket_idx < ENEMY_SORT_BUCKET_COUNT; bucket_idx++) {
        EnemySortNode *cur = buckets[bucket_idx].head;
        EnemySortNode *sorted[ENEMY_SORT_BUCKET_COUNT];
        u32 count = 0U;
        u32 i;
        u32 j;

        if (cur == NULL) {
            continue;
        }

        CoreObj_Leaf_0010(sorted, sizeof(sorted));
        while (cur != NULL) {
            sorted[count] = cur;
            cur->distance = WorldGen_Math_0148(cam_node->transform_data, cur->target_node->transform_data);
            cur = cur->next;
            count += 1U;
        }

        for (i = 0U; (i + 1U) < count; i++) {
            for (j = i; j < count; j++) {
                if (sorted[j]->distance < sorted[i]->distance) {
                    EnemySortNode *swap = sorted[i];

                    sorted[i] = sorted[j];
                    sorted[j] = swap;
                }
            }
        }

        for (i = 0U; i < count; i++) {
            sorted[i]->sort_rank = (u8)i;
        }
    }
}

void *EnemyCore_Leaf_0111(void *node_ptr) {
    EnemySortNode *node = node_ptr;
    void *buckets_raw = &gWorkMem_0372;
    EnemySortBucket *buckets = buckets_raw;
    EnemySortBucket *target = NULL;
    s32 i;

    if ((node->next != NULL) || (node->prev != NULL)) {
        return enemy_status_ptr(1);
    }

    for (i = 0; i < ENEMY_SORT_BUCKET_COUNT; i++) {
        if ((buckets[i].head != NULL) && (node->group_id == buckets[i].head->group_id)) {
            target = &buckets[i];
            break;
        }
    }

    if (target == NULL) {
        for (i = 0; i < ENEMY_SORT_BUCKET_COUNT; i++) {
            if (buckets[i].head == NULL) {
                target = &buckets[i];
                break;
            }
        }
    }

    if (target == NULL) {
        return enemy_status_ptr(1);
    }

    if (target->head == NULL) {
        target->head = node;
    } else {
        target->tail->next = node;
        node->prev = target->tail;
    }
    target->tail = node;
    return NULL;
}

void *EnemyCore_Leaf_0112(void *node_ptr) {
    EnemySortNode *node = node_ptr;
    void *buckets_raw = &gWorkMem_0372;
    EnemySortBucket *buckets = buckets_raw;
    EnemySortBucket *target = NULL;
    EnemySortNode *prev;
    EnemySortNode *next;
    s32 i;

    for (i = 0; i < ENEMY_SORT_BUCKET_COUNT; i++) {
        if ((buckets[i].head != NULL) && (node->group_id == buckets[i].head->group_id)) {
            target = &buckets[i];
            break;
        }
    }

    if (target == NULL) {
        return enemy_status_ptr(1);
    }

    prev = node->prev;
    next = node->next;
    if (prev == NULL) {
        if (next == NULL) {
            target->head = NULL;
            target->tail = NULL;
        } else {
            target->head = next;
            next->prev = NULL;
        }
    } else if (next == NULL) {
        prev->next = NULL;
        target->tail = prev;
    } else {
        prev->next = next;
        next->prev = prev;
    }

    node->prev = NULL;
    node->next = NULL;
    return NULL;
}
