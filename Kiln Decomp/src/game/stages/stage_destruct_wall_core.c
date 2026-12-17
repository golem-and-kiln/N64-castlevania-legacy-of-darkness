/* Destructible wall stage object lifecycle, collision tracking, and boss camera controllers. */

#include "game_api.h"
#include "stages/stage_destruct_wall_core.h"

static WallActorNode *sActiveWallObj = NULL;

static const WallNodeCallback sWallStateSteps[2] = {
    StageDestructWall_Step_0002,
    StageDestructWall_Step_0003,
};

static s16 sWallCamYaw = -0x8000;
static s16 sWallCamPitch = 0;
static u32 sWallCutsceneFrame = 0;

static void *sCutsceneCamObj = NULL;
static s32 sCutsceneCamPhase = 0;
static Vec3f sCamEyeBase;
static Vec3f sCamLookBase;
static Vec3f sBossPosCache;
static Vec3f sPlayerPosCache;

static s16 StageDestructWall_StepAngle(s16 target, s16 current) {
    s16 diff = (s16)(target - current);

    if (diff == -0x8000) {
        diff = 0;
    } else if (diff > 0x800) {
        diff = 0x800;
    } else if (diff < -0x800) {
        diff = -0x800;
    }

    return (s16)(current + (diff / 5));
}

static void StageDestructWall_ClampCamEye(Vec3f *cam_eye, Vec3f *cam_target, const Vec3f *player_pos) {
    f32 dx;
    f32 dz;

    GfxVfx_Leaf_0137(cam_eye, cam_target);
    cam_eye->y = 100.0f;
    dz = player_pos->z - cam_eye->z;
    dx = player_pos->x - cam_eye->x;
    if (__osSdkHelper_118((dz * dz) + (dx * dx)) > 70.0f) {
        cam_eye->x = 0.0f;
        cam_eye->y = 50.0f;
        cam_eye->z = 0.0f;
    }
}

void * StageDestructWall_Leaf_0001(void *node) {
    WallActorNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    s32 slot = depth * 2;
    u8 step_index;

    obj->state_depth = depth;
    obj->state_stack[slot] += 1;
    step_index = obj->state_stack[slot + 1];
    sWallStateSteps[step_index](obj);
    obj->state_depth = (s16)(obj->state_depth - 1);

    return NULL;
}

void StageDestructWall_Step_0002(void *node) {
    WallActorNode *obj = node;
    void *work_raw;
    WallModelWork *work;
    u32 packed_u32 = 0;
    WallNodeS32Callback cleanup_cb;

    work_raw = CoreObj_Math_0131(0x2001, gWorkMem_0319[0]);
    obj->child_work = work_raw;
    if (work_raw == NULL) {
        obj->callback(obj);
        return;
    }

    work = work_raw;
    work->flags |= 0x800U;
    work->display_flags = 0;
    work->flags |= 0x100U;
    memcpy(&work->asset_param, &gWorkMem_0473, sizeof(work->asset_param));
    work->dlist_handle = WorldGen_Step_0104(NULL, work->asset_param, 8);

    memcpy(&packed_u32, &gGameState.state_field_2B0C, sizeof(u32));
    work->state_color = packed_u32;
    memcpy(&packed_u32, &gGameState.state_field_007C, sizeof(u32));
    work->render_attr = packed_u32;

    WorldGen_Leaf_0036(obj, work);
    sActiveWallObj = obj;
    WorldGen_Step_0123(obj);

    obj->saved_callback = obj->callback;
    cleanup_cb = StageDestructWall_Step_0004;
    memcpy(&obj->callback, &cleanup_cb, sizeof(obj->callback));

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageDestructWall_Step_0003(void *node) {
    WallActorNode *obj = node;

    if (WorldGen_Step_0034(obj, obj->stage_data + 4) != 0) {
        obj->callback(obj);
    }
}

s32 StageDestructWall_Step_0004(void *node) {
    WallActorNode *obj = node;

    sActiveWallObj = NULL;
    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);

    return 0;
}

void StageDestructWall_Step_0005(void) {
    if (sActiveWallObj != NULL) {
        WallModelWork *work = sActiveWallObj->child_work;
        void *seg_ptr = NULL;
        u32 seg_addr = CVL_SEG06_OFF_005348;

        memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr) < sizeof(seg_ptr) ? sizeof(seg_addr) : sizeof(seg_ptr));
        work->dlist_handle = WorldGen_Step_0104(seg_ptr, work->asset_param, 1);
    }
}

