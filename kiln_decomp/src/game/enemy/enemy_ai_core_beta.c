/* Raycast, KD-tree spatial lookup, and quad-face collision query routines. */

#include "game_api.h"
#include "enemy/enemy_ai_core_beta.h"

/* Tests whether a projected point lies inside a 3D triangle using 2D plane projections. */
static s32 EnemyCore_PointInTriangle(const f32 diff[3], const f32 edge1[3], const f32 edge2[3]) {
    f32 u;
    f32 v;
    s32 det;

    det = (s32)(((f32)(s32)edge1[0] * edge2[2]) - (edge1[2] * (f32)(s32)edge2[0]));
    if (det != 0) {
        f32 inv_det = 1.0f / (f32)det;
        u = ((edge2[2] * diff[0]) - (diff[2] * edge2[0])) * inv_det;
        v = ((diff[2] * edge1[0]) + (-edge1[2] * diff[0])) * inv_det;
    } else {
        det = (s32)((edge1[2] * (f32)(s32)edge2[1]) - (edge1[1] * (f32)(s32)edge2[2]));
        if (det != 0) {
            f32 inv_det = 1.0f / (f32)det;
            u = ((edge2[1] * diff[2]) - (diff[1] * edge2[2])) * inv_det;
            v = ((diff[1] * edge1[2]) + (-edge1[1] * diff[2])) * inv_det;
        } else {
            det = (s32)(((f32)(s32)edge1[0] * edge2[1]) - (edge1[1] * (f32)(s32)edge2[0]));
            if (det != 0) {
                f32 inv_det = 1.0f / (f32)det;
                u = ((edge2[1] * diff[0]) - (diff[1] * edge2[0])) * inv_det;
                v = ((diff[1] * edge1[0]) + (-edge1[1] * diff[0])) * inv_det;
            } else {
                u = -1.0f;
                v = 0.0f;
            }
        }
    }

    return (u >= 0.0f) && (v >= 0.0f) && ((u + v) <= 1.0f);
}

/* Recursively traverses a scene hierarchy node and its siblings for collision testing. */
static void EnemyCore_TraverseFigList(CvlColSceneNode *node, s32 use_world_mtx, s32 use_rot) {
    CvlColSceneNode *cur = node;

    while (cur != NULL) {
        EnemyCore_Math_0031(cur, use_world_mtx, use_rot);
        if (cur->first_child != NULL) {
            EnemyCore_TraverseFigList(cur->first_child, use_world_mtx, use_rot);
        }
        if ((cur->next_sibling == NULL) || ((cur->flags & 0x800U) != 0U)) {
            break;
        }
        cur = cur->next_sibling;
    }
}

/* Scales a hit slot's distance and vectors by 0.1f when active. */
static void EnemyCore_ScaleHitResult(CvlCollisionHit *hit, f32 scale) {
    s32 i;

    if (hit->has_hit != 0) {
        hit->dist = EnemyCore_Step_0075(hit->dist_sq) * scale;
        for (i = 0; i < 3; i++) {
            hit->pos[i] *= scale;
            hit->delta[i] *= scale;
        }
    }
}

s32 EnemyCore_Leaf_0027(void *face_ptr, void *point_ptr, void *out_point_ptr) {
    CvlCollisionFace *face = face_ptr;
    f32 *point = point_ptr;
    f32 *out_point = out_point_ptr;
    f32 diff[3];
    f32 edge1[3];
    f32 edge2[3];
    f32 normal_y;
    f32 abs_ny;
    f32 delta_y;
    s32 i;

    normal_y = face->normal[1];
    abs_ny = (normal_y < 0.0f) ? -normal_y : normal_y;
    if (abs_ny < 0.00100000005f) {
        return 1;
    }

    delta_y = -((face->normal[0] * point[0]) + (normal_y * point[1]) + (face->normal[2] * point[2]) + face->plane_dist) / normal_y;
    for (i = 0; i < 3; i++) {
        f32 v0 = (f32)face->verts[0][i];
        out_point[i] = point[i];
        diff[i] = point[i] - v0;
        edge1[i] = (f32)face->verts[1][i] - v0;
        edge2[i] = (f32)face->verts[3][i] - v0;
    }
    out_point[1] += delta_y;
    diff[1] += delta_y;

    if (((diff[2] * diff[2]) + ((diff[0] * diff[0]) + (diff[1] * diff[1]))) < 1.00000011e-06f) {
        return 0;
    }

    if (EnemyCore_PointInTriangle(diff, edge1, edge2)) {
        return 0;
    }

    for (i = 0; i < 3; i++) {
        f32 v2 = (f32)face->verts[2][i];
        diff[i] = out_point[i] - v2;
        edge1[i] = (f32)face->verts[3][i] - v2;
        edge2[i] = (f32)face->verts[1][i] - v2;
    }

    if (((diff[2] * diff[2]) + ((diff[0] * diff[0]) + (diff[1] * diff[1]))) < 1.00000011e-06f) {
        return 0;
    }

    return EnemyCore_PointInTriangle(diff, edge1, edge2) ? 0 : 3;
}

