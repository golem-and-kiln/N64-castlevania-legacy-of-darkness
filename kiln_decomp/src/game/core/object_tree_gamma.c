/*
 * Deferred object destruction queue management and 3D matrix/vector/PRNG utilities.
 */

#include "game_api.h"
#include "core/object_tree_gamma.h"

#define CORE_TAG_ARENA_PTR     0x40000000U
#define CORE_TAG_POOL_PTR      0x20000000U
#define CORE_MASK_CLEAR_ARENA  0xBFFFFFFFU
#define CORE_MASK_CLEAR_POOL   0xDFFFFFFFU

#define CORE_TRIG_SCALE        32767.0f
#define CORE_EPSILON_SMALL     9.99999975e-05f
#define CORE_ROLL_TO_DEGREES   0.005493164f
#define CORE_PRNG_INIT_SEED    0x1FCU
#define CORE_PRNG_MULT         0x41C64E6DU
#define CORE_PRNG_INC          0x3039U

static f32 CoreObj_CallSqrt(f32 value) {
    return __osSdkHelper_118(value);
}

static void CoreObj_CallScaleMtx(CvlMtx4f *mtx, f32 sx, f32 sy, f32 sz) {
    s32 (*raw_fn)() = __osSdkHelper_133;
    void (*scale_fn)(CvlMtx4f *, f32, f32, f32) = NULL;
    memcpy(&scale_fn, &raw_fn, sizeof(scale_fn));
    scale_fn(mtx, sx, sy, sz);
}

static void CoreObj_CallAlignMtx(CvlMtx4f *mtx, f32 roll_deg, f32 dx, f32 dy, f32 dz) {
    __osSdkHelper_034(mtx, roll_deg, dx, dy, dz);
}

static void CoreObj_BuildEulerRotation3x3(CvlMtx4f *mtx, Vec3s *rot, f32 sx, f32 sy, f32 sz) {
    f32 cos_x = (f32)coss((u16)rot->x) / CORE_TRIG_SCALE;
    f32 sin_x = (f32)sins((u16)rot->x) / CORE_TRIG_SCALE;
    f32 cos_y = (f32)coss((u16)rot->y) / CORE_TRIG_SCALE;
    f32 sin_y = (f32)sins((u16)rot->y) / CORE_TRIG_SCALE;
    f32 cos_z = (f32)coss((u16)rot->z) / CORE_TRIG_SCALE;
    f32 sin_z = (f32)sins((u16)rot->z) / CORE_TRIG_SCALE;
    f32 sin_xy = sin_x * sin_y;
    f32 cos_x_sin_y = cos_x * sin_y;

    mtx->m[0][0] = sx * (cos_y * cos_z);
    mtx->m[0][1] = sx * (cos_y * sin_z);
    mtx->m[0][2] = sx * (-sin_y);
    mtx->m[0][3] = 0.0f;

    mtx->m[1][0] = sy * ((sin_xy * cos_z) - (cos_x * sin_z));
    mtx->m[1][1] = sy * ((sin_xy * sin_z) + (cos_x * cos_z));
    mtx->m[1][2] = sy * (sin_x * cos_y);
    mtx->m[1][3] = 0.0f;

    mtx->m[2][0] = sz * ((cos_x_sin_y * cos_z) + (sin_x * sin_z));
    mtx->m[2][1] = sz * ((cos_x_sin_y * sin_z) - (sin_x * cos_z));
    mtx->m[2][2] = sz * (cos_x * cos_y);
    mtx->m[2][3] = 0.0f;
}

static void CoreObj_ExtractMatrixScales(CvlMtx4f *mtx, Vec3f *scale_out, s32 normalize) {
    f32 lengths[3];
    s32 col;

    for (col = 0; col < 3; col++) {
        f32 m0 = mtx->m[0][col];
        f32 m1 = mtx->m[1][col];
        f32 m2 = mtx->m[2][col];
        f32 len = CoreObj_CallSqrt((m0 * m0) + (m1 * m1) + (m2 * m2));

        lengths[col] = len;
        if ((normalize != 0) && (len != 0.0f)) {
            f32 inv_len = (f32)(1.0 / (f64)len);
            mtx->m[0][col] *= inv_len;
            mtx->m[1][col] *= inv_len;
            mtx->m[2][col] *= inv_len;
        }
    }

    scale_out->x = lengths[0];
    scale_out->y = lengths[1];
    scale_out->z = lengths[2];
}

