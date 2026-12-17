/* Crystal Cavern Alpha camera tracking and boss-player framing logic. */

#include "game_api.h"
#include "stages/stage_crystal_cavern_alpha.h"

static CrystalCavernCamState sCamState = { 0 };
static const Vec3f sCrystalCavernAnchor = { -845.0f, -6.0f, -285.0f };

void StageCrystalCavern_Math_0026(void *ctx) {
    CrystalCavernController *ctrl = ctx;
    CrystalCavernSubData *sub_data = ctrl->sub_data;
    CvlObjectNode *boss_obj = CoreObj_Step_0056(0x20C9);
    Vec3f anchor_pos;
    void *boss_raw = NULL;
    void *player_raw = NULL;
    void *work_raw = NULL;
    CrystalCavernActor *boss_actor;
    CrystalCavernActor *player_actor;
    CrystalCavernActor *work_actor;
    Vec3f *player_pos;
    Vec3f *work_pos;
    Vec3f boss_pos;
    Vec3f boss_pos_copy;
    Vec3f mid_pos;
    Vec3f target_pos;
    Vec3f probe_pos;
    Vec3f dir_work_to_player;
    Vec3f rot_vec_a;
    Vec3f rot_vec_b;
    Vec3f look_offset;
    Vec3f focus_offset;
    f32 dist_player_boss;
    s16 angle_player_boss;
    s16 smoothed_yaw;
    f32 dist_pb;
    s32 angle_pb;
    s32 dist_player_cam;
    s32 dist_boss_cam;
    s32 cam_angle;
    f32 cam_dist;
    s32 step_angle;
    s32 step_dist;
    s16 cos_pitch;
    s16 sin_pitch;
    f32 min_dist;
    s16 diff_angle;
    s16 signed_half;
    s16 folded;
    f32 turn_norm;
    s16 abs_yaw;
    s16 combined_yaw;

    if (boss_obj == NULL || gGameState.state_field_2968 == 0) {
        return;
    }

    anchor_pos = sCrystalCavernAnchor;

    if (boss_obj->state_stack[1] < 2) {
        return;
    }
    if (boss_obj->work_param == 0) {
        return;
    }

    memcpy(&boss_raw, &boss_obj->work_param,
           sizeof(boss_raw) < sizeof(boss_obj->work_param) ? sizeof(boss_raw) : sizeof(boss_obj->work_param));
    boss_actor = boss_raw;

    player_raw = gGameState.state_field_2960;
    player_actor = player_raw;
    player_pos = &player_actor->pos;

    GfxVfx_Leaf_0137(&boss_pos, &boss_actor->pos);

    memcpy(&work_raw, &gWorkMem_0460,
           sizeof(work_raw) < sizeof(gWorkMem_0460) ? sizeof(work_raw) : sizeof(gWorkMem_0460));
    work_actor = work_raw;
    work_pos = &work_actor->pos;

    GfxVfx_Leaf_0137(&boss_pos_copy, &boss_pos);
    dist_player_boss = GfxVfx_Math_0133(player_pos, &boss_pos);
    angle_player_boss = GfxVfx_Math_0128(player_pos, &boss_pos);

    if (sCamState.initialized == 0) {
        sCamState.smoothed_yaw = angle_player_boss;
        sCamState.cam_pos.z = -285.0f;
        sCamState.cam_pos.x = -695.0f;
        sCamState.cam_pos.y = 0.0f;
        sCamState.initialized = 1;
        sCamState.alt_pos.z = -285.0f;
        sCamState.alt_pos.x = -845.0f;
        sCamState.alt_pos.y = 0.0f;
    }

    Archive_Step_0092(player_pos, &anchor_pos);
    Archive_Step_0092(&boss_pos, &anchor_pos);
    dist_pb = Archive_Step_0092(player_pos, &boss_pos);

    CoreObj_Leaf_0110((s32)(player_pos->z - anchor_pos.z), (s32)(player_pos->x - anchor_pos.x));
    CoreObj_Leaf_0110((s32)(boss_pos.z - anchor_pos.z), (s32)(boss_pos.x - anchor_pos.x));
    angle_pb = CoreObj_Leaf_0110((s32)(player_pos->z - boss_pos.z), (s32)(player_pos->x - boss_pos.x));

    dist_player_cam = (s32)Archive_Step_0092(player_pos, &sCamState.cam_pos);
    dist_boss_cam = (s32)Archive_Step_0092(&boss_pos, &sCamState.cam_pos);

    mid_pos.x = (boss_pos.x + player_pos->x) / 2.0f;
    mid_pos.y = ((boss_pos.y + player_pos->y) / 2.0f) + 10.0f;
    mid_pos.z = (boss_pos.z + player_pos->z) / 2.0f;

    if (dist_player_cam >= dist_boss_cam) {
        cam_angle = (angle_pb + 0x8000) & 0xFFFF;
    } else {
        cam_angle = angle_pb & 0xFFFF;
    }

    cam_dist = dist_pb + 120.0f;
    target_pos.x = (((f32)coss((u16)cam_angle) / 65536.0f) * cam_dist) + mid_pos.x;
    target_pos.y = mid_pos.y + 25.0f;
    target_pos.z = (((f32)sins((u16)cam_angle) / 65536.0f) * cam_dist) + mid_pos.z;

    step_angle = CoreObj_Leaf_0110((s32)(target_pos.z - sCamState.cam_pos.z),
                                   (s32)(target_pos.x - sCamState.cam_pos.x));
    GfxVfx_Leaf_0137(&probe_pos, &target_pos);
    probe_pos.y = sCamState.cam_pos.y;

    step_dist = (s32)Archive_Step_0092(&probe_pos, &sCamState.cam_pos);
    if ((f64)step_dist < 0.24) {
        step_dist = 0;
    } else if (9.6 < (f64)step_dist) {
        step_dist = 9;
    }

    target_pos.x = (((f32)coss((u16)step_angle) / 65536.0f) * (f32)step_dist) + sCamState.cam_pos.x;
    sCamState.cam_pos.x = target_pos.x;
    sCamState.cam_pos.y = target_pos.y;
    target_pos.z = (((f32)sins((u16)step_angle) / 65536.0f) * (f32)step_dist) + sCamState.cam_pos.z;
    sCamState.cam_pos.z = target_pos.z;

    angle_player_boss = GfxVfx_Leaf_0125(angle_player_boss, sCamState.smoothed_yaw, 0x300);
    sCamState.smoothed_yaw = angle_player_boss;
    smoothed_yaw = angle_player_boss;

    dir_work_to_player.x = work_pos->x - player_pos->x;
    dir_work_to_player.y = 0.0f;
    dir_work_to_player.z = work_pos->z - player_pos->z;

    boss_pos.y += 20.0f;
    dist_player_boss += ((dist_player_boss / sCamState.dist_divisor) + 3.0f) * 10.0f;

    cos_pitch = coss(0x1A00);
    sin_pitch = sins(0x1A00);
    min_dist = ((boss_pos.y * ((f32)cos_pitch / 32768.0f)) / ((f32)sin_pitch / 32768.0f)) + 30.0f;
    if (dist_player_boss < min_dist) {
        dist_player_boss = min_dist;
    }

    if (0.240000003576 <= (f64)GfxVfx_Math_0134(&dir_work_to_player)) {
        GfxVfx_Math_0139(&rot_vec_a, &dir_work_to_player, angle_player_boss);
        GfxVfx_Leaf_0138(&rot_vec_b);
        diff_angle = GfxVfx_Math_0128(&rot_vec_a, &rot_vec_b);
        signed_half = (s16)(diff_angle & 0x7FFF);
        folded = signed_half;
        if (signed_half >= 0x4001) {
            folded = (s16)(0x8000 - signed_half);
        }
        turn_norm = (f32)folded / 16384.0f;
        if ((diff_angle & 0x8000) == 0) {
            turn_norm = -turn_norm;
        }
        sCamState.yaw_offset = (s16)(sCamState.yaw_offset + (s32)(turn_norm * sCamState.yaw_scale));
        abs_yaw = sCamState.yaw_offset;
        if (abs_yaw < 0) {
            abs_yaw = -abs_yaw;
        }
        if (abs_yaw >= 0x801) {
            if (sCamState.yaw_offset >= 0) {
                sCamState.yaw_offset = 0x800;
            } else {
                sCamState.yaw_offset = -0x800;
            }
        }
    }

    combined_yaw = (s16)(smoothed_yaw + sCamState.yaw_offset);
    GfxVfx_Math_0131(&look_offset, combined_yaw, dist_player_boss);

    look_offset.x += boss_pos.x;
    look_offset.z += boss_pos.z;
    sin_pitch = sins(sCamState.pitch_angle);
    cos_pitch = coss(sCamState.pitch_angle);
    look_offset.y = ((((f32)sin_pitch / 32768.0f) * dist_player_boss) / ((f32)cos_pitch / 32768.0f)) + 10.0f;
    look_offset.y += player_pos->y;

    GfxVfx_Leaf_0136(&look_offset, &look_offset, &sub_data->primary_offset);
    GfxVfx_Math_0123(&look_offset, 8.0f);
    PlayerCore_Step_0094(ctx, &target_pos);

    GfxVfx_Leaf_0136(&focus_offset, &boss_pos_copy, &sub_data->secondary_offset);
    GfxVfx_Math_0123(&focus_offset, 8.0f);
    PlayerCore_Step_0043(ctx, &mid_pos);
}
