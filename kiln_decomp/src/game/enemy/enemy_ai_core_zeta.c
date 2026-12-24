/* Collision map relocation, bounding-box projection, BSP traversal, and 3D vector/plane math helpers. */

#include <string.h>
#include "game_api.h"
#include "enemy/enemy_ai_core_zeta.h"

static u32 relocate_offset_u32(u32 addr, u32 base_addr) {
    return (addr & 0xFFFFFFU) + base_addr;
}

static void *u32_to_ptr(u32 addr) {
    void *ptr = NULL;

    memcpy(&ptr, &addr, sizeof(ptr));
    return ptr;
}

void EnemyCore_Math_0061(void *probe_ptr, s32 query_param) {
    EnemyAiCoreEnemyColQueryCtx *ctx = NULL;
    EnemyBoundsProbe *probe = probe_ptr;
    Vec3f delta;

    memcpy(&ctx, gWorkMem_0348, sizeof(ctx));
    ctx->probe = probe_ptr;
    ctx->query_param = query_param;

    delta.x = ctx->center_ref.x - (f32)probe->origin.x;
    delta.y = ctx->center_ref.y - (f32)probe->origin.y;
    delta.z = ctx->center_ref.z - (f32)probe->origin.z;

    EnemyCore_Math_0094(ctx->forward_mat, probe->angle);
    EnemyCore_Leaf_0100(ctx->inverse_mat, ctx->forward_mat);
    EnemyCore_Leaf_0090(ctx->inverse_mat, &delta, &ctx->local_pos);

    ctx->min_bounds.y = ctx->local_pos.y + ctx->height_bottom;
    ctx->max_bounds.y = ctx->local_pos.y + ctx->height_top;
    ctx->min_bounds.x = ctx->local_pos.x - ctx->radius;
    ctx->max_bounds.x = ctx->local_pos.x + ctx->radius;
    ctx->min_bounds.z = ctx->local_pos.z - ctx->radius;
    ctx->max_bounds.z = ctx->local_pos.z + ctx->radius;
}

s32 EnemyCore_Leaf_0062(f32 plane_y, void *start_ptr, void *delta_ptr, void *out_ptr) {
    Vec3f *start = start_ptr;
    Vec3f *delta = delta_ptr;
    Vec3f *out = out_ptr;
    f32 dy = delta->y;
    f32 abs_dy = (dy < 0.0f) ? -dy : dy;
    f32 t;

    if (abs_dy < 0.00100000005f) {
        return 3;
    }

    t = (plane_y - start->y) / dy;
    if ((t < 0.0f) || (t > 1.0f)) {
        return 2;
    }

    out->y = plane_y;
    out->x = (delta->x * t) + start->x;
    out->z = (delta->z * t) + start->z;
    return 0;
}

void EnemyCore_Step_0063(void *out_ptr, void *in_ptr, s16 angle) {
    f32 rot_mat[9];

    EnemyCore_Math_0094(rot_mat, angle);
    EnemyCore_Leaf_0090(rot_mat, in_ptr, out_ptr);
}