void StageDestructWall_Step_0006(void) {
    if (sActiveWallObj != NULL) {
        WallModelWork *work = sActiveWallObj->child_work;
        void *seg_ptr = NULL;
        u32 seg_addr = CVL_SEG06_OFF_005348;

        memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr) < sizeof(seg_ptr) ? sizeof(seg_addr) : sizeof(seg_ptr));
        work->dlist_handle = WorldGen_Step_0104(seg_ptr, work->asset_param, 8);
    }
}

s32 StageDestructWall_Leaf_0007(s32 unused_param) {
    (void)unused_param;
    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x2A1) != 0) {
        return 1;
    }
    return 0;
}

s32 StageDestructWall_Leaf_0008(s32 unused_param) {
    (void)unused_param;
    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x2A2) != 0) {
        return 1;
    }
    return 0;
}

s32 StageDestructWall_Step_0009(void) {
    void *player_ctrl = NULL;

    sWallCamYaw = -0x8000;
    sWallCamPitch = 0;
    sWallCutsceneFrame = 0;
    memcpy(&player_ctrl, &gWorkMem_0490, sizeof(gWorkMem_0490) < sizeof(player_ctrl) ? sizeof(gWorkMem_0490) : sizeof(player_ctrl));
    return PlayerCore_Leaf_0088(player_ctrl, 0x14);
}

void StageDestructWall_Step_0010(void *node) {
    WallActorNode *wall_obj;
    WallActorNode *target_obj;
    s32 status_handle;
    WallStatusRecord *status = NULL;
    void *target_work;
    u16 input_flags = 0;

    wall_obj = CoreObj_Step_0056(0x20D9);
    if (wall_obj == NULL) {
        return;
    }
    target_obj = CoreObj_Step_0056(0x20DA);
    if ((target_obj == NULL) || (gWorkMem_0462 == 0)) {
        return;
    }

    status_handle = GfxVfx_Leaf_0153(target_obj);
    memcpy(&status, &status_handle, sizeof(status_handle) < sizeof(status) ? sizeof(status_handle) : sizeof(status));
    target_work = target_obj->child_work;
    if (target_work == NULL) {
        return;
    }

    if (!(status->flags & 0x20000000U)) {
        memcpy(&input_flags, gWorkMem_0424, sizeof(input_flags));
        if (input_flags & 0x1080U) {
            status->flags |= 0x40000000U;
            Archive_Step_0184(0x81AA);
            return;
        }
        if (!(status->flags & 0x40000000U)) {
            StageDestructWall_Math_0011(node, target_work);
        }
    } else {
        StageDestructWall_Math_0013(node, target_obj, target_work);
    }
}

