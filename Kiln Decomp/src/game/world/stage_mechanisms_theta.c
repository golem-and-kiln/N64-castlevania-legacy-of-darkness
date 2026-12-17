/*
 * Stage mechanism collision detection, BSP ray/AABB traversal, and matrix decomposition.
 */

#include "game_api.h"
#include "world/stage_mechanisms_theta.h"

static WorldMechWork *WorldMech_GetWork(void) {
    void *work_raw = gWorkMem_0348;
    WorldMechWork *const *work_ptr = work_raw;

    return *work_ptr;
}

static void WorldMech_ScaleHitRecord(WorldMechHitRecord *rec) {
    if (rec->active != 0) {
        rec->dist = __osSdkHelper_118(rec->dist_sq) * kFloatConst_0083;
        rec->pos.x *= kFloatConst_0083;
        rec->pos.y *= kFloatConst_0083;
        rec->pos.z *= kFloatConst_0083;
    }
}

static void WorldMech_TraverseNodes(WorldMechModelNode *node, s32 use_world_mtx, s32 use_rot) {
    while (node != NULL) {
        WorldMech_Math_0184(node, use_world_mtx, use_rot);
        if (node->first_child != NULL) {
            WorldMech_TraverseNodes(node->first_child, use_world_mtx, use_rot);
        }
        if ((node->next_sibling == NULL) || (node->type_flags & 0x800U)) {
            break;
        }
        node = node->next_sibling;
    }
}

static void WorldMech_CopySlotBounds(WorldMechWork *work, const WorldMechSlot *slot) {
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            work->cur_bounds[i][j] = slot->bounds[i][j];
        }
    }
}

void WorldMech_Leaf_0175(s32 param_a, s32 param_b, s32 param_c) {
    (void)param_a;
    (void)param_b;
    (void)param_c;
}

void WorldMech_Leaf_0176(s32 param_a, s32 param_b) {
    (void)param_a;
    (void)param_b;
}

void WorldMech_Leaf_0177(s32 param_a, s32 param_b, s32 param_c) {
    (void)param_a;
    (void)param_b;
    (void)param_c;
}

void WorldMech_Leaf_0178(s32 param_a, s32 param_b, s32 param_c) {
    (void)param_a;
    (void)param_b;
    (void)param_c;
}

void WorldMech_Math_0179(void *src_mtx, void *out_pos_ptr, void *out_rot_ptr, void *out_scale_ptr) {
    CvlMtx4f mtx;
    Vec3f *out_pos = out_pos_ptr;
    Vec3s *out_rot = out_rot_ptr;
    Vec3f *out_scale = out_scale_ptr;
    f32 horiz;

    CoreObj_Leaf_0011(src_mtx, &mtx, sizeof(mtx));

    out_pos->x = mtx.m[3][0];
    out_pos->y = mtx.m[3][1];
    out_pos->z = mtx.m[3][2];

    out_scale->x = __osSdkHelper_118(
        (mtx.m[0][0] * mtx.m[0][0]) + (mtx.m[0][1] * mtx.m[0][1]) + (mtx.m[0][2] * mtx.m[0][2]));
    out_scale->y = __osSdkHelper_118(
        (mtx.m[1][0] * mtx.m[1][0]) + (mtx.m[1][1] * mtx.m[1][1]) + (mtx.m[1][2] * mtx.m[1][2]));
    out_scale->z = __osSdkHelper_118(
        (mtx.m[2][0] * mtx.m[2][0]) + (mtx.m[2][1] * mtx.m[2][1]) + (mtx.m[2][2] * mtx.m[2][2]));

    if (out_scale->x != 0.0f) {
        f32 inv_x = 1.0f / out_scale->x;
        mtx.m[0][0] *= inv_x;
        mtx.m[1][0] *= inv_x;
        mtx.m[2][0] *= inv_x;
    }
    if (out_scale->y != 0.0f) {
        f32 inv_y = 1.0f / out_scale->y;
        mtx.m[0][1] *= inv_y;
        mtx.m[1][1] *= inv_y;
        mtx.m[2][1] *= inv_y;
    }
    if (out_scale->z != 0.0f) {
        f32 inv_z = 1.0f / out_scale->z;
        mtx.m[0][2] *= inv_z;
        mtx.m[1][2] *= inv_z;
        mtx.m[2][2] *= inv_z;
    }

    horiz = __osSdkHelper_118((mtx.m[1][0] * mtx.m[1][0]) + (mtx.m[0][0] * mtx.m[0][0]));
    out_rot->y = (s16)(-WorldMech_Math_0180(-mtx.m[2][0], horiz, 0, 0));

    if (horiz == 0.0f) {
        out_rot->x = 0;
        out_rot->z = (s16)(-WorldMech_Math_0180(-mtx.m[0][1], mtx.m[1][1], 0, 0));
    } else {
        f32 inv_horiz = 1.0f / horiz;
        out_rot->x = (s16)(-WorldMech_Math_0180(mtx.m[2][1] * inv_horiz, mtx.m[2][2] * inv_horiz, 0, 0));
        out_rot->z = (s16)(-WorldMech_Math_0180(mtx.m[1][0] * inv_horiz, mtx.m[0][0] * inv_horiz, 0, 0));
    }
}

