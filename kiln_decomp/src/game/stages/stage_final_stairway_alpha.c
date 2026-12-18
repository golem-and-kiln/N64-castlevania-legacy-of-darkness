/* Final Stairway stage door state handlers and boss camera controllers. */

#include "game_api.h"
#include "stages/stage_final_stairway_alpha.h"

static StairwayCamBoss40 sCamBoss40;
static StairwayCamBoss17 sCamBoss17;
static StairwayBossIntroState sBossIntroState;

static void dispatch_door_action(u8 action_idx, void *node) {
    switch (action_idx) {
    case STAIRWAY_DOOR_ACT_INIT:
        StageFinalStairway_Leaf_0030(node);
        break;
    case STAIRWAY_DOOR_ACT_OPEN_WAIT:
        WorldDoor_Leaf_0090(node);
        break;
    case STAIRWAY_DOOR_ACT_SET_OPEN:
        StageFinalStairway_Leaf_0033(node);
        break;
    case STAIRWAY_DOOR_ACT_OPEN_IDLE:
        WorldDoor_Step_0086(node);
        break;
    case STAIRWAY_DOOR_ACT_OPEN_FINISH:
    case STAIRWAY_DOOR_ACT_CLOSE_FINISH_A:
    case STAIRWAY_DOOR_ACT_CLOSE_FINISH_B:
        WorldDoor_Leaf_0094(node);
        break;
    case STAIRWAY_DOOR_ACT_SET_CLOSED_A:
        StageFinalStairway_Leaf_0036(node);
        break;
    case STAIRWAY_DOOR_ACT_CLOSE_WAIT_A:
    case STAIRWAY_DOOR_ACT_CLOSE_HOLD_B:
        WorldDoor_Step_0093(node);
        break;
    case STAIRWAY_DOOR_ACT_CLOSE_STEP_A:
    case STAIRWAY_DOOR_ACT_CLOSE_STEP_B:
        WorldDoor_Step_0088(node);
        break;
    case STAIRWAY_DOOR_ACT_CLOSE_START_B:
        WorldDoor_Step_0087(node);
        break;
    case STAIRWAY_DOOR_ACT_CLOSE_FAST:
        StageFinalStairway_Leaf_0037(node);
        break;
    case STAIRWAY_DOOR_ACT_CLOSE_WAIT_B:
        WorldDoor_Step_0089(node);
        break;
    default:
        break;
    }
}

static void *step_stairway_door(void *raw_node, u8 table_base) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;
    Vec3f *origin = node->origin;
    StairwayActorEntity *entity = node->entity;
    s16 depth = node->state_depth + 1;
    u8 action_idx;

    node->state_depth = depth;
    node->state_stack[depth * 2] += 1;
    action_idx = (u8)(table_base + node->state_stack[(depth * 2) + 1]);
    dispatch_door_action(action_idx, node);
    node->state_depth -= 1;

    entity->pos.x = origin->y + ((f32)door->inner.dir * door->inner.offset);
    return &door->inner;
}

static void advance_door_motion(void *raw_node, s32 opening) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;
    StairwayDoorInner *inner = &door->inner;
    const f32 max_speed = 0.944444418f;
    const f32 accel = 0.0524691343f;

    if (max_speed <= inner->speed) {
        inner->speed = max_speed;
    } else {
        inner->speed += accel;
    }

    if (opening) {
        inner->offset += inner->speed;
        if (inner->offset >= 17.0f) {
            inner->offset = 17.0f;
            inner->phase_done = 1;
            inner->speed = 0.0f;
            CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        }
    } else {
        inner->offset -= inner->speed;
        if (inner->offset <= 0.0f) {
            inner->offset = 0.0f;
            inner->phase_done = 2;
            inner->speed = 0.0f;
            CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        }
    }
}

