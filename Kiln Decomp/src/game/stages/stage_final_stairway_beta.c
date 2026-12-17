/* Camera tracking and player helper routines for the final stairway stage. */

#include "game_api.h"
#include "stages/stage_final_stairway_beta.h"

static StageStairwayCamState sCamState = { 0 };

void StageFinalStairway_Math_0043(void *camera_arg) {
    StageStairwayCamObj *cam_obj = camera_arg;
    StageStairwayCamData *cam_data = cam_obj->cam_data;
    StageStairwayBossObj *boss = sCamState.target_obj;
    StageStairwayLimb *player_limb = NULL;
    StageStairwayPlayerExtra *player_extra = NULL;
    StageStairwayLimb *anchor_limb = NULL;
    StageStairwayLimb *boss_limb;
    StageStairwayBossParams *boss_params;
    StageStairwayWorkFlags *work_flags;
    Vec3f player_pos;
    Vec3f eye_target;
    Vec3f look_target;
    Vec3f boss_pos;
    Vec3f dir_vec;
    Vec3f flat_cam_eye;
    void *raw_work;
    f32 center_dist;
    f32 max_dist;
    s32 snap_flag;

    if (boss == NULL) {
        sCamState.target_obj = CoreObj_Step_0056(sCamState.target_id & 0x7FF);
        boss = sCamState.target_obj;
    }
    if ((boss != NULL) && (boss->flags & 0x8000U)) {
        sCamState.target_obj = NULL;
        boss = NULL;
    }
    if (boss == NULL) {
        return;
    }

    memcpy(&player_limb, &gWorkMem_0460,
           sizeof(player_limb) < sizeof(gWorkMem_0460) ? sizeof(player_limb) : sizeof(gWorkMem_0460));
    if (player_limb == NULL) {
        return;
    }

    snap_flag = 0;
    boss_limb = boss->root_limb;
    boss_params = boss->params;
    Archive_Leaf_0097(&player_pos, &player_limb->pos);

    memcpy(&player_extra, &gGameState.state_field_2968,
           sizeof(player_extra) < sizeof(gGameState.state_field_2968) ? sizeof(player_extra)
                                                                      : sizeof(gGameState.state_field_2968));
    player_pos.y += player_extra->cam_height_offset;

    {
        void *anchor_raw = gGameState.state_field_2960;
        anchor_limb = anchor_raw;
    }
    if (anchor_limb->pos.y < sCamState.height_threshold) {
        sCamState.mode = 2;
    }
    if (boss_params->flags & 0x40000U) {
        sCamState.mode = 1;
    }
    if (boss->active_state <= 0) {
        return;
    }

    if (sCamState.mode == 1) {
        Vec3f cam_offset;
        u16 yaw_angle = (u16)(boss_limb->rot.y + 0x4000);
        StageStairwayLimb *node = boss_limb->child->child->child->child->child->child;
        f32 step_dist;

        sCamState.target_yaw = (s16)yaw_angle;
        cam_offset.x = ((f32)sins(yaw_angle) / 32768.0f) * 60.0f;
        cam_offset.y = 20.0f;
        cam_offset.z = ((f32)coss(yaw_angle) / 32768.0f) * 60.0f;

        Archive_Leaf_0095(&cam_offset, &cam_offset, &node->transform->offset);
        Archive_Leaf_0096(&eye_target, &cam_offset, &cam_data->eye_pos);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&eye_target), 30.0f, 0.0f, 4.0f, snap_flag);
        Archive_Math_0094(&eye_target, &eye_target, step_dist);
        PlayerCore_Step_0095(cam_obj, &eye_target);

        Archive_Leaf_0097(&look_target, &boss_limb->pos);
        Archive_Leaf_0096(&look_target, &look_target, &cam_data->look_at);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&look_target), 30.0f, 0.0f, 4.0f, 0);
        Archive_Math_0094(&look_target, &look_target, step_dist);
        Archive_Leaf_0095(&look_target, &look_target, &cam_data->look_at);
        PlayerCore_Step_0043(cam_obj, &look_target);

        if (!(boss_params->flags & 0x40000U)) {
            sCamState.mode = 0;
        }
        return;
    }

    if (sCamState.mode == 2) {
        Vec3f fallback_pos;
        f32 step_dist;

        fallback_pos.x = sCamState.center_pos.x;
        fallback_pos.y = anchor_limb->pos.y;
        fallback_pos.z = sCamState.center_pos.z;

        Archive_Leaf_0096(&fallback_pos, &fallback_pos, &anchor_limb->pos);
        Archive_Math_0094(&fallback_pos, &fallback_pos, 2.0f);
        Archive_Leaf_0095(&fallback_pos, &player_limb->pos, &fallback_pos);
        StageFinalStairway_Math_0045(&fallback_pos, &snap_flag);

        Archive_Leaf_0096(&eye_target, &fallback_pos, &cam_data->eye_pos);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&eye_target), 30.0f, 0.0f, 4.0f, snap_flag);
        Archive_Math_0094(&eye_target, &eye_target, step_dist);
        PlayerCore_Step_0095(cam_obj, &eye_target);

        Archive_Leaf_0097(&look_target, &player_limb->pos);
        Archive_Leaf_0096(&look_target, &look_target, &cam_data->look_at);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&look_target), 30.0f, 0.0f, 4.0f, 0);
        Archive_Math_0094(&look_target, &look_target, step_dist);
        Archive_Leaf_0095(&look_target, &look_target, &cam_data->look_at);
        PlayerCore_Step_0043(cam_obj, &look_target);
        return;
    }

    if (boss_limb == NULL) {
        return;
    }

    Archive_Leaf_0097(&boss_pos, &boss_limb->pos);
    boss_pos.y += 25.0f;
    center_dist = Archive_Step_0092(&player_pos, &sCamState.center_pos);

    raw_work = &gWorkMem_0110;
    work_flags = raw_work;
    if ((work_flags->lock_target_active != 0) && (work_flags->lock_target_flags & 0x10U)) {
        f32 boss_dist = Archive_Step_0092(&player_pos, &boss_pos);
        f32 step_dist;

        Archive_Leaf_0096(&dir_vec, &player_pos, &boss_pos);
        max_dist = (center_dist > 140.0f) ? 80.0f : 60.0f;

        if ((boss_params->phase_timer == 0.0f) && ((boss_params->flags & 0x30000000U) != 0x30000000U)) {
            if (boss_dist < 50.0f) {
                boss_dist = max_dist;
            }
            if (boss_dist < 55.0f) {
                boss_dist = 55.0f;
            }
            if (max_dist < boss_dist) {
                boss_dist = max_dist;
            }
            Archive_Math_0094(&dir_vec, &dir_vec, boss_dist);
            Archive_Leaf_0095(&eye_target, &player_pos, &dir_vec);
            StageFinalStairway_Math_0045(&eye_target, &snap_flag);
        } else {
            Vec3f flat_boss_pos;
            f32 flat_dist;

            Archive_Leaf_0097(&flat_boss_pos, &boss_pos);
            flat_boss_pos.y = player_pos.y;
            flat_dist = Archive_Step_0092(&player_pos, &flat_boss_pos);
            if (flat_dist > 80.0f) {
                flat_dist = 80.0f;
            }
            if (flat_dist < 60.0f) {
                flat_dist = (60.0f * (1.0f - (flat_dist / 60.0f))) + 60.0f;
            }
            boss_dist = flat_dist;
            Archive_Math_0094(&dir_vec, &dir_vec, boss_dist);
            Archive_Leaf_0095(&eye_target, &player_pos, &dir_vec);
            StageFinalStairway_Math_0045(&eye_target, &snap_flag);
        }

        if (Archive_Step_0092(&eye_target, &player_pos) < boss_dist) {
            Vec3f horiz_vec;
            f32 saved_y = eye_target.y;

            Archive_Leaf_0096(&horiz_vec, &eye_target, &player_pos);
            horiz_vec.y = 0.0f;
            Archive_Math_0094(&eye_target, &horiz_vec, boss_dist);
            Archive_Leaf_0095(&eye_target, &eye_target, &player_pos);
            eye_target.y = saved_y;
        }

        Archive_Leaf_0096(&eye_target, &eye_target, &cam_data->eye_pos);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&eye_target), 30.0f, 0.0f, 10.0f, snap_flag);
        GfxVfx_Math_0123(&eye_target, step_dist);
        PlayerCore_Step_0095(cam_obj, &eye_target);

        Archive_Leaf_0095(&dir_vec, &cam_data->eye_pos, &eye_target);
        Archive_Leaf_0096(&sCamState.offset_vec, &dir_vec, &player_pos);
        Archive_Math_0094(&sCamState.offset_vec, &sCamState.offset_vec, 1.0f);

        Archive_Leaf_0097(&look_target, &boss_pos);
        Archive_Leaf_0096(&look_target, &look_target, &cam_data->look_at);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&look_target), 30.0f, 0.0f, 10.0f, 0);
        GfxVfx_Math_0123(&look_target, step_dist);
        Archive_Leaf_0095(&look_target, &look_target, &cam_data->look_at);

        Archive_Leaf_0097(&flat_cam_eye, &cam_data->eye_pos);
        flat_cam_eye.y = look_target.y;
        if (Archive_Step_0092(&flat_cam_eye, &look_target) < 1.0f) {
            look_target.x += 0.5f;
            look_target.z += 0.5f;
        }
        PlayerCore_Step_0043(cam_obj, &look_target);
        return;
    }

    {
        f32 step_dist;

        Archive_Math_0093(&sCamState.offset_vec);
        max_dist = (center_dist > 140.0f) ? 80.0f : 60.0f;

        if ((sCamState.offset_vec.y < 1.5f) || (sCamState.offset_vec.y > 2.5f)) {
            Archive_Math_0094(&sCamState.offset_vec, &sCamState.offset_vec, max_dist);
            snap_flag = 1;
            sCamState.offset_vec.y = 2.0f + ((sCamState.offset_vec.y - 2.0f) * 0.8f);
        }

        Archive_Math_0094(&sCamState.offset_vec, &sCamState.offset_vec, max_dist);
        Archive_Leaf_0095(&dir_vec, &player_pos, &sCamState.offset_vec);
        StageFinalStairway_Math_0045(&dir_vec, &snap_flag);

        Archive_Leaf_0096(&eye_target, &dir_vec, &cam_data->eye_pos);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&eye_target), 30.0f, 0.0f, 6.0f, snap_flag);
        GfxVfx_Math_0123(&eye_target, step_dist);
        PlayerCore_Step_0095(cam_obj, &eye_target);

        Archive_Leaf_0101(&dir_vec, &sCamState.offset_vec);
        Archive_Leaf_0095(&dir_vec, &player_pos, &dir_vec);
        Archive_Leaf_0096(&look_target, &dir_vec, &cam_data->look_at);
        step_dist = StageFinalStairway_Leaf_0044(Archive_Math_0093(&look_target), 30.0f, 0.0f, 6.0f, snap_flag);
        GfxVfx_Math_0123(&look_target, step_dist);
        Archive_Leaf_0095(&look_target, &look_target, &cam_data->look_at);

        Archive_Leaf_0097(&flat_cam_eye, &cam_data->eye_pos);
        flat_cam_eye.y = look_target.y;
        if (Archive_Step_0092(&flat_cam_eye, &look_target) < 1.0f) {
            look_target.x += 0.5f;
            look_target.z += 0.5f;
        }
        PlayerCore_Step_0043(cam_obj, &look_target);
    }
}