void EnemyCore_Step_0064(s32 base_addr_s32, void *header_ptr) {
    void *table_raw = gWorkMem_0351;
    s16 *index_table = table_raw;
    void *cnt_raw = gWorkMem_0368;
    s32 *total_faces = cnt_raw;
    EnemyColSceneHeader *hdr = header_ptr;
    u32 base_addr = (u32)base_addr_s32;
    u32 *extra_meshes;
    u32 *extra_bsps;
    s16 i;
    s32 idx;

    for (i = 0; i < 0x40; i++) {
        index_table[i] = i;
    }

    gWorkMem_0338 = 0;
    gWorkMem_0342 = CoreObj_Step_0018(0, 0x1900U);
    gWorkMem_0341 = CoreObj_Step_0018(0, 0x1260U);
    gWorkMem_0340 = CoreObj_Step_0018(0, 0xC0U);
    gWorkMem_0364 = base_addr;
    gWorkMem_0371 = 0;
    gWorkMem_0370 = 0;
    gWorkMem_0369 = 0;
    *total_faces = 0;
    gWorkMem_0367 = 0;

    if (hdr->sectors_addr != 0U) {
        hdr->sectors_addr = relocate_offset_u32(hdr->sectors_addr, base_addr);
    }
    if (hdr->data_0C_addr != 0U) {
        hdr->data_0C_addr = relocate_offset_u32(hdr->data_0C_addr, base_addr);
    }
    if (hdr->mesh_a_addr != 0U) {
        hdr->mesh_a_addr = relocate_offset_u32(hdr->mesh_a_addr, base_addr);
    }
    if (hdr->mesh_b_addr != 0U) {
        hdr->mesh_b_addr = relocate_offset_u32(hdr->mesh_b_addr, base_addr);
    }
    if (hdr->mesh_c_addr != 0U) {
        hdr->mesh_c_addr = relocate_offset_u32(hdr->mesh_c_addr, base_addr);
    }
    if (hdr->mesh_d_addr != 0U) {
        hdr->mesh_d_addr = relocate_offset_u32(hdr->mesh_d_addr, base_addr);
    }
    if (hdr->extra_meshes_addr != 0U) {
        hdr->extra_meshes_addr = relocate_offset_u32(hdr->extra_meshes_addr, base_addr);
        extra_meshes = u32_to_ptr(hdr->extra_meshes_addr);
        for (idx = 0; idx < hdr->extra_count; idx++) {
            if (extra_meshes[idx] != 0U) {
                extra_meshes[idx] = relocate_offset_u32(extra_meshes[idx], base_addr);
            }
        }
    }

    if (hdr->bsp_a_addr != 0U) {
        hdr->bsp_a_addr = relocate_offset_u32(hdr->bsp_a_addr, base_addr);
    }
    if (hdr->bsp_b_addr != 0U) {
        hdr->bsp_b_addr = relocate_offset_u32(hdr->bsp_b_addr, base_addr);
    }
    if (hdr->bsp_c_addr != 0U) {
        hdr->bsp_c_addr = relocate_offset_u32(hdr->bsp_c_addr, base_addr);
    }
    if (hdr->bsp_d_addr != 0U) {
        hdr->bsp_d_addr = relocate_offset_u32(hdr->bsp_d_addr, base_addr);
    }
    if (hdr->extra_bsps_addr != 0U) {
        hdr->extra_bsps_addr = relocate_offset_u32(hdr->extra_bsps_addr, base_addr);
        extra_bsps = u32_to_ptr(hdr->extra_bsps_addr);
        for (idx = 0; idx < hdr->extra_count; idx++) {
            if (extra_bsps[idx] != 0U) {
                extra_bsps[idx] = relocate_offset_u32(extra_bsps[idx], base_addr);
            }
        }
    }

    EnemyCore_Step_0065(hdr->sector_count, u32_to_ptr(hdr->sectors_addr));
    EnemyCore_Step_0067(u32_to_ptr(hdr->mesh_a_addr), (s32)hdr->bsp_a_addr);
    EnemyCore_Step_0067(u32_to_ptr(hdr->mesh_b_addr), (s32)hdr->bsp_b_addr);
    EnemyCore_Step_0067(u32_to_ptr(hdr->mesh_c_addr), (s32)hdr->bsp_c_addr);
    EnemyCore_Step_0067(u32_to_ptr(hdr->mesh_d_addr), (s32)hdr->bsp_d_addr);

    if (hdr->extra_count > 0) {
        extra_meshes = u32_to_ptr(hdr->extra_meshes_addr);
        extra_bsps = u32_to_ptr(hdr->extra_bsps_addr);
        for (idx = 0; idx < hdr->extra_count; idx++) {
            EnemyCore_Step_0067(u32_to_ptr(extra_meshes[idx]), (s32)extra_bsps[idx]);
        }
    }
}

