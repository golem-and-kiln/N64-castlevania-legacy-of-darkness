/* Clock Tower boss combat phase AI, targeting vectors, beam tracking, and cooldown state machines. */

#include "game_api.h"
#include "stages/stage_clock_tower_epsilon.h"

#define CLOCK_TOWER_ARENA_CENTER_X 371.0
#define CLOCK_TOWER_ARENA_CENTER_Y 820.0
#define CLOCK_TOWER_ARENA_CENTER_Z (-330.0)
#define CLOCK_TOWER_MIN_ALTITUDE 860.0
#define CLOCK_TOWER_MAX_ALTITUDE 900.0
#define CLOCK_TOWER_STEP_DOWN (-0.333333343f)
#define CLOCK_TOWER_STEP_UP 0.333333343f
#define CLOCK_TOWER_HEX_RATIO 0.1547005384

static s16 sBossStopFlag = 0;

static u32 ClockTower_GetGlobalFlags(void) {
    u32 flags = 0;

    memcpy(&flags, gWorkMem_0447, sizeof(flags));
    return flags;
}

static ClockTowerPlayerNode *ClockTower_GetPlayerNode(void) {
    ClockTowerPlayerNode *player = NULL;
    size_t copy_size = sizeof(gWorkMem_0460) < sizeof(player) ? sizeof(gWorkMem_0460) : sizeof(player);

    memcpy(&player, &gWorkMem_0460, copy_size);
    return player;
}

static void ClockTower_StopBeamSound(StageClockTowerClockTowerBossMotion *motion) {
    if (Archive_Step_0220(motion->sound_handle) != 0) {
        Archive_Step_0211(motion->sound_handle);
        motion->sound_handle = 0;
    }
}

static void ClockTower_StepAltitude(ClockTowerBossTransform *transform, StageClockTowerClockTowerBossMotion *motion, f32 dist) {
    f32 target_y = (f32)(((((f64)dist - 30.0) * 40.0) / 120.0) + CLOCK_TOWER_MIN_ALTITUDE);

    if ((f64)target_y < CLOCK_TOWER_MIN_ALTITUDE) {
        target_y = (f32)CLOCK_TOWER_MIN_ALTITUDE;
    } else if ((f64)target_y > CLOCK_TOWER_MAX_ALTITUDE) {
        target_y = (f32)CLOCK_TOWER_MAX_ALTITUDE;
    }

    if (target_y < transform->pos.y) {
        motion->vertical_step = CLOCK_TOWER_STEP_DOWN;
    } else {
        motion->vertical_step = CLOCK_TOWER_STEP_UP;
    }

    transform->pos.y += motion->vertical_step;
    if ((transform->pos.y > target_y && (f64)motion->vertical_step > 0.0) ||
        (transform->pos.y < target_y && (f64)motion->vertical_step < 0.0)) {
        transform->pos.y = target_y;
    }
}

static void ClockTower_UpdateAimCone(
    ClockTowerBossTransform *transform,
    StageClockTowerClockTowerBossMotion *motion,
    Vec3f *delta_vec,
    f32 horiz_dist,
    f32 cone_radius
) {
    if (horiz_dist < cone_radius) {
        u16 yaw = (u16)CoreObj_Math_0112(delta_vec->x, delta_vec->z);
        motion->target_dir.x = ((f32)sins(yaw) / 32767.0f) * cone_radius;
        motion->target_dir.y = (f32)(CLOCK_TOWER_ARENA_CENTER_Y - (f64)transform->pos.y);
        motion->target_dir.z = ((f32)coss(yaw) / 32767.0f) * cone_radius;
    } else {
        Archive_Leaf_0097(&motion->target_dir, delta_vec);
    }
}

