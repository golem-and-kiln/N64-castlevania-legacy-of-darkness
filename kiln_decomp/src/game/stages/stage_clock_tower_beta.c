/*
 * Clock Tower turret and guardian enemy AI states, line-of-sight targeting,
 * burst-fire sub-states, explosion VFX, and actor cleanup routines.
 */

#include <string.h>

#include "game_api.h"
#include "stages/stage_clock_tower_beta.h"

#define CLOCK_TOWER_YAW_STEP_SLOW       0x0088
#define CLOCK_TOWER_YAW_STEP_PATROL     0x0111
#define CLOCK_TOWER_YAW_STEP_TRACK      0x0199
#define CLOCK_TOWER_YAW_STEP_FAST       0x0333
#define CLOCK_TOWER_IDLE_YAW            (-0x4000)
#define CLOCK_TOWER_PLAYER_FLAG_MASK    0x0003C000U
#define CLOCK_TOWER_TURRET_PRIM_COLOR   0x707060FFU
#define CLOCK_TOWER_SIGHT_X_LIMIT       (-535.0)
#define CLOCK_TOWER_RAY_FORWARD_DIST    7.0
#define CLOCK_TOWER_RAY_EYE_HEIGHT      5.0
#define CLOCK_TOWER_RAY_MIN_Y           (-0.2f)
#define CLOCK_TOWER_RAY_MAX_Y           0.2f
#define CLOCK_TOWER_BARREL_RECOIL_STEP  3.33333333333
#define CLOCK_TOWER_BARREL_REST_Z       30.0f
#define CLOCK_TOWER_VFX_KIND            0x1A
#define CLOCK_TOWER_VFX_FLAGS           0x20000000
#define CLOCK_TOWER_VFX_SCALE_FLAGS     0x2000
#define CLOCK_TOWER_SFX_FIRE            0x02C0
#define CLOCK_TOWER_SFX_DEATH           0x0196

static f64 ClockTower_RandomUnitUnsigned(s32 max_value) {
    u32 raw_val = (u32)CoreObj_Leaf_0102(max_value);
    return (f64)(f32)raw_val * 0.0001;
}

static s32 ClockTower_ProbeSightline(const StageClockTowerClockTowerModelNode *model,
                                     const Vec3f *target_delta,
                                     ClockTowerRayHit *ray_hit) {
    Vec3f ray_origin;
    Vec3f ray_dir;
    f64 sin_yaw;
    f64 cos_yaw;

    sin_yaw = ((f32)sins((u16)model->rot.y) / 32767.0f) * CLOCK_TOWER_RAY_FORWARD_DIST;
    cos_yaw = ((f32)coss((u16)model->rot.y) / 32767.0f) * CLOCK_TOWER_RAY_FORWARD_DIST;

    ray_origin.x = (f32)(sin_yaw + model->pos.x);
    ray_origin.y = (f32)(model->pos.y + CLOCK_TOWER_RAY_EYE_HEIGHT);
    ray_origin.z = (f32)(cos_yaw + model->pos.z);

    sin_yaw = ((f32)sins((u16)model->rot.y) / 32767.0f) * CLOCK_TOWER_RAY_FORWARD_DIST;
    cos_yaw = ((f32)coss((u16)model->rot.y) / 32767.0f) * CLOCK_TOWER_RAY_FORWARD_DIST;

    ray_dir.x = (f32)(target_delta->x - sin_yaw);
    ray_dir.y = 0.0f;
    ray_dir.z = (f32)(target_delta->z - cos_yaw);

    return StageClockTower_Math_0205(&ray_origin, &ray_dir,
                                     CLOCK_TOWER_RAY_MAX_Y, CLOCK_TOWER_RAY_MIN_Y,
                                     ray_hit);
}

static s32 ClockTower_ClassifyRayHit(const ClockTowerRayHit *ray_hit) {
    if (ray_hit->hit_entity == NULL) {
        return 0;
    }
    if (Memory_IsInArenaBounds(ray_hit->hit_entity) != 0) {
        return 1;
    }
    return 2;
}

static StageClockTowerClockTowerModelNode *ClockTower_GetPlayerModel(void) {
    void *raw_ptr = NULL;
    size_t copy_size = sizeof(raw_ptr) < sizeof(gWorkMem_0460) ? sizeof(raw_ptr) : sizeof(gWorkMem_0460);
    memcpy(&raw_ptr, &gWorkMem_0460, copy_size);
    return raw_ptr;
}

