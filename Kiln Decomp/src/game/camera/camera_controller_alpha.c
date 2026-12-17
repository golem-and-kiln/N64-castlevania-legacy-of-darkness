/* Camera controller logic, zone selection, spline interpolation, and target tracking. */

#include "game_api.h"
#include "camera/camera_controller_alpha.h"

s8 Camera_Leaf_0027(void *node) {
    CameraObject *cam = node;

    if (cam == NULL) {
        return -1;
    }
    return cam->state->dist_mode;
}

u8 Camera_Leaf_0028(void *node) {
    CameraObject *cam = node;

    if (cam == NULL) {
        return 0xFF;
    }
    return cam->state->preset_group;
}

void Camera_Math_0029(void *node) {
    CameraObject *cam = node;
    CameraState *state = cam->state;
    f32 step_scale = PlayerCore_Math_0144() * 0.0181818176f;
    Vec3f *rot_ptr = &state->rot_9c;
    f32 cur_angle;
    f32 target_angle;
    f32 wrapped_angle;
    f32 signed_diff;
    f32 abs_diff;
    f32 turn_rate;
    f32 delta;
    f32 next_angle;
    f32 next_diff;
    f32 abs_delta;
    f64 wrap_check;
    void *work_ptr = NULL;
    CameraWork460 *work460;

    if (step_scale < 0.00999999978f) {
        return;
    }

    cur_angle = PlayerCore_Leaf_0223(rot_ptr);
    PlayerCore_Leaf_0224(rot_ptr);

    memcpy(&work_ptr, &gWorkMem_0460, sizeof(work_ptr));
    work460 = work_ptr;
    target_angle = ((f32)work460->angle_5e + 32768.0f) * 9.58738019e-05f;

    wrapped_angle = cur_angle;
    wrap_check = (f64)(cur_angle - target_angle);
    if (wrap_check > 3.14159265359) {
        wrapped_angle = (f32)(cur_angle - 6.28318530718);
    } else if (wrap_check < -3.14159265359) {
        wrapped_angle = (f32)(cur_angle + 6.28318530718);
    }

    signed_diff = target_angle - wrapped_angle;
    abs_diff = (target_angle < wrapped_angle) ? -signed_diff : signed_diff;

    if ((f64)abs_diff > 2.26892802759) {
        turn_rate = 0.0f;
    } else if ((f64)abs_diff > 1.57079632679) {
        turn_rate = 0.146607652f;
    } else if ((f64)abs_diff < 0.523598775598) {
        turn_rate = 0.0f;
    } else {
        turn_rate = (f32)(((f64)abs_diff - 0.523598775598) * 0.139999997616);
    }

    delta = turn_rate * (step_scale * 0.600000024f);
    if (Camera_Leaf_0104(cam, 7) != 0) {
        if ((f64)abs_diff > 1.57079632679) {
            delta *= 0.5f;
        }
    }

    if (target_angle < wrapped_angle) {
        delta *= -1.0f;
    }

    next_angle = cur_angle + delta;
    next_diff = (next_angle < target_angle) ? -(next_angle - target_angle) : (next_angle - target_angle);
    abs_delta = (delta < 0.0f) ? -delta : delta;

    if (next_diff < abs_delta) {
        PlayerCore_Leaf_0212(rot_ptr, target_angle);
        PlayerCore_Leaf_0214(rot_ptr, 0.0f);
        PlayerCore_Leaf_0213(rot_ptr, 0.0f);
        Camera_Leaf_0017(cam);
        return;
    }

    PlayerCore_Leaf_0214(rot_ptr, 0.0f);
    PlayerCore_Leaf_0213(rot_ptr, delta);
}

void Camera_Step_0030(void *node, s32 step) {
    CameraObject *cam = node;
    CameraState *state = cam->state;

    switch (step) {
        case CAM_STEP_ACTION_0:
            Camera_Leaf_0004(&state->rot_9c, &state->vec_24);
            break;
        case CAM_STEP_ACTION_1:
            Camera_Leaf_0005(&state->rot_9c, &state->vec_18);
            if (Camera_Leaf_0088(cam, 1) == 1) {
                Camera_Leaf_0017(cam);
                Camera_Math_0026(cam);
            }
            if (Camera_Leaf_0088(cam, 2) == 1) {
                Camera_Leaf_0017(cam);
            }
            if (Camera_Leaf_0088(cam, 4) == 1) {
                Camera_Leaf_0017(cam);
            }
            break;
    }
}

