/*
 * Clock Tower stage hazard actors: tracking turret targeting/firing, electric
 * barrier cycling with screen flash and knockback, and falling crusher blocks.
 */

#include "game_api.h"
#include "stages/stage_clock_tower_theta.h"

static u32 sClockTowerBarrierConfig[16] = {
    0x06024E48U,
    CVL_SEG06_OFF_024E78,
    0x06016600U,
    0x00000000U,
    0x00000000U,
    0x00000000U,
    0x00000000U,
    0x00000000U,
    0x00010506U,
    0x00000000U,
    0x000002C0U,
    0x000002C1U,
    0x000002C2U,
    0x000002C3U,
    0x000001D0U,
    0x000001D1U
};

static u32 sClockTowerHazardMask = 0U;
static volatile s16 sClockTowerShockActive = 0;
static s16 sClockTowerSoundInitState = 0;

static void dispatch_barrier_main(ClockTowerBarrierObj *barrier, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_BARRIER_MAIN_INIT:
        StageClockTower_Math_0171(barrier);
        break;
    case CLOCK_TOWER_BARRIER_MAIN_ACTIVE:
        StageClockTower_Math_0172(barrier);
        break;
    case CLOCK_TOWER_BARRIER_MAIN_DESTROY:
        StageClockTower_Leaf_0177(barrier);
        break;
    case CLOCK_TOWER_BARRIER_MAIN_FADEOUT:
        StageClockTower_Math_0178(barrier);
        break;
    default:
        break;
    }
}

static void dispatch_barrier_sub(ClockTowerBarrierObj *barrier, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_BARRIER_SUB_IDLE:
        StageClockTower_Leaf_0173(barrier);
        break;
    case CLOCK_TOWER_BARRIER_SUB_FADE_DOWN:
        StageClockTower_Leaf_0174(barrier);
        break;
    case CLOCK_TOWER_BARRIER_SUB_OFF:
        StageClockTower_Leaf_0175(barrier);
        break;
    case CLOCK_TOWER_BARRIER_SUB_RECHARGE:
        StageClockTower_Math_0176(barrier);
        break;
    default:
        break;
    }
}

static void dispatch_crusher_main(ClockTowerCrusherObj *crusher, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_CRUSHER_MAIN_INIT:
        StageClockTower_Math_0184(crusher);
        break;
    case CLOCK_TOWER_CRUSHER_MAIN_ACTIVE:
        StageClockTower_Leaf_0185(crusher);
        break;
    case CLOCK_TOWER_CRUSHER_MAIN_EXIT:
        StageClockTower_Leaf_0190(crusher);
        break;
    default:
        break;
    }
}

static void dispatch_crusher_sub(ClockTowerCrusherObj *crusher, u8 state_id) {
    switch (state_id) {
    case CLOCK_TOWER_CRUSHER_SUB_WAIT_TRIGGER:
        StageClockTower_Leaf_0186(crusher);
        break;
    case CLOCK_TOWER_CRUSHER_SUB_FALL:
        StageClockTower_Math_0187(crusher);
        break;
    case CLOCK_TOWER_CRUSHER_SUB_REST:
        StageClockTower_Leaf_0188(crusher);
        break;
    case CLOCK_TOWER_CRUSHER_SUB_RISE:
        StageClockTower_Leaf_0189(crusher);
        break;
    default:
        break;
    }
}

s32 StageClockTower_Math_0165(void *node) {
    ClockTowerTurretObj *turret = node;
    StageClockTowerClockTowerModelNodeV4 *primary = turret->primary_model;
    StageClockTowerClockTowerModelNodeV4 *secondary = turret->secondary_model;
    StageClockTowerClockTowerModelNodeV4 *player = NULL;
    void *ray_ctx = NULL;
    Vec3f delta;
    f32 range;
    s16 timer;

    memcpy(&ray_ctx, &gWorkMem_0490, sizeof(ray_ctx) < sizeof(gWorkMem_0490) ? sizeof(ray_ctx) : sizeof(gWorkMem_0490));
    memcpy(&player, &gWorkMem_0460, sizeof(player) < sizeof(gWorkMem_0460) ? sizeof(player) : sizeof(gWorkMem_0460));

    range = StageClockTower_Math_0207(&primary->pos, &delta);
    if ((f64)range <= 220.0 &&
        PlayerCore_Math_0113(ray_ctx, &primary->pos, 0x40400000) == 1 &&
        (f64)player->pos.z < -315.0) {
        CoreObj_Leaf_0039(turret->state_slots, &turret->state_depth);
        return 0;
    }

    turret->turn_timer--;
    timer = turret->turn_timer;
    if (timer <= 0) {
        u32 rand_raw = (u32)CoreObj_Leaf_0102(10000);
        f64 rand_norm = (f64)(f32)rand_raw * 0.0001;
        s16 target_yaw;

        turret->turn_timer = (s16)(((rand_norm * 0.4) + 1.2) * 30.0);
        target_yaw = StageClockTower_Math_0200(&primary->pos);
        turret->yaw_step = (s16)(StageClockTower_Leaf_0201(primary->rot.y, target_yaw) * 0x199);
        timer = turret->turn_timer;
    }

    if (timer >= 13) {
        s16 next_yaw = (s16)(primary->rot.y + turret->yaw_step);

        secondary->rot.y = next_yaw;
        primary->rot.y = next_yaw;
    }

    return 0;
}

