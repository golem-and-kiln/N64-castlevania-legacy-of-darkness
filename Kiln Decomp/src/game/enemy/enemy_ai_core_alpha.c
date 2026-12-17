/* Enemy spatial collision query, BSP traversal, and surface hit-testing routines. */
#include "game_api.h"
#include "enemy/enemy_ai_core_alpha.h"

static void *read_ptr_from_global(const void *src) {
    void *ptr = NULL;
    memcpy(&ptr, src, sizeof(u32));
    return ptr;
}

static void write_ptr_to_global(void *dst, void *ptr) {
    memcpy(dst, &ptr, sizeof(u32));
}

static EnemyColQueryCtx *get_query_ctx(void) {
    return read_ptr_from_global(&gWorkMem_0348);
}

static s32 point_in_xz_bounds(f32 x, f32 z, f32 min_x, f32 max_x, f32 min_z, f32 max_z) {
    if ((min_x <= x) && (x <= max_x) && (min_z <= z) && (z <= max_z)) {
        return 1;
    }
    return 0;
}

static void scale_hit_slots(EnemyColHit *hits, f32 scale) {
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        if (hits[i].valid != 0) {
            hits[i].dist *= scale;
            for (j = 0; j < 3; j++) {
                hits[i].hit_pos[j] *= scale;
                hits[i].normal[j] *= scale;
            }
        }
    }
}

void * EnemyCore_Math_0012(void *pos_ptr, s32 layer_mask) {
    const f32 *pos = pos_ptr;
    EnemyColWorld *world = gWorkMem_0337;
    EnemyColActiveNode *active_node;
    EnemyColQueryCtx *ctx;
    f32 scaled_pos[3];
    f32 inv_scale;
    s32 i;
    s32 obj_idx;

    for (i = 0; i < 3; i++) {
        scaled_pos[i] = pos[i] * 10.0f;
    }

    EnemyCore_Leaf_0023(&gWorkMem_0347, world->mesh_groups, layer_mask);
    EnemyCore_Leaf_0024(scaled_pos);

    for (i = 0; i < 4; i++) {
        EnemyCore_Math_0017(world->trees[i], world->tree_params[i]);
    }

    for (i = 0; i < world->extra_count; i++) {
        EnemyCore_Math_0017(world->extra_trees[i], world->extra_params[i]);
    }

    ctx = get_query_ctx();
    active_node = gWorkMem_0318[0];
    obj_idx = 0;

    while (active_node != NULL) {
        EnemyColObjHeader *obj = active_node->obj;

        if (obj != NULL) {
            EnemyColModelNode *fig = obj->model_root;

            if (fig != NULL) {
                s32 use_rot = 1;
                s32 kind = obj->kind_id & 0x7FF;

                ctx->cur_object_index = obj_idx;
                ctx->cur_object = obj;

                if ((kind >= 0x282) && (kind < 0x285)) {
                    use_rot = 0;
                }

                EnemyCore_Math_0015(fig, 0, use_rot);

                if (fig->first_child != NULL) {
                    if ((fig->flags2 & 0x8000U) != 0) {
                        EnemyCore_Step_0013(fig->first_child, use_rot);
                    } else {
                        EnemyCore_Step_0014(fig->first_child, use_rot);
                    }
                }
            }
        }

        active_node = active_node->next;
        obj_idx++;
    }

    inv_scale = kFloatConst_0092;
    scale_hit_slots(ctx->hits_a, inv_scale);
    scale_hit_slots(ctx->hits_b, inv_scale);

    return ctx;
}

s32 EnemyCore_Step_0013(void *node_ptr, s32 use_rot) {
    EnemyColModelNode *node = node_ptr;

    while (node != NULL) {
        EnemyCore_Math_0015(node, 1, use_rot);

        if (node->first_child != NULL) {
            EnemyCore_Step_0013(node->first_child, use_rot);
        }

        if ((node->next_sibling == NULL) || ((node->flags & 0x800) != 0)) {
            break;
        }

        node = node->next_sibling;
    }

    return 0;
}

