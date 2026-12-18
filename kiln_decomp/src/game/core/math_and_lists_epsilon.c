/* Scene-graph matrix hierarchy, camera projection/look-at setup, and packed color/vector traversal helpers. */

#include "game_api.h"
#include "core/math_and_lists_epsilon.h"
#include <math.h>

#define SCENE_KIND_SKIP_TRAVERSE   0x0008
#define SCENE_KIND_PASSTHROUGH     0x0020
#define SCENE_KIND_ORTHO_PROJ      0x0040
#define SCENE_KIND_TARGET_SRC      0x0080
#define SCENE_KIND_CAMERA_MASK     0x00C0
#define SCENE_KIND_ALL_EVAL        0x00E0

#define SCENE_FLAG_INHERIT_X       0x0020U
#define SCENE_FLAG_INHERIT_Y       0x0040U
#define SCENE_FLAG_INHERIT_MASK    0x0060U
#define SCENE_FLAG_DIRTY_EVAL      0x2000U
#define SCENE_FLAG_HAS_LOCAL_MTX   0x8000U

#define CAM_OFFSET_DX_EPSILON      0.813999951f
#define CAM_WORLD_DX_EPSILON       0.447209984f
#define ANGLE_QUARTER_TURN         0x4000
#define PI_F32                     3.14159265358979323846f

static s16 get_active_mtx_index(void) {
    s16 indices[2];

    memcpy(indices, &gWorkMem_0414, sizeof(indices));
    return indices[0];
}

static CvlSceneObj *find_non_passthrough_attach(CvlSceneObj *attach) {
    while (attach != NULL && (attach->kind_flags & SCENE_KIND_PASSTHROUGH)) {
        attach = attach->attach_node;
    }
    return attach;
}

static CvlSceneObj *find_target_ancestor(CvlSceneObj *parent) {
    while (parent != NULL && !(parent->kind_flags & SCENE_KIND_TARGET_SRC)) {
        parent = parent->parent;
    }
    return parent;
}

static void copy_parent_angles(CvlSceneObj *node, CvlSceneObj *ancestor) {
    if (node->flags & SCENE_FLAG_INHERIT_Y) {
        node->primary_s16.y = ancestor->secondary_s16.y;
    }
    if (node->flags & SCENE_FLAG_INHERIT_X) {
        node->primary_s16.x = ancestor->secondary_s16.x;
    }
}

static void apply_inherited_local_transform(CvlSceneObj *node, CvlSceneObj *ancestor) {
    Vec3f derived_scale = node->scale;
    Vec3f derived_pos = node->pos;

    CoreObj_Math_0090(&node->mtx, &derived_scale, &derived_pos);
    copy_parent_angles(node, ancestor);
    CoreObj_Math_0086(&node->mtx, &node->primary_s16, &derived_scale, &derived_pos);
}

static s16 calc_binary_atan2(f32 y, f32 x) {
    /* CoreObj_Math_0112 returns s16 in the binary, though game_api.h declares it void. */
    CoreObj_Math_0112(y, x);
    return (s16)(atan2f(y, x) * (32768.0f / PI_F32));
}

static void unpack_node_color_step(
    void *node_ptr,
    s32 mask,
    void *cursor_ptr,
    s32 use_secondary,
    s32 always_advance
) {
    CvlSceneObj *node = node_ptr;
    u32 **cursor = cursor_ptr;
    s32 matched = (mask == 0) || ((node->flags & (u32)mask) != 0U);

    if (matched) {
        if (cursor != NULL && *cursor != NULL) {
            void *dst = use_secondary ? &node->secondary_s16 : &node->primary_s16;

            Color_UnpackRgba5551ToRgb16(dst, *cursor);
            if (!always_advance) {
                (*cursor)++;
            }
        }
    }
    if (always_advance && cursor != NULL) {
        (*cursor)++;
    }
}

static void traverse_with_mask_and_cursor(void *root, s32 mask, void *callback) {
    void *mask_arg = NULL;
    u32 *cursor = NULL;

    /* Note: game_api.h omits the 3rd u32 *color_list parameter on these traversal wrappers. */
    memcpy(&mask_arg, &mask, sizeof(mask));
    CoreMath_Leaf_0102(root, callback, mask_arg, &cursor);
}