void StageClockTower_Math_0166(void *node) {
    ClockTowerTurretObj *turret = node;
    StageClockTowerClockTowerModelNodeV4 *primary = turret->primary_model;
    StageClockTowerClockTowerModelNodeV4 *secondary = turret->secondary_model;
    void *ray_ctx = NULL;
    Vec3f delta;
    f32 range;
    s16 target_yaw;
    f32 yaw_delta;
    s16 next_yaw;

    memcpy(&ray_ctx, &gWorkMem_0490, sizeof(ray_ctx) < sizeof(gWorkMem_0490) ? sizeof(ray_ctx) : sizeof(gWorkMem_0490));

    range = StageClockTower_Math_0207(&primary->pos, &delta);
    if (220.0 < (f64)range || PlayerCore_Math_0113(ray_ctx, &primary->pos, 0x40400000) == 0) {
        void *slots_ptr = turret->state_slots;
        s32 slots_bits = 0;

        memcpy(&slots_bits, &slots_ptr, sizeof(slots_bits) < sizeof(slots_ptr) ? sizeof(slots_bits) : sizeof(slots_ptr));
        CoreObj_Leaf_0043(slots_bits, &turret->state_depth);
        return;
    }

    target_yaw = StageClockTower_Math_0200(&primary->pos);
    yaw_delta = (f32)(StageClockTower_Leaf_0201(primary->rot.y, target_yaw) * 0x199);
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        yaw_delta *= 2.0f;
    }

    next_yaw = (s16)(s32)((f32)primary->rot.y + yaw_delta);
    secondary->rot.y = next_yaw;
    primary->rot.y = next_yaw;

    if (((f32)StageClockTower_Leaf_0201(primary->rot.y, target_yaw) * yaw_delta) <= 0.0f &&
        (f64)StageClockTower_Math_0203(primary->rot.y, target_yaw) > 0.0) {
        secondary->rot.y = target_yaw;
        primary->rot.y = secondary->rot.y;
        CoreObj_Leaf_0039(turret->state_slots, &turret->state_depth);
    }
}

s32 StageClockTower_Math_0167(void *node) {
    ClockTowerTurretObj *turret = node;
    StageClockTowerClockTowerModelNodeV4 *primary = turret->primary_model;
    void *ray_ctx = NULL;
    void *spawn_ctx = NULL;
    ClockTowerProjectile *proj = NULL;
    s32 proj_bits;
    Vec3f dir;

    memcpy(&ray_ctx, &gWorkMem_0490, sizeof(ray_ctx) < sizeof(gWorkMem_0490) ? sizeof(ray_ctx) : sizeof(gWorkMem_0490));
    if (PlayerCore_Math_0113(ray_ctx, &primary->pos, 0x40400000) == 0) {
        CoreObj_Leaf_0044(turret->state_slots, &turret->state_depth, 0);
        return 0;
    }

    dir.x = (f32)sins((u16)primary->rot.y) / 32767.0f;
    dir.y = 0.0f;
    dir.z = (f32)coss((u16)primary->rot.y) / 32767.0f;

    memcpy(&spawn_ctx, &gWorkMem_0456, sizeof(spawn_ctx) < sizeof(gWorkMem_0456) ? sizeof(spawn_ctx) : sizeof(gWorkMem_0456));
    proj_bits = ActorCore_Leaf_0089(spawn_ctx, &primary->pos, &dir);
    if (proj_bits != 0) {
        s32 speed_val = 1500;
        f32 radius_val = 10.0f;

        memcpy(&proj, &proj_bits, sizeof(proj) < sizeof(proj_bits) ? sizeof(proj) : sizeof(proj_bits));

        if ((gGameState.state_field_2858 & 0x10) != 0) {
            speed_val = 1000;
        }
        if ((gGameState.state_field_2858 & 0x40) != 0) {
            speed_val = 2000;
        }
        proj->flags |= 0x20U;
        proj->params->speed = (f32)speed_val;
        proj->params->life = -1;
        proj->params->color = 0xFF0000FFU;
        if ((gGameState.state_field_2858 & 0x40) != 0) {
            radius_val = (f32)((f64)radius_val + 5.0);
        }
        proj->params->radius = radius_val;
    }

    turret->cooldown_timer = 120;
    if ((gGameState.state_field_2858 & 0x40) != 0) {
        turret->cooldown_timer /= 2;
    }
    CoreObj_Leaf_0039(turret->state_slots, &turret->state_depth);
    return 0;
}

