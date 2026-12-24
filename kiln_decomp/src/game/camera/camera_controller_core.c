/* Core camera controller update, preset selection, clamping, and target tracking routines. */
#include "game_api.h"
#include "camera/camera_controller_core.h"

#define CAMERA_YAW_STEP_RAD       0.010471975f
#define CAMERA_YAW_SENTINEL       (-65536.0f)
#define CAMERA_PI                 3.14159265359
#define CAMERA_TWO_PI             6.28318530718
#define CAMERA_HALF_PI            1.57079632679
#define CAMERA_SIXTH_PI           0.523598775598
#define CAMERA_EASE_INV_15        0.0666666666667

s32 Camera_Math_0001(void *rig_ptr, f32 target, f32 rate) {
    CameraRig *rig = rig_ptr;
    f32 cur_val;
    f32 diff;
    f32 abs_diff;

    if (rig == NULL) {
        return 0;
    }
    cur_val = rig->dist_4c;
    diff = cur_val - target;
    abs_diff = (cur_val < target) ? -diff : diff;
    if (abs_diff < kFloatConst_0229) {
        PlayerCore_Leaf_0226(rig, target);
        return 0;
    }
    PlayerCore_Leaf_0226(rig, cur_val - (diff * rate));
    return 1;
}

f32 Camera_Leaf_0002(void *out_ptr, void *rig_ptr, f32 value) {
    f32 *out = out_ptr;
    CameraRig *rig = rig_ptr;
    f32 clamped = 0.0f;

    if ((rig != NULL) && (out != NULL)) {
        if (rig->max_dist_28 < value) {
            clamped = rig->max_dist_28;
        } else if (value < rig->min_dist_24) {
            clamped = rig->min_dist_24;
        } else {
            clamped = value;
        }
        *out = clamped;
    }
    return clamped;
}

s32 Camera_Leaf_0003(void *rig_ptr, f32 fov) {
    CameraRig *rig = rig_ptr;
    void *raw_target_slot = &gStaticData_1622;
    CameraFovTarget *const *target_slot = raw_target_slot;
    CameraFovTarget *target;

    if (rig != NULL) {
        if (fov > 80.0f) {
            rig->fov_48 = 80.0f;
        } else if (fov < 30.0f) {
            rig->fov_48 = 30.0f;
        } else {
            rig->fov_48 = fov;
        }
        target = *target_slot;
        if (target != NULL) {
            *target->fov_ptr = rig->fov_48;
        }
    }
    return 0;
}

void Camera_Leaf_0004(void *rig_ptr, void *src_ptr) {
    CameraRig *rig = rig_ptr;
    Vec3f *src = src_ptr;

    if ((rig != NULL) && (src != NULL)) {
        rig->eye.x = src->x;
        rig->eye.y = src->y;
        rig->eye.z = src->z;
    }
}

void Camera_Leaf_0005(void *rig_ptr, void *src_ptr) {
    CameraRig *rig = rig_ptr;
    Vec3f *src = src_ptr;

    if ((rig != NULL) && (src != NULL)) {
        rig->look_at.x = src->x;
        rig->look_at.y = src->y;
        rig->look_at.z = src->z;
    }
}

void Camera_Math_0006(void *rig_ptr) {
    f32 *value = rig_ptr;

    if (value != NULL) {
        *value = 0.0f;
        PlayerCore_Leaf_0215(rig_ptr, 0.0f);
        PlayerCore_Leaf_0220(rig_ptr, 0.0f);
    }
}

