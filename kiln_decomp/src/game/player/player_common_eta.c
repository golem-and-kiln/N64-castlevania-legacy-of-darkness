/* Player camera tracking, spline rail following, and target smoothing helpers. */

#include "game_api.h"
#include "player/player_common_eta.h"
#include <string.h>

static const PlayerCamProfile sCamProfileA = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    0.0f,
    0.0f,
};

static const PlayerCamProfile sCamProfileB = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    0.0f,
    0.0f,
};

static const PlayerCamProfile sCamProfileC = {
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    0.0f,
    0.0f,
};

static const PlayerCamProfile *const sCamProfiles[8] = {
    &sCamProfileA,
    &sCamProfileB,
    &sCamProfileC,
    &sCamProfileA,
    &sCamProfileC,
    &sCamProfileB,
    &sCamProfileB,
    &sCamProfileB,
};

void PlayerCore_Math_0183(void *node, s32 rail_id, void *out_pos, f32 scale_near, f32 scale_far, f32 off_near, f32 off_far) {
    PlayerCamObj *obj = node;
    PlayerCamMainData *cam = obj->data;
    Vec3f *out_vec = out_pos;
    void *work_raw = NULL;
    PlayerCamActor *work_actor;
    Vec3f player_pos;
    Vec3f rail_pos;
    s32 rail_seg_a;
    s32 rail_seg_b;
    f32 rail_t;
    f32 rail_yaw;
    f32 delta;
    f32 chosen_scale;
    f32 chosen_off;
    f32 target_angle;

    memcpy(&work_raw, &gWorkMem_0460, sizeof(work_raw));
    work_actor = work_raw;

    Archive_Leaf_0097(&player_pos, &work_actor->pos);
    rail_t = Camera_Math_0067(node, rail_id, player_pos.x, player_pos.y, player_pos.z, &rail_seg_a);
    Camera_Math_0063(node, rail_id, rail_t, 0.0f, &rail_pos.x, &rail_pos.y, &rail_pos.z);

    rail_yaw = (f32)((f64)Camera_Math_0064(node, rail_id, rail_t) - 1.57079632679);
    delta = (cam->yaw < rail_yaw) ? -(cam->yaw - rail_yaw) : (cam->yaw - rail_yaw);

    if ((f64)delta < 1.57079632679) {
        chosen_scale = scale_near;
        chosen_off = off_near;
        target_angle = rail_yaw;
    } else {
        chosen_scale = scale_far;
        chosen_off = off_far;
        target_angle = (f32)((f64)rail_yaw + 3.14159265359);
    }

    Camera_Leaf_0002(&cam->offset, &cam->spring, chosen_scale);
    PlayerCore_Leaf_0222(&cam->offset, chosen_off);
    PlayerCore_Math_0216(&cam->spring, target_angle, 0.0625f);
    Camera_Math_0008(node, 0x3DAAAAAB, 0x3E2AAAAB);
    PlayerCore_Math_0206(&cam->spring, &cam->target_pos, &cam->spring, &cam->offset, NULL);
    Camera_Math_0009(node, 0.083333336f, 0.16666667f);

    rail_t = Camera_Math_0067(node, rail_id, cam->target_pos.x, cam->target_pos.y, cam->target_pos.z, &rail_seg_b);
    Camera_Math_0063(node, rail_id, rail_t, 0.0f, &out_vec->x, &out_vec->y, &out_vec->z);

    if (cam->target_pos.y < out_vec->y) {
        cam->target_pos.y = out_vec->y;
    }
    Archive_Leaf_0096(out_vec, &cam->target_pos, &cam->pos);
}