s32 Camera_Math_0031(void) {
    Vec3f *obj0 = GfxModel_Leaf_0015(0);
    Vec3f *obj1 = GfxModel_Leaf_0015(1);
    void *raw_work = gWorkMem_0124;
    CameraWork124 *work = raw_work;
    void *raw_mode = &gWorkMem_0445;
    const s16 *mode_ptr = raw_mode;
    f32 threshold = 36.0019989f;
    f32 y0;

    if (obj1 == NULL || obj0 == NULL) {
        return 0;
    }
    if ((work->flags & 0x10U) != 0) {
        return 0;
    }
    if (*mode_ptr == 0x14) {
        threshold = (f32)(threshold + 20.0);
    }

    y0 = obj0->y;
    if (y0 < kFloatConst_0002 && y0 < obj1->y && threshold < (kFloatConst_0002 - work->probe_y)) {
        return 1;
    }
    return 0;
}

void Camera_Math_0032(void *node, void *unused) {
    CameraObject *cam = node;
    CameraState *state = cam->state;
    Vec3f *obj0 = GfxModel_Leaf_0015(0);
    Vec3f *obj1 = GfxModel_Leaf_0015(1);
    CameraWork462 *work462 = gWorkMem_0462;
    f32 diff;
    f32 angle;

    (void)unused;
    if (obj1 != NULL && obj0 != NULL && work462->landing_state != 9) {
        diff = (obj0->y - obj1->y) * -1.0f;
        if (diff > 0.0f) {
            if (diff > 10.0f) {
                diff = 10.0f;
            }
            angle = (f32)(((f64)diff * (1.2217304764 - (f64)state->saved_pitch)) / 10.0) * 0.100000001f;
            PlayerCore_Leaf_0219(&state->rot_9c, angle);
        }
    }
}

void Camera_Math_0033(void *node, void *unused) {
    CameraObject *cam = node;
    CameraState *state = cam->state;
    Vec3f *obj0 = GfxModel_Leaf_0015(0);
    Vec3f *obj1 = GfxModel_Leaf_0015(1);
    CameraWork462 *work462 = gWorkMem_0462;
    f32 diff;
    f32 amount;

    (void)unused;
    if (obj1 != NULL && obj0 != NULL) {
        diff = (obj0->y - obj1->y) * -1.0f;
        if (diff > 0.0f) {
            if (diff > 10.0f) {
                diff = 10.0f;
            }
            amount = (f32)(((f64)diff * (120.0 - (f64)state->saved_dist)) / 10.0) * -0.100000001f;
            if (work462->landing_state == 9) {
                amount *= -1.0f;
            }
            PlayerCore_Leaf_0228(&state->rot_9c, amount);
        }
    }
}

s32 Camera_Math_0034(void *node, void *target) {
    CameraObject *cam = node;
    CameraState *state;
    CameraTargetYaw *yaw_target = target;
    void *raw_work = gWorkMem_0124;
    CameraWork124 *work = raw_work;
    Vec3f dir_a;
    Vec3f dir_b;
    f32 dot;
    f32 abs_dot;
    f32 delta_yaw;

    if (cam == NULL || yaw_target == NULL) {
        return 0;
    }
    state = cam->state;

    if ((work->flags & 0x200U) != 0 &&
        Memory_IsInArenaBounds(work->secondary_hit_ptr) != 0 &&
        (*work->secondary_hit_ptr & 0x800) != 0) {
        return 0;
    }
    if ((f64)work->secondary_height_delta <= -54.0) {
        return 0;
    }

    Archive_Leaf_0097(&dir_a, gWorkMem_0129);
    dot = Archive_Leaf_0103(gStaticData_0561, &dir_a);
    abs_dot = (dot < 0.0f) ? -dot : dot;
    if (abs_dot >= 0.980000019f || abs_dot <= 0.5f) {
        return 0;
    }

    Archive_Leaf_0096(&dir_b, &state->rot_9c, &state->pos_a8);
    dir_b.y = 0.0f;
    Archive_Math_0102(&dir_b, &dir_b);
    delta_yaw = (f32)((f64)Archive_Leaf_0103(&dir_a, &dir_b) * 0.785398163397);
    if (delta_yaw == 0.0f) {
        return 0;
    }

    PlayerCore_Leaf_0220(yaw_target, yaw_target->yaw + delta_yaw);
    return 1;
}