void StageClockTower_Leaf_0168(void *node) {
    ClockTowerTurretObj *turret = node;

    turret->cooldown_timer--;
    if (turret->cooldown_timer <= 0) {
        CoreObj_Leaf_0044(turret->state_slots, &turret->state_depth, 0);
    }
}

void StageClockTower_Leaf_0169(void *node) {
    ClockTowerTurretObj *turret = node;

    turret->destroy_cb(turret);
}

void *StageClockTower_Leaf_0170(void *node) {
    ClockTowerBarrierObj *barrier = node;
    s16 depth = (s16)(barrier->state_depth + 1);

    barrier->state_depth = depth;
    barrier->state_slots[depth].step_count++;
    dispatch_barrier_main(barrier, barrier->state_slots[depth].state_id);
    barrier->state_depth--;
    return NULL;
}

void *StageClockTower_Math_0171(void *node) {
    ClockTowerBarrierObj *barrier = node;
    ClockTowerScrollDesc *scroll;
    StageClockTowerClockTowerModelNodeV4 *model;
    u32 asset_id = CVL_SEG06_OFF_024E78;
    u32 rand_raw;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x1DE) != 0) {
        barrier->destroy_cb(barrier);
        return NULL;
    }

    scroll = WorldGen_Step_0128(barrier, sClockTowerBarrierConfig, 0);
    if (scroll == NULL) {
        barrier->destroy_cb(barrier);
        return NULL;
    }

    barrier->scroll_desc = scroll;
    scroll->env_scale = 0x80;
    scroll->color_b = 0x99U;
    scroll->color_g = 0x99U;
    scroll->color_r = 0x99U;
    scroll->blend_mode = 1U;
    scroll->alpha = 0x70;

    model = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    barrier->model = model;
    if (model == NULL) {
        barrier->destroy_cb(barrier);
        return NULL;
    }

    WorldGen_Leaf_0036(barrier, model);
    model->asset_addr = NULL;
    memcpy(&model->asset_addr, &asset_id, sizeof(asset_id) < sizeof(model->asset_addr) ? sizeof(asset_id) : sizeof(model->asset_addr));
    model->segment_base = (s32)gWorkMem_0473;
    barrier->flags |= 0x1000U;
    barrier->geom_data = WorldGen_Step_0103(model->asset_addr, model->segment_base);
    model->col_handle = WorldGen_Step_0104(model->asset_addr, model->segment_base, 1);
    model->dlist_param = WorldGen_Math_0127(scroll);

    if (WorldGen_Step_0123(barrier) != 0) {
        barrier->destroy_cb(barrier);
        return NULL;
    }

    rand_raw = (u32)CoreObj_Leaf_0102(10000);
    barrier->active_timer = 0;
    barrier->hitbox = NULL;
    barrier->shock_flag = 0;
    barrier->warn_flag = 0;
    barrier->push_state = 0;
    barrier->flash_state = 0;
    barrier->phase_timer = (s16)((f64)(f32)rand_raw * 0.0001 * 15.0 * 30.0);
    sClockTowerShockActive = 0;
    barrier->saved_destroy_cb = barrier->destroy_cb;
    barrier->destroy_cb = StageClockTower_Step_0179;

    if (StageClockTower_Leaf_0180(barrier) == 0) {
        barrier->destroy_cb(barrier);
        return NULL;
    }

    WorldGen_Leaf_0039(barrier);
    CoreObj_Leaf_0039(barrier->state_slots, &barrier->state_depth);
    barrier->state_slots[barrier->state_depth].step_count++;
    dispatch_barrier_main(barrier, barrier->state_slots[barrier->state_depth].state_id);
    return NULL;
}

