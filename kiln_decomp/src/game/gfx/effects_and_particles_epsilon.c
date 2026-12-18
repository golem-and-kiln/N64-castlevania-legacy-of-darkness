/* Vector, angle, and plane math utilities for graphics and particle effects. */

#include <math.h>
#include "game_api.h"
#include "gfx/effects_and_particles_epsilon.h"

void *GfxVfx_Math_0123(void *vec_ptr, f32 max_len) {
    Vec3f *vec = vec_ptr;
    f32 *components = vec_ptr;
    f32 len_sq = (vec->x * vec->x) + (vec->y * vec->y) + (vec->z * vec->z);
    f32 len;
    s32 i;

    GfxVfx_Math_0134(vec);
    /* GfxVfx_Math_0134 returns f32 length via sqrtf in the binary, though prototyped void in game_api.h. */
    len = sqrtf(len_sq);
    if (max_len < len) {
        GfxVfx_Math_0143(vec);
        for (i = 0; i < 3; i++) {
            components[i] *= max_len;
        }
    }
    return vec;
}

void *GfxVfx_Math_0124(void *vec_ptr, f32 scale) {
    f32 *components = vec_ptr;
    s32 i;

    GfxVfx_Math_0134(vec_ptr);
    GfxVfx_Math_0143(vec_ptr);
    for (i = 0; i < 3; i++) {
        components[i] *= scale;
    }
    return vec_ptr;
}

s16 GfxVfx_Leaf_0125(s16 target, s16 current, s16 step) {
    s32 diff = (s32)target - (s32)current;
    s32 abs_diff = diff & 0xFFFF;
    s32 step_dir = step;
    s32 step_abs = step_dir & 0xFFFF;

    if (abs_diff >= 0x8001) {
        abs_diff = (-abs_diff) & 0xFFFF;
        step_dir = -step_dir;
    }
    if (abs_diff < step_abs) {
        return target;
    }
    return (s16)(current + step_dir);
}

s32 GfxVfx_Leaf_0126(s32 target, s32 current, s32 step) {
    s32 target_angle = target & 0xFFFF;
    s32 current_angle = current & 0xFFFF;
    s16 diff = (s16)(target_angle - current_angle);
    s32 step_dir = step & 0xFFFF;
    s16 step_limit = (s16)step_dir;
    s16 abs_diff = diff;

    if (diff < 0) {
        abs_diff = (s16)(-diff);
        step_dir = (-step_dir) & 0xFFFF;
    }
    if (abs_diff < step_limit) {
        return target_angle;
    }
    return (current_angle + step_dir) & 0xFFFF;
}

s16 GfxVfx_Leaf_0127(s16 angle_a, s16 angle_b) {
    s16 diff = (s16)((s32)angle_a - (s32)angle_b);

    if (diff < 0) {
        diff = (s16)(-diff);
    }
    return diff;
}

s16 GfxVfx_Math_0128(void *pos_a_ptr, void *pos_b_ptr) {
    Vec3f *pos_a = pos_a_ptr;
    Vec3f *pos_b = pos_b_ptr;

    /* CoreObj_Math_0112 returns an s16 angle in the binary, though prototyped void in game_api.h. */
    CoreObj_Math_0112(-(pos_a->z - pos_b->z), pos_a->x - pos_b->x);
    return 0;
}

s16 GfxVfx_Math_0129(void *pos_a_ptr, void *pos_b_ptr) {
    Vec3f *pos_a = pos_a_ptr;
    Vec3f *pos_b = pos_b_ptr;

    /* CoreObj_Math_0112 returns an s16 angle in the binary, though prototyped void in game_api.h. */
    CoreObj_Math_0112(pos_a->y - pos_b->y, -(pos_a->z - pos_b->z));
    return 0;
}

s16 GfxVfx_Math_0130(void *pos_a_ptr, void *pos_b_ptr) {
    Vec3f *pos_a = pos_a_ptr;
    Vec3f *pos_b = pos_b_ptr;

    /* CoreObj_Math_0112 returns an s16 angle in the binary, though prototyped void in game_api.h. */
    CoreObj_Math_0112(pos_a->y - pos_b->y, pos_a->x - pos_b->x);
    return 0;
}