void Camera_Leaf_0035(s32 unused_a, s32 unused_b) {
    (void)unused_a;
    (void)unused_b;
}

s32 Camera_Leaf_0036(void *node) {
    CameraObject *cam = node;
    CameraState *state = cam->state;

    if (state->max_dist < state->look_dist) {
        return 1;
    }
    return 0;
}

void * Camera_Math_0037(void *point_ptr, s32 window_size, void *history_ptr) {
    Vec3f *point = point_ptr;
    Vec3f *history = history_ptr;
    f32 step_dists[10];
    Vec3f diff;
    s32 matched_period = 0;
    s32 total_len;
    s32 i;
    s32 period;
    s32 match_count;
    void *ret_ptr = NULL;

    if (point == NULL || window_size < 2 || window_size >= 6 || history == NULL) {
        return NULL;
    }

    total_len = window_size * 2;
    for (i = 0; i < total_len; i++) {
        if (i < total_len - 1) {
            Archive_Leaf_0096(&diff, &history[i + 1], &history[i]);
            step_dists[i] = Archive_Math_0093(&diff);
        }
    }

    if (total_len >= 4) {
        for (period = window_size; period > 1; period--) {
            match_count = 0;
            for (i = 0; i < period; i++) {
                if (history[i].x == history[period + i].x &&
                    history[i].y == history[period + i].y &&
                    history[i].z == history[period + i].z &&
                    Archive_Math_0093(&history[i]) != 0.0f &&
                    Archive_Math_0093(&history[period + i]) != 0.0f &&
                    step_dists[i] != 0.0f) {
                    match_count++;
                }
            }
            if (match_count == period) {
                matched_period = period;
                break;
            }
        }
    }

    if (matched_period >= 2 &&
        point->x == history[matched_period - 1].x &&
        point->y == history[matched_period - 1].y &&
        point->z == history[matched_period - 1].z) {
        memcpy(&ret_ptr, &matched_period, sizeof(matched_period));
        return ret_ptr;
    }

    for (i = total_len - 1; i > 0; i--) {
        Archive_Leaf_0097(&history[i], &history[i - 1]);
    }
    Archive_Leaf_0097(&history[0], point);
    return NULL;
}

void Camera_Step_0038(void) {
    void *cam_ptr = NULL;
    CameraObject *cam;
    CameraState *state;
    s32 lock_target;
    void *raw_starts = gStaticData_1650;
    void *raw_ends = gStaticData_1651;
    void * const *stage_starts = raw_starts;
    s32 * const *stage_ends = raw_ends;
    s16 stage_idx;
    s32 zone_result = 0;

    memcpy(&cam_ptr, &gGameState.state_field_2B6C, sizeof(cam_ptr));
    cam = cam_ptr;
    state = cam->state;

    if (gGameState.state_field_295C == 0 || state->target == NULL) {
        return;
    }
    if (state->mode != 0 && state->mode != 8) {
        return;
    }
    if (state->sub_mode != 0x30 && state->sub_mode != 0x31 &&
        state->sub_mode != 0x32 && state->sub_mode != 0x33) {
        PlayerCore_Step_0106(cam_ptr, 0);
        return;
    }

    lock_target = Camera_Step_0046(cam_ptr);
    state->lock_target = lock_target;
    if (lock_target != 0) {
        if (PlayerCore_Leaf_0108(cam_ptr) == 0) {
            PlayerCore_Leaf_0107(cam_ptr, 0);
            PlayerCore_Step_0106(cam_ptr, 1);
        }
        return;
    }

    stage_idx = gGameState.stage_overlay_index;
    if (stage_ends[stage_idx] != NULL) {
        zone_result = Camera_Step_0039(
            gGameState.state_field_2B6C,
            stage_starts[stage_idx],
            *stage_ends[stage_idx]
        );
    }

    if (zone_result == 0) {
        PlayerCore_Leaf_0107(cam_ptr, 0);
        PlayerCore_Step_0106(cam_ptr, 0);
    } else if (PlayerCore_Leaf_0108(cam_ptr) == 0) {
        PlayerCore_Leaf_0107(cam_ptr, zone_result);
        PlayerCore_Step_0106(cam_ptr, 1);
    }
}

