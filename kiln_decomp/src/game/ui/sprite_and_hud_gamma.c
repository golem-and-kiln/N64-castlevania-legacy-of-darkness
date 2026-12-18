/* Radial vertex wave deformation and displacement helpers for sprite/HUD meshes. */

#include "game_api.h"
#include "ui/sprite_and_hud_gamma.h"

#define RIPPLE_INDEX_END       0x8000U
#define RIPPLE_DIST_EPSILON    0.001f
#define RIPPLE_DIST_SCALE      100.0
#define RIPPLE_SIN_DIVISOR     32768.0f
#define RIPPLE_COS_PHASE_OFF   0x4000
#define RIPPLE_UV_WAVE_SCALE   1.5
#define RIPPLE_UV_COORD_SCALE  31.0
#define RIPPLE_NORMAL_SCALE    127.0
#define RIPPLE_ALPHA_SCALE     127.0f
#define RIPPLE_ALPHA_BASE      127U

typedef enum UiRippleMode {
    RIPPLE_MODE_ALL = 0,
    RIPPLE_MODE_POS = 1,
    RIPPLE_MODE_UV = 2,
    RIPPLE_MODE_NORMALS = 3,
    RIPPLE_MODE_RGB = 4,
    RIPPLE_MODE_ALPHA = 5,
    RIPPLE_MODE_POS_RGB = 6,
    RIPPLE_MODE_UV_RGB = 7,
    RIPPLE_MODE_COUNT = 8
} UiRippleMode;

static void UiRipple_UpdatePos(UiRippleVertex *dst, const UiRippleVertex *src, const UiRippleParams *params,
                               f32 dx, f32 dy, f32 dz, f32 dist, f32 dist_norm, f32 sin_val, f32 cos_val) {
    f32 nx = dx / dist;
    f32 ny = dy / dist;
    f32 nz = dz / dist;
    f32 amp = (f32)((f64)dist_norm + 1.0);
    f32 avg_sc = (f32)((f64)(sin_val + cos_val) * 0.5);

    dst->x = (s16)((f32)src->x + (nx * amp * params->scale_x * sin_val));
    dst->y = (s16)((f32)src->y + (ny * amp * params->scale_y * cos_val));
    dst->z = (s16)((f32)src->z + (nz * amp * params->scale_z * avg_sc));
}

static void UiRipple_UpdateRgb(UiRippleVertex *dst, const UiRippleVertex *src, f32 sin_val, f32 cos_val) {
    f32 avg_sc = (f32)((f64)(sin_val + cos_val) * 0.5);

    dst->r = (u8)(u32)((f32)src->r * sin_val);
    dst->g = (u8)(u32)((f32)src->g * cos_val);
    dst->b = (u8)(u32)((f32)src->b * avg_sc);
}

static void UiRipple_UpdateUv(UiRippleVertex *dst, const UiRippleVertex *src, f32 sin_val, f32 cos_val) {
    dst->s = (s16)((f64)src->s + (RIPPLE_UV_WAVE_SCALE * (f64)sin_val) * RIPPLE_UV_COORD_SCALE);
    dst->t = (s16)((f64)src->t + (RIPPLE_UV_WAVE_SCALE * (f64)cos_val) * RIPPLE_UV_COORD_SCALE);
}

static void UiRipple_UpdateAlpha(UiRippleVertex *dst, f32 cos_val) {
    f32 abs_cos = (cos_val < 0.0f) ? -cos_val : cos_val;

    dst->a = (u8)((u32)(abs_cos * RIPPLE_ALPHA_SCALE) + RIPPLE_ALPHA_BASE);
}

static void UiRipple_UpdateNormals(UiRippleVertex *dst, const UiRippleVertex *src, f32 sin_val, f32 cos_val) {
    f32 avg_sc = (f32)((f64)(sin_val + cos_val) * 0.5);
    f32 nx = (f32)src->r * sin_val;
    f32 ny = (f32)src->g * cos_val;
    f32 nz = (f32)src->b * avg_sc;

    __osSdkHelper_152(&nx, &ny, &nz);
    dst->r = (u8)(s32)((f64)nx * RIPPLE_NORMAL_SCALE);
    dst->g = (u8)(s32)((f64)ny * RIPPLE_NORMAL_SCALE);
    dst->b = (u8)(s32)((f64)nz * RIPPLE_NORMAL_SCALE);
}

static void UiRipple_EvalWave(const UiRippleVertex *src, const UiRippleParams *params, s16 phase, f32 min_dist,
                              f32 *out_dx, f32 *out_dy, f32 *out_dz, f32 *out_dist, f32 *out_dist_norm,
                              f32 *out_sin, f32 *out_cos) {
    f32 dx = (f32)src->x - params->center_x;
    f32 dy = (f32)src->y - params->center_y;
    f32 dz = (f32)src->z - params->center_z;
    f32 dist = __osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz));
    f32 dist_norm;
    s16 angle;

    if (dist == 0.0f) {
        dist = min_dist;
    }
    dist_norm = (f32)((f64)dist / RIPPLE_DIST_SCALE);
    angle = (s16)((f32)phase + (dist_norm * (f32)params->angle_scale));

    *out_dx = dx;
    *out_dy = dy;
    *out_dz = dz;
    *out_dist = dist;
    *out_dist_norm = dist_norm;
    *out_sin = (f32)sins((u16)angle) / RIPPLE_SIN_DIVISOR;
    *out_cos = (f32)sins((u16)(angle + RIPPLE_COS_PHASE_OFF)) / RIPPLE_SIN_DIVISOR;
}

