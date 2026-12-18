/* Enemy collision sweep context setup, wall-quad intersection, and AABB ray tests. */

#include "game_api.h"
#include "enemy/enemy_ai_core_gamma.h"

static EnemyColCtx *EnemyCore_GetColCtx(void) {
    EnemyColCtx *ctx = NULL;

    memcpy(&ctx, gWorkMem_0348, sizeof(ctx));
    return ctx;
}

static void EnemyCore_SetColCtx(EnemyColCtx *ctx) {
    memcpy(gWorkMem_0348, &ctx, sizeof(ctx));
}

static s32 EnemyCore_TestWallTriangle(const EnemyColWall *wall, s32 tri_idx, const EnemyColCtx *ctx, Vec3f *hit_pos) {
    f32 origin[3];
    f32 edge[3];
    f32 det;
    f32 abs_det;
    f32 inv_det;
    f32 dx;
    f32 dz;
    f32 t_ray;
    f32 t_edge;
    f32 ray_bot_y;
    f32 ray_top_y;
    f32 ray_min_y;
    f32 edge_y_lo;
    f32 edge_y_hi;
    u8 v0 = wall->tri_indices[tri_idx][0];
    u8 v1 = wall->tri_indices[tri_idx][1];
    u8 v2 = wall->tri_indices[tri_idx][2];
    u8 v3 = wall->tri_indices[tri_idx][3];
    s32 i;

    for (i = 0; i < 3; i++) {
        origin[i] = (f32)wall->verts[v0][i];
        edge[i] = (f32)wall->verts[v1][i] - origin[i];
    }

    det = (edge[0] * ctx->local_delta[2]) - (ctx->local_delta[0] * edge[2]);
    abs_det = (det < 0.0f) ? -det : det;
    if (abs_det < ENEMY_COL_EPSILON) {
        return 2;
    }

    dx = origin[0] - ctx->local_bot_start[0];
    dz = origin[2] - ctx->local_bot_start[2];
    inv_det = 1.0f / det;

    t_ray = inv_det * ((dz * edge[0]) - (dx * edge[2]));
    if ((t_ray < 0.0f) || (t_ray > 1.0f)) {
        return 1;
    }

    t_edge = ((dz * ctx->local_delta[0]) - (ctx->local_delta[2] * dx)) * inv_det;
    if ((t_edge < 0.0f) || (t_edge > 1.0f)) {
        return 1;
    }

    hit_pos->x = (edge[0] * t_edge) + origin[0];
    hit_pos->z = (edge[2] * t_edge) + origin[2];

    ray_bot_y = (ctx->local_delta[1] * t_ray) + ctx->local_bot_start[1];
    ray_top_y = (ray_bot_y + ctx->height_span) + ENEMY_COL_EPSILON;
    ray_min_y = ray_bot_y - ENEMY_COL_EPSILON;

    edge_y_lo = (edge[1] * t_edge) + origin[1];

    if (v2 != 9) {
        f32 x_start = (f32)wall->verts[v2][0];
        f32 dx_span = (f32)wall->verts[v3][0] - x_start;

        if (dx_span != 0.0f) {
            f32 y_start = (f32)wall->verts[v2][1];
            edge_y_hi = y_start + ((((f32)wall->verts[v3][1] - y_start) / dx_span) * (hit_pos->x - x_start));
        } else {
            f32 z_start = (f32)wall->verts[v2][2];
            f32 y_start = (f32)wall->verts[v2][1];
            edge_y_hi = y_start + ((((f32)wall->verts[v3][1] - y_start) / ((f32)wall->verts[v3][2] - z_start)) * (hit_pos->z - z_start));
        }
    } else if (edge[0] == 0.0f) {
        f32 hit_z = hit_pos->z;
        f32 z_pivot = (f32)wall->verts[v3][2];
        u8 chosen = (hit_z < z_pivot) ? v0 : v1;
        f32 y_pivot = (f32)wall->verts[v3][1];

        edge_y_hi = y_pivot + ((((f32)wall->verts[chosen][1] - y_pivot) / ((f32)wall->verts[chosen][2] - z_pivot)) * (hit_z - z_pivot));
    } else {
        f32 hit_x = hit_pos->x;
        f32 x_pivot = (f32)wall->verts[v3][0];
        u8 chosen = (hit_x < x_pivot) ? v0 : v1;
        f32 y_pivot = (f32)wall->verts[v3][1];

        edge_y_hi = y_pivot + ((((f32)wall->verts[chosen][1] - y_pivot) / ((f32)wall->verts[chosen][0] - x_pivot)) * (hit_x - x_pivot));
    }

    if (edge_y_hi < edge_y_lo) {
        f32 swap_y = edge_y_hi;
        edge_y_hi = edge_y_lo;
        edge_y_lo = swap_y;
    }

    if ((edge_y_hi < ray_min_y) || (ray_top_y < edge_y_lo)) {
        return 3;
    }

    hit_pos->y = ray_min_y - ctx->bot_offset;
    return 0;
}