void *StageClockTower_Math_0172(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;
    ClockTowerScrollDesc *scroll;
    s16 depth;
    f32 wrap_limit;
    s32 idx;

    if (barrier->flash_state == 0 && WorldGen_Step_0034(barrier, &barrier->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(barrier->state_slots, &barrier->state_depth);
        barrier->state_slots[barrier->state_depth].step_count++;
        dispatch_barrier_main(barrier, barrier->state_slots[barrier->state_depth].state_id);
        return NULL;
    }

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x1DE) != 0) {
        barrier->hitbox->flags &= (u16)~0x100U;
        barrier->phase_timer = 60;
        model->flags &= 0x7FFFU;
        CoreObj_Leaf_0044(barrier->state_slots, &barrier->state_depth, 3);
        barrier->state_slots[barrier->state_depth].step_count++;
        dispatch_barrier_main(barrier, barrier->state_slots[barrier->state_depth].state_id);
        return NULL;
    }

    if (sClockTowerSoundInitState == 1) {
        s32 handle = Archive_Step_0209(0x1D2, &model->pos);

        barrier->sound_handle = handle;
        if (Archive_Step_0220(handle) != 0) {
            Archive_Math_0214(barrier->sound_handle, 0x42200000, 0x43700000);
            Archive_Math_0215(barrier->sound_handle, 0x40000000, 0);
            Archive_Step_0212(barrier->sound_handle, 0);
        }
        sClockTowerSoundInitState = 2;
    }

    barrier->shock_flag = 0;
    barrier->warn_flag = 0;
    sClockTowerShockActive = 0;

    depth = (s16)(barrier->state_depth + 1);
    barrier->state_depth = depth;
    barrier->state_slots[depth].step_count++;
    dispatch_barrier_sub(barrier, barrier->state_slots[depth].state_id);
    barrier->state_depth--;

    StageClockTower_Leaf_0182(barrier);
    StageClockTower_Math_0181(barrier);

    scroll = barrier->scroll_desc;
    wrap_limit = (f32)(1 << scroll->tex_shift);
    for (idx = 0; idx < 2; idx++) {
        scroll->uv_offset[idx] += 2.66666675f;
        if (wrap_limit < scroll->uv_offset[idx]) {
            scroll->uv_offset[idx] -= wrap_limit;
        }
    }
    model->dlist_param = WorldGen_Math_0127(scroll);
    return NULL;
}

void StageClockTower_Leaf_0173(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;

    if ((sClockTowerHazardMask & 0x3FU) != 0U) {
        barrier->hitbox->flags &= (u16)~0x100U;
        model->col_handle = WorldGen_Step_0104(model->asset_addr, model->segment_base, 8);
        barrier->phase_timer = 60;
        Archive_Step_0184(0x414);
        Archive_Step_0184(0x177);
        if (Archive_Step_0220(barrier->sound_handle) != 0) {
            Archive_Step_0211(barrier->sound_handle);
            barrier->sound_handle = 0;
        }
        CoreObj_Leaf_0039(barrier->state_slots, &barrier->state_depth);
    }
}

void StageClockTower_Leaf_0174(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;
    ClockTowerScrollDesc *scroll = barrier->scroll_desc;
    s32 alpha = ((s32)barrier->phase_timer * 0x70) / 60;

    if (alpha < 0) {
        alpha = 0;
    } else if (alpha >= 0x71) {
        alpha = 0x70;
    }
    scroll->alpha = (s16)alpha;

    barrier->warn_flag = 1;
    sClockTowerShockActive = 1;
    barrier->phase_timer--;
    if (barrier->phase_timer <= 0) {
        barrier->phase_timer = 150;
        barrier->active_timer = 30;
        scroll->alpha = 0;
        model->flags |= 0x8000U;
        CoreObj_Leaf_0039(barrier->state_slots, &barrier->state_depth);
    }
}