s32 WorldMech_Math_0180(f32 y, f32 x, s32 unused0, s32 unused1) {
    f32 abs_x;
    f32 abs_y;

    (void)unused0;
    (void)unused1;

    abs_x = (x < 0.0f) ? -x : x;
    abs_y = (y < 0.0f) ? -y : y;
    while ((abs_x > 32768.0f) || (abs_y > 32768.0f)) {
        x *= kFloatConst_0081;
        y *= kFloatConst_0081;
        abs_x = (x < 0.0f) ? -x : x;
        abs_y = (y < 0.0f) ? -y : y;
    }

    return CoreObj_Leaf_0110((s32)(y * kFloatConst_0082), (s32)(x * kFloatConst_0082));
}

void *WorldMech_Math_0181(void *pos_a_ptr, void *pos_b_ptr, s32 unused) {
    const f32 *pos_a = pos_a_ptr;
    const f32 *pos_b = pos_b_ptr;
    f32 scaled_a[3];
    f32 scaled_b[3];
    WorldMechColCtx *col_ctx = gWorkMem_0337;
    WorldMechWork *work;
    WorldMechObjEntry *entry;
    s32 i;
    s32 entry_index;

    (void)unused;

    for (i = 0; i < 3; i++) {
        scaled_a[i] = pos_a[i] * 10.0f;
        scaled_b[i] = pos_b[i] * 10.0f;
    }

    EnemyCore_Leaf_0003(gWorkMem_0347, col_ctx->col_id, NULL);
    EnemyCore_Leaf_0004(scaled_a, scaled_b);

    WorldMech_Step_0186(col_ctx->fixed_groups[0], col_ctx->fixed_bsps[0]);
    WorldMech_Step_0186(col_ctx->fixed_groups[1], col_ctx->fixed_bsps[1]);
    WorldMech_Step_0186(col_ctx->fixed_groups[2], col_ctx->fixed_bsps[2]);

    for (i = 0; i < col_ctx->group_count; i++) {
        WorldMech_Step_0186(col_ctx->groups[i], col_ctx->bsps[i]);
    }

    entry = gWorkMem_0318[0];
    entry_index = 0;
    while (entry != NULL) {
        WorldMechActorObj *obj = entry->obj;
        if (obj != NULL) {
            WorldMechModelNode *model = obj->model;
            if (model != NULL) {
                s32 use_rot = 1;
                s32 obj_kind = (s32)(obj->kind_id & 0x7FFU);

                work = WorldMech_GetWork();
                work->entry_index = entry_index;
                work->current_obj = obj;

                if ((obj_kind >= 0x282) && (obj_kind < 0x285)) {
                    use_rot = 0;
                }

                WorldMech_Math_0184(model, 0, use_rot);
                if (model->first_child != NULL) {
                    if (model->flags & CVL_FLAG_HIGH_BIT16) {
                        WorldMech_Step_0182(model->first_child, use_rot);
                    } else {
                        WorldMech_Step_0183(model->first_child, use_rot);
                    }
                }
            }
        }
        entry = entry->next;
        entry_index++;
    }

    work = WorldMech_GetWork();
    for (i = 0; i < 3; i++) {
        WorldMech_ScaleHitRecord(&work->primary_hits[i]);
        WorldMech_ScaleHitRecord(&work->secondary_hits[i]);
    }

    return work;
}

s32 WorldMech_Step_0182(void *node_ptr, s32 use_rot) {
    WorldMechModelNode *node = node_ptr;

    WorldMech_TraverseNodes(node, 1, use_rot);
    return 0;
}

s32 WorldMech_Step_0183(void *node_ptr, s32 use_rot) {
    WorldMechModelNode *node = node_ptr;

    WorldMech_TraverseNodes(node, 0, use_rot);
    return 0;
}