s32 Camera_Step_0039(s32 cam_handle, void *zones_start, s32 zones_end_val) {
    CameraZoneDesc *cur = zones_start;
    CameraZoneDesc *best_zone = NULL;
    void *zones_end_ptr = NULL;
    void *work_ptr = NULL;
    CameraWork460 *work460;
    Vec3f player_pos;
    s32 best_priority = 0;
    s32 in_zone;
    s32 ret_val = 0;

    if (cam_handle == 0 || cur == NULL) {
        return 0;
    }

    memcpy(&work_ptr, &gWorkMem_0460, sizeof(work_ptr));
    work460 = work_ptr;
    Archive_Leaf_0097(&player_pos, &work460->pos_50);

    memcpy(&zones_end_ptr, &zones_end_val, sizeof(zones_end_ptr));
    while (cur != zones_end_ptr) {
        switch (cur->shape_type) {
            case CAM_ZONE_SHAPE_OBB:
                in_zone = Camera_Math_0041(&player_pos, &cur->center, &cur->extents, cur->yaw);
                break;
            case CAM_ZONE_SHAPE_SPHERE:
                in_zone = Camera_Leaf_0042(&player_pos, &cur->center, cur->extents.x);
                break;
            case CAM_ZONE_SHAPE_CYLINDER:
                in_zone = (s32)Camera_Leaf_0043(&player_pos, &cur->center, cur->extents.x, cur->extents.y);
                break;
            case CAM_ZONE_SHAPE_BOX_XZ:
                in_zone = (s32)Camera_Leaf_0044(&player_pos, &cur->center, cur->extents.x, cur->extents.y);
                break;
            case CAM_ZONE_SHAPE_CIRCLE_XZ:
                in_zone = Camera_Leaf_0045(&player_pos, &cur->center, cur->extents.x);
                break;
            default:
                in_zone = 0;
                break;
        }

        switch (cur->condition) {
            case CAM_ZONE_COND_1:
            case CAM_ZONE_COND_2:
                if (WorldGen_Step_0153() == 0) {
                    in_zone = 0;
                }
                break;
            case CAM_ZONE_COND_3:
                if (CoreObj_Leaf_0106(gWorkMem_0431, 0x154) == 0) {
                    in_zone = 0;
                }
                break;
            case CAM_ZONE_COND_4:
                if (CoreObj_Leaf_0106(gWorkMem_0431, 0x286) == 0) {
                    in_zone = 0;
                }
                break;
            case CAM_ZONE_COND_5:
                if (CoreObj_Leaf_0106(gWorkMem_0431, 0x224) != 0) {
                    in_zone = 0;
                }
                break;
            case CAM_ZONE_COND_6:
                if (CoreObj_Leaf_0106(gWorkMem_0431, 0x258) != 0) {
                    in_zone = 0;
                }
                break;
            case CAM_ZONE_COND_7:
                if (PlayerCore_Leaf_0143() != 1) {
                    in_zone = 0;
                }
                break;
            default:
                break;
        }

        if (in_zone == 1 && best_priority < (s32)cur->priority) {
            best_priority = (s32)cur->priority;
            best_zone = cur;
        }
        cur++;
    }

    if (best_zone != NULL) {
        memcpy(&ret_val, &best_zone, sizeof(ret_val));
    }
    return ret_val;
}

void Camera_Math_0040(void *dst_ptr, void *src_ptr, f32 angle_deg) {
    Vec3f *dst = dst_ptr;
    Vec3f *src = src_ptr;
    f32 src_x = src->x;
    f32 src_z = src->z;
    f32 rad = (f32)(((f64)angle_deg * 3.14159265359) / 180.0);
    f32 cos_val = guRotateF(rad);
    f32 sin_val = __osSdkHelper_008(rad);
    f32 sin_val_2;
    f32 cos_val_2;

    dst->x = (sin_val * src_z) + (src_x * cos_val);
    sin_val_2 = __osSdkHelper_008(rad);
    cos_val_2 = guRotateF(rad);
    dst->z = (src_x * sin_val_2) - (cos_val_2 * src_z);
    dst->y = src->y;
}