void StageClockTower_Leaf_0175(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;

    barrier->active_timer--;
    if (barrier->active_timer > 0) {
        barrier->warn_flag = 1;
        sClockTowerShockActive = 1;
    }
    if (barrier->active_timer < 0) {
        barrier->active_timer = 0;
    }

    if ((sClockTowerHazardMask & 0x3FU) == 0U) {
        s32 handle;

        barrier->phase_timer = 60;
        model->flags &= 0x7FFFU;
        Archive_Step_0184(0x2F2);
        handle = Archive_Step_0209(0x1D2, &model->pos);
        barrier->sound_handle = handle;
        if (Archive_Step_0220(handle) != 0) {
            Archive_Math_0214(barrier->sound_handle, 0x42200000, 0x43700000);
            Archive_Math_0215(barrier->sound_handle, 0x40000000, 0);
            Archive_Step_0212(barrier->sound_handle, 0);
        }
        CoreObj_Leaf_0039(barrier->state_slots, &barrier->state_depth);
    }
}

void StageClockTower_Math_0176(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;
    ClockTowerScrollDesc *scroll = barrier->scroll_desc;
    ClockTowerPlayerPhysics *player_phys = NULL;
    StageClockTowerClockTowerModelNodeV4 *player = NULL;
    void *ray_ctx = NULL;
    Vec3f delta;
    Vec3f axis;
    f32 dist;
    f64 dist_d;
    s32 alpha;
    s32 sector_angle;
    s16 timer;

    memcpy(&player_phys, &gWorkMem_0462, sizeof(player_phys) < sizeof(gWorkMem_0462) ? sizeof(player_phys) : sizeof(gWorkMem_0462));
    memcpy(&player, &gWorkMem_0460, sizeof(player) < sizeof(gWorkMem_0460) ? sizeof(player) : sizeof(gWorkMem_0460));
    memcpy(&ray_ctx, &gWorkMem_0490, sizeof(ray_ctx) < sizeof(gWorkMem_0490) ? sizeof(ray_ctx) : sizeof(gWorkMem_0490));

    alpha = ((60 - (s32)barrier->phase_timer) * 0x70) / 60;
    if (alpha < 0) {
        alpha = 0;
    } else if (alpha >= 0x81) {
        alpha = 0x80;
    }
    scroll->alpha = (s16)(alpha & 0xFF);

    dist = StageClockTower_Math_0207(&model->pos, &delta);
    sector_angle = (s32)((u16)CoreObj_Math_0112(delta.z, delta.x)) % 10923;
    axis.x = 0.0f;
    axis.y = 1.0f;
    axis.z = 0.0f;
    if (sector_angle < 0x1000) {
        Archive_Math_0111(&delta, &delta, &axis, 0x1000 - sector_angle);
    }
    if (sector_angle >= 0x1AAC) {
        axis.y = -1.0f;
        Archive_Math_0111(&delta, &delta, &axis, sector_angle - 0x1AAA);
    }

    timer = barrier->phase_timer;
    if (timer == 60) {
        Vec3f vfx_pos;
        Vec3f vfx_scale;
        Vec3f spark_pos;
        Vec3f spark_vel;
        ClockTowerVfxNode *vfx;

        vfx_pos.x = model->pos.x;
        vfx_pos.y = 820.0f;
        vfx_pos.z = model->pos.z;
        vfx_scale.x = 0.200000003f;
        vfx_scale.y = 3.0f;
        vfx_scale.z = 0.200000003f;

        vfx = UiSprite_Step_0113(0x0E, 0x0E, &vfx_pos, 0x20000000);
        if (vfx != NULL) {
            UiSprite_Math_0138(vfx, &vfx_scale, 0x8000);
            vfx->scale_x = 0.899999976f;
            vfx->scale_z = 0.899999976f;
            vfx->scale_y = 4.0f;
            UiSprite_Step_0147(vfx, 60);
        }

        spark_pos.x = 371.0f;
        spark_pos.y = 855.0f;
        spark_pos.z = -330.0f;
        spark_vel.x = 0.0f;
        spark_vel.y = 0.0f;
        spark_vel.z = 0.0f;
        ActorCore_Leaf_0057(CVL_FLAG_HIGH_BIT32 | 4U, &spark_pos, &spark_vel, 0x40C00000);
        Archive_Step_0184(0x178);
        timer = barrier->phase_timer;
    }

    if (timer == 58) {
        Vec3f check_pos;

        check_pos.x = 371.0f;
        check_pos.y = 855.0f;
        check_pos.z = -330.0f;
        if (PlayerCore_Math_0113(ray_ctx, &check_pos, 0x40A00000) == 1 && barrier->flash_state == 0) {
            barrier->flash_state = 1;
        }
    }

    dist_d = (f64)dist;
    if (dist_d <= 50.0) {
        Vec3f push_dir;

        Archive_Math_0102(&push_dir, &delta);
        player_phys->vel_x = (f32)((f64)push_dir.x * 10.0);
        player_phys->vel_z = (f32)((f64)push_dir.z * 10.0);
        barrier->shock_flag = 1;
        barrier->push_state = 1;
        sClockTowerShockActive = 1;
        StageClockTower_Step_0215(player);
    } else if (barrier->push_state == 1) {
        Vec3f push_dir;

        Archive_Math_0102(&push_dir, &delta);
        player_phys->vel_y = 4.5f;
        player_phys->vel_x = (f32)((f64)push_dir.x * 10.0);
        player_phys->vel_z = (f32)((f64)push_dir.z * 10.0);
        barrier->push_state = 2;
        sClockTowerShockActive = 1;
        StageClockTower_Step_0215(player);
    } else if (barrier->push_state == 2) {
        Vec3f push_dir;

        Archive_Math_0102(&push_dir, &delta);
        player_phys->vel_x = (f32)((f64)push_dir.x * 10.0);
        player_phys->vel_z = (f32)((f64)push_dir.z * 10.0);
        sClockTowerShockActive = 1;
        StageClockTower_Step_0215(player);
    }

    barrier->phase_timer--;
    if (barrier->phase_timer <= 0 && 45.0 < dist_d) {
        barrier->hitbox->flags |= 0x100U;
        model->col_handle = WorldGen_Step_0104(model->asset_addr, model->segment_base, 1);
        barrier->phase_timer = 450;
        scroll->alpha = 0x70;
        barrier->push_state = 0;
        CoreObj_Leaf_0044(barrier->state_slots, &barrier->state_depth, 0);
        return;
    }

    if (barrier->phase_timer < 0) {
        barrier->phase_timer = 0;
    }
}

