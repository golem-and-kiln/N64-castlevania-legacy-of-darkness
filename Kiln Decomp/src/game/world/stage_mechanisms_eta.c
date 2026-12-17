/* Dynamic stage mechanism collision mesh transformation and orientation grouping. */

#include "game_api.h"
#include "world/stage_mechanisms_eta.h"
#include <string.h>

static void order_vert_pair_xz(const Vec3f *verts, s32 *first_idx, s32 *second_idx) {
    s32 first = *first_idx;
    s32 second = *second_idx;

    if (verts[second].x == verts[first].x) {
        if (verts[second].z < verts[first].z) {
            *first_idx = second;
            *second_idx = first;
        }
    } else if (verts[second].x < verts[first].x) {
        *first_idx = second;
        *second_idx = first;
    }
}

static void init_aabb16(StageMechAabb16 *box) {
    s32 axis;

    for (axis = 0; axis < 3; axis++) {
        box->min[axis] = 0x7FFF;
        box->max[axis] = -0x7FFF;
    }
}

static void expand_aabb16(StageMechAabb16 *box, const s16 *pt_min, const s16 *pt_max) {
    s32 axis;

    for (axis = 0; axis < 3; axis++) {
        if (pt_min[axis] < box->min[axis]) {
            box->min[axis] = pt_min[axis];
        }
        if (box->max[axis] < pt_max[axis]) {
            box->max[axis] = pt_max[axis];
        }
    }
}

static void sort_wall_edge_verts(StageMechTri *dst_tri, s32 pass_idx) {
    void *rows_raw = &gStaticData_1588;
    const StageMechTriVertRow *tri_vert_rows = rows_raw;
    const s32 *pass_rows = tri_vert_rows[pass_idx].verts;
    const s32 *base_rows = tri_vert_rows[0].verts;
    Vec3f tri_verts_f[3];
    f32 edge_len_xz[3];
    s32 zero_edge = -1;
    s32 idx0;
    s32 idx1;
    s32 idx2;
    s32 idx3;
    s32 i;

    if (dst_tri->group_id != 1 || (pass_idx == 1 && dst_tri->vert_count == 3)) {
        for (i = 0; i < 4; i++) {
            dst_tri->edge_verts[pass_idx][i] = 0;
        }
        return;
    }

    for (i = 0; i < 3; i++) {
        const Vec3s *src_v = &dst_tri->verts[pass_rows[i]];
        tri_verts_f[i].x = (f32)src_v->x;
        tri_verts_f[i].y = (f32)src_v->y;
        tri_verts_f[i].z = (f32)src_v->z;
    }

    for (i = 0; i < 3; i++) {
        Vec3f edge_vec;
        s32 next = (i + 1) % 3;

        EnemyCore_Leaf_0078(&edge_vec, &tri_verts_f[base_rows[i]], &tri_verts_f[base_rows[next]]);
        edge_vec.y = 0.0f;
        edge_len_xz[i] = __osSdkHelper_118((edge_vec.z * edge_vec.z) + (edge_vec.x * edge_vec.x));
        if (edge_len_xz[i] == 0.0f) {
            zero_edge = i;
        }
    }

    if (zero_edge != -1) {
        void *zero_raw = &gStaticData_1589;
        const StageMechEdgeLookup *zero_table = zero_raw;

        idx2 = zero_table[zero_edge].vert_a;
        idx1 = zero_table[zero_edge].vert_b;
        idx3 = zero_table[zero_edge].vert_c;
        idx0 = idx2;
        order_vert_pair_xz(tri_verts_f, &idx0, &idx1);
        order_vert_pair_xz(tri_verts_f, &idx2, &idx3);
    } else {
        void *max_raw = &gStaticData_1590;
        const StageMechEdgeLookup *max_table = max_raw;
        f32 max_len = edge_len_xz[0];
        s32 max_edge = 0;

        for (i = 1; i < 3; i++) {
            if (max_len < edge_len_xz[i]) {
                max_len = edge_len_xz[i];
                max_edge = i;
            }
        }
        idx0 = max_table[max_edge].vert_a;
        idx1 = max_table[max_edge].vert_b;
        idx2 = 3;
        idx3 = max_table[max_edge].vert_c;
        order_vert_pair_xz(tri_verts_f, &idx0, &idx1);
    }

    dst_tri->edge_verts[pass_idx][0] = (u8)pass_rows[idx0];
    dst_tri->edge_verts[pass_idx][1] = (u8)pass_rows[idx1];
    dst_tri->edge_verts[pass_idx][2] = (u8)pass_rows[idx2];
    dst_tri->edge_verts[pass_idx][3] = (u8)pass_rows[idx3];
}