s32 EnemyCore_Step_0014(void *node_ptr, s32 use_rot) {
    EnemyColModelNode *node = node_ptr;

    while (node != NULL) {
        EnemyCore_Math_0015(node, 0, use_rot);

        if (node->first_child != NULL) {
            EnemyCore_Step_0014(node->first_child, use_rot);
        }

        if ((node->next_sibling == NULL) || ((node->flags & 0x800) != 0)) {
            break;
        }

        node = node->next_sibling;
    }

    return 0;
}

void EnemyCore_Math_0015(void *node_ptr, s32 use_matrix, s32 use_rot) {
    EnemyColModelNode *node = node_ptr;
    EnemyColModelData *data = node->data;
    EnemyColWorld *world = gWorkMem_0337;
    EnemyColQueryCtx *ctx;
    EnemyColMeshGroup *mesh;
    EnemyColAnchor anchor;
    EnemyColAnchor *active_anchor;
    Vec3f world_pos;
    Vec3f scale_out;
    u16 mesh_id;
    u16 group_id;
    s32 i;

    if (data == NULL) {
        return;
    }
    if ((node->flags & 1) == 0) {
        return;
    }

    mesh_id = data->mesh_id;
    if (mesh_id == 0) {
        return;
    }

    group_id = world->id_map[mesh_id - 1].group_id;
    if (group_id == 0xFFFFU) {
        return;
    }

    ctx = get_query_ctx();
    active_anchor = &anchor;
    mesh = &ctx->mesh_groups[group_id];

    if (use_matrix == 0) {
        world_pos = node->pos;
        anchor.rot = node->rot;
    } else {
        WorldMech_Math_0179(node->matrix, &world_pos, &anchor.rot, &scale_out);
    }

    if (use_rot == 0) {
        anchor.rot.x = 0;
        anchor.rot.z = 0;
    }

    anchor.pos[0] = (s16)(s32)(world_pos.x * 10.0f);
    anchor.pos[1] = (s16)(s32)(world_pos.y * 10.0f);
    anchor.pos[2] = (s16)(s32)(world_pos.z * 10.0f);
    anchor.group_id = (s16)group_id;
    anchor.flag = 1;

    if ((anchor.rot.x == 0) && (anchor.rot.z == 0)) {
        s32 obj_handle = 0;

        memcpy(&obj_handle, &ctx->cur_object, sizeof(obj_handle));
        EnemyCore_Math_0025(&anchor, mesh, obj_handle);

        if (point_in_xz_bounds(ctx->local_pos[0], ctx->local_pos[2],
                               mesh->bounds_min.x, mesh->bounds_max.x,
                               mesh->bounds_min.z, mesh->bounds_max.z) != 0) {
            EnemyCore_Step_0019(&anchor, mesh);
        }
    } else {
        void *entries_raw = &gWorkMem_0340;
        EnemyColEntryPair *entries = read_ptr_from_global(entries_raw);
        s32 entry_count = gWorkMem_0338;

        for (i = 0; i < entry_count; i++) {
            if (ctx->cur_object_index == entries[i].obj_index) {
                active_anchor = &entries[i].block->anchor;
                mesh = &entries[i].block->mesh_group;
                break;
            }
        }

        if (i != entry_count) {
            s32 obj_handle = 0;

            memcpy(&obj_handle, &ctx->cur_object, sizeof(obj_handle));
            EnemyCore_Math_0025(active_anchor, mesh, obj_handle);

            if (point_in_xz_bounds(ctx->local_pos[0], ctx->local_pos[2],
                                   mesh->bounds_min.x, mesh->bounds_max.x,
                                   mesh->bounds_min.z, mesh->bounds_max.z) != 0) {
                EnemyCore_Step_0020(active_anchor, mesh);
            }
        }
    }
}

void EnemyCore_Leaf_0016(s32 unused) {
    (void)unused;
}