void StageDestructWall_Math_0011(void *node, void *target) {
    WallCamNode *cam = node;
    WallCamData *cam_data = cam->cam_data;
    WallTargetFigure *target_fig = target;
    void *player_raw = gGameState.state_field_2960;
    WallTargetFigure *player_fig = player_raw;
    Vec3f target_pos;
    Vec3f player_pos;
    Vec3f look_vec;
    Vec3f eye_vec;
    u32 frame;
    s32 i;
    f32 look_arr[3];
    f32 eye_arr[3];
    f32 cam_look_arr[3];

    frame = sWallCutsceneFrame + 1;
    sWallCutsceneFrame = frame;
    if (frame >= 0x1771U) {
        sWallCutsceneFrame = 0;
        frame = 0;
    }

    if (frame < 3U) {
        look_vec.x = -4.5698781f;
        look_vec.y = 16.4413109f;
        look_vec.z = -148.62178f;

        eye_vec.x = -5.0f;
        eye_vec.y = 18.4413109f;
        eye_vec.z = -168.596725f;

        GfxVfx_Leaf_0136(&look_vec, &look_vec, &cam_data->look_pos);
        GfxVfx_Math_0123(&look_vec, 10.0f);
        Archive_Step_0107(&look_vec);
        PlayerCore_Step_0095(node, &look_vec);

        GfxVfx_Leaf_0136(&eye_vec, &eye_vec, &cam_data->eye_pos);
        GfxVfx_Math_0123(&eye_vec, 10.0f);
        Archive_Step_0107(&eye_vec);
        eye_vec.x += cam_data->eye_pos.x;
        eye_vec.y += cam_data->eye_pos.y;
        eye_vec.z += cam_data->eye_pos.z;
        PlayerCore_Step_0043(node, &eye_vec);
        return;
    }

    if (frame == ((u32)(50.0f * gGameState.state_field_000C) & 0xFFFFU)) {
        Archive_Step_0184(0x1AA);
    }

    GfxVfx_Leaf_0137(&target_pos, &target_fig->world_pos);
    GfxVfx_Leaf_0137(&player_pos, &player_fig->world_pos);
    GfxVfx_Leaf_0137(&look_vec, &target_pos);
    GfxVfx_Leaf_0137(&eye_vec, &target_pos);

    look_vec.x += 15.0f;
    look_vec.y += 22.0f;
    look_vec.z -= 30.0f;

    if (sWallCutsceneFrame < 0x14AU) {
        look_vec.x -= (f32)sWallCutsceneFrame * 0.200000003f;
    } else {
        GfxVfx_Leaf_0137(&eye_vec, &player_fig->world_pos);
        look_vec.x -= 60.0f;
        look_vec.z -= (f32)(sWallCutsceneFrame - 0x12CU) * 3.0f;
    }

    eye_vec.y += 35.0f;

    GfxVfx_Leaf_0136(&look_vec, &look_vec, &cam_data->look_pos);
    GfxVfx_Math_0123(&look_vec, 8.0f);
    Archive_Step_0107(&look_vec);
    PlayerCore_Step_0095(node, &look_vec);

    GfxVfx_Leaf_0136(&eye_vec, &eye_vec, &cam_data->eye_pos);
    GfxVfx_Math_0123(&eye_vec, 16.0f);
    Archive_Step_0107(&eye_vec);

    eye_arr[0] = eye_vec.x;
    eye_arr[1] = eye_vec.y;
    eye_arr[2] = eye_vec.z;
    cam_look_arr[0] = cam_data->eye_pos.x;
    cam_look_arr[1] = cam_data->eye_pos.y;
    cam_look_arr[2] = cam_data->eye_pos.z;
    for (i = 0; i < 3; i++) {
        look_arr[i] = eye_arr[i] + cam_look_arr[i];
    }
    eye_vec.x = look_arr[0];
    eye_vec.y = look_arr[1];
    eye_vec.z = look_arr[2];
    PlayerCore_Step_0043(node, &eye_vec);
}

void StageDestructWall_Leaf_0012(void) {
}

