/*
 * Boss camera tracking and framing logic for boss encounter arenas.
 */

#include <string.h>

#include "game_api.h"
#include "stages/stage_boss_camera.h"

static StageBossCameraState sBossCameraState;
static s32 sBossCameraFallbackReady;
static Vec3f sBossCameraFallbackPos;
static const f32 sBossCameraMinSeparation = 0.2f;

void StageBossCamera_Leaf_0001(s32 mode) {
    (void)mode;
}

s32 StageBossCamera_Math_0002(void) {
    void *player_target = NULL;

    sBossCameraState.pitch_angle = 0x300;
    sBossCameraState.yaw_offset = 0;
    sBossCameraState.prev_angle = 0;
    sBossCameraState.initialized = 0;
    sBossCameraState.dist_scale = 15.0f;
    sBossCameraState.yaw_speed = 112.0f;

    memcpy(&player_target, &gWorkMem_0490,
           sizeof(gWorkMem_0490) < sizeof(player_target) ? sizeof(gWorkMem_0490) : sizeof(player_target));
    return PlayerCore_Leaf_0088(player_target, 0xD);
}

void StageBossCamera_Math_0003(void *camera) {
    StageBossCameraObj *cam_obj = camera;
    StageBossCameraRig *rig = cam_obj->rig;
    CvlObjectNode *boss_node;
    Vec3f *player_pos = NULL;
    Vec3f boss_pos = { 0.0f, 0.0f, 0.0f };
    Vec3f cam_offset;
    Vec3f target_pos;
    Vec3f target_delta;
    Vec3f separation;
    Vec3f dir_to_sub;
    Vec3f cam_forward;

    boss_node = CoreObj_Step_0056(0x20C6);
    if (boss_node == NULL || gGameState.state_field_2968 == 0 || boss_node->state_stack[1] < 2) {
        return;
    }

    if (boss_node->work_param != 0) {
        void *boss_raw = NULL;
        void *player_raw = gGameState.state_field_2960;
        StageBossActor *boss_actor;
        StageBossActor *player_actor;

        memcpy(&boss_raw, &boss_node->work_param,
               sizeof(boss_node->work_param) < sizeof(boss_raw) ? sizeof(boss_node->work_param) : sizeof(boss_raw));
        boss_actor = boss_raw;
        player_actor = player_raw;
        player_pos = &player_actor->pos;

        GfxVfx_Leaf_0137(&boss_pos, &boss_actor->pos);
        if (player_pos->y >= 40.0f) {
            void *sub_raw = NULL;

            memcpy(&sub_raw, &gWorkMem_0460,
                   sizeof(gWorkMem_0460) < sizeof(sub_raw) ? sizeof(gWorkMem_0460) : sizeof(sub_raw));
            if (sub_raw != NULL) {
                StageBossActor *sub_actor = sub_raw;
                Vec3f *sub_pos = &sub_actor->pos;
                f32 dist;
                f32 height_off;
                f32 height_div;
                f32 min_dist;
                s16 yaw_to_boss;
                s16 smoothed_yaw;
                s16 sin_tilt;
                s16 sin_pitch;
                s16 cos_pitch;

                boss_pos.y += 12.0;
                GfxVfx_Leaf_0137(&target_pos, &boss_pos);
                dist = GfxVfx_Math_0133(player_pos, &boss_pos);
                yaw_to_boss = GfxVfx_Math_0128(player_pos, &boss_pos);

                if (sBossCameraState.initialized == 0) {
                    sBossCameraState.prev_angle = yaw_to_boss;
                    sBossCameraState.initialized = 1;
                }

                smoothed_yaw = GfxVfx_Leaf_0125(yaw_to_boss, sBossCameraState.prev_angle, 0x300);
                sBossCameraState.prev_angle = smoothed_yaw;

                separation.x = sub_pos->x - player_pos->x;
                separation.y = 0.0f;
                separation.z = sub_pos->z - player_pos->z;

                boss_pos.y += 20.0f;
                dist += ((dist / sBossCameraState.dist_scale) + 1.0f) * 10.0f;

                sin_tilt = sins(0x1A00);
                height_off = boss_pos.y - 50.0f;
                height_div = height_off / 15.0f;
                min_dist = (height_div * height_div) +
                           (((height_off * ((f32)coss(0x1A00) / 32768.0f)) / ((f32)sin_tilt / 32768.0f)) + 5.0f);
                if (dist < min_dist) {
                    dist = min_dist;
                }

                if (sBossCameraMinSeparation <= GfxVfx_Math_0134(&separation)) {
                    s16 rel_angle;
                    s16 masked_angle;
                    s16 clamped_angle;
                    f32 norm_angle;
                    s16 abs_yaw;

                    GfxVfx_Math_0139(&dir_to_sub, &separation, smoothed_yaw);
                    GfxVfx_Leaf_0138(&cam_forward);
                    rel_angle = GfxVfx_Math_0128(&dir_to_sub, &cam_forward);

                    masked_angle = rel_angle & 0x7FFF;
                    clamped_angle = masked_angle;
                    if (masked_angle >= 0x4001) {
                        clamped_angle = 0x8000 - masked_angle;
                    }

                    norm_angle = (f32)clamped_angle / 16384.0f;
                    if (!(rel_angle & 0x8000)) {
                        norm_angle = -norm_angle;
                    }

                    sBossCameraState.yaw_offset =
                        (s16)(sBossCameraState.yaw_offset + (s16)(norm_angle * sBossCameraState.yaw_speed));
                    abs_yaw = sBossCameraState.yaw_offset;
                    if (abs_yaw < 0) {
                        abs_yaw = -abs_yaw;
                    }
                    if (abs_yaw >= 0x801) {
                        if (sBossCameraState.yaw_offset >= 0) {
                            sBossCameraState.yaw_offset = 0x800;
                        } else {
                            sBossCameraState.yaw_offset = -0x800;
                        }
                    }
                }

                GfxVfx_Math_0131(&cam_offset, (s16)(smoothed_yaw + sBossCameraState.yaw_offset), dist);
                GfxVfx_Leaf_0137(&boss_pos, &boss_actor->pos);

                boss_pos.y += 12.0f;
                boss_pos.x = (((player_pos->x + boss_pos.x) / 2.0f) + boss_pos.x) / 2.0f;
                boss_pos.y = (((player_pos->y + boss_pos.y) / 2.0f) + boss_pos.y) / 2.0f;
                boss_pos.z = (((player_pos->z + boss_pos.z) / 2.0f) + boss_pos.z) / 2.0f;

                cam_offset.x += boss_pos.x;
                cam_offset.z += boss_pos.z;

                sin_pitch = sins(sBossCameraState.pitch_angle);
                cos_pitch = coss(sBossCameraState.pitch_angle);
                cam_offset.y =
                    ((((f32)sin_pitch / 32768.0f) * (dist * (dist / 200.0f))) / ((f32)cos_pitch / 32768.0f)) + 57.0f;

                GfxVfx_Leaf_0136(&cam_offset, &cam_offset, &rig->eye_pos);
                GfxVfx_Math_0123(&cam_offset, 8.0f);
                Archive_Step_0107(&cam_offset);
                PlayerCore_Step_0095(camera, &cam_offset);

                GfxVfx_Leaf_0136(&target_delta, &target_pos, &rig->look_pos);
                GfxVfx_Math_0123(&target_delta, 8.0f);
                Archive_Step_0107(&target_delta);
                target_delta.x += rig->look_pos.x;
                target_delta.y += rig->look_pos.y;
                target_delta.z += rig->look_pos.z;
                PlayerCore_Step_0043(camera, &target_pos);
            }
        }
    } else {
        if (sBossCameraFallbackReady != 2) {
            s16 fallback_angle = GfxVfx_Math_0128(player_pos, &boss_pos);

            GfxVfx_Math_0131(&sBossCameraFallbackPos, (s16)(fallback_angle + 0x1000), 280.0f);
            sBossCameraFallbackPos.x += boss_pos.x;
            sBossCameraFallbackPos.z += boss_pos.z;
            sBossCameraFallbackPos.y = 110.0f;
            sBossCameraFallbackReady = 2;
        }

        GfxVfx_Leaf_0136(&cam_offset, &sBossCameraFallbackPos, &rig->eye_pos);
        GfxVfx_Math_0123(&cam_offset, 8.0f);
        Archive_Step_0107(&cam_offset);
        PlayerCore_Step_0095(camera, &cam_offset);
    }
}