void *EnemyCore_Math_0028(void *start_ptr, void *delta_ptr, f32 min_y, f32 max_y) {
    f32 *start = start_ptr;
    f32 *delta = delta_ptr;
    CvlCollisionMaster *master = NULL;
    CvlColActorListNode *actor_link = NULL;
    CvlCollisionContext *col_ctx = NULL;
    f32 scaled_start[3];
    f32 scaled_delta[3];
    f32 scaled_a;
    f32 scaled_b;
    f32 hi_bound;
    f32 lo_bound;
    s32 i;
    s32 obj_idx;

    memcpy(&master, &gWorkMem_0337, sizeof(gWorkMem_0337));
    EnemyCore_Leaf_0040(gWorkMem_0347, master->init_param);

    if ((delta[0] == 0.0f) && (delta[2] == 0.0f)) {
        return NULL;
    }

    for (i = 0; i < 3; i++) {
        scaled_start[i] = start[i] * 10.0f;
        scaled_delta[i] = delta[i] * 10.0f;
    }

    scaled_a = min_y * 10.0f;
    scaled_b = max_y * 10.0f;
    hi_bound = scaled_a;
    lo_bound = scaled_b;
    if (scaled_a < scaled_b) {
        hi_bound = scaled_b;
        lo_bound = scaled_a;
    }
    EnemyCore_Leaf_0041(scaled_start, scaled_delta, hi_bound, lo_bound);

    EnemyCore_Step_0033(master->sector_0, master->bsp_0);
    EnemyCore_Step_0033(master->sector_1, master->bsp_1);
    EnemyCore_Step_0033(master->sector_2, master->bsp_2);
    for (i = 0; i < master->extra_count; i++) {
        EnemyCore_Step_0033(master->extra_sectors[i], master->extra_bsps[i]);
    }

    actor_link = gWorkMem_0318[0];
    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    obj_idx = 0;
    while (actor_link != NULL) {
        CvlColActor *actor = actor_link->actor;
        if (actor != NULL) {
            CvlColSceneNode *fig = actor->scene_node;
            if (fig != NULL) {
                s32 use_rot = 1;
                s32 kind = actor->kind_id & 0x7FF;

                col_ctx->cur_obj_index = obj_idx;
                col_ctx->cur_obj = actor;
                if ((kind >= 0x282) && (kind < 0x285)) {
                    use_rot = 0;
                }
                EnemyCore_Math_0031(fig, 0, use_rot);
                if (fig->first_child != NULL) {
                    if ((fig->child_flags & 0x8000U) != 0U) {
                        EnemyCore_Step_0029(fig->first_child, use_rot);
                    } else {
                        EnemyCore_Step_0030(fig->first_child, use_rot);
                    }
                }
            }
        }
        actor_link = actor_link->next;
        obj_idx++;
    }

    EnemyCore_ScaleHitResult(&col_ctx->hit_a, 0.100000001f);
    EnemyCore_ScaleHitResult(&col_ctx->hit_b, 0.100000001f);
    return col_ctx;
}

s32 EnemyCore_Step_0029(void *node, s32 use_rot) {
    EnemyCore_TraverseFigList(node, 1, use_rot);
    return 0;
}

s32 EnemyCore_Step_0030(void *node, s32 use_rot) {
    EnemyCore_TraverseFigList(node, 0, use_rot);
    return 0;
}

