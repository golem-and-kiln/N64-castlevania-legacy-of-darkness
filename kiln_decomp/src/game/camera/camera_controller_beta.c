/* Camera spline path evaluation, track projection, and collision response. */

#include "game_api.h"
#include "camera/camera_controller_beta.h"

typedef void (*CameraSplineLeafFn)(void *, void *, f32, f32);

static void camera_eval_spline_common(void *out_vec, void *spline_ptr, f32 u,
                                      CameraSplineLeafFn leaf_fn) {
    Vec3f *out = out_vec;
    CameraSpline *spline = spline_ptr;
    s32 last_seg;

    if ((u < 0.0f) || (u > 1.0f)) {
        return;
    }

    if (u < 1.0f) {
        f32 scaled = u * (f32)(spline->point_count - 1);
        s16 seg_idx = (s16)(s32)scaled;
        f32 local_t = scaled - (f32)seg_idx;
        leaf_fn(out, &spline->points[seg_idx], spline->tension, local_t);
        return;
    }

    last_seg = spline->point_count - 1;
    *out = spline->points[last_seg + 1];
}

static CameraTrack *camera_get_active_track(void *obj_ptr, s32 track_idx) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state;
    CameraTrack *track;

    if (obj == NULL) {
        return NULL;
    }

    state = obj->state;
    if ((track_idx <= 0) || (track_idx >= CAMERA_TRACK_MAX_COUNT)) {
        return NULL;
    }

    track = &state->tracks[track_idx];
    if (track->spline.point_count == 0) {
        return NULL;
    }

    return track;
}

static f32 camera_clamp_track_dist(const CameraTrack *track, f32 dist) {
    if (dist < 0.0f) {
        return 0.0f;
    }
    if (track->total_length < dist) {
        return track->total_length;
    }
    return dist;
}

static f32 camera_project_track_segment(const CameraTrack *track, s32 best_idx,
                                        s32 point_count, f32 px, f32 pz,
                                        f32 *out_lat) {
    const Vec3f *pts = track->spline.points;
    const Vec3f *seg;
    f32 p1_x;
    f32 p1_z;
    f32 seg_dx;
    f32 seg_dz;
    f32 perp_x;
    f32 perp_z;
    f32 inv_len;
    f32 nx;
    f32 nz;
    f32 rel_x;
    f32 rel_z;
    f32 inv_det;
    f32 seg_t;
    f32 lat;

    if (best_idx == 1) {
        seg = &pts[best_idx];
        p1_z = seg[1].z;
        p1_x = seg[1].x;
    } else if (best_idx == point_count) {
        best_idx -= 1;
        seg = &pts[best_idx];
        p1_z = seg[1].z;
        p1_x = seg[1].x;
    } else {
        f32 prev_dx;
        f32 prev_dz;
        f32 next_dx;
        f32 next_dz;

        seg = &pts[best_idx];
        p1_z = seg[1].z;
        p1_x = seg[1].x;
        prev_dx = seg[-1].x - px;
        prev_dz = seg[-1].z - pz;
        next_dz = p1_z - pz;
        next_dx = p1_x - px;
        if (((prev_dx * prev_dx) + (prev_dz * prev_dz)) <
            ((next_dz * next_dz) + (next_dx * next_dx))) {
            best_idx -= 1;
            seg -= 1;
            p1_z = seg[1].z;
            p1_x = seg[1].x;
        }
    }

    seg_dz = p1_z - seg[0].z;
    seg_dx = p1_x - seg[0].x;
    perp_x = seg_dz;
    perp_z = -seg_dx;
    inv_len = 1.0f / __osSdkHelper_118((seg_dz * seg_dz) + (perp_z * perp_z));
    nx = perp_x * inv_len;
    nz = perp_z * inv_len;
    rel_z = seg[0].z - pz;
    rel_x = seg[0].x - px;
    inv_det = 1.0f / ((seg_dz * nx) - (seg_dx * nz));
    seg_t = ((nz * rel_x) - (rel_z * nx)) * inv_det;
    lat = ((seg_dz * rel_x) - (rel_z * seg_dx)) * inv_det;
    *out_lat = lat;
    return track->total_length *
           ((((f32)best_idx + seg_t) - 1.0f) / (f32)(point_count - 1));
}