void EnemyCore_Math_0017(void *tree_ptr, s32 bsp_handle) {
    EnemyColQuadTree *tree = tree_ptr;
    EnemyColQueryCtx *ctx;
    s16 *candidates;
    s32 i;

    if (tree == NULL) {
        return;
    }

    ctx = get_query_ctx();

    if (point_in_xz_bounds(ctx->query_pos[0], ctx->query_pos[2],
                           tree->bounds_min.x, tree->bounds_max.x,
                           tree->bounds_min.z, tree->bounds_max.z) == 0) {
        return;
    }

    {
        void *bounds_raw = &kFloatConst_0273;

        EnemyCore_Leaf_0006(bounds_raw, &tree->bounds_min);
    }

    gWorkMem_0343 = 0;
    write_ptr_to_global(&gStaticData_1584, &gWorkMem_0335);
    CoreObj_Leaf_0010(&gWorkMem_0349, (u32)tree->visited_bytes);
    gWorkMem_0345 = bsp_handle;
    EnemyCore_Math_0018(0, 0);

    candidates = read_ptr_from_global(&gStaticData_1584);

    for (i = 0; i < (s32)gWorkMem_0343; i++) {
        EnemyColAnchor *anchor = &tree->anchors[candidates[i]];
        EnemyColMeshGroup *mesh;

        if (anchor->flag != 0) {
            continue;
        }

        mesh = &ctx->mesh_groups[anchor->group_id];
        if ((mesh->layer0_group == NULL) && (mesh->layer1_group == NULL)) {
            continue;
        }

        if (point_in_xz_bounds(ctx->query_pos[0], ctx->query_pos[2],
                               anchor->bounds_min_x, anchor->bounds_max_x,
                               anchor->bounds_min_z, anchor->bounds_max_z) != 0) {
            EnemyCore_Math_0025(anchor, mesh, 0);
            EnemyCore_Step_0019(anchor, mesh);
        }
    }
}

void * EnemyCore_Math_0018(s16 node_idx, s32 unused_axis_off) {
    EnemyColBspNode *bsp_nodes = NULL;
    EnemyColBspNode *node;
    EnemyColQueryCtx *ctx = get_query_ctx();
    s16 axis;

    (void)unused_axis_off;
    memcpy(&bsp_nodes, &gWorkMem_0345, sizeof(gWorkMem_0345));
    node = &bsp_nodes[node_idx];
    axis = node->axis;

    if (axis == -1) {
        s16 *indices = node->payload.indices;
        s16 *candidates = read_ptr_from_global(&gStaticData_1584);
        void *visited_raw = &gWorkMem_0349;
        u8 *visited = visited_raw;
        s32 count = node->count_or_split;
        s32 i;

        for (i = 0; i < count; i++) {
            s16 idx = indices[i];

            if (visited[idx] == 0) {
                visited[idx] = 1;
                candidates[gWorkMem_0343] = idx;
                gWorkMem_0343++;
            }
        }
    } else {
        void *min_raw = &kFloatConst_0273;
        void *max_raw = &kFloatConst_0274;
        f32 *bounds_min = min_raw;
        f32 *bounds_max = max_raw;
        f32 split = (f32)node->count_or_split;

        if ((axis == 1) || (split <= ctx->query_pos[axis])) {
            f32 saved = bounds_min[axis];

            bounds_min[axis] = split;
            EnemyCore_Math_0018(node->payload.children.left, axis * 4);
            bounds_min[axis] = saved;
            axis = node->axis;
            split = (f32)node->count_or_split;
        }

        if ((axis == 1) || (ctx->query_pos[axis] <= split)) {
            f32 saved = bounds_max[axis];

            bounds_max[axis] = split;
            EnemyCore_Math_0018(node->payload.children.right, axis * 4);
            bounds_max[axis] = saved;
        }
    }

    return NULL;
}

