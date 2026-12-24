/* Clock Tower arena hazard controllers, targeting math, respawn states, and projectile logic. */

#include "game_api.h"
#include "stages/stage_clock_tower_zeta.h"

static u32 sClockTowerActiveMask = 0U;
static s16 sClockTowerSfxActive = 0;

static void ClockTower_DispatchMainState(u8 state_id, void *node) {
    switch (state_id) {
        case CLOCK_TOWER_MAIN_STATE_0:
            StageClockTower_Math_0093(node);
            break;
        case CLOCK_TOWER_MAIN_STATE_1:
            StageClockTower_Step_0094(node);
            break;
        case CLOCK_TOWER_MAIN_STATE_CALLBACK:
            StageClockTower_Leaf_0126(node);
            break;
        case CLOCK_TOWER_MAIN_STATE_DESCEND:
            StageClockTower_Step_0127(node);
            break;
        case CLOCK_TOWER_MAIN_STATE_RESPAWN:
            StageClockTower_Step_0131(node);
            break;
        case CLOCK_TOWER_MAIN_STATE_LOCKED:
            StageClockTower_Step_0136(node);
            break;
        default:
            break;
    }
}

static void ClockTower_DispatchWaitSubstate(u8 state_id, void *node) {
    switch (state_id) {
        case CLOCK_TOWER_WAIT_INIT:
            StageClockTower_Leaf_0124(node);
            break;
        case CLOCK_TOWER_WAIT_TICK:
            StageClockTower_Leaf_0125(node);
            break;
        default:
            break;
    }
}

static void ClockTower_DispatchDescendSubstate(u8 state_id, void *node) {
    switch (state_id) {
        case CLOCK_TOWER_DESCEND_CLEANUP:
            StageClockTower_Math_0128(node);
            break;
        case CLOCK_TOWER_DESCEND_MOVE:
            StageClockTower_Math_0129(node);
            break;
        case CLOCK_TOWER_DESCEND_FINISH:
            StageClockTower_Leaf_0130(node);
            break;
        default:
            break;
    }
}

static void ClockTower_DispatchRespawnSubstate(u8 state_id, void *node) {
    switch (state_id) {
        case CLOCK_TOWER_RESPAWN_SETUP:
            StageClockTower_Leaf_0132(node);
            break;
        case CLOCK_TOWER_RESPAWN_DELAY:
            StageClockTower_Leaf_0133(node);
            break;
        case CLOCK_TOWER_RESPAWN_ASCEND:
            StageClockTower_Leaf_0134(node);
            break;
        case CLOCK_TOWER_RESPAWN_FINISH:
            StageClockTower_Leaf_0135(node);
            break;
        default:
            break;
    }
}

static void ClockTower_DispatchProjectileState(u8 state_id, void *node) {
    switch (state_id) {
        case CLOCK_TOWER_PROJ_STATE_0:
            StageClockTower_Leaf_0146(node);
            break;
        case CLOCK_TOWER_PROJ_STATE_1:
            StageClockTower_Math_0147(node);
            break;
        case CLOCK_TOWER_PROJ_STATE_2:
            StageClockTower_Leaf_0148(node);
            break;
        case CLOCK_TOWER_PROJ_STATE_3:
            StageClockTower_Leaf_0151(node);
            break;
        default:
            break;
    }
}

