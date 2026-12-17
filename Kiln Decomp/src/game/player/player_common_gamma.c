/* Player camera tracking, orbit interpolation, mode control, and cutscene transition handlers. */
#include "game_api.h"
#include "player/player_common_gamma.h"

void PlayerCore_Math_0079(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    f32 look_blend;

    if (state->track.blend != 0.0f) {
        state->track.blend -= 0.0666666701f;
        state->track.blend = Archive_Leaf_0118(state->track.blend, 0.0f, 1.0f);
    }

    if (Archive_Step_0092(&state->track.eye, &state->eye_pos) < 10.0f) {
        PlayerCore_Step_0134(0);
    }

    look_blend = Archive_Leaf_0118(state->track.blend * 0.699999988f, 0.0f, 1.0f);
    Archive_Math_0108(&state->track.look, &state->track.look, &state->look_pos, look_blend);
    PlayerCore_Step_0043(node, &state->track.look);
    Archive_Math_0108(&state->track.eye, &state->track.eye, &state->eye_pos, state->track.blend);
    Archive_Leaf_0097(&state->eye_pos, &state->track.eye);
}

void PlayerCore_Math_0080(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    Vec3f target_vec;
    void *raw_mode = &gWorkMem_0445;
    const s16 *mode_ptr = raw_mode;

    PlayerCore_Math_0146(&target_vec);
    Archive_Math_0094(&state->track.eye, &state->track.eye, 5.0f);
    Archive_Leaf_0095(&target_vec, &target_vec, &state->track.eye);
    Archive_Leaf_0096(&target_vec, &target_vec, &state->look_pos);
    Archive_Leaf_0099(&target_vec, &target_vec, 0.25f);
    Archive_Step_0107(&target_vec);
    Archive_Leaf_0095(&target_vec, &target_vec, &state->look_pos);
    PlayerCore_Step_0043(node, &target_vec);

    PlayerCore_Math_0146(&target_vec);
    if (*mode_ptr == 9) {
        Archive_Math_0094(&state->track.eye, &state->track.eye, 5.0f);
    } else {
        Archive_Math_0094(&state->track.eye, &state->track.eye, 2.0f);
    }
    Archive_Leaf_0096(&target_vec, &target_vec, &state->track.eye);
    Archive_Leaf_0096(&target_vec, &target_vec, &state->eye_pos);
    Archive_Leaf_0099(&target_vec, &target_vec, 0.25f);
    Archive_Step_0107(&target_vec);
    PlayerCore_Step_0095(node, &target_vec);

    PlayerCore_Math_0146(&target_vec);
    if (Archive_Step_0092(&target_vec, &state->eye_pos) < 10.0f) {
        PlayerCore_Step_0134(0);
    }

    state->step_factor = 0.200000003f;
}

void PlayerCore_Step_0081(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    s32 target_handle = PlayerCore_Step_0149();
    void *raw_flag = &gWorkMem_0466;
    s16 *flag_ptr = raw_flag;

    if (target_handle != 0) {
        Vec3f forward_dir;
        void *target_ptr = NULL;

        memcpy(&target_ptr, &target_handle, sizeof(target_handle));
        PlayerCore_Math_0133(&forward_dir, 0);
        PlayerCore_Math_0153(target_ptr, &state->track.eye);
        if (Archive_Leaf_0103(&forward_dir, &state->track.eye) < 0.0f) {
            Archive_Leaf_0101(&state->track.eye, &state->track.eye);
        }
    } else {
        Archive_Leaf_0106(&state->track.eye, 1.0f, 0.0f, 0.0f);
    }

    *flag_ptr = 1;
}

void PlayerCore_Leaf_0082(s32 unused_param) {
    void *raw_flag = &gWorkMem_0466;
    s16 *flag_ptr = raw_flag;

    (void)unused_param;
    *flag_ptr = 0;
}