void EnemyCore_Step_0019(void *anchor_ptr, void *mesh_ptr) {
    EnemyColMeshGroup *mesh = mesh_ptr;
    EnemyColQueryCtx *ctx = get_query_ctx();
    void *masks_raw = &gStaticData_1592;
    const s32 *layer_masks = masks_raw;
    s32 i;

    (void)anchor_ptr;

    for (i = 0; i < 2; i++) {
        EnemyColTriGroup *tri_group = (i == 0) ? mesh->layer0_group : mesh->layer1_group;
        void *bsp = (i == 0) ? mesh->layer0_bsp : mesh->layer1_bsp;

        if ((tri_group != NULL) && ((layer_masks[i * 2] & ctx->layer_mask) != 0)) {
            s32 bsp_handle = 0;

            ctx->cur_tris = tri_group->tris;
            gWorkMem_0344 = 0.0f;
            write_ptr_to_global(&gStaticData_1585, &gWorkMem_0336);
            CoreObj_Leaf_0010(&gWorkMem_0350, (u32)(s32)tri_group->visited_bytes);
            EnemyCore_Leaf_0006(ctx->box_min, &mesh->bounds_min);

            memcpy(&bsp_handle, &bsp, sizeof(bsp_handle));
            memcpy(&gWorkMem_0346, &bsp_handle, sizeof(gWorkMem_0346));

            EnemyCore_Math_0021(0);
            EnemyCore_Math_0022();
        }
    }
}

void EnemyCore_Step_0020(void *anchor_ptr, void *mesh_ptr) {
    EnemyColMeshGroup *mesh = mesh_ptr;
    EnemyColQueryCtx *ctx = get_query_ctx();
    void *masks_raw = &gStaticData_1592;
    const s32 *layer_masks = masks_raw;
    s32 i;

    (void)anchor_ptr;

    for (i = 0; i < 2; i++) {
        EnemyColTriGroup *tri_group = (i == 0) ? mesh->layer0_group : mesh->layer1_group;

        if ((tri_group != NULL) && ((layer_masks[i * 2] & ctx->layer_mask) != 0)) {
            s32 tri_count = tri_group->visited_bytes;

            ctx->cur_tris = tri_group->tris;

            if (tri_count != 0) {
                memcpy(&gWorkMem_0344, &tri_count, sizeof(gWorkMem_0344));
                write_ptr_to_global(&gStaticData_1585, &gWorkMem_0351);
                EnemyCore_Math_0022();
            }
        }
    }
}

void EnemyCore_Math_0021(s16 node_idx) {
    EnemyColBspNode *bsp_nodes = read_ptr_from_global(&gWorkMem_0346);
    EnemyColBspNode *node = &bsp_nodes[node_idx];
    EnemyColQueryCtx *ctx = get_query_ctx();
    s16 axis = node->axis;

    if (axis == -1) {
        s16 *indices = node->payload.indices;
        s16 *out_list = read_ptr_from_global(&gStaticData_1585);
        void *visited_raw = &gWorkMem_0350;
        u8 *visited = visited_raw;
        s32 count = node->count_or_split;
        s32 out_count = 0;
        s32 i;

        memcpy(&out_count, &gWorkMem_0344, sizeof(out_count));

        for (i = 0; i < count; i++) {
            s16 tri_idx = indices[i];
            EnemyColTri *tri = &ctx->cur_tris[tri_idx];

            if ((ctx->local_pos[0] < (f32)tri->min_x) || ((f32)tri->max_x < ctx->local_pos[0])) {
                continue;
            }
            if ((ctx->local_pos[2] < (f32)tri->min_z) || ((f32)tri->max_z < ctx->local_pos[2])) {
                continue;
            }

            if (visited[tri_idx] == 0) {
                visited[tri_idx] = 1;
                out_list[out_count] = tri_idx;
                out_count++;
                memcpy(&gWorkMem_0344, &out_count, sizeof(gWorkMem_0344));
            }
        }
    } else {
        f32 split = (f32)node->count_or_split;

        if ((axis == 1) || (split <= ctx->local_pos[axis])) {
            f32 saved = ctx->box_min[axis];

            ctx->box_min[axis] = split;
            EnemyCore_Math_0021(node->payload.children.left);
            ctx->box_min[axis] = saved;
            axis = node->axis;
            split = (f32)node->count_or_split;
        }

        if ((axis == 1) || (ctx->local_pos[axis] <= split)) {
            f32 saved = ctx->box_max[axis];

            ctx->box_max[axis] = split;
            EnemyCore_Math_0021(node->payload.children.right);
            ctx->box_max[axis] = saved;
        }
    }
}