void PlayerCore_Math_0184(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamMainData *cam = obj->data;
    PlayerCamIndexHandle *handle = cam->rail_handle;
    PlayerCamRailSegment *seg;
    void *work_raw = NULL;
    PlayerCamActor *work_actor;
    f32 side_dist;
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f seg_dir;
    Vec3f side_dir;
    Vec3f player_pos;
    Vec3f to_player;
    Vec3f lateral;
    Vec3f goal_pos;

    if (handle == NULL) {
        return;
    }

    seg = &cam->segments[handle->index];
    side_dist = (f32)(seg->packed_params & 0xFFFFU) * 0.00999999978f;

    Archive_Leaf_0097(&start_pos, &seg->start);
    Archive_Leaf_0097(&end_pos, &seg->end);
    Archive_Leaf_0096(&seg_dir, &end_pos, &start_pos);
    Archive_Math_0102(&seg_dir, &seg_dir);
    Archive_Leaf_0104(&side_dir, &gStaticData_0561, &seg_dir);

    memcpy(&work_raw, &gWorkMem_0460, sizeof(work_raw));
    work_actor = work_raw;
    Archive_Leaf_0097(&player_pos, &work_actor->pos);
    Archive_Leaf_0096(&to_player, &player_pos, &start_pos);

    if (((side_dir.z * to_player.z) + (to_player.x * side_dir.x)) >= 0.0f) {
        Archive_Leaf_0099(&lateral, &side_dir, -side_dist);
    } else {
        Archive_Leaf_0099(&lateral, &side_dir, side_dist);
    }

    Archive_Leaf_0095(&goal_pos, &start_pos, &lateral);
    Archive_Leaf_0096(&goal_pos, &goal_pos, &cam->pos);
    Archive_Leaf_0099(&goal_pos, &goal_pos, 0.083333336f);
    Archive_Step_0107(&goal_pos);
    PlayerCore_Step_0095(node, &goal_pos);
    Camera_Math_0025(node);
}

void PlayerCore_Math_0185(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamMainData *cam = obj->data;
    PlayerCamIndexHandle *handle = cam->rail_handle;
    PlayerCamRailSegment *seg;
    void *work_raw = NULL;
    PlayerCamActor *work_actor;
    Vec3f pivot;
    Vec3f to_player;
    Vec3f to_cam;
    Vec3f desired_pos;
    Vec3f step_delta;
    u32 packed;
    f32 radius;
    f32 arc_span;
    f32 angle_player;
    f32 angle_cam;
    f32 wrapped_cam;
    f64 angle_diff;

    if (handle == NULL) {
        return;
    }

    seg = &cam->segments[handle->index];
    pivot = seg->start;
    packed = seg->packed_params;
    radius = (f32)(packed & 0xFFFFU) * 0.00999999978f;
    arc_span = (f32)((((f64)((f32)(s16)(packed >> 16) * 0.00999999978f)) * 3.14159265359) / 180.0);

    memcpy(&work_raw, &gWorkMem_0460, sizeof(work_raw));
    work_actor = work_raw;
    Archive_Leaf_0097(&to_player, &work_actor->pos);
    Archive_Leaf_0096(&to_player, &to_player, &pivot);
    Archive_Leaf_0096(&to_cam, &cam->pos, &pivot);

    angle_player = (f32)CoreObj_Math_0112(-to_player.z, to_player.x) * 9.58738019e-05f;
    angle_cam = (f32)CoreObj_Math_0112(-to_cam.z, to_cam.x) * 9.58738019e-05f;
    wrapped_cam = angle_cam;
    angle_diff = (f64)(angle_cam - angle_player);

    if (angle_diff > 3.14159265359) {
        wrapped_cam = (f32)((f64)angle_cam - 6.28318530718);
    } else if (angle_diff < -3.14159265359) {
        wrapped_cam = (f32)((f64)angle_cam + 6.28318530718);
    }

    if ((arc_span > 0.0f) && !((angle_player + arc_span) < wrapped_cam) && (wrapped_cam < angle_player)) {
        /* Intentional empty clamp branch from original binary. */
    }

    pivot.y = cam->look_at.y;
    PlayerCore_Math_0231(&cam->spring, radius, 0.0625f);
    PlayerCore_Math_0221(&cam->spring, 0.43633232f, 0.25f);
    PlayerCore_Math_0206(&pivot, &desired_pos, &cam->spring, NULL, NULL);
    Archive_Leaf_0096(&step_delta, &desired_pos, &pivot);
    Archive_Leaf_0096(&desired_pos, &desired_pos, &cam->pos);
    Archive_Leaf_0099(&desired_pos, &desired_pos, 0.125f);
    Archive_Step_0107(&desired_pos);
    PlayerCore_Step_0095(node, &desired_pos);
}