void EnemyCore_Math_0031(void *fig_ptr, s32 use_world_mtx, s32 use_rot) {
    CvlColSceneNode *fig = fig_ptr;
    CvlCollisionMaster *master = NULL;
    CvlCollisionContext *col_ctx = NULL;
    CvlColSceneModelRef *model_ref;
    u16 model_id;
    u16 mesh_idx;
    CvlCollisionMesh *mesh;
    CvlSectorMeshEntry local_xform;
    f32 world_pos[3];
    f32 scratch_vec[3];
    s32 i;

    model_ref = fig->model_ref;
    if ((model_ref == NULL) || ((fig->flags & 1U) == 0U)) {
        return;
    }

    model_id = model_ref->model_id;
    if (model_id == 0U) {
        return;
    }

    memcpy(&master, &gWorkMem_0337, sizeof(gWorkMem_0337));
    mesh_idx = master->id_table[model_id - 1].mesh_idx;
    if (mesh_idx == 0xFFFFU) {
        return;
    }

    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    mesh = &col_ctx->meshes[mesh_idx];

    if (use_world_mtx == 0) {
        world_pos[0] = fig->pos[0];
        world_pos[1] = fig->pos[1];
        world_pos[2] = fig->pos[2];
        local_xform.rot[0] = fig->rot[0];
        local_xform.rot[1] = fig->rot[1];
        local_xform.rot[2] = fig->rot[2];
    } else {
        WorldMech_Math_0179(fig->world_mtx, world_pos, local_xform.rot, scratch_vec);
    }

    if (use_rot == 0) {
        local_xform.rot[0] = 0;
        local_xform.rot[2] = 0;
    }

    for (i = 0; i < 3; i++) {
        local_xform.pos[i] = (s16)(s32)(world_pos[i] * 10.0f);
    }
    local_xform.mesh_idx = (s16)mesh_idx;
    local_xform.disabled = 1;

    if ((local_xform.rot[0] == 0) && (local_xform.rot[2] == 0)) {
        s32 cur_obj_handle = 0;

        memcpy(&cur_obj_handle, &col_ctx->cur_obj, sizeof(cur_obj_handle));
        EnemyCore_Math_0042(&local_xform, cur_obj_handle);
        if (EnemyCore_Leaf_0043(mesh->bbox_min, col_ctx->local_origin, col_ctx->local_delta, col_ctx->ray_param) != 0) {
            EnemyCore_Math_0035(&local_xform, mesh);
        }
    } else {
        void *dyn_raw = NULL;
        CvlDynObjectSlot *dyn_slots;
        s32 dyn_count = 0;
        CvlCollisionMesh *dyn_mesh = NULL;
        CvlSectorMeshEntry *dyn_xform = NULL;

        memcpy(&dyn_count, &gWorkMem_0338, sizeof(dyn_count));
        memcpy(&dyn_raw, &gWorkMem_0340, sizeof(gWorkMem_0340));
        dyn_slots = dyn_raw;

        for (i = 0; i < dyn_count; i++) {
            if (col_ctx->cur_obj_index == dyn_slots[i].obj_index) {
                dyn_mesh = &dyn_slots[i].entry->mesh;
                dyn_xform = &dyn_slots[i].entry->xform;
                break;
            }
        }

        if (i != dyn_count) {
            s32 cur_obj_handle = 0;

            memcpy(&cur_obj_handle, &col_ctx->cur_obj, sizeof(cur_obj_handle));
            EnemyCore_Math_0042(dyn_xform, cur_obj_handle);
            if (EnemyCore_Leaf_0043(dyn_mesh->bbox_min, col_ctx->local_origin, col_ctx->local_delta, col_ctx->ray_param) != 0) {
                EnemyCore_Math_0036(dyn_xform, dyn_mesh);
            }
        }
    }
}

void EnemyCore_Leaf_0032(s32 unused) {
    (void)unused;
}

void EnemyCore_Step_0033(void *sector_ptr, s32 bsp_tree_ptr) {
    CvlSectorCollision *sector = sector_ptr;
    CvlCollisionContext *col_ctx = NULL;
    void *kd_box_raw = &kFloatConst_0273;
    void *index_raw = gWorkMem_0335;
    s16 *index_buf = index_raw;
    s32 count = 0;
    s32 i;

    if (sector == NULL) {
        return;
    }

    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    if (EnemyCore_Math_0007(sector->bounds, col_ctx->sector_ray_start, col_ctx->query_delta) == 0) {
        return;
    }

    EnemyCore_Leaf_0006(kd_box_raw, sector->bounds);
    gWorkMem_0343 = 0;
    memcpy(&gStaticData_1584, &index_buf, sizeof(gStaticData_1584));
    CoreObj_Leaf_0010(gWorkMem_0349, sector->visited_bytes);
    gWorkMem_0345 = bsp_tree_ptr;
    EnemyCore_Math_0034(0, col_ctx->sector_ray_start);

    count = gWorkMem_0343;
    for (i = 0; i < count; i++) {
        CvlSectorMeshEntry *entry = &sector->entries[index_buf[i]];
        if (entry->disabled == 0) {
            CvlCollisionMesh *mesh = &col_ctx->meshes[entry->mesh_idx];
            if (EnemyCore_Leaf_0043(entry->bbox_min, col_ctx->sector_ray_start, col_ctx->query_delta, col_ctx->ray_param) != 0) {
                EnemyCore_Math_0042(entry, 0);
                EnemyCore_Math_0035(entry, mesh);
            }
        }
    }
}