void StageClockTower_Leaf_0177(void *node) {
    ClockTowerBarrierObj *barrier = node;

    barrier->destroy_cb(barrier);
}

void *StageClockTower_Math_0178(void *node) {
    ClockTowerBarrierObj *barrier = node;
    StageClockTowerClockTowerModelNodeV4 *model = barrier->model;
    ClockTowerScrollDesc *scroll = barrier->scroll_desc;
    s32 alpha = ((s32)barrier->phase_timer * 0x70) / 60;
    f32 wrap_limit;
    s32 idx;

    if (alpha < 0) {
        alpha = 0;
    } else if (alpha >= 0x71) {
        alpha = 0x70;
    }
    if ((s16)alpha < scroll->alpha) {
        scroll->alpha = (s16)alpha;
    }

    StageClockTower_Leaf_0182(barrier);
    barrier->phase_timer--;
    if (barrier->phase_timer <= 0 && barrier->flash_state == 0) {
        scroll->alpha = 0;
        model->flags |= 0x8000U;
        CoreObj_Leaf_0044(barrier->state_slots, &barrier->state_depth, 2);
        barrier->state_slots[barrier->state_depth].step_count++;
        dispatch_barrier_main(barrier, barrier->state_slots[barrier->state_depth].state_id);
        return NULL;
    }

    scroll = barrier->scroll_desc;
    wrap_limit = (f32)(1 << scroll->tex_shift);
    for (idx = 0; idx < 2; idx++) {
        scroll->uv_offset[idx] += 2.66666675f;
        if (wrap_limit < scroll->uv_offset[idx]) {
            scroll->uv_offset[idx] -= wrap_limit;
        }
    }
    model->dlist_param = WorldGen_Math_0127(scroll);
    return NULL;
}

s32 StageClockTower_Step_0179(void *node) {
    ClockTowerBarrierObj *barrier = node;

    if (Archive_Step_0220(barrier->sound_handle) != 0) {
        Archive_Step_0211(barrier->sound_handle);
    }
    if (barrier->hitbox != NULL) {
        Flags_SetHighBit16(barrier->hitbox);
    }
    WorldGen_Leaf_0125(barrier);
    barrier->saved_destroy_cb(barrier);
    return 0;
}