void StageClockTower_Math_0122(void *node, s32 unused_a, s32 unused_b, s32 unused_c) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWorkBody *body = &work->body;
    void *player_raw = NULL;
    StageClockTowerClockTowerFigure *player_fig;
    Vec3f origin_rel;
    Vec3f player_rel;
    Vec3f next_dir;
    f32 hit_buf[10];
    s32 base_angle;
    s32 delta_angle;
    s32 turn_dir;
    s16 half_delta;
    u16 mid_angle;
    f32 sector_ratio;
    f32 mid_scale;
    s16 player_angle;
    f32 player_ratio;
    f32 player_scale;
    f32 dist;
    f64 radius_raw;
    f64 min_radius;
    f64 max_radius;
    f32 clamped_radius;
    s16 turn_step;
    f32 ground_dist;
    f64 target_y_raw;
    f32 target_y;

    (void)unused_a;
    (void)unused_b;
    (void)unused_c;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = player_raw;

    origin_rel.x = (f32)((f64)spawn->origin.x - 371.0);
    origin_rel.y = 0.0f;
    origin_rel.z = (f32)((f64)spawn->origin.z - (-330.0));

    player_rel.x = (f32)((f64)player_fig->pos.x - 371.0);
    player_rel.y = 0.0f;
    player_rel.z = (f32)((f64)player_fig->pos.z - (-330.0));

    base_angle = (s32)CoreObj_Math_0112(origin_rel.x, origin_rel.z);
    delta_angle = Archive_Math_0105(&origin_rel, &player_rel);
    turn_dir = StageClockTower_Math_0202(&origin_rel, &player_rel);
    half_delta = (s16)(delta_angle / 2);
    mid_angle = (u16)((turn_dir * (s32)half_delta) + base_angle);

    sector_ratio = (f32)((s32)(mid_angle % 6U) - 0x1555) / 10922.0f;
    if (sector_ratio < 0.0f) {
        sector_ratio = -sector_ratio;
    }
    mid_scale = (f32)(((f64)sector_ratio * 0.1547005384) + 1.0);

    player_angle = CoreObj_Math_0112(player_rel.x, player_rel.z);
    player_ratio = (f32)((s32)(((u16)player_angle) % 6U) - 0x1555) / 10922.0f;
    if (player_ratio < 0.0f) {
        player_ratio = -player_ratio;
    }

    dist = __osSdkHelper_118((player_rel.z * player_rel.z) + (player_rel.x * player_rel.x));
    player_scale = (f32)(((f64)player_ratio * 0.1547005384) + 1.0);
    radius_raw = (f64)((dist * mid_scale) / player_scale);
    min_radius = 140.0 * (f64)mid_scale;
    if (radius_raw < min_radius) {
        clamped_radius = (f32)min_radius;
    } else {
        max_radius = 210.0 * (f64)mid_scale;
        if (max_radius < radius_raw) {
            clamped_radius = (f32)max_radius;
        } else {
            clamped_radius = (f32)radius_raw;
        }
    }

    body->target_dir.x = (f32)(((f64)(((f32)sins(mid_angle) / 32767.0f) * clamped_radius) + 371.0) - (f64)figure->pos.x);
    body->target_dir.y = (f32)(820.0 - (f64)figure->pos.y);
    body->target_dir.z = (f32)(((f64)(((f32)coss(mid_angle) / 32767.0f) * clamped_radius) + (-330.0)) - (f64)figure->pos.z);

    turn_step = 0x111;
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        turn_step = 0x222;
    }

    StageClockTower_Math_0142(&body->aim_dir, &body->target_dir, turn_step, &next_dir);
    Archive_Leaf_0097(&body->aim_dir, &next_dir);

    ground_dist = StageClockTower_Math_0207(&figure->pos, hit_buf);
    target_y_raw = (f64)(f32)(((((f64)ground_dist - 30.0) * 40.0) / 120.0) + 860.0);
    if (target_y_raw < 860.0) {
        target_y = 860.0f;
    } else if (target_y_raw > 900.0) {
        target_y = 900.0f;
    } else {
        target_y = (f32)target_y_raw;
    }

    if (target_y < figure->pos.y) {
        body->y_step = -0.333333343f;
    } else {
        body->y_step = 0.333333343f;
    }
    figure->pos.y += body->y_step;
    if (((target_y < figure->pos.y) && ((f64)body->y_step > 0.0)) ||
        ((figure->pos.y < target_y) && ((f64)body->y_step < 0.0))) {
        figure->pos.y = target_y;
    }
    body->timer--;
}

void *StageClockTower_Leaf_0123(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->states[depth].step_count++;
    ClockTower_DispatchWaitSubstate(actor->states[depth].state_id, actor);
    actor->state_depth--;
    if (work->body.timer <= 0) {
        CoreObj_Leaf_0044(actor->states, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_0);
    }
    return NULL;
}

void StageClockTower_Leaf_0124(void *node) {
    StageClockTowerClockTowerActor *actor = node;

    actor->work->body.timer = 0x96;
    CoreObj_Leaf_0039(actor->states, &actor->state_depth);
}

s32 StageClockTower_Leaf_0125(void *node) {
    StageClockTowerClockTowerActor *actor = node;

    actor->work->body.timer--;
    return 0;
}

void StageClockTower_Leaf_0126(void *node) {
    StageClockTowerClockTowerActor *actor = node;

    actor->callback(actor);
}