void *EnemyCore_Math_0034(s16 node_idx, void *ray_origin) {
    CvlCollisionContext *col_ctx = NULL;
    void *kd_box_raw = &kFloatConst_0273;
    CvlKdWorkBox *kd_box = kd_box_raw;
    CvlKdNode *kd_nodes = NULL;
    CvlKdNode *node;

    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    if (EnemyCore_Leaf_0043(kd_box, col_ctx->query_origin, col_ctx->query_delta, col_ctx->ray_param) == 0) {
        return NULL;
    }

    memcpy(&kd_nodes, &gWorkMem_0345, sizeof(gWorkMem_0345));
    node = &kd_nodes[node_idx];

    if (node->axis == -1) {
        u8 *visited = gWorkMem_0349;
        s16 *out_indices = NULL;
        s16 *src_indices = node->data.indices;
        s32 i;

        memcpy(&out_indices, &gStaticData_1584, sizeof(gStaticData_1584));
        for (i = 0; i < node->value; i++) {
            s16 idx = src_indices[i];
            if (visited[idx] == 0U) {
                visited[idx] = 1U;
                out_indices[gWorkMem_0343] = idx;
                gWorkMem_0343++;
            }
        }
    } else {
        s32 axis = node->axis;
        f32 split = (f32)node->value;
        f32 saved_min = kd_box->min[axis];
        f32 saved_max;

        kd_box->min[axis] = split;
        EnemyCore_Math_0034(node->data.children.left, ray_origin);
        saved_max = kd_box->max[axis];
        kd_box->max[axis] = split;
        kd_box->min[axis] = saved_min;
        EnemyCore_Math_0034(node->data.children.right, ray_origin);
        kd_box->max[axis] = saved_max;
    }

    return NULL;
}

void EnemyCore_Math_0035(void *xform, void *mesh_ptr) {
    CvlCollisionMesh *mesh = mesh_ptr;
    CvlCollisionContext *col_ctx = NULL;
    CvlColLayer *layer;
    void *face_raw = gWorkMem_0336;
    s16 *face_buf = face_raw;
    s32 zero = 0;
    s32 i;

    (void)xform;
    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    for (i = 0; i < 3; i++) {
        col_ctx->kd_box_min[i] = mesh->bbox_min[i];
        col_ctx->kd_box_max[i] = mesh->bbox_max[i];
    }

    layer = mesh->layer;
    if (layer != NULL) {
        col_ctx->faces = layer->faces;
        memcpy(&gWorkMem_0344, &zero, sizeof(zero));
        memcpy(gStaticData_1585, &face_buf, sizeof(face_buf));
        CoreObj_Leaf_0010(gWorkMem_0350, (u32)layer->face_count);
        memcpy(&gWorkMem_0346, &mesh->kd_nodes, sizeof(gWorkMem_0346));
        EnemyCore_Math_0037(0, col_ctx->local_origin);
        EnemyCore_Math_0038();
    }
}

void EnemyCore_Math_0036(void *xform, void *mesh_ptr) {
    CvlCollisionMesh *mesh = mesh_ptr;
    CvlCollisionContext *col_ctx = NULL;
    CvlColLayer *layer;
    void *face_raw = gWorkMem_0351;
    s16 *face_buf = face_raw;
    s32 i;

    (void)xform;
    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    for (i = 0; i < 3; i++) {
        col_ctx->kd_box_min[i] = mesh->bbox_min[i];
        col_ctx->kd_box_max[i] = mesh->bbox_max[i];
    }

    layer = mesh->layer;
    if (layer != NULL) {
        s32 face_count = layer->face_count;
        col_ctx->faces = layer->faces;
        if (face_count != 0) {
            memcpy(&gWorkMem_0344, &face_count, sizeof(face_count));
            memcpy(gStaticData_1585, &face_buf, sizeof(face_buf));
            EnemyCore_Math_0038();
        }
    }
}