static void transform_tri_entry(
    f32 *xform,
    const StageMechTri *src_tri,
    Vec3f *tri_normal,
    u8 group_id,
    StageMechTri *dst_tri,
    StageMechAabb16 *group_box,
    StageMechAabb16 *total_box
) {
    Vec3f transformed_vert = {0.0f, 0.0f, 0.0f};
    s16 tri_min[3];
    s16 tri_max[3];
    s32 vert_idx;
    s32 pass_idx;

    dst_tri->group_id = group_id;
    dst_tri->flags = src_tri->flags;
    dst_tri->vert_count = src_tri->vert_count;

    for (vert_idx = 0; vert_idx < src_tri->vert_count; vert_idx++) {
        Vec3f local_vert;

        local_vert.x = (f32)src_tri->verts[vert_idx].x;
        local_vert.y = (f32)src_tri->verts[vert_idx].y;
        local_vert.z = (f32)src_tri->verts[vert_idx].z;
        EnemyCore_Leaf_0090(xform, &local_vert, &transformed_vert);
        dst_tri->verts[vert_idx].x = (s16)transformed_vert.x;
        dst_tri->verts[vert_idx].y = (s16)transformed_vert.y;
        dst_tri->verts[vert_idx].z = (s16)transformed_vert.z;
    }

    CoreObj_Leaf_0011(tri_normal, dst_tri, sizeof(Vec3f));
    dst_tri->plane_d = -(
        (tri_normal->x * transformed_vert.x) +
        (tri_normal->y * transformed_vert.y) +
        (tri_normal->z * transformed_vert.z)
    );

    tri_min[0] = dst_tri->verts[0].x;
    tri_min[1] = dst_tri->verts[0].y;
    tri_min[2] = dst_tri->verts[0].z;
    tri_max[0] = tri_min[0];
    tri_max[1] = tri_min[1];
    tri_max[2] = tri_min[2];

    for (vert_idx = 1; vert_idx < dst_tri->vert_count; vert_idx++) {
        s16 vx = dst_tri->verts[vert_idx].x;
        s16 vy = dst_tri->verts[vert_idx].y;
        s16 vz = dst_tri->verts[vert_idx].z;

        if (vx < tri_min[0]) {
            tri_min[0] = vx;
        }
        if (tri_max[0] < vx) {
            tri_max[0] = vx;
        }
        if (vy < tri_min[1]) {
            tri_min[1] = vy;
        }
        if (tri_max[1] < vy) {
            tri_max[1] = vy;
        }
        if (vz < tri_min[2]) {
            tri_min[2] = vz;
        }
        if (tri_max[2] < vz) {
            tri_max[2] = vz;
        }
    }

    dst_tri->min_x = tri_min[0];
    dst_tri->min_y = tri_min[1];
    dst_tri->min_z = tri_min[2];
    dst_tri->max_x = tri_max[0];
    dst_tri->max_y = tri_max[1];
    dst_tri->max_z = tri_max[2];

    expand_aabb16(group_box, tri_min, tri_max);
    expand_aabb16(total_box, tri_min, tri_max);

    for (pass_idx = 0; pass_idx < 2; pass_idx++) {
        sort_wall_edge_verts(dst_tri, pass_idx);
    }
}