s32 EnemyCore_Math_0022(void) {
    EnemyColQueryCtx *ctx = get_query_ctx();
    s16 *tri_indices = read_ptr_from_global(&gStaticData_1585);
    s32 count = 0;
    s32 hit_found = 0;
    s32 i;

    memcpy(&count, &gWorkMem_0344, sizeof(count));

    for (i = 0; i < count; i++) {
        EnemyColTri *tri = &ctx->cur_tris[tri_indices[i]];
        f32 local_hit[3];
        f32 world_delta[3];
        s32 miss;

        if (tri->vertex_count == 3) {
            miss = EnemyCore_Leaf_0026(tri, ctx->local_pos, local_hit);
            ctx->tri_tests_type3++;
        } else {
            miss = EnemyCore_Leaf_0027(tri, ctx->local_pos, local_hit);
            ctx->tri_tests_other++;
        }

        ctx->tri_tests_total++;

        if (miss == 0) {
            f32 hit_y;
            f32 dy;
            f32 abs_dy;
            EnemyColHit *base_hits;
            EnemyColHit *slot;

            EnemyCore_Leaf_0090(ctx->rot_mtx, local_hit, world_delta);
            hit_y = (f32)ctx->anchor->pos[1] + world_delta[1];

            if (WorldMech_Leaf_0164(tri->surface_flag) == 0) {
                base_hits = ctx->hits_a;
            } else {
                base_hits = ctx->hits_b;
            }

            dy = hit_y - ctx->query_pos[1];
            if (dy > 0.0f) {
                abs_dy = dy;
                slot = (tri->side_flag == 0) ? &base_hits[0] : &base_hits[2];
            } else {
                abs_dy = -dy;
                slot = (tri->side_flag == 0) ? &base_hits[1] : &base_hits[3];
            }

            if ((slot->valid == 0) || (abs_dy < slot->dist)) {
                s32 j;

                hit_found = 1;
                for (j = 0; j < 3; j++) {
                    slot->hit_pos[j] = (f32)ctx->anchor->pos[j] + world_delta[j];
                }
                slot->normal[0] = 0.0f;
                slot->normal[1] = dy;
                slot->normal[2] = 0.0f;
                slot->dist = abs_dy;
                slot->tri = tri;
                slot->query_flag = ctx->query_flag;
                slot->rot_y = ctx->anchor->rot.y;
                CoreObj_Leaf_0011(tri, slot->tri_plane, 0x10U);
                slot->valid = 1;
            }
        }

        memcpy(&count, &gWorkMem_0344, sizeof(count));
    }

    return hit_found;
}

s32 EnemyCore_Leaf_0023(void *ctx_ptr, s32 mesh_handle, s32 layer_mask) {
    EnemyColQueryCtx *ctx = ctx_ptr;
    void *mesh_ptr = NULL;
    s32 i;

    write_ptr_to_global(&gWorkMem_0348, ctx);

    ctx->primary_hit_count = 0;
    ctx->alt_hit_count = 0;
    ctx->tri_tests_other = 0;
    ctx->tri_tests_type3 = 0;
    ctx->tri_tests_total = 0;

    memcpy(&mesh_ptr, &mesh_handle, sizeof(mesh_handle));
    ctx->mesh_groups = mesh_ptr;

    for (i = 0; i < 4; i++) {
        ctx->hits_a[i].valid = 0;
        ctx->hits_b[i].valid = 0;
    }

    ctx->layer_mask = layer_mask;
    return 0;
}