void PlayerCore_Math_0186(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamMainData *cam = obj->data;
    PlayerCamTargetProxy *proxy = cam->target_proxy;
    void *prev_raw = &gWorkMem_0377;
    Vec3f *prev_actor_pos = prev_raw;
    Vec3f actor_pos;
    Vec3f move_delta;
    Vec3f look_pos;
    Vec3f step_vec;
    f32 target_dist;
    f32 target_pitch;
    f32 target_yaw;
    f32 cur_yaw;
    f32 wrapped_yaw;
    f64 yaw_diff;
    f32 turn_step;
    f32 next_yaw;
    f32 rem_dist;
    f32 abs_step;
    s32 kind;

    if (proxy == NULL) {
        return;
    }

    kind = proxy->kind_id & 0x7FF;
    if ((kind == 0x1FE) && (proxy->actor != NULL)) {
        target_dist = 52.5f;
        target_yaw = ((f32)proxy->actor->rot_y + 32768.0f) * 9.58738019e-05f;
        target_pitch = 0.17453292f;
    } else if ((kind == 0x239) && (proxy->actor != NULL)) {
        if (Archive_Math_0093(prev_actor_pos) == 0.0f) {
            Archive_Leaf_0097(prev_actor_pos, &proxy->actor->pos);
            return;
        }
        Archive_Leaf_0097(&actor_pos, &proxy->actor->pos);
        Archive_Leaf_0096(&move_delta, &actor_pos, prev_actor_pos);
        target_dist = 57.5f;
        target_yaw = ((f32)CoreObj_Math_0112(-move_delta.z, move_delta.x) + 32768.0f) * 9.58738019e-05f;
        target_pitch = 0.436332315f;
        Archive_Leaf_0097(prev_actor_pos, &proxy->actor->pos);
    } else {
        prev_actor_pos->z = 0.0f;
        prev_actor_pos->y = 0.0f;
        prev_actor_pos->x = 0.0f;
        return;
    }

    cur_yaw = PlayerCore_Leaf_0223(&cam->spring);
    PlayerCore_Leaf_0224(&cam->spring);
    wrapped_yaw = cur_yaw;
    yaw_diff = (f64)(cur_yaw - target_yaw);

    if (yaw_diff > 3.14159265359) {
        wrapped_yaw = (f32)((f64)cur_yaw - 6.28318530718);
    } else if (yaw_diff < -3.14159265359) {
        wrapped_yaw = (f32)((f64)cur_yaw + 6.28318530718);
    }

    turn_step = 0.104719758f;
    if (target_yaw < wrapped_yaw) {
        turn_step = -turn_step;
    }

    next_yaw = cur_yaw + turn_step;
    rem_dist = (next_yaw < target_yaw) ? -(next_yaw - target_yaw) : (next_yaw - target_yaw);
    abs_step = (turn_step < 0.0f) ? -turn_step : turn_step;

    if (rem_dist < abs_step) {
        PlayerCore_Leaf_0212(&cam->spring, target_yaw);
        PlayerCore_Leaf_0214(&cam->spring, 0.0f);
        PlayerCore_Leaf_0213(&cam->spring, 0.0f);
        Camera_Leaf_0017(node);
    } else {
        PlayerCore_Leaf_0214(&cam->spring, 0.0f);
        PlayerCore_Leaf_0213(&cam->spring, turn_step);
    }

    Archive_Leaf_0097(&look_pos, &cam->look_at);
    if (target_dist != 0.0f) {
        PlayerCore_Math_0231(&cam->spring, target_dist, 0.16666667f);
    }
    PlayerCore_Math_0221(&cam->spring, target_pitch, 0.16666667f);
    PlayerCore_Math_0206(&look_pos, &step_vec, &cam->spring, NULL, NULL);
    Archive_Leaf_0096(&step_vec, &step_vec, &cam->pos);
    Archive_Leaf_0099(&step_vec, &step_vec, 0.1f);
    Archive_Step_0107(&step_vec);
    PlayerCore_Step_0095(node, &step_vec);
}

