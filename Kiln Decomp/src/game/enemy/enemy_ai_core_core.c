/* 3D ray/segment collision traversal against BSP trees, AABBs, triangles, and quads. */
#include "game_api.h"
#include "enemy/enemy_ai_core_core.h"

static EnemyTraceContext *EnemyCore_GetTraceCtx(void) {
    void *raw = gWorkMem_0348;
    EnemyTraceContext *const *slot = raw;
    return *slot;
}

static void EnemyCore_SetTraceCtx(EnemyTraceContext *ctx) {
    void *raw = gWorkMem_0348;
    EnemyTraceContext **slot = raw;
    *slot = ctx;
}

static void EnemyCore_OtherAxes(s32 axis, s32 *axis_a, s32 *axis_b) {
    if (axis == 0) {
        *axis_a = 1;
        *axis_b = 2;
    } else if (axis == 1) {
        *axis_a = 0;
        *axis_b = 2;
    } else {
        *axis_a = 0;
        *axis_b = 1;
    }
}

static s32 EnemyCore_IntersectRayPlane(const EnemyColPrim *prim, const f32 start[3], const f32 delta[3], f32 hit[3], f32 eps) {
    f32 nx = prim->normal[0];
    f32 ny = prim->normal[1];
    f32 nz = prim->normal[2];
    f32 denom = (delta[2] * nz) + ((nx * delta[0]) + (ny * delta[1]));
    f32 abs_denom = (denom < 0.0f) ? -denom : denom;
    f32 t;
    s32 i;

    if (abs_denom < eps) {
        return 1;
    }

    t = -(prim->plane_d + ((nx * start[0]) + (ny * start[1]) + (nz * start[2]))) / denom;
    if ((t < 0.0f) || (t > 1.0f)) {
        return 2;
    }

    for (i = 0; i < 3; i++) {
        hit[i] = start[i] + (t * delta[i]);
    }
    return 0;
}

static s32 EnemyCore_PointInTriangle(const f32 hit[3], const s16 v0[3], const s16 v1[3], const s16 v2[3], f32 eps_sq) {
    static const s32 kAxes[3][2] = { { 0, 2 }, { 2, 1 }, { 0, 1 } };
    f32 p[3];
    f32 edge1[3];
    f32 edge2[3];
    f32 dist_sq;
    s32 i;

    for (i = 0; i < 3; i++) {
        f32 base = (f32)v0[i];
        p[i] = hit[i] - base;
        edge1[i] = (f32)v1[i] - base;
        edge2[i] = (f32)v2[i] - base;
    }

    dist_sq = (p[2] * p[2]) + ((p[0] * p[0]) + (p[1] * p[1]));
    if (dist_sq < eps_sq) {
        return 1;
    }

    for (i = 0; i < 3; i++) {
        s32 a = kAxes[i][0];
        s32 b = kAxes[i][1];
        s32 det = (s32)(((f32)(s32)edge1[a] * edge2[b]) - (edge1[b] * (f32)(s32)edge2[a]));
        if (det != 0) {
            f32 inv_det = 1.0f / (f32)det;
            f32 u = ((edge2[b] * p[a]) - (p[b] * edge2[a])) * inv_det;
            f32 v = ((p[b] * edge1[a]) - (edge1[b] * p[a])) * inv_det;
            return (u >= 0.0f) && (v >= 0.0f) && ((u + v) <= 1.0f);
        }
    }

    return 0;
}