void UiSprite_Math_0070(void *mesh_ptr, void *params_ptr) {
    UiRippleMesh *mesh = mesh_ptr;
    UiRippleParams *params = params_ptr;
    s16 phase = (s16)(params->phase + params->phase_step);
    UiRippleVertex *dst_verts;
    u16 *indices = params->vertex_indices;
    u16 mode = params->mode;

    params->phase = phase;
    if (mode >= RIPPLE_MODE_COUNT) {
        return;
    }

    dst_verts = mesh->dst_buffers->buffers[gWorkMem_0400];
    while (*indices != RIPPLE_INDEX_END) {
        u16 vtx_idx = *indices++;
        UiRippleVertex *src = &mesh->src_vertices[vtx_idx];
        UiRippleVertex *dst = &dst_verts[vtx_idx];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;
        f32 dist_norm;
        f32 sin_val;
        f32 cos_val;

        UiRipple_EvalWave(src, params, phase, RIPPLE_DIST_EPSILON, &dx, &dy, &dz, &dist, &dist_norm, &sin_val, &cos_val);

        switch (mode) {
            case RIPPLE_MODE_ALL:
                UiRipple_UpdatePos(dst, src, params, dx, dy, dz, dist, dist_norm, sin_val, cos_val);
                UiRipple_UpdateRgb(dst, src, sin_val, cos_val);
                UiRipple_UpdateUv(dst, src, sin_val, cos_val);
                UiRipple_UpdateAlpha(dst, cos_val);
                break;
            case RIPPLE_MODE_POS:
                UiRipple_UpdatePos(dst, src, params, dx, dy, dz, dist, dist_norm, sin_val, cos_val);
                break;
            case RIPPLE_MODE_UV:
                UiRipple_UpdateUv(dst, src, sin_val, cos_val);
                break;
            case RIPPLE_MODE_NORMALS:
                UiRipple_UpdateNormals(dst, src, sin_val, cos_val);
                break;
            case RIPPLE_MODE_RGB:
                UiRipple_UpdateRgb(dst, src, sin_val, cos_val);
                break;
            case RIPPLE_MODE_ALPHA:
                UiRipple_UpdateAlpha(dst, cos_val);
                break;
            case RIPPLE_MODE_POS_RGB:
                UiRipple_UpdatePos(dst, src, params, dx, dy, dz, dist, dist_norm, sin_val, cos_val);
                UiRipple_UpdateRgb(dst, src, sin_val, cos_val);
                break;
            case RIPPLE_MODE_UV_RGB:
                UiRipple_UpdateUv(dst, src, sin_val, cos_val);
                UiRipple_UpdateRgb(dst, src, sin_val, cos_val);
                break;
        }
    }
}

s32 UiSprite_Leaf_0071(void *mesh_ptr, void *params_ptr) {
    UiRippleMesh *mesh = mesh_ptr;
    UiRippleParams *params = params_ptr;
    s16 phase = (s16)(params->phase + params->phase_step);
    UiRippleVertex *verts = mesh->dst_buffers->buffers[gWorkMem_0400];
    u16 *indices = params->vertex_indices;
    f32 min_dist = 0.0f;

    params->phase = phase;
    memcpy(&min_dist, &gStaticData_0980, sizeof(min_dist));

    while (*indices != RIPPLE_INDEX_END) {
        u16 vtx_idx = *indices++;
        UiRippleVertex *vtx = &verts[vtx_idx];
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist;
        f32 dist_norm;
        f32 sin_val;
        f32 cos_val;

        UiRipple_EvalWave(vtx, params, phase, min_dist, &dx, &dy, &dz, &dist, &dist_norm, &sin_val, &cos_val);
        UiRipple_UpdatePos(vtx, vtx, params, dx, dy, dz, dist, dist_norm, sin_val, cos_val);
    }

    return 0;
}

void UiSprite_Leaf_0072(s32 index, void *src_ptr, void *dst_ptr, void *out_ptr) {
    u16 vtx_idx = (u16)(index & 0xFFFF);
    UiRippleVertex *src_verts = src_ptr;
    UiRippleVertex *dst_verts = dst_ptr;
    Vec3f *out = out_ptr;
    const UiRippleVertex *src = &src_verts[vtx_idx];
    const UiRippleVertex *dst = &dst_verts[vtx_idx];
    f32 dist;

    out->x = (f32)(src->x - dst->x);
    out->y = (f32)(src->y - dst->y);
    out->z = (f32)(src->z - dst->z);

    dist = __osSdkHelper_118((out->x * out->x) + (out->y * out->y) + (out->z * out->z));
    if (dist != 0.0f) {
        f32 scale;

        if (dist < 100.0f) {
            u16 angle = (u16)(u32)(((f64)dist / RIPPLE_DIST_SCALE) * 16384.0);
            scale = (f32)(((f64)((f32)sins(angle) / RIPPLE_SIN_DIVISOR)) * 7.0);
        } else {
            scale = 15.0f;
        }

        out->x = (out->x / dist) * scale * 1.0f;
        out->y = (out->y / dist) * scale * 1.0f;
        out->z = (out->z / dist) * scale * 1.0f;
    }
}