void GfxVfx_Math_0131(void *out_ptr, s16 angle, f32 length) {
    Vec3f *out = out_ptr;
    u16 uangle = (u16)angle;

    out->x = ((f32)coss(uangle) / 32768.0f) * length;
    out->z = -((f32)sins(uangle) / 32768.0f) * length;
}

f32 GfxVfx_Step_0132(void *vec_a_ptr, void *vec_b_ptr) {
    Vec3f diff;

    GfxVfx_Leaf_0136(&diff, vec_a_ptr, vec_b_ptr);
    return GfxVfx_Math_0134(&diff);
}

f32 GfxVfx_Math_0133(void *vec_a_ptr, void *vec_b_ptr) {
    Vec3f *vec_a = vec_a_ptr;
    Vec3f *vec_b = vec_b_ptr;
    f32 dx = vec_a->x - vec_b->x;
    f32 dz = vec_a->z - vec_b->z;

    return sqrtf((dx * dx) + (dz * dz));
}

f32 GfxVfx_Math_0134(void *vec_ptr) {
    Vec3f *vec = vec_ptr;
    f32 x = vec->x;
    f32 y = vec->y;
    f32 z = vec->z;

    return sqrtf((z * z) + ((x * x) + (y * y)));
}

void GfxVfx_Leaf_0135(void *out_ptr, void *vec_a_ptr, void *vec_b_ptr) {
    f32 *out = out_ptr;
    f32 *vec_a = vec_a_ptr;
    f32 *vec_b = vec_b_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = vec_b[i] + vec_a[i];
    }
}

void GfxVfx_Leaf_0136(void *out_ptr, void *vec_a_ptr, void *vec_b_ptr) {
    f32 *out = out_ptr;
    f32 *vec_a = vec_a_ptr;
    f32 *vec_b = vec_b_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = vec_a[i] - vec_b[i];
    }
}

void GfxVfx_Leaf_0137(void *out_ptr, void *src_ptr) {
    f32 *out = out_ptr;
    f32 *src = src_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        out[i] = src[i];
    }
}

void GfxVfx_Leaf_0138(void *vec_ptr) {
    Vec3f *vec = vec_ptr;

    vec->z = 0.0f;
    vec->y = 0.0f;
    vec->x = 0.0f;
}

void *GfxVfx_Math_0139(void *out_ptr, void *in_ptr, s16 angle) {
    Vec3f *out = out_ptr;
    Vec3f *in = in_ptr;
    u16 uangle = (u16)angle;
    f32 sin_val = (f32)sins(uangle) / 32768.0f;
    f32 cos_val = (f32)coss(uangle) / 32768.0f;

    out->x = (in->x * cos_val) - (in->z * sin_val);
    out->z = (in->z * cos_val) + (in->x * sin_val);
    return out;
}

void *GfxVfx_Math_0140(void *out_ptr, void *in_ptr, s16 angle) {
    Vec3f *out = out_ptr;
    Vec3f *in = in_ptr;
    u16 uangle = (u16)angle;
    f32 sin_val = (f32)sins(uangle) / 32768.0f;
    f32 cos_val = (f32)coss(uangle) / 32768.0f;

    out->x = (in->x * cos_val) - (in->y * sin_val);
    out->y = (in->y * cos_val) + (in->x * sin_val);
    return out;
}

f32 GfxVfx_Leaf_0141(void *vec_a_ptr, void *vec_b_ptr) {
    Vec3f *vec_a = vec_a_ptr;
    Vec3f *vec_b = vec_b_ptr;

    return (vec_b->y * vec_a->y) + ((vec_a->x * vec_b->x) + (vec_a->z * vec_b->z));
}

void *GfxVfx_Leaf_0142(void *vec_a_ptr, void *vec_b_ptr, void *out_ptr) {
    Vec3f *vec_a = vec_a_ptr;
    Vec3f *vec_b = vec_b_ptr;
    Vec3f *out = out_ptr;

    out->x = (vec_a->y * vec_b->z) - (vec_b->y * vec_a->z);
    out->y = (vec_a->z * vec_b->x) - (vec_b->z * vec_a->x);
    out->z = (vec_a->x * vec_b->y) - (vec_b->x * vec_a->y);
    return out;
}