void *StageClockTower_Step_0127(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    s16 depth;

    GfxVfx_Step_0068(actor, 0);
    work->body.effect_flag = 0;
    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->states[depth].step_count++;
    ClockTower_DispatchDescendSubstate(actor->states[depth].state_id, actor);
    actor->state_depth--;
    StageClockTower_Leaf_0140(actor);
    StageClockTower_Math_0210(figure, &work->body.aim_dir, 0);
    return NULL;
}

void StageClockTower_Math_0128(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWorkBody *body = &work->body;

    if (body->beam_sprite != NULL) {
        ClockTowerSpriteData *spr_data = UiSprite_Step_0162(body->beam_sprite);

        spr_data->stop_flag = 1;
        body->beam_sprite = NULL;
    }
    if (Archive_Step_0220(body->sfx_handle) != 0) {
        Archive_Step_0211(body->sfx_handle);
        body->sfx_handle = 0;
    }
    if (sClockTowerSfxActive == 1) {
        Archive_Step_0184(0x83BE);
        sClockTowerSfxActive = 0;
    }
    Archive_Math_0102(&body->target_dir, &body->aim_dir);
    sClockTowerActiveMask |= (1U << spawn->slot_index);
    body->target_dir.y = -2.0f;
    Archive_Math_0176(0x196, &figure->pos);
    CoreObj_Leaf_0039(actor->states, &actor->state_depth);
}

void StageClockTower_Math_0129(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWork *work = actor->work;
    Vec3f next_dir;

    figure->pos.y = (f32)((f64)figure->pos.y - 0.333333333333);
    StageClockTower_Math_0211(&work->body.aim_dir, &work->body.target_dir, 0x44, &next_dir);
    Archive_Leaf_0097(&work->body.aim_dir, &next_dir);
    if ((f64)figure->pos.y <= 720.0) {
        figure->flags |= CVL_FLAG_HIGH_BIT16;
        figure->pos.y = 720.0f;
        CoreObj_Leaf_0039(actor->states, &actor->state_depth);
    }
}

void StageClockTower_Leaf_0130(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) != 0) {
        void *states_ptr = actor->states;
        s32 states_bits = 0;

        memcpy(&states_bits, &states_ptr, sizeof(states_bits) < sizeof(states_ptr) ? sizeof(states_bits) : sizeof(states_ptr));
        CoreObj_Leaf_0046(states_bits, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_CALLBACK);
        return;
    }
    work->status_flags &= 0x7FFFFFFFU;
    actor->states[actor->state_depth - 1].step_count = 0;
    CoreObj_Leaf_0037(actor->states, &actor->state_depth);
}

void *StageClockTower_Step_0131(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWorkBody *body = &work->body;
    s16 depth;

    GfxVfx_Step_0068(actor, 0);
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) != 0) {
        CoreObj_Leaf_0044(actor->states, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_LOCKED);
        actor->states[actor->state_depth].step_count++;
        ClockTower_DispatchMainState(actor->states[actor->state_depth].state_id, actor);
        return NULL;
    }
    StageClockTower_Leaf_0139(actor);
    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        CoreObj_Leaf_0044(actor->states, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_DESCEND);
        actor->states[actor->state_depth].step_count++;
        ClockTower_DispatchMainState(actor->states[actor->state_depth].state_id, actor);
        return NULL;
    }
    memcpy(&figure->color_18, &gGameState.state_field_2B0C, sizeof(figure->color_18));
    memcpy(&figure->color_24, &gGameState.state_field_007C, sizeof(figure->color_24));
    body->effect_flag = 0;
    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->states[depth].step_count++;
    ClockTower_DispatchRespawnSubstate(actor->states[depth].state_id, actor);
    actor->state_depth--;
    StageClockTower_Math_0210(figure, &body->aim_dir, 0);
    return NULL;
}