void Camera_Math_0007(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    void *raw_stage_idx = &gWorkMem_0445;
    const s16 *stage_idx_ptr = raw_stage_idx;
    void *raw_mode_map = &gStaticData_1692;
    const u8 *mode_map = raw_mode_map;
    void *raw_presets = &gStaticData_1647;
    CameraPreset *const *presets = raw_presets;
    void *raw_dist_table = &gStaticData_1646;
    CameraDistEntry *const *dist_table = raw_dist_table;
    CameraPreset *preset;
    CameraControllerData *ctrl;
    CameraDistEntry *dist_entry;
    s32 dist_mode = 0;
    f32 target_dist;
    f32 target_pitch;

    if (cam == NULL) {
        return;
    }
    preset = presets[mode_map[*stage_idx_ptr]];
    ctrl = cam->ctrl;

    PlayerCore_Leaf_0107(cam, 0);
    ctrl->flags_00 = 0;
    ctrl->active_flag_560 = 0;
    ctrl->state_564 = 0;
    Camera_Leaf_0017(cam);
    ctrl->lock_flag_56d = 0;
    ctrl->preset_group_574 = preset->group_id;
    memcpy(&dist_mode, &gStaticData_1629, sizeof(dist_mode));
    ctrl->dist_mode_56e = (s8)dist_mode;
    Camera_Leaf_0087(cam);
    ctrl->timer_570 = 0;
    ctrl->sub_mode_575 = 0;
    Camera_Leaf_0103(cam);
    Camera_Leaf_0101();
    ctrl->cutscene_lock = 0;
    ctrl->snap_reset_flag = 0;
    ctrl->target_dist_578 = 0.0f;
    ctrl->target_pitch_57c = 0.0f;
    ctrl->rig.dist_4c = 6.0f;

    dist_entry = dist_table[ctrl->preset_group_574];
    target_dist = dist_entry->dist[ctrl->dist_mode_56e];
    target_pitch = dist_entry->pitch[ctrl->dist_mode_56e];

    Camera_Leaf_0002(&ctrl->saved_dist_f0, &ctrl->rig, target_dist);
    PlayerCore_Leaf_0222(&ctrl->saved_dist_f0, target_pitch);
    Camera_Leaf_0004(&ctrl->rig, &ctrl->look_init_24);
    Camera_Leaf_0005(&ctrl->rig, &ctrl->eye_init_18);
    PlayerCore_Leaf_0227(&ctrl->rig, 0.0f);
    PlayerCore_Leaf_0228(&ctrl->rig, 0.0f);
    PlayerCore_Leaf_0229(&ctrl->rig, preset->rig_param_00);
    PlayerCore_Leaf_0230(&ctrl->rig, preset->rig_param_04);
    PlayerCore_Leaf_0218(&ctrl->rig, 0.0f);
    PlayerCore_Leaf_0219(&ctrl->rig, 0.0f);
    PlayerCore_Leaf_0213(&ctrl->rig, 0.0f);
    PlayerCore_Leaf_0214(&ctrl->rig, 0.0f);
    Camera_Leaf_0003(&ctrl->rig, preset->fov_08);
    PlayerCore_Leaf_0211(&ctrl->rig);
    Camera_Math_0025(cam);
    Camera_Math_0026(cam);
    Camera_Math_0024(cam);
    PlayerCore_Math_0206(&ctrl->rig, &ctrl->rig.look_at, &ctrl->rig, &ctrl->saved_dist_f0, NULL);
    Camera_Leaf_0095();
    Camera_Leaf_0089();
}

void Camera_Math_0008(void *cam_ptr, s32 rate_normal, s32 rate_transition) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl;
    f32 rate_normal_f = 0.0f;
    f32 rate_trans_f = 0.0f;
    f32 target_dist;
    f32 diff;
    f32 abs_diff;

    if (cam == NULL) {
        return;
    }
    ctrl = cam->ctrl;
    memcpy(&rate_normal_f, &rate_normal, sizeof(rate_normal_f));
    memcpy(&rate_trans_f, &rate_transition, sizeof(rate_trans_f));

    target_dist = ctrl->target_dist_578;
    if (target_dist != 0.0f) {
        diff = target_dist - ctrl->rig.dist_4c;
        abs_diff = (target_dist < ctrl->rig.dist_4c) ? -diff : diff;
        if ((f64)abs_diff < 0.01) {
            PlayerCore_Leaf_0226(&ctrl->rig, target_dist);
        } else {
            Camera_Math_0001(&ctrl->rig, ctrl->saved_dist_f0, rate_trans_f);
        }
    } else {
        Camera_Math_0001(&ctrl->rig, ctrl->saved_dist_f0, rate_normal_f);
    }

    target_dist = ctrl->target_dist_578;
    if (target_dist != 0.0f) {
        diff = target_dist - ctrl->rig.look_dist_18;
        abs_diff = (target_dist < ctrl->rig.look_dist_18) ? -diff : diff;
        if ((f64)abs_diff < 0.01) {
            PlayerCore_Leaf_0225(&ctrl->rig, target_dist);
            ctrl->target_dist_578 = 0.0f;
            return;
        }
        PlayerCore_Math_0231(&ctrl->rig, ctrl->saved_dist_f0, rate_trans_f);
        return;
    }
    PlayerCore_Math_0231(&ctrl->rig, ctrl->saved_dist_f0, rate_normal_f);
}

