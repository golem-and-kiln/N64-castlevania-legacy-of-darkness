/* Vector interpolation, Euler angle canonicalization, and keyframe traversal helpers. */

#include "game_api.h"
#include "core/math_and_lists_eta.h"

static s16 abs_s16_diff(s16 a, s16 b) {
    s16 diff = a - b;
    return (diff < 0) ? (s16)(-diff) : diff;
}

static u32 manhattan_vec3s(const Vec3s *a, const Vec3s *b) {
    u32 dx = (u16)abs_s16_diff(a->x, b->x);
    u32 dy = (u16)abs_s16_diff(a->y, b->y);
    u32 dz = (u16)abs_s16_diff(a->z, b->z);
    return dx + dy + dz;
}

void CoreMath_Step_0149(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    union {
        u32 bits;
        f32 value;
    } alpha_conv;
    void *work_first_raw = gWorkMem_0032;
    void *work_second_raw = gWorkMem_0033;
    u32 **first_cursor = work_first_raw;
    u32 **second_cursor = work_second_raw;
    u32 decoded_buf[2];
    void *decoded_rot;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        alpha_conv.bits = gWorkMem_0030;
        decoded_rot = CoreMath_Step_0105(decoded_buf, alpha_conv.value, *first_cursor, *second_cursor);
        CoreMath_Math_0104(&node->vec_62, *alpha, &node->vec_62, decoded_rot);
    }
    *first_cursor += 1;
    *second_cursor += 1;
}

void CoreMath_Math_0150(void *root_node, void *mask_ptr, f32 alpha) {
    /* Note: canonical prototype omits the leading animation context pointer. */
    union {
        u32 bits;
        f32 value;
    } alpha_conv;

    alpha_conv.value = CoreMath_Leaf_0138(NULL, gWorkMem_0032, gWorkMem_0033);
    gWorkMem_0030 = alpha_conv.bits;
    CoreMath_Leaf_0102(root_node, CoreMath_Step_0149, mask_ptr, &alpha);
}

void CoreMath_Leaf_0151(void *out_ptr, void *ref_ptr, void *src_ptr) {
    Vec3s *out = out_ptr;
    const Vec3s *ref = ref_ptr;
    const Vec3s *src = src_ptr;
    u32 direct_dist;
    u32 flipped_dist;

    direct_dist = manhattan_vec3s(src, ref);
    out->x = src->x + CVL_ANGLE_HALF_TURN;
    out->y = CVL_ANGLE_HALF_TURN - src->y;
    out->z = src->z + CVL_ANGLE_HALF_TURN;
    flipped_dist = manhattan_vec3s(out, ref);

    if (direct_dist < flipped_dist) {
        out->x = src->x;
        out->y = src->y;
        out->z = src->z;
    }
}

void * CoreMath_Leaf_0152(void *out_ptr, void *src_ptr) {
    Vec3f *out = out_ptr;
    const Vec3s *src = src_ptr;

    out->x = (f32)src->x / CVL_SCALE_DIVISOR;
    out->y = (f32)src->y / CVL_SCALE_DIVISOR;
    out->z = (f32)src->z / CVL_SCALE_DIVISOR;
    return out_ptr;
}

void * CoreMath_Leaf_0153(void *dst_ptr, void *src_ptr) {
    Vec3f *dst = dst_ptr;
    const Vec3f *src = src_ptr;

    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
    return dst_ptr;
}

void * CoreMath_Leaf_0154(void *out_ptr, f32 alpha, void *a_ptr, void *b_ptr) {
    Vec3f *out = out_ptr;
    const Vec3f *a = a_ptr;
    const Vec3f *b = b_ptr;
    f32 ax = a->x;
    f32 ay = a->y;
    f32 az = a->z;

    out->x = ((b->x - ax) * alpha) + ax;
    out->y = ((b->y - ay) * alpha) + ay;
    out->z = ((b->z - az) * alpha) + az;
    return out_ptr;
}