s32 StageClockTower_Leaf_0180(void *node) {
    ClockTowerBarrierObj *barrier = node;
    ClockTowerHitboxNode *hitbox = GfxVfx_Step_0012(barrier->model, 1, 0x100);

    if (hitbox == NULL) {
        return 0;
    }

    barrier->hitbox = hitbox;
    hitbox->shape_flags = (u16)((hitbox->shape_flags & 0xF9FFU) | 0x400U);
    hitbox->shape_flags = (u16)((hitbox->shape_flags & 0xFFFCU) | 3U);
    hitbox->active_flags = 0x4001U;
    hitbox->damage = 1000;
    hitbox->offset_y = -400.0f;
    hitbox->radius = 12.0f;
    hitbox->height = 800.0f;
    return 1;
}

void StageClockTower_Math_0181(void *node) {
    ClockTowerBarrierObj *barrier = node;
    Vec3f delta;
    u16 angle;
    f32 norm;
    f64 radius_scale;

    StageClockTower_Math_0207(&barrier->spawn_info->pos, &delta);
    angle = (u16)CoreObj_Math_0112(delta.z, delta.x);
    norm = (f32)((((s32)angle + 0x1555) % 10923) - 0x1555) / 5461.0f;
    if (norm < 0.0f) {
        norm = -norm;
    }

    radius_scale = (f64)(f32)(((f64)norm * 0.1547005384) + 1.0);
    barrier->hitbox->offset_x = (f32)((f64)((f32)coss(angle) / 32767.0f) * 300.0 * radius_scale);
    barrier->hitbox->offset_z = (f32)((f64)((f32)sins(angle) / 32767.0f) * 300.0 * radius_scale);
}

void StageClockTower_Leaf_0182(void *node) {
    ClockTowerBarrierObj *barrier = node;

    switch (barrier->flash_state) {
    case CLOCK_TOWER_FLASH_IDLE:
        return;
    case CLOCK_TOWER_FLASH_TRIGGER:
        Archive_Leaf_0011(-0x8000, 3, 0xFF, 0xFF, 0xFF);
        barrier->flash_timer = 6;
        barrier->flash_state = CLOCK_TOWER_FLASH_HOLD;
        break;
    case CLOCK_TOWER_FLASH_HOLD:
        barrier->flash_timer--;
        if (barrier->flash_timer <= 0) {
            Archive_Leaf_0011(0x4000, 3, 0xFF, 0xFF, 0xFF);
            barrier->flash_state = CLOCK_TOWER_FLASH_WAIT_END;
        }
        break;
    case CLOCK_TOWER_FLASH_WAIT_END:
        if (Archive_Leaf_0012() == 0) {
            barrier->flash_state = CLOCK_TOWER_FLASH_IDLE;
        }
        break;
    default:
        break;
    }
}

void *StageClockTower_Leaf_0183(void *node) {
    ClockTowerCrusherObj *crusher = node;
    s16 depth = (s16)(crusher->state_depth + 1);

    crusher->state_depth = depth;
    crusher->state_slots[depth].step_count++;
    dispatch_crusher_main(crusher, crusher->state_slots[depth].state_id);
    crusher->state_depth--;
    return NULL;
}

void *StageClockTower_Math_0184(void *node) {
    ClockTowerCrusherObj *crusher = node;
    StageClockTowerClockTowerSpawnInfoV4 *spawn = crusher->spawn_info;
    StageClockTowerClockTowerModelNodeV4 *model;
    u32 asset_id = CVL_SEG06_OFF_0249D0;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    crusher->model = model;
    if (model == NULL) {
        crusher->destroy_cb(crusher);
        return NULL;
    }

    WorldGen_Leaf_0036(crusher, model);
    model->asset_addr = NULL;
    memcpy(&model->asset_addr, &asset_id, sizeof(asset_id) < sizeof(model->asset_addr) ? sizeof(asset_id) : sizeof(model->asset_addr));
    model->render_flags |= 0x900U;
    model->segment_base = gGameState.state_field_2B14;
    memcpy(&model->light_color, &gGameState.state_field_2B0C, sizeof(model->light_color));
    memcpy(&model->fog_color, &gGameState.state_field_007C, sizeof(model->fog_color));
    crusher->flags |= 0x1000U;
    crusher->geom_data = WorldGen_Step_0103(model->asset_addr, model->segment_base);
    model->col_handle = WorldGen_Step_0104(model->asset_addr, model->segment_base, 1);
    crusher->vel_y = 0.0f;

    if (WorldGen_Step_0123(crusher) != 0) {
        crusher->destroy_cb(crusher);
        return NULL;
    }

    crusher->saved_destroy_cb = crusher->destroy_cb;
    crusher->destroy_cb = StageClockTower_Step_0191;
    model->pos.y = (f32)((f64)spawn->pos.y + 15.0);
    WorldGen_Leaf_0039(crusher);
    CoreObj_Leaf_0039(crusher->state_slots, &crusher->state_depth);
    crusher->state_slots[crusher->state_depth].step_count++;
    dispatch_crusher_main(crusher, crusher->state_slots[crusher->state_depth].state_id);
    return NULL;
}