void PlayerCore_Math_0083(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    Vec3f eye_pos;
    Vec3f focus_pos;
    Vec3f delta_vec;
    s16 target_yaw;
    s32 yaw_delta;
    s32 rot_step;
    f32 dist;
    f32 vel_len;
    s32 step_bits = 0;
    PlayerCamTargetActor *actor = NULL;

    if (gWorkMem_0459 == 0) {
        return;
    }

    Archive_Leaf_0097(&eye_pos, &state->eye_pos);
    memcpy(&actor, &gWorkMem_0460, sizeof(gWorkMem_0460));
    Archive_Leaf_0097(&focus_pos, &actor->pos);
    focus_pos.y = (f32)((f64)focus_pos.y + 18.0);
    target_yaw = (s16)((f32)actor->rot.y + 32768.0f);

    Archive_Leaf_0096(&delta_vec, &eye_pos, &focus_pos);
    yaw_delta = (s16)(target_yaw - PlayerCore_Math_0156(&delta_vec));
    rot_step = (s32)((f32)yaw_delta * 0.0625f * 1.0f);
    Archive_Math_0111(&delta_vec, &delta_vec, gStaticData_0561, rot_step);
    Archive_Leaf_0095(&eye_pos, &focus_pos, &delta_vec);
    Archive_Leaf_0096(&delta_vec, &focus_pos, &eye_pos);

    dist = Archive_Math_0093(&delta_vec);
    Archive_Math_0094(&delta_vec, &delta_vec, (dist - 30.0f) * 0.25f);
    Archive_Step_0107(&delta_vec);

    if (dist > 30.0f) {
        Archive_Leaf_0095(&eye_pos, &eye_pos, &delta_vec);
    } else if (dist < 30.0f) {
        Archive_Leaf_0095(&eye_pos, &eye_pos, &delta_vec);
    }

    Archive_Leaf_0096(&delta_vec, &eye_pos, &state->eye_pos);
    PlayerCore_Step_0095(node, &delta_vec);

    if (PlayerCore_Step_0140() == 0) {
        vel_len = Archive_Math_0093(&state->look_offset);
        if (vel_len > 6.80000019f) {
            Archive_Leaf_0099(&state->look_offset, &state->look_offset, 6.80000019f / vel_len);
        }
    }

    memcpy(&step_bits, &state->step_factor, sizeof(step_bits));
    PlayerCore_Math_0067(&state->eye_pos, &state->look_offset, state->step_factor);
    PlayerCore_Math_0070(&state->eye_pos, &state->look_offset, step_bits);
    PlayerCore_Math_0066(&state->eye_pos, &state->look_offset, step_bits);
}

void PlayerCore_Step_0084(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    Vec3f delta_vec;

    PlayerCore_Step_0100(node, gStaticData_1690);
    Archive_Leaf_0096(&delta_vec, gStaticData_1691, &state->eye_pos);
    Archive_Leaf_0099(&delta_vec, &delta_vec, 0.0625f);
    PlayerCore_Step_0095(node, &delta_vec);
}

void PlayerCore_Step_0085(void) {
    StageCrestHall_Math_0044(NULL);
}

void PlayerCore_Math_0086(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    Vec3f origin_vec;
    Vec3f offset_vec;
    Vec3f start_eye;
    void *raw_zero = gStaticData_1635;
    const Vec3f *zero_ptr = raw_zero;
    void *raw_offset = gStaticData_1636;
    const Vec3f *offset_ptr = raw_offset;
    PlayerCamTargetActor *actor = NULL;

    state->track.unused_1C = 0;
    state->track.unused_20 = 0;
    state->track.pitch = 0;
    state->track.yaw_offset = 0;
    state->track.blend = 1.0f;

    origin_vec = *zero_ptr;
    (void)origin_vec;

    PlayerCore_Math_0146(&start_eye);
    Archive_Leaf_0097(&state->track.eye, &start_eye);

    memcpy(&actor, &gWorkMem_0460, sizeof(gWorkMem_0460));
    state->track.yaw = actor->rot.y;

    offset_vec = *offset_ptr;
    Archive_Math_0111(&offset_vec, &offset_vec, gStaticData_0562, -state->track.pitch);
    Archive_Math_0111(&offset_vec, &offset_vec, gStaticData_0561, state->track.yaw_offset + state->track.yaw);
    Archive_Leaf_0095(&state->track.look, &state->track.eye, &offset_vec);
}