s32 StageClockTower_Math_0100(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossWork *work = actor->work;
    ClockTowerBossAnchor *anchor = actor->anchor;
    Vec3f center;
    Vec3f anchor_offset;
    Vec3f out_vec;
    s32 attack_choice;
    s16 depth;

    center.x = (f32)CLOCK_TOWER_ARENA_CENTER_X;
    center.y = (f32)CLOCK_TOWER_ARENA_CENTER_Y;
    center.z = (f32)CLOCK_TOWER_ARENA_CENTER_Z;

    anchor_offset.x = (f32)((f64)anchor->pos.x - CLOCK_TOWER_ARENA_CENTER_X);
    anchor_offset.y = 0.0f;
    anchor_offset.z = (f32)((f64)anchor->pos.z - CLOCK_TOWER_ARENA_CENTER_Z);
    (void)anchor_offset;

    StageClockTower_Math_0207(&center, &out_vec);

    if ((ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 0);
        return 0;
    }

    switch ((u16)work->motion.attack_mode) {
        case CLOCK_TOWER_MODE_0:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 0);
            return 0;
        case CLOCK_TOWER_MODE_1:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 1);
            break;
        case CLOCK_TOWER_MODE_2:
        case CLOCK_TOWER_MODE_3:
        case CLOCK_TOWER_MODE_4:
        default:
            break;
    }

    attack_choice = StageClockTower_Math_0143(actor);
    switch (attack_choice) {
        case CLOCK_TOWER_CHOICE_0:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 5);
            return 0;
        case CLOCK_TOWER_CHOICE_1:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 3);
            return 0;
        case CLOCK_TOWER_CHOICE_2:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 4);
            return 0;
        case CLOCK_TOWER_CHOICE_3:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 6);
            return 0;
        case CLOCK_TOWER_CHOICE_4:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 7);
            return 0;
        case CLOCK_TOWER_CHOICE_5:
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 8);
            return 0;
        default:
            break;
    }

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    if (actor->state_slots[depth].step_index == 0) {
        StageClockTower_Math_0101(actor);
    }
    actor->state_depth--;
    return 0;
}

s32 StageClockTower_Math_0101(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    Vec3f blended_dir;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 target_y;
    s16 turn_rate;

    motion->target_dir.x = (f32)(CLOCK_TOWER_ARENA_CENTER_X - (f64)transform->pos.x);
    motion->target_dir.y = (f32)(CLOCK_TOWER_ARENA_CENTER_Y - (f64)transform->pos.y);
    motion->target_dir.z = (f32)(CLOCK_TOWER_ARENA_CENTER_Z - (f64)transform->pos.z);

    dx = motion->target_dir.x;
    dz = motion->target_dir.z;
    dist = __osSdkHelper_118((dx * dx) + (dz * dz));

    target_y = (f32)(((((f64)dist - 30.0) * 40.0) / 120.0) + CLOCK_TOWER_MIN_ALTITUDE);
    if ((f64)target_y < CLOCK_TOWER_MIN_ALTITUDE) {
        target_y = (f32)CLOCK_TOWER_MIN_ALTITUDE;
    } else if ((f64)target_y > CLOCK_TOWER_MAX_ALTITUDE) {
        target_y = (f32)CLOCK_TOWER_MAX_ALTITUDE;
    }

    if (target_y < transform->pos.y) {
        motion->vertical_step = CLOCK_TOWER_STEP_DOWN;
    } else {
        motion->vertical_step = CLOCK_TOWER_STEP_UP;
    }

    turn_rate = 0x199;
    if ((gWorkMem_0432 & 0x10) != 0) {
        turn_rate = 0x332;
    }

    StageClockTower_Math_0142(&motion->current_dir, &motion->target_dir, turn_rate, &blended_dir);
    Archive_Leaf_0097(&motion->current_dir, &blended_dir);

    transform->pos.y += motion->vertical_step;
    if ((transform->pos.y > target_y && (f64)motion->vertical_step > 0.0) ||
        (transform->pos.y < target_y && (f64)motion->vertical_step < 0.0)) {
        transform->pos.y = target_y;
    }

    return 0;
}

