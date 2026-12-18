/*
 * Maze Garden stage object state machine and boss/target camera controller.
 */

#include "game_api.h"
#include "stages/stage_maze_garden.h"

static MazeGardenCamState sCamState = {
    NULL, 1.0f, 35.0f, 20.0f, 0, 0, 0.0f, { 0.0f, 0.0f, 0.0f }, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0.0f, 0.0f, 0.0f
};

static const Vec3f sZeroVec = { 0.0f, 0.0f, 0.0f };

void *StageMazeGarden_Leaf_0001(void *node) {
    MazeGardenObject *obj = node;
    s16 depth;
    u8 state_id;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    state_id = obj->state_stack[(depth * 2) + 1];

    switch (state_id) {
        case MAZE_OBJ_STATE_INIT:
            StageMazeGarden_Math_0002(node);
            break;
        case MAZE_OBJ_STATE_UPDATE:
            StageMazeGarden_Leaf_0003(node);
            break;
        case MAZE_OBJ_STATE_CALLBACK:
            StageMazeGarden_Leaf_0004(node);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageMazeGarden_Math_0002(void *node) {
    MazeGardenObject *obj = node;
    MazeGardenFigure *ref_fig = NULL;
    MazeGardenFigure *fig;

    memcpy(&ref_fig, gStaticData_1622, sizeof(ref_fig));

    fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->dlist_offset = CVL_SEG06_OFF_006480;
    fig->flags |= 0x980;
    fig->param_40 = gGameState.state_field_2B14;
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
    fig->pos.y = 100.0f;
    fig->pos.x = ref_fig->pos.x;
    fig->scale.x = 0.129999995f;
    fig->scale.z = 0.129999995f;
    fig->pos.z = ref_fig->pos.z;
    obj->phase = 0;

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

s32 StageMazeGarden_Leaf_0003(void *node) {
    MazeGardenObject *obj = node;
    MazeGardenFigure *fig = obj->figure;
    MazeGardenFigure *ref_fig = NULL;

    memcpy(&ref_fig, gStaticData_1622, sizeof(ref_fig));

    if (obj->phase == -1) {
        obj->phase = 0;
        fig->pos.y = 100.0f;
    }

    fig->pos.x = ref_fig->pos.x;
    fig->pos.z = ref_fig->pos.z;

    if (obj->phase == 5) {
        obj->phase = 0;
        fig->pos.y = 100.0f;
    }
    if (obj->phase == 6) {
        obj->phase = 0;
        fig->pos.y = 250.0f;
    }

    fig->rot.y -= 0x48;
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
    return 0;
}

void StageMazeGarden_Leaf_0004(void *node) {
    MazeGardenObject *obj = node;

    obj->callback(obj);
}

void StageMazeGarden_Math_0005(void) {
    Vec3f init_pos;
    void *cam_handle = NULL;

    memcpy(&cam_handle, &gWorkMem_0490, sizeof(cam_handle));
    PlayerCore_Leaf_0088(cam_handle, 0x10);

    init_pos.x = 0.0f;
    init_pos.y = 20.0f;
    init_pos.z = 124.0f;
    PlayerCore_Step_0094(cam_handle, &init_pos);

    sCamState.look_offset_vel = 0.0f;
    sCamState.interp_speed = 1.0f;
    sCamState.max_look_offset = sCamState.look_offset_vel;
    sCamState.look_offset_dist = sCamState.max_look_offset;
    sCamState.prev_goal_dist = 0.0f;
    sCamState.look_y_offset = 35.0f;
    sCamState.goal_pos.z = sCamState.look_offset_dist;
    sCamState.goal_pos.y = sCamState.goal_pos.z;
    sCamState.angle_target = 0;
    sCamState.eye_y_offset = 20.0f;
    sCamState.saved_eye_y_offset = sCamState.prev_goal_dist;
    sCamState.goal_pos.x = sCamState.goal_pos.y;
    sCamState.target_obj = NULL;
    sCamState.mode_timer = 0;
    sCamState.close_cam_active = 0;
    sCamState.cam_mode = 0;
    sCamState.angle_curr = sCamState.angle_target;
    sCamState.cam_dist = sCamState.goal_pos.x;
    sCamState.saved_look_y_offset = sCamState.saved_eye_y_offset;
}

s32 StageMazeGarden_Math_0006(void *node) {
    MazeGardenCamCtrl *cam_ctrl = node;
    MazeGardenCamView *cam_view = cam_ctrl->cam_view;
    MazeGardenObject *target_obj = sCamState.target_obj;
    MazeGardenFigure *player_fig = NULL;
    MazeGardenFigure *target_fig;
    Vec3f zero_vec;
    Vec3f player_flat;
    Vec3f target_flat;
    Vec3f eye_flat;
    Vec3f desired_eye;
    Vec3f desired_look;
    MazeGardenColResult col_info;
    f32 player_target_dist;
    f32 eye_target_dist;
    f32 eye_step_dist;
    s16 angle_to_player;
    s16 angle_diff = 0;
    s32 idx;

    if (target_obj == NULL) {
        target_obj = CoreObj_Step_0056(0x20D4);
        sCamState.target_obj = target_obj;
    }
    if (target_obj != NULL && (target_obj->kind_id & CVL_FLAG_HIGH_BIT16)) {
        sCamState.target_obj = NULL;
        target_obj = NULL;
    }
    if (target_obj == NULL) {
        return 0;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    if (player_fig == NULL) {
        return 0;
    }

    zero_vec = sZeroVec;
    if (target_obj->state_stack[1] < 2) {
        return 0;
    }

    sCamState.interp_speed = 0.0f;
    target_fig = target_obj->figure;
    if (target_fig == NULL) {
        return 0;
    }

    player_flat.x = player_fig->pos.x;
    player_flat.y = 0.0f;
    player_flat.z = player_fig->pos.z;

    target_flat.x = target_fig->pos.x;
    target_flat.y = 0.0f;
    target_flat.z = target_fig->pos.z;

    player_target_dist = Archive_Step_0092(&player_flat, &target_flat);
    angle_to_player = CoreObj_Math_0112(player_fig->pos.x - target_fig->pos.x, player_fig->pos.z - target_fig->pos.z);

    eye_flat.x = cam_view->eye.x;
    eye_flat.y = 0.0f;
    eye_flat.z = cam_view->eye.z;
    eye_target_dist = Archive_Step_0092(&eye_flat, &target_flat);
    sCamState.cam_dist = eye_target_dist;

    if ((sCamState.cam_mode == MAZE_CAM_MODE_LOCKED || sCamState.cam_mode == MAZE_CAM_MODE_SWING) && sCamState.close_cam_active == 0) {
        sCamState.saved_eye_y_offset = sCamState.eye_y_offset;
        sCamState.saved_look_y_offset = sCamState.look_y_offset;
        sCamState.look_y_offset = sCamState.saved_eye_y_offset + 20.0f;
        sCamState.close_cam_active = 1;
        sCamState.cam_dist = 110.0f;
        sCamState.eye_y_offset = sCamState.saved_look_y_offset + 30.0f;
        sCamState.interp_speed = 1.0f;
    } else if (sCamState.close_cam_active != 0) {
        if (sCamState.cam_mode == MAZE_CAM_MODE_FOLLOW) {
            sCamState.close_cam_active = 0;
            sCamState.cam_dist = 110.0f;
            sCamState.look_y_offset = sCamState.saved_look_y_offset;
            sCamState.eye_y_offset = sCamState.saved_eye_y_offset;
            sCamState.interp_speed = 1.0f;
        } else {
            sCamState.cam_dist = 110.0f;
        }
    }

    switch (sCamState.cam_mode) {
        case MAZE_CAM_MODE_FOLLOW:
            if (player_target_dist > 60.0f || eye_target_dist < 60.0f) {
                f32 t = 1.0f - ((player_target_dist - 60.0f) / 240.0f);
                f32 inv_t = 1.0f - t;
                f32 base_cam_dist = (50.0f * inv_t) + 50.0f;
                f32 desired_cam_dist = base_cam_dist;
                MazeGardenObject *best_obstacle = NULL;
                f32 best_obstacle_dist = 0.0f;
                MazeGardenTargetRefs *refs = sCamState.target_obj->target_refs;
                s16 look_angle = CoreObj_Math_0112(cam_view->look.x - player_fig->pos.x, cam_view->look.z - player_fig->pos.z);

                angle_diff = sCamState.angle_curr - angle_to_player;
                sCamState.angle_curr = angle_to_player;
                sCamState.look_y_offset = (10.0f * t) + 35.0f;
                sCamState.eye_y_offset = (18.0f * inv_t) + 2.0f;

                for (idx = 0; idx < 2; idx = (idx + 1) & 0xFF) {
                    MazeGardenObject *candidate = refs->primary_nodes[idx];
                    Vec3f candidate_pos;
                    if (candidate != NULL && !(candidate->kind_id & 0x7FF) && GfxVfx_Math_0048(candidate, &candidate_pos) != 0) {
                        f32 candidate_dist = Archive_Step_0092(&player_fig->pos, &candidate_pos);
                        if (candidate_dist < 150.0f && best_obstacle_dist <= candidate_dist) {
                            s16 rel_angle = CoreObj_Math_0112(candidate_pos.x - player_fig->pos.x, candidate_pos.z - player_fig->pos.z) - look_angle;
                            s16 abs_rel_angle = rel_angle < 0 ? -rel_angle : rel_angle;
                            if (abs_rel_angle >= 0x1001) {
                                best_obstacle_dist = candidate_dist;
                                best_obstacle = candidate;
                            }
                        }
                    }
                }

                for (idx = 0; idx < 3; idx = (idx + 1) & 0xFF) {
                    MazeGardenObject *candidate = refs->secondary_nodes[idx];
                    Vec3f candidate_pos;
                    if (candidate != NULL && !(candidate->kind_id & 0) && GfxVfx_Math_0048(candidate, &candidate_pos) != 0) {
                        f32 candidate_dist = Archive_Step_0092(&player_fig->pos, &candidate_pos);
                        if (candidate_dist < 150.0f && best_obstacle_dist <= candidate_dist) {
                            s16 rel_angle = CoreObj_Math_0112(candidate_pos.x - player_fig->pos.x, candidate_pos.z - player_fig->pos.z) - look_angle;
                            s16 abs_rel_angle = rel_angle < 0 ? -rel_angle : rel_angle;
                            if (abs_rel_angle >= 0x1001) {
                                best_obstacle_dist = candidate_dist;
                                best_obstacle = candidate;
                            }
                        }
                    }
                }

                if (best_obstacle != NULL) {
                    f32 ratio = best_obstacle_dist / 150.0f;
                    f32 scaled_dist = ratio * 150.0f;
                    if (base_cam_dist < scaled_dist) {
                        desired_cam_dist = scaled_dist;
                        sCamState.eye_y_offset = (ratio * 18.0f) + 2.0f;
                    }
                    sCamState.interp_speed = 3.33333325f;
                }

                desired_eye.x = ((sins((u16)angle_to_player) / 32768.0f) * desired_cam_dist) + player_fig->pos.x;
                desired_eye.z = ((coss((u16)angle_to_player) / 32768.0f) * desired_cam_dist) + player_fig->pos.z;
                desired_eye.y = player_fig->pos.y + sCamState.eye_y_offset;
            } else {
                desired_eye = cam_view->eye;
                sCamState.cam_mode = MAZE_CAM_MODE_LOCKED;
            }
            break;

        case MAZE_CAM_MODE_LOCKED:
            if (sCamState.mode_timer != 0) {
                sCamState.mode_timer -= 1;
            }
            desired_eye = cam_view->eye;
            angle_diff = sCamState.angle_curr - angle_to_player;

            if (player_target_dist > 60.0f) {
                sCamState.mode_timer = 0;
                sCamState.cam_mode = MAZE_CAM_MODE_FOLLOW;
            } else {
                s16 abs_diff = angle_diff < 0 ? -angle_diff : angle_diff;
                if (abs_diff >= 0x4001 && sCamState.mode_timer == 0) {
                    if (angle_diff > 0) {
                        sCamState.angle_target = sCamState.angle_curr - 0x4000;
                    } else {
                        sCamState.angle_target = sCamState.angle_curr + 0x4000;
                    }
                    sCamState.cam_mode = MAZE_CAM_MODE_SWING;
                    sCamState.goal_pos.x = ((sins((u16)sCamState.angle_target) / 32768.0f) * sCamState.cam_dist) + target_fig->pos.x;
                    sCamState.goal_pos.z = ((coss((u16)sCamState.angle_target) / 32768.0f) * sCamState.cam_dist) + target_fig->pos.z;
                    sCamState.goal_pos.y = target_fig->pos.y + sCamState.eye_y_offset;
                } else if (sCamState.cam_dist != 110.0f) {
                    f32 dist_diff = 110.0f - sCamState.cam_dist;
                    f32 abs_dist_diff = dist_diff < 0.0f ? -dist_diff : dist_diff;
                    if ((f64)abs_dist_diff < 0.01) {
                        sCamState.cam_dist = 110.0f;
                    } else {
                        sCamState.cam_dist += dist_diff / 3.0f;
                    }
                    desired_eye.x = ((sins((u16)sCamState.angle_curr) / 32768.0f) * sCamState.cam_dist) + target_fig->pos.x;
                    desired_eye.z = ((coss((u16)sCamState.angle_curr) / 32768.0f) * sCamState.cam_dist) + target_fig->pos.z;
                    desired_eye.y = target_fig->pos.y + sCamState.eye_y_offset;
                }
            }
            break;

        case MAZE_CAM_MODE_SWING: {
            f32 goal_dist;

            desired_eye = sCamState.goal_pos;
            goal_dist = Archive_Step_0092(&cam_view->eye, &sCamState.goal_pos);
            if (goal_dist < 5.0f || goal_dist == sCamState.prev_goal_dist) {
                sCamState.cam_mode = MAZE_CAM_MODE_LOCKED;
                sCamState.mode_timer = 15;
                sCamState.angle_curr = sCamState.angle_target;
            } else {
                sCamState.prev_goal_dist = goal_dist;
            }
            break;
        }

        default:
            break;
    }

    GfxRender_Math_0090(&desired_eye, &col_info);
    if (col_info.flags & 0x800) {
        desired_eye.y += col_info.floor_y_high + sCamState.eye_y_offset;
    } else if (col_info.flags & 0x8000) {
        desired_eye.y += col_info.floor_y_low + sCamState.eye_y_offset;
    }

    GfxVfx_Leaf_0136(&desired_eye, &desired_eye, &cam_view->eye);
    eye_step_dist = Archive_Step_0092(&desired_eye, &zero_vec);
    if (sCamState.interp_speed == 0.0f) {
        sCamState.interp_speed = 10.0f;
    }
    GfxVfx_Math_0123(&desired_eye, sCamState.interp_speed);
    PlayerCore_Step_0095(cam_ctrl, &desired_eye);

    switch (sCamState.cam_mode) {
        case MAZE_CAM_MODE_FOLLOW: {
            s16 abs_diff = angle_diff < 0 ? -angle_diff : angle_diff;
            f32 abs_offset;
            u16 perp_angle;

            if (angle_diff > 0 && eye_step_dist > 1.0f && abs_diff >= 0x41) {
                if (sCamState.look_offset_vel < 0.0f) {
                    sCamState.look_offset_vel = 0.0f;
                }
                sCamState.look_offset_vel += 0.100000001f;
                if (sCamState.look_offset_vel > 10.0f) {
                    sCamState.look_offset_vel = 10.0f;
                }
            } else if (angle_diff < 0 && eye_step_dist > 1.0f && abs_diff >= 0x41) {
                if (sCamState.look_offset_vel > 0.0f) {
                    sCamState.look_offset_vel = 0.0f;
                }
                sCamState.look_offset_vel -= 0.100000001f;
                if (sCamState.look_offset_vel < -10.0f) {
                    sCamState.look_offset_vel = -10.0f;
                }
            } else if (sCamState.look_offset_dist > 0.0f) {
                sCamState.look_offset_vel -= 0.200000003f;
                if (sCamState.look_offset_vel <= 0.0f) {
                    sCamState.look_offset_vel = -(sCamState.look_offset_dist / 30.0f);
                }
            } else if (sCamState.look_offset_dist < 0.0f) {
                sCamState.look_offset_vel += 0.200000003f;
                if (sCamState.look_offset_vel >= 0.0f) {
                    sCamState.look_offset_vel = -(sCamState.look_offset_dist / 30.0f);
                }
            }

            sCamState.look_offset_dist += sCamState.look_offset_vel;
            abs_offset = sCamState.look_offset_dist < 0.0f ? -sCamState.look_offset_dist : sCamState.look_offset_dist;
            if (sCamState.max_look_offset < abs_offset) {
                if (sCamState.look_offset_dist > 0.0f) {
                    sCamState.look_offset_dist = sCamState.max_look_offset;
                } else {
                    sCamState.look_offset_dist = -sCamState.max_look_offset;
                }
                sCamState.look_offset_vel = 0.0f;
            }

            perp_angle = (u16)(angle_to_player + 0xC000);
            desired_look.x = (sins(perp_angle) / 32768.0f) * sCamState.look_offset_dist;
            desired_look.z = (coss(perp_angle) / 32768.0f) * sCamState.look_offset_dist;
            break;
        }

        case MAZE_CAM_MODE_LOCKED:
        case MAZE_CAM_MODE_SWING: {
            u16 perp_angle;

            if (sCamState.look_offset_dist != 0.0f) {
                if (sCamState.look_offset_dist > 0.0f) {
                    sCamState.look_offset_dist -= 2.0f;
                    if (sCamState.look_offset_dist < 0.0f) {
                        sCamState.look_offset_dist = 0.0f;
                    }
                } else {
                    sCamState.look_offset_dist += 2.0f;
                    if (sCamState.look_offset_dist > 0.0f) {
                        sCamState.look_offset_dist = 0.0f;
                    }
                }
            } else {
                sCamState.look_offset_dist = 0.0f;
            }

            perp_angle = (u16)(angle_to_player + 0xC000);
            desired_look.x = (sins(perp_angle) / 32768.0f) * sCamState.look_offset_dist;
            desired_look.z = (coss(perp_angle) / 32768.0f) * sCamState.look_offset_dist;
            break;
        }

        default:
            break;
    }

    sCamState.max_look_offset = (player_target_dist / 300.0f) * 100.0f;
    desired_look.y = sCamState.look_y_offset;
    GfxVfx_Leaf_0136(&desired_look, &desired_look, &cam_view->look);
    if (sCamState.look_offset_vel != 0.0f && sCamState.interp_speed == 0.0f) {
        GfxVfx_Math_0123(&desired_look, 10.0f);
    } else {
        GfxVfx_Math_0123(&desired_look, sCamState.interp_speed);
    }
    Archive_Leaf_0095(&desired_look, &desired_look, &cam_view->look);
    PlayerCore_Step_0043(cam_ctrl, &desired_look);

    switch (sCamState.cam_mode) {
        case MAZE_CAM_MODE_FOLLOW:
            if (eye_step_dist != 0.0f) {
                if (sCamState.interp_speed < 0.100000001f) {
                    sCamState.interp_speed = 0.100000001f;
                } else {
                    sCamState.interp_speed *= 1.20000005f;
                }
            } else {
                if (sCamState.interp_speed < 0.100000001f) {
                    sCamState.interp_speed = 0.100000001f;
                } else {
                    sCamState.interp_speed /= 1.5f;
                }
            }
            break;

        case MAZE_CAM_MODE_LOCKED:
        case MAZE_CAM_MODE_SWING:
            sCamState.interp_speed = 13.0f;
            break;

        default:
            break;
    }

    return 0;
}