s32 Camera_Math_0041(void *pt_a, void *pt_b, void *half_extents_ptr, f32 yaw_deg) {
    Vec3f *ext = half_extents_ptr;
    Vec3f diff;
    f32 abs_x;
    f32 abs_y;
    f32 abs_z;

    if (pt_a == NULL || pt_b == NULL || ext == NULL) {
        return 0;
    }

    Archive_Leaf_0096(&diff, pt_a, pt_b);
    if (yaw_deg != 0.0f) {
        Camera_Math_0040(&diff, &diff, -yaw_deg);
    }

    abs_x = (diff.x < 0.0f) ? -diff.x : diff.x;
    if (abs_x < ext->x) {
        abs_y = (diff.y < 0.0f) ? -diff.y : diff.y;
        if (abs_y < ext->y) {
            abs_z = (diff.z < 0.0f) ? -diff.z : diff.z;
            if (abs_z < ext->z) {
                return 1;
            }
        }
    }
    return 0;
}

s32 Camera_Leaf_0042(void *pt_a_ptr, void *pt_b_ptr, f32 radius) {
    Vec3f *pt_a = pt_a_ptr;
    Vec3f *pt_b = pt_b_ptr;
    f32 dx;
    f32 dy;
    f32 dz;

    if (pt_a == NULL || pt_b == NULL || radius <= 0.0f) {
        return 0;
    }
    dz = pt_a->z - pt_b->z;
    dx = pt_a->x - pt_b->x;
    dy = pt_a->y - pt_b->y;
    if (((dz * dz) + ((dx * dx) + (dy * dy))) <= (radius * radius)) {
        return 1;
    }
    return 0;
}

f32 Camera_Leaf_0043(void *pt_a_ptr, void *pt_b_ptr, f32 radius, f32 half_height) {
    Vec3f *pt_a = pt_a_ptr;
    Vec3f *pt_b = pt_b_ptr;
    f32 dy;
    f32 dx;
    f32 dz;

    if (pt_a == NULL || pt_b == NULL || radius <= 0.0f || half_height <= 0.0f) {
        return 0.0f;
    }
    dy = pt_a->y - pt_b->y;
    if (dy < 0.0f) {
        dy = -dy;
    }
    if (dy < half_height) {
        dz = pt_a->z - pt_b->z;
        dx = pt_a->x - pt_b->x;
        if (((dz * dz) + (dx * dx)) <= (radius * radius)) {
            return 1.0f;
        }
    }
    return 0.0f;
}

f32 Camera_Leaf_0044(void *pt_a_ptr, void *pt_b_ptr, f32 half_x, f32 half_z) {
    Vec3f *pt_a = pt_a_ptr;
    Vec3f *pt_b = pt_b_ptr;
    f32 dx;
    f32 dz;

    if (pt_a == NULL || pt_b == NULL || half_x == 0.0f || half_z == 0.0f) {
        return 0.0f;
    }
    dx = pt_a->x - pt_b->x;
    if (dx < 0.0f) {
        dx = -dx;
    }
    if (dx < half_x) {
        dz = pt_a->z - pt_b->z;
        if (dz < 0.0f) {
            dz = -dz;
        }
        if (dz < half_z) {
            return 1.0f;
        }
    }
    return 0.0f;
}

s32 Camera_Leaf_0045(void *pt_a_ptr, void *pt_b_ptr, f32 radius) {
    Vec3f *pt_a = pt_a_ptr;
    Vec3f *pt_b = pt_b_ptr;
    f32 dx;
    f32 dz;

    if (pt_a == NULL || pt_b == NULL || radius <= 0.0f) {
        return 0;
    }
    dz = pt_a->z - pt_b->z;
    dx = pt_a->x - pt_b->x;
    if (((dz * dz) + (dx * dx)) <= (radius * radius)) {
        return 1;
    }
    return 0;
}

