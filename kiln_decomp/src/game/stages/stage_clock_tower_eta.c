/* Clock Tower projectile, beam, explosion, and stage prop behaviors. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_clock_tower_eta.h"

static void *stage_clock_tower_dispatch_prop_state(ClockTowerPropObj *prop, u8 state_id) {
    switch (state_id) {
        case CLOCK_TOWER_PROP_INIT:
            return StageClockTower_Step_0163(prop);
        case CLOCK_TOWER_PROP_UPDATE:
            return StageClockTower_Leaf_0164(prop);
        case CLOCK_TOWER_PROP_CLEANUP:
            StageClockTower_Leaf_0169(prop);
            return NULL;
        default:
            return NULL;
    }
}

void StageClockTower_Math_0147(void *spriteObj) {
    ClockTowerSpriteObj *sprite = spriteObj;
    ClockTowerProjectileWork *work;
    ClockTowerHitInfo *hit_info;
    ClockTowerRaycastHit ray_hit;
    Vec3f pos;
    Vec3f unit_dir;
    Vec3f ray_vec;

    work = UiSprite_Step_0162(spriteObj);
    pos.x = work->start_pos.x + (work->velocity.x * (f32)work->step_count);
    pos.y = work->start_pos.y + (work->velocity.y * (f32)work->step_count);
    pos.z = work->start_pos.z + (work->velocity.z * (f32)work->step_count);
    work->step_count++;
    work->check_timer++;
    hit_info = UiSprite_Step_0163(spriteObj);
    if (((f64)work->step_count * 6.66666666667) > 500.0) {
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
        return;
    }
    if (hit_info->hit_flag != 0) {
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
        return;
    }
    if (work->check_timer >= work->impact_steps) {
        if (work->has_hit == 1) {
            ActorCore_Math_0053(
                0,
                &work->hit_pos,
                &work->velocity,
                &work->hit_normal,
                3.0f,
                1.0f,
                CLOCK_TOWER_RGBA(0xFF, 0x80, 0x00, 0xFF),
                CLOCK_TOWER_RGBA(0x80, 0x00, 0x00, 0xFF));
            UiSprite_Math_0136(spriteObj, &work->hit_pos, CVL_FLAG_HIGH_BIT16);
            work->step_count = 2;
            sprite->phase++;
            return;
        }
        work->ray_origin = pos;
        Archive_Leaf_0106(&unit_dir, work->velocity.x, work->velocity.y, work->velocity.z);
        Archive_Math_0094(&ray_vec, &unit_dir, 200.0f);
        if (StageClockTower_Math_0205(&work->ray_origin, &ray_vec, 0.2f, -0.2f, &ray_hit) != 0) {
            work->has_hit = 1;
            work->hit_pos = ray_hit.hit_pos;
            work->hit_normal = ray_hit.normal;
            work->impact_steps = (s16)((f64)ray_hit.distance / 6.66666666667);
        } else {
            work->has_hit = 0;
            work->impact_steps = 0x1E;
        }
        work->check_timer = 0;
    }
    pos.x = work->start_pos.x + (work->velocity.x * (f32)work->step_count);
    pos.y = work->start_pos.y + (work->velocity.y * (f32)work->step_count);
    pos.z = work->start_pos.z + (work->velocity.z * (f32)work->step_count);
    UiSprite_Math_0136(spriteObj, &pos, CVL_FLAG_HIGH_BIT16);
}

void StageClockTower_Leaf_0148(void *spriteObj) {
    ClockTowerProjectileWork *work = UiSprite_Step_0162(spriteObj);

    work->step_count--;
    if (work->step_count <= 0) {
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
    }
}

void StageClockTower_Math_0149(void *actorObj) {
    ClockTowerActorObj *actor = actorObj;
    StageClockTowerClockTowerModelNodeV3 *model = actor->model;
    ClockTowerActorExtra *extra = actor->extra;
    ClockTowerAttackDesc attack_desc;
    ClockTowerProjectileWork *work;
    Vec3f offset;
    Vec3f spawn_pos;
    Vec3f scale;
    void *sprite;
    ClockTowerVoidCallback update_cb;
    void *cb_ptr = NULL;
    s16 damage = 0x3E8;

    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_EASY_BIT) != 0U) {
        damage = 0x1F4;
    }
    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_HARD_BIT) != 0U) {
        damage = 0x5DC;
    }
    CoreObj_Leaf_0010(&attack_desc, sizeof(attack_desc));
    attack_desc.kind_flags = 0x4001;
    attack_desc.damage = damage;
    attack_desc.attr_flags = (u16)((((attack_desc.attr_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 0x0BU);
    attack_desc.size_a = 10.0f;
    attack_desc.size_b = 11.0f;
    Archive_Math_0094(&offset, &extra->aim_dir, 25.0f);
    spawn_pos.x = offset.x + model->pos.x;
    spawn_pos.y = offset.y + model->pos.y;
    spawn_pos.z = offset.z + model->pos.z;
    scale.x = 0.0f;
    scale.y = 0.0f;
    scale.z = 0.2f;
    sprite = UiSprite_Step_0118(
        0, 0x2C, 0x2C, &spawn_pos, &attack_desc, 0x2000U, 1, NULL, 0x20000000);
    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, &scale, CVL_FLAG_HIGH_BIT16);
        UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xC0, 0x90, 0x00, 0xFF), 0x800U);
        UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xFF, 0x00, 0x00, 0xFF), 0x400U);
        if (UiSprite_Step_0103(sprite) == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        work = UiSprite_Step_0162(sprite);
        if (work == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        work->start_pos.x = offset.x + model->pos.x;
        work->start_pos.y = offset.y + model->pos.y;
        work->start_pos.z = offset.z + model->pos.z;
        Archive_Math_0094(&work->velocity, &extra->aim_dir, 4.0f);
        work->has_hit = 0;
        work->check_timer = 0;
        work->step_count = 0;
        work->scale_factor = 0.0f;
        CoreMath_Math_0003(
            UiSprite_Step_0160(sprite),
            0,
            -work->velocity.x,
            -work->velocity.y,
            -work->velocity.z);
        update_cb = StageClockTower_Math_0150;
        memcpy(&cb_ptr, &update_cb, sizeof(cb_ptr));
        UiSprite_Step_0152(sprite, cb_ptr);
    }
}

void StageClockTower_Math_0150(void *spriteObj) {
    ClockTowerSpriteObj *sprite = spriteObj;
    ClockTowerProjectileWork *work = UiSprite_Step_0162(spriteObj);

    CoreMath_Math_0003(
        UiSprite_Step_0160(spriteObj),
        0,
        -work->velocity.x,
        -work->velocity.y,
        -work->velocity.z);
    switch (sprite->phase) {
        case CLOCK_TOWER_BOLT_CHARGE:
            StageClockTower_Leaf_0151(spriteObj);
            break;
        case CLOCK_TOWER_BOLT_FLY:
            StageClockTower_Math_0152(spriteObj, 0, 0, 0);
            break;
        case CLOCK_TOWER_BOLT_DETONATE:
            StageClockTower_Step_0153(spriteObj);
            break;
        default:
            break;
    }
}

void StageClockTower_Leaf_0151(void *spriteObj) {
    ClockTowerSpriteObj *sprite = spriteObj;
    ClockTowerProjectileWork *work = UiSprite_Step_0162(spriteObj);
    Vec3f scale;

    work->scale_factor = (f32)((f64)work->scale_factor + 0.0266666666667);
    if ((f64)work->scale_factor >= 0.3) {
        work->scale_factor = 0.3f;
        sprite->phase++;
    }
    scale.x = work->scale_factor;
    scale.y = work->scale_factor;
    scale.z = 0.2f;
    UiSprite_Math_0138(spriteObj, &scale, CVL_FLAG_HIGH_BIT16);
}

void StageClockTower_Math_0152(void *spriteObj, s32 unused1, s32 unused2, s32 unused3) {
    ClockTowerSpriteObj *sprite = spriteObj;
    ClockTowerProjectileWork *work;
    ClockTowerHitInfo *hit_info;
    ClockTowerRaycastHit ray_hit;
    Vec3f pos;
    Vec3f burst_scale;
    Vec3f unit_dir;
    Vec3f ray_vec;
    void *burst;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    work = UiSprite_Step_0162(spriteObj);
    pos.x = work->start_pos.x + (work->velocity.x * (f32)work->step_count);
    pos.y = work->start_pos.y + (work->velocity.y * (f32)work->step_count);
    pos.z = work->start_pos.z + (work->velocity.z * (f32)work->step_count);
    work->step_count++;
    work->check_timer++;
    hit_info = UiSprite_Step_0163(spriteObj);
    if (((f64)work->step_count * 4.0) > 500.0) {
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
        return;
    }
    if (hit_info->hit_flag != 0) {
        burst_scale.x = 0.02f;
        burst_scale.y = 0.02f;
        burst_scale.z = 0.02f;
        burst = UiSprite_Step_0113(0x1A, 0x1A, &pos, 0x20000000);
        if (burst != NULL) {
            UiSprite_Math_0138(burst, &burst_scale, CVL_FLAG_HIGH_BIT16);
        }
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
        return;
    }
    if (work->check_timer >= work->impact_steps) {
        if (work->has_hit == 1) {
            work->step_count = 5;
            StageClockTower_Math_0154(&work->hit_pos);
            sprite->phase++;
            return;
        }
        work->ray_origin = pos;
        Archive_Leaf_0106(&unit_dir, work->velocity.x, work->velocity.y, work->velocity.z);
        Archive_Math_0094(&ray_vec, &unit_dir, 200.0f);
        if (StageClockTower_Math_0205(&work->ray_origin, &ray_vec, 1.0f, -1.0f, &ray_hit) != 0) {
            work->has_hit = 1;
            work->hit_pos = ray_hit.hit_pos;
            work->hit_normal = ray_hit.normal;
            work->impact_steps = (s16)((f64)ray_hit.distance / 4.0);
        } else {
            work->has_hit = 0;
            work->impact_steps = 0x32;
        }
        work->check_timer = 0;
    }
    pos.x = work->start_pos.x + (work->velocity.x * (f32)work->step_count);
    pos.y = work->start_pos.y + (work->velocity.y * (f32)work->step_count);
    pos.z = work->start_pos.z + (work->velocity.z * (f32)work->step_count);
    UiSprite_Math_0136(spriteObj, &pos, CVL_FLAG_HIGH_BIT16);
}

void StageClockTower_Step_0153(void *spriteObj) {
    ClockTowerProjectileWork *work = UiSprite_Step_0162(spriteObj);

    work->step_count--;
    if (work->step_count <= 0) {
        Archive_Math_0176(0x2C6U, &work->hit_pos);
        StageClockTower_Math_0154(&work->hit_pos);
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
    }
}

void StageClockTower_Math_0154(void *posArg) {
    const Vec3f *origin = posArg;
    ClockTowerAttackDesc attack_desc;
    ClockTowerExplosionWork *explosion;
    StageClockTowerClockTowerModelNodeV3 *ring_model;
    ClockTowerRingWork *ring_work;
    Vec3f spawn_pos;
    Vec3f scale;
    Vec3s rot;
    Vec3f ring_pos;
    Vec3f ring_scale;
    Vec3s ring_rot;
    void *sprite;
    void *ring_sprite;
    ClockTowerPtrCallback cb_fn;
    void *cb_ptr = NULL;
    s16 damage = 0x4B0;

    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_EASY_BIT) != 0U) {
        damage = 0x2BC;
    }
    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_HARD_BIT) != 0U) {
        damage = 0x6A4;
    }
    CoreObj_Leaf_0010(&attack_desc, sizeof(attack_desc));
    attack_desc.kind_flags = 0x4000;
    attack_desc.damage = damage;
    attack_desc.attr_flags = (u16)((((attack_desc.attr_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 0x0BU);
    attack_desc.size_a = 20.0f;
    attack_desc.size_b = 17.0f;
    rot.x = 0x4000;
    rot.y = 0;
    rot.z = 0;
    scale.x = 0.0f;
    scale.y = 0.0f;
    scale.z = 0.0f;
    spawn_pos = *origin;
    sprite = UiSprite_Step_0118(
        0, 0x2B, 0x2B, &spawn_pos, &attack_desc, CVL_FLAG_HIGH_BIT16, 1, NULL, 0x20000000);
    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, &scale, CVL_FLAG_HIGH_BIT16);
        UiSprite_Step_0137(sprite, &rot, CVL_FLAG_HIGH_BIT16);
        UiSprite_Step_0150(sprite, 0x0FU);
        UiSprite_Step_0151(sprite, 0x800, 0x80U);
        UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xB0, 0x78, 0x00, 0xFF), 0x800U);
        UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xF0, 0x10, 0x00, 0xFF), 0x400U);
        if (UiSprite_Step_0103(sprite) == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        explosion = UiSprite_Step_0162(sprite);
        if (explosion == NULL) {
            UiSprite_Step_0154(sprite);
            return;
        }
        Archive_Leaf_0097(&explosion->base_pos, posArg);
        explosion->progress = 0.0f;
        ring_pos.x = origin->x;
        ring_pos.y = (f32)((f64)origin->y + 2.0);
        ring_pos.z = origin->z;
        ring_scale.x = 0.0f;
        ring_scale.y = 0.0f;
        ring_scale.z = 0.0f;
        ring_rot.x = 0x4000;
        ring_rot.y = 0;
        ring_rot.z = 0;
        ring_sprite = UiSprite_Step_0113(0x22, 0x22, &ring_pos, 0x20800000);
        if (ring_sprite != NULL) {
            ring_model = UiSprite_Step_0160(ring_sprite);
            ring_model->flags &= 0xFF9FU;
            UiSprite_Math_0138(ring_sprite, &ring_scale, CVL_FLAG_HIGH_BIT16);
            UiSprite_Step_0137(ring_sprite, &ring_rot, CVL_FLAG_HIGH_BIT16);
            UiSprite_Step_0144(ring_sprite, CLOCK_TOWER_RGBA(0xC0, 0x30, 0x00, 0xFF), 0x800U);
            UiSprite_Step_0144(ring_sprite, CLOCK_TOWER_RGBA(0xF0, 0x10, 0x00, 0xFF), 0x400U);
            ring_work = UiSprite_Step_0162(ring_sprite);
            ring_work->scale = 0.0f;
            cb_fn = StageClockTower_Leaf_0158;
            memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr));
            UiSprite_Step_0152(ring_sprite, cb_ptr);
        }
        cb_fn = StageClockTower_Leaf_0155;
        memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr));
        UiSprite_Step_0152(sprite, cb_ptr);
    }
}

void *StageClockTower_Leaf_0155(void *spriteObj) {
    ClockTowerSpriteObj *sprite = spriteObj;

    UiSprite_Step_0162(spriteObj);
    switch (sprite->phase) {
        case CLOCK_TOWER_EXPLOSION_EXPAND:
            return StageClockTower_Leaf_0156(spriteObj);
        case CLOCK_TOWER_EXPLOSION_FINISH:
            StageClockTower_Leaf_0157(spriteObj);
            return NULL;
        default:
            return NULL;
    }
}

void *StageClockTower_Leaf_0156(void *spriteObj) {
    ClockTowerSpriteObj *sprite = spriteObj;
    ClockTowerExplosionWork *explosion = UiSprite_Step_0162(spriteObj);
    Vec3f pos;
    Vec3f scale;

    explosion->progress = (f32)((f64)explosion->progress + 0.0466666666667);
    if ((f64)explosion->progress >= 1.0) {
        explosion->progress = 1.0f;
        sprite->phase++;
    }
    scale.x = explosion->progress;
    scale.y = explosion->progress;
    scale.z = (f32)((f64)explosion->progress * 0.7);
    pos.x = explosion->base_pos.x;
    pos.y = (f32)((f64)explosion->base_pos.y + ((18.0 * (f64)explosion->progress) / 1.0));
    pos.z = explosion->base_pos.z;
    UiSprite_Math_0136(spriteObj, &pos, CVL_FLAG_HIGH_BIT16);
    return UiSprite_Math_0138(spriteObj, &scale, CVL_FLAG_HIGH_BIT16);
}

u32 StageClockTower_Leaf_0157(void *spriteObj) {
    UiSprite_Step_0162(spriteObj);
    UiSprite_Step_0153(spriteObj);
    return UiSprite_Step_0152(spriteObj, NULL);
}

void *StageClockTower_Leaf_0158(void *spriteObj) {
    ClockTowerRingWork *ring_work = UiSprite_Step_0162(spriteObj);
    Vec3f scale;

    ring_work->scale = (f32)((f64)ring_work->scale + 0.0333333333333);
    if ((f64)ring_work->scale >= 0.6) {
        ring_work->scale = 0.6f;
        UiSprite_Step_0153(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
    }
    scale.x = ring_work->scale;
    scale.y = ring_work->scale;
    scale.z = ring_work->scale;
    return UiSprite_Math_0138(spriteObj, &scale, CVL_FLAG_HIGH_BIT16);
}

void StageClockTower_Math_0159(void *actorObj) {
    ClockTowerActorObj *actor = actorObj;
    ClockTowerActorExtra *extra = actor->extra;
    StageClockTowerClockTowerModelNodeV3 *model = actor->model;
    ClockTowerAttackDesc attack_desc;
    ClockTowerBeamConfig beam_cfg;
    ClockTowerBeamWork *beam;
    StageClockTowerClockTowerModelNodeV3 *beam_model;
    Vec3f spawn_pos;
    Vec3f scale;
    void *sprite;
    ClockTowerVoidCallback update_cb;
    void *cb_ptr = NULL;
    s16 damage = 0x3E8;

    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_EASY_BIT) != 0U) {
        damage = 0x1F4;
    }
    if ((gWorkMem_0432 & CLOCK_TOWER_DIFF_HARD_BIT) != 0U) {
        damage = 0x5DC;
    }
    CoreObj_Leaf_0010(&attack_desc, sizeof(attack_desc));
    attack_desc.kind_flags = 1;
    attack_desc.damage = damage;
    attack_desc.attr_flags = (u16)((((attack_desc.attr_flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 0x0BU);
    attack_desc.size_b = 50.0f;
    attack_desc.size_c = 19.0f;
    spawn_pos = model->pos;
    scale.x = 0.0f;
    scale.y = 0.0f;
    scale.z = 0.0f;
    memcpy(&beam_cfg, gStaticData_0317, sizeof(beam_cfg));
    beam_cfg.flags = (beam_cfg.flags & ~0x0000000AU) | 0x00000800U;
    sprite = UiSprite_Step_0115(0, 0x0E, &spawn_pos, NULL, &beam_cfg, 0x20000000);
    extra->beam_sprite = sprite;
    if (sprite != NULL) {
        UiSprite_Math_0120(sprite, &attack_desc, 0x4000U, 1);
    }
    UiSprite_Math_0138(sprite, &scale, CVL_FLAG_HIGH_BIT16);
    UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xFF, 0x00, 0x00, 0x50), 0x800U);
    UiSprite_Step_0144(sprite, CLOCK_TOWER_RGBA(0xFF, 0x00, 0x00, 0x50), 0x400U);
    if (UiSprite_Step_0103(sprite) == NULL) {
        extra->beam_sprite = NULL;
        UiSprite_Step_0154(sprite);
        return;
    }
    beam = UiSprite_Step_0162(sprite);
    if (beam == NULL) {
        extra->beam_sprite = NULL;
        UiSprite_Step_0154(sprite);
        return;
    }
    beam->origin = model->pos;
    beam->hit_pos.x = model->pos.x;
    beam->hit_pos.y = model->pos.x;
    beam->hit_pos.z = model->pos.z;
    beam->stop_flag = 0;
    beam->prev_hit_pos.x = 0.0f;
    beam->prev_hit_pos.y = 0.0f;
    beam->prev_hit_pos.z = 0.0f;
    Archive_Math_0094(&beam->dir, &extra->aim_dir, 1.0f);
    beam_model = UiSprite_Step_0160(sprite);
    StageClockTower_Math_0212(beam_model, &beam->dir, 0);
    beam_model->flags |= 0x80U;
    update_cb = StageClockTower_Math_0160;
    memcpy(&cb_ptr, &update_cb, sizeof(cb_ptr));
    UiSprite_Step_0152(sprite, cb_ptr);
}

void StageClockTower_Math_0160(void *spriteObj) {
    ClockTowerBeamWork *beam = UiSprite_Step_0162(spriteObj);
    StageClockTowerClockTowerModelNodeV3 *beam_model;
    ClockTowerRaycastHit ray_hit;
    Vec3f ray_start;
    Vec3f ray_dir;
    Vec3f scale;
    f32 beam_len;

    if (beam->stop_flag == 1) {
        UiSprite_Step_0154(spriteObj);
        UiSprite_Step_0152(spriteObj, NULL);
        return;
    }
    beam_model = UiSprite_Step_0160(spriteObj);
    StageClockTower_Math_0212(beam_model, &beam->dir, 0);
    ray_start.x = (f32)((f64)beam->origin.x + (5.0 * (f64)beam->dir.x));
    ray_start.y = (f32)((f64)beam->origin.y + (5.0 * (f64)beam->dir.y));
    ray_start.z = (f32)((f64)beam->origin.z + (5.0 * (f64)beam->dir.z));
    Archive_Math_0094(&ray_dir, &beam->dir, 295.0f);
    if (StageClockTower_Math_0205(&ray_start, &ray_dir, 0.2f, -0.2f, &ray_hit) != 0) {
        beam_len = (f32)(((f64)ray_hit.distance / 1.8) * 0.1);
        beam->hit_pos = ray_hit.hit_pos;
        if ((gWorkMem_0421 % 3U) == 0U) {
            if (((f64)beam->prev_hit_pos.x == 0.0) &&
                ((f64)beam->prev_hit_pos.y == 0.0) &&
                ((f64)beam->prev_hit_pos.z == 0.0)) {
                Archive_Leaf_0097(&beam->prev_hit_pos, &ray_hit.hit_pos);
            }
            StageClockTower_Math_0161(&ray_hit.hit_pos, &beam->prev_hit_pos, &ray_hit.normal);
            Archive_Leaf_0097(&beam->prev_hit_pos, &ray_hit.hit_pos);
        }
    } else {
        beam_len = 16.666666f;
    }
    scale.x = 0.01f;
    scale.y = beam_len;
    scale.z = 0.01f;
    UiSprite_Math_0138(spriteObj, &scale, CVL_FLAG_HIGH_BIT16);
    UiSprite_Math_0136(spriteObj, &beam->origin, CVL_FLAG_HIGH_BIT16);
}

void StageClockTower_Math_0161(void *curPosArg, void *prevPosArg, void *normalArg) {
    const Vec3f *cur_pos = curPosArg;
    StageClockTowerClockTowerModelNodeV3 *decal_model;
    Vec3f delta;
    Vec3f projected;
    Vec3f decal_pos;
    Vec3f decal_scale;
    Vec3f smoke_pos;
    Vec3f smoke_scale;
    Vec3f out_pos;
    Vec3f out_scale;
    Vec3s out_rot;
    void *decal;
    void *smoke;
    f32 proj_len;

    Archive_Leaf_0096(&delta, curPosArg, prevPosArg);
    if (Archive_Math_0093(&delta) != 0.0f) {
        Archive_Math_0112(&projected, &delta, normalArg);
        Archive_Leaf_0099(&projected, &projected, 0.5f);
        Archive_Leaf_0096(&decal_pos, curPosArg, &projected);
    } else {
        Archive_Leaf_0097(&decal_pos, curPosArg);
        Archive_Leaf_0106(&projected, 0.0f, 0.0f, 0.0f);
    }
    decal = UiSprite_Step_0113(0x20, 0x20, &decal_pos, 0x20000000);
    if (decal != NULL) {
        decal_scale.x = 0.04f;
        decal_scale.y = 0.04f;
        proj_len = Archive_Math_0093(&projected);
        decal_scale.z = (f32)(((f64)proj_len * 0.03) + 0.04);
        UiSprite_Step_0150(decal, 0x1EU);
        UiSprite_Step_0147(decal, 0x0FU);
        UiSprite_Step_0144(decal, CLOCK_TOWER_RGBA(0x20, 0x10, 0x00, 0x40), 0x800U);
        UiSprite_Step_0144(decal, CLOCK_TOWER_RGBA(0x00, 0x00, 0x00, 0xFF), 0x400U);
        decal_model = UiSprite_Step_0160(decal);
        Archive_Leaf_0097(&decal_model->scale, &decal_scale);
        Archive_Leaf_0097(&decal_model->pos, &decal_pos);
        if ((f64)proj_len == 0.0) {
            StageClockTower_Math_0212(decal_model, normalArg, 0);
        } else {
            StageClockTower_Math_0213(decal_model, normalArg, &projected);
        }
        decal_model->flags |= 0x80U;
        StageClockTower_Math_0214(&decal_model->matrix, &out_pos, &out_rot, &out_scale);
        decal_model->rot = out_rot;
        smoke_pos.x = (f32)((f64)cur_pos->x + (((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 1.2));
        smoke_pos.y = (f32)((f64)cur_pos->y + (((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 1.2));
        smoke_pos.z = (f32)((f64)cur_pos->z + (((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 1.2));
        smoke_scale.x = 0.1f;
        smoke_scale.y = 0.1f;
        smoke_scale.z = 0.1f;
        smoke = UiSprite_Step_0113(0x1E, 0x1E, &smoke_pos, 0x20000000);
        if (smoke != NULL) {
            UiSprite_Math_0138(smoke, &smoke_scale, CVL_FLAG_HIGH_BIT16);
            UiSprite_Step_0144(smoke, CLOCK_TOWER_RGBA(0x40, 0x40, 0x40, 0xFF), 0x800U);
            UiSprite_Step_0150(smoke, 9U);
            UiSprite_Step_0147(smoke, 9U);
        }
    }
}

void *StageClockTower_Leaf_0162(void *propObj) {
    ClockTowerPropObj *prop = propObj;
    StageClockTowerClockTowerStateSlotV4 *slot;
    void *result;

    prop->state_depth++;
    slot = &prop->state_stack[prop->state_depth];
    slot->step_count++;
    result = stage_clock_tower_dispatch_prop_state(prop, slot->state_id);
    prop->state_depth--;
    return result;
}

void *StageClockTower_Step_0163(void *propObj) {
    ClockTowerPropObj *prop = propObj;
    StageClockTowerClockTowerModelNodeV3 *primary;
    StageClockTowerClockTowerModelNodeV3 *secondary;
    StageClockTowerClockTowerStateSlotV4 *slot;
    void *dl_ptr = NULL;
    u32 dl_addr;
    u16 variant;

    if ((gGameState.state_field_2858 & 0x10) != 0) {
        variant = prop->spawn_param->variant_id;
        if ((variant == 4U) || (variant == 2U) || (variant == 5U)) {
            prop->destroy_cb(prop);
            return NULL;
        }
    }
    primary = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    prop->primary_model = primary;
    if (primary == NULL) {
        prop->destroy_cb(prop);
        return NULL;
    }
    WorldGen_Leaf_0036(prop, primary);
    primary->display_list = CVL_SEG06_OFF_023158;
    primary->flags |= 0x0900U;
    primary->segment_base = gGameState.state_field_2B14;
    memcpy(&primary->fog_color, &gGameState.state_field_2B0C, sizeof(primary->fog_color));
    memcpy(&primary->ambient_color, &gGameState.state_field_007C, sizeof(primary->ambient_color));
    dl_addr = CVL_SEG06_OFF_023158;
    memcpy(&dl_ptr, &dl_addr, sizeof(dl_addr));
    primary->render_handle = WorldGen_Step_0104(dl_ptr, gGameState.state_field_2B14, 8);
    secondary = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    prop->secondary_model = secondary;
    if (secondary == NULL) {
        prop->destroy_cb(prop);
        return NULL;
    }
    WorldGen_Leaf_0036(prop, secondary);
    secondary->display_list = CVL_SEG06_OFF_023ED8;
    secondary->flags |= 0x0980U;
    secondary->segment_base = gGameState.state_field_2B14;
    memcpy(&secondary->fog_color, &gGameState.state_field_2B0C, sizeof(secondary->fog_color));
    memcpy(&secondary->ambient_color, &gGameState.state_field_007C, sizeof(secondary->ambient_color));
    dl_ptr = NULL;
    dl_addr = CVL_SEG06_OFF_023ED8;
    memcpy(&dl_ptr, &dl_addr, sizeof(dl_addr));
    secondary->render_handle = WorldGen_Step_0104(dl_ptr, gGameState.state_field_2B14, 8);
    prop->local_rot.x = 0;
    prop->local_rot.y = 0;
    prop->local_rot.z = 0;
    WorldGen_Leaf_0039(prop);
    CoreObj_Leaf_0039(prop->state_stack, &prop->state_depth);
    slot = &prop->state_stack[prop->state_depth];
    slot->step_count++;
    return stage_clock_tower_dispatch_prop_state(prop, slot->state_id);
}

void *StageClockTower_Leaf_0164(void *propObj) {
    ClockTowerPropObj *prop = propObj;
    StageClockTowerClockTowerModelNodeV3 *primary = prop->primary_model;
    StageClockTowerClockTowerModelNodeV3 *secondary = prop->secondary_model;
    StageClockTowerClockTowerStateSlotV4 *slot;

    if (WorldGen_Step_0034(prop, prop->spawn_param->bounds) != 0) {
        CoreObj_Leaf_0039(prop->state_stack, &prop->state_depth);
        slot = &prop->state_stack[prop->state_depth];
        slot->step_count++;
        return stage_clock_tower_dispatch_prop_state(prop, slot->state_id);
    }
    memcpy(&primary->fog_color, &gGameState.state_field_2B0C, sizeof(primary->fog_color));
    memcpy(&primary->ambient_color, &gGameState.state_field_007C, sizeof(primary->ambient_color));
    prop->state_depth++;
    slot = &prop->state_stack[prop->state_depth];
    slot->step_count++;
    switch (slot->state_id) {
        case CLOCK_TOWER_PROP_SUB_0:
            StageClockTower_Math_0165(prop);
            break;
        case CLOCK_TOWER_PROP_SUB_1:
            StageClockTower_Math_0166(prop);
            break;
        case CLOCK_TOWER_PROP_SUB_2:
            StageClockTower_Math_0167(prop);
            break;
        case CLOCK_TOWER_PROP_SUB_3:
            StageClockTower_Leaf_0168(prop);
            break;
        default:
            break;
    }
    prop->state_depth--;
    if ((gWorkMem_0421 % 2U) != 0U) {
        secondary->type_flags |= CVL_FLAG_HIGH_BIT16;
    } else {
        secondary->type_flags &= 0x7FFFU;
    }
    return NULL;
}
