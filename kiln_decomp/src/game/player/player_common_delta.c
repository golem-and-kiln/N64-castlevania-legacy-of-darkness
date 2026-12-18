/* Player camera lock, frustum visibility culling, and delta movement helpers. */
#include "game_api.h"
#include "player/player_common_delta.h"

#define PLAYER_DELTA_TRIG_SCALE 32767.0f
#define PLAYER_DELTA_DEG_TO_BIN 182.044449f
#define PLAYER_DELTA_VERT_COS_SCALE 0.966666639f
#define PLAYER_DELTA_HORIZ_COS_SCALE 0.753246725f

static s32 sDeltaHoldTimer = 0;
static s32 sPrevTriggerA = 0;
static s32 sPrevTriggerB = 0;
static s32 sPrevTriggerC = 0;
static f32 sCachedStickX = 0.0f;
static f32 sCachedStickY = 0.0f;

static s32 PlayerDelta_IsOutsideFrustumPlane(const Vec3f *rel_pos, f32 nx, f32 ny, f32 nz, f32 radius) {
    Vec3f normal;
    f32 dot;
    f32 abs_dot;

    normal.x = nx;
    normal.y = ny;
    normal.z = nz;
    Archive_Math_0102(&normal, &normal);
    dot = (normal.x * rel_pos->x) + (normal.y * rel_pos->y) + (normal.z * rel_pos->z);
    abs_dot = (dot < 0.0f) ? -dot : dot;
    return (dot > 0.0f) && (abs_dot >= radius);
}

static void PlayerDelta_ReadDirectionalInputs(s32 index, f32 step, f32 *out_primary, f32 *out_secondary) {
    void *raw = &gGameState.state_field_0536;
    const PlayerDeltaControllerEntry *entries = raw;
    u16 buttons = entries[index].buttons;
    f32 primary = 0.0f;
    f32 secondary = 0.0f;

    if (buttons & 0x800U) {
        primary = step;
    }
    if (buttons & 0x400U) {
        primary = -step;
    }
    if (buttons & 0x200U) {
        secondary = -step;
    }
    if (buttons & 0x100U) {
        secondary = step;
    }
    *out_primary = primary;
    *out_secondary = secondary;
}

void PlayerCore_Step_0105(void *node) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;
    PlayerDeltaCamera *cam = NULL;
    void *work_target = NULL;

    memcpy(&work_target, &gWorkMem_0491, sizeof(gWorkMem_0491));
    if (work_target != NULL) {
        PlayerCore_Step_0192(work_target, &state->pos);
    }

    memcpy(&cam, gStaticData_1622, sizeof(u32));
    Archive_Leaf_0097(&cam->look_at, &state->pos);
    Archive_Leaf_0097(&cam->eye, &state->prev_pos);
}

void PlayerCore_Step_0106(void *node, s32 enable) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;
    void *cam_node = NULL;

    if (enable != 0) {
        if (state->mode != 8) {
            if ((state->lock_active == 0) && (state->saved_action == 0) && (state->sub_mode != 0x33)) {
                state->saved_action = state->sub_mode;
            }
            state->sub_mode = 0x33;
            state->mode = 8;
            state->target_node->data->mode = 3;
            Camera_Math_0026(node);
            Camera_Math_0024(node);
            Camera_Math_0025(node);
            Camera_Leaf_0017(node);
        }
    } else if ((state->mode == 8) || (state->lock_active == 1)) {
        s32 cam_mode;

        if (state->mode == 8) {
            s32 saved = state->saved_action;

            if ((saved != 0x31) && (saved != 0x30)) {
                state->sub_mode = 0x31;
            } else {
                state->sub_mode = saved;
            }
        }
        state->mode = 0;
        state->lock_active = 0;
        state->saved_action = 0;

        cam_mode = Camera_Leaf_0014(node);
        if (cam_mode >= 0) {
            state->saved_cam_mode = (u8)cam_mode;
        }

        Camera_Math_0026(node);
        Camera_Math_0024(node);
        Camera_Math_0025(node);

        memcpy(&cam_node, &gWorkMem_0490, sizeof(gWorkMem_0490));
        PlayerCore_Step_0092(cam_node, 0);
    }
}

