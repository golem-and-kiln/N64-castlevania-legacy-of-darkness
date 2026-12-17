/*
 * Outer Wall stage delta module: trigger zone checks, falling debris particle
 * state machine, and boss arena camera controllers.
 */

#include "game_api.h"
#include "stages/stage_outer_wall_delta.h"

#include <string.h>

static const OuterWallZoneBounds sOuterWallZoneBounds[4] = {
    { -280.0f, 110.0f,   510.0f, -180.0f, 150.0f,   610.0f },
    {  590.0f,  -5.0f,   370.0f,  860.0f,  40.0f,   650.0f },
    {  210.0f, 410.0f, -1475.0f,  310.0f, 450.0f, -1375.0f },
    { 1070.0f, 620.0f, -1520.0f, 1170.0f, 660.0f, -1420.0f },
};

static Vec3f sBoss13CamCorners[4] = {
    { 1055.0f, 680.0f, -1540.0f },
    { 1055.0f, 680.0f, -1400.0f },
    { 1196.0f, 680.0f, -1400.0f },
    { 1196.0f, 680.0f, -1540.0f },
};

static Vec3f sBoss13RefPoints[4] = {
    { 1100.0f, 630.0f, -1340.0f },
    { 1200.0f, 630.0f, -1440.0f },
    { 1100.0f, 630.0f, -1540.0f },
    { 1000.0f, 630.0f, -1400.0f },
};

static const OuterWallMtx4f sRotYPos90 = {
    {
        { 0.0f, 0.0f, -1.0f, 0.0f },
        { 0.0f, 1.0f,  0.0f, 0.0f },
        { 1.0f, 0.0f,  0.0f, 0.0f },
        { 0.0f, 0.0f,  0.0f, 1.0f },
    },
};

static const OuterWallMtx4f sRotYNeg90 = {
    {
        {  0.0f, 0.0f, 1.0f, 0.0f },
        {  0.0f, 1.0f, 0.0f, 0.0f },
        { -1.0f, 0.0f, 0.0f, 0.0f },
        {  0.0f, 0.0f, 0.0f, 1.0f },
    },
};

static OuterWallBossObj *sBoss14Target = NULL;
static OuterWallBossObj *sBoss15Target = NULL;

static void *OuterWall_ReadCameraHandle(void) {
    void *cam = NULL;
    size_t copy_len = sizeof(gWorkMem_0490) < sizeof(cam) ? sizeof(gWorkMem_0490) : sizeof(cam);

    memcpy(&cam, &gWorkMem_0490, copy_len);
    return cam;
}