void StageDestructWall_Math_0013(void *node, void *target_obj, void *target) {
    WallCamNode *cam = node;
    WallCamData *cam_data = cam->cam_data;
    WallTargetFigure *target_fig = target;
    s32 status_handle = GfxVfx_Leaf_0153(target_obj);
    WallStatusRecord *status = NULL;
    void *player_raw = NULL;
    WallTargetFigure *player_fig;
    Vec3f target_pos;
    Vec3f player_pos;
    Vec3f cam_eye;
    Vec3f cam_look;
    Vec3f delta_vec;
    WallCamRayResult ray_hit;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_xz;
    f32 dist_3d;
    s16 yaw = 0;
    s16 pitch = 0;
    s16 next_yaw;
    s16 next_pitch;

    memcpy(&status, &status_handle, sizeof(status_handle) < sizeof(status) ? sizeof(status_handle) : sizeof(status));
    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_raw) ? sizeof(gWorkMem_0460) : sizeof(player_raw));
    player_fig = player_raw;

    GfxVfx_Leaf_0137(&target_pos, &target_fig->world_pos);
    GfxVfx_Leaf_0137(&player_pos, &player_fig->world_pos);
    player_pos.y += 12.0f;
    target_pos.y += 25.0f;
    GfxVfx_Leaf_0137(&cam_eye, &player_pos);
    GfxVfx_Leaf_0137(&cam_look, &player_pos);

    if ((target_pos.x != player_pos.x) || (target_pos.z != player_pos.z)) {
        yaw = CoreObj_Math_0112(player_pos.x - target_pos.x, player_pos.z - target_pos.z);
    }

    dx = player_pos.x - target_pos.x;
    dz = player_pos.z - target_pos.z;
    dist_xz = __osSdkHelper_118((dx * dx) + (dz * dz));

    if ((target_pos.y != player_pos.y) || (dist_xz != 0.0f)) {
        pitch = CoreObj_Math_0112(player_pos.y - target_pos.y, dist_xz);
    }

    next_yaw = StageDestructWall_StepAngle(yaw, sWallCamYaw);
    sWallCamYaw = next_yaw;
    next_pitch = StageDestructWall_StepAngle(pitch, sWallCamPitch);
    sWallCamPitch = next_pitch;

    dy = player_pos.y - target_pos.y;
    dist_3d = __osSdkHelper_118((dist_xz * dist_xz) + (dy * dy));
    if (dist_3d <= 50.0f) {
        dist_3d = 50.0f;
    }
    if (dist_3d >= 70.0f) {
        dist_3d = 70.0f;
    }

    cam_eye.x += ((f32)sins((u16)next_yaw) / 32768.0f) * dist_3d;
    cam_eye.z += ((f32)coss((u16)next_yaw) / 32768.0f) * dist_3d;

    if (!(status->flags & 0x80000U)) {
        f32 cos_pitch = (f32)coss((u16)next_pitch) / 32768.0f;
        f32 sin_yaw = (f32)sins((u16)next_yaw) / 32768.0f;
        f32 half_neg_dist = -(dist_3d / 2.0f);
        f32 sin_pitch = (f32)sins((u16)next_pitch) / 32768.0f;
        f32 cos_yaw = (f32)coss((u16)next_yaw) / 32768.0f;

        cam_look.x += sin_yaw * cos_pitch * half_neg_dist;
        cam_look.y += sin_pitch * half_neg_dist;
        cam_look.z += cos_yaw * cos_pitch * half_neg_dist;
    }

    GfxRender_Math_0090(&cam_eye, &ray_hit);
    if (ray_hit.flags & 0x20000000U) {
        if (ray_hit.flags & 0x800U) {
            cam_eye.y += ray_hit.floor_height_lo + 17.0f;
            if (status->mode == 4) {
                cam_eye.y += 10.0f;
            }
        }
        if (ray_hit.flags & 0x8000U) {
            cam_eye.y += ray_hit.floor_height_hi + 17.0f;
            if (status->mode == 4) {
                cam_eye.y += 10.0f;
            }
        }
    }

    GfxVfx_Leaf_0136(&delta_vec, &cam_eye, &cam_data->look_pos);
    GfxRender_Math_0093(&cam_data->look_pos, &delta_vec, &ray_hit);
    if ((ray_hit.flags & 0x10000000U) || (ray_hit.flags & 0x20000000U)) {
        GfxVfx_Leaf_0137(&cam_eye, &cam_data->look_pos);
    }

    GfxVfx_Leaf_0136(&delta_vec, &cam_eye, &cam_data->look_pos);
    GfxRender_Math_0095(&cam_data->look_pos, &delta_vec, 0, 0, &ray_hit);
    if ((ray_hit.flags & 0x10000000U) || (ray_hit.flags & 0x20000000U)) {
        StageDestructWall_ClampCamEye(&cam_eye, &cam_data->look_pos, &player_pos);
    }
    if (cam_eye.z > 150.0f) {
        StageDestructWall_ClampCamEye(&cam_eye, &cam_data->look_pos, &player_pos);
    }
    if (cam_eye.z < -195.0f) {
        StageDestructWall_ClampCamEye(&cam_eye, &cam_data->look_pos, &player_pos);
    }

    GfxVfx_Leaf_0136(&cam_eye, &cam_eye, &cam_data->look_pos);
    GfxVfx_Math_0123(&cam_eye, 8.0f);
    Archive_Step_0107(&cam_eye);
    PlayerCore_Step_0095(node, &cam_eye);

    GfxVfx_Leaf_0136(&cam_look, &cam_look, &cam_data->eye_pos);
    GfxVfx_Math_0123(&cam_look, 8.0f);
    Archive_Step_0107(&cam_look);
    cam_look.x += cam_data->eye_pos.x;
    cam_look.y += cam_data->eye_pos.y;
    cam_look.z += cam_data->eye_pos.z;
    PlayerCore_Step_0043(node, &cam_look);
}

void StageDestructWall_Step_0014(void *node) {
    StageDestructWall_Step_0016(node);
}

void StageDestructWall_Leaf_0015(void) {
}

void StageDestructWall_Step_0016(void *node) {
    if (StageDestructWall_Step_0020(node) != 0) {
        StageDestructWall_Step_0017(sCutsceneCamPhase);
    }
}

void StageDestructWall_Step_0017(s32 phase) {
    switch (phase) {
    case WALL_CAM_MODE_0:
        StageDestructWall_Step_0018();
        break;
    case WALL_CAM_MODE_1:
        StageDestructWall_Math_0019();
        break;
    }
}

void StageDestructWall_Step_0018(void) {
    Vec3f cam_pos;

    StageDestructWall_Math_0021(&cam_pos);
    StageDestructWall_Step_0023(&cam_pos);
    StageDestructWall_Math_0022(&cam_pos);
    StageDestructWall_Step_0024(&cam_pos);
}