static void copy_node_vec_step(void *node_ptr, s32 mask, s32 reverse) {
    CvlSceneObj *node = node_ptr;

    if (mask == 0 || (node->flags & (u32)mask) != 0U) {
        if (reverse) {
            CoreMath_Leaf_0103(&node->secondary_s16, &node->primary_s16);
        } else {
            CoreMath_Leaf_0103(&node->primary_s16, &node->secondary_s16);
        }
    }
}

static void lerp_node_vec_step(void *node_ptr, s32 mask, void *t_ptr, s32 reverse) {
    CvlSceneObj *node = node_ptr;
    f32 *t = t_ptr;

    if (mask == 0 || (node->flags & (u32)mask) != 0U) {
        if (reverse) {
            CoreMath_Math_0104(&node->secondary_s16, *t, &node->secondary_s16, &node->primary_s16);
        } else {
            CoreMath_Math_0104(&node->primary_s16, *t, &node->primary_s16, &node->secondary_s16);
        }
    }
}

static void traverse_with_mask_and_blend(void *root, s32 mask, void *callback) {
    void *mask_arg = NULL;
    f32 blend_t = 0.0f;

    /* Note: game_api.h omits the 3rd f32 blend_t parameter on these traversal wrappers. */
    memcpy(&mask_arg, &mask, sizeof(mask));
    CoreMath_Leaf_0102(root, callback, mask_arg, &blend_t);
}

void CoreMath_Step_0098(void *node_ptr) {
    CvlSceneObj *node = node_ptr;
    u16 flags = node->flags;
    CvlSceneObj *attach;
    CvlSceneObj *ancestor;

    if (flags & SCENE_FLAG_DIRTY_EVAL) {
        if ((node->kind_flags & SCENE_KIND_ALL_EVAL) != 0) {
            return;
        }
        if ((flags & SCENE_FLAG_INHERIT_MASK) == 0U) {
            return;
        }
        if (flags & SCENE_FLAG_HAS_LOCAL_MTX) {
            ancestor = find_target_ancestor(node->parent);
            if (ancestor != NULL) {
                apply_inherited_local_transform(node, ancestor);
            }
            CoreMath_Leaf_0100(&node->mtx, node->mtx_buffers[get_active_mtx_index()]);
            return;
        }
        ancestor = find_target_ancestor(node->parent);
        if (ancestor != NULL) {
            copy_parent_angles(node, ancestor);
        }
        CoreObj_Math_0086(gWorkMem_0415, &node->primary_s16, &node->scale, &node->pos);
        CoreMath_Leaf_0100(gWorkMem_0415, node->mtx_buffers[get_active_mtx_index()]);
        return;
    }

    flags |= SCENE_FLAG_DIRTY_EVAL;
    node->flags = flags;

    if (flags & SCENE_FLAG_HAS_LOCAL_MTX) {
        if ((node->kind_flags & SCENE_KIND_CAMERA_MASK) != 0) {
            CoreMath_Math_0101(node);
            return;
        }
        if ((node->kind_flags & SCENE_KIND_PASSTHROUGH) != 0) {
            if (node->attach_node != NULL) {
                CoreMath_Step_0098(node->attach_node);
            }
            return;
        }

        CoreObj_Math_0086(&node->mtx, &node->primary_s16, &node->scale, &node->pos);
        attach = find_non_passthrough_attach(node->attach_node);
        if (attach != NULL) {
            CoreMath_Step_0098(attach);
            CoreMath_Leaf_0099(&node->mtx, &attach->mtx, &node->mtx);
        }
        if (node->flags & SCENE_FLAG_INHERIT_MASK) {
            ancestor = find_target_ancestor(node->parent);
            if (ancestor != NULL) {
                apply_inherited_local_transform(node, ancestor);
            }
        }
        CoreMath_Leaf_0100(&node->mtx, node->mtx_buffers[get_active_mtx_index()]);
        return;
    }

    if (flags & SCENE_FLAG_INHERIT_MASK) {
        ancestor = find_target_ancestor(node->parent);
        if (ancestor != NULL) {
            copy_parent_angles(node, ancestor);
        }
    }
    CoreObj_Math_0086(gWorkMem_0415, &node->primary_s16, &node->scale, &node->pos);
    CoreMath_Leaf_0100(gWorkMem_0415, node->mtx_buffers[get_active_mtx_index()]);
}