static void CoreObj_BuildAlignedBasis(CvlMtx4f *mtx, u16 roll, f32 dir_x, f32 dir_y, f32 dir_z,
                                      f32 sx, f32 sy, f32 sz) {
    f32 len_sq = (dir_x * dir_x) + (dir_y * dir_y) + (dir_z * dir_z);
    f32 inv_len;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 xz_sq;
    f32 xz_len;
    f32 inv_xz;
    f32 cos_r;
    f32 sin_r;
    f32 neg_cos_r;
    f32 sin_r_nx;

    if (len_sq == 0.0f) {
        return;
    }

    inv_len = (f32)(1.0 / (f64)CoreObj_CallSqrt(len_sq));
    nx = dir_x * inv_len;
    ny = dir_y * inv_len;
    nz = dir_z * inv_len;
    xz_sq = (nx * nx) + (nz * nz);
    if ((f64)xz_sq == 0.0) {
        xz_sq = CORE_EPSILON_SMALL;
    }
    if (xz_sq == 0.0f) {
        return;
    }

    xz_len = CoreObj_CallSqrt(xz_sq);
    inv_xz = (f32)(1.0 / (f64)xz_len);
    cos_r = (f32)coss(roll) / CORE_TRIG_SCALE;
    sin_r = (f32)sins(roll) / CORE_TRIG_SCALE;
    neg_cos_r = -cos_r;
    sin_r_nx = sin_r * nx;

    mtx->m[0][0] = sx * nx;
    mtx->m[0][1] = sx * ny;
    mtx->m[0][2] = sx * nz;
    mtx->m[0][3] = 0.0f;

    mtx->m[1][0] = sy * ((((neg_cos_r * nx) * ny) - (sin_r * nz)) * inv_xz);
    mtx->m[1][1] = sy * (cos_r * xz_len);
    mtx->m[1][2] = sy * ((((neg_cos_r * ny) * nz) + sin_r_nx) * inv_xz);
    mtx->m[1][3] = 0.0f;

    mtx->m[2][0] = sz * (((sin_r_nx * ny) - (cos_r * nz)) * inv_xz);
    mtx->m[2][1] = sz * (-sin_r * xz_len);
    mtx->m[2][2] = sz * ((((sin_r * ny) * nz) + (cos_r * nx)) * inv_xz);
    mtx->m[2][3] = 0.0f;
}

void CoreObj_Step_0077(void *ctx_raw, u32 target, void *delay_raw) {
    CoreObjQueueContext *ctx = ctx_raw;
    CoreDeferredFreeGroupNode *group_node = ctx->destroy_queue;
    s32 delay_frames = 0;
    u32 tagged = target;
    void *tagged_ptr = NULL;

    memcpy(&delay_frames, &delay_raw, sizeof(delay_frames));

    while (group_node != NULL) {
        if (delay_frames == group_node->group->delay_frames) {
            break;
        }
        group_node = group_node->next;
    }

    memcpy(&tagged_ptr, &tagged, sizeof(tagged));
    if (Memory_IsInArenaBounds(tagged_ptr) != 0) {
        tagged |= CORE_TAG_ARENA_PTR;
    }
    if (CoreObj_Leaf_0119(tagged) != 0) {
        tagged |= CORE_TAG_POOL_PTR;
    }

    memcpy(&tagged_ptr, &tagged, sizeof(tagged));

    if (group_node != NULL) {
        CoreObj_Step_0027(&group_node->group, tagged_ptr);
        return;
    }

    {
        void *new_group = CoreObj_Leaf_0025(tagged_ptr);
        CoreObj_Step_0026(&new_group, delay_raw);
        CoreObj_Step_0026(&ctx->destroy_queue, new_group);
    }
}