void * CoreMath_Step_0155(void *out_ptr, f32 alpha, void *a_src, void *b_src) {
    Vec3f scaled_vec;

    CoreMath_Leaf_0152(out_ptr, a_src);
    CoreMath_Leaf_0154(out_ptr, alpha, out_ptr, CoreMath_Leaf_0152(&scaled_vec, b_src));
    return out_ptr;
}

void CoreMath_Step_0156(void *node_ptr, s32 mask, void *cursor_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    CvlAnimKeyframe **cursor = cursor_ptr;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Leaf_0152(&node->vec_50, *cursor);
        *cursor += 1;
    }
}

void CoreMath_Leaf_0157(void *mask_ptr, s32 keyframe_ptr_val) {
    /* Note: canonical prototype omits the leading root node pointer. */
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0156, mask_ptr, &keyframe_ptr_val);
}

void CoreMath_Step_0158(void *node_ptr, s32 mask, void *cursor_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    CvlAnimKeyframe **cursor = cursor_ptr;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Leaf_0152(&node->vec_50, *cursor);
    }
    *cursor += 1;
}

void CoreMath_Leaf_0159(void *mask_ptr, s32 keyframe_ptr_val) {
    /* Note: canonical prototype omits the leading root node pointer. */
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0158, mask_ptr, &keyframe_ptr_val);
}

void CoreMath_Step_0160(s32 node_addr, f32 alpha, void *src_ptr) {
    union {
        s32 addr;
        CvlPoseTargetNode *node;
    } conv = { 0 };
    Vec3f scaled_vec;
    Vec3f *target;

    conv.addr = node_addr;
    target = &conv.node->vec_50;
    CoreMath_Leaf_0154(target, alpha, target, CoreMath_Leaf_0152(&scaled_vec, src_ptr));
}

void CoreMath_Step_0161(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;
    Vec3f scaled_vec;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Leaf_0154(&node->vec_50, *alpha, &node->vec_50, CoreMath_Leaf_0152(&scaled_vec, cursors->first));
        cursors->first += 1;
    }
}

void CoreMath_Leaf_0162(void *mask_ptr, s32 alpha_bits, void *keyframes_ptr) {
    /* Note: canonical prototype omits the leading root node pointer. */
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    cursors->first = keyframes_ptr;
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0161, mask_ptr, &alpha_bits);
}

void CoreMath_Step_0163(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;
    Vec3f scaled_vec;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Leaf_0154(&node->vec_50, *alpha, &node->vec_50, CoreMath_Leaf_0152(&scaled_vec, cursors->first));
    }
    cursors->first += 1;
}

void CoreMath_Leaf_0164(void *mask_ptr, s32 alpha_bits, void *keyframes_ptr) {
    /* Note: canonical prototype omits the leading root node pointer. */
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    cursors->first = keyframes_ptr;
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0163, mask_ptr, &alpha_bits);
}

void CoreMath_Step_0165(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Step_0155(&node->vec_50, *alpha, cursors->first, cursors->second);
        cursors->first += 1;
        cursors->second += 1;
    }
}

void CoreMath_Leaf_0166(void *mask_ptr, s32 alpha_bits, void *first_kf, void *second_kf) {
    /* Note: canonical prototype omits the leading root node pointer. */
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    cursors->first = first_kf;
    cursors->second = second_kf;
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0165, mask_ptr, &alpha_bits);
}

void CoreMath_Step_0167(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        CoreMath_Step_0155(&node->vec_50, *alpha, cursors->first, cursors->second);
    }
    cursors->first += 1;
    cursors->second += 1;
}

void CoreMath_Leaf_0168(void *mask_ptr, s32 alpha_bits, void *first_kf, void *second_kf) {
    /* Note: canonical prototype omits the leading root node pointer. */
    void *work_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_raw;

    cursors->first = first_kf;
    cursors->second = second_kf;
    CoreMath_Leaf_0102(NULL, CoreMath_Step_0167, mask_ptr, &alpha_bits);
}