s32 Camera_Step_0046(void *node) {
    void *raw_work = gWorkMem_0124;
    CameraWork124 *work = raw_work;
    u32 flags = work->flags;
    u32 target_handle;
    void *target_ptr = NULL;
    CvlObjectNode *target;
    s32 valid_arena = 0;
    s32 res = 0;

    (void)node;
    if ((flags & 0x2000U) != 0 && Memory_IsInArenaBounds(work->primary_hit_ptr) != 0) {
        valid_arena = 1;
    } else if ((flags & 0x200U) != 0 && Memory_IsInArenaBounds(work->secondary_hit_ptr) != 0) {
        valid_arena = 1;
    }
    if (!valid_arena) {
        return 0;
    }

    target_handle = gWorkMem_0126;
    if (target_handle == 0) {
        target_handle = gWorkMem_0128;
        if (target_handle == 0) {
            return 0;
        }
    }

    memcpy(&target_ptr, &target_handle, sizeof(target_ptr));
    target = target_ptr;

    if (gGameState.stage_overlay_index == 0x1D) {
        if ((target->kind_id & 0x800U) != 0 &&
            (target->kind_id & 0x7FFU) == 0x239U &&
            target->work_param != 0 &&
            gGameState.state_field_2B58 != 0) {
            memcpy(&res, &target_handle, sizeof(res));
            return res;
        }
    }
    if (gGameState.stage_overlay_index == 7) {
        if ((target->kind_id & 0x800U) != 0 &&
            (target->kind_id & 0x7FFU) == 0x1FEU &&
            target->work_param != 0) {
            memcpy(&res, &target_handle, sizeof(res));
            return res;
        }
    }
    return 0;
}

s32 Camera_Leaf_0047(void *node) {
    CameraObject *cam = node;

    if (cam == NULL) {
        return 0;
    }
    return cam->state->lock_target;
}

void Camera_Step_0048(void *node) {
    CameraObject *cam = node;
    CameraState *state;
    CameraZoneDesc *zone;
    u8 mode;

    if (cam == NULL) {
        return;
    }
    state = cam->state;
    zone = state->active_zone;

    if (state->lock_target != 0) {
        state->target->state->mode = 3;
        PlayerCore_Math_0186(cam);
        return;
    }
    if (zone == NULL) {
        return;
    }

    mode = (u8)state->slots[zone->zone_id].mode;
    switch (mode) {
        case CAM_SLOT_MODE_1:
        case CAM_SLOT_MODE_18:
            state->target->state->mode = 3;
            PlayerCore_Math_0175(cam);
            break;
        case CAM_SLOT_MODE_2:
            PlayerCore_Math_0176(cam);
            break;
        case CAM_SLOT_MODE_3:
        case CAM_SLOT_MODE_4:
            state->target->state->mode = 3;
            PlayerCore_Math_0180(cam);
            break;
        case CAM_SLOT_MODE_5:
            PlayerCore_Math_0177(cam);
            break;
        case CAM_SLOT_MODE_6:
            PlayerCore_Math_0178(cam);
            break;
        case CAM_SLOT_MODE_7:
        case CAM_SLOT_MODE_15:
            PlayerCore_Math_0179(cam);
            break;
        case CAM_SLOT_MODE_8:
        case CAM_SLOT_MODE_17:
        case CAM_SLOT_MODE_19:
        case CAM_SLOT_MODE_20:
            state->target->state->mode = 3;
            PlayerCore_Math_0181(cam);
            break;
        case CAM_SLOT_MODE_9:
        case CAM_SLOT_MODE_10:
        case CAM_SLOT_MODE_12:
        case CAM_SLOT_MODE_13:
        case CAM_SLOT_MODE_14:
            state->target->state->mode = 5;
            PlayerCore_Math_0181(cam);
            break;
        case CAM_SLOT_MODE_11:
            PlayerCore_Math_0184(cam);
            break;
        case CAM_SLOT_MODE_16:
            PlayerCore_Math_0185(cam);
            break;
        default:
            break;
    }
}