static s32 camera_read_static_flag(void) {
    s32 flag = 0;

    memcpy(&flag, &gStaticData_1655, sizeof(flag));
    return flag;
}

static void *camera_get_work_mem_0490(void) {
    void *ptr = NULL;

    memcpy(&ptr, &gWorkMem_0490, sizeof(ptr));
    return ptr;
}

void Camera_Leaf_0053(void *out_pos_ptr, void *ctrl_pts_ptr, f32 tension, f32 t) {
    Vec3f *out = out_pos_ptr;
    const Vec3f *pts = ctrl_pts_ptr;
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 c3 = (t3 - t2) * tension;
    f32 c0 = (((2.0f * t2) - t3) - t) * tension;
    f32 c1 = ((2.0f - tension) * t3) + ((tension - 3.0f) * t2) + 1.0f;
    f32 c2 = ((tension - 2.0f) * t3) + ((3.0f - (2.0f * tension)) * t2) + (tension * t);

    out->y = 0.0f;
    out->x = (pts[3].x * c3) +
             ((pts[0].x * c0) + (pts[1].x * c1) + (pts[2].x * c2));
    out->z = (pts[3].z * c3) +
             ((pts[0].z * c0) + (pts[1].z * c1) + (pts[2].z * c2));
}

s32 Camera_Math_0054(void *out_pos_ptr, void *spline_ptr, f32 u) {
    camera_eval_spline_common(out_pos_ptr, spline_ptr, u, Camera_Leaf_0052);
    return 0;
}

s32 Camera_Math_0055(void *out_pos_ptr, void *spline_ptr, f32 u) {
    camera_eval_spline_common(out_pos_ptr, spline_ptr, u, Camera_Leaf_0053);
    return 0;
}

void Camera_Leaf_0056(void *out_tan_ptr, void *ctrl_pts_ptr, f32 tension, f32 t) {
    Vec3f *out = out_tan_ptr;
    const Vec3f *pts = ctrl_pts_ptr;
    f32 t2 = t * t;
    f32 c3 = ((3.0f * t2) - (2.0f * t)) * tension;
    f32 c0 = (((-3.0f * t2) + (4.0f * t)) - 1.0f) * tension;
    f32 c1 = ((2.0f - tension) * 3.0f * t2) + (2.0f * (tension - 3.0f) * t);
    f32 c2 = ((tension - 2.0f) * 3.0f * t2) +
             (2.0f * (3.0f - (2.0f * tension)) * t) + tension;

    out->x = (pts[3].x * c3) +
             ((pts[0].x * c0) + (pts[1].x * c1) + (pts[2].x * c2));
    out->y = (pts[3].y * c3) +
             ((pts[0].y * c0) + (pts[1].y * c1) + (pts[2].y * c2));
    out->z = (pts[3].z * c3) +
             ((pts[0].z * c0) + (pts[1].z * c1) + (pts[2].z * c2));
}

void Camera_Leaf_0057(void *out_tan_ptr, void *ctrl_pts_ptr, f32 tension, f32 t) {
    Vec3f *out = out_tan_ptr;
    const Vec3f *pts = ctrl_pts_ptr;
    f32 t2 = t * t;
    f32 c3 = ((3.0f * t2) - (2.0f * t)) * tension;
    f32 c0 = (((-3.0f * t2) + (4.0f * t)) - 1.0f) * tension;
    f32 c1 = ((2.0f - tension) * 3.0f * t2) + (2.0f * (tension - 3.0f) * t);
    f32 c2 = ((tension - 2.0f) * 3.0f * t2) +
             (2.0f * (3.0f - (2.0f * tension)) * t) + tension;

    out->y = 0.0f;
    out->x = (pts[3].x * c3) +
             ((pts[0].x * c0) + (pts[1].x * c1) + (pts[2].x * c2));
    out->z = (pts[3].z * c3) +
             ((pts[0].z * c0) + (pts[1].z * c1) + (pts[2].z * c2));
}

s32 Camera_Math_0058(void *out_tan_ptr, void *spline_ptr, f32 u) {
    camera_eval_spline_common(out_tan_ptr, spline_ptr, u, Camera_Leaf_0056);
    return 0;
}