s32 PlayerCore_Leaf_0107(void *node, s32 value) {
    if (node != NULL) {
        PlayerDeltaNode *player = node;
        player->data->cam_lock_val = value;
    }
    return 0;
}

u8 PlayerCore_Leaf_0108(void *node) {
    PlayerDeltaNode *player = node;
    return player->data->lock_active;
}

s32 PlayerCore_Leaf_0109(void *node) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;

    if (state->sub_mode >= 0x30) {
        state->saved_action_570 = state->sub_mode;
    }
    return 0;
}

s32 PlayerCore_Step_0110(void *node) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;
    s32 saved = state->saved_action_570;

    if (saved != 0) {
        PlayerCore_Leaf_0088(node, saved);
        state->saved_action_570 = 0;
    }
    return 0;
}

void PlayerCore_Step_0111(void *node, s32 enable) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;

    if (enable != 0) {
        if (state->mode == 0) {
            state->mode = 0xA;
            PlayerCore_Math_0086(node);
        }
    } else if (state->mode == 0xA) {
        state->mode = 0;
    }
}

s32 PlayerCore_Leaf_0112(void *node, s32 enable) {
    PlayerDeltaNode *player = node;

    player->data->cutscene_lock = (enable != 0) ? 1 : 0;
    return 0;
}