static void OuterWall_DispatchDebrisMain(OuterWallDebrisObj *obj, u8 state) {
    switch (state) {
        case OUTER_WALL_DEBRIS_STATE_INIT:
            StageOuterWall_Leaf_0109(obj);
            break;
        case OUTER_WALL_DEBRIS_STATE_ACTIVE:
            StageOuterWall_Leaf_0110(obj);
            break;
        case OUTER_WALL_DEBRIS_STATE_DESTROY:
            StageOuterWall_Leaf_0113(obj);
            break;
        case OUTER_WALL_DEBRIS_STATE_SPAWN:
            StageOuterWall_Leaf_0111(obj);
            break;
        case OUTER_WALL_DEBRIS_STATE_FALL:
            StageOuterWall_Leaf_0112(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_DispatchDebrisSub(OuterWallDebrisObj *obj, u8 state) {
    switch (state) {
        case OUTER_WALL_DEBRIS_SUB_SPAWN:
            StageOuterWall_Leaf_0111(obj);
            break;
        case OUTER_WALL_DEBRIS_SUB_FALL:
            StageOuterWall_Leaf_0112(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_StepDebrisFall(OuterWallDebrisObj *obj) {
    OuterWallModel *model = obj->model;
    f64 scale_step = 0.133333333333;
    f64 cur_x;
    f64 cur_y;
    f64 cur_z;

    obj->debris.fall_frame = (s16)(obj->debris.fall_frame + 1);
    model->pos.y = (f32)((f64)model->pos.y +
                         (0.000666666666667 + (f64)(-0.108888887f * (f32)obj->debris.fall_frame)));

    cur_x = (f64)model->scale.x;
    if (cur_x > 0.0) {
        model->scale.x = (f32)(cur_x - scale_step);
    } else {
        model->scale.x = 0.0f;
    }

    cur_y = (f64)model->scale.y;
    if (cur_y > 0.0) {
        model->scale.y = (f32)(cur_y - scale_step);
    } else {
        model->scale.y = 0.0f;
    }

    cur_z = (f64)model->scale.z;
    if (cur_z > 0.0) {
        model->scale.z = (f32)(cur_z - scale_step);
    } else {
        model->scale.z = 0.0f;
    }
}

void StageOuterWall_Leaf_0105(void *node) {
    OuterWallDebrisObj *obj = node;

    obj->destroy_cb(obj);
}

void *StageOuterWall_Leaf_0106(s16 zone_index) {
    void *raw_model = NULL;
    size_t copy_len = sizeof(gWorkMem_0460) < sizeof(raw_model) ? sizeof(gWorkMem_0460) : sizeof(raw_model);
    OuterWallModel *model;
    size_t inside = 0;
    void *result = NULL;

    memcpy(&raw_model, &gWorkMem_0460, copy_len);
    model = raw_model;

    if (zone_index == 2) {
        f32 dx = (f32)((f64)model->pos.x - 261.0);
        f32 dz = (f32)((f64)model->pos.z - (-1425.0));

        if ((f64)((dx * dx) + (dz * dz)) <= 3600.0) {
            inside = 1;
        }
    } else {
        const OuterWallZoneBounds *bounds = &sOuterWallZoneBounds[zone_index];

        if ((bounds->min_x <= model->pos.x) && (model->pos.x <= bounds->max_x) &&
            (bounds->min_y <= model->pos.y) && (model->pos.y <= bounds->max_y) &&
            (bounds->min_z <= model->pos.z) && (model->pos.z <= bounds->max_z)) {
            inside = 1;
        }
    }

    memcpy(&result, &inside, sizeof(result));
    return result;
}

void StageOuterWall_Leaf_0107(void *node) {
    OuterWallTargetObj *obj = node;

    obj->target_info->active_flag = 0;
    CoreObj_Step_0075(obj);
}

void *StageOuterWall_Leaf_0108(void *node) {
    OuterWallDebrisObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    OuterWallStateFrame *frame = &obj->state_stack[depth];

    obj->state_depth = depth;
    frame->timer = (u8)(frame->timer + 1);
    OuterWall_DispatchDebrisMain(obj, frame->state);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageOuterWall_Leaf_0109(void *node) {
    OuterWallDebrisObj *obj = node;
    OuterWallModel *model;
    OuterWallStateFrame *frame;

    model = CoreObj_Math_0131(0x10, gWorkMem_0319);
    obj->model = model;
    if (model == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    model->dlist_addr = CVL_SEG06_OFF_013F90;
    model->flags = (u16)(model->flags | 0x9C0U);
    model->render_param = gGameState.state_field_2B14;
    model->color_18[0] = gGameState.state_field_2B0C;
    model->color_18[1] = gGameState.state_field_2B0D;
    model->color_18[2] = gGameState.state_field_2B0E;
    model->color_18[3] = gGameState.pad_gs_2B0F[0];
    model->color_24[0] = gGameState.state_field_007C;
    model->color_24[1] = gGameState.state_field_007D;
    model->color_24[2] = gGameState.state_field_007E;
    model->color_24[3] = gGameState.state_field_007F;
    model->pos.x = obj->debris.origin.x;
    model->pos.y = obj->debris.origin.y;
    model->pos.z = obj->debris.origin.z;
    model->scale.x = 4.0f;
    model->scale.y = 10.0f;
    model->scale.z = 4.0f;
    obj->debris.fall_frame = 0;
    obj->debris.spawn_count = 0;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    frame = &obj->state_stack[obj->state_depth];
    frame->timer = (u8)(frame->timer + 1);
    OuterWall_DispatchDebrisMain(obj, frame->state);
    return NULL;
}

void *StageOuterWall_Leaf_0110(void *node) {
    OuterWallDebrisObj *obj = node;

    if (WorldGen_Leaf_0011(&obj->model->pos) != 0) {
        OuterWallStateFrame *frame;

        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        frame = &obj->state_stack[obj->state_depth];
        frame->timer = (u8)(frame->timer + 1);
        OuterWall_DispatchDebrisMain(obj, frame->state);
        return NULL;
    }

    {
        s16 depth = (s16)(obj->state_depth + 1);
        OuterWallStateFrame *sub_frame = &obj->state_stack[depth];

        obj->state_depth = depth;
        sub_frame->timer = (u8)(sub_frame->timer + 1);
        OuterWall_DispatchDebrisSub(obj, sub_frame->state);
        obj->state_depth = (s16)(obj->state_depth - 1);
    }
    return NULL;
}

void StageOuterWall_Leaf_0111(void *node) {
    OuterWallDebrisObj *obj = node;

    if (obj->debris.spawn_count >= 4) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }

    if ((CoreObj_Leaf_0102(0) & 1) == 0) {
        Vec3f spawn_pos;
        Vec3f sprite_scale;
        f64 jitter_x;
        f64 jitter_z;
        void *sprite;

        jitter_x = (f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001;
        spawn_pos.x = (f32)((2.0 * jitter_x) + (f64)obj->debris.origin.x);
        spawn_pos.y = obj->debris.origin.y;
        jitter_z = (f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001;
        spawn_pos.z = (f32)((2.0 * jitter_z) + (f64)obj->debris.origin.z);

        sprite_scale.x = 0.140000001f;
        sprite_scale.y = 0.140000001f;
        sprite_scale.z = 0.140000001f;

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20800000);
        if (sprite != NULL) {
            OuterWallParticleVel *vel;
            f64 jitter_vy;

            UiSprite_Math_0138(sprite, &sprite_scale, 0x2000);
            UiSprite_Step_0144(sprite, 0x908050FFU, 0x800);
            UiSprite_Step_0152(sprite, StageOuterWall_Leaf_0114);
            vel = UiSprite_Step_0162(sprite);
            jitter_vy = (f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001;
            vel->vy = (f32)((jitter_vy * 0.1 * (-0.433333333333)) + (-0.433333333333));
        }
        obj->debris.spawn_count = (s16)(obj->debris.spawn_count + 1);
    }

    OuterWall_StepDebrisFall(obj);
}

s32 StageOuterWall_Leaf_0112(void *node) {
    OuterWallDebrisObj *obj = node;

    OuterWall_StepDebrisFall(obj);
    return 0;
}

void StageOuterWall_Leaf_0113(void *node) {
    OuterWallDebrisObj *obj = node;

    obj->destroy_cb(obj);
}

void *StageOuterWall_Leaf_0114(void *sprite) {
    OuterWallParticleVel *vel = UiSprite_Step_0162(sprite);
    Vec3f scale_delta;
    Vec3f pos_delta;

    scale_delta.x = 0.00200000009f;
    scale_delta.y = 0.00200000009f;
    scale_delta.z = 0.00200000009f;
    pos_delta.x = 0.0f;
    pos_delta.y = vel->vy;
    pos_delta.z = 0.0f;

    UiSprite_Math_0136(sprite, &pos_delta, 0x4000);
    UiSprite_Math_0138(sprite, &scale_delta, 0x4000);
    return NULL;
}

s32 StageOuterWall_Leaf_0115(f32 dist_a, f32 dist_b, u32 prev_flag) {
    if (dist_a <= dist_b) {
        if (((prev_flag != 0U) && ((dist_a + 10.0f) >= 87.0f)) ||
            ((prev_flag == 0U) && (dist_a >= 87.0f))) {
            return 1;
        }
        return 0;
    }

    if (((prev_flag == 0U) && ((dist_a - 10.0f) >= 87.0f)) ||
        ((prev_flag != 0U) && (dist_a >= 87.0f))) {
        return 1;
    }
    return 0;
}

s32 StageOuterWall_Step_0116(void) {
    void *cam = OuterWall_ReadCameraHandle();

    PlayerCore_Leaf_0109(cam);
    return PlayerCore_Leaf_0088(cam, 0x15);
}

s32 StageOuterWall_Step_0117(void) {
    void *cam = OuterWall_ReadCameraHandle();

    return PlayerCore_Step_0110(cam);
}

void StageOuterWall_Math_0118(void *node) {
    OuterWallCameraObj *cam_obj = node;
    OuterWallCameraWork *cam_work = cam_obj->work;
    OuterWallBossObj *boss;
    OuterWallBossWork *boss_work;
    OuterWallModel *boss_model;
    void *raw_player;
    OuterWallModel *player_model;
    Vec3f *player_pos;
    Vec3f boss_pos;
    Vec3f look_target;
    Vec3f target_corner;
    Vec3f cam_delta;
    OuterWallBoss13CamCtx *ctx;
    f32 min_player_dist;
    f32 min_boss_dist;
    s32 i;

    boss = CoreObj_Step_0056(0x20DC);
    if (boss == NULL) {
        boss = CoreObj_Step_0056(0x20B6);
    }
    if ((boss == NULL) || (gGameState.state_field_2968 == 0)) {
        return;
    }

    boss_work = boss->work;
    boss_model = boss->model;
    if (boss_model == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player_model = raw_player;
    player_pos = &player_model->pos;

    GfxVfx_Leaf_0137(&boss_pos, &boss_model->pos);
    CoreObj_Leaf_0102(0x4E20);

    min_player_dist = 65535.0f;
    for (i = 0; i < 4; i++) {
        f32 dist;

        sBoss13RefPoints[i].y = player_pos->y;
        dist = Archive_Step_0092(&sBoss13RefPoints[i], player_pos);
        if (dist <= min_player_dist) {
            min_player_dist = dist;
        }
    }

    ctx = &boss_work->cam_ctx;
    ctx->min_player_dist = min_player_dist;

    min_boss_dist = 65535.0f;
    for (i = 0; i < 4; i++) {
        f32 dist;

        sBoss13RefPoints[i].y = boss_pos.y;
        dist = Archive_Step_0092(&sBoss13RefPoints[i], &boss_pos);
        if (dist <= min_boss_dist) {
            min_boss_dist = dist;
        }
    }
    ctx->min_boss_dist = min_boss_dist;

    GfxVfx_Leaf_0137(&look_target, player_pos);
    GfxVfx_Leaf_0136(&look_target, player_pos, &boss_pos);
    look_target.x /= 2.0f;
    look_target.y /= 2.0f;
    look_target.z /= 2.0f;
    GfxVfx_Leaf_0136(&look_target, player_pos, &look_target);
    Archive_Step_0107(&look_target);

    if (((cam_obj->state_stack[cam_obj->state_depth].timer % 51) == 0) ||
        (ctx->corner_index == -1)) {
        Vec3f cand_b;
        u32 cur_flag = (ctx->flags_24 >> 4) & 1U;
        s32 next_flag = StageOuterWall_Leaf_0115(ctx->dist_primary, ctx->dist_secondary, cur_flag);
        u16 angle_a;
        u16 angle_b;
        f32 dist_a;
        f32 dist_b;
        f32 best_dist;
        s16 best_idx;
        s32 diff;

        ctx->flags_24 = (u8)((ctx->flags_24 & ~0x10U) | (((u32)next_flag << 4) & 0x10U));

        angle_a = (u16)((ctx->yaw_angle + 0x8000U) & 0xFFFFU);
        target_corner.x = (((f32)sins(angle_a) / 32768.0f) * 80.0f) + 1120.0f;
        target_corner.y = player_pos->y;
        target_corner.z = (((f32)coss(angle_a) / 32768.0f) * 80.0f) + (-1470.0f);
        dist_a = Archive_Step_0092(&target_corner, player_pos);
        target_corner.y = -5.0f;

        angle_b = (u16)((ctx->yaw_angle - 0x8000U) & 0xFFFFU);
        cand_b.x = (((f32)sins(angle_b) / 32768.0f) * 80.0f) + 1120.0f;
        cand_b.y = player_pos->y;
        cand_b.z = (((f32)coss(angle_b) / 32768.0f) * 80.0f) + (-1470.0f);
        dist_b = Archive_Step_0092(&cand_b, player_pos);
        cand_b.y = -5.0f;

        cur_flag = (ctx->flags_24 >> 4) & 1U;
        if (((cur_flag == 0U) && (dist_a < dist_b)) ||
            ((cur_flag != 0U) && (dist_b < dist_a))) {
            GfxVfx_Leaf_0137(&target_corner, &cand_b);
        }

        best_dist = 65565.0f;
        best_idx = -1;
        for (i = 0; i < 4; i++) {
            f32 dist;

            sBoss13CamCorners[i].y = -5.0f;
            dist = Archive_Step_0092(&sBoss13CamCorners[i], &target_corner);
            if (dist < best_dist) {
                best_dist = dist;
                best_idx = (s16)i;
            }
        }

        diff = ctx->corner_index - best_idx;
        if (diff < 0) {
            diff = -diff;
        }
        if ((diff != 2) || (ctx->corner_index == -1)) {
            ctx->corner_index = best_idx;
        }
    }

    sBoss13CamCorners[ctx->corner_index].y = -5.0f;
    GfxVfx_Leaf_0137(&target_corner, &sBoss13CamCorners[ctx->corner_index]);
    GfxVfx_Leaf_0136(&cam_delta, &target_corner, &cam_work->cam_pos);
    GfxVfx_Math_0123(&cam_delta, 8.0f);
    Archive_Step_0107(&cam_delta);
    PlayerCore_Step_0095(cam_obj, &cam_delta);
    PlayerCore_Step_0043(cam_obj, &look_target);

    if (ctx->shake_param == 10U) {
        f32 shake_f = (f32)ctx->shake_param;

        PlayerCore_Math_0099(cam_obj, shake_f * 0.5f, (shake_f * 2.0f) / 30.0f, 10);
    }
}

s32 StageOuterWall_Step_0119(void) {
    void *cam = OuterWall_ReadCameraHandle();

    PlayerCore_Leaf_0109(cam);
    return PlayerCore_Leaf_0088(cam, 0x1C);
}

s32 StageOuterWall_Step_0120(void) {
    void *cam = OuterWall_ReadCameraHandle();

    return PlayerCore_Step_0110(cam);
}

void StageOuterWall_Math_0121(void *node) {
    OuterWallCameraObj *cam_obj = node;
    OuterWallCameraWork *cam_work = cam_obj->work;
    OuterWallModel *boss_model;
    void *raw_player;
    OuterWallModel *player_model;
    Vec3f player_pos;
    Vec3f boss_pos;
    Vec3f boss_to_player;
    Vec3f midpoint;
    Vec3f mid_to_cam;
    Vec3f player_to_cam;
    Vec3f perp_vec;
    Vec3f desired_cam;
    Vec3f mid_offset;
    Vec3f desired_look;
    OuterWallMtx4f rot_left;
    OuterWallMtx4f rot_right;
    f32 side;
    f32 speed;
    f32 perp_len;
    f32 max_y;
    f32 clamped_len;
    f32 weight;
    s32 use_left_rot;

    if (sBoss14Target == NULL) {
        sBoss14Target = CoreObj_Step_0056(0x20B3);
    }
    if ((sBoss14Target == NULL) || (gGameState.state_field_2968 == 0)) {
        return;
    }

    boss_model = sBoss14Target->model;
    if (boss_model == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player_model = raw_player;
    GfxVfx_Leaf_0137(&player_pos, &player_model->pos);
    GfxVfx_Leaf_0137(&boss_pos, &boss_model->pos);
    player_pos.y = 130.0f;
    boss_pos.y = 130.0f;

    Archive_Leaf_0096(&boss_to_player, &boss_pos, &player_pos);
    Archive_Leaf_0095(&midpoint, &boss_pos, &player_pos);
    Archive_Leaf_0099(&midpoint, &midpoint, 0.5f);
    Archive_Leaf_0096(&mid_to_cam, &midpoint, &cam_work->cam_pos);
    Archive_Leaf_0096(&player_to_cam, &player_pos, &cam_work->cam_pos);

    if (mid_to_cam.x == 0.0f) {
        mid_to_cam.x = 0.100000001f;
    }
    side = (-player_to_cam.z) - (((-mid_to_cam.z) * player_to_cam.x) / mid_to_cam.x);
    if (((side >= 0.0f) && (mid_to_cam.x >= 0.0f)) ||
        ((side <= 0.0f) && (mid_to_cam.x <= 0.0f))) {
        use_left_rot = 0;
    } else {
        use_left_rot = 1;
    }

    rot_left = sRotYPos90;
    rot_right = sRotYNeg90;
    if (use_left_rot != 0) {
        Archive_Leaf_0110(&perp_vec, &boss_to_player, &rot_left);
    } else {
        Archive_Leaf_0110(&perp_vec, &boss_to_player, &rot_right);
    }

    speed = (f32)(((f64)Archive_Step_0092(&perp_vec, &mid_to_cam) * 0.03) + 1.0);
    if ((f64)speed > 5.0) {
        speed = 5.0f;
    }

    Archive_Leaf_0099(&perp_vec, &perp_vec, 1.2f);
    perp_len = Archive_Math_0093(&perp_vec);
    if (perp_len < 60.0f) {
        Archive_Math_0094(&perp_vec, &perp_vec, 60.0f);
        perp_len = 60.0f;
    }
    if (perp_len > 160.0f) {
        Archive_Math_0094(&perp_vec, &perp_vec, 160.0f);
        perp_len = 160.0f;
    }

    Archive_Leaf_0095(&desired_cam, &midpoint, &perp_vec);
    max_y = -10.0f;
    desired_cam.y = (f32)(((f64)perp_len * 0.4) + 120.0);
    if (max_y < desired_cam.y) {
        desired_cam.y = max_y;
    }

    GfxVfx_Leaf_0136(&desired_cam, &desired_cam, &cam_work->cam_pos);
    GfxVfx_Math_0123(&desired_cam, speed);
    Archive_Step_0107(&desired_cam);
    PlayerCore_Step_0095(cam_obj, &desired_cam);

    Archive_Leaf_0096(&mid_offset, &midpoint, &player_pos);
    clamped_len = (perp_len < 100.0f) ? 100.0f : perp_len;
    weight = (f32)(1.0 - ((f64)(clamped_len - 100.0f) * 0.01));
    if ((f64)weight < 0.5) {
        weight = 0.5f;
    }
    Archive_Leaf_0099(&mid_offset, &mid_offset, weight);
    Archive_Leaf_0095(&mid_offset, &mid_offset, &player_pos);
    GfxVfx_Leaf_0137(&desired_look, &mid_offset);
    desired_look.y = 130.0f;

    GfxVfx_Leaf_0136(&desired_look, &desired_look, &cam_work->look_at);
    GfxVfx_Math_0123(&desired_look, 2.0f);
    Archive_Step_0107(&desired_look);
    GfxVfx_Leaf_0135(&desired_look, &desired_look, &cam_work->look_at);
    PlayerCore_Step_0043(cam_obj, &desired_look);
}

s32 StageOuterWall_Step_0122(void) {
    void *cam = OuterWall_ReadCameraHandle();

    PlayerCore_Leaf_0109(cam);
    return PlayerCore_Leaf_0088(cam, 0x1E);
}

s32 StageOuterWall_Step_0123(void) {
    void *cam = OuterWall_ReadCameraHandle();

    return PlayerCore_Step_0110(cam);
}

void StageOuterWall_Math_0124(void *node) {
    OuterWallCameraObj *cam_obj = node;
    OuterWallCameraWork *cam_work = cam_obj->work;
    OuterWallModel *boss_model;
    void *raw_player;
    OuterWallModel *player_model;
    Vec3f player_pos;
    Vec3f boss_pos;
    Vec3f boss_to_player;
    Vec3f midpoint;
    Vec3f mid_to_cam;
    Vec3f player_to_cam;
    Vec3f perp_vec;
    Vec3f desired_cam;
    Vec3f mid_offset;
    Vec3f desired_look;
    OuterWallMtx4f rot_left;
    OuterWallMtx4f rot_right;
    f32 side;
    f32 speed;
    f32 perp_len;
    f32 weight;
    s32 use_left_rot;

    if (sBoss15Target == NULL) {
        sBoss15Target = CoreObj_Step_0056(0x20B3);
    }
    if ((sBoss15Target == NULL) || (gGameState.state_field_2968 == 0)) {
        return;
    }

    boss_model = sBoss15Target->model;
    if (boss_model == NULL) {
        return;
    }

    raw_player = gGameState.state_field_2960;
    player_model = raw_player;
    GfxVfx_Leaf_0137(&player_pos, &player_model->pos);
    GfxVfx_Leaf_0137(&boss_pos, &boss_model->pos);
    player_pos.y = 430.0f;
    boss_pos.y = 430.0f;

    Archive_Leaf_0096(&boss_to_player, &boss_pos, &player_pos);
    Archive_Leaf_0095(&midpoint, &boss_pos, &player_pos);
    Archive_Leaf_0099(&midpoint, &midpoint, 0.5f);
    Archive_Leaf_0096(&mid_to_cam, &midpoint, &cam_work->cam_pos);
    Archive_Leaf_0096(&player_to_cam, &player_pos, &cam_work->cam_pos);

    if (mid_to_cam.x == 0.0f) {
        mid_to_cam.x = 0.100000001f;
    }
    side = (-player_to_cam.z) - (((-mid_to_cam.z) * player_to_cam.x) / mid_to_cam.x);
    if (((side >= 0.0f) && (mid_to_cam.x >= 0.0f)) ||
        ((side <= 0.0f) && (mid_to_cam.x <= 0.0f))) {
        use_left_rot = 0;
    } else {
        use_left_rot = 1;
    }

    rot_left = sRotYPos90;
    rot_right = sRotYNeg90;
    if (use_left_rot != 0) {
        Archive_Leaf_0110(&perp_vec, &boss_to_player, &rot_left);
    } else {
        Archive_Leaf_0110(&perp_vec, &boss_to_player, &rot_right);
    }

    speed = (f32)(((f64)Archive_Step_0092(&perp_vec, &mid_to_cam) * 0.03) + 1.0);
    if ((f64)speed > 5.0) {
        speed = 5.0f;
    }

    Archive_Leaf_0099(&perp_vec, &perp_vec, 1.4f);
    perp_len = Archive_Math_0093(&perp_vec);
    if (Archive_Math_0093(&perp_vec) < 60.0f) {
        Archive_Math_0094(&perp_vec, &perp_vec, 60.0f);
        perp_len = 60.0f;
    }
    if (Archive_Math_0093(&perp_vec) > 100.0f) {
        Archive_Math_0094(&perp_vec, &perp_vec, 100.0f);
        perp_len = 100.0f;
    }

    Archive_Leaf_0095(&desired_cam, &midpoint, &perp_vec);
    desired_cam.y = (f32)(((f64)perp_len * 0.6) + 420.0);
    if ((f64)desired_cam.y > 470.0) {
        desired_cam.y = 470.0f;
    }

    GfxVfx_Leaf_0136(&desired_cam, &desired_cam, &cam_work->cam_pos);
    GfxVfx_Math_0123(&desired_cam, speed);
    Archive_Step_0107(&desired_cam);
    PlayerCore_Step_0095(cam_obj, &desired_cam);

    Archive_Leaf_0096(&mid_offset, &midpoint, &player_pos);
    if (perp_len < 80.0f) {
        perp_len = 80.0f;
    }
    weight = (f32)(1.0 - ((f64)(perp_len - 80.0f) * 0.01));
    if ((f64)weight < 0.5) {
        weight = 0.5f;
    }
    Archive_Leaf_0099(&mid_offset, &mid_offset, weight);
    Archive_Leaf_0095(&mid_offset, &mid_offset, &player_pos);
    GfxVfx_Leaf_0137(&desired_look, &mid_offset);
    desired_look.y = 430.0f;

    GfxVfx_Leaf_0136(&desired_look, &desired_look, &cam_work->look_at);
    GfxVfx_Math_0123(&desired_look, 2.0f);
    Archive_Step_0107(&desired_look);
    GfxVfx_Leaf_0135(&desired_look, &desired_look, &cam_work->look_at);
    PlayerCore_Step_0043(cam_obj, &desired_look);
}

s32 StageOuterWall_Step_0125(void) {
    void *cam = OuterWall_ReadCameraHandle();

    PlayerCore_Leaf_0109(cam);
    return PlayerCore_Leaf_0088(cam, 0x1F);
}

s32 StageOuterWall_Step_0126(void) {
    void *cam = OuterWall_ReadCameraHandle();

    return PlayerCore_Step_0110(cam);
}