void Camera_Math_0009(void *cam_ptr, f32 rate_normal, f32 rate_transition) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl;
    f32 target_pitch;
    f32 diff;
    f32 abs_diff;

    if (cam == NULL) {
        return;
    }
    ctrl = cam->ctrl;
    target_pitch = ctrl->target_pitch_57c;
    if (target_pitch != 0.0f) {
        diff = target_pitch - ctrl->rig.pitch_30;
        abs_diff = (target_pitch < ctrl->rig.pitch_30) ? -diff : diff;
        if ((f64)abs_diff < 0.00174532925199) {
            PlayerCore_Leaf_0217(&ctrl->rig, target_pitch);
            ctrl->target_pitch_57c = 0.0f;
            return;
        }
        PlayerCore_Math_0221(&ctrl->rig, ctrl->saved_pitch_f8, rate_transition);
        return;
    }
    PlayerCore_Math_0221(&ctrl->rig, ctrl->saved_pitch_f8, rate_normal);
}

void Camera_Math_0010(void *cam_ptr, s32 rate) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl;
    Vec3f delta;
    Vec3f horiz;
    f32 rate_f = 0.0f;
    s16 angle;

    if (cam == NULL) {
        return;
    }
    ctrl = cam->ctrl;
    memcpy(&rate_f, &rate, sizeof(rate_f));
    Archive_Leaf_0096(&delta, &ctrl->rig.look_at, &ctrl->rig);
    horiz.x = delta.x;
    horiz.y = 0.0f;
    horiz.z = delta.z;
    Archive_Math_0102(&horiz, &horiz);
    angle = CoreObj_Math_0112(-delta.z, delta.x);
    PlayerCore_Math_0216(&ctrl->rig, (f32)angle * kFloatConst_0230, rate_f);
}

s32 Camera_Step_0011(void *cam_ptr) {
    (void)cam_ptr;
    if (PlayerCore_Step_0140() != 0) {
        return 0;
    }
    return 1;
}

s32 Camera_Step_0012(void *cam_ptr, s32 pad_index) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    void *raw_pads = &gWorkMem_0423;
    const CameraPadEntry *pads = raw_pads;
    u16 held;

    if (Camera_Step_0011(cam) == 0) {
        return 0;
    }
    held = pads[pad_index].buttons;
    if ((held & 0x100U) && !(held & 0x20U)) {
        PlayerCore_Leaf_0214(&ctrl->rig, CAMERA_YAW_STEP_RAD);
        PlayerCore_Leaf_0210(&ctrl->rig, 8);
        return 1;
    }
    if ((held & 0x200U) && !(held & 0x20U)) {
        PlayerCore_Leaf_0214(&ctrl->rig, -CAMERA_YAW_STEP_RAD);
        PlayerCore_Leaf_0210(&ctrl->rig, 8);
        return 1;
    }
    return 0;
}

