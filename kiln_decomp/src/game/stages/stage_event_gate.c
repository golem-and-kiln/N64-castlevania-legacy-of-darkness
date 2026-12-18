/* Stage event gate camera sequence and projection helpers. */

#include "game_api.h"
#include "stages/stage_event_gate.h"

#include <string.h>

static s32 sGatePresetIdx = 1;
static f32 sGateParamA = 25.0f;
static f32 sGateParamB = 61.0f;

static const f32 sGateParamTableA[4] = { 13.0f, 25.0f, 37.0f, 25.0f };
static const f32 sGateParamTableB[4] = { 34.0f, 61.0f, 85.0f, 61.0f };

static const f32 sOrbitOffsetX = 27.0f;
static const f32 sOrbitOffsetY = 9.0f;
static const f32 sOrbitOffsetZ = 33.0f;
static const f32 sOrbitTargetHeight = 18.0f;
static const s16 sOrbitAngle = 0x5700;

void StageEventGate_Step_0001(void) {
    StageEventGateCtrl *ctrl = NULL;
    s16 zero = 0;
    size_t ptr_size = sizeof(ctrl) < sizeof(gWorkMem_0490) ? sizeof(ctrl) : sizeof(gWorkMem_0490);

    memcpy(&ctrl, &gWorkMem_0490, ptr_size);
    if (ctrl->sub->mode != 0x1A) {
        memcpy(gWorkMem_0198, &zero, sizeof(zero));
        memcpy(&gWorkMem_0199, &zero, sizeof(zero));
        memcpy(&gWorkMem_0200, &zero, sizeof(zero));
        PlayerCore_Leaf_0109(ctrl);
        memcpy(&ctrl, &gWorkMem_0490, ptr_size);
        PlayerCore_Leaf_0088(ctrl, 0x1A);
    }
}

s32 StageEventGate_Step_0002(void) {
    void *ctrl = NULL;

    memcpy(&ctrl, &gWorkMem_0490, sizeof(ctrl) < sizeof(gWorkMem_0490) ? sizeof(ctrl) : sizeof(gWorkMem_0490));
    return PlayerCore_Step_0110(ctrl);
}

static void StageEventGate_ComputeMidEye(
    Vec3f *player_pos,
    f32 target_x,
    f32 target_z,
    Vec3f *target_pos,
    Vec3f *dir_vec,
    Vec3f *eye_pos
) {
    Vec3f mid_pos;

    mid_pos.x = target_x;
    mid_pos.y = 30.0f;
    mid_pos.z = target_z;
    CoreObj_Leaf_0011(&mid_pos, target_pos, sizeof(*target_pos));
    Archive_Leaf_0096(dir_vec, player_pos, target_pos);
    Archive_Math_0094(dir_vec, dir_vec, 30.0f);
    Archive_Leaf_0095(eye_pos, player_pos, dir_vec);
}

void StageEventGate_Math_0003(void *node) {
    StageEventGateCtrl *ctrl = node;
    StageEventGateCameraSub *sub = ctrl->sub;
    f32 interp_speed = 1000.0f;
    StageEventGateActor *actor;
    StageEventGateActorModel *model;
    StageEventGatePlayer *player = NULL;
    Vec3f actor_pos;
    Vec3f player_pos;
    Vec3f dir_vec;
    Vec3f eye_pos;
    Vec3f target_pos;
    s16 phase;

    if ((gGameState.state_field_2968 != 0) && (gGameState.state_field_2960 != NULL)) {
        actor = CoreObj_Step_0056(0x20DB);
        if ((actor != NULL) && (actor->model_info != NULL)) {
            sGateParamA = sGateParamTableA[sGatePresetIdx];
            sGateParamB = sGateParamTableB[sGatePresetIdx];
            (void)sGateParamA;
            (void)sGateParamB;

            model = actor->model_info;
            CoreObj_Leaf_0011(&model->pos, &actor_pos, sizeof(actor_pos));

            memcpy(&player, &gWorkMem_0460, sizeof(player) < sizeof(gWorkMem_0460) ? sizeof(player) : sizeof(gWorkMem_0460));
            CoreObj_Leaf_0011(&player->pos, &player_pos, sizeof(player_pos));

            memcpy(&phase, gWorkMem_0198, sizeof(phase));
            if ((phase == STAGE_EVENT_GATE_PHASE_0) && (actor->state_flag == 2) && (player->pos.y > 20.0f)) {
                phase = STAGE_EVENT_GATE_PHASE_1;
                memcpy(gWorkMem_0198, &phase, sizeof(phase));
            }

            switch (phase) {
            case STAGE_EVENT_GATE_PHASE_0:
                interp_speed = 8.0f;
                GfxVfx_Math_0131(&dir_vec, sOrbitAngle, 100.0f);
                target_pos.x = dir_vec.x + sOrbitOffsetX;
                eye_pos.x = sOrbitOffsetX;
                target_pos.z = dir_vec.z + sOrbitOffsetZ;
                eye_pos.y = sOrbitOffsetY;
                eye_pos.z = sOrbitOffsetZ;
                target_pos.y = sOrbitOffsetY + sOrbitTargetHeight;
                break;

            case STAGE_EVENT_GATE_PHASE_1:
                StageEventGate_ComputeMidEye(
                    &player_pos,
                    (player_pos.x + model->target_x) * 0.5f,
                    (player_pos.z + model->target_z) * 0.5f,
                    &target_pos,
                    &dir_vec,
                    &eye_pos
                );
                eye_pos.z -= 7.0f;
                eye_pos.x += 7.0f;
                if (player->pos.y < 20.0f) {
                    phase = STAGE_EVENT_GATE_PHASE_0;
                    memcpy(gWorkMem_0198, &phase, sizeof(phase));
                }
                break;

            case STAGE_EVENT_GATE_PHASE_2:
                interp_speed = 2.0f;
                StageEventGate_ComputeMidEye(
                    &player_pos,
                    model->target_x,
                    model->target_z,
                    &target_pos,
                    &dir_vec,
                    &eye_pos
                );
                eye_pos.x += 10.0f;
                eye_pos.y += 10.0f;
                eye_pos.z -= 20.0f;
                break;

            case STAGE_EVENT_GATE_PHASE_3:
                StageEventGate_ComputeMidEye(
                    &player_pos,
                    (player_pos.x + model->target_x) * 0.5f,
                    (player_pos.z + model->target_z) * 0.5f,
                    &target_pos,
                    &dir_vec,
                    &eye_pos
                );
                eye_pos.x = (eye_pos.x - 2.0f) + 7.0f;
                eye_pos.z -= 5.0f;
                if (player->pos.y < 20.0f) {
                    phase = STAGE_EVENT_GATE_PHASE_0;
                    memcpy(gWorkMem_0198, &phase, sizeof(phase));
                }
                break;
            }

            GfxVfx_Leaf_0136(&eye_pos, &eye_pos, &sub->eye_offset);
            Archive_Step_0107(&eye_pos);
            PlayerCore_Step_0095(node, &eye_pos);

            GfxVfx_Leaf_0136(&dir_vec, &target_pos, &sub->target_offset);
            GfxVfx_Math_0123(&dir_vec, interp_speed);
            Archive_Step_0107(&dir_vec);
            GfxVfx_Leaf_0135(&target_pos, &dir_vec, &sub->target_offset);
            PlayerCore_Step_0043(node, &target_pos);
        }
    }
}

