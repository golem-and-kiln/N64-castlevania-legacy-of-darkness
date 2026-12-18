/* 3D vector math, interpolation, LookAt setup, and archive subsystem step handlers. */

#include "game_api.h"
#include "boot/archive_and_memory_delta.h"

static f32 Archive_SqrtF(f32 value) {
    f32 guess;
    s32 iter;

    if (value <= 0.0f) {
        return 0.0f;
    }
    guess = (value > 1.0f) ? (value * 0.5f) : 1.0f;
    for (iter = 0; iter < 16; iter++) {
        guess = 0.5f * (guess + (value / guess));
    }
    return guess;
}

static void Archive_BuildAxisAngleMtx(ArchiveMtx4f *mtx, s32 angle, const ArchiveVec3f *axis) {
    f32 len = Archive_SqrtF((axis->x * axis->x) + (axis->y * axis->y) + (axis->z * axis->z));
    f32 ux;
    f32 uy;
    f32 uz;
    f32 s;
    f32 c;
    f32 one_minus_c;
    f32 xy_t;
    f32 yz_t;
    f32 zx_t;

    mtx->m[0][3] = 0.0f;
    mtx->m[1][3] = 0.0f;
    mtx->m[2][3] = 0.0f;
    mtx->m[3][0] = 0.0f;
    mtx->m[3][1] = 0.0f;
    mtx->m[3][2] = 0.0f;
    mtx->m[3][3] = 1.0f;

    if (len == 0.0f) {
        mtx->m[0][0] = 1.0f;
        mtx->m[0][1] = 0.0f;
        mtx->m[0][2] = 0.0f;
        mtx->m[1][0] = 0.0f;
        mtx->m[1][1] = 1.0f;
        mtx->m[1][2] = 0.0f;
        mtx->m[2][0] = 0.0f;
        mtx->m[2][1] = 0.0f;
        mtx->m[2][2] = 1.0f;
        return;
    }

    ux = axis->x / len;
    uy = axis->y / len;
    uz = axis->z / len;
    s = (f32)sins((u16)angle) / gStaticData_0565;
    c = (f32)coss((u16)angle) / gStaticData_0564;
    one_minus_c = 1.0f - c;
    xy_t = ux * uy * one_minus_c;
    yz_t = uy * uz * one_minus_c;
    zx_t = uz * ux * one_minus_c;

    mtx->m[0][0] = (ux * ux) + (c * (1.0f - (ux * ux)));
    mtx->m[0][1] = xy_t + (uz * s);
    mtx->m[0][2] = zx_t - (uy * s);

    mtx->m[1][0] = xy_t - (uz * s);
    mtx->m[1][1] = (uy * uy) + (c * (1.0f - (uy * uy)));
    mtx->m[1][2] = yz_t + (ux * s);

    mtx->m[2][0] = zx_t + (uy * s);
    mtx->m[2][1] = yz_t - (ux * s);
    mtx->m[2][2] = (uz * uz) + (c * (1.0f - (uz * uz)));
}

static s8 Archive_ClampLookAtAxis(f32 value) {
    f64 scaled = (f64)value * 128.0;
    f64 clamped = (scaled < 127.0) ? scaled : 127.0;

    return (s8)(s32)clamped;
}

s32 Archive_Math_0105(void *vec_a, void *vec_b) {
    f32 dot_ab = Archive_Leaf_0103(vec_a, vec_b);
    f32 mag_a = Archive_Math_0093(vec_a);
    f32 mag_b = Archive_Math_0093(vec_b);

    return (s32)Archive_Math_0090(dot_ab / (mag_a * mag_b));
}

void Archive_Leaf_0106(void *vec, f32 x, f32 y, f32 z) {
    ArchiveVec3f *out = vec;

    out->x = x;
    out->y = y;
    out->z = z;
}

void Archive_Step_0107(void *vec) {
    Archive_Leaf_0099(vec, vec, 1.0f);
}

void Archive_Math_0108(void *dst, void *src_a, void *src_b, f32 weight) {
    ArchiveVec3f scaled_a;
    ArchiveVec3f scaled_b;

    Archive_Leaf_0099(&scaled_a, src_a, 1.0f - weight);
    Archive_Leaf_0099(&scaled_b, src_b, weight);
    Archive_Leaf_0095(dst, &scaled_a, &scaled_b);
}

void Archive_Math_0109(void *dst, void *vec_a, void *vec_b) {
    ArchiveVec3f proj_scaled;
    f32 dot_ab = Archive_Leaf_0103(vec_a, vec_b);
    f32 dot_bb = Archive_Leaf_0103(vec_b, vec_b);

    Archive_Leaf_0099(&proj_scaled, vec_b, (dot_ab / dot_bb) * 2.0f);
    Archive_Leaf_0096(dst, vec_a, &proj_scaled);
}

