/* Clock Tower turret beam/projectile logic and moving platform state machines. */

#include "game_api.h"
#include "stages/stage_clock_tower_gamma.h"

#include <string.h>

static const ClockTowerPlatformConfig kClockTowerPlatformConfigs[8] = {
    { -640.0f, 825.0f, 180,   0, 40.0f, 1, 0 },
    { -540.0f, 825.0f,   0,   0,  0.0f, 0, 0 },
    { -570.0f, 837.0f, 180,  60, 60.0f, 1, 0 },
    { -520.0f, 825.0f, 120,   0, 60.0f, 1, 0 },
    { -490.0f, 837.0f, 180, 120, 70.0f, 1, 0 },
    { -450.0f, 825.0f, 240,   0, 80.0f, 1, 0 },
    { -350.0f, 832.0f,  60,  30,  7.6f, 2, 0 },
    { -350.0f, 832.0f,  60,   0,  7.6f, 2, 0 },
};

static void StageClockTower_DispatchPlatformMain(ClockTowerPlatformActor *actor, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_PLAT_MAIN_INIT:
        StageClockTower_Math_0078(actor);
        break;
    case CLOCK_TOWER_PLAT_MAIN_UPDATE:
        StageClockTower_Math_0079(actor);
        break;
    case CLOCK_TOWER_PLAT_MAIN_STATE_2:
        StageClockTower_Leaf_0088(actor);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchPlatformSub(ClockTowerPlatformActor *actor, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_PLAT_SUB_SELECT:
        StageClockTower_Leaf_0080(actor);
        break;
    case CLOCK_TOWER_PLAT_SUB_ORBIT:
        StageClockTower_Math_0081(actor, 0, 0);
        break;
    case CLOCK_TOWER_PLAT_SUB_STATIC:
        StageClockTower_Leaf_0082(actor);
        break;
    case CLOCK_TOWER_PLAT_SUB_SLIDE:
        StageClockTower_Leaf_0083(actor);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchPlatformOrbit(ClockTowerPlatformActor *actor, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_PLAT_ORBIT_STEP_0:
        StageClockTower_Math_0085(actor);
        break;
    case CLOCK_TOWER_PLAT_ORBIT_STEP_1:
        StageClockTower_Leaf_0086(actor);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchPlatformCrush(ClockTowerPlatformActor *actor, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_PLAT_STEP_0:
        StageClockTower_Leaf_0084(actor);
        break;
    case CLOCK_TOWER_PLAT_STEP_1:
        StageClockTower_Math_0085(actor);
        break;
    case CLOCK_TOWER_PLAT_STEP_2:
        StageClockTower_Leaf_0086(actor);
        break;
    case CLOCK_TOWER_PLAT_STEP_3:
        StageClockTower_Leaf_0087(actor);
        break;
    default:
        break;
    }
}

s32 StageClockTower_Leaf_0067(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerTurretWork *work = actor->work;
    ClockTowerHitVolume *beam_box = GfxVfx_Step_0012(actor->body_fig, 2, 0x800);

    if (beam_box == NULL) {
        return 0;
    }
    work->beam_box = beam_box;
    beam_box->attr_flags = (u16)((beam_box->attr_flags & 0xF9FCU) | 0x408U);
    beam_box->offset.y = 73.0f;
    beam_box->offset.x = 0.0f;
    beam_box->offset.z = 0.0f;
    beam_box->radius = 13.0f;
    return 1;
}

s32 StageClockTower_Leaf_0068(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerTurretWork *work = actor->work;
    ClockTowerFigure *fig = actor->body_fig;
    ClockTowerHitVolume *hurtbox = GfxVfx_Step_0008(fig);
    ClockTowerHitShape *shape_primary;
    ClockTowerHitShape *shape_secondary;

    if (hurtbox == NULL) {
        return 0;
    }
    work->hurtbox = hurtbox;
    hurtbox->attr_flags = (u16)((hurtbox->attr_flags & 0xF9FCU) | 0x403U);
    hurtbox->health = 0x0E10;

    shape_primary = GfxVfx_Step_0010(fig, 1);
    if (shape_primary == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(hurtbox, shape_primary, 0x0A);
    shape_primary->rot_x = 0;
    shape_primary->rot_y = 0;
    shape_primary->rot_z = 0;
    shape_primary->offset.x = 0.0f;
    shape_primary->offset.y = 0.0f;
    shape_primary->offset.z = 0.0f;
    shape_primary->radius = 50.0f;
    shape_primary->height = 150.0f;

    shape_secondary = GfxVfx_Step_0010(fig, 1);
    if (shape_secondary == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(hurtbox, shape_secondary, 8);
    shape_secondary->shape_kind = 1;
    shape_secondary->rot_x = 0x4000;
    shape_secondary->rot_y = 0;
    shape_secondary->rot_z = 0;
    shape_secondary->offset.y = 120.0f;
    shape_secondary->offset.z = -10.0f;
    shape_secondary->radius = 20.0f;
    shape_secondary->offset.x = 0.0f;
    shape_secondary->height = 200.0f;
    return 1;
}

s32 StageClockTower_Leaf_0069(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerTurretWork *work = actor->work;
    ClockTowerHitVolume *hurtbox = work->hurtbox;

    work->hit_invuln_timer = (s16)(work->hit_invuln_timer - 1);
    if (work->hit_invuln_timer > 0) {
        hurtbox->active_flags = (u16)(hurtbox->active_flags & 0xFDFFU);
        return 0;
    }

    hurtbox->active_flags = (u16)(hurtbox->active_flags | 0x0200U);
    hurtbox = work->hurtbox;
    work->status_flags &= 0xFFFC3FFFU;

    if (hurtbox->hit_state != 0) {
        GfxVfx_Step_0051(hurtbox);
        hurtbox->health = (s16)(hurtbox->health - hurtbox->damage_taken);
        if (hurtbox->health <= 0) {
            work->status_flags |= CVL_FLAG_HIGH_BIT32;
            hurtbox->active_flags = (u16)(hurtbox->active_flags & 0xFDFFU);
            GfxVfx_Step_0068(actor, 0x10);
            return 0;
        }
        work->status_flags |= 0x0003C000U;
        hurtbox->active_flags = (u16)(hurtbox->active_flags & 0xFDFFU);
        work->hit_invuln_timer = 0x0F;
        if ((gWorkMem_0432 & 0x10U) == 0U) {
            work->stagger_flag = 1;
        }
        return 1;
    }

    return 0;
}

s32 StageClockTower_Math_0070(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerTurretWork *work = actor->work;
    ClockTowerFigure *beam_fig = actor->beam_fig;
    ClockTowerFigure *body_fig = actor->body_fig;
    ClockTowerHitVolume *beam_box;
    StageClockTowerClockTowerRayHitV2 ray_hit;
    Vec3f ray_origin;
    Vec3f ray_dir;
    Vec3f body_pos;
    Vec3f target_pos;
    Vec3f facing_dir;
    Vec3f to_target;
    Vec3f to_target_norm;
    f32 beam_len;
    f32 dx;
    f32 dz;
    f32 target_dist;
    f32 dot_val;
    s16 sin_yaw;
    f64 clamped_dist;

    ray_origin.x = (f32)((((f32)sins(beam_fig->yaw) / 32767.0f) * 7.0) + (f64)beam_fig->pos.x);
    ray_origin.y = beam_fig->pos.y;
    ray_origin.z = (f32)((((f32)coss(beam_fig->yaw) / 32767.0f) * 7.0) + (f64)beam_fig->pos.z);

    ray_dir.x = (f32)((f64)((f32)sins(beam_fig->yaw) / 32767.0f) * 193.0);
    ray_dir.y = 0.0f;
    ray_dir.z = (f32)((f64)((f32)coss(beam_fig->yaw) / 32767.0f) * 193.0);

    if (StageClockTower_Math_0205(&ray_origin, &ray_dir, 3.0f, 2.5f, &ray_hit) != 0) {
        beam_len = (f32)((f64)ray_hit.hit_dist + 7.0);
    } else {
        beam_len = 200.0f;
    }

    beam_fig->scale_z = (f32)(((f64)beam_len / 30.0) * 0.1);
    beam_box = work->beam_box;

    body_pos = body_fig->pos;
    StageClockTower_Math_0209(&body_pos, (s16)body_fig->yaw, &target_pos);
    dz = target_pos.z - body_pos.z;
    dx = target_pos.x - body_pos.x;
    target_dist = __osSdkHelper_118((dz * dz) + (dx * dx));

    sin_yaw = (s16)sins(body_fig->yaw);
    Archive_Leaf_0106(
        &facing_dir,
        (f32)sin_yaw / 32767.0f,
        0.0f,
        (f32)coss(body_fig->yaw) / 32767.0f
    );
    StageClockTower_Math_0207(&body_fig->pos, &to_target);
    if (Archive_Math_0102(&to_target_norm, &to_target) == 0.0f) {
        Archive_Leaf_0097(&to_target_norm, &to_target);
    }

    if (beam_len < target_dist) {
        beam_box->active_flags = (u16)(beam_box->active_flags & 0xF7FFU);
        return 0;
    }
    dot_val = Archive_Leaf_0103(&facing_dir, &to_target_norm);
    if (dot_val < ((f32)coss(0x4000) / 32767.0f)) {
        beam_box->active_flags = (u16)(beam_box->active_flags & 0xF7FFU);
        return 0;
    }

    clamped_dist = (f64)target_dist;
    if (clamped_dist < 7.0) {
        clamped_dist = 7.0;
    }
    beam_box->active_flags = (u16)(beam_box->active_flags | 0x0800U);
    beam_box->offset.z = (f32)(clamped_dist * 10.0);
    return StageClockTower_Leaf_0071(actor);
}

s32 StageClockTower_Leaf_0071(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerHitVolume *beam_box = actor->work->beam_box;

    if ((beam_box->hit_vec.x != 0.0f) || (beam_box->hit_vec.y != 0.0f) || (beam_box->hit_vec.z != 0.0f)) {
        return 1;
    }
    return 0;
}

void StageClockTower_Math_0072(void *actor_ptr) {
    StageClockTowerClockTowerTurretActor *actor = actor_ptr;
    ClockTowerTurretWork *work = actor->work;
    StageClockTowerClockTowerSpawnInfoV3 *spawn_info = actor->spawn_info;
    ClockTowerFigure *body_fig = actor->body_fig;
    ClockTowerHitVolume hit_template;
    Vec3f spawn_pos;
    Vec3f scale_vec;
    void *proj;
    ClockTowerProjectileData *proj_data;
    void *muzzle;
    s16 damage = 0x03E8;
    f32 muzzle_dist;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        damage = 0x01F4;
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        damage = 0x05DC;
    }

    CoreObj_Leaf_0010(&hit_template, (u32)sizeof(hit_template));
    hit_template.attr_flags = (u16)((hit_template.attr_flags & 0xF9FCU) | 0x40BU);
    hit_template.type_flags = 0x4001U;
    hit_template.attack_power = damage;
    hit_template.radius = 24.0f;

    spawn_pos.x = (f32)((((f32)sins(body_fig->yaw) / 32767.0f) * 18.0) + (f64)body_fig->pos.x);
    spawn_pos.y = (f32)((f64)body_fig->pos.y + 12.0);
    spawn_pos.z = (f32)((((f32)coss(body_fig->yaw) / 32767.0f) * 18.0) + (f64)body_fig->pos.z);

    scale_vec.x = 0.0500000007f;
    scale_vec.y = 0.0500000007f;
    scale_vec.z = 0.0500000007f;

    proj = UiSprite_Step_0118(0, 0x0F, 0x0F, &spawn_pos, &hit_template, 0x2000, 1, 0, 0x20000000);
    if (proj == NULL) {
        return;
    }

    UiSprite_Math_0138(proj, &scale_vec, 0x8000);
    if (spawn_info->variant == 3U) {
        UiSprite_Step_0144(proj, -0x80, 0x800);
        UiSprite_Step_0144(proj, (s32)0xFF00FFFFU, 0x400);
    } else {
        UiSprite_Step_0144(proj, -0x80, 0x800);
        UiSprite_Step_0144(proj, (s32)0xFF0000FFU, 0x400);
    }

    if (UiSprite_Step_0103(proj) == 0) {
        UiSprite_Step_0154(proj);
        return;
    }

    proj_data = UiSprite_Step_0162(proj);
    proj_data->start_pos.x = (f32)((((f32)sins(body_fig->yaw) / 32767.0f) * 18.0) + (f64)body_fig->pos.x);
    proj_data->start_pos.y = (f32)((f64)body_fig->pos.y + 12.0);
    proj_data->start_pos.z = (f32)((((f32)coss(body_fig->yaw) / 32767.0f) * 18.0) + (f64)body_fig->pos.z);

    proj_data->velocity.x = (f32)((f64)((f32)sins(body_fig->yaw) / 32767.0f) * 13.3333333333);
    proj_data->velocity.y = 0.0f;
    proj_data->velocity.z = (f32)((f64)((f32)coss(body_fig->yaw) / 32767.0f) * 13.3333333333);
    proj_data->has_pending_hit = 0;
    proj_data->ray_timer = 0;
    proj_data->step_counter = 0;
    proj_data->scale = 0.0f;
    proj_data->variant_kind = (spawn_info->variant == 3U) ? 1 : 0;

    CoreObj_Leaf_0010(&hit_template, (u32)sizeof(hit_template));
    hit_template.attr_flags = (u16)((hit_template.attr_flags & 0xF9FCU) | 0x40BU);
    hit_template.type_flags = 0x4001U;
    hit_template.attack_power = damage;
    hit_template.radius = 38.4000015f;

    if (proj_data->variant_kind == 1) {
        muzzle_dist = (f32)(((f64)(-work->shot_index) * 1.75) + 19.0);
    } else {
        muzzle_dist = (f32)(((f64)(-work->shot_index) * 3.0) + 18.0);
    }

    spawn_pos.x = (((f32)sins(body_fig->yaw) / 32767.0f) * muzzle_dist) + body_fig->pos.x;
    spawn_pos.y = (f32)((f64)body_fig->pos.y + 12.0);
    spawn_pos.z = (((f32)coss(body_fig->yaw) / 32767.0f) * muzzle_dist) + body_fig->pos.z;

    muzzle = UiSprite_Step_0118(0, 0x23, 0x23, &spawn_pos, &hit_template, 0x8000, 1, 0, 0x20000000);
    if (muzzle != NULL) {
        scale_vec.x = 0.119999997f;
        scale_vec.y = 0.119999997f;
        scale_vec.z = 0.119999997f;
        UiSprite_Math_0138(muzzle, &scale_vec, 0x8000);
        if (proj_data->variant_kind == 1) {
            UiSprite_Step_0144(muzzle, -0x80, 0x800);
            UiSprite_Step_0144(muzzle, (s32)0xFF00FFFFU, 0x400);
        } else {
            UiSprite_Step_0144(muzzle, -0x80, 0x800);
            UiSprite_Step_0144(muzzle, (s32)0xFF0000FFU, 0x400);
        }
    }

    UiSprite_Step_0152(proj, StageClockTower_Leaf_0073);
}

void * StageClockTower_Leaf_0073(void *sprite_ptr) {
    ClockTowerProjectileSprite *sprite = sprite_ptr;
    void *proj_data = UiSprite_Step_0162(sprite);

    switch (sprite->state) {
    case CLOCK_TOWER_PROJ_STATE_GROW:
        StageClockTower_Leaf_0074(sprite);
        break;
    case CLOCK_TOWER_PROJ_STATE_FLY:
        StageClockTower_Math_0075(sprite);
        break;
    case CLOCK_TOWER_PROJ_STATE_EXPIRE:
        StageClockTower_Leaf_0076(sprite);
        break;
    default:
        break;
    }
    return proj_data;
}

void StageClockTower_Leaf_0074(void *sprite_ptr) {
    ClockTowerProjectileSprite *sprite = sprite_ptr;
    ClockTowerProjectileData *proj_data = UiSprite_Step_0162(sprite);
    Vec3f scale_vec;

    if (proj_data->variant_kind == 0) {
        proj_data->scale = (f32)((f64)proj_data->scale + 0.01);
        if (0.05 <= (f64)proj_data->scale) {
            proj_data->scale = 0.0500000007f;
            sprite->state = (u8)(sprite->state + 1U);
        }
        scale_vec.x = proj_data->scale;
        scale_vec.y = proj_data->scale;
        scale_vec.z = proj_data->scale;
        UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
        return;
    }
    sprite->state = (u8)(sprite->state + 1U);
}

void StageClockTower_Math_0075(void *sprite_ptr) {
    ClockTowerProjectileSprite *sprite = sprite_ptr;
    ClockTowerProjectileData *proj_data = UiSprite_Step_0162(sprite);
    ClockTowerProjectileHitInfo *hit_info;
    Vec3f cur_pos;
    Vec3f vel_copy;
    Vec3f ray_vec;
    StageClockTowerClockTowerRayHitV2 ray_hit;

    cur_pos.x = proj_data->start_pos.x + (proj_data->velocity.x * (f32)proj_data->step_counter);
    cur_pos.y = proj_data->start_pos.y + (proj_data->velocity.y * (f32)proj_data->step_counter);
    cur_pos.z = proj_data->start_pos.z + (proj_data->velocity.z * (f32)proj_data->step_counter);
    proj_data->step_counter = (s16)(proj_data->step_counter + 1);
    proj_data->ray_timer = (s16)(proj_data->ray_timer + 1);

    hit_info = UiSprite_Step_0163(sprite);
    if (500.0 < ((f64)proj_data->step_counter * 13.3333333333)) {
        UiSprite_Step_0154(sprite);
        UiSprite_Step_0152(sprite, NULL);
        return;
    }
    if (hit_info->hit_detected != 0U) {
        UiSprite_Step_0154(sprite);
        UiSprite_Step_0152(sprite, NULL);
        return;
    }

    if ((proj_data->ray_timer >= proj_data->ray_interval) || (proj_data->variant_kind == 1)) {
        if ((proj_data->has_pending_hit == 1) &&
            ((proj_data->variant_kind == 0) || (proj_data->hit_is_arena_obj == 0))) {
            if (proj_data->variant_kind == 1) {
                ActorCore_Math_0053(
                    0,
                    &proj_data->hit_pos,
                    &proj_data->velocity,
                    &proj_data->hit_normal,
                    4.0f,
                    1.0f,
                    -0x80,
                    (s32)0xFF00FFFFU
                );
            } else {
                ActorCore_Math_0053(
                    0,
                    &proj_data->hit_pos,
                    &proj_data->velocity,
                    &proj_data->hit_normal,
                    4.0f,
                    1.0f,
                    -0x80,
                    (s32)0xFF0000FFU
                );
            }
            UiSprite_Math_0136(sprite, &proj_data->hit_pos, 0x8000);
            proj_data->step_counter = 2;
            sprite->state = (u8)(sprite->state + 1U);
            return;
        }

        proj_data->ray_origin = cur_pos;
        Archive_Leaf_0106(&vel_copy, proj_data->velocity.x, proj_data->velocity.y, proj_data->velocity.z);
        if (proj_data->variant_kind == 0) {
            Archive_Math_0094(&ray_vec, &vel_copy, 200.0f);
        } else {
            Archive_Leaf_0097(&ray_vec, &vel_copy);
        }

        if (StageClockTower_Math_0205(&proj_data->ray_origin, &ray_vec, 0.2f, -0.2f, &ray_hit) != 0) {
            s32 hit_kind = 0;

            proj_data->has_pending_hit = 1;
            proj_data->hit_pos = ray_hit.hit_pos;
            proj_data->hit_normal = ray_hit.hit_normal;
            proj_data->ray_interval = (s16)((f64)ray_hit.hit_dist / 13.3333333333);
            if (ray_hit.hit_obj != NULL) {
                if (Memory_IsInArenaBounds(ray_hit.hit_obj) != 0) {
                    hit_kind = 1;
                } else {
                    hit_kind = 2;
                }
            }
            proj_data->hit_is_arena_obj = (hit_kind == 1) ? 1 : 0;
            if (proj_data->hit_is_arena_obj == 0) {
                proj_data->ray_interval = (s16)(proj_data->ray_interval + 1);
            }
        } else {
            proj_data->has_pending_hit = 0;
            proj_data->ray_interval = 0x10;
        }
        proj_data->ray_timer = 0;
    }

    cur_pos.x = proj_data->start_pos.x + (proj_data->velocity.x * (f32)proj_data->step_counter);
    cur_pos.y = proj_data->start_pos.y + (proj_data->velocity.y * (f32)proj_data->step_counter);
    cur_pos.z = proj_data->start_pos.z + (proj_data->velocity.z * (f32)proj_data->step_counter);
    UiSprite_Math_0136(sprite, &cur_pos, 0x8000);
}

void StageClockTower_Leaf_0076(void *sprite_ptr) {
    ClockTowerProjectileSprite *sprite = sprite_ptr;
    ClockTowerProjectileData *proj_data = UiSprite_Step_0162(sprite);

    proj_data->step_counter = (s16)(proj_data->step_counter - 1);
    if (proj_data->step_counter <= 0) {
        UiSprite_Step_0154(sprite);
        UiSprite_Step_0152(sprite, NULL);
    }
}

void * StageClockTower_Leaf_0077(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    StageClockTowerClockTowerStateSlotV5 *slot;

    actor->state_depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_slots[actor->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);
    StageClockTower_DispatchPlatformMain(actor, slot->state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return actor;
}

void * StageClockTower_Math_0078(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    StageClockTowerClockTowerSpawnInfoV3 *spawn_info = actor->spawn_info;
    ClockTowerPlatformWork *work;
    ClockTowerFigure *fig;
    StageClockTowerClockTowerStateSlotV5 *slot;
    u32 dlist_seg = CVL_SEG06_OFF_023588;
    void *dlist_ptr = NULL;

    if (((gGameState.state_field_2858 & 0x10) != 0) &&
        ((spawn_info->variant == 2U) || (spawn_info->variant == 5U) || (spawn_info->variant == 6U))) {
        actor->destroy_fn(actor);
        return NULL;
    }

    work = &actor->work;
    work->config = &kClockTowerPlatformConfigs[spawn_info->variant];

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->fig = fig;
    if (fig == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, fig);
    fig->dlist_addr = CVL_SEG06_OFF_023588;
    fig->flags = (u16)(fig->flags | 0x0900U);
    fig->asset_handle = gGameState.state_field_2B14;
    memcpy(&fig->env_color, &gGameState.state_field_2B0C, sizeof(fig->env_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
    memcpy(&dlist_ptr, &dlist_seg, sizeof(dlist_seg) < sizeof(dlist_ptr) ? sizeof(dlist_seg) : sizeof(dlist_ptr));
    fig->col_handle = WorldGen_Step_0104(dlist_ptr, gGameState.state_field_2B14, 8);

    work->player_standing = 0;
    if ((gGameState.state_field_2858 & 0x40) != 0) {
        work->cycle_frame = gGameState.state_field_2918 - ((work->config->period - work->config->phase_offset) / 2);
    } else {
        work->cycle_frame = (gGameState.state_field_2918 - work->config->period) + work->config->phase_offset;
    }
    work->crush_timer = 0;
    work->cooldown_timer = 0;
    fig->pos.x = work->config->origin_x;
    fig->pos.y = work->config->origin_y;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);
    StageClockTower_DispatchPlatformMain(actor, slot->state_id);
    return fig;
}

void * StageClockTower_Math_0079(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    ClockTowerFigure *fig = actor->fig;
    ClockTowerPlatformWork *work;
    StageClockTowerClockTowerStateSlotV5 *slot;

    if (WorldGen_Step_0034(actor, &actor->spawn_info->trigger_info) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformMain(actor, slot->state_id);
        return NULL;
    }

    work = &actor->work;
    work->player_standing = StageClockTower_Leaf_0089();
    if (work->player_standing != 0) {
        const u32 *player_flags = NULL;

        memcpy(
            &player_flags,
            &gGameState.state_field_2964,
            sizeof(gGameState.state_field_2964) < sizeof(player_flags) ? sizeof(gGameState.state_field_2964) : sizeof(player_flags)
        );
        if ((*player_flags & 0x0003C000U) == 0U) {
            ClockTowerPlayerMotion *player_motion = NULL;
            void *raw_player_fig = gGameState.state_field_2960;
            ClockTowerFigure *player_fig = raw_player_fig;
            f64 z_pos;

            memcpy(
                &player_motion,
                &gGameState.state_field_2968,
                sizeof(gGameState.state_field_2968) < sizeof(player_motion) ? sizeof(gGameState.state_field_2968) : sizeof(player_motion)
            );
            z_pos = (f64)player_motion->pos_z;
            if ((z_pos < -13.0) && ((f64)player_motion->vel_z < 0.0)) {
                player_fig->pos.z = -13.0f;
                player_motion->pos_z = player_fig->pos.z;
                z_pos = (f64)player_motion->pos_z;
            }
            if ((z_pos > -8.0) && ((f64)player_motion->vel_z > 0.0)) {
                player_fig->pos.z = -8.0f;
                player_motion->pos_z = player_fig->pos.z;
            }
        }
    }

    memcpy(&fig->env_color, &gGameState.state_field_2B0C, sizeof(fig->env_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));

    actor->state_depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_slots[actor->state_depth];
    slot->step_count = (u8)(slot->step_count + 1U);
    StageClockTower_DispatchPlatformSub(actor, slot->state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);
    work->cycle_frame++;
    return fig;
}

void * StageClockTower_Leaf_0080(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    StageClockTowerClockTowerStateSlotV5 *slot;

    switch (actor->work.config->motion_mode) {
    case CLOCK_TOWER_PLAT_MODE_STATIC:
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, CLOCK_TOWER_PLAT_SUB_STATIC);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformSub(actor, slot->state_id);
        break;
    case CLOCK_TOWER_PLAT_MODE_SLIDE:
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, CLOCK_TOWER_PLAT_SUB_SLIDE);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformSub(actor, slot->state_id);
        break;
    case CLOCK_TOWER_PLAT_MODE_ORBIT:
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, CLOCK_TOWER_PLAT_SUB_ORBIT);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformSub(actor, slot->state_id);
        break;
    default:
        break;
    }
    return actor;
}

void * StageClockTower_Math_0081(void *actor_ptr, s32 unused_a, s32 unused_b) {
    ClockTowerPlatformActor *actor = actor_ptr;
    StageClockTowerClockTowerSpawnInfoV3 *spawn_info = actor->spawn_info;
    ClockTowerFigure *fig = actor->fig;
    ClockTowerPlatformWork *work = &actor->work;
    ClockTowerFigure *player_fig = NULL;
    s16 period = work->config->period;
    s16 angle_s16;
    u16 angle_u16;
    f64 dx;

    (void)unused_a;
    (void)unused_b;

    if ((gWorkMem_0432 & 0x40U) != 0U) {
        period = (s16)(period / 2);
    }

    angle_s16 = (s16)((work->cycle_frame << 16) / period);
    angle_u16 = (u16)angle_s16;
    fig->pos.x = (((f32)coss(angle_u16) / 32767.0f) * work->config->amplitude) + work->config->origin_x;
    fig->pos.y = (((f32)sins(angle_u16) / 32767.0f) * work->config->amplitude) + work->config->origin_y;

    if ((spawn_info->variant == 6U) && (angle_s16 <= 0)) {
        work->crush_timer = 6;
    }
    if ((spawn_info->variant == 7U) && ((angle_s16 < -0x3FFF) || (angle_s16 >= 0x4000))) {
        work->crush_timer = 6;
    }

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_fig) ? sizeof(gWorkMem_0460) : sizeof(player_fig));
    dx = (f64)(player_fig->pos.x - fig->pos.x);
    if ((-70.0 < dx) && (dx < 10.0) && (work->player_standing != 0)) {
        int in_active_arc = ((spawn_info->variant == 6U) && (angle_s16 > 0)) ||
            ((spawn_info->variant == 7U) && (angle_s16 >= -0x3FFF) && (angle_s16 < 0x4000));

        if (in_active_arc) {
            StageClockTowerClockTowerStateSlotV5 *slot;

            if (work->crush_timer == 6) {
                CoreObj_Leaf_0047(&actor->state_slots[0], &actor->state_depth, 0);
            }
            actor->state_depth = (s16)(actor->state_depth + 1);
            slot = &actor->state_slots[actor->state_depth];
            slot->step_count = (u8)(slot->step_count + 1U);
            StageClockTower_DispatchPlatformOrbit(actor, slot->state_id);
            actor->state_depth = (s16)(actor->state_depth - 1);
        }
    }
    return actor;
}