f32 PlayerCore_Math_0187(void *vec_a, void *vec_b) {
    f32 t = (Archive_Step_0092(vec_a, vec_b) - 50.0f) / 70.0f;

    if (t < 0.0f) {
        t = 0.0f;
    }
    if (t > 1.0f) {
        t = 1.0f;
    }
    return 1.0f - t;
}

s32 PlayerCore_Math_0188(void *out_vec) {
    void *init_raw = &gStaticData_1642;
    const Vec3f *init_vec = init_raw;
    Vec3f sum = *init_vec;
    Vec3f sample;
    void *tbl_raw = &gLookupRecordTable;
    PlayerAttractorEntry *entries = tbl_raw;
    s32 total = 0;
    s32 valid = 0;
    s32 i;

    memcpy(&total, &gLookupRecordCount, sizeof(total));

    for (i = 0; i < total; i++) {
        if ((PlayerCore_Step_0155(&entries[i]) != 0) && (PlayerCore_Step_0154(&entries[i], &sample) != 0)) {
            Archive_Leaf_0095(&sum, &sum, &sample);
            valid++;
        }
    }

    if (valid != 0) {
        Archive_Leaf_0100(out_vec, &sum, (f32)valid);
        return 1;
    }
    return 0;
}

s32 PlayerCore_Math_0189(void *out_vec, void *ref_pos) {
    void *init_raw = &gStaticData_1643;
    const Vec3f *init_vec = init_raw;
    Vec3f sum = *init_vec;
    Vec3f sample;
    Vec3f delta;
    void *tbl_raw = &gLookupRecordTable;
    PlayerAttractorEntry *entries = tbl_raw;
    s32 total = 0;
    s32 valid = 0;
    s32 i;

    memcpy(&total, &gLookupRecordCount, sizeof(total));

    for (i = 0; i < total; i++) {
        if ((PlayerCore_Step_0155(&entries[i]) != 0) && (PlayerCore_Step_0154(&entries[i], &sample) != 0)) {
            f64 dist;
            f32 weight;

            Archive_Leaf_0096(&delta, &sample, ref_pos);
            dist = (f64)Archive_Math_0093(&delta);
            if (dist > 120.0) {
                weight = 0.0f;
            } else {
                valid++;
                weight = (f32)(1.0 - (dist / 120.0));
            }
            Archive_Leaf_0099(&delta, &delta, weight);
            Archive_Leaf_0095(&sum, &sum, &delta);
        }
    }

    if (valid != 0) {
        Archive_Leaf_0100(out_vec, &sum, (f32)valid);
        return 1;
    }
    return 0;
}