static void apply_cam_offset(void *raw_node, Vec3f *eye_pos, Vec3f *look_pos, StairwayCameraWork *work) {
    Vec3f out_eye;
    Vec3f out_look;

    GfxVfx_Leaf_0136(&out_eye, eye_pos, &work->eye_offset);
    GfxVfx_Math_0123(&out_eye, 8.0f);
    Archive_Step_0107(&out_eye);
    PlayerCore_Step_0095(raw_node, &out_eye);

    GfxVfx_Leaf_0136(&out_look, look_pos, &work->look_offset);
    GfxVfx_Math_0123(&out_look, 8.0f);
    Archive_Step_0107(&out_look);
    out_look.x += work->look_offset.x;
    out_look.y += work->look_offset.y;
    out_look.z += work->look_offset.z;
    PlayerCore_Step_0043(raw_node, look_pos);
}

static s16 compute_signed_angle_delta(Vec3f *delta_vec, s16 target_yaw) {
    Vec3f rotated_vec;
    Vec3f zero_vec;
    s16 rel_angle;
    s16 abs_angle;

    GfxVfx_Math_0139(&rotated_vec, delta_vec, target_yaw);
    GfxVfx_Leaf_0138(&zero_vec);
    rel_angle = GfxVfx_Math_0128(&rotated_vec, &zero_vec);
    abs_angle = rel_angle & 0x7FFF;
    if (abs_angle >= 0x4001) {
        abs_angle = (s16)(0x8000 - abs_angle);
    }
    return (rel_angle & 0x8000) ? abs_angle : (s16)(-abs_angle);
}

void * StageFinalStairway_Leaf_0027(void *node) {
    return step_stairway_door(node, 0);
}

void * StageFinalStairway_Leaf_0028(void *node) {
    return step_stairway_door(node, 5);
}

void * StageFinalStairway_Leaf_0029(void *node) {
    return step_stairway_door(node, 9);
}

s32 StageFinalStairway_Leaf_0030(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;
    u8 mode = door->inner.target->door_mode;

    if (mode == 5) {
        door->inner.dir = 1;
    } else if (mode == 6) {
        door->inner.dir = -1;
    }
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    return 0;
}

void StageFinalStairway_Leaf_0031(void) {
}

void StageFinalStairway_Leaf_0032(void *node) {
    advance_door_motion(node, 1);
}