void *StageClockTower_Leaf_0185(void *node) {
    ClockTowerCrusherObj *crusher = node;
    StageClockTowerClockTowerModelNodeV4 *model = crusher->model;
    s16 depth;

    if (WorldGen_Step_0034(crusher, &crusher->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(crusher->state_slots, &crusher->state_depth);
        crusher->state_slots[crusher->state_depth].step_count++;
        dispatch_crusher_main(crusher, crusher->state_slots[crusher->state_depth].state_id);
        return NULL;
    }

    memcpy(&model->light_color, &gGameState.state_field_2B0C, sizeof(model->light_color));
    memcpy(&model->fog_color, &gGameState.state_field_007C, sizeof(model->fog_color));
    depth = (s16)(crusher->state_depth + 1);
    crusher->state_depth = depth;
    crusher->state_slots[depth].step_count++;
    dispatch_crusher_sub(crusher, crusher->state_slots[depth].state_id);
    crusher->state_depth--;
    return NULL;
}

s32 StageClockTower_Leaf_0186(void *node) {
    ClockTowerCrusherObj *crusher = node;
    void *raw_player = gGameState.state_field_2960;
    StageClockTowerClockTowerModelNodeV4 *player = raw_player;

    if ((f64)player->pos.z >= 150.0) {
        u16 variant = crusher->spawn_info->variant;
        f64 player_x = (f64)player->pos.x;

        if ((variant != 0U || player_x <= -580.0) &&
            (variant != 1U || player_x <= -560.0) &&
            player_x >= -600.0) {
            crusher->vel_y = -0.13333334f;
            if ((gGameState.state_field_2858 & 0x40) != 0) {
                if (gGameState.char_overlay_index == 2) {
                    crusher->vel_y = (f32)((f64)crusher->vel_y * 6.0);
                } else {
                    crusher->vel_y = (f32)((f64)crusher->vel_y * 8.5);
                }
            }
            CoreObj_Leaf_0039(crusher->state_slots, &crusher->state_depth);
        }
    }

    return 0;
}

void StageClockTower_Math_0187(void *node) {
    ClockTowerCrusherObj *crusher = node;
    StageClockTowerClockTowerModelNodeV4 *model = crusher->model;
    StageClockTowerClockTowerModelNodeV4 *player = NULL;
    f64 floor_y;

    crusher->vel_y += -0.108888887f;
    model->pos.y += crusher->vel_y;
    floor_y = ((f64)crusher->spawn_info->pos.y + 15.0) - 35.0;
    if ((f64)model->pos.y <= floor_y) {
        model->pos.y = (f32)floor_y;
        crusher->wait_timer = 150;
        memcpy(&player, &gWorkMem_0460, sizeof(player) < sizeof(gWorkMem_0460) ? sizeof(player) : sizeof(gWorkMem_0460));
        if ((f64)Archive_Step_0092(&model->pos, &player->pos) < 200.0) {
            Archive_Math_0176(0x184, &model->pos);
        }
        CoreObj_Leaf_0039(crusher->state_slots, &crusher->state_depth);
    }
}

void StageClockTower_Leaf_0188(void *node) {
    ClockTowerCrusherObj *crusher = node;
    StageClockTowerClockTowerModelNodeV4 *model = crusher->model;

    crusher->wait_timer--;
    if (crusher->wait_timer <= 0) {
        s32 handle = Archive_Step_0209(0x187, &model->pos);

        crusher->sound_handle = handle;
        if (Archive_Step_0220(handle) != 0) {
            Archive_Math_0214(crusher->sound_handle, 0x42200000, 0x43480000);
            Archive_Math_0215(crusher->sound_handle, 0x40000000, 0);
        }
        crusher->vel_y = 0.266666681f;
        CoreObj_Leaf_0039(crusher->state_slots, &crusher->state_depth);
    }
}