s32 Camera_Math_0049(void *node, void *cmd_list_ptr) {
    CameraObject *cam = node;
    CameraState *state;
    CameraCmdEntry **cmd_list = cmd_list_ptr;
    CameraCmdEntry *cmd;
    s32 slot_idx = 0;

    if (cam == NULL || cmd_list == NULL) {
        return 0;
    }
    state = cam->state;
    cmd = *cmd_list;
    if (cmd == NULL) {
        return 0;
    }

    while (cmd->cmd_type != 0 && slot_idx < 0x1E) {
        CameraSlot *slot;
        s32 next_slot = slot_idx + 1;
        s32 vecs_addr = 0;

        switch (cmd->cmd_type) {
            case CAM_SLOT_MODE_1:
            case CAM_SLOT_MODE_16:
            case CAM_SLOT_MODE_18:
                slot = &state->slots[next_slot];
                slot->data.vec.pos_a = cmd->vecs->pos_a;
                slot->mode = (u32)cmd->cmd_type;
                slot->param = cmd->param;
                break;
            case CAM_SLOT_MODE_2:
            case CAM_SLOT_MODE_5:
            case CAM_SLOT_MODE_7:
            case CAM_SLOT_MODE_11:
            case CAM_SLOT_MODE_15:
                slot = &state->slots[next_slot];
                slot->data.vec.pos_a = cmd->vecs->pos_a;
                slot->data.vec.pos_b = cmd->vecs->pos_b;
                slot->mode = (u32)cmd->cmd_type;
                slot->param = cmd->param;
                break;
            case CAM_SLOT_MODE_6:
                slot = &state->slots[next_slot];
                slot->mode = (u32)cmd->cmd_type;
                slot->param = cmd->param;
                break;
            case CAM_SLOT_MODE_3:
            case CAM_SLOT_MODE_4:
            case CAM_SLOT_MODE_8:
            case CAM_SLOT_MODE_9:
            case CAM_SLOT_MODE_10:
            case CAM_SLOT_MODE_12:
            case CAM_SLOT_MODE_13:
            case CAM_SLOT_MODE_14:
            case CAM_SLOT_MODE_17:
            case CAM_SLOT_MODE_19:
            case CAM_SLOT_MODE_20:
                if (cmd->blend_count != 0) {
                    memcpy(&vecs_addr, &cmd->vecs, sizeof(vecs_addr));
                    Camera_Math_0051(
                        cam,
                        (u32)next_slot,
                        (s16)cmd->blend_count,
                        vecs_addr,
                        cmd->cmd_type,
                        cmd->param
                    );
                }
                break;
            default:
                break;
        }

        slot_idx = next_slot;
        cmd++;
    }
    return 0;
}

u8 Camera_Leaf_0050(void *node) {
    CameraObject *cam = node;
    CameraState *state;
    CameraZoneDesc *zone;

    if (cam == NULL) {
        return 0;
    }
    state = cam->state;
    zone = state->active_zone;
    if (zone == NULL) {
        return 0;
    }
    return (u8)state->slots[zone->zone_id].mode;
}

s32 Camera_Math_0051(void *node, u32 slot_idx, s16 count, s32 points_addr, u8 mode, s32 param) {
    CameraObject *cam = node;
    CameraSlot *slot;

    if (cam != NULL && slot_idx < 0x1F) {
        slot = &cam->state->slots[slot_idx];
        slot->data.ctrl.active = 1;
        slot->data.ctrl.count = count;
        slot->data.ctrl.points_addr = points_addr;
        slot->data.ctrl.weight = 0.5f;
        slot->data.ctrl.length = Camera_Math_0060(&slot->data.ctrl);
        slot->mode = (u32)mode;
        slot->param = param;
    }
    return 0;
}

void Camera_Leaf_0052(void *out_ptr, void *ctrl_pts_ptr, f32 tension, f32 t) {
    Vec3f *out = out_ptr;
    Vec3f *pts = ctrl_pts_ptr;
    f32 t2 = t * t;
    f32 t3 = t2 * t;
    f32 b3 = (t3 - t2) * tension;
    f32 b0 = (((2.0f * t2) - t3) - t) * tension;
    f32 b1 = ((2.0f - tension) * t3) + ((tension - 3.0f) * t2) + 1.0f;
    f32 b2 = ((tension - 2.0f) * t3) + ((3.0f - (2.0f * tension)) * t2) + (tension * t);

    out->x = (pts[3].x * b3) + ((pts[0].x * b0) + (pts[1].x * b1) + (pts[2].x * b2));
    out->y = (pts[3].y * b3) + ((pts[0].y * b0) + (pts[1].y * b1) + (pts[2].y * b2));
    out->z = (pts[3].z * b3) + ((pts[0].z * b0) + (pts[1].z * b1) + (pts[2].z * b2));
}