void EnemyCore_Math_0001(s16 node_index, void *point_ptr, s32 unused_ctx, void *unused_node) {
    f32 split_pt[3];
    EnemyTraceContext *ctx = EnemyCore_GetTraceCtx();
    EnemyBspNode *bsp_nodes = NULL;
    EnemyBspNode *node;
    f32 *point = point_ptr;
    s32 status;
    s32 axis;
    f32 saved_bound;

    (void)unused_ctx;
    (void)unused_node;

    memcpy(&bsp_nodes, &gWorkMem_0346, sizeof(gWorkMem_0346));
    node = &bsp_nodes[node_index];
    axis = node->axis;

    if (axis == -1) {
        void *visited_raw = &gWorkMem_0350;
        u8 *visited = visited_raw;
        void *hit_list_raw = gStaticData_1585;
        s16 *const *hit_list_slot = hit_list_raw;
        s16 *hit_list = *hit_list_slot;
        s16 *prim_ids = node->data.prim_indices;
        s32 hit_count = 0;
        s32 i;

        memcpy(&hit_count, &gWorkMem_0344, sizeof(gWorkMem_0344));

        for (i = 0; i < node->value; i++) {
            s16 prim_id = prim_ids[i];
            if (visited[prim_id] == 0) {
                EnemyColPrim *prim = &ctx->prims[prim_id];
                if (!(ctx->local_bounds_max[1] < (f32)prim->min_y) &&
                    !((f32)prim->max_y < ctx->local_bounds_min[1]) &&
                    !(ctx->local_bounds_max[0] < (f32)prim->min_x) &&
                    !((f32)prim->max_x < ctx->local_bounds_min[0]) &&
                    !(ctx->local_bounds_max[2] < (f32)prim->min_z) &&
                    !((f32)prim->max_z < ctx->local_bounds_min[2])) {
                    visited[prim_id] = 1;
                    hit_list[hit_count] = prim_id;
                    hit_count++;
                    memcpy(&gWorkMem_0344, &hit_count, sizeof(gWorkMem_0344));
                }
            }
        }
        return;
    }

    {
        f32 delta_comp = ctx->local_delta[axis];
        f32 abs_delta = (delta_comp < 0.0f) ? -delta_comp : delta_comp;

        if (abs_delta < 0.00100000005f) {
            status = 3;
        } else {
            f32 split_coord = (f32)node->value;
            f32 t;

            split_pt[axis] = split_coord;
            t = (split_coord - ctx->local_start[axis]) / ctx->local_delta[axis];
            kFloatConst_0275 = t;
            if ((t < 0.0f) || (t > 1.0f)) {
                status = 2;
            } else {
                s32 axis_a;
                s32 axis_b;

                split_pt[axis] = split_coord;
                EnemyCore_OtherAxes(axis, &axis_a, &axis_b);

                split_pt[axis_a] = (ctx->local_delta[axis_a] * t) + ctx->local_start[axis_a];
                split_pt[axis_b] = (ctx->local_delta[axis_b] * t) + ctx->local_start[axis_b];
                memcpy(&gWorkMem_0354, &axis_a, sizeof(gWorkMem_0354));
                memcpy(&gWorkMem_0355, &axis_b, sizeof(gWorkMem_0355));
                kFloatConst_0275 = t;

                if ((split_pt[axis_a] < ctx->clip_min[axis_a]) ||
                    (ctx->clip_max[axis_a] < split_pt[axis_a]) ||
                    (split_pt[axis_b] < ctx->clip_min[axis_b]) ||
                    (ctx->clip_max[axis_b] < split_pt[axis_b])) {
                    status = 1;
                } else {
                    status = 0;
                }
            }
        }
    }

    memcpy(&gWorkMem_0353, &status, sizeof(gWorkMem_0353));
    if (status == 0) {
        saved_bound = ctx->clip_min[axis];
        ctx->clip_min[axis] = (f32)node->value;
        EnemyCore_Math_0001(node->data.children[0], split_pt, 0, NULL);
        ctx->clip_min[axis] = saved_bound;

        saved_bound = ctx->clip_max[axis];
        ctx->clip_max[axis] = (f32)node->value;
        EnemyCore_Math_0001(node->data.children[1], split_pt, 0, NULL);
        ctx->clip_max[axis] = saved_bound;
        return;
    }

    if ((f32)node->value <= point[axis]) {
        saved_bound = ctx->clip_min[axis];
        ctx->clip_min[axis] = (f32)node->value;
        EnemyCore_Math_0001(node->data.children[0], point, 0, NULL);
        ctx->clip_min[axis] = saved_bound;
    }
    if (point[axis] <= (f32)node->value) {
        saved_bound = ctx->clip_max[axis];
        ctx->clip_max[axis] = (f32)node->value;
        EnemyCore_Math_0001(node->data.children[1], point, 0, NULL);
        ctx->clip_max[axis] = saved_bound;
    }
}

