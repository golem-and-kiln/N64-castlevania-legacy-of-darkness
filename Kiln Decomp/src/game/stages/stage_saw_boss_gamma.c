/* Saw-boss arena camera tracking, interpolation, and floor-clamp helpers. */

#include "game_api.h"
#include "stages/stage_saw_boss_gamma.h"

static SawBossCamContext sSawBossCam = {
    NULL,
    0,
    0,
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 0.0f, 0.0f },
    0.0f,
    0.0f,
    0,
    { 0.0f, 0.0f, 0.0f },
    { 0.0f, 100.0f, 0.0f }
};

static const f32 sCamYDampFactor = 0.8f;

static void StageSawBoss_CopyHandlePtr(void *dst_ptr, const void *src_handle, size_t dst_size, size_t src_size) {
    size_t copy_size = dst_size < src_size ? dst_size : src_size;

    memcpy(dst_ptr, src_handle, copy_size);
}

static void StageSawBoss_AdjustLookAvoidEye(Vec3f *look_target, Vec3f *eye_pos) {
    Vec3f flat_eye;

    Archive_Leaf_0097(&flat_eye, eye_pos);
    flat_eye.y = look_target->y;
    if (Archive_Step_0092(&flat_eye, look_target) < 1.0f) {
        look_target->x += 0.5f;
        look_target->z += 0.5f;
    }
}