f32 StageFinalStairway_Leaf_0044(f32 dist, f32 denom, f32 min_val, f32 scale, s32 unclamped) {
    f32 ratio = dist / denom;
    f32 factor = ratio;

    if (unclamped == 0) {
        if (ratio < (min_val / denom)) {
            factor = 0.0f;
        }
        if (factor > 1.0f) {
            factor = 1.0f;
        }
    }
    return factor * scale;
}

s32 StageFinalStairway_Math_0045(void *pos_ptr, void *clamped_ptr) {
    Vec3f *pos = pos_ptr;
    s32 *clamped = clamped_ptr;
    Vec3f ref_pos = { 882.0f, 794.0f, -887.0f };

    if ((Archive_Step_0092(pos, &ref_pos) < 185.0f) && (pos->y < sCamState.min_y)) {
        pos->y = sCamState.min_y + 2.0f;
        *clamped = 1;
        return 1;
    }
    if (pos->y < sCamState.min_y) {
        pos->y = sCamState.min_y + 10.0f;
        *clamped = 1;
        return 1;
    }
    return 0;
}

s32 StageFinalStairway_Leaf_0046(f32 height, f32 limit, u32 reverse_dir) {
    if (height <= limit) {
        if (((reverse_dir != 0) && ((height + 10.0f) >= 87.0f)) ||
            ((reverse_dir == 0) && (height >= 87.0f))) {
            return 1;
        }
        return 0;
    }
    if (((reverse_dir == 0) && ((height - 10.0f) >= 87.0f)) ||
        ((reverse_dir != 0) && (height >= 87.0f))) {
        return 1;
    }
    return 0;
}

s32 StageFinalStairway_Step_0047(void) {
    void *player = NULL;

    memcpy(&player, &gWorkMem_0490,
           sizeof(player) < sizeof(gWorkMem_0490) ? sizeof(player) : sizeof(gWorkMem_0490));
    PlayerCore_Leaf_0109(player);
    return PlayerCore_Leaf_0088(player, 0x20);
}

s32 StageFinalStairway_Step_0048(void) {
    void *player = NULL;

    memcpy(&player, &gWorkMem_0490,
           sizeof(player) < sizeof(gWorkMem_0490) ? sizeof(player) : sizeof(gWorkMem_0490));
    return PlayerCore_Step_0110(player);
}