s32 Camera_Math_0059(void *out_tan_ptr, void *spline_ptr, f32 u) {
    camera_eval_spline_common(out_tan_ptr, spline_ptr, u, Camera_Leaf_0057);
    return 0;
}

f32 Camera_Math_0060(void *spline_ptr) {
    CameraSpline *spline = spline_ptr;
    Vec3f prev_pos;
    Vec3f cur_pos;
    f32 total_len = 0.0f;
    s32 samples = spline->point_count * CAMERA_SPLINE_SAMPLES_PER_POINT;
    s32 end_step = samples + 1;
    s32 step = 1;

    Camera_Math_0055(&prev_pos, spline, 0.0f);
    if (end_step >= 2) {
        do {
            f32 dx;
            f32 dz;
            f32 seg_len;

            Camera_Math_0055(&cur_pos, spline, (f32)step / (f32)samples);
            dx = cur_pos.x - prev_pos.x;
            dz = cur_pos.z - prev_pos.z;
            seg_len = __osSdkHelper_118((dx * dx) + (dz * dz));
            step += 1;
            prev_pos = cur_pos;
            total_len += seg_len;
        } while (step != end_step);
    }

    return total_len;
}

f32 Camera_Leaf_0061(void *obj_ptr, s32 track_idx) {
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);

    if (track == NULL) {
        return 0.0f;
    }
    return track->total_length;
}

s32 Camera_Math_0062(void *obj_ptr, s32 track_idx, f32 dist, f32 lateral_offset,
                     void *out_x_ptr, void *out_z_ptr) {
    f32 *out_x = out_x_ptr;
    f32 *out_z = out_z_ptr;
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);
    Vec3f pos;
    Vec3f tan;
    f32 norm_x;
    f32 norm_z;
    f32 norm_len;
    f32 u;
    s32 ret;

    if (track == NULL) {
        *out_x = dist;
        *out_z = lateral_offset;
        memcpy(&ret, &dist, sizeof(ret));
        return ret;
    }

    dist = camera_clamp_track_dist(track, dist);
    u = dist / track->total_length;
    Camera_Math_0055(&pos, &track->spline, u);
    *out_x = pos.x;
    *out_z = pos.z;

    Camera_Math_0059(&tan, &track->spline, u);
    norm_x = -tan.z;
    norm_z = tan.x;
    norm_len = __osSdkHelper_118((norm_x * norm_x) + (norm_z * norm_z));
    *out_x += (norm_x * lateral_offset) / norm_len;
    *out_z += (norm_z * lateral_offset) / norm_len;

    memcpy(&ret, &dist, sizeof(ret));
    return ret;
}

s32 Camera_Math_0063(void *obj_ptr, s32 track_idx, f32 dist, f32 lateral_offset,
                     void *out_x_ptr, void *out_y_ptr, void *out_z_ptr) {
    f32 *out_x = out_x_ptr;
    f32 *out_y = out_y_ptr;
    f32 *out_z = out_z_ptr;
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);
    Vec3f pos;
    Vec3f tan;
    f32 norm_x;
    f32 norm_z;
    f32 norm_len;
    f32 u;
    s32 ret;

    if (track == NULL) {
        *out_x = dist;
        *out_y = 0.0f;
        *out_z = lateral_offset;
        memcpy(&ret, &dist, sizeof(ret));
        return ret;
    }

    dist = camera_clamp_track_dist(track, dist);
    u = dist / track->total_length;
    Camera_Math_0054(&pos, &track->spline, u);
    *out_x = pos.x;
    *out_y = pos.y;
    *out_z = pos.z;

    Camera_Math_0058(&tan, &track->spline, u);
    norm_x = -tan.z;
    norm_z = tan.x;
    norm_len = __osSdkHelper_118((norm_x * norm_x) + (norm_z * norm_z));
    *out_x += (norm_x * lateral_offset) / norm_len;
    *out_z += (norm_z * lateral_offset) / norm_len;

    memcpy(&ret, &dist, sizeof(ret));
    return ret;
}

f32 Camera_Math_0064(void *obj_ptr, s32 track_idx, f32 dist) {
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);
    Vec3f tan;

    if (track == NULL) {
        return 0.0f;
    }

    dist = camera_clamp_track_dist(track, dist);
    Camera_Math_0059(&tan, &track->spline, dist / track->total_length);
    return (f32)CoreObj_Math_0112(tan.x, tan.z) * kFloatConst_0250;
}