void EnemyCore_Leaf_0024(void *pos_ptr) {
    const f32 *pos = pos_ptr;
    EnemyColQueryCtx *ctx = get_query_ctx();
    s32 i;

    for (i = 0; i < 3; i++) {
        ctx->query_pos[i] = pos[i];
    }
}

void EnemyCore_Math_0025(void *anchor_ptr, void *mesh_ptr, s32 obj_handle) {
    EnemyColAnchor *anchor = anchor_ptr;
    EnemyColQueryCtx *ctx = get_query_ctx();
    f32 delta[3];
    s32 i;

    (void)mesh_ptr;
    ctx->anchor = anchor;
    ctx->query_flag = obj_handle;

    for (i = 0; i < 3; i++) {
        delta[i] = ctx->query_pos[i] - (f32)anchor->pos[i];
    }

    EnemyCore_Math_0094(ctx->rot_mtx, anchor->rot.y);
    EnemyCore_Leaf_0100(ctx->inv_rot_mtx, ctx->rot_mtx);
    EnemyCore_Leaf_0090(ctx->inv_rot_mtx, delta, ctx->local_pos);
}

static s32 test_barycentric_2d(f32 e1_a, f32 e1_b, f32 e2_a, f32 e2_b,
                               f32 p_a, f32 p_b, f32 *out_u, f32 *out_v) {
    s32 det = (s32)(((f32)(s32)e1_a * e2_b) - (e1_b * (f32)(s32)e2_a));
    f32 inv_det;

    if (det == 0) {
        return 0;
    }

    inv_det = 1.0f / (f32)det;
    *out_u = ((e2_b * p_a) - (p_b * e2_a)) * inv_det;
    *out_v = ((p_b * e1_a) + (-e1_b * p_a)) * inv_det;
    return 1;
}

s32 EnemyCore_Leaf_0026(void *tri_ptr, void *point_ptr, void *out_hit_ptr) {
    EnemyColTri *tri = tri_ptr;
    const f32 *point = point_ptr;
    f32 *out_hit = out_hit_ptr;
    f32 ny = tri->plane[1];
    f32 abs_ny = (ny < 0.0f) ? -ny : ny;
    f32 dy;
    f32 p_rel[3];
    f32 e1[3];
    f32 e2[3];
    f32 u;
    f32 v;
    s32 i;

    if (abs_ny < kFloatConst_0093) {
        return 1;
    }

    dy = -((tri->plane[0] * point[0]) + (ny * point[1]) + (tri->plane[2] * point[2]) + tri->plane[3]) / ny;

    for (i = 0; i < 3; i++) {
        f32 v0_f = (f32)tri->v0[i];

        out_hit[i] = point[i];
        p_rel[i] = point[i] - v0_f;
        e1[i] = (f32)tri->v1[i] - v0_f;
        e2[i] = (f32)tri->v2[i] - v0_f;
    }

    out_hit[1] += dy;
    p_rel[1] += dy;

    if (((p_rel[0] * p_rel[0]) + (p_rel[1] * p_rel[1]) + (p_rel[2] * p_rel[2])) < kFloatConst_0094) {
        return 0;
    }

    if ((test_barycentric_2d(e1[0], e1[2], e2[0], e2[2], p_rel[0], p_rel[2], &u, &v) == 0) &&
        (test_barycentric_2d(e1[2], e1[1], e2[2], e2[1], p_rel[2], p_rel[1], &u, &v) == 0) &&
        (test_barycentric_2d(e1[0], e1[1], e2[0], e2[1], p_rel[0], p_rel[1], &u, &v) == 0)) {
        return 3;
    }

    if ((u < 0.0f) || (v < 0.0f) || ((u + v) > 1.0f)) {
        return 3;
    }

    return 0;
}