void StageSawBoss_Math_0074(void *cam_arg) {
    SawBossCameraArg *cam = cam_arg;
    SawBossCameraState *cam_state = cam->state;
    SawBossObject *boss = sSawBossCam.boss_obj;
    SawBossFigureNode *boss_fig;
    SawBossFigureNode *player_fig;
    SawBossFigureNode *secondary_fig = NULL;
    SawBossTargetOffsetInfo *target_info = NULL;
    u32 *state_flags_ptr = NULL;
    u32 *boss_flags_ptr;
    u32 state_flags;
    Vec3f player_pos;
    Vec3f eye_delta;
    Vec3f look_pos;
    s32 force_unclamped;

    if (boss == NULL) {
        boss = CoreObj_Step_0056(sSawBossCam.boss_kind & 0x7FF);
        sSawBossCam.boss_obj = boss;
    }
    if ((boss != NULL) && ((boss->kind_id & CVL_FLAG_HIGH_BIT16) != 0)) {
        sSawBossCam.boss_obj = NULL;
        boss = NULL;
    }
    if ((boss == NULL) || (gGameState.state_field_2960 == NULL)) {
        return;
    }

    boss_flags_ptr = boss->flags_ptr;
    force_unclamped = 0;
    StageSawBoss_CopyHandlePtr(&state_flags_ptr, &gGameState.state_field_2964,
                               sizeof(state_flags_ptr), sizeof(gGameState.state_field_2964));
    state_flags = *state_flags_ptr;
    boss_fig = boss->figure;

    {
        void *raw_player = gGameState.state_field_2960;
        player_fig = raw_player;
    }
    Archive_Leaf_0097(&player_pos, &player_fig->pos);

    StageSawBoss_CopyHandlePtr(&target_info, &gGameState.state_field_2968,
                               sizeof(target_info), sizeof(gGameState.state_field_2968));
    player_pos.y += target_info->height_offset;

    if ((*boss_flags_ptr & 0x40U) != 0U) {
        sSawBossCam.mode = 1;
    }
    if (player_fig->pos.y < sSawBossCam.fall_y_threshold) {
        sSawBossCam.mode = 3;
    }
    if (boss->phase < 2) {
        return;
    }

    if (sSawBossCam.mode == 1) {
        u16 yaw = (u16)(boss_fig->rot.y + 0x4000);
        Vec3f orbit_offset;
        Vec3f *anchor_pos = &boss_fig->first_child->first_child->next_sibling->next_sibling->next_sibling->world_pos;

        orbit_offset.y = 0.0f;
        orbit_offset.x = ((f32)sins(yaw) / 32768.0f) * 60.0f;
        orbit_offset.z = ((f32)coss(yaw) / 32768.0f) * 60.0f;
        Archive_Leaf_0095(&orbit_offset, &orbit_offset, anchor_pos);

        Archive_Leaf_0096(&eye_delta, &orbit_offset, &cam_state->eye_pos);
        Archive_Math_0094(&eye_delta, &eye_delta,
                          StageSawBoss_Leaf_0075(Archive_Math_0093(&eye_delta), 30.0f, 0.0f, 5.0f, 0));
        PlayerCore_Step_0095(cam_arg, &eye_delta);

        Archive_Leaf_0097(&look_pos, &boss_fig->pos);
        Archive_Leaf_0096(&look_pos, &look_pos, &cam_state->look_pos);
        Archive_Math_0094(&look_pos, &look_pos,
                          StageSawBoss_Leaf_0075(Archive_Math_0093(&look_pos), 30.0f, 0.0f, 5.0f, 0));
        Archive_Leaf_0095(&look_pos, &look_pos, &cam_state->look_pos);
        PlayerCore_Step_0043(cam_arg, &look_pos);

        if ((state_flags & 0x40U) == 0U) {
            sSawBossCam.mode = 2;
            sSawBossCam.timer = 0;
        }
        return;
    }

    if (sSawBossCam.mode == 2) {
        Vec3f unused_anchor = sSawBossCam.mode2_anchor;
        (void)unused_anchor;

        Archive_Leaf_0097(&look_pos, &player_fig->pos);
        Archive_Leaf_0096(&look_pos, &look_pos, &cam_state->look_pos);
        Archive_Math_0094(&look_pos, &look_pos,
                          StageSawBoss_Leaf_0075(Archive_Math_0093(&look_pos), 30.0f, 0.0f, 10.0f, 0));
        Archive_Leaf_0095(&look_pos, &look_pos, &cam_state->look_pos);
        PlayerCore_Step_0043(cam_arg, &look_pos);

        if (sSawBossCam.timer != 0) {
            sSawBossCam.timer += 1;
            if ((kFloatConst_0276 * 0.5f) < (f32)sSawBossCam.timer) {
                sSawBossCam.mode = 0;
            }
        } else {
            StageSawBoss_CopyHandlePtr(&secondary_fig, &gWorkMem_0460,
                                       sizeof(secondary_fig), sizeof(gWorkMem_0460));
            if (secondary_fig->pos.y < 712.0f) {
                sSawBossCam.timer = 1;
            }
        }
        return;
    }

    if (sSawBossCam.mode == 3) {
        Vec3f fall_cam_pos;

        StageSawBoss_CopyHandlePtr(&secondary_fig, &gWorkMem_0460,
                                   sizeof(secondary_fig), sizeof(gWorkMem_0460));

        fall_cam_pos.x = sSawBossCam.arena_center.x;
        fall_cam_pos.z = sSawBossCam.arena_center.z;
        fall_cam_pos.y = player_fig->pos.y;
        Archive_Leaf_0096(&fall_cam_pos, &fall_cam_pos, &player_fig->pos);
        Archive_Math_0094(&fall_cam_pos, &fall_cam_pos, 2.0f);
        Archive_Leaf_0095(&fall_cam_pos, &secondary_fig->pos, &fall_cam_pos);
        StageSawBoss_Leaf_0076(&fall_cam_pos, &force_unclamped);

        Archive_Leaf_0096(&eye_delta, &fall_cam_pos, &cam_state->eye_pos);
        Archive_Math_0094(&eye_delta, &eye_delta,
                          StageSawBoss_Leaf_0075(Archive_Math_0093(&eye_delta), 30.0f, 0.0f, 5.0f, force_unclamped));
        PlayerCore_Step_0095(cam_arg, &eye_delta);

        Archive_Leaf_0097(&look_pos, &secondary_fig->pos);
        Archive_Leaf_0096(&look_pos, &look_pos, &cam_state->look_pos);
        Archive_Math_0094(&look_pos, &look_pos,
                          StageSawBoss_Leaf_0075(Archive_Math_0093(&look_pos), 30.0f, 0.0f, 5.0f, 0));
        Archive_Leaf_0095(&look_pos, &look_pos, &cam_state->look_pos);
        PlayerCore_Step_0043(cam_arg, &look_pos);
        return;
    }

    if (boss_fig != NULL) {
        Vec3f *anchor_pos = &boss_fig->first_child->first_child->next_sibling->next_sibling->next_sibling->world_pos;
        f32 dist_to_center = Archive_Step_0092(&player_pos, &sSawBossCam.arena_center);
        void *raw_input = &gWorkMem_0110;
        const SawBossInputState *input = raw_input;
        Vec3f cam_vec;

        if ((input->active != 0U) && ((input->buttons & 0x10U) != 0U)) {
            f32 dist_to_anchor = Archive_Step_0092(&player_pos, anchor_pos);
            f32 max_dist = 60.0f;
            f32 clamped_dist = dist_to_anchor;

            Archive_Leaf_0096(&cam_vec, &player_pos, anchor_pos);
            if (dist_to_center > 140.0f) {
                max_dist = 80.0f;
            }
            if (clamped_dist < 20.0f) {
                clamped_dist = 20.0f;
            }
            if (max_dist < clamped_dist) {
                clamped_dist = max_dist;
            }
            Archive_Math_0094(&cam_vec, &cam_vec, clamped_dist);

            Archive_Leaf_0095(&eye_delta, &player_pos, &cam_vec);
            StageSawBoss_Leaf_0076(&eye_delta, &force_unclamped);
            Archive_Leaf_0096(&eye_delta, &eye_delta, &cam_state->eye_pos);
            GfxVfx_Math_0123(&eye_delta,
                             StageSawBoss_Leaf_0075(Archive_Math_0093(&eye_delta), 30.0f, 0.0f, 10.0f, force_unclamped));
            PlayerCore_Step_0095(cam_arg, &eye_delta);

            Archive_Leaf_0095(&cam_vec, &cam_state->eye_pos, &eye_delta);
            Archive_Leaf_0096(&sSawBossCam.offset, &cam_vec, &player_pos);
            Archive_Math_0094(&sSawBossCam.offset, &sSawBossCam.offset, 1.0f);

            Archive_Leaf_0097(&look_pos, anchor_pos);
            Archive_Leaf_0096(&look_pos, &look_pos, &cam_state->look_pos);
            GfxVfx_Math_0123(&look_pos,
                             StageSawBoss_Leaf_0075(Archive_Math_0093(&look_pos), 30.0f, 0.0f, 10.0f, 0));
            Archive_Leaf_0095(&look_pos, &look_pos, &cam_state->look_pos);
            StageSawBoss_AdjustLookAvoidEye(&look_pos, &cam_state->eye_pos);
            PlayerCore_Step_0043(cam_arg, &look_pos);
            return;
        }

        {
            f32 offset_scale = 60.0f;

            if (dist_to_center > 140.0f) {
                offset_scale = 90.0f;
            }
            if ((sSawBossCam.offset.y < 1.5f) || (sSawBossCam.offset.y > 2.5f)) {
                Archive_Math_0094(&sSawBossCam.offset, &sSawBossCam.offset, offset_scale);
                sSawBossCam.offset.y = 2.0f + ((sSawBossCam.offset.y - 2.0f) * sCamYDampFactor);
                force_unclamped = 1;
            }
            Archive_Math_0094(&sSawBossCam.offset, &sSawBossCam.offset, offset_scale);
            Archive_Leaf_0095(&cam_vec, &player_pos, &sSawBossCam.offset);
            StageSawBoss_Leaf_0076(&cam_vec, &force_unclamped);

            Archive_Leaf_0096(&eye_delta, &cam_vec, &cam_state->eye_pos);
            GfxVfx_Math_0123(&eye_delta,
                             StageSawBoss_Leaf_0075(Archive_Math_0093(&eye_delta), 30.0f, 0.0f, 10.0f, force_unclamped));
            PlayerCore_Step_0095(cam_arg, &eye_delta);

            Archive_Leaf_0101(&cam_vec, &sSawBossCam.offset);
            Archive_Leaf_0095(&cam_vec, &player_pos, &cam_vec);
            Archive_Leaf_0096(&look_pos, &cam_vec, &cam_state->look_pos);
            GfxVfx_Math_0123(&look_pos,
                             StageSawBoss_Leaf_0075(Archive_Math_0093(&look_pos), 30.0f, 0.0f, 10.0f, force_unclamped));
            Archive_Leaf_0095(&look_pos, &look_pos, &cam_state->look_pos);
            StageSawBoss_AdjustLookAvoidEye(&look_pos, &cam_state->eye_pos);
            PlayerCore_Step_0043(cam_arg, &look_pos);
        }
    }
}

f32 StageSawBoss_Leaf_0075(f32 dist, f32 max_dist, f32 min_dist, f32 max_step, s32 unclamped) {
    f32 ratio = dist / max_dist;
    f32 clamped = ratio;

    if (unclamped == 0) {
        if (ratio < (min_dist / max_dist)) {
            clamped = 0.0f;
        }
        if (clamped > 1.0f) {
            clamped = 1.0f;
        }
    }
    return clamped * max_step;
}

void StageSawBoss_Leaf_0076(void *pos_ptr, void *clamped_ptr) {
    Vec3f *pos = pos_ptr;
    s32 *clamped = clamped_ptr;
    Vec3f unused_offset = sSawBossCam.default_up_offset;

    (void)unused_offset;
    if (pos->y < sSawBossCam.min_cam_y) {
        f32 min_y = sSawBossCam.arena_center.y + 2.0f;

        if (pos->y < min_y) {
            pos->y = min_y;
            *clamped = 1;
            return;
        }
        if (pos->y < sSawBossCam.min_cam_y) {
            pos->y = sSawBossCam.min_cam_y;
            *clamped = 1;
        }
    }
}