s32 Camera_Math_0065(void *obj_ptr, s32 track_idx, f32 dist, void *out_tan_ptr) {
    Vec3f *out_tan = out_tan_ptr;
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);

    if (track == NULL) {
        out_tan->z = 0.0f;
        out_tan->y = 0.0f;
        out_tan->x = 1.0f;
        return 0;
    }

    dist = camera_clamp_track_dist(track, dist);
    Camera_Math_0058(out_tan, &track->spline, dist / track->total_length);
    return 1;
}

f32 Camera_Math_0066(void *obj_ptr, s32 track_idx, f32 px, f32 pz, void *out_lat_ptr) {
    f32 *out_lat = out_lat_ptr;
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);
    const Vec3f *pts;
    s16 point_count;
    f32 dx0;
    f32 dz0;
    f32 best_dist_sq;
    s32 best_idx = 1;
    s32 i;

    if (track == NULL) {
        *out_lat = pz;
        return px;
    }

    pts = track->spline.points;
    point_count = track->spline.point_count;
    dz0 = pts[1].z - pz;
    dx0 = pts[1].x - px;
    best_dist_sq = (dz0 * dz0) + (dx0 * dx0);

    for (i = 1; i < point_count; i++) {
        f32 dz = pts[i + 1].z - pz;
        f32 dx = pts[i + 1].x - px;
        f32 dist_sq = (dz * dz) + (dx * dx);

        if (dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_idx = i + 1;
        }
    }

    return camera_project_track_segment(track, best_idx, point_count, px, pz, out_lat);
}

f32 Camera_Math_0067(void *obj_ptr, s32 track_idx, f32 px, f32 py, f32 pz,
                     void *out_lat_ptr) {
    f32 *out_lat = out_lat_ptr;
    CameraTrack *track = camera_get_active_track(obj_ptr, track_idx);
    const Vec3f *pts;
    s16 point_count;
    f32 dx0;
    f32 dy0;
    f32 dz0;
    f32 best_dist_sq;
    s32 best_idx = 1;
    s32 i;

    if (track == NULL) {
        *out_lat = pz;
        return px;
    }

    pts = track->spline.points;
    point_count = track->spline.point_count;
    dx0 = pts[1].x - px;
    dy0 = pts[1].y - py;
    dz0 = pts[1].z - pz;
    best_dist_sq = (dz0 * dz0) + ((dx0 * dx0) + (dy0 * dy0));

    for (i = 1; i < point_count; i++) {
        f32 dx = pts[i + 1].x - px;
        f32 dy = pts[i + 1].y - py;
        f32 dz = pts[i + 1].z - pz;
        f32 dist_sq = (dz * dz) + ((dx * dx) + (dy * dy));

        if (dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_idx = i + 1;
        }
    }

    return camera_project_track_segment(track, best_idx, point_count, px, pz, out_lat);
}

void Camera_Step_0068(void *obj_ptr, f32 radius) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state = obj->state;
    s32 radius_bits = 0;

    memcpy(&radius_bits, &radius, sizeof(radius_bits));
    if (Camera_Math_0071(&state->pos, &state->vel, radius_bits) == 1) {
        Camera_Leaf_0086(obj, 2);
    }
}

void Camera_Step_0069(void *obj_ptr, f32 radius) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state = obj->state;

    if (Camera_Math_0072(&state->pos, &state->vel, radius) == 1) {
        Camera_Leaf_0086(obj, 2);
    }
}

s32 Camera_Step_0070(void *obj_ptr, f32 radius) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state = obj->state;

    return Camera_Math_0073(&state->pos, &state->vel, radius);
}