void EnemyCore_Step_0065(s32 sector_count, void *sectors_ptr) {
    EnemyColSector *sectors = sectors_ptr;
    void *cnt_raw = gWorkMem_0368;
    s32 *total_faces = cnt_raw;
    s32 sector_idx;
    s32 slot_idx;

    if (sectors_ptr == NULL) {
        return;
    }

    gWorkMem_0371 = (u32)sector_count;
    for (sector_idx = 0; sector_idx < sector_count; sector_idx++) {
        EnemyColSector *sector = &sectors[sector_idx];

        for (slot_idx = 0; slot_idx < 3; slot_idx++) {
            if (sector->group_addrs[slot_idx] != 0U) {
                EnemyColGroup *group;
                EnemyColFace *faces;
                s32 face_idx;

                sector->group_addrs[slot_idx] = relocate_offset_u32(
                    sector->group_addrs[slot_idx], gWorkMem_0364);
                group = u32_to_ptr(sector->group_addrs[slot_idx]);
                group->faces_addr = relocate_offset_u32(group->faces_addr, gWorkMem_0364);
                *total_faces += group->face_count;

                faces = u32_to_ptr(group->faces_addr);
                for (face_idx = 0; face_idx < group->face_count; face_idx++) {
                    s16 verts = faces[face_idx].vert_count;

                    gWorkMem_0367 += (u32)(s32)verts;
                    if (verts == 3) {
                        gWorkMem_0369 += 1U;
                    } else {
                        gWorkMem_0370 += 1U;
                    }
                }
            }

            if (sector->bsp_addrs[slot_idx] != 0U) {
                sector->bsp_addrs[slot_idx] = relocate_offset_u32(
                    sector->bsp_addrs[slot_idx], gWorkMem_0364);
                gWorkMem_0366 = sector->bsp_addrs[slot_idx];
                EnemyCore_Step_0066(0);
            }
        }
    }
}

void EnemyCore_Step_0066(s16 node_idx) {
    EnemyBspNode *nodes = u32_to_ptr(gWorkMem_0366);
    EnemyBspNode *node = &nodes[node_idx];

    while (node->kind != -1) {
        EnemyCore_Step_0066(node->payload.branch.left);
        node_idx = node->payload.branch.right;
        node = &nodes[node_idx];
    }

    if (node->payload.leaf_addr != 0U) {
        node->payload.leaf_addr = relocate_offset_u32(node->payload.leaf_addr, gWorkMem_0364);
    }
}

void EnemyCore_Step_0067(void *mesh_ptr, s32 bsp_addr) {
    EnemyColMesh *mesh = mesh_ptr;

    if (mesh != NULL) {
        if (mesh->faces_addr != 0U) {
            mesh->faces_addr = relocate_offset_u32(mesh->faces_addr, gWorkMem_0364);
        }
        gWorkMem_0365 = (u32)bsp_addr;
        EnemyCore_Step_0068(0);
    }
}

void EnemyCore_Step_0068(s16 node_idx) {
    EnemyBspNode *nodes = u32_to_ptr(gWorkMem_0365);
    EnemyBspNode *node = &nodes[node_idx];

    while (node->kind != -1) {
        EnemyCore_Step_0068(node->payload.branch.left);
        node_idx = node->payload.branch.right;
        node = &nodes[node_idx];
    }

    if (node->payload.leaf_addr != 0U) {
        node->payload.leaf_addr = relocate_offset_u32(node->payload.leaf_addr, gWorkMem_0364);
    }
}

f32 EnemyCore_Math_0069(f32 dx, f32 dz, s32 unused1, s32 unused2) {
    (void)unused1;
    (void)unused2;

    if ((dz < 0.00100000005f) && (-0.00100000005f < dz)) {
        dz = 0.0f;
    }
    if ((dx < 0.00100000005f) && (-0.00100000005f < dx)) {
        dx = 0.0f;
    }
    return (f32)CoreObj_Math_0111(dx, dz);
}