s32 EnemyCore_Leaf_0039(void *wall_ptr, void *hit_pos_ptr) {
    const EnemyColWall *wall = wall_ptr;
    Vec3f *hit_pos = hit_pos_ptr;
    const EnemyColCtx *ctx = EnemyCore_GetColCtx();

    if (EnemyCore_TestWallTriangle(wall, 0, ctx, hit_pos) == 0) {
        return 0;
    }

    if (wall->vertex_count == 3) {
        return 1;
    }

    return EnemyCore_TestWallTriangle(wall, 1, ctx, hit_pos);
}

s32 EnemyCore_Leaf_0040(void *ctx_ptr, s32 sweep_flags) {
    EnemyColCtx *ctx = ctx_ptr;
    s32 init_state;

    EnemyCore_SetColCtx(ctx);
    ctx->floor_hit_count = 0;
    ctx->wall_hit_count = 0;
    ctx->state_c = 0;
    init_state = ctx->state_c;
    ctx->state_b = init_state;
    ctx->state_a = init_state;
    ctx->sweep_flags = sweep_flags;
    ctx->floor_entry_count = 0;
    ctx->wall_entry_count = 0;
    return 0;
}

s32 EnemyCore_Leaf_0041(void *start_ptr, void *delta_ptr, f32 top_offset, f32 bot_offset) {
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    EnemyColCtx *ctx = EnemyCore_GetColCtx();
    s32 i;

    for (i = 0; i < 3; i++) {
        f32 pos_val = start[i];

        ctx->bot_start[i] = pos_val;
        ctx->top_start[i] = pos_val;
        ctx->base_pos[i] = pos_val;
        ctx->move_delta[i] = delta[i];
    }

    ctx->top_start[1] += top_offset;
    ctx->bot_start[1] += bot_offset;
    ctx->height_span = top_offset - bot_offset;
    ctx->top_offset = top_offset;
    ctx->bot_offset = bot_offset;

    for (i = 0; i < 3; i++) {
        f32 delta_val = delta[i];

        ctx->top_end[i] = delta_val + ctx->top_start[i];
        ctx->bot_end[i] = delta_val + ctx->bot_start[i];
        ctx->end_pos[i] = delta_val + ctx->base_pos[i];
        ctx->prev_pos[i] = ctx->bot_start[i];
    }

    return 0;
}

s32 EnemyCore_Math_0042(void *input_ptr, s32 active_slot) {
    EnemyColTransformInput *input = input_ptr;
    EnemyColCtx *ctx = EnemyCore_GetColCtx();
    f32 local_offset[3];
    s32 i;

    ctx->target_obj = input;
    ctx->active_slot = active_slot;

    for (i = 0; i < 3; i++) {
        local_offset[i] = ctx->base_pos[i] - (f32)input->origin[i];
    }

    EnemyCore_Math_0094(ctx->mat_fwd, input->yaw);
    EnemyCore_Leaf_0100(ctx->mat_inv, ctx->mat_fwd);
    EnemyCore_Leaf_0090(ctx->mat_inv, local_offset, ctx->local_start);
    EnemyCore_Leaf_0090(ctx->mat_inv, ctx->move_delta, ctx->local_delta);

    for (i = 0; i < 3; i++) {
        f32 start_val = ctx->local_start[i];
        f32 end_val = ctx->local_delta[i] + start_val;

        ctx->local_bot_start[i] = start_val;
        ctx->local_top_start[i] = start_val;
        ctx->local_bot_end[i] = end_val;
        ctx->local_top_end[i] = end_val;
        ctx->local_end[i] = end_val;
    }

    ctx->local_top_start[1] += ctx->top_offset;
    ctx->local_top_end[1] += ctx->top_offset;
    ctx->local_bot_start[1] += ctx->bot_offset;
    ctx->local_bot_end[1] += ctx->bot_offset;

    for (i = 0; i <= 2; i += 2) {
        f32 start_val = ctx->local_bot_start[i];
        f32 end_val = ctx->local_bot_end[i];

        if (start_val < end_val) {
            ctx->bbox_min[i] = start_val;
            ctx->bbox_max[i] = end_val;
        } else {
            ctx->bbox_min[i] = end_val;
            ctx->bbox_max[i] = start_val;
        }
    }

    if (ctx->local_bot_start[1] < ctx->local_bot_end[1]) {
        ctx->bbox_min[1] = ctx->local_bot_start[1];
    } else {
        ctx->bbox_min[1] = ctx->local_bot_end[1];
    }

    if (ctx->local_top_start[1] < ctx->local_top_end[1]) {
        ctx->bbox_max[1] = ctx->local_bot_end[1];
    } else {
        ctx->bbox_max[1] = ctx->local_bot_start[1];
    }

    return 0;
}