void CoreObj_Step_0078(void *ctx_raw) {
    CoreObjQueueContext *ctx = ctx_raw;
    void *lock_raw = &gWorkMem_0398;
    s16 *lock_flag = lock_raw;
    CoreDeferredFreeGroupNode *group_node;

    memcpy(&gWorkMem_0002, &ctx_raw, sizeof(gWorkMem_0002));

    if (*lock_flag != 0) {
        return;
    }

    group_node = ctx->destroy_queue;
    while (group_node != NULL) {
        CoreDeferredFreeGroup *group = group_node->group;

        group->delay_frames -= 1;
        if (group->delay_frames == 0) {
            CoreDeferredFreeItem *item;
            s32 group_addr = 0;

            memcpy(&group_addr, &group, sizeof(group_addr));
            CoreObj_Leaf_0031(&ctx->destroy_queue, group_addr);

            item = group->items;
            while (item != NULL) {
                u32 tagged = item->tagged_addr;

                if ((tagged & CORE_TAG_ARENA_PTR) != 0U) {
                    u32 clean_addr = tagged & CORE_MASK_CLEAR_ARENA;
                    void *clean_ptr = NULL;

                    memcpy(&clean_ptr, &clean_addr, sizeof(clean_addr));
                    CoreObj_Step_0050(clean_ptr);
                } else if ((tagged & CORE_TAG_POOL_PTR) != 0U) {
                    CoreObj_Step_0121((s32)(tagged & CORE_MASK_CLEAR_POOL));
                } else {
                    void *leaf_ptr = NULL;

                    memcpy(&leaf_ptr, &tagged, sizeof(tagged));
                    CoreObj_Leaf_0023(leaf_ptr);
                }

                item->tagged_addr = 0U;
                item = item->next;
            }
        }
        group_node = group_node->next;
    }

    CoreObj_Leaf_0053();
}

void * CoreObj_Leaf_0079(void *vec_in_raw, void *mtx_raw, void *vec_out_raw) {
    Vec3f *vec_in = vec_in_raw;
    CvlMtx4f *mtx = mtx_raw;
    Vec3f *vec_out = vec_out_raw;

    vec_out->x = (mtx->m[2][0] * vec_in->z) + ((vec_in->x * mtx->m[0][0]) + (vec_in->y * mtx->m[1][0]));
    vec_out->y = (mtx->m[2][1] * vec_in->z) + ((vec_in->x * mtx->m[0][1]) + (vec_in->y * mtx->m[1][1]));
    vec_out->z = (mtx->m[2][2] * vec_in->z) + ((vec_in->x * mtx->m[0][2]) + (vec_in->y * mtx->m[1][2]));
    return vec_out;
}

void * CoreObj_Leaf_0080(void *vec_in_raw, void *mtx_raw, void *vec_out_raw) {
    Vec3f *vec_in = vec_in_raw;
    CvlMtx4f *mtx = mtx_raw;
    Vec3f *vec_out = vec_out_raw;

    vec_out->x = mtx->m[3][0] + ((vec_in->x * mtx->m[0][0]) + (vec_in->y * mtx->m[1][0]) + (vec_in->z * mtx->m[2][0]));
    vec_out->y = mtx->m[3][1] + ((vec_in->x * mtx->m[0][1]) + (vec_in->y * mtx->m[1][1]) + (vec_in->z * mtx->m[2][1]));
    vec_out->z = mtx->m[3][2] + ((vec_in->x * mtx->m[0][2]) + (vec_in->y * mtx->m[1][2]) + (vec_in->z * mtx->m[2][2]));
    return vec_out;
}

void * CoreObj_Math_0081(void *vec_in_raw, void *mtx_in_raw, void *mtx_out_raw) {
    Vec3f *vec_in = vec_in_raw;
    CvlMtx4f *mtx_in = mtx_in_raw;
    CvlMtx4f *mtx_out = mtx_out_raw;

    CoreObj_Leaf_0011(mtx_in, mtx_out, 0x30U);
    mtx_out->m[3][0] = mtx_in->m[3][0] + ((vec_in->x * mtx_in->m[0][0]) + (vec_in->y * mtx_in->m[1][0]) + (vec_in->z * mtx_in->m[2][0]));
    mtx_out->m[3][1] = mtx_in->m[3][1] + ((vec_in->x * mtx_in->m[0][1]) + (vec_in->y * mtx_in->m[1][1]) + (vec_in->z * mtx_in->m[2][1]));
    mtx_out->m[3][3] = 1.0f;
    mtx_out->m[3][2] = mtx_in->m[3][2] + ((vec_in->x * mtx_in->m[0][2]) + (vec_in->y * mtx_in->m[1][2]) + (vec_in->z * mtx_in->m[2][2]));
    return mtx_out->m[3];
}

void CoreObj_Leaf_0082(s32 src_addr, s32 scale_addr, s32 dst_addr) {
    CvlMtx4f *src_mtx = NULL;
    Vec3f *scale = NULL;
    CvlMtx4f *dst_mtx = NULL;
    f32 sx;
    f32 sy;
    f32 sz;
    s32 row;

    memcpy(&src_mtx, &src_addr, sizeof(src_addr));
    memcpy(&scale, &scale_addr, sizeof(scale_addr));
    memcpy(&dst_mtx, &dst_addr, sizeof(dst_addr));

    sx = scale->x;
    sy = scale->y;
    sz = scale->z;

    for (row = 3; row >= 0; row--) {
        dst_mtx->m[row][2] = sz * src_mtx->m[row][2];
        dst_mtx->m[row][1] = sy * src_mtx->m[row][1];
        dst_mtx->m[row][0] = sx * src_mtx->m[row][0];
        dst_mtx->m[row][3] = src_mtx->m[row][3];
    }
}