s32 Camera_Math_0071(void *pos_ptr, void *vel_ptr, s32 unused_radius) {
    Vec3f unit_vel;
    Vec3f ray_dir;
    Vec3f push_vec;
    CameraColResult col;
    Vec3f *vel = vel_ptr;
    f32 vel_len;
    f32 probe_len;
    f32 dot;

    (void)unused_radius;
    if (Archive_Math_0102(&unit_vel, vel_ptr) == 0.0f) {
        return 0;
    }

    vel_len = Archive_Math_0093(vel_ptr);
    probe_len = (f32)((f64)vel_len + 0.001);
    Archive_Leaf_0099(&ray_dir, &unit_vel, probe_len);
    GfxRender_Math_0094(pos_ptr, &ray_dir, &col);

    if ((col.slots[0].flags & 0x10000000U) == 0U) {
        return 0;
    }
    if (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) == 0) {
        return 0;
    }

    dot = (vel->z * col.slots[0].normal.z) +
          ((vel->x * col.slots[0].normal.x) + (vel->y * col.slots[0].normal.y));
    if (dot < 0.0f) {
        Archive_Leaf_0099(&push_vec, &col.slots[0].normal, 0.001f);
        Archive_Leaf_0095(&push_vec, &push_vec, &col.slots[0].hit_pos);
        Archive_Leaf_0096(vel_ptr, &push_vec, pos_ptr);
        Camera_Math_0074(&col.slots[0].normal);
        return 1;
    }

    return 0;
}

s32 Camera_Math_0072(void *pos_ptr, void *vel_ptr, f32 radius) {
    Vec3f next_pos;
    CameraColResult col;
    Vec3f *pos = pos_ptr;
    Vec3f *vel = vel_ptr;
    s32 hit = 0;

    Archive_Leaf_0095(&next_pos, pos_ptr, vel_ptr);
    GfxRender_Math_0091(&next_pos, &col);

    if ((col.slots[0].flags & CVL_FLAG_HIGH_BIT16) != 0U) {
        f64 limit = (f64)radius + 0.001;

        if (((f64)col.slots[0].dist_y <= limit) &&
            (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) != 0)) {
            vel->y = (f32)(((f64)col.slots[0].hit_pos.y - limit) - (f64)pos->y);
            hit = 1;
        }
    }

    if (((col.slots[0].flags & CVL_FLAG_HIGH_BIT16) != 0U) &&
        (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) != 0)) {
        Camera_Math_0074(&col.slots[0].normal);
    }

    if ((col.slots[0].flags & 0x800U) != 0U) {
        f64 limit = (f64)radius + 0.001;

        if ((-limit <= (f64)col.slots[1].dist_y) &&
            (Camera_Step_0085(col.slots[1].surface_a, col.slots[1].surface_b) != 0)) {
            vel->y = (f32)(((f64)col.slots[1].hit_pos.y - limit) - (f64)pos->y);
            hit = 1;
        }
    }

    return hit;
}

s32 Camera_Math_0073(void *pos_ptr, void *vel_ptr, f32 radius) {
    Vec3f next_pos;
    CameraColResult col;

    Archive_Leaf_0095(&next_pos, pos_ptr, vel_ptr);
    GfxRender_Math_0091(&next_pos, &col);

    if (((col.slots[0].flags & CVL_FLAG_HIGH_BIT16) != 0U) &&
        (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) != 0)) {
        Camera_Math_0074(&col.slots[0].normal);
        if ((f64)col.slots[0].dist_y <= ((f64)radius + 0.001)) {
            s32 flag = 1;
            memcpy(&gStaticData_1655, &flag, sizeof(flag));
        }
    }

    return 0;
}

void Camera_Math_0074(void *normal_ptr) {
    Vec3f *normal = normal_ptr;
    f32 abs_dot;

    if (Archive_Leaf_0103(&gStaticData_0561, normal_ptr) < 0.0f) {
        abs_dot = -Archive_Leaf_0103(&gStaticData_0561, normal_ptr);
    } else {
        abs_dot = Archive_Leaf_0103(&gStaticData_0561, normal_ptr);
    }

    if (abs_dot <= kFloatConst_0251) {
        f32 horiz_len = __osSdkHelper_118((normal->z * normal->z) + (normal->x * normal->x));
        f32 slope = horiz_len / normal->y;
        f32 abs_slope;
        f32 result;

        if (slope < 0.0f) {
            f32 len = __osSdkHelper_118((normal->z * normal->z) + (normal->x * normal->x));
            abs_slope = -(len / normal->y);
        } else {
            f32 len = __osSdkHelper_118((normal->z * normal->z) + (normal->x * normal->x));
            abs_slope = len / normal->y;
        }

        result = (f32)((f64)abs_slope * -7.0);
        result = (f32)((f64)result - 0.001);
        memcpy(&gStaticData_1654, &result, sizeof(result));
    }
}