static const u32 *ClockTower_GetPlayerFlagsPtr(void) {
    void *raw_ptr = NULL;
    size_t copy_size = sizeof(raw_ptr) < sizeof(gWorkMem_0461) ? sizeof(raw_ptr) : sizeof(gWorkMem_0461);
    memcpy(&raw_ptr, &gWorkMem_0461, copy_size);
    return raw_ptr;
}

static u32 ClockTower_GetWorkMem0447Flags(void) {
    u32 flags = 0;
    memcpy(&flags, gWorkMem_0447, sizeof(flags));
    return flags;
}

static void ClockTower_StepPrevState(ClockTowerActorNode *actor) {
    void *stack_ptr = actor->state_stack;
    s32 stack_bits = 0;
    size_t copy_size = sizeof(stack_bits) < sizeof(stack_ptr)
                           ? sizeof(stack_bits)
                           : sizeof(stack_ptr);
    memcpy(&stack_bits, &stack_ptr, copy_size);
    CoreObj_Leaf_0043(stack_bits, &actor->state_depth);
}

static const u32 *ClockTower_GetGameStatePlayerFlagsPtr(void) {
    void *raw_ptr = NULL;
    size_t copy_size = sizeof(raw_ptr) < sizeof(gGameState.state_field_2964)
                           ? sizeof(raw_ptr)
                           : sizeof(gGameState.state_field_2964);
    memcpy(&raw_ptr, &gGameState.state_field_2964, copy_size);
    return raw_ptr;
}

void StageClockTower_Math_0050(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    StageClockTowerClockTowerModelNode *model = actor->model;
    Vec3f target_delta;
    ClockTowerRayHit ray_hit;
    s16 desired_yaw;
    f32 yaw_step;

    if (StageClockTower_Math_0070(actor) != 0) {
        if ((ClockTower_GetWorkMem0447Flags() & 0x40U) == 0U) {
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 5);
        }
        return;
    }

    if (work->ai.alert_flag == 1) {
        work->ai.target_yaw = StageClockTower_Math_0200(&model->pos);
        work->ai.turn_speed = (s16)(StageClockTower_Leaf_0201(model->rot.y, work->ai.target_yaw) *
                                    CLOCK_TOWER_YAW_STEP_FAST);
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
        return;
    }

    StageClockTower_Math_0207(&model->pos, &target_delta);
    if (ClockTower_ProbeSightline(model, &target_delta, &ray_hit) == 0) {
        desired_yaw = StageClockTower_Math_0200(&model->pos);
        yaw_step = (f32)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                         CLOCK_TOWER_YAW_STEP_SLOW);
        if ((gWorkMem_0432 & 0x40) != 0) {
            yaw_step *= 2.0f;
        }
        model->rot.y = (s16)((f32)model->rot.y + yaw_step);
        if ((((f32)StageClockTower_Leaf_0201(model->rot.y, desired_yaw) * yaw_step) <= 0.0f) &&
            (StageClockTower_Math_0203(model->rot.y, desired_yaw) > 0.0)) {
            model->rot.y = desired_yaw;
        }
        return;
    }

    work->ai.turn_timer--;
    if (work->ai.turn_timer <= 0) {
        work->ai.turn_timer = (s16)(((ClockTower_RandomUnitUnsigned(10000) * 3.0) + 3.0) * 30.0);
        if ((CoreObj_Leaf_0102(0) & 1) != 0) {
            work->ai.turn_speed = CLOCK_TOWER_YAW_STEP_PATROL;
        } else {
            work->ai.turn_speed = -CLOCK_TOWER_YAW_STEP_PATROL;
        }
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
        }
    }

    if (work->ai.turn_timer >= 31) {
        model->rot.y = (s16)(model->rot.y + work->ai.turn_speed);
    }
}