s32 StageEventGate_Step_0004(void *world_pos, void *proj_out, void *clip_out, void *screen_out) {
    f32 view_mtx[4][4];
    f32 scale_x;
    f32 scale_y;

    StageEventGate_Leaf_0005(view_mtx);
    StageEventGate_Leaf_0006(&scale_x, &scale_y);
    return StageEventGate_Leaf_0007(view_mtx, scale_x, scale_y, world_pos, proj_out, clip_out, screen_out);
}

void StageEventGate_Leaf_0005(void *mtx) {
    StageEventGateViewState *view = NULL;

    memcpy(&view, gStaticData_1622, sizeof(view));
    __osSdkHelper_139(
        mtx,
        view->eye.x, view->eye.y, view->eye.z,
        view->at.x, view->at.y, view->at.z,
        0.0f, 1.0f, 0.0f
    );
}

void StageEventGate_Leaf_0006(void *out_scale_x, void *out_scale_y) {
    StageEventGateViewState *view = NULL;
    StageEventGateFovInfo *fov_info;
    f32 *scale_x = out_scale_x;
    f32 *scale_y = out_scale_y;
    u16 angle_x;
    u16 angle_y;
    s16 sin_val;
    s16 cos_val;
    f32 tan_x;
    f32 tan_y;

    memcpy(&view, gStaticData_1622, sizeof(view));
    fov_info = view->fov_info;

    angle_x = (u16)(s32)(((fov_info->fov_deg * 32768.0f) / 360.0f) *
                         (1.0f + ((fov_info->aspect - 1.0f) / 2.0f)));
    sin_val = sins(angle_x);
    cos_val = coss(angle_x);
    tan_x = ((f32)sin_val / 32768.0f) / ((f32)cos_val / 32768.0f);

    angle_y = (u16)(s32)((fov_info->fov_deg * 32768.0f) / 360.0f);
    sin_val = sins(angle_y);
    cos_val = coss(angle_y);
    tan_y = ((f32)sin_val / 32768.0f) / ((f32)cos_val / 32768.0f);

    *scale_x = 160.0f / tan_x;
    *scale_y = 120.0f / tan_y;
}

s32 StageEventGate_Leaf_0007(void *mtx, f32 scale_x, f32 scale_y, void *world_pos, void *proj_out, void *clip_out, void *screen_out) {
    Vec3f *proj = proj_out;
    Vec3f *clip = clip_out;
    Vec3f *screen = screen_out;
    f32 x;
    f32 y;
    f32 z;

    Archive_Leaf_0110(proj_out, world_pos, mtx);

    x = (scale_x * proj->x) / proj->z;
    clip->x = x;
    screen->x = 160.0f - x;

    y = (scale_y * proj->y) / proj->z;
    clip->y = y;
    screen->y = y + 120.0f;

    z = proj->z;
    clip->z = z;
    screen->z = z;

    return 1;
}