s32 Camera_Math_0013(void *cam_ptr, s32 pad_index) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    void *raw_dist_table = &gStaticData_1646;
    CameraDistEntry *const *dist_table = raw_dist_table;
    CameraDistEntry *dist_entry = dist_table[ctrl->preset_group_574];
    void *raw_pads = &gWorkMem_0424;
    const CameraPadEntry *pads = raw_pads;
    f32 target_dist;
    f32 target_pitch;
    f32 diff;
    f32 abs_diff;
    u16 pressed;
    s32 mode_val;

    if (Camera_Step_0011(cam) == 0) {
        return 0;
    }
    if (dist_entry == NULL) {
        return 0;
    }

    target_dist = dist_entry->dist[ctrl->dist_mode_56e];
    target_pitch = dist_entry->pitch[ctrl->dist_mode_56e];
    Camera_Leaf_0002(&ctrl->saved_dist_f0, &ctrl->rig, target_dist);
    PlayerCore_Leaf_0222(&ctrl->saved_dist_f0, target_pitch);

    diff = ctrl->rig.dist_4c - target_dist;
    abs_diff = (ctrl->rig.dist_4c < target_dist) ? -diff : diff;
    if ((target_dist * kFloatConst_0231) < abs_diff) {
        return 0;
    }

    pressed = pads[pad_index].buttons;
    if (pressed & 0x800U) {
        ctrl->dist_mode_56e = (s8)(ctrl->dist_mode_56e - 1);
        if (ctrl->dist_mode_56e < 0) {
            ctrl->dist_mode_56e = 2;
        }
        ctrl->target_dist_578 = dist_entry->dist[ctrl->dist_mode_56e];
        ctrl->target_pitch_57c = dist_entry->pitch[ctrl->dist_mode_56e];
    } else if (pressed & 0x400U) {
        ctrl->dist_mode_56e = (s8)(ctrl->dist_mode_56e + 1);
        if (ctrl->dist_mode_56e >= 3) {
            ctrl->dist_mode_56e = 0;
        }
        ctrl->target_dist_578 = dist_entry->dist[ctrl->dist_mode_56e];
        ctrl->target_pitch_57c = dist_entry->pitch[ctrl->dist_mode_56e];
    }
    mode_val = ctrl->dist_mode_56e;
    memcpy(&gStaticData_1629, &mode_val, sizeof(mode_val));
    return 0;
}

s32 Camera_Leaf_0014(void *unused) {
    s32 mode_val = 0;

    (void)unused;
    memcpy(&mode_val, &gStaticData_1629, sizeof(mode_val));
    return mode_val;
}

s32 Camera_Step_0015(void) {
    void *raw_input = &gWorkMem_0110;
    const CameraInputBlock *input = raw_input;
    void *raw_mode = NULL;
    void *raw_cam = NULL;
    CameraControllerCoreCameraObject *cam_490;
    s32 active;

    active = (PlayerCore_Leaf_0124() != 0) ? 1 : 0;
    if (active != 0) {
        if ((input->status_04 == 0U) || ((input->flags_06 & 0x20U) == 0U)) {
            CameraModeState *mode_state;
            memcpy(&raw_mode, &gWorkMem_0459, sizeof(raw_mode));
            mode_state = raw_mode;
            active = (mode_state->mode_09 != 0x0BU) ? 1 : 0;
        } else {
            active = 0;
        }
    }
    memcpy(&raw_cam, &gWorkMem_0490, sizeof(raw_cam));
    cam_490 = raw_cam;
    return (s32)((cam_490->ctrl->status_flags_98 >> 31) | (u32)active);
}

void Camera_Math_0016(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    void *raw_obj_2b6c = NULL;
    void *raw_player = NULL;
    void *raw_target_obj = gGameState.state_field_2960;
    CameraControllerCoreCameraObject *obj_2b6c;
    CameraPlayerState *player;
    CameraTargetObj *target_obj = raw_target_obj;
    s32 suppress_lock;

    memcpy(&raw_obj_2b6c, &gGameState.state_field_2B6C, sizeof(raw_obj_2b6c));
    obj_2b6c = raw_obj_2b6c;
    suppress_lock = (obj_2b6c->ctrl->mode_04 == 0x31) && (obj_2b6c->ctrl->flags_00 == 0);

    if (suppress_lock == 0) {
        memcpy(&raw_player, &gGameState.state_field_2968, sizeof(raw_player));
        player = raw_player;
        if (((player->flags_244 | player->flags_1f4) >> 29) != 0U) {
            if ((player->sub_1fc != NULL) && (player->sub_1fc->target_24 != NULL)) {
                Vec3f player_pos;
                Vec3f diff;
                s16 angle;

                Archive_Leaf_0097(&player_pos, &target_obj->pos_50);
                Archive_Leaf_0096(&diff, &player_pos, &player->sub_1fc->target_24->pos_50);
                angle = CoreObj_Math_0112(-diff.z, diff.x);
                ctrl->saved_yaw_568 = (f32)angle * kFloatConst_0232;
                return;
            }
        }
    }
    ctrl->saved_yaw_568 = ((f32)target_obj->yaw_5e + 32768.0f) * kFloatConst_0233;
}