void CoreMath_Leaf_0099(void *lhs_ptr, void *rhs_ptr, void *dst_ptr) {
    const CvlMtx4f *lhs = lhs_ptr;
    const CvlMtx4f *rhs = rhs_ptr;
    CvlMtx4f *dst = dst_ptr;
    CvlMtx4f result;
    s32 row;
    s32 col;

    for (row = 3; row >= 0; row--) {
        for (col = 3; col >= 0; col--) {
            result.m[row][col] =
                (lhs->m[row][0] * rhs->m[0][col]) +
                (lhs->m[row][1] * rhs->m[1][col]) +
                (lhs->m[row][2] * rhs->m[2][col]) +
                (lhs->m[row][3] * rhs->m[3][col]);
        }
    }
    *dst = result;
}

void CoreMath_Leaf_0100(void *src_ptr, void *dst_ptr) {
    const CvlMtx4f *src = src_ptr;
    CvlRspMtx *dst = dst_ptr;
    s32 row;
    s32 pair;
    s32 out_idx = 0;

    for (row = 0; row < 4; row++) {
        for (pair = 0; pair < 2; pair++) {
            s32 col = pair * 2;
            s32 fixed_hi = (s32)(src->m[row][col] * 65536.0f);
            s32 fixed_lo = (s32)(src->m[row][col + 1] * 65536.0f);

            dst->int_parts[out_idx] =
                ((u32)fixed_hi & 0xFFFF0000U) | (((u32)fixed_lo >> 16) & 0xFFFFU);
            dst->frac_parts[out_idx] =
                (((u32)fixed_hi << 16) & 0xFFFF0000U) | ((u32)fixed_lo & 0xFFFFU);
            out_idx++;
        }
    }
}

void CoreMath_Math_0101(void *node_ptr) {
    CvlSceneObj *node = node_ptr;
    CvlProjParams *proj = node->proj_params;
    CvlMtx4f proj_mtx;
    CvlSceneObj *attach;
    f32 eye_x;
    f32 eye_y;
    f32 eye_z;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 horiz_dist;
    f32 abs_val;
    void *sdk_lookat_raw = __osSdkHelper_139;
    void (*sdk_lookat)(void *, f32, f32, f32, f32, f32, f32, f32, f32, f32) = sdk_lookat_raw;

    if (node->kind_flags & SCENE_KIND_ORTHO_PROJ) {
        void *sdk_ortho_raw = __osSdkHelper_123;
        void (*sdk_ortho)(void *, f32, f32, f32, f32, f32, f32, f32) = sdk_ortho_raw;

        sdk_ortho(
            &proj_mtx,
            proj->values[0],
            proj->values[1],
            proj->values[2],
            proj->values[3],
            proj->values[4],
            proj->values[5],
            proj->values[6]
        );
    } else {
        void *sdk_persp_raw = __osSdkHelper_002;
        void (*sdk_persp)(void *, void *, f32, f32, f32, f32, f32) = sdk_persp_raw;

        sdk_persp(
            &proj_mtx,
            node->persp_norm,
            proj->values[0],
            proj->values[1],
            proj->values[2],
            proj->values[3],
            proj->values[4]
        );
    }

    CoreObj_Math_0084(&node->mtx, &node->primary_s16, &node->scale);
    attach = find_non_passthrough_attach(node->attach_node);
    if (attach != NULL) {
        CoreMath_Step_0098(attach);
        CoreMath_Leaf_0099(&node->mtx, &attach->mtx, &node->mtx);
    }

    if (node->flags & SCENE_FLAG_INHERIT_MASK) {
        void *active_cam = NULL;

        eye_x = node->mtx.m[3][0];
        eye_y = node->mtx.m[3][1];
        eye_z = node->mtx.m[3][2];
        dx = node->pos.x - eye_x;
        dy = node->pos.y - eye_y;
        dz = node->pos.z - eye_z;
        if (dx == 0.0f) {
            node->pos.x += CAM_OFFSET_DX_EPSILON;
        }
        sdk_lookat(
            gWorkMem_0415,
            eye_x,
            eye_y,
            eye_z,
            node->pos.x,
            node->pos.y,
            node->pos.z,
            0.0f,
            1.0f,
            0.0f
        );
        memcpy(&active_cam, gStaticData_1622, sizeof(active_cam));
        if (node == active_cam) {
            CoreObj_Leaf_0011(gWorkMem_0415, gWorkMem_0492, sizeof(CvlMtx4f));
        }

        horiz_dist = sqrtf((dx * dx) + (dz * dz));
        node->secondary_s16.x = calc_binary_atan2(dy, horiz_dist);
        abs_val = (gGameState.state_field_0110 < 0.0f)
            ? -gGameState.state_field_0110
            : gGameState.state_field_0110;
        node->secondary_s16.y = calc_binary_atan2(abs_val, gGameState.state_field_00F0);
    } else {
        Vec3f origin;
        f32 m22 = 0.0f;
        f32 m02 = 0.0f;

        memcpy(&origin, gStaticData_0013, sizeof(origin));
        CoreObj_Math_0081(&origin, &node->mtx, gWorkMem_0415);
        eye_x = node->mtx.m[3][0];
        eye_y = node->mtx.m[3][1];
        eye_z = node->mtx.m[3][2];
        dx = gGameState.state_field_0118 - eye_x;
        dy = gGameState.state_field_011C - eye_y;
        dz = gGameState.state_field_0120 - eye_z;
        if (dx == 0.0f) {
            gGameState.state_field_0118 += CAM_WORLD_DX_EPSILON;
        }
        sdk_lookat(
            gWorkMem_0415,
            eye_x,
            eye_y,
            eye_z,
            gGameState.state_field_0118,
            gGameState.state_field_011C,
            gGameState.state_field_0120,
            0.0f,
            1.0f,
            0.0f
        );

        horiz_dist = sqrtf((dx * dx) + (dz * dz));
        node->secondary_s16.x = calc_binary_atan2(dy, horiz_dist);
        memcpy(&m22, &gWorkMem_0417, sizeof(m22));
        memcpy(&m02, &gWorkMem_0416, sizeof(m02));
        abs_val = (m22 < 0.0f) ? -m22 : m22;
        node->secondary_s16.y = calc_binary_atan2(abs_val, m02);
    }

    if (dz < 0.0f) {
        node->secondary_s16.y = -node->secondary_s16.y;
    }
    node->secondary_s16.z = 0;
    node->secondary_s16.y += ANGLE_QUARTER_TURN;
    CoreMath_Leaf_0099(gWorkMem_0415, &proj_mtx, gWorkMem_0415);
    CoreMath_Leaf_0100(gWorkMem_0415, node->mtx_buffers[get_active_mtx_index()]);
}