void *GfxVfx_Math_0143(void *vec_ptr) {
    Vec3f *vec = vec_ptr;
    f32 x = vec->x;
    f32 y = vec->y;
    f32 z = vec->z;
    f32 len = sqrtf((z * z) + ((x * x) + (y * y)));

    if (len != 0.0f) {
        f32 inv_len = 1.0f / len;

        vec->x *= inv_len;
        vec->y *= inv_len;
        vec->z *= inv_len;
    } else {
        vec->z = 0.0f;
        vec->y = 0.0f;
        vec->x = 0.0f;
    }
    return vec;
}

void *GfxVfx_Leaf_0144(void *vec_ptr, f32 scale) {
    f32 *components = vec_ptr;
    s32 i;

    for (i = 0; i < 3; i++) {
        components[i] *= scale;
    }
    return vec_ptr;
}

void *GfxVfx_Leaf_0145(void *p0_ptr, void *p1_ptr, void *p2_ptr, void *plane_ptr) {
    Vec3f *p0 = p0_ptr;
    Vec3f *p1 = p1_ptr;
    Vec3f *p2 = p2_ptr;
    Vec4f *plane = plane_ptr;

    plane->x = ((p2->y - p1->y) * (p1->z - p0->z)) - ((p1->y - p0->y) * (p2->z - p1->z));
    plane->y = ((p2->z - p1->z) * (p1->x - p0->x)) - ((p1->z - p0->z) * (p2->x - p1->x));
    plane->z = ((p2->x - p1->x) * (p1->y - p0->y)) - ((p1->x - p0->x) * (p2->y - p1->y));
    plane->w = -((p0->y * plane->y) + ((plane->x * p0->x) + (plane->z * p0->z)));
    return plane;
}

void *GfxVfx_Math_0146(void *p0_ptr, void *p1_ptr, void *p2_ptr, void *plane_ptr) {
    Vec3f *p0 = p0_ptr;
    Vec3f *p1 = p1_ptr;
    Vec3f *p2 = p2_ptr;
    Vec4f *plane = plane_ptr;
    f32 nx;
    f32 ny;
    f32 nz;
    f32 len;
    f32 inv_len;

    plane->x = ((p2->y - p1->y) * (p1->z - p0->z)) - ((p1->y - p0->y) * (p2->z - p1->z));
    nx = plane->x;
    plane->y = ((p2->z - p1->z) * (p1->x - p0->x)) - ((p1->z - p0->z) * (p2->x - p1->x));
    ny = plane->y;
    plane->z = ((p2->x - p1->x) * (p1->y - p0->y)) - ((p1->x - p0->x) * (p2->y - p1->y));
    nz = plane->z;

    len = sqrtf((nz * nz) + ((nx * nx) + (ny * ny)));
    if (len == 0.0f) {
        memcpy(&len, &gStaticData_0916, sizeof(len));
    }
    inv_len = 1.0f / len;
    plane->x *= inv_len;
    plane->z *= inv_len;
    plane->y *= inv_len;
    plane->w = -((p0->y * plane->y) + ((plane->x * p0->x) + (plane->z * p0->z)));
    return plane;
}

f32 GfxVfx_Leaf_0147(void *pos_ptr, void *plane_ptr) {
    Vec3f *pos = pos_ptr;
    Vec4f *plane = plane_ptr;

    return plane->w + ((plane->x * pos->x) + (plane->y * pos->y) + (plane->z * pos->z));
}

s32 GfxVfx_Math_0148(void *out_ptr) {
    Vec3f *out = out_ptr;
    GfxVfxRayBuffer ray_buf;
    s32 i;

    /* Binary forwards its first two register args to GfxRender_Math_0089; game_api.h declares 1 arg. */
    GfxRender_Math_0089(NULL, NULL, &ray_buf, 7);
    for (i = 0; i < 3; i++) {
        if (ray_buf.entries[0].hit_flags[i] & 0x20000000U) {
            *out = ray_buf.entries[i].pos;
            return 1;
        }
    }
    return 0;
}