void WorldMech_Math_0184(void *node_ptr, s32 use_world_mtx, s32 use_rot) {
    WorldMechModelNode *node = node_ptr;
    WorldMechModelData *data = node->data;
    WorldMechColCtx *col_ctx = gWorkMem_0337;
    WorldMechWork *work;
    u16 mesh_id;
    u16 slot_id;
    WorldMechSlot *slot;
    WorldMechQuery query;
    WorldMechQuery *query_ptr;
    Vec3f pos;
    Vec3f scale_out;

    if ((data == NULL) || ((node->type_flags & 1U) == 0)) {
        return;
    }

    mesh_id = data->mesh_id;
    if (mesh_id == 0) {
        return;
    }

    slot_id = col_ctx->id_table[mesh_id - 1].slot_id;
    if (slot_id == CVL_ID_NONE) {
        return;
    }

    work = WorldMech_GetWork();
    slot = &work->slots[slot_id];
    query_ptr = &query;

    if (use_world_mtx == 0) {
        pos = node->pos;
        query.rot = node->rot;
    } else {
        WorldMech_Math_0179(&node->world_mtx, &pos, &query.rot, &scale_out);
    }

    if (use_rot == 0) {
        query.rot.x = 0;
        query.rot.z = 0;
    }

    query.pos.x = (s16)(pos.x * 10.0f);
    query.pos.y = (s16)(pos.y * 10.0f);
    query.pos.z = (s16)(pos.z * 10.0f);
    query.slot_index = (s16)slot_id;
    query.inactive = 1;

    if ((query.rot.x == 0) && (query.rot.z == 0)) {
        EnemyCore_Math_0005(&query, work->current_obj);
        if (EnemyCore_Math_0007(slot->bounds, work->check_a, work->check_b) != 0) {
            WorldMech_Math_0188(&query, slot);
        }
    } else {
        s32 entry_count = (s32)gWorkMem_0338;
        void *entries_raw = &gWorkMem_0340;
        WorldMechDynEntry *const *entries_ptr = entries_raw;
        const WorldMechDynEntry *entries = *entries_ptr;
        s32 i = 0;

        while (i < entry_count) {
            if (work->entry_index == entries[i].entry_id) {
                slot = &entries[i].dyn->slot;
                query_ptr = &entries[i].dyn->query;
                break;
            }
            i++;
        }

        if (i != entry_count) {
            EnemyCore_Math_0005(query_ptr, work->current_obj);
            if (EnemyCore_Math_0007(slot->bounds, work->check_a, work->check_b) != 0) {
                WorldMech_Math_0189(query_ptr, slot);
            }
        }
    }
}

void WorldMech_Leaf_0185(s32 param) {
    (void)param;
}

void WorldMech_Step_0186(void *group_ptr, s32 bsp_root) {
    WorldMechMeshGroup *group = group_ptr;
    WorldMechWork *work;
    void *list_raw = &gStaticData_1584;
    s16 **list_ptr = list_raw;
    void *buf_raw = gWorkMem_0335;
    s16 *tri_indices;
    s32 i;
    s32 hit_count;

    if (group == NULL) {
        return;
    }

    work = WorldMech_GetWork();
    if (EnemyCore_Math_0007(group->bounds, work->ray_start, work->ray_dir) == 0) {
        return;
    }

    EnemyCore_Leaf_0006(&kFloatConst_0273, group->bounds);
    gWorkMem_0343 = 0;
    *list_ptr = buf_raw;
    CoreObj_Leaf_0010(gWorkMem_0349, group->visited_size);
    gWorkMem_0345 = (u32)bsp_root;

    WorldMech_Math_0187(0, work->ray_start, 0, 0);

    hit_count = (s32)gWorkMem_0343;
    tri_indices = *list_ptr;
    for (i = 0; i < hit_count; i++) {
        WorldMechQuery *tri = &group->tris[tri_indices[i]];

        if (tri->inactive == 0) {
            WorldMechSlot *slot = &work->slots[tri->slot_index];

            if (EnemyCore_Math_0007(tri->bounds, work->ray_start, work->ray_dir) != 0) {
                EnemyCore_Math_0005(tri, NULL);
                WorldMech_Math_0188(tri, slot);
            }
        }
    }
}