void * WorldMech_Math_0169(void *out_ptr, void *groups_ptr, void *src_ptr) {
    StageMechCollider *out = out_ptr;
    StageMechGroup *const *src_groups = groups_ptr;
    StageMechSourceDesc *src = src_ptr;
    StageMechAabb16 boxes[4];
    StageMechTri *tri_src_ptrs[32];
    Vec3f tri_normals[32];
    u8 tri_groups[32];
    StageMechTri *group_cursors[3];
    s32 group_counts[3] = {0, 0, 0};
    f32 xform[9];
    StageMechTri *pool_base = NULL;
    s32 pool_used = 0;
    s32 total_tris = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        init_aabb16(&boxes[i]);
    }

    memcpy(&pool_used, &gWorkMem_0339, sizeof(pool_used));
    memcpy(&pool_base, &gWorkMem_0342, sizeof(gWorkMem_0342));
    pool_base += pool_used;

    EnemyCore_Math_0091(xform, src->transform_data);

    for (i = 0; i < 3; i++) {
        const StageMechGroup *src_group = src_groups[i];
        s32 tri_idx;

        if (src_group == NULL) {
            continue;
        }

        for (tri_idx = 0; tri_idx < src_group->tri_count; tri_idx++) {
            StageMechTri *src_tri = &src_group->tris[tri_idx];
            f32 ny;
            f32 abs_ny;
            u8 group_id;

            tri_src_ptrs[total_tris] = src_tri;
            EnemyCore_Leaf_0090(xform, &src_tri->normal, &tri_normals[total_tris]);

            ny = tri_normals[total_tris].y;
            abs_ny = (ny < 0.0f) ? -ny : ny;
            if (abs_ny < kFloatConst_0080) {
                group_id = 1;
            } else if (ny > 0.0f) {
                group_id = 0;
            } else {
                group_id = 2;
            }

            tri_groups[total_tris] = group_id;
            group_counts[group_id]++;
            total_tris++;
        }
    }

    group_cursors[0] = pool_base;
    group_cursors[1] = group_cursors[0] + group_counts[0];
    group_cursors[2] = group_cursors[1] + group_counts[1];

    out->group_tris[0] = group_cursors[0];
    out->group_tris[1] = group_cursors[1];
    out->group_tris[2] = group_cursors[2];

    for (i = 0; i < total_tris; i++) {
        u8 group_id = tri_groups[i];
        StageMechTri *dst_tri = group_cursors[group_id];

        transform_tri_entry(
            xform,
            tri_src_ptrs[i],
            &tri_normals[i],
            group_id,
            dst_tri,
            &boxes[group_id],
            &boxes[3]
        );
        group_cursors[group_id] = dst_tri + 1;
    }

    pool_used += total_tris;
    memcpy(&gWorkMem_0339, &pool_used, sizeof(pool_used));

    for (i = 0; i < 3; i++) {
        StageMechGroup *dst_group = &out->groups[i];

        dst_group->group_id = (u8)i;
        dst_group->tri_count = (s16)group_counts[i];
        dst_group->tris = out->group_tris[i];
        dst_group->min.x = (f32)boxes[i].min[0];
        dst_group->min.y = (f32)boxes[i].min[1];
        dst_group->min.z = (f32)boxes[i].min[2];
        dst_group->max.x = (f32)boxes[i].max[0];
        dst_group->max.y = (f32)boxes[i].max[1];
        dst_group->max.z = (f32)boxes[i].max[2];

        out->active_groups[i] = (dst_group->tri_count != 0) ? dst_group : NULL;
        out->reserved_78[i] = NULL;
    }

    out->total_min.x = (f32)boxes[3].min[0];
    out->total_min.y = (f32)boxes[3].min[1];
    out->total_min.z = (f32)boxes[3].min[2];
    out->total_max.x = (f32)boxes[3].max[0];
    out->total_max.y = (f32)boxes[3].max[1];
    out->total_max.z = (f32)boxes[3].max[2];

    out->param_00 = src->param_00;
    out->param_02 = src->param_02;
    out->param_04 = src->param_04;
    out->zero_a2 = 0;
    out->zero_a4 = 0;
    out->zero_a6 = 0;
    out->active_flag = 1;
    out->param_24 = src->param_24;

    return src_ptr;
}

void WorldMech_Leaf_0170(void) {
}

void WorldMech_Leaf_0171(void) {
}

void WorldMech_Leaf_0172(void) {
}

void WorldMech_Leaf_0173(void) {
}

void WorldMech_Leaf_0174(void) {
}
