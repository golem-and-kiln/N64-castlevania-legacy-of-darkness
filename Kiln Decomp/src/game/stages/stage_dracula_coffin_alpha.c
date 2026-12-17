/* Dracula coffin stage camera controller and vector orientation helpers. */

#include "game_api.h"
#include "stages/stage_dracula_coffin_alpha.h"

static DraculaCoffinState sCoffinState = { 0 };

void StageDraculaCoffin_Math_0021(void *owner) {
    DraculaCoffinObject *owner_obj = owner;
    DraculaCoffinCameraData *cam_data = owner_obj->figure;
    DraculaCoffinObject *target_obj = sCoffinState.target_obj;
    DraculaCoffinActor *target_actor;
    DraculaCoffinActor *player_actor;
    void *player_raw = NULL;
    void *input_raw = gWorkMem_0110;
    const DraculaCoffinInputState *input = input_raw;
    Vec3f dir_vec;
    Vec3f player_pos;
    Vec3f target_pos;
    Vec3f to_player;
    Vec3f flat_delta;
    Vec3f fwd_vec;
    Vec3f offset_vec;
    Vec3f eye_pos;
    Vec3f look_pos;
    f32 dist;
    s16 phase;

    if (target_obj == NULL) {
        switch (sCoffinState.mode) {
            case DRACULA_COFFIN_MODE_0: {
                DraculaCoffinObject *obj = CoreObj_Step_0056(0x20F4);
                DraculaCoffinTargetFigure *target_fig;

                sCoffinState.target_obj = obj;
                target_fig = obj->figure;
                sCoffinState.figure_data = &target_fig->data_dc;
                sCoffinState.phase = DRACULA_COFFIN_PHASE_2;
                break;
            }
            case DRACULA_COFFIN_MODE_1:
                sCoffinState.target_obj = CoreObj_Step_0056(0x20B2);
                sCoffinState.phase = DRACULA_COFFIN_PHASE_2;
                break;
            case DRACULA_COFFIN_MODE_2:
                sCoffinState.target_obj = CoreObj_Step_0056(0x20F3);
                sCoffinState.phase = DRACULA_COFFIN_PHASE_4;
                break;
            default:
                break;
        }

        sCoffinState.angle = CoreObj_Math_0112(
            cam_data->eye_offset.x - cam_data->look_offset.x,
            cam_data->eye_offset.z - cam_data->look_offset.z
        );
        sCoffinState.turn_dir = 0;
        target_obj = sCoffinState.target_obj;
    }

    if (target_obj == NULL) {
        return;
    }

    target_actor = target_obj->actor;
    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_actor = player_raw;

    dir_vec.x = (f32)sins((u16)sCoffinState.angle) / 32768.0f;
    dir_vec.y = 0.0f;
    dir_vec.z = (f32)coss((u16)sCoffinState.angle) / 32768.0f;

    Archive_Leaf_0097(&player_pos, &player_actor->pos);
    Archive_Leaf_0097(&target_pos, &target_actor->pos);
    Archive_Leaf_0096(&to_player, &target_pos, &player_pos);

    flat_delta.x = to_player.x;
    flat_delta.y = 0.0f;
    flat_delta.z = to_player.z;
    dist = Archive_Math_0093(&flat_delta);

    if ((f64)dist > 1.0) {
        fwd_vec.x = to_player.x;
        fwd_vec.y = 0.0f;
        fwd_vec.z = to_player.z;
    } else {
        u16 adj_angle = (u16)(player_actor->yaw - 0x4000);

        fwd_vec.x = -((f32)sins(adj_angle) / 32768.0f);
        fwd_vec.y = 0.0f;
        fwd_vec.z = -((f32)coss(adj_angle) / 32768.0f);
    }
    Archive_Math_0102(&fwd_vec, &fwd_vec);

    phase = sCoffinState.phase;
    switch (phase) {
        case DRACULA_COFFIN_PHASE_0:
            if (input->buttons_held != 0 && (input->buttons_pressed & 0x10U) != 0U) {
                sCoffinState.phase = DRACULA_COFFIN_PHASE_1;
                phase = sCoffinState.phase;
            }
            break;
        case DRACULA_COFFIN_PHASE_1:
            if (input->buttons_held == 0 || (input->buttons_pressed & 0x10U) == 0U) {
                sCoffinState.phase = DRACULA_COFFIN_PHASE_2;
                phase = sCoffinState.phase;
            }
            break;
        case DRACULA_COFFIN_PHASE_2:
        case DRACULA_COFFIN_PHASE_5:
            if (input->buttons_held != 0 && (input->buttons_pressed & 0x10U) != 0U) {
                sCoffinState.phase = DRACULA_COFFIN_PHASE_1;
                phase = sCoffinState.phase;
            }
            break;
        default:
            break;
    }

    switch (phase) {
        case DRACULA_COFFIN_PHASE_0:
        case DRACULA_COFFIN_PHASE_2:
        case DRACULA_COFFIN_PHASE_5: {
            Vec3f scaled_vec;
            Vec3f side_pos;
            s32 turn_dir;
            s32 should_rotate;
            f64 clamped_d;
            f32 clamped_dist;
            f32 dot_fwd;
            f32 dot_scale;
            f32 sqrt_dot;
            f32 sqrt_dist;
            f32 cam_dist;
            f32 offset_len;
            f64 eye_radius;

            scaled_vec.x = to_player.x * 0.25f;
            scaled_vec.y = to_player.y * 0.25f;
            scaled_vec.z = to_player.z * 0.25f;
            if ((f64)Archive_Math_0093(&scaled_vec) > 30.0) {
                Archive_Math_0094(&scaled_vec, &scaled_vec, 30.0f);
            }

            look_pos.x = scaled_vec.x + player_pos.x;
            look_pos.y = (f32)((f64)player_pos.y + 5.0);
            look_pos.z = scaled_vec.z + player_pos.z;

            side_pos.x = ((f64)dir_vec.x > 0.0) ? 35.0f : -35.0f;
            side_pos.y = 0.0f;
            if ((f64)dir_vec.z > 0.0) {
                side_pos.z = (f32)((((f64)look_pos.z - 130.0) * 0.65) + 130.0);
            } else {
                side_pos.z = (f32)((f64)look_pos.z * 0.65);
            }

            offset_vec.x = side_pos.x - look_pos.x;
            offset_vec.y = 0.0f;
            offset_vec.z = side_pos.z - look_pos.z;

            turn_dir = StageDraculaCoffin_Leaf_0022(&dir_vec, &offset_vec);
            should_rotate = (turn_dir == sCoffinState.turn_dir);
            if (!should_rotate) {
                s32 dot_bits = StageDraculaCoffin_Step_0023(&dir_vec, &offset_vec);
                f32 align_dot = 0.0f;

                memcpy(&align_dot, &dot_bits, sizeof(align_dot));
                if (align_dot < ((f32)coss(0x800) / 32768.0f)) {
                    should_rotate = 1;
                }
            }

            if (should_rotate) {
                Vec3f step_vec;
                s32 new_dir;

                sCoffinState.turn_dir = turn_dir;
                sCoffinState.angle = (s16)(sCoffinState.angle + (s16)(turn_dir * 409));

                step_vec.x = (f32)sins((u16)sCoffinState.angle) / 32768.0f;
                step_vec.y = 0.0f;
                step_vec.z = (f32)coss((u16)sCoffinState.angle) / 32768.0f;
                new_dir = StageDraculaCoffin_Leaf_0022(&step_vec, &offset_vec);
                if ((new_dir * turn_dir) <= 0) {
                    s32 step_dot_bits = StageDraculaCoffin_Step_0023(&step_vec, &offset_vec);
                    f32 step_dot = 0.0f;

                    memcpy(&step_dot, &step_dot_bits, sizeof(step_dot));
                    if ((f64)step_dot > 0.0) {
                        if (sCoffinState.phase == DRACULA_COFFIN_PHASE_2
                            || sCoffinState.phase == DRACULA_COFFIN_PHASE_5) {
                            sCoffinState.phase = DRACULA_COFFIN_PHASE_0;
                        }
                        sCoffinState.angle = CoreObj_Math_0112(offset_vec.x, offset_vec.z);
                    }
                }

                dir_vec.x = (f32)sins((u16)sCoffinState.angle) / 32768.0f;
                dir_vec.y = 0.0f;
                dir_vec.z = (f32)coss((u16)sCoffinState.angle) / 32768.0f;
            }

            clamped_d = (f64)(f32)((f64)dist - 30.0);
            if (clamped_d < 0.0) {
                clamped_dist = 0.0f;
            } else if (clamped_d > 500.0) {
                clamped_dist = (f32)500.0;
            } else {
                clamped_dist = (f32)clamped_d;
            }

            dot_fwd = Archive_Leaf_0103(&dir_vec, &fwd_vec);
            dot_scale = (0.0 <= (f64)dot_fwd) ? -0.300000012f : 1.20000005f;
            sqrt_dot = __osSdkHelper_118((f32)((f64)((dot_fwd * dot_fwd) / (1.0f * 1.0f)) + 1.0));
            sqrt_dist = __osSdkHelper_118(
                (f32)((f64)((clamped_dist * clamped_dist) / (100.0f * 100.0f)) + 1.0)
            );
            cam_dist = (f32)((((f64)((sqrt_dot * (-dot_scale)) + dot_scale) + 2.0) * (f64)clamped_dist) * 0.6)
                     + ((20.0f * sqrt_dist) - 20.0f);
            offset_len = __osSdkHelper_118(
                (offset_vec.z * offset_vec.z) + (offset_vec.x * offset_vec.x)
            );

            if ((f64)cam_dist < 0.0) {
                cam_dist = 0.0f;
            } else if (offset_len < cam_dist) {
                cam_dist = offset_len;
            }

            eye_radius = 50.0 + (f64)cam_dist;
            eye_pos.x = (f32)(((f64)dir_vec.x * eye_radius) + (f64)look_pos.x);
            eye_pos.y = (f32)(((f64)cam_dist / 10.0) + 25.0);
            eye_pos.z = (f32)(((f64)dir_vec.z * eye_radius) + (f64)look_pos.z);
            phase = sCoffinState.phase;
            break;
        }
        case DRACULA_COFFIN_PHASE_1:
            look_pos.x = target_pos.x;
            look_pos.y = target_pos.y;
            look_pos.z = target_pos.z;
            eye_pos.x = (f32)((f64)player_pos.x - ((f64)fwd_vec.x * 30.0));
            eye_pos.y = (f32)((f64)player_pos.y + 20.0);
            eye_pos.z = (f32)((f64)player_pos.z - ((f64)fwd_vec.z * 30.0));
            sCoffinState.angle = CoreObj_Math_0112(-fwd_vec.x, -fwd_vec.z);
            phase = sCoffinState.phase;
            break;
        case DRACULA_COFFIN_PHASE_3:
            look_pos.x = target_pos.x;
            look_pos.y = (f32)((f64)target_pos.y + 10.0);
            look_pos.z = target_pos.z;
            eye_pos.x = target_pos.x;
            eye_pos.y = (f32)((f64)target_pos.y + 25.0);
            eye_pos.z = (f32)((f64)target_pos.z - 40.0);
            sCoffinState.timer--;
            sCoffinState.angle = -32768;
            if (sCoffinState.timer < 0) {
                sCoffinState.phase = DRACULA_COFFIN_PHASE_5;
                phase = sCoffinState.phase;
            }
            break;
        case DRACULA_COFFIN_PHASE_4:
            sCoffinState.angle = 0;
            look_pos.x = target_pos.x;
            look_pos.y = (f32)((f64)target_pos.y + 10.0);
            look_pos.z = target_pos.z;
            eye_pos.x = target_pos.x;
            eye_pos.y = 25.0f;
            eye_pos.z = 20.0f;
            break;
        default:
            break;
    }

    switch (phase) {
        case DRACULA_COFFIN_PHASE_0:
        case DRACULA_COFFIN_PHASE_3:
            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_data->eye_offset);
            GfxVfx_Math_0123(&eye_pos, 10.0f);
            Archive_Step_0107(&eye_pos);
            PlayerCore_Step_0095(owner, &eye_pos);
            PlayerCore_Step_0043(owner, &look_pos);
            break;
        case DRACULA_COFFIN_PHASE_1:
        case DRACULA_COFFIN_PHASE_2:
        case DRACULA_COFFIN_PHASE_5: {
            f32 eye_scale;
            f32 look_scale;
            f32 abs_y;

            if (phase == DRACULA_COFFIN_PHASE_2) {
                eye_scale = 5.0f;
            } else if (phase == DRACULA_COFFIN_PHASE_5) {
                eye_scale = 30.0f;
            } else {
                eye_scale = 10.0f;
            }

            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_data->eye_offset);
            GfxVfx_Math_0123(&eye_pos, eye_scale);
            Archive_Step_0107(&eye_pos);
            PlayerCore_Step_0095(owner, &eye_pos);

            Archive_Leaf_0096(&look_pos, &look_pos, &cam_data->look_offset);
            abs_y = (look_pos.y < 0.0f) ? -look_pos.y : look_pos.y;
            if (sCoffinState.phase == DRACULA_COFFIN_PHASE_2) {
                f64 scaled_y = (f64)(f32)((f64)abs_y * 0.2);

                if (scaled_y < 2.0) {
                    look_scale = 2.0f;
                } else if (scaled_y > 10.0) {
                    look_scale = (f32)10.0;
                } else {
                    look_scale = (f32)scaled_y;
                }
            } else {
                f64 scaled_y = (f64)(f32)((f64)abs_y * 0.4);

                if (scaled_y < 0.0) {
                    look_scale = 0.0f;
                } else if (scaled_y > 10.0) {
                    look_scale = (f32)10.0;
                } else {
                    look_scale = (f32)scaled_y;
                }
            }

            GfxVfx_Math_0123(&look_pos, look_scale);
            Archive_Step_0107(&look_pos);
            Archive_Leaf_0095(&look_pos, &look_pos, &cam_data->look_offset);
            PlayerCore_Step_0043(owner, &look_pos);
            break;
        }
        case DRACULA_COFFIN_PHASE_4:
            sCoffinState.phase = DRACULA_COFFIN_PHASE_3;
            Archive_Leaf_0096(&eye_pos, &eye_pos, &cam_data->eye_offset);
            PlayerCore_Step_0095(owner, &eye_pos);
            PlayerCore_Step_0043(owner, &look_pos);
            break;
        default:
            break;
    }
}

s32 StageDraculaCoffin_Leaf_0022(void *vec_a, void *vec_b) {
    Vec3f cross;

    Archive_Leaf_0104(&cross, vec_a, vec_b);
    if ((f64)cross.y == 0.0) {
        if ((f64)Archive_Leaf_0103(vec_a, vec_b) > 0.0) {
            return 0;
        }
        return 1;
    }
    if ((f64)cross.y > 0.0) {
        return 1;
    }
    return -1;
}

/*
 * Computes the dot product of two normalized vectors.
 * Returns the f32 result marshaled as s32 bits via memcpy to match the
 * declared s32 prototype in game_api.h.
 */
s32 StageDraculaCoffin_Step_0023(void *vec_a, void *vec_b) {
    Vec3f norm_a;
    Vec3f norm_b;
    f32 dot;
    s32 bits = 0;

    Archive_Math_0102(&norm_a, vec_a);
    Archive_Math_0102(&norm_b, vec_b);
    dot = Archive_Leaf_0103(&norm_a, &norm_b);
    memcpy(&bits, &dot, sizeof(bits));
    return bits;
}