void *WorldMech_Math_0187(s16 node_index, void *ray_pts_ptr, s32 unused0, s32 unused1) {
    void *bsp_raw = &gWorkMem_0345;
    const WorldMechBspNode *const *bsp_ptr = bsp_raw;
    const WorldMechBspNode *node = &(*bsp_ptr)[node_index];
    f32 *ray_pts = ray_pts_ptr;

    (void)unused0;
    (void)unused1;

    if (node->axis == CVL_INDEX_INVALID) {
        const s16 *tri_list = node->data.tri_list;
        u8 *visited = gWorkMem_0349;
        void *list_raw = &gStaticData_1584;
        s16 *const *list_ptr = list_raw;
        s16 *out_list = *list_ptr;
        s32 i;

        for (i = 0; i < node->value; i++) {
            s16 tri_id = tri_list[i];

            if (visited[tri_id] == 0) {
                visited[tri_id] = 1;
                out_list[gWorkMem_0343] = tri_id;
                gWorkMem_0343++;
            }
        }
    } else {
        s32 axis = node->axis;
        WorldMechWork *work = WorldMech_GetWork();
        void *aabb_raw = &kFloatConst_0273;
        WorldMechAabb *aabb = aabb_raw;
        f32 clip_pt[3];
        f32 split_val = (f32)node->value;
        f32 dir_val = work->ray_dir[axis];
        f32 abs_dir = (dir_val < 0.0f) ? -dir_val : dir_val;
        f32 *child_pts;
        s32 status;

        if (abs_dir < kFloatConst_0084) {
            status = 3;
        } else {
            f32 t;

            clip_pt[axis] = split_val;
            t = (split_val - work->ray_start[axis]) / dir_val;
            if ((t < 0.0f) || (t > 1.0f)) {
                status = 2;
            } else {
                s32 axis_a;
                s32 axis_b;

                if (axis == 0) {
                    axis_a = 1;
                    axis_b = 2;
                } else if (axis == 1) {
                    axis_a = 0;
                    axis_b = 2;
                } else {
                    axis_a = 0;
                    axis_b = 1;
                }

                clip_pt[axis_a] = (work->ray_dir[axis_a] * t) + work->ray_start[axis_a];
                clip_pt[axis_b] = (work->ray_dir[axis_b] * t) + work->ray_start[axis_b];

                if ((clip_pt[axis_a] < aabb->min[axis_a]) || (clip_pt[axis_a] > aabb->max[axis_a]) ||
                    (clip_pt[axis_b] < aabb->min[axis_b]) || (clip_pt[axis_b] > aabb->max[axis_b])) {
                    status = 1;
                } else {
                    status = 0;
                }
            }
        }

        child_pts = (status == 0) ? clip_pt : ray_pts;

        if ((status == 0) || (split_val <= ray_pts[axis])) {
            f32 saved_min = aabb->min[axis];

            aabb->min[axis] = split_val;
            WorldMech_Math_0187(node->data.children.left, child_pts, 0, 0);
            aabb->min[axis] = saved_min;
        }

        if ((status == 0) || (ray_pts[axis] <= split_val)) {
            f32 saved_max = aabb->max[axis];

            aabb->max[axis] = split_val;
            WorldMech_Math_0187(node->data.children.right, child_pts, 0, 0);
            aabb->max[axis] = saved_max;
        }
    }

    return NULL;
}

void WorldMech_Math_0188(void *query_ptr, void *slot_ptr) {
    WorldMechSlot *slot = slot_ptr;
    WorldMechWork *work = WorldMech_GetWork();
    void *masks_raw = gStaticData_1591;
    const u32 *masks = masks_raw;
    void *list_raw = gStaticData_1585;
    void **list_ptr = list_raw;
    s32 i;

    (void)query_ptr;

    WorldMech_CopySlotBounds(work, slot);

    for (i = 0; i < 3; i++) {
        WorldMechTriMesh *mesh = slot->meshes[i];

        if ((mesh != NULL) && ((masks[i] & work->layer_mask) != 0)) {
            work->surface_id = mesh->surface_id;
            gWorkMem_0344 = 0;
            *list_ptr = gWorkMem_0336;
            CoreObj_Leaf_0010(gWorkMem_0350, (u32)(s32)mesh->tri_count);
            gWorkMem_0346 = slot->tag;
            EnemyCore_Math_0001(0, work->check_a, 0, NULL);
            EnemyCore_Math_0002();
        }
    }
}

void WorldMech_Math_0189(void *query_ptr, void *slot_ptr) {
    WorldMechSlot *slot = slot_ptr;
    WorldMechWork *work = WorldMech_GetWork();
    void *masks_raw = gStaticData_1591;
    const u32 *masks = masks_raw;
    void *list_raw = gStaticData_1585;
    void **list_ptr = list_raw;
    s32 i;

    (void)query_ptr;

    WorldMech_CopySlotBounds(work, slot);

    for (i = 0; i < 3; i++) {
        WorldMechTriMesh *mesh = slot->meshes[i];

        if ((mesh != NULL) && ((masks[i] & work->layer_mask) != 0)) {
            work->surface_id = mesh->surface_id;
            if (mesh->tri_count != 0) {
                gWorkMem_0344 = (u32)(s32)mesh->tri_count;
                *list_ptr = gWorkMem_0351;
                EnemyCore_Math_0002();
            }
        }
    }
}