f32 CoreMath_Leaf_0169(void *track_ptr, void *first_out_ptr, void *second_out_ptr) {
    CvlAnimTrackState *track = track_ptr;
    CvlAnimKeyframe **first_out = first_out_ptr;
    CvlAnimKeyframe **second_out = second_out_ptr;
    f32 progress = (f32)track->frame_timer / (f32)track->frame_duration;
    CvlAnimKeyframe *kf = &track->keyframes[track->keyframe_index];

    *first_out = kf;
    if ((kf->flags & CVL_KEYFRAME_FLAG_LOOP) != 0U) {
        *second_out = track->keyframes;
    } else {
        *second_out = kf + 1;
    }
    return progress;
}

void CoreMath_Step_0170(s32 node_addr) {
    /* Note: canonical prototype omits the leading animation track parameter. */
    union {
        s32 addr;
        CvlPoseTargetNode *node;
    } conv = { 0 };
    void *first_kf = NULL;
    void *second_kf = NULL;
    f32 progress = CoreMath_Leaf_0169(NULL, &first_kf, &second_kf);

    conv.addr = node_addr;
    CoreMath_Step_0155(&conv.node->vec_50, progress, first_kf, second_kf);
}

void CoreMath_Step_0171(void *mask_ptr, s32 unused_param) {
    /* Note: canonical prototype omits the leading animation track parameter. */
    union {
        f32 f;
        s32 i;
    } alpha_bits;
    void *first_kf = NULL;
    void *second_kf = NULL;

    (void)unused_param;
    alpha_bits.f = CoreMath_Leaf_0169(NULL, &first_kf, &second_kf);
    CoreMath_Leaf_0166(mask_ptr, alpha_bits.i, first_kf, second_kf);
}

void CoreMath_Step_0172(void *mask_ptr, s32 unused_param) {
    /* Note: canonical prototype omits the leading animation track parameter. */
    union {
        f32 f;
        s32 i;
    } alpha_bits;
    void *first_kf = NULL;
    void *second_kf = NULL;

    (void)unused_param;
    alpha_bits.f = CoreMath_Leaf_0169(NULL, &first_kf, &second_kf);
    CoreMath_Leaf_0168(mask_ptr, alpha_bits.i, first_kf, second_kf);
}

void CoreMath_Step_0173(s32 node_addr, f32 blend_alpha) {
    /* Note: canonical prototype omits the leading animation track parameter. */
    union {
        s32 addr;
        CvlPoseTargetNode *node;
    } conv = { 0 };
    Vec3f blended_vec;
    void *first_kf = NULL;
    void *second_kf = NULL;
    f32 track_alpha = CoreMath_Leaf_0169(NULL, &first_kf, &second_kf);
    Vec3f *target;

    conv.addr = node_addr;
    target = &conv.node->vec_50;
    CoreMath_Leaf_0154(target, blend_alpha, target, CoreMath_Step_0155(&blended_vec, track_alpha, first_kf, second_kf));
}

void CoreMath_Step_0174(void *node_ptr, s32 mask, void *alpha_ptr) {
    CvlPoseTargetNode *node = node_ptr;
    f32 *alpha = alpha_ptr;
    union {
        u32 bits;
        f32 value;
    } alpha_conv;
    void *work_cursors_raw = gWorkMem_0031;
    CvlKeyframeCursorPair *cursors = work_cursors_raw;
    Vec3f blended_vec;

    if ((mask == 0) || ((node->flags & mask) != 0)) {
        alpha_conv.bits = gWorkMem_0030;
        CoreMath_Leaf_0154(&node->vec_50, *alpha, &node->vec_50,
                           CoreMath_Step_0155(&blended_vec, alpha_conv.value, cursors->first, cursors->second));
        cursors->first += 1;
        cursors->second += 1;
    }
}