void StageClockTower_Math_0051(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;
    s16 desired_yaw;

    model->pos.y = (f32)(model->pos.y + 0.5);
    if (params->home_pos.y <= model->pos.y) {
        model->pos.y = params->home_pos.y;
    }

    if (StageClockTower_Math_0070(actor) != 0) {
        if ((ClockTower_GetWorkMem0447Flags() & 0x40U) != 0U) {
            work->ai.turn_timer =
                (s16)(((ClockTower_RandomUnitUnsigned(10000) * 3.0) + 3.0) * 30.0);
            desired_yaw = StageClockTower_Math_0200(&model->pos);
            work->ai.turn_speed = (s16)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                                        CLOCK_TOWER_YAW_STEP_PATROL);
            if ((gWorkMem_0432 & 0x40) != 0) {
                work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
            }
            work->ai.state_timer = 450;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 2);
            return;
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 5);
        return;
    }

    model->rot.y = (s16)(model->rot.y + work->ai.turn_speed);
    if ((StageClockTower_Leaf_0201(model->rot.y, work->ai.target_yaw) * work->ai.turn_speed) <= 0) {
        work->ai.turn_speed = CLOCK_TOWER_YAW_STEP_FAST;
        work->ai.turn_timer = (s16)(((ClockTower_RandomUnitUnsigned(10000) * 2.5) + 0.5) * 30.0);
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
        }
        work->ai.state_timer = 120;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 4);
    }
}

void StageClockTower_Math_0052(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;
    s16 desired_yaw;

    model->pos.y = (f32)(model->pos.y + 0.5);
    if (params->home_pos.y <= model->pos.y) {
        model->pos.y = params->home_pos.y;
    }

    if (StageClockTower_Math_0070(actor) != 0) {
        if ((ClockTower_GetWorkMem0447Flags() & 0x40U) != 0U) {
            work->ai.turn_timer =
                (s16)(((ClockTower_RandomUnitUnsigned(10000) * 3.0) + 3.0) * 30.0);
            desired_yaw = StageClockTower_Math_0200(&model->pos);
            work->ai.turn_speed = (s16)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                                        CLOCK_TOWER_YAW_STEP_PATROL);
            if ((gWorkMem_0432 & 0x40) != 0) {
                work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
            }
            work->ai.state_timer = 450;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 2);
            return;
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 5);
        return;
    }

    work->ai.turn_timer--;
    if (work->ai.turn_timer <= 0) {
        work->ai.turn_speed = (s16)(-work->ai.turn_speed);
        work->ai.turn_timer = (s16)(((ClockTower_RandomUnitUnsigned(10000) * 2.5) + 0.5) * 30.0);
    }

    work->ai.state_timer--;
    if (work->ai.state_timer <= 0) {
        work->ai.turn_timer = (s16)(((ClockTower_RandomUnitUnsigned(10000) * 3.0) + 3.0) * 30.0);
        desired_yaw = StageClockTower_Math_0200(&model->pos);
        work->ai.turn_speed = (s16)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                                    CLOCK_TOWER_YAW_STEP_PATROL);
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
        }
        work->ai.state_timer = 450;
        work->ai.alert_flag = 0;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 2);
        return;
    }

    model->rot.y = (s16)(model->rot.y + work->ai.turn_speed);
}

void *StageClockTower_Math_0053(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;
    StageClockTowerClockTowerModelNode *model = actor->model;
    const u32 *player_flags = ClockTower_GetGameStatePlayerFlagsPtr();
    StageClockTowerClockTowerStateSlot *slot;
    s16 desired_yaw;
    f32 yaw_step;
    f64 min_y;

    if ((*player_flags & CLOCK_TOWER_PLAYER_FLAG_MASK) != 0U) {
        work->ai.state_timer = 60;
        if ((gGameState.state_field_2858 & 0x40) != 0) {
            work->ai.state_timer = (s16)(work->ai.state_timer / 2);
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 6);
        return NULL;
    }

    StageClockTower_Math_0070(actor);
    desired_yaw = StageClockTower_Math_0200(&model->pos);
    yaw_step = (f32)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                     CLOCK_TOWER_YAW_STEP_PATROL);
    if ((gWorkMem_0432 & 0x40) != 0) {
        yaw_step = (f32)(s16)(work->ai.turn_speed * 2);
    }

    model->rot.y = (s16)((f32)model->rot.y + yaw_step);
    if ((((f32)StageClockTower_Leaf_0201(model->rot.y, desired_yaw) * yaw_step) <= 0.0f) &&
        (StageClockTower_Math_0203(model->rot.y, desired_yaw) > 0.0)) {
        model->rot.y = desired_yaw;
    }

    *work->ai.secondary_hitbox &= (u16)0xF7FFU;
    model->pos.y = (f32)(model->pos.y - 0.5);
    min_y = params->home_pos.y - 4.0;
    if ((f64)model->pos.y <= min_y) {
        model->pos.y = (f32)min_y;
    }

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->sub_tick++;
    switch (slot->state_id) {
        case CLOCK_TOWER_BURST_INIT:
            StageClockTower_Leaf_0054(actor);
            break;
        case CLOCK_TOWER_BURST_FIRE:
            StageClockTower_Step_0055(actor);
            break;
        case CLOCK_TOWER_BURST_RECOIL:
            StageClockTower_Leaf_0056(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    if (work->ai.burst_count <= 0) {
        work->ai.state_timer = 60;
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.state_timer = (s16)(work->ai.state_timer / 2);
        }
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 6);
    }
    return NULL;
}