void PlayerCore_Step_0190(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    if (gGameState.state_field_295C != 0) {
        void *init_raw = &gStaticData_1644;
        const Vec3f *init_vec = init_raw;
        Vec3f force = *init_vec;
        void *player_raw = gGameState.state_field_2960;
        PlayerCamActor *player = player_raw;
        Vec3f player_pos;
        Vec3f goal_pos;
        Vec3f diff;

        Archive_Leaf_0097(&player_pos, &player->pos);
        if (PlayerCore_Math_0189(&force, &player_pos) != 0) {
            Archive_Leaf_0099(&force, &force, 1.0f);
            Archive_Leaf_0095(&goal_pos, &player_pos, &force);
            Archive_Leaf_0096(&diff, &goal_pos, &ctrl->cur_pos);
            Archive_Leaf_0099(&diff, &diff, 0.125f);
            Archive_Leaf_0095(&ctrl->vel, &ctrl->vel, &diff);
        }
        Archive_Leaf_0097(&gStaticData_1641, &player_pos);
    }
}

void PlayerCore_Step_0191(void *node, void *pos) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    Archive_Leaf_0097(&ctrl->cur_pos, pos);
    ctrl->lock_timer = 1;
    if (gGameState.state_field_295C != 0) {
        void *player_raw = gGameState.state_field_2960;
        PlayerCamActor *player = player_raw;
        Archive_Leaf_0097(&gStaticData_1641, &player->pos);
    }
}

void PlayerCore_Step_0192(void *node, void *out_pos) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    Archive_Leaf_0097(out_pos, &ctrl->cur_pos);
}

void PlayerCore_Step_0193(void *node, void *pos) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    Archive_Leaf_0097(&ctrl->cur_pos, pos);
}

void *PlayerCore_Leaf_0194(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamStateSlot *slot;
    void *tbl_raw = &gStaticData_1645;
    PlayerCamStateFn *state_table = tbl_raw;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    state_table[slot->state](node);
    obj->state_depth--;
    return NULL;
}