void Archive_Leaf_0110(void *dst, void *vec, void *mtx) {
    ArchiveVec3f *out = dst;
    ArchiveVec3f *in_vec = vec;
    ArchiveMtx4f *in_mtx = mtx;
    f32 vx = in_vec->x;
    f32 vy = in_vec->y;
    f32 vz = in_vec->z;

    out->x = in_mtx->m[3][0] + ((in_mtx->m[0][0] * vx) + (in_mtx->m[1][0] * vy) + (in_mtx->m[2][0] * vz));
    out->y = in_mtx->m[3][1] + ((in_mtx->m[0][1] * vx) + (in_mtx->m[1][1] * vy) + (in_mtx->m[2][1] * vz));
    out->z = in_mtx->m[3][2] + ((in_mtx->m[0][2] * vx) + (in_mtx->m[1][2] * vy) + (in_mtx->m[2][2] * vz));
}

void Archive_Math_0111(void *dst, void *vec, void *axis, s32 angle) {
    ArchiveMtx4f rot_mtx;
    ArchiveVec3f *ax = axis;

    /* __osSdkHelper_006 lacks a prototype in game_api.h; build the axis-angle matrix directly. */
    Archive_BuildAxisAngleMtx(&rot_mtx, angle, ax);
    Archive_Leaf_0110(dst, vec, &rot_mtx);
}

void Archive_Math_0112(void *dst, void *vec_a, void *vec_b) {
    ArchiveVec3f proj;
    f32 dot_ab = Archive_Leaf_0103(vec_a, vec_b);
    f32 dot_bb = Archive_Leaf_0103(vec_b, vec_b);

    Archive_Leaf_0099(&proj, vec_b, dot_ab / dot_bb);
    Archive_Leaf_0096(dst, vec_a, &proj);
}

void Archive_Math_0113(void *dst, void *seg_start, void *seg_end, void *point) {
    ArchiveVec3f seg_delta;
    ArchiveVec3f pt_delta;
    ArchiveVec3f closest;
    f32 len_sq;
    f32 t;

    Archive_Leaf_0096(&seg_delta, seg_end, seg_start);
    Archive_Leaf_0096(&pt_delta, point, seg_start);
    len_sq = Archive_Leaf_0103(&seg_delta, &seg_delta);
    t = len_sq;
    if (len_sq != 0.0f) {
        t = Archive_Leaf_0103(&seg_delta, &pt_delta) / len_sq;
    }
    if (t < 0.0f) {
        Archive_Leaf_0096(dst, seg_start, point);
        return;
    }
    if (t > 1.0f) {
        Archive_Leaf_0096(dst, seg_end, point);
        return;
    }
    Archive_Leaf_0099(&closest, &seg_delta, t);
    Archive_Leaf_0095(&closest, &closest, seg_start);
    Archive_Leaf_0096(dst, &closest, point);
}

f32 Archive_Leaf_0114(f32 value) {
    return (f32)(s32)value;
}

f32 Archive_Leaf_0115(f32 value) {
    f64 offset = (value < 0.0f) ? -0.5 : 0.5;
    f32 shifted = (f32)((f64)value + offset);

    return (f32)(s32)shifted;
}

f32 Archive_Leaf_0116(f32 value) {
    s32 truncated = (s32)value;
    s32 result = truncated;

    if (value != (f32)truncated) {
        s32 step = (value < 0.0f) ? -1 : 1;

        result = truncated + step;
    }
    return (f32)result;
}

f32 Archive_Leaf_0117(f32 value, f32 min_val, f32 max_val) {
    f32 norm = (value - min_val) / (max_val - min_val);

    if (norm < 0.0f) {
        return 0.0f;
    }
    if (norm > 1.0f) {
        return 1.0f;
    }
    return norm;
}

f32 Archive_Leaf_0118(f32 value, f32 min_val, f32 max_val) {
    if (value < min_val) {
        return min_val;
    }
    if (max_val < value) {
        return max_val;
    }
    return value;
}

s32 Archive_Leaf_0119(s32 value, s32 modulus) {
    s32 rem;

    if (modulus < 0) {
        modulus = -modulus;
    }
    if (value < 0) {
        rem = -value % modulus;
        if (rem != 0) {
            return modulus - rem;
        }
        return rem;
    }
    rem = value % modulus;
    return rem;
}