s32 EnemyCore_Math_0002(void) {
    EnemyTraceContext *ctx = EnemyCore_GetTraceCtx();
    void *hit_list_raw = gStaticData_1585;
    s16 *const *hit_list_slot = hit_list_raw;
    s16 *hit_list = *hit_list_slot;
    s32 hit_count = 0;
    s32 any_hit = 0;
    s32 i;

    memcpy(&hit_count, &gWorkMem_0344, sizeof(gWorkMem_0344));

    for (i = 0; i < hit_count; i++) {
        EnemyColPrim *prim = &ctx->prims[hit_list[i]];
        f32 local_hit[3];
        s32 res;

        if (prim->vert_count == 3) {
            res = EnemyCore_Leaf_0009(prim, ctx->local_start, ctx->local_delta, local_hit);
            ctx->tri_tests++;
        } else {
            res = EnemyCore_Leaf_0010(prim, ctx->local_start, ctx->local_delta, local_hit);
            ctx->quad_tests++;
        }
        ctx->total_prim_tests++;

        if (res == 0) {
            f32 world_hit[3];
            f32 hit_delta[3];
            f32 dist_sq;
            EnemyHitSlot *group;
            EnemyHitSlot *slot;
            s32 axis;

            EnemyCore_Leaf_0090(&ctx->rot_mtx[0][0], local_hit, world_hit);
            for (axis = 0; axis < 3; axis++) {
                world_hit[axis] += (f32)ctx->cur_object->pos[axis];
                hit_delta[axis] = world_hit[axis] - ctx->world_start[axis];
            }

            dist_sq = (hit_delta[2] * hit_delta[2]) +
                      ((hit_delta[0] * hit_delta[0]) + (hit_delta[1] * hit_delta[1]));

            if (WorldMech_Leaf_0164(prim->surface_type) == 0) {
                group = ctx->hits_primary;
            } else {
                group = ctx->hits_secondary;
            }

            if (prim->hit_slot == 0) {
                slot = &group[0];
            } else if (prim->hit_slot == 1) {
                slot = &group[2];
            } else {
                slot = &group[4];
            }

            if ((slot->valid == 0) || (dist_sq < slot->dist_sq)) {
                any_hit = 1;
                EnemyCore_Leaf_0080(slot->hit_pos, world_hit);
                EnemyCore_Leaf_0080(slot->hit_delta, hit_delta);
                slot->dist_sq = dist_sq;
                slot->prim = prim;
                slot->obj_ref = ctx->cur_obj_ref;
                slot->obj_yaw = ctx->cur_object->yaw;
                CoreObj_Leaf_0011(prim, slot->prim_plane, 0x10);
                slot->valid = 1;
            }
        }
    }

    return any_hit;
}

s32 EnemyCore_Leaf_0003(void *trace_ctx_ptr, s32 query_flags, void *user_data) {
    EnemyTraceContext *ctx = trace_ctx_ptr;
    s32 i;

    EnemyCore_SetTraceCtx(ctx);
    ctx->hit_group0_flag = 0;
    ctx->hit_group1_flag = 0;
    ctx->quad_tests = 0;
    ctx->tri_tests = 0;
    ctx->total_prim_tests = 0;
    ctx->query_flags = query_flags;

    for (i = 5; i >= 0; i--) {
        ctx->hits_primary[i].valid = 0;
    }
    for (i = 5; i >= 0; i--) {
        ctx->hits_secondary[i].valid = 0;
    }

    ctx->user_data = user_data;
    return 0;
}