void StageFinalStairway_Leaf_0033(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;

    door->inner.phase_done = 1;
    door->inner.offset = 17.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void StageFinalStairway_Leaf_0034(void) {
}

void StageFinalStairway_Leaf_0035(void *node) {
    advance_door_motion(node, 0);
}

void StageFinalStairway_Leaf_0036(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;

    door->inner.phase_done = 2;
    door->inner.offset = 0.0f;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void StageFinalStairway_Leaf_0037(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayDoorState *door = node->work_data;
    StairwayDoorInner *inner = &door->inner;
    const f32 max_speed = 0.944444418f;
    const f32 accel = 0.0524691343f;

    if (max_speed <= inner->speed) {
        inner->speed = max_speed;
    } else {
        inner->speed += accel;
    }

    inner->offset = (f32)((f64)inner->offset - ((f64)inner->speed * 4.0));
    if (inner->offset <= 0.0f) {
        inner->offset = 0.0f;
        inner->phase_done = 2;
        inner->speed = 0.0f;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

s32 StageFinalStairway_Math_0038(void) {
    void *player_handle = NULL;

    sCamBoss40.saved_pos.z = 0.0f;
    sCamBoss40.pitch_angle = 0x4B0;
    sCamBoss40.yaw_offset = 0;
    sCamBoss40.mode_active = 0;
    sCamBoss40.target_obj = NULL;
    sCamBoss40.dist_scale = 20.0f;
    sCamBoss40.saved_pos.y = sCamBoss40.saved_pos.z;
    sCamBoss40.saved_pos.x = sCamBoss40.saved_pos.z;
    sCamBoss40.turn_speed = 112.0f;

    memcpy(&player_handle, &gWorkMem_0490, sizeof(player_handle));
    return PlayerCore_Leaf_0088(player_handle, 0xB);
}

void StageFinalStairway_Math_0039(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayCameraWork *work = node->work_data;
    StairwayNode *target = sCamBoss40.target_obj;
    StairwayActorEntity *player_entity = NULL;
    StairwayActorEntity *target_entity;
    Vec3f *player_pos;
    Vec3f *boss_pos;
    Vec3f cam_eye;
    Vec3f look_pos;
    Vec3f flat_delta;
    f32 dist;
    f32 clamped_dist;
    s16 base_yaw;
    s16 angle_limit;
    s16 sin_val;
    s16 cos_val;

    if (target == NULL) {
        target = CoreObj_Step_0056(0x20D2);
        sCamBoss40.target_obj = target;
    }

    memcpy(&player_entity, &gWorkMem_0460, sizeof(player_entity));
    if (target == NULL || player_entity == NULL || target->state_stack[1] < 2) {
        return;
    }

    target_entity = target->entity;
    if (target_entity == NULL) {
        return;
    }

    player_pos = &player_entity->pos;
    boss_pos = &target_entity->pos;
    if (player_pos->y >= 784.0f) {
        sCamBoss40.mode_active = 0;
        GfxVfx_Leaf_0137(&look_pos, boss_pos);
        dist = GfxVfx_Math_0133(player_pos, boss_pos);
        base_yaw = GfxVfx_Math_0128(player_pos, boss_pos);

        flat_delta.x = player_pos->x - player_pos->x;
        flat_delta.y = 0.0f;
        flat_delta.z = player_pos->z - player_pos->z;

        clamped_dist = dist + (((dist / sCamBoss40.dist_scale) + 2.0f) * 10.0f);
        if (clamped_dist < 280.0f) {
            angle_limit = 0x800;
        } else {
            if (clamped_dist > 356.0f) {
                clamped_dist = 356.0f;
            }
            angle_limit = (s16)(((356.0f - clamped_dist) / 76.0f) * 1024.0f) + 0x400;
            clamped_dist = 280.0f;
        }
        if (clamped_dist < 56.0f) {
            clamped_dist = 56.0f;
        }

        if (0.200000003f <= GfxVfx_Math_0134(&flat_delta)) {
            s16 signed_delta = compute_signed_angle_delta(&flat_delta, base_yaw);
            f32 turn_ratio = (f32)signed_delta / 16384.0f;
            s16 abs_yaw;

            sCamBoss40.yaw_offset += (s16)(turn_ratio * sCamBoss40.turn_speed);
            abs_yaw = (sCamBoss40.yaw_offset >= 0) ? sCamBoss40.yaw_offset : (s16)(-sCamBoss40.yaw_offset);
            if (angle_limit < abs_yaw) {
                sCamBoss40.yaw_offset = (sCamBoss40.yaw_offset >= 0) ? angle_limit : (s16)(-angle_limit);
            }
        }

        GfxVfx_Math_0131(&cam_eye, (s16)(base_yaw + sCamBoss40.yaw_offset), clamped_dist);
        cam_eye.x += boss_pos->x;
        cam_eye.z += boss_pos->z;
        sin_val = (s16)sins(sCamBoss40.pitch_angle);
        cos_val = (s16)coss(sCamBoss40.pitch_angle);
        cam_eye.y = ((((f32)sin_val / 32768.0f) * clamped_dist) / ((f32)cos_val / 32768.0f)) + boss_pos->y;

        apply_cam_offset(raw_node, &cam_eye, &look_pos, work);
    } else {
        if (sCamBoss40.mode_active != 1) {
            s16 yaw = GfxVfx_Math_0128(player_pos, boss_pos);

            GfxVfx_Math_0131(&sCamBoss40.saved_pos, (s16)(yaw + 0x1000), 280.0f);
            sCamBoss40.saved_pos.x += boss_pos->x;
            sCamBoss40.saved_pos.z += boss_pos->z;
            sCamBoss40.saved_pos.y = boss_pos->y + 60.0f;
            sCamBoss40.mode_active = 1;
        }

        GfxVfx_Leaf_0136(&cam_eye, &sCamBoss40.saved_pos, &work->eye_offset);
        GfxVfx_Math_0123(&cam_eye, 8.0f);
        Archive_Step_0107(&cam_eye);
        PlayerCore_Step_0095(raw_node, &cam_eye);
    }
}

s32 StageFinalStairway_Math_0040(void) {
    void *player_handle = NULL;

    sCamBoss17.pitch_angle = 0x300;
    sCamBoss17.yaw_offset = 0;
    sCamBoss17.smoothed_yaw = 0;
    sCamBoss17.mode_active = 0;
    sCamBoss17.dist_scale = 35.0f;
    sCamBoss17.turn_speed = 112.0f;

    memcpy(&player_handle, &gWorkMem_0490, sizeof(player_handle));
    return PlayerCore_Leaf_0088(player_handle, 0xC);
}

void StageFinalStairway_Math_0041(void *raw_node) {
    StairwayNode *node = raw_node;
    StairwayCameraWork *work = node->work_data;
    StairwayNode *target = CoreObj_Step_0056(0x20B7);
    StairwayActorEntity *target_entity;
    StairwayActorEntity *player_entity = NULL;
    StairwayActorEntity *partner_entity = NULL;
    Vec3f *partner_pos = NULL;
    Vec3f *player_pos;
    Vec3f *boss_pos;
    Vec3f look_pos = { 0.0f, 0.0f, 0.0f };
    Vec3f cam_eye;
    Vec3f mid_look;
    Vec3f flat_delta;

    if (target == NULL || gGameState.state_field_2968 == 0 || target->state_stack[1] < 2) {
        return;
    }

    if (gGameState.state_field_2960 != NULL) {
        void *partner_raw = gGameState.state_field_2960;
        partner_entity = partner_raw;
        partner_pos = &partner_entity->pos;
    }

    target_entity = target->entity;
    if (target_entity != NULL) {
        f32 dist;
        f32 min_dist;
        f32 height_delta;
        f32 inv_15;
        s16 target_yaw;
        s16 smoothed_yaw;
        s16 sin_val;
        s16 cos_val;

        if (partner_pos == NULL) {
            return;
        }
        boss_pos = &target_entity->pos;
        GfxVfx_Leaf_0137(&look_pos, boss_pos);
        if (partner_pos->y < 784.0f) {
            return;
        }

        memcpy(&player_entity, &gWorkMem_0460, sizeof(player_entity));
        if (player_entity == NULL) {
            return;
        }
        player_pos = &player_entity->pos;

        look_pos.y = (f32)((f64)look_pos.y + 12.0);
        GfxVfx_Leaf_0137(&mid_look, &look_pos);
        dist = GfxVfx_Math_0133(partner_pos, &look_pos);
        target_yaw = GfxVfx_Math_0128(partner_pos, &look_pos);
        if (sCamBoss17.mode_active == 0) {
            sCamBoss17.smoothed_yaw = target_yaw;
            sCamBoss17.mode_active = 1;
        }
        smoothed_yaw = GfxVfx_Leaf_0125(target_yaw, sCamBoss17.smoothed_yaw, 0x300);
        sCamBoss17.smoothed_yaw = smoothed_yaw;

        flat_delta.x = player_pos->x - partner_pos->x;
        flat_delta.y = 0.0f;
        flat_delta.z = player_pos->z - partner_pos->z;

        look_pos.y += 20.0f;
        dist += ((dist / sCamBoss17.dist_scale) + 1.0f) * 10.0f;

        sin_val = (s16)sins(0x1A00);
        cos_val = (s16)coss(0x1A00);
        height_delta = look_pos.y - 794.0f;
        inv_15 = height_delta / 15.0f;
        min_dist = (inv_15 * inv_15) + (((height_delta * ((f32)cos_val / 32768.0f)) / ((f32)sin_val / 32768.0f)) + 5.0f);
        if (dist < min_dist) {
            dist = min_dist;
        }

        if (0.200000003f <= GfxVfx_Math_0134(&flat_delta)) {
            s16 signed_delta = compute_signed_angle_delta(&flat_delta, smoothed_yaw);
            f32 turn_ratio = (f32)signed_delta / 16384.0f;
            s16 abs_yaw;

            sCamBoss17.yaw_offset += (s16)(turn_ratio * sCamBoss17.turn_speed);
            abs_yaw = (sCamBoss17.yaw_offset >= 0) ? sCamBoss17.yaw_offset : (s16)(-sCamBoss17.yaw_offset);
            if (abs_yaw >= 0x801) {
                sCamBoss17.yaw_offset = (sCamBoss17.yaw_offset >= 0) ? 0x800 : -0x800;
            }
        }

        GfxVfx_Math_0131(&cam_eye, (s16)(smoothed_yaw + sCamBoss17.yaw_offset), dist);
        GfxVfx_Leaf_0137(&look_pos, boss_pos);
        look_pos.y += 12.0f;
        look_pos.x = (((partner_pos->x + look_pos.x) / 2.0f) + look_pos.x) / 2.0f;
        look_pos.y = (((partner_pos->y + look_pos.y) / 2.0f) + look_pos.y) / 2.0f;
        look_pos.z = (((partner_pos->z + look_pos.z) / 2.0f) + look_pos.z) / 2.0f;
        GfxVfx_Leaf_0137(&mid_look, &look_pos);

        cam_eye.x += look_pos.x;
        cam_eye.z += look_pos.z;
        sin_val = (s16)sins(sCamBoss17.pitch_angle);
        cos_val = (s16)coss(sCamBoss17.pitch_angle);
        cam_eye.y = ((((f32)sin_val / 32768.0f) * (dist * (dist / 200.0f))) / ((f32)cos_val / 32768.0f)) + 801.0f;

        apply_cam_offset(raw_node, &cam_eye, &mid_look, work);
    } else {
        if (sCamBoss17.mode_active != 2 && partner_pos != NULL) {
            s16 yaw = GfxVfx_Math_0128(partner_pos, &look_pos);

            GfxVfx_Math_0131(&sCamBoss17.saved_pos, (s16)(yaw + 0x1000), 280.0f);
            sCamBoss17.saved_pos.x += look_pos.x;
            sCamBoss17.saved_pos.z += look_pos.z;
            sCamBoss17.saved_pos.y = 854.0f;
            sCamBoss17.mode_active = 2;
        }

        GfxVfx_Leaf_0136(&cam_eye, &sCamBoss17.saved_pos, &work->eye_offset);
        GfxVfx_Math_0123(&cam_eye, 8.0f);
        Archive_Step_0107(&cam_eye);
        PlayerCore_Step_0095(raw_node, &cam_eye);
    }
}

void StageFinalStairway_Math_0042(s16 state_id) {
    void *player_handle = NULL;
    Vec3f target_pos;

    memcpy(&player_handle, &gWorkMem_0490, sizeof(player_handle));
    PlayerCore_Leaf_0088(player_handle, 0x19);

    target_pos.x = 810.0f;
    target_pos.y = 812.5f;
    target_pos.z = -604.0f;
    PlayerCore_Step_0094(player_handle, &target_pos);

    sBossIntroState.target = NULL;
    sBossIntroState.flags = 0;
    sBossIntroState.state_id = state_id;
    sBossIntroState.param_08 = -0.202222005f;
    sBossIntroState.param_0c = 0.0370270014f;
    sBossIntroState.param_10 = 0.97864002f;
    sBossIntroState.param_14 = 885.0f;
    sBossIntroState.counter = 0;
    sBossIntroState.param_18 = 794.0f;
    sBossIntroState.param_1c = -888.0f;
    sBossIntroState.param_24 = 776.0f;
    sBossIntroState.param_20 = 796.0f;
}