void Archive_Math_0120(void *lookat_ptr, f32 eye_x, s32 eye_y_bits, f32 eye_z, f32 at_x, f32 at_y, f32 at_z, f32 up_x, f32 up_y, f32 up_z) {
    union {
        s32 bits;
        f32 val;
    } eye_y_conv;
    ArchiveLookAt *lookat = lookat_ptr;
    ArchiveVec3f eye_a;
    ArchiveVec3f at_a;
    ArchiveVec3f right_a;
    ArchiveVec3f up_a;
    ArchiveVec3f eye_b;
    ArchiveVec3f at_b;
    ArchiveVec3f right_b;
    ArchiveVec3f up_b;
    ArchiveVec3f right_blend;
    ArchiveVec3f up_blend;

    eye_y_conv.bits = eye_y_bits;
    eye_a.x = eye_x;
    eye_a.y = eye_y_conv.val;
    eye_a.z = eye_z;
    at_a.x = at_x;
    at_a.y = at_y;
    at_a.z = at_z;
    up_a.x = up_x;
    up_a.y = up_y;
    up_a.z = up_z;
    Archive_Math_0124(&eye_a, &at_a, &right_a, &up_a);

    if (Archive_Math_0125(&eye_b, &at_b) == 0) {
        eye_b.x = eye_x;
        eye_b.y = eye_y_conv.val;
        eye_b.z = eye_z;
        at_b.x = at_x;
        at_b.y = at_y;
        at_b.z = at_z;
    }
    up_b.x = up_x;
    up_b.y = up_y;
    up_b.z = up_z;
    Archive_Math_0124(&eye_b, &at_b, &right_b, &up_b);

    Archive_Leaf_0122(&right_a, 1.0f - kFloatConst_0001);
    Archive_Leaf_0122(&right_b, kFloatConst_0001);
    Archive_Leaf_0123(&right_a, &right_b, &right_blend);

    Archive_Leaf_0122(&up_a, 1.0f - kFloatConst_0001);
    Archive_Leaf_0122(&up_b, kFloatConst_0001);
    Archive_Leaf_0123(&up_a, &up_b, &up_blend);

    lookat->col0[0] = 0;
    lookat->col0[1] = 0;
    lookat->col0[2] = 0;
    lookat->pad0_03 = 0;
    lookat->colc0[0] = 0;
    lookat->colc0[1] = 0;
    lookat->colc0[2] = 0;
    lookat->pad0_07 = 0;
    lookat->dir0[0] = Archive_ClampLookAtAxis(right_blend.x);
    lookat->dir0[1] = Archive_ClampLookAtAxis(right_blend.y);
    lookat->dir0[2] = Archive_ClampLookAtAxis(right_blend.z);

    lookat->col1[0] = 0;
    lookat->col1[1] = 0x80;
    lookat->col1[2] = 0;
    lookat->pad1_13 = 0;
    lookat->colc1[0] = 0;
    lookat->colc1[1] = 0x80;
    lookat->colc1[2] = 0;
    lookat->pad1_17 = 0;
    lookat->dir1[0] = Archive_ClampLookAtAxis(up_blend.x);
    lookat->dir1[1] = Archive_ClampLookAtAxis(up_blend.y);
    lookat->dir1[2] = Archive_ClampLookAtAxis(up_blend.z);
}

void Archive_Math_0121(void) {
    void *cam_slot_raw = &gStaticData_1622;
    ArchiveCameraData **cam_slot = cam_slot_raw;
    ArchiveCameraData *cam = *cam_slot;
    ArchiveLookAt lookat_out;

    /* Original binary forwarded an implicit LookAt * in $a0; prototype takes void. */
    Archive_Math_0120(&lookat_out, cam->eye_x, cam->eye_y_bits, cam->eye_z,
                      cam->at_x, cam->at_y, cam->at_z, 0.0f, 1.0f, 0.0f);
}

void Archive_Leaf_0122(void *vec, f32 scale) {
    ArchiveVec3f *v = vec;

    v->x *= scale;
    v->y *= scale;
    v->z *= scale;
}

void Archive_Leaf_0123(void *vec_a, void *vec_b, void *dst) {
    ArchiveVec3f *a = vec_a;
    ArchiveVec3f *b = vec_b;
    ArchiveVec3f *out = dst;

    out->x = b->x + a->x;
    out->y = b->y + a->y;
    out->z = b->z + a->z;
}