static s32 EnemyCore_ClassifyPointBounds(const EnemyColBounds *box, const f32 *point, f32 height, s16 *out_codes) {
    if (point[0] < box->bounds[0][0]) {
        out_codes[0] = 0;
    } else {
        out_codes[0] = (box->bounds[1][0] < point[0]) ? 1 : 2;
    }

    if ((point[1] + height) < box->bounds[0][1]) {
        out_codes[1] = 0;
    } else {
        out_codes[1] = (box->bounds[1][1] < point[1]) ? 1 : 2;
    }

    if (point[2] < box->bounds[0][2]) {
        out_codes[2] = 0;
    } else {
        out_codes[2] = (box->bounds[1][2] < point[2]) ? 1 : 2;
    }

    return (out_codes[0] == 2) && (out_codes[1] == 2) && (out_codes[2] == 2);
}

s32 EnemyCore_Leaf_0043(void *box_ptr, void *start_ptr, void *delta_ptr, f32 height) {
    const EnemyColBounds *box = box_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    s16 start_codes[3];
    s16 end_codes[3];
    f32 end[3];
    f32 hit[3];
    s32 axis;
    s32 j;

    if (EnemyCore_ClassifyPointBounds(box, start, height, start_codes)) {
        return 1;
    }

    for (axis = 0; axis < 3; axis++) {
        end[axis] = delta[axis] + start[axis];
    }

    if (EnemyCore_ClassifyPointBounds(box, end, height, end_codes)) {
        return 1;
    }

    for (axis = 0; axis < 3; axis++) {
        if ((start_codes[axis] == end_codes[axis]) && (start_codes[axis] < 2)) {
            return 0;
        }
    }

    for (axis = 0; axis < 3; axis++) {
        s16 side = start_codes[axis];

        if (side != 2) {
            f32 d = delta[axis];
            f32 abs_d = (d < 0.0f) ? -d : d;

            if (!(abs_d < ENEMY_COL_EPSILON)) {
                f32 t = (box->bounds[side][axis] - start[axis]) / d;

                if ((axis == 1) || (!(t < 0.0f) && !(t > 1.0f))) {
                    for (j = 0; j < 3; j++) {
                        hit[j] = (delta[j] * t) + start[j];
                    }

                    if (!(hit[0] < (box->bounds[0][0] - ENEMY_COL_EPSILON)) &&
                        !((box->bounds[1][0] + ENEMY_COL_EPSILON) < hit[0]) &&
                        !((hit[1] + height) < (box->bounds[0][1] - ENEMY_COL_EPSILON)) &&
                        !((box->bounds[1][1] + ENEMY_COL_EPSILON) < hit[1]) &&
                        !(hit[2] < (box->bounds[0][2] - ENEMY_COL_EPSILON)) &&
                        !((box->bounds[1][2] + ENEMY_COL_EPSILON) < hit[2])) {
                        return 1;
                    }
                }
            }
        }
    }

    return 0;
}

s32 EnemyCore_Leaf_0044(s32 axis, s32 side, void *box_ptr, void *start_ptr, void *delta_ptr, f32 height, void *out_ptr) {
    const EnemyColBounds *box = box_ptr;
    const f32 *start = start_ptr;
    const f32 *delta = delta_ptr;
    f32 *out = out_ptr;
    f32 d = delta[axis];
    f32 abs_d = (d < 0.0f) ? -d : d;
    f32 t;
    s32 i;

    if (abs_d < ENEMY_COL_EPSILON) {
        return 3;
    }

    t = (box->bounds[side][axis] - start[axis]) / d;
    if ((axis != 1) && ((t < 0.0f) || (t > 1.0f))) {
        return 2;
    }

    for (i = 0; i < 3; i++) {
        out[i] = (delta[i] * t) + start[i];
    }

    if ((out[0] < box->bounds[0][0]) ||
        (box->bounds[1][0] < out[0]) ||
        ((out[1] + height) < box->bounds[0][1]) ||
        (box->bounds[1][1] < out[1]) ||
        (out[2] < box->bounds[0][2]) ||
        (box->bounds[1][2] < out[2])) {
        return 1;
    }

    return 0;
}