void StageClockTower_Leaf_0054(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;

    work->ai.burst_count = 4;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageClockTower_Step_0055(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;

    if (work->ai.burst_count == 4) {
        Archive_Step_0184(CLOCK_TOWER_SFX_FIRE);
    }
    StageClockTower_Math_0072(actor);
    work->ai.state_timer = 3;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageClockTower_Leaf_0056(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerEnemyWork *work = actor->work;

    model->child->pos.z = (f32)(model->child->pos.z - CLOCK_TOWER_BARREL_RECOIL_STEP);
    work->ai.state_timer--;
    if (work->ai.state_timer <= 0) {
        work->ai.state_timer = 3;
        work->ai.burst_count--;
        model->child->pos.z = CLOCK_TOWER_BARREL_REST_Z;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    }
}

void StageClockTower_Math_0057(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;
    s16 desired_yaw;

    model->pos.y = (f32)(model->pos.y + 0.5);
    if (params->home_pos.y <= model->pos.y) {
        model->pos.y = params->home_pos.y;
    }

    StageClockTower_Math_0070(actor);
    work->ai.state_timer--;
    if (work->ai.state_timer <= 0) {
        desired_yaw = StageClockTower_Math_0200(&model->pos);
        work->ai.turn_speed = (s16)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                                    CLOCK_TOWER_YAW_STEP_PATROL);
        if ((gWorkMem_0432 & 0x40) != 0) {
            work->ai.turn_speed = (s16)(work->ai.turn_speed * 2);
        }
        work->ai.state_timer = 450;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 2);
    }
}

void StageClockTower_Leaf_0058(void *node) {
    ClockTowerActorNode *actor = node;

    actor->callback(actor);
}