void Camera_Step_0075(void *obj_ptr, s32 radius_bits) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state = obj->state;
    f32 radius = 0.0f;

    memcpy(&radius, &radius_bits, sizeof(radius));
    if (Camera_Math_0076(&state->pos, &state->vel, radius) == 1) {
        Camera_Leaf_0086(obj, 4);
    }
    if (Camera_Math_0077(&state->pos, &state->vel, radius) == 1) {
        Camera_Leaf_0086(obj, 4);
    }
}

s32 Camera_Math_0076(void *pos_ptr, void *vel_ptr, f32 unused_radius) {
    Vec3f unit_vel;
    Vec3f ray_dir;
    Vec3f push_vec;
    CameraColResult col;
    Vec3f *vel = vel_ptr;
    f32 vel_len;
    f32 probe_len;
    f32 dot;

    (void)unused_radius;
    if (Archive_Math_0102(&unit_vel, vel_ptr) == 0.0f) {
        return 0;
    }

    vel_len = Archive_Math_0093(vel_ptr);
    probe_len = (f32)((f64)vel_len + 0.05);
    Archive_Leaf_0099(&ray_dir, &unit_vel, probe_len);
    GfxRender_Math_0093(pos_ptr, &ray_dir, &col);

    if ((col.slots[0].flags & 0x10000000U) == 0U) {
        return 0;
    }
    if (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) == 0) {
        return 0;
    }
    if ((camera_read_static_flag() != 0) ||
        (Camera_Leaf_0088(camera_get_work_mem_0490(), 2) == 1)) {
        return 0;
    }

    dot = (vel->z * col.slots[0].normal.z) +
          ((vel->x * col.slots[0].normal.x) + (vel->y * col.slots[0].normal.y));
    if (dot < 0.0f) {
        Archive_Leaf_0099(&push_vec, &col.slots[0].normal, 0.05f);
        Archive_Leaf_0095(&push_vec, &push_vec, &col.slots[0].hit_pos);
        Archive_Leaf_0096(vel_ptr, &push_vec, pos_ptr);
        return 1;
    }

    return 0;
}

s32 Camera_Math_0077(void *pos_ptr, void *vel_ptr, f32 radius) {
    Vec3f next_pos;
    CameraColResult col;
    Vec3f *pos = pos_ptr;
    Vec3f *vel = vel_ptr;
    s32 hit = 0;

    Archive_Leaf_0095(&next_pos, pos_ptr, vel_ptr);
    GfxRender_Math_0090(&next_pos, &col);

    if ((col.slots[0].flags & CVL_FLAG_HIGH_BIT16) != 0U) {
        f64 limit = (f64)radius + 0.05;

        if (((f64)col.slots[0].dist_y < limit) && (camera_read_static_flag() == 0) &&
            (Camera_Leaf_0088(camera_get_work_mem_0490(), 2) == 0) &&
            (Camera_Step_0085(col.slots[0].surface_a, col.slots[0].surface_b) != 0)) {
            vel->y = (f32)(((f64)col.slots[0].hit_pos.y + limit) - (f64)pos->y);
            hit = 1;
        }
    }

    if ((col.slots[0].flags & 0x800U) != 0U) {
        f64 limit = (f64)radius + 0.05;

        if ((-limit < (f64)col.slots[1].dist_y) &&
            (Camera_Step_0085(col.slots[1].surface_a, col.slots[1].surface_b) != 0)) {
            vel->y = (f32)(((f64)col.slots[1].hit_pos.y + limit) - (f64)pos->y);
            hit = 1;
        }
    }

    return hit;
}

void Camera_Math_0078(void *obj_ptr, f32 radius) {
    CameraObj *obj = obj_ptr;
    CameraControllerBetaCameraState *state = obj->state;
    void *radius_ptr = NULL;

    memcpy(&radius_ptr, &radius, sizeof(radius));
    if (Camera_Math_0079(&state->pos, &state->vel, radius_ptr) == 1) {
        Camera_Leaf_0086(obj, 1);
    }

    if (Archive_Math_0093(&state->vel) < kFloatConst_0252) {
        state->vel.z = 0.0f;
        state->vel.y = 0.0f;
        state->vel.x = 0.0f;
    }
}