void Archive_Math_0124(void *eye_ptr, void *at_ptr, void *right_ptr, void *up_ptr) {
    ArchiveVec3f *eye = eye_ptr;
    ArchiveVec3f *at = at_ptr;
    ArchiveVec3f *right = right_ptr;
    ArchiveVec3f *up = up_ptr;
    f32 dx = at->x - eye->x;
    f32 dy = at->y - eye->y;
    f32 dz = at->z - eye->z;
    f32 inv_neg_len = (f32)(-1.0 / (f64)Archive_SqrtF((dx * dx) + (dy * dy) + (dz * dz)));
    f32 fx = dx * inv_neg_len;
    f32 fy = dy * inv_neg_len;
    f32 fz = dz * inv_neg_len;
    f32 inv_right_len;
    f32 inv_up_len;

    right->x = (up->y * fz) - (up->z * fy);
    right->y = (up->z * fx) - (up->x * fz);
    right->z = (up->x * fy) - (up->y * fx);
    inv_right_len = (f32)(1.0 / (f64)Archive_SqrtF(
        (right->z * right->z) + ((right->x * right->x) + (right->y * right->y))));
    right->x *= inv_right_len;
    right->y *= inv_right_len;
    right->z *= inv_right_len;

    up->x = (fy * right->z) - (right->y * fz);
    up->y = (fz * right->x) - (right->z * fx);
    up->z = (fx * right->y) - (right->x * fy);
    inv_up_len = (f32)(1.0 / (f64)Archive_SqrtF(
        (up->z * up->z) + ((up->x * up->x) + (up->y * up->y))));
    up->x *= inv_up_len;
    up->y *= inv_up_len;
    up->z *= inv_up_len;
}

s32 Archive_Math_0125(void *eye_out, void *at_out) {
    void *game_state_raw = &gGameState;
    ArchiveGameStateView *state = game_state_raw;
    ArchiveVec3f *eye = eye_out;
    ArchiveVec3f *at = at_out;
    s32 active = 0;

    if (state->cam_override_active != 0) {
        ArchiveCamOverrideTarget *target = state->cam_override_target;

        eye->x = target->pos_x;
        eye->y = target->pos_y;
        eye->z = target->pos_z;
        at->y = 0.0f;
        at->x = ((f32)coss(target->yaw) / gStaticData_0564) + target->pos_x;
        at->z = target->pos_z - ((f32)sins(target->yaw) / gStaticData_0565);
        active = 1;
    }
    return active;
}

void Archive_Step_0126(void) {
    void *state_raw = &gStaticData_0027;
    ArchiveModuleState *state = state_raw;
    u32 flags = state->flags;

    state->tick_count = state->tick_count + 1;
    if (flags & 1U) {
        Archive_Step_0128();
        flags = state->flags & ~1U;
        state->flags = flags;
    }
    if (flags & 2U) {
        Archive_Step_0129();
        state->flags &= ~2U;
    }
    Archive_Step_0130();
}

void Archive_Leaf_0127(void) {
    void *state_raw = &gStaticData_0027;
    ArchiveModuleState *state = state_raw;

    state->flags |= 2U;
}

void Archive_Step_0128(void) {
    void *state_raw = &gStaticData_0027;
    ArchiveModuleState *state = state_raw;

    Archive_Leaf_0157(0);
    Archive_Leaf_0147(&gStaticData_0040);
    Archive_Leaf_0147(&gStaticData_0041);
    gStaticData_0028 = 0.0f;
    Archive_Leaf_0156(&gStaticData_0566);
    Archive_Leaf_0097(&gStaticData_0033, Archive_Step_0158());
    Archive_Leaf_0097(&gStaticData_0034, &gStaticData_0033);
    Archive_Step_0205();
    state->active_bgm_id = 0;
    state->pending_bgm_id = 0;
    state->bgm_timer = 0;
    state->bgm_mode = 1;
}

void Archive_Step_0129(void) {
    void *state_raw = &gStaticData_0027;
    ArchiveModuleState *state = state_raw;
    ArchiveStatusEntry *entries = Archive_Leaf_0203();
    u32 end_addr = Archive_Leaf_0204();
    u32 start_addr = 0;
    u32 count;
    u32 idx;

    memcpy(&start_addr, &entries, sizeof(start_addr));
    count = (end_addr - start_addr) / (u32)sizeof(ArchiveStatusEntry);
    for (idx = 0; idx < count; idx++) {
        if (StatusRecord_IsActiveBitSet(&entries[idx]) != 0) {
            Archive_Leaf_0197(&entries[idx]);
        }
    }

    state->flags &= ~4U;
    Archive_Leaf_0157(0);
    Archive_Leaf_0236(1);
    Archive_Step_0168(0);
    Archive_Leaf_0156(&gStaticData_0566);
}

void Archive_Step_0130(void) {
    Archive_Step_0133();
    Archive_Step_0132();
    Archive_Step_0131();
    Archive_Leaf_0097(&gStaticData_0034, Archive_Step_0158());
    Boot_Step_0002();
}