void StageClockTower_Leaf_0059(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    StageClockTowerClockTowerModelNode *model = actor->model;
    Vec3f effect_pos;
    Vec3f effect_scale;
    void *effect_obj;

    work->ai.state_timer--;
    if (work->ai.state_timer <= 0) {
        effect_pos.x = model->pos.x;
        effect_pos.y = (f32)(model->pos.y + 8.5);
        effect_pos.z = model->pos.z;
        effect_scale.x = 2.5f;
        effect_scale.y = 2.5f;
        effect_scale.z = 2.5f;
        effect_obj = UiSprite_Step_0113(CLOCK_TOWER_VFX_KIND, CLOCK_TOWER_VFX_KIND,
                                        &effect_pos, CLOCK_TOWER_VFX_FLAGS);
        if (effect_obj != NULL) {
            UiSprite_Math_0138(effect_obj, &effect_scale, CLOCK_TOWER_VFX_SCALE_FLAGS);
        }
        ClockTower_StepPrevState(actor);
        return;
    }

    effect_pos.x = (f32)((((f64)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 8.5) +
                         model->pos.x);
    effect_pos.y = (f32)((((f64)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 8.5) +
                         model->pos.y + 8.5);
    effect_pos.z = (f32)((((f64)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 8.5) +
                         model->pos.z);
    effect_scale.x = 1.0f;
    effect_scale.y = 1.0f;
    effect_scale.z = 1.0f;
    effect_obj = UiSprite_Step_0113(CLOCK_TOWER_VFX_KIND, CLOCK_TOWER_VFX_KIND,
                                    &effect_pos, CLOCK_TOWER_VFX_FLAGS);
    if (effect_obj != NULL) {
        UiSprite_Math_0138(effect_obj, &effect_scale, CLOCK_TOWER_VFX_SCALE_FLAGS);
    }
}

void *StageClockTower_Step_0060(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    StageClockTowerClockTowerModelNode *model = actor->model;
    ClockTowerSpawnParams *params = actor->spawn_params;
    StageClockTowerClockTowerStateSlot *slot;
    u32 prim_color;
    u32 env_color;

    if (WorldGen_Step_0034(actor, &params->home_pos) != 0) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, CLOCK_TOWER_TOP_STATE_CALLBACK);
        slot = &actor->state_stack[actor->state_depth];
        slot->sub_tick++;
        switch (slot->state_id) {
            case CLOCK_TOWER_TOP_STATE_0:
                StageClockTower_Math_0045(actor);
                break;
            case CLOCK_TOWER_TOP_STATE_1:
                StageClockTower_Leaf_0046(actor);
                break;
            case CLOCK_TOWER_TOP_STATE_2:
                StageClockTower_Math_0047(actor);
                break;
            case CLOCK_TOWER_TOP_STATE_CALLBACK:
                StageClockTower_Leaf_0058(actor);
                break;
            case CLOCK_TOWER_TOP_STATE_EXPLODE:
                StageClockTower_Leaf_0059(actor);
                break;
            case CLOCK_TOWER_TOP_STATE_ACTIVE:
                StageClockTower_Step_0060(actor);
                break;
            default:
                break;
        }
        return NULL;
    }

    GfxVfx_Step_0068(actor, 3);
    StageClockTower_Leaf_0069(actor);

    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        work->ai.state_timer = 30;
        Archive_Math_0176(CLOCK_TOWER_SFX_DEATH, &model->pos);
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 4);
        return NULL;
    }

    memcpy(&prim_color, &gGameState.state_field_2B0C, sizeof(prim_color));
    memcpy(&env_color, &gGameState.state_field_007C, sizeof(env_color));
    model->prim_color = prim_color;
    model->env_color = env_color;
    model->child->prim_color = prim_color;
    model->child->env_color = env_color;
    model->prim_color = CLOCK_TOWER_TURRET_PRIM_COLOR;
    model->child->prim_color = CLOCK_TOWER_TURRET_PRIM_COLOR;

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->sub_tick++;
    switch (slot->state_id) {
        case CLOCK_TOWER_TURRET_IDLE:
            StageClockTower_Math_0061(actor);
            break;
        case CLOCK_TOWER_TURRET_TRACK:
            StageClockTower_Math_0062(actor);
            break;
        case CLOCK_TOWER_TURRET_RETURN:
            StageClockTower_Math_0063(actor);
            break;
        case CLOCK_TOWER_TURRET_FIRE:
            StageClockTower_Math_0064(actor);
            break;
        case CLOCK_TOWER_TURRET_COOLDOWN:
            StageClockTower_Leaf_0065(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;
    return NULL;
}

void StageClockTower_Math_0061(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerModelNode *player_model = ClockTower_GetPlayerModel();
    Vec3f target_delta;
    ClockTowerRayHit ray_hit;

    if ((f64)player_model->pos.x < CLOCK_TOWER_SIGHT_X_LIMIT) {
        StageClockTower_Math_0207(&model->pos, &target_delta);
        if (ClockTower_ProbeSightline(model, &target_delta, &ray_hit) == 0) {
            CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
            return;
        }
        if (ClockTower_ClassifyRayHit(&ray_hit) == 1) {
            CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        }
    }
}

void StageClockTower_Math_0062(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerModelNode *player_model = ClockTower_GetPlayerModel();
    Vec3f target_delta;
    ClockTowerRayHit ray_hit;
    s16 desired_yaw;
    f32 yaw_step;

    if (CLOCK_TOWER_SIGHT_X_LIMIT < (f64)player_model->pos.x) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    desired_yaw = StageClockTower_Math_0200(&model->pos);
    yaw_step = (f32)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                     CLOCK_TOWER_YAW_STEP_TRACK);
    model->rot.y = (s16)((f32)model->rot.y + yaw_step);

    if ((((f32)StageClockTower_Leaf_0201(model->rot.y, desired_yaw) * yaw_step) <= 0.0f) &&
        (StageClockTower_Math_0203(model->rot.y, desired_yaw) > 0.0)) {
        if ((f64)StageClockTower_Math_0207(&model->pos, &target_delta) > 200.0) {
            work->ai.state_timer = 30;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 4);
            return;
        }
        if (ClockTower_ProbeSightline(model, &target_delta, &ray_hit) != 0) {
            if (ClockTower_ClassifyRayHit(&ray_hit) != 1) {
                CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
                return;
            }
        }
        model->rot.y = desired_yaw;
        work->ai.burst_count = 10;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
    }
}