s32 EnemyCore_Leaf_0004(void *start_ptr, void *delta_ptr) {
    EnemyTraceContext *ctx = EnemyCore_GetTraceCtx();
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        f32 s = start[i];
        f32 d = delta[i];
        f32 e = d + s;

        ctx->world_start[i] = s;
        ctx->saved_world_start[i] = s;
        ctx->world_delta[i] = d;
        ctx->world_end[i] = e;

        if (s < e) {
            ctx->world_bounds_min[i] = s;
            ctx->world_bounds_max[i] = e;
        } else {
            ctx->world_bounds_min[i] = e;
            ctx->world_bounds_max[i] = s;
        }
    }

    return 0;
}

void EnemyCore_Math_0005(void *obj_ptr, void *obj_ref) {
    EnemyTraceContext *ctx = EnemyCore_GetTraceCtx();
    EnemyMapObject *obj = obj_ptr;
    f32 rel_start[3];
    f32 rel_end[3];
    s32 i;

    ctx->cur_object = obj;
    ctx->cur_obj_ref = obj_ref;

    for (i = 0; i < 3; i++) {
        f32 diff = ctx->world_start[i] - (f32)obj->pos[i];
        rel_start[i] = diff;
        rel_end[i] = ctx->world_delta[i] + diff;
    }

    EnemyCore_Math_0094(&ctx->rot_mtx[0][0], obj->yaw);
    EnemyCore_Leaf_0100(&ctx->inv_rot_mtx[0][0], &ctx->rot_mtx[0][0]);
    EnemyCore_Leaf_0090(&ctx->inv_rot_mtx[0][0], rel_start, ctx->local_start);
    EnemyCore_Leaf_0090(&ctx->inv_rot_mtx[0][0], rel_end, ctx->local_end);

    for (i = 0; i < 3; i++) {
        f32 s = ctx->local_start[i];
        f32 e = ctx->local_end[i];

        ctx->saved_local_start[i] = s;
        ctx->local_delta[i] = e - s;
        if (s < e) {
            ctx->local_bounds_min[i] = s;
            ctx->local_bounds_max[i] = e;
        } else {
            ctx->local_bounds_min[i] = e;
            ctx->local_bounds_max[i] = s;
        }
    }
}

void EnemyCore_Leaf_0006(void *dst_ptr, void *src_ptr) {
    EnemyAabb *dst = dst_ptr;
    const EnemyAabb *src = src_ptr;
    s32 row;
    s32 col;

    for (row = 0; row < 2; row++) {
        for (col = 0; col < 3; col++) {
            dst->bounds[row][col] = src->bounds[row][col];
        }
    }
}

s32 EnemyCore_Math_0007(void *aabb_ptr, void *start_ptr, void *delta_ptr) {
    const EnemyAabb *box = aabb_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    s16 start_side[3];
    s16 end_side[3];
    f32 end_pt[3];
    f32 hit_pt[3];
    s32 i;

    for (i = 0; i < 3; i++) {
        if (start[i] < box->bounds[0][i]) {
            start_side[i] = 0;
        } else if (box->bounds[1][i] < start[i]) {
            start_side[i] = 1;
        } else {
            start_side[i] = 2;
        }
    }

    if ((start_side[0] == 2) && (start_side[1] == 2) && (start_side[2] == 2)) {
        return 1;
    }

    for (i = 0; i < 3; i++) {
        end_pt[i] = delta[i] + start[i];
        if (end_pt[i] < box->bounds[0][i]) {
            end_side[i] = 0;
        } else if (box->bounds[1][i] < end_pt[i]) {
            end_side[i] = 1;
        } else {
            end_side[i] = 2;
        }
    }

    if ((end_side[0] == 2) && (end_side[1] == 2) && (end_side[2] == 2)) {
        return 1;
    }

    for (i = 0; i < 3; i++) {
        if ((start_side[i] == end_side[i]) && (start_side[i] < 2)) {
            return 0;
        }
    }

    for (i = 0; i < 3; i++) {
        if (start_side[i] != 2) {
            if (EnemyCore_Leaf_0008(i, start_side[i], aabb_ptr, start_ptr, delta_ptr, hit_pt) == 0) {
                return 1;
            }
        }
    }

    return 0;
}