void CoreMath_Leaf_0102(void *root_ptr, void *callback_ptr, void *user_arg0, void *user_arg1) {
    CvlSceneObj *root = root_ptr;
    CvlSceneObj *node = root;
    void (*callback)(void *, void *, void *) = callback_ptr;

    while (node != NULL) {
        if (!(node->kind_flags & SCENE_KIND_SKIP_TRAVERSE)) {
            callback(node, user_arg0, user_arg1);
        }
        if (node->first_child != NULL) {
            node = node->first_child;
            continue;
        }
        while (node != root) {
            if (node->next_sibling != NULL) {
                node = node->next_sibling;
                break;
            }
            node = node->parent;
            if (node == NULL) {
                return;
            }
        }
        if (node == root) {
            return;
        }
    }
}

void * Color_UnpackRgba5551ToRgb16(void *dst_ptr, void *src_ptr) {
    CvlRgb16 *dst = dst_ptr;
    const u32 *src = src_ptr;
    u32 packed = *src;

    dst->red = (u16)((packed >> 16) & 0xFFC0U);
    dst->green = (u16)((packed >> 6) & 0xFFE0U);
    dst->blue = (u16)(packed << 5);
    return dst;
}

void * CoreMath_Leaf_0103(void *dst_ptr, void *src_ptr) {
    Vec3s *dst = dst_ptr;
    const Vec3s *src = src_ptr;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    return dst;
}

void CoreMath_Math_0104(void *dst_ptr, f32 t, void *a_ptr, void *b_ptr) {
    Vec3s *dst = dst_ptr;
    const Vec3s *a = a_ptr;
    Vec3s unwrapped;

    CoreMath_Leaf_0151(&unwrapped, a_ptr, b_ptr);
    dst->x = (s16)(((f32)(s16)(unwrapped.x - a->x) * t) + (f32)a->x);
    dst->y = (s16)(((f32)(s16)(unwrapped.y - a->y) * t) + (f32)a->y);
    dst->z = (s16)(((f32)(s16)(unwrapped.z - a->z) * t) + (f32)a->z);
}