void StageClockTower_Math_0063(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerModelNode *player_model = ClockTower_GetPlayerModel();
    Vec3f target_delta;
    ClockTowerRayHit ray_hit;
    f32 yaw_step;

    if ((f64)player_model->pos.x < CLOCK_TOWER_SIGHT_X_LIMIT) {
        StageClockTower_Math_0207(&model->pos, &target_delta);
        if (ClockTower_ProbeSightline(model, &target_delta, &ray_hit) == 0) {
            ClockTower_StepPrevState(actor);
            return;
        }
        if (ClockTower_ClassifyRayHit(&ray_hit) == 1) {
            ClockTower_StepPrevState(actor);
            return;
        }
    }

    yaw_step = (f32)(StageClockTower_Leaf_0201(model->rot.y, CLOCK_TOWER_IDLE_YAW) *
                     CLOCK_TOWER_YAW_STEP_TRACK);
    model->rot.y = (s16)((f32)model->rot.y + yaw_step);
    if ((((f32)StageClockTower_Leaf_0201(model->rot.y, CLOCK_TOWER_IDLE_YAW) * yaw_step) <= 0.0f) &&
        (StageClockTower_Math_0203(model->rot.y, CLOCK_TOWER_IDLE_YAW) > 0.0)) {
        model->rot.y = CLOCK_TOWER_IDLE_YAW;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

void StageClockTower_Math_0064(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;
    StageClockTowerClockTowerModelNode *model = actor->model;
    const u32 *player_flags = ClockTower_GetPlayerFlagsPtr();
    s16 desired_yaw;
    f32 yaw_step;
    f64 min_y;

    if ((*player_flags & CLOCK_TOWER_PLAYER_FLAG_MASK) != 0U) {
        work->ai.state_timer = 60;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    desired_yaw = StageClockTower_Math_0200(&model->pos);
    yaw_step = (f32)(StageClockTower_Leaf_0201(model->rot.y, desired_yaw) *
                     CLOCK_TOWER_YAW_STEP_TRACK);
    model->rot.y = (s16)((f32)model->rot.y + yaw_step);
    if ((((f32)StageClockTower_Leaf_0201(model->rot.y, desired_yaw) * yaw_step) <= 0.0f) &&
        (StageClockTower_Math_0203(model->rot.y, desired_yaw) > 0.0)) {
        model->rot.y = desired_yaw;
    }

    model->pos.y = (f32)(model->pos.y - 0.5);
    min_y = params->home_pos.y - 4.0;
    if ((f64)model->pos.y <= min_y) {
        model->pos.y = (f32)min_y;
    }

    if ((gWorkMem_0450 & 1) == 0) {
        if (work->ai.burst_count == 10) {
            Archive_Step_0184(CLOCK_TOWER_SFX_FIRE);
        }
        StageClockTower_Math_0072(actor);
        work->ai.burst_count--;
        if (work->ai.burst_count <= 0) {
            work->ai.state_timer = 60;
            CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        }
    }
}

s32 StageClockTower_Leaf_0065(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerModelNode *model = actor->model;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;

    model->pos.y = (f32)(model->pos.y + 0.5);
    if (params->home_pos.y <= model->pos.y) {
        model->pos.y = params->home_pos.y;
    }

    work->ai.state_timer--;
    if (work->ai.state_timer <= 0) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 2);
    }
    return 0;
}

s32 StageClockTower_Leaf_0066(void *node) {
    ClockTowerActorNode *actor = node;
    StageClockTowerClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnParams *params = actor->spawn_params;

    if (params->variant_id == 4U) {
        gWorkMem_0481 = 0;
    }
    if (work->primary_hitbox != NULL) {
        Flags_SetHighBit16(work->primary_hitbox);
    }
    if (work->ai.secondary_hitbox != NULL) {
        Flags_SetHighBit16(work->ai.secondary_hitbox);
    }
    GfxVfx_Step_0087(actor);
    work->ai.destroy_callback(actor);
    return 0;
}