void StageClockTower_Leaf_0132(void *node) {
    static const s16 kNextModeTable[3] = {
        CLOCK_TOWER_ATTACK_MODE_1,
        CLOCK_TOWER_ATTACK_MODE_2,
        CLOCK_TOWER_ATTACK_MODE_0
    };
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    ClockTowerHitbox *hitbox = work->hitbox;
    ClockTowerWorkBody *body = &work->body;
    f32 rel_x;
    f32 rel_z;

    actor->figure->pos.y = 720.0f;
    body->timer = 0x96;
    if ((gWorkMem_0432 & 0x10U) != 0U) {
        body->timer = (s16)(body->timer * 4);
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        body->timer = (s16)(body->timer / 4);
    }
    body->aim_dir.y = -40.0f;
    body->target_dir.y = -40.0f;
    rel_x = (f32)(371.0 - (f64)spawn->origin.x);
    body->target_dir.x = rel_x;
    body->aim_dir.x = rel_x;
    rel_z = (f32)(-330.0 - (f64)spawn->origin.z);
    body->target_dir.z = rel_z;
    body->aim_dir.z = rel_z;
    body->attack_mode = kNextModeTable[body->attack_mode];
    hitbox->hp = 0xFA0;
    hitbox->flags |= 0x200U;
    CoreObj_Leaf_0039(actor->states, &actor->state_depth);
}

void StageClockTower_Leaf_0133(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerFigure *figure = actor->figure;

    work->body.timer--;
    if (work->body.timer <= 0) {
        figure->flags &= 0x7FFFU;
        CoreObj_Leaf_0039(actor->states, &actor->state_depth);
    }
}

void StageClockTower_Leaf_0134(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    f64 pos_y;

    figure->pos.y = (f32)((f64)figure->pos.y + 0.466666666667);
    pos_y = (f64)figure->pos.y;
    if ((pos_y > 820.0) && (pos_y < 825.0)) {
        actor->work->body.effect_flag = 1;
        pos_y = (f64)figure->pos.y;
    }
    if ((sClockTowerSfxActive == 0) && (pos_y > 762.0) &&
        (((sClockTowerActiveMask & 0x3FU) & ~(1U << spawn->slot_index)) == 0U)) {
        Archive_Step_0184(0x3BE);
        sClockTowerSfxActive = 1;
        pos_y = (f64)figure->pos.y;
    }
    if (pos_y >= 860.0) {
        figure->pos.y = 860.0f;
        CoreObj_Leaf_0039(actor->states, &actor->state_depth);
    }
}

void StageClockTower_Leaf_0135(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    void *states_ptr = actor->states;
    s32 states_bits = 0;

    sClockTowerActiveMask &= ~(1U << actor->spawn_info->slot_index);
    if (sClockTowerSfxActive == 1) {
        sClockTowerSfxActive = 0;
    }
    memcpy(&states_bits, &states_ptr, sizeof(states_bits) < sizeof(states_ptr) ? sizeof(states_bits) : sizeof(states_ptr));
    CoreObj_Leaf_0046(states_bits, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_1);
}

void *StageClockTower_Step_0136(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWorkBody *body = &work->body;

    GfxVfx_Step_0068(actor, 0);
    if (sClockTowerSfxActive == 1) {
        Archive_Step_0184(0x83BE);
        sClockTowerSfxActive = 0;
    }
    if (body->beam_sprite != NULL) {
        ClockTowerSpriteData *spr_data = UiSprite_Step_0162(body->beam_sprite);

        spr_data->stop_flag = 1;
        body->beam_sprite = NULL;
    }
    if (Archive_Step_0220(body->sfx_handle) != 0) {
        Archive_Step_0211(body->sfx_handle);
        body->sfx_handle = 0;
    }
    StageClockTower_Leaf_0139(actor);
    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        CoreObj_Leaf_0044(actor->states, &actor->state_depth, CLOCK_TOWER_MAIN_STATE_DESCEND);
        actor->states[actor->state_depth].step_count++;
        ClockTower_DispatchMainState(actor->states[actor->state_depth].state_id, actor);
        return NULL;
    }
    memcpy(&figure->color_18, &gGameState.state_field_2B0C, sizeof(figure->color_18));
    memcpy(&figure->color_24, &gGameState.state_field_007C, sizeof(figure->color_24));
    StageClockTower_Math_0210(figure, &body->aim_dir, 0);
    return NULL;
}