f32 EnemyCore_Leaf_0070(void *vec_a_ptr, void *vec_b_ptr) {
    Vec3f *vec_a = vec_a_ptr;
    Vec3f *vec_b = vec_b_ptr;

    return (vec_b->z * vec_a->z) + ((vec_a->x * vec_b->x) + (vec_a->y * vec_b->y));
}

void EnemyCore_Leaf_0071(void *vec_a_ptr, void *vec_b_ptr, void *out_ptr) {
    Vec3f *vec_a = vec_a_ptr;
    Vec3f *vec_b = vec_b_ptr;
    Vec3f *out = out_ptr;

    out->x = (vec_a->y * vec_b->z) - (vec_b->y * vec_a->z);
    out->y = (vec_a->z * vec_b->x) - (vec_b->z * vec_a->x);
    out->z = (vec_a->x * vec_b->y) - (vec_b->x * vec_a->y);
}

void EnemyCore_Math_0072(void *p0_ptr, void *p1_ptr, void *p2_ptr, void *out_ptr) {
    f32 *p0 = p0_ptr;
    f32 *p1 = p1_ptr;
    f32 *p2 = p2_ptr;
    f32 edge1[3];
    f32 edge2[3];
    s32 i;

    for (i = 0; i < 3; i++) {
        edge1[i] = p1[i] - p0[i];
        edge2[i] = p2[i] - p1[i];
    }

    EnemyCore_Leaf_0071(edge1, edge2, out_ptr);
}

void EnemyCore_Math_0073(void *out_ptr, s16 angle, f32 scale) {
    Vec3f *out = out_ptr;
    u16 u_angle = (u16)angle;

    out->x = ((f32)coss(u_angle) / 32767.0f) * scale;
    out->z = -((f32)sins(u_angle) / 32767.0f) * scale;
}

s32 EnemyCore_Math_0074(void *vec_ptr, f32 max_len) {
    f32 *vec = vec_ptr;
    f32 len = EnemyCore_Math_0076(vec_ptr);
    s32 i;

    if (max_len < len) {
        EnemyCore_Math_0082(vec_ptr);
        for (i = 0; i < 3; i++) {
            vec[i] *= max_len;
        }
    }
    /* Original routine left $v0 unset on the no-op branch. */
    return 0;
}

f32 EnemyCore_Step_0075(f32 val) {
    return __osSdkHelper_118(val);
}

f32 EnemyCore_Math_0076(void *vec_ptr) {
    Vec3f *vec = vec_ptr;

    return __osSdkHelper_118(
        (vec->z * vec->z) + ((vec->x * vec->x) + (vec->y * vec->y)));
}

void EnemyCore_Leaf_0077(void *out_ptr, void *vec_a_ptr, void *vec_b_ptr) {
    f32 *out = out_ptr;
    f32 *vec_a = vec_a_ptr;
    f32 *vec_b = vec_b_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = vec_b[i] + vec_a[i];
    }
}

void EnemyCore_Leaf_0078(void *out_ptr, void *vec_a_ptr, void *vec_b_ptr) {
    f32 *out = out_ptr;
    f32 *vec_a = vec_a_ptr;
    f32 *vec_b = vec_b_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = vec_a[i] - vec_b[i];
    }
}

f32 EnemyCore_Leaf_0079(void *vec_ptr) {
    Vec3f *vec = vec_ptr;

    vec->z = 0.0f;
    vec->y = 0.0f;
    vec->x = 0.0f;
    return 0.0f;
}

void EnemyCore_Leaf_0080(void *dst_ptr, void *src_ptr) {
    f32 *dst = dst_ptr;
    f32 *src = src_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        dst[i] = src[i];
    }
}

void EnemyCore_Step_0081(void *dst_ptr, void *src_ptr, s32 count) {
    Vec3f *dst = dst_ptr;
    Vec3f *src = src_ptr;
    s32 i;

    for (i = 0; i < count; i++) {
        EnemyCore_Leaf_0080(&dst[i], &src[i]);
    }
}