void StageDestructWall_Math_0019(void) {
    Vec3f base_pos;
    Vec3f work_pos;

    Archive_Math_0108(&base_pos, &sPlayerPosCache, &sBossPosCache, 0.22f);
    Archive_Leaf_0097(&work_pos, &base_pos);
    StageDestructWall_Step_0023(&work_pos);

    Archive_Leaf_0097(&work_pos, &base_pos);
    work_pos.z += 80.0f;
    work_pos.y += 70.0f;
    if (work_pos.z > -1246.0f) {
        work_pos.z = -1246.0f;
    }
    StageDestructWall_Step_0024(&work_pos);
}

s32 StageDestructWall_Step_0020(void *node) {
    WallCamNode *cam = node;
    WallCamData *cam_data = cam->cam_data;
    void *player_raw = gGameState.state_field_2960;
    WallTargetFigure *player_fig = player_raw;

    if (gGameState.state_field_295C == 0) {
        return 0;
    }

    Archive_Leaf_0097(&sPlayerPosCache, &player_fig->world_pos);
    if (StageDestructWall_Math_0025(&sBossPosCache) == 0) {
        return 0;
    }

    Archive_Leaf_0097(&sCamEyeBase, &cam_data->eye_pos);
    Archive_Leaf_0097(&sCamLookBase, &cam_data->look_pos);
    sCutsceneCamObj = cam;
    return 1;
}

void StageDestructWall_Math_0021(void *out_pos) {
    f32 dist = Archive_Step_0092(&sBossPosCache, &sPlayerPosCache);
    f32 t = Archive_Leaf_0117(dist, 40.0f, 160.0f);
    f32 weight = (t * -0.450000018f) + 0.550000012f;

    Archive_Math_0108(out_pos, &sPlayerPosCache, &sBossPosCache, weight);
}

void StageDestructWall_Math_0022(void *out_pos) {
    Vec3f dir;

    Archive_Leaf_0096(&dir, &sPlayerPosCache, &sBossPosCache);
    dir.y = 0.0f;
    Archive_Math_0094(&dir, &dir, 50.0f);
    Archive_Leaf_0095(&dir, &dir, &sPlayerPosCache);
    dir.y = (f32)((f64)dir.y + 13.0);
    Archive_Leaf_0097(out_pos, &dir);
}

void StageDestructWall_Step_0023(void *target_pos) {
    Vec3f delta;

    Archive_Leaf_0096(&delta, target_pos, &sCamEyeBase);
    Archive_Leaf_0099(&delta, &delta, 0.25f);
    Archive_Step_0107(&delta);
    Archive_Leaf_0095(&delta, &sCamEyeBase, &delta);
    PlayerCore_Step_0043(sCutsceneCamObj, &delta);
}

void StageDestructWall_Step_0024(void *target_pos) {
    Vec3f delta;

    Archive_Leaf_0096(&delta, target_pos, &sCamLookBase);
    Archive_Leaf_0099(&delta, &delta, 0.100000001f);
    Archive_Step_0107(&delta);
    PlayerCore_Step_0095(sCutsceneCamObj, &delta);
}

s32 StageDestructWall_Math_0025(void *out_pos) {
    Vec3f *pos = out_pos;
    WallActorNode *boss_obj = CoreObj_Step_0056(0x20D6);

    if ((boss_obj != NULL) && (boss_obj->flags & 0x1000U)) {
        WallTargetFigure *fig = boss_obj->child_work;

        if (fig != NULL) {
            WallTargetFigure *bone = fig;
            s32 depth;

            for (depth = 0; depth < 7; depth++) {
                bone = bone->first_child;
            }
            if (bone != NULL) {
                pos->x = fig->world_pos.x;
                pos->y = bone->bone_y;
                pos->z = fig->world_pos.z;
                return 1;
            }
        }
    }

    return 0;
}

void StageDestructWall_Step_0026(s32 enable) {
    void *player_ctrl = NULL;

    memcpy(&player_ctrl, &gWorkMem_0490, sizeof(gWorkMem_0490) < sizeof(player_ctrl) ? sizeof(gWorkMem_0490) : sizeof(player_ctrl));
    if (enable != 0) {
        PlayerCore_Leaf_0109(player_ctrl);
        PlayerCore_Leaf_0088(player_ctrl, 0x1B);
        StageDestructWall_Leaf_0027(0);
        return;
    }

    PlayerCore_Step_0110(player_ctrl);
}