s32 StageClockTower_Leaf_0137(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    ClockTowerHitbox *hitbox = GfxVfx_Step_0012(actor->figure, 1, 0xA00);

    if (hitbox == NULL) {
        return 0;
    }
    work->hitbox = hitbox;
    hitbox->attr_flags = (u16)((((hitbox->attr_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 3U);
    hitbox->hp = 0xFA0;
    hitbox->active_flag = 1;
    hitbox->rot_x = 0;
    hitbox->rot_y = 0;
    hitbox->rot_z = 0x4000;
    hitbox->offset.x = 0.0f;
    hitbox->offset.y = 0.0f;
    hitbox->offset.z = 0.0f;
    hitbox->radius = 40.0f;
    hitbox->height = 120.0f;
    return 1;
}

void StageClockTower_Leaf_0138(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    ClockTowerHitbox *hitbox = work->hitbox;
    ClockTowerWorkBody *body = &work->body;

    if (body->beam_sprite != NULL) {
        ClockTowerSpriteData *spr_data = UiSprite_Step_0162(body->beam_sprite);

        spr_data->stop_flag = 1;
        body->beam_sprite = NULL;
    }
    sClockTowerActiveMask &= ~(1U << spawn->slot_index);
    if (hitbox != NULL) {
        Flags_SetHighBit16(hitbox);
    }
    if (Archive_Step_0220(body->sfx_handle) != 0) {
        Archive_Step_0211(body->sfx_handle);
        body->sfx_handle = 0;
    }
    if (sClockTowerSfxActive == 1) {
        Archive_Step_0184(0x83BE);
        sClockTowerSfxActive = 0;
    }
    GfxVfx_Step_0087(actor);
    body->cleanup_fn(actor);
}

void StageClockTower_Leaf_0139(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    ClockTowerHitbox *hitbox = work->hitbox;

    work->status_flags &= 0xFFFC3FFFU;
    if (hitbox->hit_flag != 0) {
        GfxVfx_Step_0051(hitbox);
        hitbox->hp = (s16)(hitbox->hp - hitbox->damage);
        if (hitbox->hp <= 0) {
            work->status_flags |= CVL_FLAG_HIGH_BIT32;
            hitbox->flags &= 0xFDFFU;
            GfxVfx_Step_0068(actor, 0x10);
            return;
        }
        work->status_flags |= 0x3C000U;
    }
}

void StageClockTower_Leaf_0140(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    StageClockTowerClockTowerFigure *figure = actor->figure;

    if (((u16)gWorkMem_0421 % 6U) == 0U) {
        Vec3f spawn_pos;
        Vec3f scale;
        void *effect_sprite;

        spawn_pos.x = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 8.5) + (f64)figure->pos.x);
        spawn_pos.y = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 8.5) + (f64)figure->pos.y);
        spawn_pos.z = (f32)((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 8.5) + (f64)figure->pos.z);
        scale.x = 1.0f;
        scale.y = 1.0f;
        scale.z = 1.0f;
        effect_sprite = UiSprite_Step_0113(0x1A, 0x1A, &spawn_pos, 0x20000000);
        if (effect_sprite != NULL) {
            UiSprite_Math_0138(effect_sprite, &scale, 0x2000);
        }
    }
}

s16 StageClockTower_Leaf_0141(void) {
    void *player_raw = NULL;
    StageClockTowerClockTowerFigure *player_fig;
    f64 px;
    f64 pz;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player_fig = player_raw;
    px = (f64)player_fig->pos.x;
    pz = (f64)player_fig->pos.z;

    if ((px < 160.0) || ((px > 580.0) && (pz < -580.0)) || (pz > -80.0)) {
        return CLOCK_TOWER_ZONE_0;
    }
    if ((px >= 420.0) && (px <= 500.0) && (pz >= -340.0) && (pz <= -320.0)) {
        return CLOCK_TOWER_ZONE_2;
    }
    if ((px >= 300.0) && (px <= 420.0) && (pz >= -400.0) && (pz <= -260.0)) {
        f64 dx = px - 371.0;
        f64 dz = pz - (-330.0);

        if ((f64)__osSdkHelper_118((f32)((dx * dx) + (dz * dz))) <= 30.0) {
            return CLOCK_TOWER_ZONE_4;
        }
        return CLOCK_TOWER_ZONE_3;
    }
    return CLOCK_TOWER_ZONE_1;
}