s32 Camera_Leaf_0017(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;

    ctrl->lock_flag_56d = 0;
    ctrl->saved_yaw_568 = CAMERA_YAW_SENTINEL;
    return 0;
}

s32 Camera_Leaf_0018(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;

    if (cam->ctrl->saved_yaw_568 != CAMERA_YAW_SENTINEL) {
        return 1;
    }
    return 0;
}

s32 Camera_Math_0019(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    CameraRig *rig = &ctrl->rig;
    f32 cur_yaw;
    f32 target_yaw;
    f32 step;
    f32 next_yaw;
    f64 wrap_diff;
    f32 rem_diff;
    f32 abs_step;

    cur_yaw = PlayerCore_Leaf_0223(rig);
    PlayerCore_Leaf_0224(rig);
    if (Camera_Step_0011(cam) == 0) {
        return 0;
    }
    target_yaw = ctrl->saved_yaw_568;
    if (target_yaw == CAMERA_YAW_SENTINEL) {
        return 0;
    }
    PlayerCore_Leaf_0210(rig, 8);
    step = Camera_Math_0021(cur_yaw, target_yaw);
    next_yaw = cur_yaw + step;
    wrap_diff = (f64)(next_yaw - target_yaw);
    if (wrap_diff > CAMERA_PI) {
        next_yaw = (f32)((f64)next_yaw - CAMERA_TWO_PI);
    } else if (wrap_diff < -CAMERA_PI) {
        next_yaw = (f32)((f64)next_yaw + CAMERA_TWO_PI);
    }
    rem_diff = (next_yaw < target_yaw) ? -(next_yaw - target_yaw) : (next_yaw - target_yaw);
    abs_step = (step < 0.0f) ? -step : step;
    if (rem_diff <= abs_step) {
        PlayerCore_Leaf_0212(rig, target_yaw);
        PlayerCore_Leaf_0214(rig, 0.0f);
        PlayerCore_Leaf_0213(rig, 0.0f);
        Camera_Leaf_0017(cam);
    } else {
        PlayerCore_Leaf_0214(rig, 0.0f);
        PlayerCore_Leaf_0213(rig, step);
    }
    return 1;
}

s32 Camera_Leaf_0020(void) {
    void *raw_player = NULL;
    CameraPlayerState *player;

    memcpy(&raw_player, &gGameState.state_field_2968, sizeof(raw_player));
    player = raw_player;
    if ((player->flags_04 & 0x10000000U) || (player->flags_04 & 0x08000000U) ||
        ((player->flags_00 & 0x04000000U) && (gGameState.state_field_28C4 & 8))) {
        return 1;
    }
    return 0;
}

f32 Camera_Math_0021(f32 cur_yaw, f32 target_yaw) {
    f64 wrap_diff = (f64)(cur_yaw - target_yaw);
    f32 abs_diff;
    f32 step;

    if (wrap_diff > CAMERA_PI) {
        cur_yaw = (f32)((f64)cur_yaw - CAMERA_TWO_PI);
    } else if (wrap_diff < -CAMERA_PI) {
        cur_yaw = (f32)((f64)cur_yaw + CAMERA_TWO_PI);
    }

    if (((PlayerCore_Math_0144() * kFloatConst_0234) < kFloatConst_0235) || (Camera_Leaf_0020() == 1)) {
        abs_diff = (target_yaw < cur_yaw) ? -(target_yaw - cur_yaw) : (target_yaw - cur_yaw);
        if (abs_diff < kFloatConst_0236) {
            step = 0.0f;
        } else {
            step = kFloatConst_0237;
        }
    } else {
        f32 delta = target_yaw - cur_yaw;
        f32 abs_delta = (target_yaw < cur_yaw) ? -delta : delta;
        f32 base_step;

        if ((f64)abs_delta > CAMERA_HALF_PI) {
            base_step = kFloatConst_0238;
        } else {
            base_step = (f32)(((f64)abs_delta + CAMERA_SIXTH_PI) * CAMERA_EASE_INV_15);
        }
        step = base_step * 0.5f;
    }

    if (target_yaw < cur_yaw) {
        step *= -1.0f;
    }
    return step;
}