void PlayerCore_Math_0087(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    Vec3f eye_diff;
    Vec3f look_diff;

    Archive_Leaf_0096(&eye_diff, &state->eye_pos, &state->track.eye);
    Archive_Leaf_0096(&look_diff, &state->look_pos, &state->track.look);

    if (Archive_Math_0093(&eye_diff) < 0.00100000005f && Archive_Math_0093(&look_diff) < 0.00100000005f) {
        Camera_Leaf_0095();
        return;
    }

    PlayerCore_Step_0043(node, &state->track.look);
    Archive_Leaf_0097(&state->eye_pos, &state->track.eye);
}

s32 PlayerCore_Leaf_0088(void *node, s32 mode) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (mode > 0 && mode < 4) {
        state->sub_mode = PLAYER_CAM_SUBMODE_31;
    } else {
        state->sub_mode = mode;
    }
    state->flags |= 0x10;
    return 0;
}

s32 PlayerCore_Leaf_0089(void *node, s32 enable) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (enable != 0) {
        state->mode = 6;
    } else {
        state->mode = 0;
    }
    return 0;
}

s32 PlayerCore_Leaf_0090(void *node, s32 enable) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (enable != 0) {
        state->mode = 7;
    } else {
        state->mode = 0;
    }
    return 0;
}

s32 PlayerCore_Leaf_0091(void *node) {
    PlayerCamOwner *cam = node;
    s32 mode = cam->state->mode;

    return (mode == 2 || mode == 3);
}

void PlayerCore_Step_0092(void *node, s32 active) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x93) != 0 && CoreObj_Leaf_0106(gWorkMem_0431, 0x94) == 0) {
        if (active != 0) {
            if (state->mode == 0 && StageCrestHall_Step_0040() == 1) {
                state->mode = 9;
            }
        } else if (state->mode == 9) {
            void *crest_arg = NULL;

            memcpy(&crest_arg, &gWorkMem_0490, sizeof(gWorkMem_0490));
            state->mode = 0;
            StageCrestHall_Math_0041(crest_arg);
            Camera_Step_0023(node);
            PlayerCore_Step_0105(node);
            state->cutscene_done = 1;
            Archive_Leaf_0011(0x4000, 8, 0, 0, 0);
        }
    } else if (active != 0) {
        if (state->mode == 0 || state->mode == 8) {
            state->mode = 2;
            PlayerCore_Leaf_0072(node);
        }
    } else if (state->mode == 2) {
        if (state->sub_mode == PLAYER_CAM_SUBMODE_33) {
            state->mode = 8;
        } else {
            state->mode = 0;
        }
        PlayerCore_Step_0073(node);
    }
}

void PlayerCore_Step_0093(void *node, void *out_pos) {
    PlayerCamOwner *cam = node;

    Archive_Leaf_0097(out_pos, &cam->state->eye_pos);
}

void PlayerCore_Step_0094(void *node, void *pos) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (PlayerCore_Leaf_0091(node) == 0) {
        Archive_Leaf_0097(&state->eye_pos, pos);
    }
}

void PlayerCore_Step_0095(void *node, void *delta) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    Archive_Leaf_0095(&state->look_offset, &state->look_offset, delta);
}

void PlayerCore_Step_0096(void *node, void *delta) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    Archive_Leaf_0096(&state->look_offset, &state->look_offset, delta);
}