s32 StageClockTower_Math_0142(void *cur_vec, void *dst_vec, s16 step_angle, void *out_vec) {
    Vec3f *cur_dir = cur_vec;
    Vec3f *dst_dir = dst_vec;
    Vec3f flat_cur;
    Vec3f flat_dst;
    Vec3f cross_vec;
    Vec3f axis_vec;
    Vec3f rotated_dst;
    s16 angle;
    s16 abs_angle;

    Archive_Leaf_0106(&flat_cur, cur_dir->x, 0.0f, cur_dir->z);
    Archive_Leaf_0106(&flat_dst, dst_dir->x, 0.0f, dst_dir->z);
    angle = (s16)Archive_Math_0105(&flat_cur, &flat_dst);
    abs_angle = (angle < 0) ? (s16)(-angle) : angle;
    if (abs_angle < 0x2000) {
        return StageClockTower_Math_0211(cur_dir, dst_dir, step_angle, out_vec);
    }
    Archive_Leaf_0104(&cross_vec, &flat_dst, &flat_cur);
    if ((f64)cross_vec.y > 0.0) {
        Archive_Leaf_0106(&axis_vec, 0.0f, 1.0f, 0.0f);
    } else {
        Archive_Leaf_0106(&axis_vec, 0.0f, -1.0f, 0.0f);
    }
    Archive_Math_0111(&rotated_dst, dst_dir, &axis_vec, (s32)angle - 0x1000);
    return StageClockTower_Math_0211(cur_dir, &rotated_dst, step_angle, out_vec);
}

