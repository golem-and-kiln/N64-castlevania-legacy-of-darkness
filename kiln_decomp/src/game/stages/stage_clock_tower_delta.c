/* Clock Tower flame trap emitters and boss movement/state-machine logic. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_clock_tower_delta.h"

static u32 sBossActiveMask = 0;
static s16 sBossPhaseFlag = 0;
static s16 sBossAuxState = 0;
static ClockTowerBoundsDesc sBossBoundsDesc;

static void dispatch_clock_tower_root_state(u8 state_id, void *actor) {
    switch (state_id) {
        case CT_ROOT_STATE_INIT:
            StageClockTower_Math_0093(actor);
            break;
        case CT_ROOT_STATE_ACTIVE:
            StageClockTower_Step_0094(actor);
            break;
        case CT_ROOT_STATE_STEP_2:
            StageClockTower_Leaf_0126(actor);
            break;
        case CT_ROOT_STATE_STEP_3:
            StageClockTower_Step_0127(actor);
            break;
        case CT_ROOT_STATE_STEP_4:
            StageClockTower_Step_0131(actor);
            break;
        case CT_ROOT_STATE_STEP_5:
            StageClockTower_Step_0136(actor);
            break;
        default:
            break;
    }
}

static void dispatch_clock_tower_boss_state(u8 state_id, void *actor) {
    switch (state_id) {
        case CT_BOSS_STATE_0:
            StageClockTower_Math_0095(actor);
            break;
        case CT_BOSS_STATE_1:
            StageClockTower_Math_0098(actor);
            break;
        case CT_BOSS_STATE_2:
            StageClockTower_Math_0100(actor);
            break;
        case CT_BOSS_STATE_3:
            StageClockTower_Leaf_0102(actor);
            break;
        case CT_BOSS_STATE_4:
            StageClockTower_Leaf_0110(actor);
            break;
        case CT_BOSS_STATE_5:
            StageClockTower_Leaf_0116(actor);
            break;
        case CT_BOSS_STATE_6:
            StageClockTower_Leaf_0103(actor);
            break;
        case CT_BOSS_STATE_7:
            StageClockTower_Leaf_0104(actor);
            break;
        case CT_BOSS_STATE_8:
            StageClockTower_Leaf_0111(actor);
            break;
        case CT_BOSS_STATE_9:
            StageClockTower_Leaf_0120(actor);
            break;
        case CT_BOSS_STATE_10:
            StageClockTower_Leaf_0123(actor);
            break;
        default:
            break;
    }
}

static void dispatch_clock_tower_idle_substate(u8 state_id, void *actor) {
    switch (state_id) {
        case CT_IDLE_SUB_INIT:
            StageClockTower_Math_0096(actor);
            break;
        case CT_IDLE_SUB_UPDATE:
            StageClockTower_Math_0097(actor);
            break;
        default:
            break;
    }
}

static void dispatch_clock_tower_chase_substate(u8 state_id, void *actor) {
    switch (state_id) {
        case CT_CHASE_SUB_0:
            StageClockTower_Math_0099(actor);
            break;
        case CT_CHASE_SUB_1:
            StageClockTower_Math_0101(actor);
            break;
        default:
            break;
    }
}

void StageClockTower_Math_0085(void *actor_ptr) {
    ClockTowerTrapActor *actor = actor_ptr;
    ClockTowerModel *model = actor->model;
    Vec3f spawn_pos;
    Vec3f scale;
    void *effect;
    void *player_ctx;

    if (actor->burst_count == 6) {
        spawn_pos.x = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.x);
        spawn_pos.y = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.y);
        spawn_pos.z = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.z + 26.0);
        scale.x = 0.170000002f;
        scale.y = 0.170000002f;
        scale.z = 0.170000002f;
        effect = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
        if (effect != NULL) {
            UiSprite_Math_0138(effect, &scale, 0x8000U);
            UiSprite_Step_0144(effect, CLOCK_TOWER_RGBA(0x40, 0x40, 0x40, 0xFF), 0x800U);
        }

        spawn_pos.x = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.x);
        spawn_pos.y = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.y);
        spawn_pos.z = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 3.0) + (f64)model->pos.z + 26.0);
        scale.x = 0.00999999978f;
        scale.y = 0.00999999978f;
        scale.z = 0.00999999978f;
        effect = UiSprite_Step_0113(0x1A, 0x1A, &spawn_pos, 0x20000000);
        if (effect != NULL) {
            UiSprite_Math_0138(effect, &scale, 0x8000U);
        }
    }

    if (actor->burst_count == 6) {
        player_ctx = NULL;
        memcpy(&player_ctx, &gWorkMem_0490, sizeof(gWorkMem_0490));
        if (PlayerCore_Math_0113(player_ctx, &model->pos, 2.0f) == 1) {
            StageClockTower_Leaf_0217(&model->pos);
        }
    }

    StageClockTower_Math_0090(actor);
    actor->delay_timer = 3;
    actor->burst_count--;
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageClockTower_Leaf_0086(void *actor_ptr) {
    ClockTowerTrapActor *actor = actor_ptr;

    actor->delay_timer--;
    if (actor->delay_timer <= 0) {
        void *state_ptr = actor->state_slots;
        s32 state_bits = 0;
        memcpy(&state_bits, &state_ptr, sizeof(state_bits) < sizeof(state_ptr) ? sizeof(state_bits) : sizeof(state_ptr));
        CoreObj_Leaf_0043(state_bits, &actor->state_depth);
    }
}

void StageClockTower_Leaf_0087(void *actor_ptr) {
    ClockTowerTrapActor *actor = actor_ptr;

    actor->delay_timer--;
    actor->burst_count = 1;
    if (actor->delay_timer <= 0) {
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 0);
    }
}

void StageClockTower_Leaf_0088(void *actor_ptr) {
    ClockTowerTrapActor *actor = actor_ptr;

    actor->callback(actor);
}

s16 StageClockTower_Leaf_0089(void) {
    void *raw_model = NULL;
    ClockTowerModel *player_model;
    f64 pos_x;
    f64 pos_y;
    f64 pos_z;

    memcpy(&raw_model, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_model = raw_model;

    pos_x = (f64)player_model->pos.x;
    if ((pos_x > -650.0) && (pos_x < -320.0)) {
        pos_y = (f64)player_model->pos.y;
        if (pos_y > 800.0) {
            pos_z = (f64)player_model->pos.z;
            if ((pos_z > -21.0) && (pos_z < 0.0)) {
                return 1;
            }
        }
    }
    return 0;
}

void StageClockTower_Math_0090(void *actor_ptr) {
    ClockTowerTrapActor *actor = actor_ptr;
    ClockTowerModel *model = actor->model;
    ClockTowerFlameDesc desc;
    Vec3f spawn_pos;
    Vec3s rot;
    Vec3f scale;
    s16 speed_param = 0x320;
    u16 fwd_angle;
    void *effect;

    if ((gGameState.state_field_2858 & 0x10) != 0) {
        speed_param = 0x190;
    }
    if ((gGameState.state_field_2858 & 0x40) != 0) {
        speed_param = 0x4B0;
    }

    CoreObj_Leaf_0010(&desc, (u32)sizeof(desc));
    desc.flags = (u16)((desc.flags & 0xF9FFU) | 0x400U | 0x8U);
    desc.behavior_id = 0x2001;
    gGameState.state_field_2AEE = 0;
    gGameState.state_field_2AEC = -0x4000;
    desc.speed_param = speed_param;
    desc.pitch_angle = -0x4000;
    gGameState.state_field_2AF0 = 3.0f;
    gGameState.state_field_2AF4 = 4.0f;
    desc.yaw_angle = (s16)(model->rot.y + 0x4000);
    desc.offset_x = 0.0f;
    desc.offset_y = 13.0f;
    desc.max_dist = 250.0f;

    fwd_angle = (u16)(model->rot.y + 0x4000);
    spawn_pos.x = (f32)(((f64)((f32)sins(fwd_angle) / 32767.0f) * 20.0) + (f64)model->pos.x);
    spawn_pos.y = model->pos.y;
    spawn_pos.z = (f32)(((f64)((f32)coss(fwd_angle) / 32767.0f) * 20.0) + (f64)model->pos.z);

    effect = UiSprite_Step_0118(0, 0x2C, 0x2C, &spawn_pos, &desc, 0x4000U, 1, NULL, 0x20000000);
    if (effect != NULL) {
        ClockTowerActorCallback update_fn = StageClockTower_Leaf_0091;
        void *update_ptr = NULL;
        ClockTowerProjectileState *proj;
        u16 back_angle;
        f32 start_x;
        f32 start_y;
        f32 start_z;

        rot.x = 0;
        rot.y = (s16)(model->rot.y + 0x4000);
        rot.z = 0;
        scale.x = 0.0799999982f;
        scale.y = 0.0799999982f;
        scale.z = 0.150000006f;

        UiSprite_Step_0137(effect, &rot, 0x8000U);
        UiSprite_Math_0138(effect, &scale, 0x8000U);
        UiSprite_Step_0144(effect, CLOCK_TOWER_RGBA(0xFF, 0x80, 0x00, 0x80), 0x800U);
        UiSprite_Step_0144(effect, CLOCK_TOWER_RGBA(0xFF, 0x00, 0x00, 0xFF), 0x400U);

        memcpy(&update_ptr, &update_fn, sizeof(update_ptr));
        UiSprite_Step_0152(effect, update_ptr);
        if (UiSprite_Step_0103(effect) == NULL) {
            UiSprite_Step_0154(effect);
            return;
        }

        proj = UiSprite_Step_0162(effect);
        back_angle = (u16)(model->rot.y - 0x4000);
        start_x = (f32)(((f64)((f32)sins(back_angle) / 32767.0f) * 20.0) + (f64)model->pos.x);
        start_y = model->pos.y;
        start_z = (f32)(((f64)((f32)coss(back_angle) / 32767.0f) * 20.0) + (f64)model->pos.z);

        proj->start_pos.x = start_x;
        proj->prev_pos.x = start_x;
        proj->start_pos.y = start_y;
        proj->prev_pos.y = start_y;
        proj->start_pos.z = start_z;
        proj->prev_pos.z = start_z;

        proj->velocity.x = (f32)((f64)((f32)sins(back_angle) / 32767.0f) * 12.6666666667);
        proj->velocity.y = 0.0f;
        proj->velocity.z = (f32)((f64)((f32)coss(back_angle) / 32767.0f) * 12.6666666667);
        proj->tick_count = 0;
        proj->ray_phase = (s16)(actor->burst_count % 3);

        UiSprite_Step_0152(effect, update_ptr);
    }
}

void StageClockTower_Leaf_0091(void *effect) {
    ClockTowerProjectileState *proj = UiSprite_Step_0162(effect);
    ClockTowerEffectInfo *info;
    Vec3f cur_pos;

    proj->tick_count++;
    cur_pos.x = proj->start_pos.x + (proj->velocity.x * (f32)proj->tick_count);
    cur_pos.y = proj->start_pos.y + (proj->velocity.y * (f32)proj->tick_count);
    cur_pos.z = proj->start_pos.z + (proj->velocity.z * (f32)proj->tick_count);

    info = UiSprite_Step_0163(effect);
    if (((f64)proj->tick_count * 12.6666666667) > 500.0) {
        UiSprite_Step_0154(effect);
        UiSprite_Step_0152(effect, NULL);
        return;
    }

    if (info->expired_flag != 0) {
        UiSprite_Step_0154(effect);
        UiSprite_Step_0152(effect, NULL);
        return;
    }

    if (proj->ray_phase == (s16)((gWorkMem_0421 & 0xFFFFU) % 3U)) {
        Vec3f prev_pos = proj->prev_pos;
        Vec3f delta_pos;
        StageClockTowerClockTowerRayHit ray_hit;

        delta_pos.x = cur_pos.x - prev_pos.x;
        delta_pos.y = cur_pos.y - prev_pos.y;
        delta_pos.z = cur_pos.z - prev_pos.z;
        proj->prev_pos = cur_pos;

        GfxRender_Math_0089(&prev_pos, &delta_pos, &ray_hit, 2);
        if (((ray_hit.hit_flags & 0x20000000U) != 0U) && (((f64)cur_pos.z < -30.0) || ((f64)cur_pos.z > 60.0))) {
            Vec3f vel = proj->velocity;
            Vec3f normal = ray_hit.hit_normal;

            cur_pos = ray_hit.hit_pos;
            ActorCore_Math_0053(
                0,
                &cur_pos,
                &vel,
                &normal,
                3.0f,
                1.0f,
                CLOCK_TOWER_RGBA(0xFF, 0x80, 0x00, 0xFF),
                CLOCK_TOWER_RGBA(0x80, 0x00, 0x00, 0xFF)
            );
            UiSprite_Math_0136(effect, &cur_pos, 0x8000U);
            UiSprite_Step_0154(effect);
            UiSprite_Step_0152(effect, NULL);
            return;
        }
    }

    UiSprite_Math_0136(effect, &cur_pos, 0x8000U);
}

void * StageClockTower_Leaf_0092(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    StageClockTowerClockTowerStateSlotV3 *slot;

    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    dispatch_clock_tower_root_state(slot->state, actor);
    actor->state_depth--;
    return NULL;
}

void * StageClockTower_Math_0093(void *actor_ptr) {
    static const s16 kSpawnModeDefaults[6] = { 1, 2, 0, 0, 2, 1 };
    ClockTowerBossActor *actor = actor_ptr;
    StageClockTowerClockTowerSpawnInfoV2 *spawn = actor->spawn_info;
    ClockTowerBossWork *work;
    ClockTowerModel *model;
    ClockTowerBoundsDesc *bounds;
    StageClockTowerClockTowerStateSlotV3 *slot;
    u32 env_color = 0;
    u32 fog_color = 0;
    u32 seg_addr = CVL_SEG06_OFF_0241E0;
    void *seg_ptr = NULL;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 mode_table[6];

    work = CoreObj_Step_0067(actor, 0, 0x58U, 0);
    if (work == NULL) {
        actor->callback(actor);
        return NULL;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) != 0) {
        actor->callback(actor);
        return NULL;
    }

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->callback(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dlist_seg_addr = CVL_SEG06_OFF_0241E0;
    model->flags |= 0x900U;
    model->texture_bank = gGameState.state_field_2B14;
    memcpy(&env_color, &gGameState.state_field_2B0C, sizeof(env_color));
    memcpy(&fog_color, &gGameState.state_field_007C, sizeof(fog_color));
    model->env_color = env_color;
    model->fog_color = fog_color;

    memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr));
    bounds = WorldGen_Step_0104(seg_ptr, gGameState.state_field_2B14, 8);
    sBossBoundsDesc.half_extents.y = (s16)(bounds->half_extents.y * 2);
    sBossBoundsDesc.half_extents.x = (s16)(bounds->half_extents.x * 2);
    sBossBoundsDesc.half_extents.z = (s16)(bounds->half_extents.z * 2);

    model->rot.z = 0;
    model->rot.y = 0;
    model->rot.x = 0;
    model->bounds_desc = &sBossBoundsDesc;
    model->scale.x = 0.150000006f;
    model->scale.y = 0.150000006f;
    model->scale.z = 0.150000006f;
    model->pos.y = 860.0f;

    work->motion.inner_flags = 0;
    dx = (f32)(371.0 - (f64)model->pos.x);
    work->motion.target_offset.x = dx;
    work->motion.cur_offset.x = dx;
    dy = (f32)(820.0 - (f64)model->pos.y);
    work->motion.target_offset.y = dy;
    work->motion.cur_offset.y = dy;
    dz = (f32)(-330.0 - (f64)model->pos.z);
    work->motion.target_offset.z = dz;
    work->motion.cur_offset.z = dz;
    work->motion.extra_48 = 0;
    work->motion.sub_flag = 0;
    work->motion.extra_4C = 0;

    sBossAuxState = 0;
    (void)sBossAuxState;
    memcpy(mode_table, kSpawnModeDefaults, sizeof(mode_table));
    if (spawn->slot_index >= 6U) {
        work->motion.spawn_mode = 0;
    } else {
        work->motion.spawn_mode = mode_table[spawn->slot_index];
    }

    work->motion.saved_callback = actor->callback;
    actor->callback = StageClockTower_Leaf_0138;
    if (StageClockTower_Leaf_0137(actor) == 0) {
        actor->callback(actor);
        return NULL;
    }

    sBossActiveMask &= ~(1U << spawn->slot_index);
    (void)sBossActiveMask;
    GfxVfx_Step_0068(actor, 0);
    actor->flags |= 0x1000U;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);

    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    dispatch_clock_tower_root_state(slot->state, actor);
    return NULL;
}

void * StageClockTower_Step_0094(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerBossWork *work = actor->work;
    ClockTowerModel *model = actor->model;
    StageClockTowerClockTowerStateSlotV3 *slot;
    u32 env_color = 0;
    u32 fog_color = 0;

    GfxVfx_Step_0068(actor, 3);
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) != 0) {
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 5);
        slot = &actor->state_slots[actor->state_depth];
        slot->step++;
        dispatch_clock_tower_root_state(slot->state, actor);
        return NULL;
    }

    StageClockTower_Leaf_0139(actor);
    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 3);
        slot = &actor->state_slots[actor->state_depth];
        slot->step++;
        dispatch_clock_tower_root_state(slot->state, actor);
        return NULL;
    }

    memcpy(&env_color, &gGameState.state_field_2B0C, sizeof(env_color));
    memcpy(&fog_color, &gGameState.state_field_007C, sizeof(fog_color));
    model->env_color = env_color;
    model->fog_color = fog_color;
    work->motion.zone_state = StageClockTower_Leaf_0141();
    work->motion.sub_flag = 0;

    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    dispatch_clock_tower_boss_state(slot->state, actor);
    actor->state_depth--;

    StageClockTower_Math_0210(model, &work->motion.cur_offset, 0);
    return NULL;
}

void StageClockTower_Math_0095(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerBossWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV2 *spawn = actor->spawn_info;
    StageClockTowerClockTowerStateSlotV3 *slot;
    u32 global_flags = 0;

    if (sBossPhaseFlag == 1) {
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 0xA);
        return;
    }

    memcpy(&global_flags, gWorkMem_0447, sizeof(global_flags));
    if (((global_flags & 0x40U) == 0U) && (sBossPhaseFlag == 0)) {
        Vec3f center;
        Vec3f target_offset;
        Vec3f dir_vec;

        center.x = 371.0f;
        center.y = 820.0f;
        center.z = -330.0f;
        target_offset.x = (f32)((f64)spawn->target_pos.x - 371.0);
        target_offset.y = 0.0f;
        target_offset.z = (f32)((f64)spawn->target_pos.z - (-330.0));
        StageClockTower_Math_0207(&center, &dir_vec);

        switch (work->motion.zone_state) {
            case CT_ZONE_1: {
                f32 dot = StageClockTower_Step_0204(&target_offset, &dir_vec);
                if (((f32)coss(0x6000) / 32767.0f) < dot) {
                    CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_1);
                    return;
                }
                break;
            }
            case CT_ZONE_2:
            case CT_ZONE_3:
            case CT_ZONE_4:
                CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_2);
                return;
            default:
                break;
        }
    }

    GfxVfx_Step_0068(actor, 0);
    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    dispatch_clock_tower_idle_substate(slot->state, actor);
    actor->state_depth--;
}

void StageClockTower_Math_0096(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerBossWork *work = actor->work;
    ClockTowerModel *model = actor->model;
    f32 rand_timer;
    f32 min_radius;
    f32 rand_radius;
    f32 radius;
    u16 angle;

    rand_timer = (f32)(u32)CoreObj_Leaf_0102(0x2710);
    work->motion.move_timer = 0;
    work->motion.vertical_timer = (s16)((((f64)rand_timer * 0.0001 * 5.0) + 5.0) * 30.0);
    work->motion.vertical_vel = 0.166666672f;

    min_radius = (f32)(((f64)model->pos.y - 820.0) / 1.8);
    rand_radius = (f32)(u32)CoreObj_Leaf_0102(0x2710);
    radius = (f32)(((f64)rand_radius * 0.0001 * (300.0 - (f64)min_radius)) + (f64)min_radius);
    angle = (u16)((CoreObj_Leaf_0102(0x2000) * 8) - 0x8000);

    work->motion.target_offset.x = ((f32)sins(angle) / 32767.0f) * radius;
    work->motion.target_offset.y = (f32)(820.0 - (f64)model->pos.y);
    work->motion.target_offset.z = ((f32)coss(angle) / 32767.0f) * radius;
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageClockTower_Math_0097(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerBossWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV2 *spawn = actor->spawn_info;
    ClockTowerModel *model = actor->model;

    work->motion.move_timer--;
    if (work->motion.move_timer <= 0) {
        Vec3f next_offset;

        if (StageClockTower_Math_0142(&work->motion.cur_offset, &work->motion.target_offset, 0x66, &next_offset) != 0) {
            f32 min_radius = (f32)(((f64)model->pos.y - 820.0) / 1.8);
            f32 rand_radius = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            f32 radius = (f32)(((f64)rand_radius * 0.0001 * (300.0 - (f64)min_radius)) + (f64)min_radius);
            f32 dx = (f32)((f64)spawn->target_pos.x - 371.0);
            f32 dz = (f32)((f64)spawn->target_pos.z - (-330.0));
            s16 base_angle = CoreObj_Math_0112(dx, dz);
            u16 angle = (u16)((CoreObj_Leaf_0102(0x2000) + base_angle) - 0x1000);

            work->motion.target_offset.x = ((f32)sins(angle) / 32767.0f) * radius;
            work->motion.target_offset.y = (f32)(820.0 - (f64)model->pos.y);
            work->motion.target_offset.z = ((f32)coss(angle) / 32767.0f) * radius;
            work->motion.move_timer = 0x3C;
        } else {
            work->motion.move_timer = 0;
        }
        Archive_Leaf_0097(&work->motion.cur_offset, &next_offset);
    }

    work->motion.vertical_timer--;
    if (work->motion.vertical_timer <= 0) {
        f32 rand_timer;

        if ((f64)model->pos.y <= 870.0) {
            work->motion.vertical_vel = 0.166666672f;
        } else if ((CoreObj_Leaf_0102(0) & 1) != 0) {
            work->motion.vertical_vel = (f32)-0.166666666667;
        } else {
            work->motion.vertical_vel = (f32)0.166666666667;
        }
        rand_timer = (f32)(u32)CoreObj_Leaf_0102(0x2710);
        work->motion.vertical_timer = (s16)((((f64)rand_timer * 0.0001 * 5.0) + 5.0) * 30.0);
    }

    if (work->motion.vertical_timer >= 0x2E) {
        model->pos.y += work->motion.vertical_vel;
        if ((f64)model->pos.y >= 930.0) {
            f32 rand_timer;

            model->pos.y = 930.0f;
            work->motion.vertical_vel = -0.166666672f;
            rand_timer = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            work->motion.vertical_timer = (s16)((((f64)rand_timer * 0.0001 * 5.0) + 5.0) * 30.0);
        }
        if (((f64)model->pos.y <= 870.0) && ((f64)work->motion.vertical_vel < 0.0)) {
            f32 rand_timer;

            model->pos.y = 870.0f;
            work->motion.vertical_vel = 0.166666672f;
            rand_timer = (f32)(u32)CoreObj_Leaf_0102(0x2710);
            work->motion.vertical_timer = (s16)((((f64)rand_timer * 0.0001 * 5.0) + 5.0) * 30.0);
        }
    }
}

s32 StageClockTower_Math_0098(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerBossWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV2 *spawn = actor->spawn_info;
    StageClockTowerClockTowerStateSlotV3 *slot;
    Vec3f center;
    Vec3f target_offset;
    Vec3f dir_vec;
    u32 global_flags = 0;
    s32 action;

    center.x = 371.0f;
    center.y = 820.0f;
    center.z = -330.0f;
    target_offset.x = (f32)((f64)spawn->target_pos.x - 371.0);
    target_offset.y = 0.0f;
    target_offset.z = (f32)((f64)spawn->target_pos.z - (-330.0));
    StageClockTower_Math_0207(&center, &dir_vec);

    memcpy(&global_flags, gWorkMem_0447, sizeof(global_flags));
    if (((global_flags & 0x40U) != 0U) || (sBossPhaseFlag == 1)) {
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 0);
        return 0;
    }

    switch ((u16)work->motion.zone_state) {
        case CT_ZONE_0:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_0);
            return 0;
        case CT_ZONE_1: {
            f32 dot = StageClockTower_Step_0204(&target_offset, &dir_vec);
            if (dot <= ((f32)coss(0x6000) / 32767.0f)) {
                CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_0);
                return 0;
            }
            break;
        }
        case CT_ZONE_2:
        case CT_ZONE_3:
        case CT_ZONE_4:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_2);
            return 0;
        default:
            break;
    }

    action = StageClockTower_Math_0143(actor);
    switch (action) {
        case CT_ACTION_0:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_5);
            return 0;
        case CT_ACTION_1:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_3);
            return 0;
        case CT_ACTION_2:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_4);
            return 0;
        case CT_ACTION_3:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_6);
            return 0;
        case CT_ACTION_4:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_7);
            return 0;
        case CT_ACTION_5:
            CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, CT_BOSS_STATE_8);
            return 0;
        default:
            break;
    }

    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    dispatch_clock_tower_chase_substate(slot->state, actor);
    actor->state_depth--;
    return 0;
}

s32 StageClockTower_Math_0099(void *actor_ptr) {
    ClockTowerBossActor *actor = actor_ptr;
    ClockTowerModel *model = actor->model;
    ClockTowerBossWork *work = actor->work;
    Vec3f next_offset;
    f32 dist_sq;
    f32 target_y;
    s16 turn_rate;

    work->motion.target_offset.x = (f32)(-(371.0 - (f64)model->pos.x));
    work->motion.target_offset.y = (f32)(820.0 - (f64)model->pos.y);
    work->motion.target_offset.z = (f32)(-(-330.0 - (f64)model->pos.z));

    dist_sq = (work->motion.target_offset.x * work->motion.target_offset.x)
        + (work->motion.target_offset.z * work->motion.target_offset.z);
    target_y = (f32)(((((f64)__osSdkHelper_118(dist_sq) - 30.0) * 40.0) / 120.0) + 860.0);
    if ((f64)target_y < 860.0) {
        target_y = 860.0f;
    } else if ((f64)target_y > 900.0) {
        target_y = 900.0f;
    }

    if (target_y < model->pos.y) {
        work->motion.vertical_vel = -0.333333343f;
    } else {
        work->motion.vertical_vel = 0.333333343f;
    }

    turn_rate = 0x111;
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        turn_rate = 0x222;
    }

    StageClockTower_Math_0142(&work->motion.cur_offset, &work->motion.target_offset, turn_rate, &next_offset);
    Archive_Leaf_0097(&work->motion.cur_offset, &next_offset);

    model->pos.y += work->motion.vertical_vel;
    if (((model->pos.y > target_y) && ((f64)work->motion.vertical_vel > 0.0))
        || ((model->pos.y < target_y) && ((f64)work->motion.vertical_vel < 0.0))) {
        model->pos.y = target_y;
    }
    return 0;
}