void PlayerCore_Math_0195(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl;

    ctrl = CoreObj_Step_0067(node, 0, 0x84, 0);
    ctrl->mode = 1;
    ctrl->lock_timer = 0;
    ctrl->lerp_blend = 1.0f;
    ctrl->height_offset = 10.0f;

    PlayerCore_Leaf_0229(ctrl->spring, 1.0f);
    PlayerCore_Leaf_0230(ctrl->spring, 30.0f);
    PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
    PlayerCore_Leaf_0227(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0228(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0212(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0213(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0214(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0217(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0218(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0219(ctrl->spring, 0.0f);
    PlayerCore_Leaf_0211(ctrl->spring);

    ctrl->vertical_damping = 0.1f;
    ctrl->move_damping = 1.0f;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void PlayerCore_Step_0196(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    Archive_Leaf_0106(&ctrl->vel, 0.0f, 0.0f, 0.0f);
    if ((gWorkMem_0496 & 1) != 0) {
        void *cfg_raw = NULL;
        PlayerCamConfig *cfg;

        memcpy(&cfg_raw, &gStaticData_1622, sizeof(cfg_raw));
        cfg = cfg_raw;
        PlayerCore_Step_0191(node, &cfg->reset_pos);
    }

    PlayerCore_Leaf_0197(node);

    if (ctrl->lock_timer != 0) {
        ctrl->lock_timer--;
    } else {
        switch (ctrl->mode) {
            case CAM_TARGET_MODE_0:
                PlayerCore_Leaf_0198(node);
                break;
            case CAM_TARGET_MODE_1:
                PlayerCore_Leaf_0199(node);
                break;
            case CAM_TARGET_MODE_2:
                PlayerCore_Math_0200(node);
                break;
            case CAM_TARGET_MODE_3:
                PlayerCore_Math_0202(node);
                PlayerCore_Math_0201(node);
                break;
            case CAM_TARGET_MODE_4:
                PlayerCore_Math_0202(node);
                PlayerCore_Step_0190(node);
                PlayerCore_Step_0203(node);
                break;
            case CAM_TARGET_MODE_5:
                PlayerCore_Math_0202(node);
                PlayerCore_Step_0204(node);
                break;
            default:
                break;
        }
    }

    Archive_Leaf_0099(&ctrl->vel, &ctrl->vel, ctrl->lerp_blend);
    Archive_Step_0107(&ctrl->vel);
    Archive_Leaf_0095(&ctrl->cur_pos, &ctrl->cur_pos, &ctrl->vel);
}

s32 PlayerCore_Leaf_0197(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    if (ctrl->lock_timer != 0) {
        if (ctrl->lerp_blend > 0.0f) {
            ctrl->lerp_blend -= 0.0333333351f;
        }
        if (ctrl->lerp_blend < 0.0f) {
            ctrl->lerp_blend = 0.0f;
        }
    } else {
        if (ctrl->lerp_blend < 1.0f) {
            ctrl->lerp_blend += 0.0333333351f;
        }
        if (ctrl->lerp_blend > 1.0f) {
            ctrl->lerp_blend = 1.0f;
        }
    }
    return 0;
}

void PlayerCore_Leaf_0198(void *node) {
    (void)node;
}

void PlayerCore_Leaf_0199(void *node) {
    (void)node;
}

void PlayerCore_Math_0200(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    if (gGameState.state_field_295C != 0) {
        void *player_raw = gGameState.state_field_2960;
        PlayerCamActor *player = player_raw;
        Vec3f player_pos;
        Vec3f goal_pos;
        Vec3f attr_pos;
        Vec3f step_vec;

        Archive_Leaf_0097(&player_pos, &player->pos);
        Archive_Leaf_0096(&goal_pos, &player_pos, &gStaticData_1641);
        Archive_Leaf_0099(&goal_pos, &goal_pos, 25.0f);
        Archive_Leaf_0095(&goal_pos, &goal_pos, &player_pos);
        goal_pos.y += ctrl->height_offset;

        if (PlayerCore_Math_0188(&attr_pos) != 0) {
            Archive_Math_0108(&goal_pos, &goal_pos, &attr_pos, PlayerCore_Math_0187(&player_pos, &attr_pos) * 0.400000006f);
        }

        Archive_Leaf_0096(&step_vec, &goal_pos, &ctrl->cur_pos);
        Archive_Leaf_0099(&step_vec, &step_vec, 0.0625f);
        step_vec.y = ((player_pos.y - ctrl->cur_pos.y) + ctrl->height_offset) * 0.166666672f;
        Archive_Leaf_0095(&ctrl->vel, &ctrl->vel, &step_vec);
        Archive_Leaf_0097(&gStaticData_1641, &player_pos);
    }
}

void PlayerCore_Math_0201(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    if (gGameState.state_field_295C != 0) {
        void *player_raw = gGameState.state_field_2960;
        PlayerCamActor *player = player_raw;
        Vec3f player_pos;
        Vec3f anchor_pos;
        Vec3f offset_vel;
        Vec3f step_vec;
        f32 raw_dy;

        PlayerCore_Leaf_0212(ctrl->spring, (f32)player->rot_y * 9.58738019e-05f);
        Archive_Leaf_0097(&player_pos, &player->pos);
        Archive_Leaf_0097(&anchor_pos, &player_pos);
        anchor_pos.y += ctrl->height_offset;

        PlayerCore_Math_0206(&anchor_pos, &step_vec, ctrl->spring, NULL, NULL);
        Archive_Leaf_0096(&step_vec, &step_vec, &ctrl->cur_pos);
        raw_dy = step_vec.y;
        Archive_Leaf_0099(&step_vec, &step_vec, 0.0625f);

        Archive_Leaf_0096(&offset_vel, &player_pos, &gStaticData_1641);
        Archive_Leaf_0099(&offset_vel, &offset_vel, ctrl->move_damping);
        Archive_Leaf_0095(&step_vec, &step_vec, &offset_vel);

        if (Camera_Math_0031() != 0) {
            step_vec.y = raw_dy * 0.5f;
        } else {
            step_vec.y = ctrl->vertical_damping * raw_dy;
        }

        Archive_Leaf_0095(&ctrl->vel, &ctrl->vel, &step_vec);
        Archive_Leaf_0097(&gStaticData_1641, &player_pos);
    }
}

void PlayerCore_Math_0202(void *node) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;
    void *cam_raw = NULL;
    PlayerCamObj *cam_obj;
    PlayerCamMainData *cam_data;
    const PlayerCamProfile *profile;
    s8 sub_idx;
    u8 char_idx;

    memcpy(&cam_raw, &gWorkMem_0490, sizeof(cam_raw));
    cam_obj = cam_raw;

    sub_idx = Camera_Leaf_0027(cam_obj);
    char_idx = Camera_Leaf_0028(cam_obj);
    profile = sCamProfiles[char_idx];

    /* TODO: populate exact profile floats for the 3 camera profile tables. */
    PlayerCore_Leaf_0225(ctrl->spring, profile->dist[sub_idx]);
    ctrl->height_offset = profile->height[sub_idx];
    ctrl->vertical_damping = profile->vertical_damping;
    ctrl->move_damping = profile->move_damping;

    cam_data = cam_obj->data;
    if (cam_data->mode == 0x33) {
        switch (Camera_Leaf_0050(cam_obj)) {
            case CAM_SUB_MODE_1:
            case CAM_SUB_MODE_2:
            case CAM_SUB_MODE_6:
            case CAM_SUB_MODE_7:
                PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
                ctrl->height_offset = 12.0f;
                break;
            case CAM_SUB_MODE_3:
            case CAM_SUB_MODE_4:
            case CAM_SUB_MODE_15:
                PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
                ctrl->height_offset = 5.0f;
                break;
            case CAM_SUB_MODE_5:
                break;
            case CAM_SUB_MODE_8:
                PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
                ctrl->height_offset = 10.0f;
                break;
            case CAM_SUB_MODE_9:
            case CAM_SUB_MODE_10:
            case CAM_SUB_MODE_12:
                PlayerCore_Leaf_0225(ctrl->spring, 10.0f);
                ctrl->height_offset = 8.0f;
                break;
            case CAM_SUB_MODE_11:
                PlayerCore_Leaf_0225(ctrl->spring, 10.0f);
                ctrl->height_offset = 17.5f;
                break;
            case CAM_SUB_MODE_13:
            case CAM_SUB_MODE_14:
            case CAM_SUB_MODE_17:
            case CAM_SUB_MODE_18:
            case CAM_SUB_MODE_19:
            case CAM_SUB_MODE_20:
                PlayerCore_Leaf_0225(ctrl->spring, 10.0f);
                ctrl->height_offset = 15.0f;
                break;
            case CAM_SUB_MODE_16:
                PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
                ctrl->height_offset = 17.5f;
                break;
            case CAM_SUB_MODE_0:
            default:
                if (Camera_Leaf_0047(cam_obj) != 0) {
                    PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
                    ctrl->height_offset = 12.0f;
                }
                break;
        }
    } else if (Camera_Math_0031() != 0) {
        PlayerCore_Leaf_0225(ctrl->spring, 1.0f);
        ctrl->height_offset = 10.0f;
    }
}

void PlayerCore_Step_0203(void *node) {
    PlayerCore_Math_0205(node, 0.3f, 0.12f);
}

void PlayerCore_Step_0204(void *node) {
    PlayerCore_Math_0205(node, 0.1f, 0.05f);
}

void PlayerCore_Math_0205(void *node, f32 horiz_ratio, f32 depth_ratio) {
    PlayerCamObj *obj = node;
    PlayerCamTargetData *ctrl = obj->data;

    if (gGameState.state_field_295C != 0) {
        void *player_raw = gGameState.state_field_2960;
        PlayerCamActor *player = player_raw;
        void *cam_raw = NULL;
        void *cfg_raw = NULL;
        PlayerCamConfig *cfg;
        Vec3f player_pos;
        Vec3f cam_pos;
        Vec3f target_pos;
        Vec3f cam_to_target;
        Vec3f forward;
        Vec3f right;
        Vec3f rel_pos;
        Vec3f horiz_corr;
        Vec3f depth_corr;
        f32 target_y;
        f32 delta_y;
        f32 side_off;
        f32 fwd_off;
        f32 fov_deg;
        f32 cam_dist;
        f32 half_fov_units;
        u16 half_fov_bin;
        s16 sin_val;
        s16 cos_val;
        f32 frustum_w;
        f32 flat_dist;
        f32 abs_side;
        f32 abs_fwd;
        f32 excess_side;
        f32 excess_fwd;

        Archive_Leaf_0097(&player_pos, &player->pos);
        target_y = player_pos.y + ctrl->height_offset;
        player_pos.y = 0.0f;

        memcpy(&cam_raw, &gWorkMem_0490, sizeof(cam_raw));
        PlayerCore_Step_0093(cam_raw, &cam_pos);
        Archive_Leaf_0097(&target_pos, &ctrl->cur_pos);

        delta_y = target_y - target_pos.y;
        cam_pos.y = 0.0f;
        target_pos.y = 0.0f;

        Archive_Leaf_0096(&cam_to_target, &target_pos, &cam_pos);
        Archive_Math_0102(&forward, &cam_to_target);
        Archive_Leaf_0104(&right, &gStaticData_0561, &forward);

        Archive_Leaf_0096(&rel_pos, &player_pos, &target_pos);
        side_off = Archive_Leaf_0103(&right, &rel_pos);
        fwd_off = Archive_Leaf_0103(&forward, &rel_pos);

        memcpy(&cfg_raw, &gStaticData_1622, sizeof(cfg_raw));
        cfg = cfg_raw;
        fov_deg = *cfg->fov_ptr;

        Archive_Leaf_0096(&rel_pos, &target_pos, &cam_pos);
        rel_pos.y = 0.0f;
        cam_dist = Archive_Math_0093(&rel_pos);

        half_fov_units = (fov_deg / 2.0f) * 182.044449f;
        half_fov_bin = (u16)((s32)half_fov_units & 0xFFFF);
        sin_val = sins(half_fov_bin);
        cos_val = coss(half_fov_bin);
        frustum_w = (((f32)sin_val / 32767.0f) / ((f32)cos_val / 32767.0f)) * cam_dist * 1.33333337f;

        flat_dist = Archive_Math_0093(&rel_pos);
        abs_side = (side_off < 0.0f) ? -side_off : side_off;
        excess_side = abs_side - (((fwd_off + flat_dist) * (frustum_w * 0.5f * horiz_ratio)) / flat_dist);
        abs_fwd = (fwd_off < 0.0f) ? -fwd_off : fwd_off;

        if (excess_side > 0.0f) {
            Archive_Leaf_0099(&horiz_corr, &right, (side_off < 0.0f) ? -excess_side : excess_side);
            Archive_Leaf_0099(&horiz_corr, &horiz_corr, 0.5f);
            Archive_Leaf_0095(&ctrl->vel, &ctrl->vel, &horiz_corr);
        }

        excess_fwd = abs_fwd - (flat_dist * depth_ratio);
        if (excess_fwd > 0.0f) {
            Archive_Leaf_0099(&depth_corr, &forward, (fwd_off < 0.0f) ? -excess_fwd : excess_fwd);
            Archive_Leaf_0099(&depth_corr, &depth_corr, 0.5f);
            Archive_Leaf_0095(&ctrl->vel, &ctrl->vel, &depth_corr);
        }

        if (Camera_Math_0031() != 0) {
            ctrl->vel.y = delta_y * 0.5f;
        } else {
            ctrl->vel.y = ctrl->vertical_damping * delta_y;
        }

        Archive_Leaf_0097(&gStaticData_1641, &player_pos);
    }
}