void CoreObj_Math_0083(void *mtx_raw, void *rot_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3s *rot = rot_raw;

    CoreObj_BuildEulerRotation3x3(mtx, rot, 1.0f, 1.0f, 1.0f);
    mtx->m[3][0] = 0.0f;
    mtx->m[3][1] = 0.0f;
    mtx->m[3][2] = 0.0f;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Math_0084(void *mtx_raw, void *rot_raw, void *pos_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3s *rot = rot_raw;
    Vec3f *pos = pos_raw;

    CoreObj_BuildEulerRotation3x3(mtx, rot, 1.0f, 1.0f, 1.0f);
    mtx->m[3][0] = pos->x;
    mtx->m[3][1] = pos->y;
    mtx->m[3][2] = pos->z;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Math_0085(void *mtx_raw, void *rot_raw, void *scale_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3s *rot = rot_raw;
    Vec3f *scale = scale_raw;

    CoreObj_BuildEulerRotation3x3(mtx, rot, scale->x, scale->y, scale->z);
    mtx->m[3][0] = 0.0f;
    mtx->m[3][1] = 0.0f;
    mtx->m[3][2] = 0.0f;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Math_0086(void *mtx_raw, void *rot_raw, void *pos_raw, void *scale_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3s *rot = rot_raw;
    Vec3f *pos = pos_raw;
    Vec3f *scale = scale_raw;

    CoreObj_BuildEulerRotation3x3(mtx, rot, scale->x, scale->y, scale->z);
    mtx->m[3][0] = pos->x;
    mtx->m[3][1] = pos->y;
    mtx->m[3][2] = pos->z;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Step_0087(s32 mtx_addr, void *scale_raw, void *rot_raw) {
    CvlMtx4f scale_mtx;
    Vec3f *scale = scale_raw;
    void *mtx_ptr = NULL;

    memcpy(&mtx_ptr, &mtx_addr, sizeof(mtx_addr));
    CoreObj_Math_0083(mtx_ptr, rot_raw);
    CoreObj_CallScaleMtx(&scale_mtx, scale->x, scale->y, scale->z);
    CoreMath_Leaf_0099(&scale_mtx, mtx_ptr, mtx_ptr);
}

void CoreObj_Math_0088(void *mtx_raw, void *pos_raw, void *rot_raw, void *scale_raw) {
    CvlMtx4f local_mtx;
    Vec3f *pos_out = pos_raw;
    Vec3s *rot_out = rot_raw;
    Vec3f *scale_out = scale_raw;
    f32 horiz;

    CoreObj_Leaf_0011(mtx_raw, &local_mtx, sizeof(local_mtx));
    CoreObj_ExtractMatrixScales(&local_mtx, scale_out, 1);

    horiz = CoreObj_CallSqrt((local_mtx.m[0][0] * local_mtx.m[0][0]) +
                             (local_mtx.m[0][1] * local_mtx.m[0][1]));
    rot_out->y = CoreObj_Math_0112(-local_mtx.m[0][2], horiz);

    if (horiz != 0.0f) {
        f32 inv_horiz = (f32)(1.0 / (f64)horiz);

        rot_out->x = CoreObj_Math_0112(local_mtx.m[1][2] * inv_horiz, local_mtx.m[2][2] * inv_horiz);
        rot_out->z = CoreObj_Math_0112(local_mtx.m[0][1] * inv_horiz, local_mtx.m[0][0] * inv_horiz);
    } else {
        rot_out->x = 0;
        rot_out->z = CoreObj_Math_0112(-local_mtx.m[2][1], local_mtx.m[1][1]);
    }

    pos_out->x = local_mtx.m[3][0];
    pos_out->y = local_mtx.m[3][1];
    pos_out->z = local_mtx.m[3][2];
}

void CoreObj_Math_0089(void *mtx_raw, void *pos_raw, void *rot_raw) {
    CvlMtx4f local_mtx;
    Vec3f *pos_out = pos_raw;
    Vec3s *rot_out = rot_raw;
    f32 horiz;
    s16 yaw_neg;
    s16 flipped;

    CoreObj_Leaf_0011(mtx_raw, &local_mtx, sizeof(local_mtx));
    horiz = CoreObj_CallSqrt((local_mtx.m[0][0] * local_mtx.m[0][0]) +
                             (local_mtx.m[0][1] * local_mtx.m[0][1]));

    yaw_neg = (s16)(-CoreObj_Math_0112(local_mtx.m[0][2], local_mtx.m[0][0]));

    if ((yaw_neg < -0x4000) || (yaw_neg >= 0x4000)) {
        horiz = -horiz;
        flipped = -1;
    } else {
        flipped = 0;
    }

    rot_out->y = CoreObj_Math_0112(-local_mtx.m[0][2], horiz);

    if (horiz != 0.0f) {
        f32 m12 = (flipped != 0) ? -local_mtx.m[1][2] : local_mtx.m[1][2];
        f32 m22 = (flipped != 0) ? -local_mtx.m[2][2] : local_mtx.m[2][2];
        f32 m01 = (flipped != 0) ? -local_mtx.m[0][1] : local_mtx.m[0][1];
        f32 m00 = (flipped != 0) ? -local_mtx.m[0][0] : local_mtx.m[0][0];

        rot_out->x = CoreObj_Math_0112(m12, m22);
        rot_out->z = CoreObj_Math_0112(m01, m00);
    } else {
        rot_out->x = 0;
        rot_out->z = CoreObj_Math_0112(-local_mtx.m[2][1], local_mtx.m[1][1]);
    }

    pos_out->x = local_mtx.m[3][0];
    pos_out->y = local_mtx.m[3][1];
    pos_out->z = local_mtx.m[3][2];
}

void CoreObj_Math_0090(void *mtx_raw, void *pos_raw, void *scale_raw) {
    CvlMtx4f local_mtx;
    Vec3f *pos_out = pos_raw;
    Vec3f *scale_out = scale_raw;

    CoreObj_Leaf_0011(mtx_raw, &local_mtx, sizeof(local_mtx));
    CoreObj_ExtractMatrixScales(&local_mtx, scale_out, 1);

    pos_out->x = local_mtx.m[3][0];
    pos_out->y = local_mtx.m[3][1];
    pos_out->z = local_mtx.m[3][2];
}

void CoreObj_Math_0091(void *mtx_raw) {
    CvlMtx4f local_mtx;
    Vec3f scale_out;

    CoreObj_Leaf_0011(mtx_raw, &local_mtx, sizeof(local_mtx));
    /* TODO: binary receives a 2nd Vec3f *scale_out arg in $a1, omitted from game_api.h prototype */
    CoreObj_ExtractMatrixScales(&local_mtx, &scale_out, 0);
}

void CoreObj_Math_0092(void *mtx_raw, u16 roll, f32 dir_x, f32 dir_y, f32 dir_z) {
    CvlMtx4f *mtx = mtx_raw;

    CoreObj_BuildAlignedBasis(mtx, roll, dir_x, dir_y, dir_z, 1.0f, 1.0f, 1.0f);
    mtx->m[3][0] = 0.0f;
    mtx->m[3][1] = 0.0f;
    mtx->m[3][2] = 0.0f;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Math_0093(void *mtx_raw, u16 roll, f32 dir_x, f32 dir_y, f32 dir_z,
                       void *pos_raw, void *scale_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3f *pos = pos_raw;
    Vec3f *scale = scale_raw;

    CoreObj_BuildAlignedBasis(mtx, roll, dir_x, dir_y, dir_z, scale->x, scale->y, scale->z);
    mtx->m[3][0] = pos->x;
    mtx->m[3][1] = pos->y;
    mtx->m[3][2] = pos->z;
    mtx->m[3][3] = 1.0f;
}

void CoreObj_Math_0094(void *mtx_raw, s16 roll, f32 dir_x, f32 dir_y, f32 dir_z) {
    CvlMtx4f *mtx = mtx_raw;
    f32 adj_x = dir_x;

    if (((f64)adj_x == 0.0) && ((f64)dir_z == 0.0)) {
        adj_x = CORE_EPSILON_SMALL;
    }

    CoreObj_CallAlignMtx(mtx, (f32)roll * CORE_ROLL_TO_DEGREES, -adj_x, -dir_y, -dir_z);
}

void CoreObj_Math_0095(void *mtx_raw, s16 roll, f32 dir_x, f32 dir_y, f32 dir_z,
                       void *pos_raw, void *scale_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3f *pos = pos_raw;
    Vec3f *scale = scale_raw;
    f32 adj_x = dir_x;

    if (((f64)adj_x == 0.0) && ((f64)dir_z == 0.0)) {
        adj_x = CORE_EPSILON_SMALL;
    }

    CoreObj_CallAlignMtx(mtx, (f32)roll * CORE_ROLL_TO_DEGREES, -adj_x, -dir_y, -dir_z);

    mtx->m[0][0] *= scale->x;
    mtx->m[0][1] *= scale->x;
    mtx->m[0][2] *= scale->x;

    mtx->m[1][0] *= scale->y;
    mtx->m[1][1] *= scale->y;
    mtx->m[1][2] *= scale->y;

    mtx->m[2][0] *= scale->z;
    mtx->m[2][1] *= scale->z;
    mtx->m[2][2] *= scale->z;

    mtx->m[3][0] = pos->x;
    mtx->m[3][1] = pos->y;
    mtx->m[3][2] = pos->z;
}

f32 CoreObj_Math_0096(void *mtx_raw, void *point_raw, void *start_raw, void *end_raw) {
    CvlMtx4f *mtx = mtx_raw;
    Vec3f *point = point_raw;
    Vec3f dir;
    f32 len_sq;

    if (start_raw == NULL) {
        CoreObj_Leaf_0079(end_raw, mtx, &dir);
    } else {
        Vec3f world_start;
        Vec3f world_end;

        CoreObj_Leaf_0079(start_raw, mtx, &world_start);
        CoreObj_Leaf_0079(end_raw, mtx, &world_end);
        dir.x = world_end.x - world_start.x;
        dir.y = world_end.y - world_start.y;
        dir.z = world_end.z - world_start.z;
    }

    len_sq = (dir.x * dir.x) + (dir.y * dir.y) + (dir.z * dir.z);
    if (len_sq != 0.0f) {
        f32 rel_x = point->x - mtx->m[3][0];
        f32 rel_y = point->y - mtx->m[3][1];
        f32 rel_z = point->z - mtx->m[3][2];
        f32 proj = ((dir.x * rel_x) + (dir.y * rel_y) + (dir.z * rel_z)) / len_sq;
        f32 rej_x = (dir.x * proj) - rel_x;
        f32 rej_y = (dir.y * proj) - rel_y;
        f32 rej_z = (dir.z * proj) - rel_z;

        point->x = rej_x;
        point->y = rej_y;
        point->z = rej_z;
        return CoreObj_CallSqrt((rej_x * rej_x) + (rej_y * rej_y) + (rej_z * rej_z));
    }

    return -1.0f;
}

s32 CoreObj_Leaf_0097(s32 value) {
    if (value < 0) {
        return -value;
    }
    return value;
}

f32 CoreObj_Leaf_0098(f32 value) {
    if ((f64)value < 0.0) {
        return -value;
    }
    return value;
}

f32 CoreObj_Math_0099(void *vec_a_raw, void *vec_b_raw) {
    Vec3f *vec_a = vec_a_raw;
    Vec3f *vec_b = vec_b_raw;
    f32 dx = vec_a->x - vec_b->x;
    f32 dy = vec_a->y - vec_b->y;
    f32 dz = vec_a->z - vec_b->z;

    return CoreObj_CallSqrt((dx * dx) + (dy * dy) + (dz * dz));
}

void CoreObj_Math_0100(void *vec_raw, f32 target_len) {
    Vec3f *vec = vec_raw;
    f32 x = vec->x;
    f32 y = vec->y;
    f32 z = vec->z;
    f32 len = CoreObj_CallSqrt((z * z) + ((x * x) + (y * y)));
    f32 scale = len;

    if (len != 0.0f) {
        scale = target_len / len;
    }

    vec->x *= scale;
    vec->y *= scale;
    vec->z *= scale;
}

void CoreObj_Leaf_0101(void) {
    gStaticData_0009 = CORE_PRNG_INIT_SEED;
}

s32 CoreObj_Leaf_0102(s32 range) {
    u32 limit = (u32)range & 0xFFFFU;
    u32 next_seed = (gStaticData_0009 * CORE_PRNG_MULT) + CORE_PRNG_INC;
    u32 result;

    gStaticData_0009 = next_seed;
    result = (next_seed >> 16) & 0x7FFFU;
    if (limit != 0U) {
        result %= limit;
    }
    return (s32)(result & 0xFFFFU);
}