void Camera_Step_0022(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    void *raw_460 = NULL;
    CameraTargetObj *target_obj;
    Vec3f player_pos;

    memcpy(&raw_460, &gWorkMem_0460, sizeof(raw_460));
    target_obj = raw_460;
    Archive_Leaf_0097(&player_pos, &target_obj->pos_50);
    PlayerCore_Step_0043(cam, &player_pos);
    PlayerCore_Step_0192(ctrl->sub_obj_10, &ctrl->look_init_24);
    PlayerCore_Leaf_0225(&ctrl->rig, ctrl->saved_dist_f0);
    PlayerCore_Leaf_0217(&ctrl->rig, ctrl->saved_pitch_f8);
    PlayerCore_Leaf_0212(&ctrl->rig, ctrl->saved_yaw_fc);
    PlayerCore_Math_0206(&ctrl->rig, &ctrl->rig.look_at, &ctrl->rig, &ctrl->saved_dist_f0, NULL);
    PlayerCore_Step_0094(cam, &ctrl->rig.look_at);
    Archive_Leaf_0106(&ctrl->offset_48, 0.0f, 0.0f, 0.0f);
}

void Camera_Step_0023(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    void *raw_default_off = &gStaticData_1648;
    const Vec3f *default_off = raw_default_off;
    Vec3f offset = *default_off;
    void *raw_460 = NULL;
    CameraTargetObj *target_obj;
    Vec3f target_pos;
    Vec3f eye_pos;

    PlayerCore_Math_0146(&target_pos);
    memcpy(&raw_460, &gWorkMem_0460, sizeof(raw_460));
    target_obj = raw_460;
    Archive_Math_0111(&offset, &offset, &gStaticData_0561, target_obj->yaw_5e);
    Archive_Leaf_0095(&eye_pos, &target_pos, &offset);
    PlayerCore_Step_0043(cam, &eye_pos);
    PlayerCore_Step_0192(ctrl->sub_obj_10, &ctrl->look_init_24);
    PlayerCore_Step_0094(cam, &target_pos);
    Archive_Leaf_0106(&ctrl->offset_48, 0.0f, 0.0f, 0.0f);
    Archive_Leaf_0097(&ctrl->rig, &eye_pos);
    Archive_Leaf_0097(&ctrl->rig.look_at, &target_pos);
}

void Camera_Math_0024(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    Vec3f delta;
    Vec3f horiz;

    Archive_Leaf_0096(&delta, &ctrl->rig.look_at, &ctrl->rig);
    horiz.x = delta.x;
    horiz.y = 0.0f;
    horiz.z = delta.z;
    if ((delta.x != 0.0f) && (delta.z != 0.0f)) {
        f32 dist_xz = Archive_Math_0093(&horiz);
        s16 angle = CoreObj_Math_0112(delta.y, dist_xz);
        PlayerCore_Leaf_0217(&ctrl->rig, (f32)angle * kFloatConst_0239);
    }
}

void Camera_Math_0025(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    Vec3f delta;
    Vec3f horiz;
    s16 angle;

    Archive_Leaf_0096(&delta, &ctrl->rig.look_at, &ctrl->rig);
    horiz.x = delta.x;
    horiz.y = 0.0f;
    horiz.z = delta.z;
    Archive_Math_0102(&horiz, &horiz);
    Archive_Leaf_0103(&horiz, &gStaticData_1649);
    Archive_Leaf_0097(&gStaticData_1649, &horiz);
    angle = CoreObj_Math_0112(-delta.z, delta.x);
    PlayerCore_Leaf_0212(&ctrl->rig, (f32)angle * kFloatConst_0240);
}

f32 Camera_Math_0026(void *cam_ptr) {
    CameraControllerCoreCameraObject *cam = cam_ptr;
    CameraControllerData *ctrl = cam->ctrl;
    Vec3f delta;
    f32 dist_sq;
    f32 dist;

    Archive_Leaf_0096(&delta, &ctrl->rig.look_at, &ctrl->rig);
    dist_sq = (delta.z * delta.z) + ((delta.x * delta.x) + (delta.y * delta.y));
    dist = __osSdkHelper_118(dist_sq);
    return PlayerCore_Leaf_0225(&ctrl->rig, dist);
}