void *StageClockTower_Leaf_0102(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossWork *work = actor->work;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Leaf_0105(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Math_0108(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Math_0109(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer != 0x78) {
        ClockTowerBeamState *beam;
        f32 max_dist;
        f32 dx;
        f32 dz;

        if (motion->beam_obj == NULL) {
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
            return NULL;
        }

        if (motion->action_timer <= 0 || (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
            beam = UiSprite_Step_0162(motion->beam_obj);
            beam->terminate_flag = 1;
            motion->beam_obj = NULL;
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
            return NULL;
        }

        beam = UiSprite_Step_0162(motion->beam_obj);
        if (Archive_Step_0220(motion->sound_handle) != 0) {
            Archive_Step_0218(motion->sound_handle, &beam->hit_pos);
        }

        max_dist = 140.0f;
        if ((gWorkMem_0432 & 0x10) != 0) {
            max_dist = 100.0f;
        }
        if ((gWorkMem_0432 & 0x40) != 0) {
            max_dist = 180.0f;
        }

        dx = transform->pos.x - beam->hit_pos.x;
        dz = transform->pos.z - beam->hit_pos.z;
        if (__osSdkHelper_118((dx * dx) + (dz * dz)) > max_dist) {
            beam->terminate_flag = 1;
            motion->beam_obj = NULL;
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
        }
    }

    return NULL;
}

void *StageClockTower_Leaf_0103(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Leaf_0107(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Math_0108(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Math_0109(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer != 0x78) {
        ClockTowerBeamState *beam;

        if (motion->beam_obj == NULL) {
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
            return NULL;
        }

        beam = UiSprite_Step_0162(motion->beam_obj);
        if (motion->action_timer <= 0 || motion->attack_mode != 2 ||
            (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
            beam->terminate_flag = 1;
            motion->beam_obj = NULL;
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 2);
            return NULL;
        }

        if (Archive_Step_0220(motion->sound_handle) != 0) {
            Archive_Step_0218(motion->sound_handle, &beam->hit_pos);
        }
    }

    return NULL;
}

void *StageClockTower_Leaf_0104(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Leaf_0107(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Math_0108(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Math_0109(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer != 0x78) {
        ClockTowerBeamState *beam;

        if (motion->beam_obj == NULL) {
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
            return NULL;
        }

        beam = UiSprite_Step_0162(motion->beam_obj);
        if (motion->action_timer <= 0 || (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1 ||
            (motion->attack_mode != 3 && motion->attack_mode != 4)) {
            beam->terminate_flag = 1;
            motion->beam_obj = NULL;
            ClockTower_StopBeamSound(motion);
            CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 2);
            return NULL;
        }

        if (Archive_Step_0220(motion->sound_handle) != 0) {
            Archive_Step_0218(motion->sound_handle, &beam->hit_pos);
        }
    }

    return NULL;
}

void StageClockTower_Leaf_0105(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;

    motion->target_dir.x = (f32)(-(CLOCK_TOWER_ARENA_CENTER_X - (f64)transform->pos.x) * 0.5);
    motion->target_dir.y = (f32)(CLOCK_TOWER_ARENA_CENTER_Y - (f64)transform->pos.y);
    motion->action_timer = 0x78;
    motion->target_dir.z = (f32)(-(CLOCK_TOWER_ARENA_CENTER_Z - (f64)transform->pos.z) * 0.5);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageClockTower_Leaf_0106(void) {
}

void StageClockTower_Leaf_0107(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;

    motion->target_dir.x = (f32)(CLOCK_TOWER_ARENA_CENTER_X - (f64)transform->pos.x);
    motion->target_dir.y = (f32)(CLOCK_TOWER_ARENA_CENTER_Y - (f64)transform->pos.y);
    motion->action_timer = 0x78;
    motion->target_dir.z = (f32)(CLOCK_TOWER_ARENA_CENTER_Z - (f64)transform->pos.z);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageClockTower_Math_0108(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    Vec3f blended_dir;
    s16 turn_rate = 0x111;

    if (motion->attack_mode == 2) {
        turn_rate = (s16)((s32)((f64)0x111 * 1.5));
    }

    if (StageClockTower_Math_0142(&motion->current_dir, &motion->target_dir, turn_rate, &blended_dir) != 0) {
        Archive_Leaf_0097(&motion->current_dir, &blended_dir);
        StageClockTower_Math_0159(actor);
        motion->sound_handle = Archive_Step_0209(0x39D, &transform->pos);
        if (Archive_Step_0220(motion->sound_handle) != 0) {
            Archive_Math_0214(motion->sound_handle, 30.0f, 220.0f);
            Archive_Math_0215(motion->sound_handle, 2.5f, 0.0f);
        }
        if (motion->beam_obj == NULL) {
            motion->action_timer = 0;
            return;
        }
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        return;
    }

    Archive_Leaf_0097(&motion->current_dir, &blended_dir);
}

void StageClockTower_Math_0109(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    ClockTowerPlayerNode *player = ClockTower_GetPlayerNode();
    ClockTowerBeamState *beam;
    Vec3f scratch_vec;
    Vec3f target_pos;
    Vec3f delta_vec;
    Vec3f dist_vec;
    f32 cone_radius;
    f32 horiz_dist;
    f32 dist;
    s16 turn_rate;
    s32 reached;

    cone_radius = (f32)(((f64)transform->pos.y - CLOCK_TOWER_ARENA_CENTER_Y) / 1.8);
    horiz_dist = StageClockTower_Math_0207(&transform->pos, &scratch_vec);

    if (motion->attack_mode == 2) {
        ClockTowerPlayerJoint *joint = player->root_joint->next_joint->next_joint;
        target_pos.x = joint->world_pos.x;
        target_pos.y = 835.0f;
        target_pos.z = joint->world_pos.z;
    } else {
        ClockTowerPlayerJoint *joint = player->root_joint;
        target_pos.x = joint->world_pos.x;
        target_pos.y = joint->world_pos.y;
        target_pos.z = joint->world_pos.z;
    }

    Archive_Leaf_0096(&delta_vec, &target_pos, &transform->pos);
    ClockTower_UpdateAimCone(transform, motion, &delta_vec, horiz_dist, cone_radius);

    turn_rate = 0x99;
    if ((gWorkMem_0432 & 0x10) != 0) {
        turn_rate = 0x73;
    }
    if ((gWorkMem_0432 & 0x40) != 0) {
        turn_rate = (s16)(turn_rate + 0x26);
    }

    if (motion->attack_mode == 2) {
        reached = StageClockTower_Math_0211(&motion->current_dir, &motion->target_dir, 0x99, &scratch_vec);
    } else {
        reached = StageClockTower_Math_0142(&motion->current_dir, &motion->target_dir, turn_rate, &scratch_vec);
    }
    Archive_Leaf_0097(&motion->current_dir, &scratch_vec);

    dist = StageClockTower_Math_0207(&transform->pos, &dist_vec);
    ClockTower_StepAltitude(transform, motion, dist);

    beam = UiSprite_Step_0162(motion->beam_obj);
    beam->origin.x = transform->pos.x;
    beam->origin.y = transform->pos.y;
    beam->origin.z = transform->pos.z;
    Archive_Math_0094(&beam->direction, &motion->current_dir, 1.0f);

    if (reached != 0) {
        beam->terminate_flag = 1;
        motion->beam_obj = NULL;
    }
    motion->action_timer--;
}

void *StageClockTower_Leaf_0110(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Math_0112(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Step_0114(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Leaf_0115(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer <= 0 || (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
    }

    return NULL;
}

void *StageClockTower_Leaf_0111(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Math_0113(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Step_0114(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Leaf_0115(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer <= 0 || (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
    }

    return NULL;
}

void StageClockTower_Math_0112(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    ClockTowerBossAnchor *anchor = actor->anchor;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    ClockTowerPlayerNode *player = ClockTower_GetPlayerNode();
    Vec3f anchor_rel;
    Vec3f player_rel;
    s32 base_angle;
    s32 angle_diff;
    s32 turn_dir;
    u16 target_angle;
    u16 player_angle;
    f32 norm_target;
    f32 norm_player;
    f32 scale_target;
    f32 scale_player;
    f32 player_dist;
    f32 radius;
    f32 clamped_radius;
    f64 min_radius;
    f64 max_radius;
    f64 jitter;
    f32 sin_part;
    f32 cos_part;

    anchor_rel.x = (f32)((f64)anchor->pos.x - CLOCK_TOWER_ARENA_CENTER_X);
    anchor_rel.y = 0.0f;
    anchor_rel.z = (f32)((f64)anchor->pos.z - CLOCK_TOWER_ARENA_CENTER_Z);

    player_rel.x = (f32)((f64)player->pos.x - CLOCK_TOWER_ARENA_CENTER_X);
    player_rel.y = 0.0f;
    player_rel.z = (f32)((f64)player->pos.z - CLOCK_TOWER_ARENA_CENTER_Z);

    if (Archive_Math_0105(&anchor_rel, &player_rel) < 0x2AAA) {
        base_angle = CoreObj_Math_0112(anchor_rel.x, anchor_rel.z);
        angle_diff = (s16)Archive_Math_0105(&anchor_rel, &player_rel);
        turn_dir = StageClockTower_Math_0202(&anchor_rel, &player_rel);
        target_angle = (u16)(s16)((turn_dir * angle_diff) + base_angle);
    } else {
        base_angle = CoreObj_Math_0112(anchor_rel.x, anchor_rel.z);
        angle_diff = Archive_Math_0105(&anchor_rel, &player_rel);
        turn_dir = StageClockTower_Math_0202(&anchor_rel, &player_rel);
        target_angle = (u16)(s16)((turn_dir * (s16)(angle_diff - 0x2AAA)) + base_angle);
    }

    norm_target = (f32)(((s32)target_angle % 6) - 0x1555) / 10922.0f;
    if (norm_target < 0.0f) {
        norm_target = -norm_target;
    }
    scale_target = (f32)(((f64)norm_target * CLOCK_TOWER_HEX_RATIO) + 1.0);

    player_angle = (u16)CoreObj_Math_0112(player_rel.x, player_rel.z);
    norm_player = (f32)(((s32)player_angle % 6) - 0x1555) / 10922.0f;
    if (norm_player < 0.0f) {
        norm_player = -norm_player;
    }
    scale_player = (f32)(((f64)norm_player * CLOCK_TOWER_HEX_RATIO) + 1.0);

    player_dist = __osSdkHelper_118((player_rel.z * player_rel.z) + (player_rel.x * player_rel.x));
    radius = (player_dist * scale_target) / scale_player;

    jitter = ((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 0.05) + 1.0);
    clamped_radius = (f32)((f64)radius * jitter);

    min_radius = 140.0 * (f64)scale_target;
    max_radius = 210.0 * (f64)scale_target;
    if ((f64)clamped_radius < min_radius) {
        clamped_radius = (f32)min_radius;
    } else if ((f64)clamped_radius > max_radius) {
        clamped_radius = (f32)max_radius;
    }

    sin_part = ((f32)sins(target_angle) / 32767.0f) * clamped_radius;
    motion->target_dir.x = (f32)(((f64)sin_part + CLOCK_TOWER_ARENA_CENTER_X) - (f64)transform->pos.x);
    motion->target_dir.y = (f32)(CLOCK_TOWER_ARENA_CENTER_Y - (f64)transform->pos.y);

    cos_part = ((f32)coss(target_angle) / 32767.0f) * clamped_radius;
    motion->action_timer = 1;
    motion->target_dir.z = (f32)(((f64)cos_part + CLOCK_TOWER_ARENA_CENTER_Z) - (f64)transform->pos.z);

    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageClockTower_Math_0113(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    ClockTowerPlayerNode *player = ClockTower_GetPlayerNode();
    ClockTowerPlayerJoint *joint;
    Vec3f scratch_vec;
    Vec3f target_pos;
    Vec3f delta_vec;
    f32 cone_radius;
    f32 horiz_dist;

    cone_radius = (f32)(((f64)transform->pos.y - CLOCK_TOWER_ARENA_CENTER_Y) / 1.8);
    horiz_dist = StageClockTower_Math_0207(&transform->pos, &scratch_vec);

    joint = player->root_joint->next_joint->next_joint;
    target_pos.x = joint->world_pos.x;
    target_pos.y = joint->world_pos.y;
    target_pos.z = joint->world_pos.z;

    Archive_Leaf_0096(&delta_vec, &target_pos, &transform->pos);
    ClockTower_UpdateAimCone(transform, motion, &delta_vec, horiz_dist, cone_radius);

    motion->action_timer = 1;
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageClockTower_Step_0114(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    Vec3f blended_dir;
    s16 turn_rate = 0x199;

    if ((gWorkMem_0432 & 0x40) != 0) {
        turn_rate = 0x332;
    }

    if (StageClockTower_Math_0142(&motion->current_dir, &motion->target_dir, turn_rate, &blended_dir) != 0) {
        Archive_Leaf_0097(&motion->current_dir, &blended_dir);
        StageClockTower_Math_0149(actor);
        Archive_Math_0176(0x17D, &transform->pos);
        motion->cooldown_timer = 0x0F;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        return;
    }

    Archive_Leaf_0097(&motion->current_dir, &blended_dir);
}

s32 StageClockTower_Leaf_0115(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;

    motion->cooldown_timer--;
    if (motion->cooldown_timer <= 0) {
        motion->action_timer--;
    }

    return 0;
}

void *StageClockTower_Leaf_0116(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Leaf_0117(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Math_0118(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_ACTIVE:
            StageClockTower_Leaf_0119(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (motion->action_timer < 0 || (ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 9);
    }

    return NULL;
}

void StageClockTower_Leaf_0117(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;

    actor->work->motion.action_timer = 0x0A;
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageClockTower_Math_0118(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    ClockTowerBossTransform *transform = actor->transform;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    ClockTowerPlayerNode *player = ClockTower_GetPlayerNode();
    ClockTowerPlayerJoint *joint;
    Vec3f scratch_vec;
    Vec3f target_pos;
    Vec3f delta_vec;
    Vec3f dist_vec;
    f32 cone_radius;
    f32 horiz_dist;
    f32 dist;
    s16 turn_rate;

    cone_radius = (f32)(((f64)transform->pos.y - CLOCK_TOWER_ARENA_CENTER_Y) / 1.8);
    horiz_dist = StageClockTower_Math_0207(&transform->pos, &scratch_vec);

    joint = player->root_joint->next_joint->next_joint;
    target_pos.x = joint->world_pos.x;
    target_pos.y = joint->world_pos.y;
    target_pos.z = joint->world_pos.z;

    Archive_Leaf_0096(&delta_vec, &target_pos, &transform->pos);
    ClockTower_UpdateAimCone(transform, motion, &delta_vec, horiz_dist, cone_radius);

    turn_rate = 0xCC;
    if ((gWorkMem_0432 & 0x40) != 0) {
        turn_rate = 0x198;
    }

    StageClockTower_Math_0142(&motion->current_dir, &motion->target_dir, turn_rate, &scratch_vec);
    Archive_Leaf_0097(&motion->current_dir, &scratch_vec);

    dist = StageClockTower_Math_0207(&transform->pos, &dist_vec);
    ClockTower_StepAltitude(transform, motion, dist);

    if ((gWorkMem_0450 % 3) == 0) {
        StageClockTower_Math_0144(actor);
        if (motion->action_timer == 0x0A) {
            StageClockTower_Leaf_0217(&transform->pos);
        }
        motion->action_timer--;
    }

    if (motion->action_timer == 0) {
        motion->cooldown_timer = 0x0F;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

s32 StageClockTower_Leaf_0119(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;

    motion->cooldown_timer--;
    if (motion->cooldown_timer <= 0) {
        motion->action_timer--;
    }

    return 0;
}

void *StageClockTower_Leaf_0120(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;
    StageClockTowerClockTowerBossMotion *motion = &actor->work->motion;
    s16 depth;
    s16 mode;

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick_count++;
    switch (actor->state_slots[depth].step_index) {
        case CLOCK_TOWER_SUBSTEP_INIT:
            StageClockTower_Leaf_0121(actor);
            break;
        case CLOCK_TOWER_SUBSTEP_AIM:
            StageClockTower_Math_0122(actor, 0, 0, 0);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if ((ClockTower_GetGlobalFlags() & 0x40U) != 0 || sBossStopFlag == 1) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 0);
        return NULL;
    }

    mode = motion->attack_mode;
    if (mode == 2 || mode == 3 || mode == 4) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 2);
        return NULL;
    }

    if (motion->cooldown_timer <= 0) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 0);
    }

    return NULL;
}

void StageClockTower_Leaf_0121(void *node) {
    StageClockTowerClockTowerBossActor *actor = node;

    actor->work->motion.cooldown_timer = 0x3C;
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}