s32 PlayerCore_Leaf_0097(void *node, void *out_min, void *out_max) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    f32 *min_ptr = out_min;
    f32 *max_ptr = out_max;

    *min_ptr = state->dist_min;
    *max_ptr = state->dist_max;
    return 0;
}

s32 PlayerCore_Leaf_0098(void *node, f32 min_dist, f32 max_dist) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    state->dist_min = min_dist;
    state->dist_max = max_dist;
    return 0;
}

s32 PlayerCore_Math_0099(void *node, f32 amp, f32 duration_sec, s32 mode) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;
    s32 frame_count;

    state->shake_amp = amp;
    frame_count = (s32)Archive_Leaf_0115(duration_sec * 30.0f);
    state->shake_timer = frame_count;
    state->shake_duration = frame_count;
    state->shake_mode = (u8)mode;
    return 0;
}

void PlayerCore_Step_0100(void *node, void *target_pos) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (PlayerCore_Leaf_0091(node) == 0) {
        Vec3f delta_vec;

        PlayerCore_Step_0192(state->target_obj, &state->look_pos);
        Archive_Leaf_0096(&delta_vec, target_pos, &state->look_pos);
        Archive_Leaf_0099(&delta_vec, &delta_vec, 0.0625f);
        Archive_Leaf_0095(&state->look_pos, &state->look_pos, &delta_vec);
        PlayerCore_Step_0191(state->target_obj, &state->look_pos);
    }
}

void PlayerCore_Step_0101(void *node, void *look_pos) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (PlayerCore_Leaf_0091(node) == 0) {
        PlayerCore_Step_0191(state->target_obj, look_pos);
    }
}

void PlayerCore_Math_0102(void *node, void *target_eye) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (PlayerCore_Leaf_0091(node) == 0) {
        Vec3f delta_vec;

        state->step_factor = 0.0f;
        Archive_Leaf_0096(&delta_vec, target_eye, &state->eye_pos);
        Archive_Leaf_0099(&delta_vec, &delta_vec, 0.0625f);
        PlayerCore_Step_0095(node, &delta_vec);
    }
}

s32 PlayerCore_Step_0103(void *node) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    switch (state->sub_mode) {
        case PLAYER_CAM_SUBMODE_01:
            state->sub_mode = PLAYER_CAM_SUBMODE_02;
            break;
        case PLAYER_CAM_SUBMODE_02:
            state->sub_mode = PLAYER_CAM_SUBMODE_03;
            break;
        case PLAYER_CAM_SUBMODE_03:
            state->sub_mode = PLAYER_CAM_SUBMODE_01;
            break;
        case PLAYER_CAM_SUBMODE_31:
            if (state->mode == 8) {
                PlayerCore_Step_0106(node, 0);
                state->toggle_active = 1;
            }
            state->sub_mode = PLAYER_CAM_SUBMODE_30;
            break;
        case PLAYER_CAM_SUBMODE_30:
            if (state->toggle_active == 1) {
                state->toggle_active = 0;
                state->sub_mode = PLAYER_CAM_SUBMODE_33;
                state->mode = 8;
            } else {
                if (state->mode == 8) {
                    PlayerCore_Step_0106(node, 0);
                    state->toggle_active = 1;
                }
                state->sub_mode = PLAYER_CAM_SUBMODE_31;
            }
            break;
        case PLAYER_CAM_SUBMODE_33:
            PlayerCore_Step_0106(node, 0);
            state->toggle_active = 1;
            state->sub_mode = PLAYER_CAM_SUBMODE_31;
            break;
    }
    return 0;
}

void PlayerCore_Step_0104(void *node, s32 enable) {
    PlayerCamOwner *cam = node;
    PlayerCamState *state = cam->state;

    if (enable != 0) {
        if (state->mode != 3) {
            state->mode = 3;
            PlayerCore_Step_0081(node);
        }
    } else if (state->mode == 3) {
        state->mode = 0;
        PlayerCore_Leaf_0082(0);
    }
}