void *EnemyCore_Math_0082(void *vec_ptr) {
    Vec3f *vec = vec_ptr;
    f32 len = EnemyCore_Math_0076(vec_ptr);

    if (len != 0.0f) {
        f32 inv = 1.0f / len;

        vec->x *= inv;
        vec->y *= inv;
        vec->z *= inv;
    } else {
        vec->z = 0.0f;
        vec->y = 0.0f;
        vec->x = 0.0f;
    }
    return vec_ptr;
}

void *EnemyCore_Leaf_0083(void *p0_ptr, void *p1_ptr, void *p2_ptr, void *out_ptr) {
    Vec3f *p0 = p0_ptr;
    Vec3f *p1 = p1_ptr;
    Vec3f *p2 = p2_ptr;
    Vec4f *plane = out_ptr;

    plane->x = ((p2->y - p1->y) * (p1->z - p0->z)) - ((p1->y - p0->y) * (p2->z - p1->z));
    plane->y = ((p2->z - p1->z) * (p1->x - p0->x)) - ((p1->z - p0->z) * (p2->x - p1->x));
    plane->z = ((p2->x - p1->x) * (p1->y - p0->y)) - ((p1->x - p0->x) * (p2->y - p1->y));
    plane->w = -((p0->y * plane->y) + ((plane->x * p0->x) + (plane->z * p0->z)));
    return out_ptr;
}

void *EnemyCore_Math_0084(void *p0_ptr, void *p1_ptr, void *p2_ptr, void *out_ptr) {
    Vec3f *p0 = p0_ptr;
    Vec3f *p1 = p1_ptr;
    Vec3f *p2 = p2_ptr;
    Vec4f *plane = out_ptr;
    f32 len;
    f32 inv;

    plane->x = ((p2->y - p1->y) * (p1->z - p0->z)) - ((p1->y - p0->y) * (p2->z - p1->z));
    plane->y = ((p2->z - p1->z) * (p1->x - p0->x)) - ((p1->z - p0->z) * (p2->x - p1->x));
    plane->z = ((p2->x - p1->x) * (p1->y - p0->y)) - ((p1->x - p0->x) * (p2->y - p1->y));

    len = __osSdkHelper_118(
        (plane->z * plane->z) + ((plane->x * plane->x) + (plane->y * plane->y)));
    if (len == 0.0f) {
        len = 9.99999975e-05f;
    }

    inv = 1.0f / len;
    plane->x *= inv;
    plane->z *= inv;
    plane->y *= inv;
    plane->w = -((p0->y * plane->y) + ((plane->x * p0->x) + (plane->z * p0->z)));
    return out_ptr;
}

f32 EnemyCore_Leaf_0085(void *point_ptr, void *plane_ptr) {
    Vec3f *point = point_ptr;
    Vec4f *plane = plane_ptr;

    return plane->w + ((plane->x * point->x) + (plane->y * point->y) + (plane->z * point->z));
}

s32 EnemyCore_Leaf_0086(void *origin_ptr, void *dir_ptr, void *plane_ptr, void *out_ptr) {
    Vec3f *origin = origin_ptr;
    Vec3f *dir = dir_ptr;
    Vec4f *plane = plane_ptr;
    Vec3f *out = out_ptr;
    f32 denom = (dir->z * plane->z) + ((plane->x * dir->x) + (plane->y * dir->y));
    f32 abs_denom = (denom < 0.0f) ? -denom : denom;
    f32 t;

    if (abs_denom < 0.00100000005f) {
        return 2;
    }

    t = -(plane->w + ((plane->x * origin->x) + (plane->y * origin->y) + (plane->z * origin->z))) /
        denom;
    out->x = (dir->x * t) + origin->x;
    out->y = (dir->y * t) + origin->y;
    out->z = (dir->z * t) + origin->z;

    if ((t < 0.0f) || (t > 1.0f)) {
        return 1;
    }
    return 0;
}