void EnemyCore_Math_0037(s16 node_idx, void *ray_origin) {
    CvlCollisionContext *col_ctx = NULL;
    CvlKdNode *kd_nodes = NULL;
    CvlKdNode *node;

    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));
    if (EnemyCore_Leaf_0043(col_ctx->kd_box_min, col_ctx->local_origin, col_ctx->local_delta, col_ctx->ray_param) == 0) {
        return;
    }

    memcpy(&kd_nodes, &gWorkMem_0346, sizeof(gWorkMem_0346));
    node = &kd_nodes[node_idx];

    if (node->axis == -1) {
        u8 *visited = gWorkMem_0350;
        s16 *out_indices = NULL;
        s16 *src_indices = node->data.indices;
        s32 out_count = 0;
        s32 i;

        memcpy(&out_indices, gStaticData_1585, sizeof(out_indices));
        memcpy(&out_count, &gWorkMem_0344, sizeof(out_count));
        for (i = 0; i < node->value; i++) {
            s16 face_idx = src_indices[i];
            if (visited[face_idx] == 0U) {
                CvlCollisionFace *face = &col_ctx->faces[face_idx];
                if (((f32)face->min_x <= col_ctx->search_max_x) &&
                    ((f32)face->max_x >= col_ctx->search_min_x) &&
                    ((f32)face->min_y <= col_ctx->search_max_y) &&
                    ((f32)face->max_y >= col_ctx->search_min_y) &&
                    ((f32)face->min_z <= col_ctx->search_max_z) &&
                    ((f32)face->max_z >= col_ctx->search_min_z)) {
                    visited[face_idx] = 1U;
                    out_indices[out_count] = face_idx;
                    out_count++;
                }
            }
        }
        memcpy(&gWorkMem_0344, &out_count, sizeof(out_count));
    } else {
        s32 axis = node->axis;
        f32 split = (f32)node->value;
        f32 saved = col_ctx->kd_box_min[axis];

        col_ctx->kd_box_min[axis] = split;
        EnemyCore_Math_0037(node->data.children.left, ray_origin);
        col_ctx->kd_box_min[axis] = saved;

        saved = col_ctx->kd_box_max[axis];
        col_ctx->kd_box_max[axis] = split;
        EnemyCore_Math_0037(node->data.children.right, ray_origin);
        col_ctx->kd_box_max[axis] = saved;
    }
}

s32 EnemyCore_Math_0038(void) {
    CvlCollisionContext *col_ctx = NULL;
    s16 *face_indices = NULL;
    s32 face_count = 0;
    s32 hit_any = 0;
    s32 i;

    memcpy(&face_count, &gWorkMem_0344, sizeof(face_count));
    memcpy(&face_indices, gStaticData_1585, sizeof(face_indices));
    memcpy(&col_ctx, gWorkMem_0348, sizeof(col_ctx));

    for (i = 0; i < face_count; i++) {
        CvlCollisionFace *face = &col_ctx->faces[face_indices[i]];
        f32 hit_pos[3];

        if (EnemyCore_Leaf_0039(face, hit_pos) == 0) {
            f32 dx = hit_pos[0] - col_ctx->local_origin[0];
            f32 dy = hit_pos[1] - col_ctx->local_origin[1];
            f32 dz = hit_pos[2] - col_ctx->local_origin[2];
            f32 dist_sq = (dz * dz) + ((dx * dx) + (dy * dy));
            CvlCollisionHit *slot;

            if (WorldMech_Leaf_0164(face->surface_type) == 0) {
                slot = &col_ctx->hit_a;
            } else {
                slot = &col_ctx->hit_b;
            }

            if ((slot->has_hit == 0) || (dist_sq < slot->dist_sq)) {
                f32 world_hit[3];
                f32 delta[3];
                s32 axis;

                hit_any = 1;
                EnemyCore_Leaf_0090(col_ctx->xform_state, hit_pos, world_hit);
                for (axis = 0; axis < 3; axis++) {
                    world_hit[axis] += (f32)col_ctx->origin_data[axis];
                    delta[axis] = world_hit[axis] - col_ctx->query_origin[axis];
                }
                EnemyCore_Leaf_0080(slot->pos, world_hit);
                EnemyCore_Leaf_0080(slot->delta, delta);
                slot->dist_sq = dist_sq;
                slot->face = face;
                slot->hit_tag = col_ctx->ray_tag;
                slot->hit_sub_id = col_ctx->origin_data[4];
                CoreObj_Leaf_0011(face, slot->plane_copy, 0x10U);
                slot->has_hit = 1;
            }
        }
    }

    return hit_any;
}