void * StageClockTower_Leaf_0082(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    ClockTowerPlatformWork *work = &actor->work;
    ClockTowerFigure *player_fig = NULL;
    f64 dx;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460) < sizeof(player_fig) ? sizeof(gWorkMem_0460) : sizeof(player_fig));
    dx = (f64)(player_fig->pos.x - actor->fig->pos.x);
    if ((-90.0 < dx) && (dx < 10.0) && (work->player_standing != 0)) {
        StageClockTowerClockTowerStateSlotV5 *slot;

        actor->state_depth = (s16)(actor->state_depth + 1);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformCrush(actor, slot->state_id);
        actor->state_depth = (s16)(actor->state_depth - 1);
    }

    if (work->crush_timer <= 0) {
        work->cooldown_timer = 0x0F;
        CoreObj_Leaf_0047(&actor->state_slots[0], &actor->state_depth, 3);
    }
    return actor;
}

void StageClockTower_Leaf_0083(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;
    ClockTowerFigure *fig = actor->fig;
    ClockTowerPlatformWork *work = &actor->work;
    void *raw_player_fig = gGameState.state_field_2960;
    ClockTowerFigure *player_fig = raw_player_fig;
    s16 period = work->config->period;
    s16 phase;
    s16 half_period;
    f32 offset_x;
    f64 dx;

    if ((gGameState.state_field_2858 & 0x40) != 0) {
        period = (s16)(period / 2);
    }

    phase = (s16)(work->cycle_frame % period);
    half_period = (s16)(period / 2);
    if (half_period < phase) {
        offset_x = ((f32)(period - phase) * work->config->amplitude) / (f32)half_period;
    } else {
        offset_x = ((f32)phase * work->config->amplitude) / (f32)half_period;
    }
    fig->pos.x = work->config->origin_x + offset_x;

    dx = (f64)(player_fig->pos.x - fig->pos.x);
    if ((-90.0 < dx) && (dx < 10.0) && (work->player_standing != 0)) {
        StageClockTowerClockTowerStateSlotV5 *slot;

        actor->state_depth = (s16)(actor->state_depth + 1);
        slot = &actor->state_slots[actor->state_depth];
        slot->step_count = (u8)(slot->step_count + 1U);
        StageClockTower_DispatchPlatformCrush(actor, slot->state_id);
        actor->state_depth = (s16)(actor->state_depth - 1);
    }

    if (work->crush_timer <= 0) {
        work->cooldown_timer = 0x0F;
        CoreObj_Leaf_0047(&actor->state_slots[0], &actor->state_depth, 3);
    }
}

void StageClockTower_Leaf_0084(void *actor_ptr) {
    ClockTowerPlatformActor *actor = actor_ptr;

    actor->work.crush_timer = 6;
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}