s32 PlayerCore_Math_0113(void *node, void *target_pos, f32 radius) {
    PlayerDeltaNode *player = node;
    PlayerDeltaState *state = player->data;
    PlayerDeltaFrustum *frustum;
    Vec3f origin;
    Vec3f dir;
    Vec3f cross_tmp;
    Vec3f rel_pos;
    Vec3f horiz_dir;
    f32 near_dist;
    f32 far_dist;
    f32 fov_angle;
    f32 horiz_len;
    s32 pitch;
    s32 yaw;
    u16 half_angle;
    f32 sin_val;
    f32 cos_val;

    Archive_Leaf_0097(&origin, &state->prev_pos);
    Archive_Leaf_0096(&dir, &state->pos, &state->prev_pos);
    Archive_Math_0102(&dir, &dir);
    Archive_Leaf_0104(&cross_tmp, &gStaticData_0561, &dir);

    frustum = state->owner->frustum;
    near_dist = frustum->near_dist;
    far_dist = frustum->far_dist;
    fov_angle = frustum->fov_angle;

    Archive_Leaf_0096(&rel_pos, target_pos, &origin);
    Archive_Leaf_0097(&horiz_dir, &dir);
    horiz_dir.y = 0.0f;
    horiz_len = Archive_Math_0093(&horiz_dir);
    pitch = CoreObj_Math_0112(dir.y, horiz_len);
    yaw = CoreObj_Math_0112(-dir.z, dir.x);

    Archive_Math_0111(&rel_pos, &rel_pos, &gStaticData_0561, -yaw);
    Archive_Math_0111(&rel_pos, &rel_pos, &gStaticData_0562, -pitch);

    if (((rel_pos.x + radius) <= near_dist) || (far_dist <= (rel_pos.x - radius))) {
        return 0;
    }

    half_angle = (u16)(u32)((fov_angle / 2.0f) * PLAYER_DELTA_DEG_TO_BIN);
    sin_val = -(f32)sins(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    cos_val = (f32)coss(half_angle) / PLAYER_DELTA_TRIG_SCALE;

    if (PlayerDelta_IsOutsideFrustumPlane(&rel_pos, sin_val, cos_val * PLAYER_DELTA_VERT_COS_SCALE, 0.0f, radius)) {
        return 0;
    }

    sin_val = -(f32)sins(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    cos_val = (f32)coss(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    if (PlayerDelta_IsOutsideFrustumPlane(&rel_pos, sin_val, -cos_val * PLAYER_DELTA_VERT_COS_SCALE, 0.0f, radius)) {
        return 0;
    }

    sin_val = -(f32)sins(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    cos_val = (f32)coss(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    if (PlayerDelta_IsOutsideFrustumPlane(&rel_pos, sin_val, 0.0f, cos_val * PLAYER_DELTA_HORIZ_COS_SCALE, radius)) {
        return 0;
    }

    sin_val = -(f32)sins(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    cos_val = (f32)coss(half_angle) / PLAYER_DELTA_TRIG_SCALE;
    if (PlayerDelta_IsOutsideFrustumPlane(&rel_pos, sin_val, 0.0f, -cos_val * PLAYER_DELTA_HORIZ_COS_SCALE, radius)) {
        return 0;
    }

    return 1;
}

void PlayerCore_Step_0114(void) {
    if ((gGameState.state_field_295C != 0) &&
        (gGameState.state_field_2B6C != 0) &&
        (gGameState.state_field_2B70 != 0) &&
        (PlayerCore_Step_0116() == 0)) {
        Camera_Step_0038();
        PlayerCore_Step_0117();
        PlayerCore_Step_0115();
    }
}

void PlayerCore_Step_0115(void) {
    PlayerDeltaNode *player = NULL;
    PlayerDeltaState *state;
    void *cam_node = NULL;
    s32 hold_frames = 0;

    memcpy(&player, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
    state = player->data;

    if ((gGameState.state_field_2BD0 & 1) || ((state->mode != 0) && (state->mode != 0xA))) {
        return;
    }

    memcpy(&cam_node, &gWorkMem_0490, sizeof(gWorkMem_0490));
    if ((Camera_Leaf_0096() != 0) || (Camera_Leaf_0036(cam_node) != 0)) {
        if ((state->cam_delay_counter + 1) < (s32)CVL_RANGE_MAX_256) {
            state->cam_delay_counter++;
        }
    } else {
        state->cam_delay_counter = 0;
    }

    memcpy(&hold_frames, &gWorkMem_0374, sizeof(hold_frames));
    if (Camera_Leaf_0104(cam_node, 7) == 1) {
        hold_frames++;
    } else {
        hold_frames = 0;
    }
    memcpy(&gWorkMem_0374, &hold_frames, sizeof(hold_frames));

    if ((state->cam_delay_counter >= (u8)CVL_RANGE_MIN_16) && ((hold_frames == 0) || (hold_frames >= 0xB))) {
        PlayerCore_Step_0111(cam_node, 1);
    } else {
        PlayerCore_Step_0111(cam_node, 0);
    }
}

s32 PlayerCore_Step_0116(void) {
    s32 result = 0;
    void *cam_node = NULL;
    PlayerDeltaNode *player = NULL;
    PlayerDeltaInputData *input_data = NULL;
    s32 raw_a;
    s32 trig_a;
    s32 rising_a;
    s32 falling_a;
    s32 raw_b;
    s32 rising_b;
    s32 raw_c;
    s32 trig_c;
    s32 rising_c;
    s32 falling_c;

    memcpy(&cam_node, &gWorkMem_0490, sizeof(gWorkMem_0490));
    memcpy(&player, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));

    if ((Camera_Step_0011(cam_node) == 0) || (gGameState.state_field_2BD0 & 1)) {
        PlayerCore_Step_0092(player, 0);
        return 0;
    }

    if (player->data->sub_mode == 0) {
        return 0;
    }

    raw_a = PlayerCore_Leaf_0123();
    trig_a = (raw_a != 0) ? 1 : 0;
    rising_a = (trig_a != 0) && (sPrevTriggerA == 0);
    falling_a = (raw_a == 0) && (sPrevTriggerA != 0);

    if (sDeltaHoldTimer != 0) {
        sDeltaHoldTimer--;
    }
    if (rising_a != 0) {
        sDeltaHoldTimer = 6;
    }
    raw_b = (trig_a != 0) ? (sDeltaHoldTimer == 0) : 0;
    rising_b = (raw_b != 0) && (sPrevTriggerB == 0);

    memcpy(&input_data, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
    raw_c = (input_data->active_flag == 1) ? 1 : 0;
    trig_c = (raw_c != 0) ? 1 : 0;
    rising_c = (trig_c != 0) && (sPrevTriggerC == 0);
    falling_c = (raw_c == 0) && (sPrevTriggerC != 0);

    if ((falling_a != 0) && (sPrevTriggerB == 0)) {
        PlayerCore_Step_0103(player);
        if (player->data->sub_mode >= 0x30) {
            Archive_Step_0184(0x1F6);
        }
    }

    if (((rising_b != 0) && (trig_c != 0)) || ((rising_c != 0) && (raw_b != 0))) {
        PlayerCore_Step_0092(player, 1);
        result = 1;
    }

    if ((falling_a != 0) || (falling_c != 0)) {
        PlayerCore_Step_0092(player, 0);
        result = 0;
    }

    sPrevTriggerA = raw_a;
    sPrevTriggerB = raw_b;
    sPrevTriggerC = raw_c;
    return result;
}

void PlayerCore_Step_0117(void) {
    s32 active = 1;
    s32 prev_active = 0;
    PlayerDeltaNode *player = NULL;
    void *cam_node = NULL;

    if (PlayerCore_Step_0149() == 0) {
        active = 0;
    }
    if ((gGameState.stage_overlay_index == 7) || (gGameState.stage_overlay_index == 8)) {
        active = 0;
    }

    memcpy(&prev_active, &gStaticData_1637, sizeof(prev_active));
    memcpy(&player, &gGameState.state_field_2B6C, sizeof(gGameState.state_field_2B6C));
    memcpy(&cam_node, &gWorkMem_0490, sizeof(gWorkMem_0490));

    if ((active != 0) && (prev_active == 0)) {
        PlayerCore_Step_0106(player, 0);
        PlayerCore_Step_0104(cam_node, 1);
    }
    if ((active == 0) && (prev_active != 0)) {
        PlayerCore_Step_0104(player, 0);
        PlayerCore_Step_0134(1);
    }

    memcpy(&gStaticData_1637, &active, sizeof(active));
}

void * PlayerCore_Math_0118(s32 index, void *out_x, void *out_y) {
    u16 curr_tick = (u16)gGameState.state_field_052C;
    u16 prev_tick = 0;
    f32 *dst_x = out_x;
    f32 *dst_y = out_y;

    memcpy(&prev_tick, &gStaticData_1638, sizeof(prev_tick));
    if (curr_tick != prev_tick) {
        void *raw = &gGameState.state_field_0536;
        const PlayerDeltaControllerEntry *entries = raw;
        f32 stick_x = (f32)entries[index].stick_x;
        f32 stick_y = (f32)entries[index].stick_y;

        if (stick_x < 0.0f) {
            stick_x = -Archive_Leaf_0117(-stick_x, 4.0f, 76.0f);
        } else if (stick_x > 0.0f) {
            stick_x = Archive_Leaf_0117(stick_x, 4.0f, 76.0f);
        }

        if (stick_y < 0.0f) {
            stick_y = -Archive_Leaf_0117(-stick_y, 4.0f, 76.0f);
        } else if (stick_y > 0.0f) {
            stick_y = Archive_Leaf_0117(stick_y, 4.0f, 76.0f);
        }

        sCachedStickX = stick_x;
        sCachedStickY = stick_y;
        memcpy(&gStaticData_1638, &curr_tick, sizeof(curr_tick));
    }

    *dst_x = sCachedStickX;
    *dst_y = sCachedStickY;
    return NULL;
}

void PlayerCore_Math_0119(s32 index, f32 step, void *vec) {
    f32 pitch_step;
    f32 yaw_step;

    PlayerDelta_ReadDirectionalInputs(index, step, &pitch_step, &yaw_step);

    if (pitch_step != 0.0f) {
        Vec3f side_axis;
        Archive_Leaf_0104(&side_axis, vec, &gStaticData_0561);
        Archive_Math_0111(vec, vec, &side_axis, (s32)(pitch_step * PLAYER_DELTA_DEG_TO_BIN));
    }

    if (yaw_step != 0.0f) {
        Archive_Math_0111(vec, vec, &gStaticData_0561, (s32)(yaw_step * PLAYER_DELTA_DEG_TO_BIN));
    }
}

void PlayerCore_Step_0120(s32 index, s32 step_bits, void *pos, void *pivot) {
    Vec3f offset;
    f32 step;

    memcpy(&step, &step_bits, sizeof(step));
    Archive_Leaf_0096(&offset, pos, pivot);
    PlayerCore_Math_0119(index, step, &offset);
    Archive_Leaf_0095(pos, pivot, &offset);
}

void PlayerCore_Math_0121(s32 index, f32 step, void *vec) {
    f32 fwd_step;
    f32 side_step;
    PlayerDeltaCamera *cam = NULL;

    PlayerDelta_ReadDirectionalInputs(index, step, &fwd_step, &side_step);
    memcpy(&cam, gStaticData_1622, sizeof(u32));

    if (fwd_step != 0.0f) {
        Vec3f forward;
        Archive_Leaf_0096(&forward, &cam->look_at, &cam->eye);
        forward.y = 0.0f;
        Archive_Math_0094(&forward, &forward, fwd_step);
        Archive_Leaf_0095(vec, vec, &forward);
    }

    if (side_step != 0.0f) {
        Vec3f side;
        Archive_Leaf_0096(&side, &cam->look_at, &cam->eye);
        Archive_Leaf_0104(&side, &side, &gStaticData_0561);
        Archive_Math_0094(&side, &side, side_step);
        Archive_Leaf_0095(vec, vec, &side);
    }
}

void PlayerCore_Math_0122(s32 index, f32 step, void *vec) {
    f32 vert_step;
    f32 side_step;
    Vec3f *target = vec;

    PlayerDelta_ReadDirectionalInputs(index, step, &vert_step, &side_step);

    if (vert_step != 0.0f) {
        target->y += vert_step;
    }

    if (side_step != 0.0f) {
        PlayerDeltaCamera *cam = NULL;
        Vec3f side;

        memcpy(&cam, gStaticData_1622, sizeof(u32));
        Archive_Leaf_0096(&side, &cam->look_at, &cam->eye);
        Archive_Leaf_0104(&side, &side, &gStaticData_0561);
        Archive_Math_0094(&side, &side, side_step);
        Archive_Leaf_0095(vec, vec, &side);
    }
}

s32 PlayerCore_Leaf_0123(void) {
    u16 mask = (gGameState.state_field_286C == 1) ? 0x2000U : 8U;

    return (s32)(gGameState.state_field_0536 & mask);
}

s32 PlayerCore_Leaf_0124(void) {
    u16 mask = (gGameState.state_field_286C == 2) ? 4U : 0x10U;

    return (s32)(gGameState.state_field_0536 & mask);
}

void PlayerCore_Leaf_0125(void *flags_ptr, s32 clear_flag) {
    u16 *flags = flags_ptr;

    if (clear_flag != 0) {
        *flags &= (u16)~CVL_FLAG_HIGH_BIT16;
    } else {
        *flags |= CVL_FLAG_HIGH_BIT16;
    }
}

void PlayerCore_Leaf_0126(void *flags_ptr, s32 clear_flag) {
    u16 *flags = flags_ptr;

    if (clear_flag != 0) {
        *flags &= (u16)~CVL_FLAG_HIGH_BIT16;
    } else {
        *flags |= CVL_FLAG_HIGH_BIT16;
    }
}

s32 PlayerCore_Leaf_0127(void *unused) {
    (void)unused;
    return 1;
}

s32 PlayerCore_Leaf_0128(void *node) {
    const u16 *type_id = node;

    return (*type_id & 0x7FFU) == 0x1B8U;
}

s32 PlayerCore_Leaf_0129(s32 unused) {
    (void)unused;
    return 0;
}

void * PlayerCore_Leaf_0130(void *node) {
    if (node != NULL) {
        PlayerDeltaNode *player = node;
        return player->data;
    }
    return NULL;
}