s32 StageClockTower_Math_0143(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    ClockTowerWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV5 *spawn = actor->spawn_info;
    ClockTowerWorkBody *body = &work->body;
    void *target_raw = gGameState.state_field_2960;
    StageClockTowerClockTowerFigure *target_fig = target_raw;
    void *vel_raw = NULL;
    ClockTowerSpriteData *target_vel;
    Vec3f origin_rel;
    Vec3f target_rel;
    f32 dot_val;

    memcpy(&vel_raw, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    target_vel = vel_raw;

    origin_rel.x = (f32)((f64)spawn->origin.x - 371.0);
    origin_rel.y = 0.0f;
    origin_rel.z = (f32)((f64)spawn->origin.z - (-330.0));

    target_rel.x = (f32)((f64)target_fig->pos.x - 371.0);
    target_rel.y = 0.0f;
    target_rel.z = (f32)((f64)target_fig->pos.z - (-330.0));

    dot_val = StageClockTower_Step_0204(&origin_rel, &target_rel);

    switch (body->zone_id) {
        case CLOCK_TOWER_ZONE_1: {
            Vec3f diff_vec;
            Vec3f move_dir;
            u16 thresh_angle;

            diff_vec.x = target_fig->pos.x - spawn->origin.x;
            diff_vec.y = 0.0f;
            diff_vec.z = target_fig->pos.z - spawn->origin.z;
            if ((target_vel->velocity.x != 0.0f) || (target_vel->velocity.z != 0.0f)) {
                move_dir.x = target_vel->velocity.x;
                move_dir.y = 0.0f;
                move_dir.z = target_vel->velocity.z;
            } else {
                move_dir.x = (f32)coss((u16)target_fig->rot.y) / 32767.0f;
                move_dir.y = 0.0f;
                move_dir.z = -((f32)sins((u16)target_fig->rot.y) / 32767.0f);
            }
            (void)diff_vec;
            (void)move_dir;

            switch (body->attack_mode) {
                case CLOCK_TOWER_ATTACK_MODE_1:
                    thresh_angle = ((gGameState.state_field_2858 & 0x10) != 0) ? 0x2000U : 0x2AAAU;
                    if (((f32)coss(thresh_angle) / 32767.0f) < dot_val) {
                        return 1;
                    }
                    return -1;
                case CLOCK_TOWER_ATTACK_MODE_2:
                    thresh_angle = ((gGameState.state_field_2858 & 0x10) != 0) ? 0x2000U : 0x5555U;
                    if (((f32)coss(thresh_angle) / 32767.0f) < dot_val) {
                        return 2;
                    }
                    return -1;
                case CLOCK_TOWER_ATTACK_MODE_0:
                    thresh_angle = ((gGameState.state_field_2858 & 0x10) != 0) ? 0x2000U : 0x2AAAU;
                    if (((f32)coss(thresh_angle) / 32767.0f) <= dot_val) {
                        return 0;
                    }
                    return -1;
                default:
                    return -1;
            }
        }
        case CLOCK_TOWER_ZONE_2:
            if ((spawn->slot_index != 3U) && (spawn->slot_index != 4U)) {
                switch (body->attack_mode) {
                    case CLOCK_TOWER_ATTACK_MODE_1:
                        return 3;
                    case CLOCK_TOWER_ATTACK_MODE_2:
                        return 5;
                    case CLOCK_TOWER_ATTACK_MODE_0:
                        return 0;
                    default:
                        return -1;
                }
            }
            return -1;
        case CLOCK_TOWER_ZONE_3:
        case CLOCK_TOWER_ZONE_4: {
            u16 thresh_angle = ((gGameState.state_field_2858 & 0x10) != 0) ? 0x1800U : 0x2B00U;

            if (((f32)coss(thresh_angle) / 32767.0f) <= dot_val) {
                switch (body->attack_mode) {
                    case CLOCK_TOWER_ATTACK_MODE_1:
                        return 4;
                    case CLOCK_TOWER_ATTACK_MODE_2:
                        return 5;
                    case CLOCK_TOWER_ATTACK_MODE_0:
                        return 0;
                    default:
                        return -1;
                }
            }
            return -1;
        }
        default:
            return -1;
    }
}

void StageClockTower_Math_0144(void *node) {
    StageClockTowerClockTowerActor *actor = node;
    StageClockTowerClockTowerFigure *figure = actor->figure;
    ClockTowerWork *work = actor->work;
    ClockTowerAttackConfig attack_cfg;
    Vec3f offset_vec;
    Vec3f spawn_pos;
    Vec3f scale;
    s16 power = 0x258;
    void *sprite;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        power = 0x12C;
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        power = 0x384;
    }

    CoreObj_Leaf_0010(&attack_cfg, (u32)sizeof(attack_cfg));
    attack_cfg.active_flag = 1;
    attack_cfg.power = power;
    attack_cfg.attr_flags = (u16)(((((attack_cfg.attr_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 3U) | 8U);
    attack_cfg.radius = 15.0f;

    Archive_Math_0094(&offset_vec, &work->body.aim_dir, 28.0f);
    spawn_pos.x = offset_vec.x + figure->pos.x;
    spawn_pos.y = offset_vec.y + figure->pos.y;
    spawn_pos.z = offset_vec.z + figure->pos.z;
    scale.x = 0.0799999982f;
    scale.y = 0.0799999982f;
    scale.z = 0.150000006f;

    sprite = UiSprite_Step_0118(0, 0x2C, 0x2C, &spawn_pos, &attack_cfg, 0x2000, 1, NULL, 0x20000000);
    if (sprite != NULL) {
        ClockTowerSpriteData *spr_data;
        ClockTowerNodeCallback update_fn = StageClockTower_Math_0145;
        void *update_ptr = NULL;

        UiSprite_Math_0138(sprite, &scale, 0x8000);
        UiSprite_Step_0144(sprite, (s32)0xC0000080U, 0x800);
        UiSprite_Step_0144(sprite, (s32)0xC08000FFU, 0x400);
        if (UiSprite_Step_0103(sprite) == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        spr_data = UiSprite_Step_0162(sprite);
        if (spr_data == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        spr_data->spawn_pos.x = offset_vec.x + figure->pos.x;
        spr_data->spawn_pos.y = offset_vec.y + figure->pos.y;
        spr_data->spawn_pos.z = offset_vec.z + figure->pos.z;
        Archive_Math_0094(&spr_data->velocity, &work->body.aim_dir, 6.66666651f);
        spr_data->timer_b = 0;
        spr_data->timer_a = 0;
        spr_data->state_flag = 0;
        CoreMath_Math_0003(UiSprite_Step_0160(sprite), 0, -spr_data->velocity.x, -spr_data->velocity.y, -spr_data->velocity.z);
        memcpy(&update_ptr, &update_fn, sizeof(update_fn));
        UiSprite_Step_0152(sprite, update_ptr);
    }
}

void StageClockTower_Math_0145(void *node) {
    StageClockTowerClockTowerProjectile *proj = node;
    ClockTowerSpriteData *spr_data = UiSprite_Step_0162(proj);

    CoreMath_Math_0003(UiSprite_Step_0160(proj), 0, -spr_data->velocity.x, -spr_data->velocity.y, -spr_data->velocity.z);
    ClockTower_DispatchProjectileState(proj->state, proj);
}

void *StageClockTower_Leaf_0146(void *node) {
    StageClockTowerClockTowerProjectile *proj = node;

    UiSprite_Step_0162(proj);
    proj->state++;
    return NULL;
}