s32 EnemyCore_Leaf_0008(s32 axis, s16 side, void *aabb_ptr, void *start_ptr, void *delta_ptr, void *hit_pt_ptr) {
    const EnemyAabb *box = aabb_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    f32 *hit_pt = hit_pt_ptr;
    f32 d = delta[axis];
    f32 abs_d = (d < 0.0f) ? -d : d;
    f32 plane_coord;
    f32 t;
    s32 axis_a;
    s32 axis_b;

    if (abs_d < 0.00100000005f) {
        return 3;
    }

    plane_coord = box->bounds[side][axis];
    t = (plane_coord - start[axis]) / d;
    if ((t < 0.0f) || (t > 1.0f)) {
        return 2;
    }

    hit_pt[axis] = plane_coord;
    EnemyCore_OtherAxes(axis, &axis_a, &axis_b);

    hit_pt[axis_a] = (delta[axis_a] * t) + start[axis_a];
    hit_pt[axis_b] = (delta[axis_b] * t) + start[axis_b];
    if ((hit_pt[axis_a] < box->bounds[0][axis_a]) || (box->bounds[1][axis_a] < hit_pt[axis_a]) ||
        (hit_pt[axis_b] < box->bounds[0][axis_b]) || (box->bounds[1][axis_b] < hit_pt[axis_b])) {
        return 1;
    }

    return 0;
}

s32 EnemyCore_Leaf_0009(void *prim_ptr, void *start_ptr, void *delta_ptr, void *hit_ptr) {
    const EnemyColPrim *prim = prim_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    f32 *hit = hit_ptr;
    s32 status = EnemyCore_IntersectRayPlane(prim, start, delta, hit, 0.00100000005f);

    if (status != 0) {
        return status;
    }

    if (EnemyCore_PointInTriangle(hit, prim->verts[0], prim->verts[1], prim->verts[2], 1.00000011e-06f)) {
        return 0;
    }
    return 3;
}

s32 EnemyCore_Leaf_0010(void *prim_ptr, void *start_ptr, void *delta_ptr, void *hit_ptr) {
    const EnemyColPrim *prim = prim_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    f32 *hit = hit_ptr;
    s32 status = EnemyCore_IntersectRayPlane(prim, start, delta, hit, 0.00100000005f);

    if (status != 0) {
        return status;
    }

    if (EnemyCore_PointInTriangle(hit, prim->verts[0], prim->verts[1], prim->verts[3], 1.00000011e-06f)) {
        return 0;
    }
    if (EnemyCore_PointInTriangle(hit, prim->verts[2], prim->verts[3], prim->verts[1], 1.00000011e-06f)) {
        return 0;
    }
    return 3;
}

f32 EnemyCore_Leaf_0011(void *aabb_ptr, void *corners_ptr) {
    const EnemyAabb *box = aabb_ptr;
    f32 (*corners)[3] = corners_ptr;
    f32 min_x = box->bounds[0][0];
    f32 min_y = box->bounds[0][1];
    f32 min_z = box->bounds[0][2];
    f32 max_x = box->bounds[1][0];
    f32 max_y = box->bounds[1][1];
    f32 max_z = box->bounds[1][2];

    corners[0][0] = min_x;
    corners[0][1] = min_y;
    corners[0][2] = min_z;

    corners[1][0] = min_x;
    corners[1][1] = min_y;
    corners[1][2] = max_z;

    corners[2][0] = max_x;
    corners[2][1] = min_y;
    corners[2][2] = max_z;

    corners[3][0] = max_x;
    corners[3][1] = min_y;
    corners[3][2] = min_z;

    corners[4][0] = min_x;
    corners[4][1] = max_y;
    corners[4][2] = min_z;

    corners[5][0] = min_x;
    corners[5][1] = max_y;
    corners[5][2] = max_z;

    corners[6][0] = max_x;
    corners[6][1] = max_y;
    corners[6][2] = max_z;

    corners[7][0] = max_x;
    corners[7][1] = max_y;
    corners[7][2] = min_z;

    return max_z;
}