void * CoreMath_Step_0105(void *dst_ptr, f32 t, void *packed_a, void *packed_b) {
    Vec3s target_vec;

    Color_UnpackRgba5551ToRgb16(dst_ptr, packed_a);
    CoreMath_Math_0104(dst_ptr, t, dst_ptr, Color_UnpackRgba5551ToRgb16(&target_vec, packed_b));
    return dst_ptr;
}

void CoreMath_Step_0106(void *node_ptr, s32 mask, void *cursor_ptr) {
    unpack_node_color_step(node_ptr, mask, cursor_ptr, FALSE, FALSE);
}

void CoreMath_Leaf_0107(void *root_ptr, s32 mask) {
    traverse_with_mask_and_cursor(root_ptr, mask, CoreMath_Step_0106);
}

void CoreMath_Step_0108(void *node_ptr, s32 mask, void *cursor_ptr) {
    unpack_node_color_step(node_ptr, mask, cursor_ptr, TRUE, FALSE);
}

void CoreMath_Leaf_0109(void *root_ptr, s32 mask) {
    traverse_with_mask_and_cursor(root_ptr, mask, CoreMath_Step_0108);
}

void CoreMath_Step_0110(void *node_ptr, s32 mask, void *cursor_ptr) {
    unpack_node_color_step(node_ptr, mask, cursor_ptr, FALSE, TRUE);
}

void CoreMath_Leaf_0111(void *root_ptr, s32 mask) {
    traverse_with_mask_and_cursor(root_ptr, mask, CoreMath_Step_0110);
}

void CoreMath_Step_0112(void *node_ptr, s32 mask, void *cursor_ptr) {
    unpack_node_color_step(node_ptr, mask, cursor_ptr, TRUE, TRUE);
}

void CoreMath_Leaf_0113(void *root_ptr, s32 mask) {
    traverse_with_mask_and_cursor(root_ptr, mask, CoreMath_Step_0112);
}

void CoreMath_Step_0114(void *node_ptr, s32 mask, s32 unused) {
    (void)unused;
    copy_node_vec_step(node_ptr, mask, FALSE);
}

void CoreMath_Leaf_0115(void *root_ptr) {
    /* Note: game_api.h omits the 2nd s32 mask parameter on CoreMath_Leaf_0115. */
    CoreMath_Leaf_0102(root_ptr, CoreMath_Step_0114, NULL, NULL);
}

void CoreMath_Step_0116(void *node_ptr, s32 mask, s32 unused) {
    (void)unused;
    copy_node_vec_step(node_ptr, mask, TRUE);
}

void CoreMath_Leaf_0117(void *root_ptr) {
    /* Note: game_api.h omits the 2nd s32 mask parameter on CoreMath_Leaf_0117. */
    CoreMath_Leaf_0102(root_ptr, CoreMath_Step_0116, NULL, NULL);
}

void CoreMath_Step_0118(void *node_ptr, s32 mask, void *t_ptr) {
    lerp_node_vec_step(node_ptr, mask, t_ptr, FALSE);
}

void CoreMath_Leaf_0119(void *root_ptr, s32 mask) {
    traverse_with_mask_and_blend(root_ptr, mask, CoreMath_Step_0118);
}

void CoreMath_Step_0120(void *node_ptr, s32 mask, void *t_ptr) {
    lerp_node_vec_step(node_ptr, mask, t_ptr, TRUE);
}

void CoreMath_Leaf_0121(void *root_ptr, s32 mask) {
    traverse_with_mask_and_blend(root_ptr, mask, CoreMath_Step_0120);
}

void CoreMath_Step_0122(void *node_ptr, s32 mask, void *t_ptr) {
    CvlSceneObj *node = node_ptr;
    f32 *t = t_ptr;

    if (mask == 0 || (node->flags & (u32)mask) != 0U) {
        u32 *cursor = NULL;
        Vec3s target_vec;

        memcpy(&cursor, gWorkMem_0032, sizeof(cursor));
        Color_UnpackRgba5551ToRgb16(&target_vec, cursor);
        CoreMath_Math_0104(&node->primary_s16, *t, &node->primary_s16, &target_vec);
        cursor++;
        memcpy(gWorkMem_0032, &cursor, sizeof(cursor));
    }
}
