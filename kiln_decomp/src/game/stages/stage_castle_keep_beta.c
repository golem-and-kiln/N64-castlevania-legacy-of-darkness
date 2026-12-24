/*
 * Castle Keep (beta) sliding and falling hazard/prop physics, collision surface
 * response, hitbox setup, and state-machine dispatch.
 */

#include <string.h>
#include "game_api.h"
#include "stages/stage_castle_keep_beta.h"

#define CASTLE_KEEP_RAND_RANGE 10000
#define CASTLE_KEEP_ANGLE_STEP 0x88
#define CASTLE_KEEP_DEFAULT_TILT 0x800
#define CASTLE_KEEP_STATUS_MASK 0xFFFC3FFFU

static f32 StageCastleKeep_AbsF32(f32 value) {
    return (value < 0.0f) ? -value : value;
}

static s32 StageCastleKeep_AbsS32(s32 value) {
    return (value < 0) ? -value : value;
}

static s16 StageCastleKeep_StepAngle(s16 current, s16 target, s16 step) {
    if (target < current) {
        current = (s16)(current - step);
        if (current < target) {
            current = target;
        }
    } else if (current < target) {
        current = (s16)(current + step);
        if (target < current) {
            current = target;
        }
    }
    return current;
}

static StageCastleKeepCastleKeepFigure *StageCastleKeep_GetPlayerFigure(void) {
    void *ptr = NULL;
    memcpy(&ptr, &gWorkMem_0460, sizeof(ptr) < sizeof(gWorkMem_0460) ? sizeof(ptr) : sizeof(gWorkMem_0460));
    return ptr;
}

static void StageCastleKeep_DispatchMainState(CastleKeepActor *actor, u8 state_id) {
    s32 actor_bits = 0;

    switch (state_id) {
    case CASTLE_KEEP_STATE_INIT:
        StageCastleKeep_Math_0053(actor);
        break;
    case CASTLE_KEEP_STATE_UPDATE:
        StageCastleKeep_Math_0054(actor);
        break;
    case CASTLE_KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0061(actor);
        break;
    case CASTLE_KEEP_STATE_SELECT_SPEED:
        StageCastleKeep_Leaf_0055(actor);
        break;
    case CASTLE_KEEP_STATE_PROBE_REAR:
        StageCastleKeep_Math_0056(actor);
        break;
    case CASTLE_KEEP_STATE_MOVE_DECEL:
        StageCastleKeep_Math_0057(actor);
        break;
    case CASTLE_KEEP_STATE_MOVE_SLIDE:
        StageCastleKeep_Math_0058(actor);
        break;
    case CASTLE_KEEP_STATE_FALL:
        StageCastleKeep_Leaf_0059(actor);
        break;
    case CASTLE_KEEP_STATE_SPAWN_FX:
        StageCastleKeep_Leaf_0060(actor);
        break;
    case CASTLE_KEEP_STATE_EXT_9:
        StageCastleKeep_Step_0070(actor);
        break;
    case CASTLE_KEEP_STATE_EXT_10:
        memcpy(&actor_bits, &actor, sizeof(actor_bits) < sizeof(actor) ? sizeof(actor_bits) : sizeof(actor));
        StageCastleKeep_Leaf_0071(actor_bits);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchSubState(CastleKeepActor *actor, u8 state_id) {
    StageCastleKeep_DispatchMainState(actor, (u8)(state_id + CASTLE_KEEP_STATE_SELECT_SPEED));
}

void *StageCastleKeep_Math_0053(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work;
    StageCastleKeepCastleKeepFigure *fig;
    StageCastleKeepCastleKeepFigure *player;
    u32 rand_val;
    u32 seg_addr = CVL_SEG06_OFF_012AF8;
    void *seg_ptr = NULL;

    work = CoreObj_Step_0067(actor, 0, 0x3C, 0);
    if (work == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    if (fig == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    fig->pos.x = actor->spawn_pos.x;
    fig->pos.y = actor->spawn_pos.y;
    fig->pos.z = actor->spawn_pos.z;
    fig->scale.x = (f32)((f64)fig->scale.x * 0.9);
    fig->rot.z = 0;
    fig->rot.y = fig->rot.z;
    fig->rot.x = fig->rot.z;
    fig->scale.y = (f32)((f64)fig->scale.y * 0.9);
    fig->scale.z = (f32)((f64)fig->scale.z * 0.9);
    fig->dlist_addr = CVL_SEG06_OFF_012AF8;
    fig->asset_id = gGameState.state_field_2B14;
    fig->flags |= 0x900U;
    memcpy(&fig->env_color, &gGameState.state_field_2B0C, sizeof(fig->env_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));

    memcpy(&seg_ptr, &seg_addr, sizeof(seg_ptr) < sizeof(seg_addr) ? sizeof(seg_ptr) : sizeof(seg_addr));
    fig->col_data = WorldGen_Step_0104(seg_ptr, fig->asset_id, 8);

    work->vel_x = 0.0f;
    work->vel_y = 0.0f;
    work->vel_z = 0.0f;
    work->speed_profile = (u16)actor->init_profile;
    work->target_angle = 0;
    work->tilt_target = 0;
    work->speed = 0.0f;
    work->move_angle = (s16)actor->init_angle;
    work->prev_x = fig->pos.x;
    work->delta_x = 0.0f;
    work->delta_z = 0.0f;
    work->life_timer = 3;
    work->prev_z = fig->pos.z;

    rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
    work->bounce_scale = (f32)((((f64)(f32)rand_val * 0.0001) * (f64)0.00416666688f) + 1.00833333333);

    if (StageCastleKeep_Leaf_0062(actor) == 0) {
        actor->destroy_cb(actor);
        return NULL;
    }

    GfxVfx_Step_0068(actor, 0);
    if (StageCastleKeep_Leaf_0072(actor) < 0) {
        actor->destroy_cb(actor);
        return NULL;
    }

    actor->flags |= 0x1000U;
    WorldGen_Leaf_0039(actor);

    player = StageCastleKeep_GetPlayerFigure();
    if ((f64)Archive_Step_0092(&fig->pos, &player->pos) < 200.0) {
        Archive_Math_0176(0x27D, &fig->pos);
    }

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    actor->state_stack[actor->state_depth].step++;
    StageCastleKeep_DispatchMainState(actor, actor->state_stack[actor->state_depth].state_id);
    return NULL;
}

void *StageCastleKeep_Math_0054(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work = actor->work;
    CastleKeepHitbox *hitbox = work->hitbox;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    StageCastleKeepCastleKeepFigure *player = StageCastleKeep_GetPlayerFigure();
    f32 dx;
    f32 dy;
    f32 dz;

    if (WorldGen_Leaf_0011(&fig->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        actor->state_stack[actor->state_depth].step++;
        StageCastleKeep_DispatchMainState(actor, actor->state_stack[actor->state_depth].state_id);
        return NULL;
    }

    work->status_flags &= CASTLE_KEEP_STATUS_MASK;
    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        if (work->life_timer == 3) {
            Archive_Math_0176(0x2C6, &fig->pos);
        }
        StageCastleKeep_Leaf_0077(actor, 25.0f);
        work->life_timer--;
        if (work->life_timer <= 0) {
            CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 5);
        }
    } else {
        StageCastleKeep_Leaf_0076(actor);
    }

    if (StageCastleKeep_Math_0068(actor) != 0) {
        work->vel_x = (f32)((f64)work->vel_x * 0.946666666667);
        work->vel_z = (f32)((f64)work->vel_z * 0.946666666667);
        work->speed = __osSdkHelper_118((work->vel_x * work->vel_x) + (work->vel_z * work->vel_z));
        work->status_flags |= CVL_FLAG_HIGH_BIT32;
    }

    memcpy(&fig->env_color, &gGameState.state_field_2B0C, sizeof(fig->env_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
    work->prev_x = fig->pos.x;
    work->prev_z = fig->pos.z;

    actor->state_depth = (s16)(actor->state_depth + 1);
    actor->state_stack[actor->state_depth].step++;
    StageCastleKeep_DispatchSubState(actor, actor->state_stack[actor->state_depth].state_id);
    actor->state_depth = (s16)(actor->state_depth - 1);

    dx = StageCastleKeep_AbsF32(player->pos.x - fig->pos.x);
    dy = StageCastleKeep_AbsF32(player->pos.y - fig->pos.y);
    dz = StageCastleKeep_AbsF32(player->pos.z - fig->pos.z);
    if ((f64)dx < 100.0 && (f64)dy < 100.0 && (f64)dz < 100.0) {
        hitbox->flags |= 0x100U;
    } else {
        hitbox->flags &= 0xFEFFU;
    }

    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        hitbox->flags &= 0xFEFFU;
        hitbox->flags &= 0xF7FFU;
    }

    fig->pos.x += work->vel_x;
    fig->pos.y += work->vel_y;
    fig->pos.z += work->vel_z;
    work->delta_x = fig->pos.x - work->prev_x;
    work->delta_z = fig->pos.z - work->prev_z;
    return NULL;
}

void StageCastleKeep_Leaf_0055(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work = actor->work;
    u32 rand_val;

    switch (work->speed_profile) {
    case CASTLE_KEEP_PROFILE_0:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.6) + 0.4) * 1.33333333333);
        break;
    case CASTLE_KEEP_PROFILE_1:
        break;
    case CASTLE_KEEP_PROFILE_2:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.45) + 0.55) * 1.33333333333);
        break;
    case CASTLE_KEEP_PROFILE_3:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.1) + 0.4) * 1.33333333333);
        break;
    case CASTLE_KEEP_PROFILE_4:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.4) + 0.6) * 1.33333333333);
        break;
    case CASTLE_KEEP_PROFILE_5:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.2) + 1.0) * 1.33333333333);
        break;
    case CASTLE_KEEP_PROFILE_6:
        rand_val = (u32)CoreObj_Leaf_0102(CASTLE_KEEP_RAND_RANGE);
        work->speed = (f32)(((((f64)(f32)rand_val * 0.0001) * 0.35) + 0.65) * 1.33333333333);
        break;
    default:
        break;
    }

    work->vel_x = -((f32)coss((u16)work->move_angle) / 32768.0f) * work->speed;
    work->vel_z = ((f32)sins((u16)work->move_angle) / 32768.0f) * work->speed;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageCastleKeep_Math_0056(void *node) {
    CastleKeepActor *actor = node;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    CastleKeepWork *work = actor->work;
    CastleKeepProbeScratch probe_scratch;
    Vec3f probe_pos;
    u16 back_angle = (u16)(work->move_angle + 0x8000);

    probe_pos.x = (f32)((f64)fig->pos.x - ((f64)((f32)coss(back_angle) / 32768.0f) * 8.5));
    probe_pos.y = fig->pos.y;
    probe_pos.z = (f32)(((f64)((f32)sins(back_angle) / 32768.0f) * 8.5) + (f64)fig->pos.z);

    if (StageCastleKeep_Math_0075(&probe_pos, 10.0f, &probe_scratch) != NULL) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageCastleKeep_Math_0057(void *node) {
    CastleKeepActor *actor = node;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *player = StageCastleKeep_GetPlayerFigure();
    CastleKeepProbeScratch probe_scratch;
    CastleKeepSurfaceHit *surface_hit = NULL;
    Vec3f probe_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 hit_type;

    probe_pos = fig->pos;
    work->vel_x = work->delta_x;
    work->vel_z = work->delta_z;

    dx = StageCastleKeep_AbsF32(player->pos.x - fig->pos.x);
    dy = StageCastleKeep_AbsF32(player->pos.y - fig->pos.y);
    dz = StageCastleKeep_AbsF32(player->pos.z - fig->pos.z);
    if ((f64)dx < 200.0 && (f64)dy < 40.0 && (f64)dz < 200.0) {
        GfxVfx_Step_0068(actor, 1);
    } else {
        GfxVfx_Step_0068(actor, 0);
    }

    hit_type = StageCastleKeep_Math_0064(&probe_pos, &probe_scratch, &surface_hit);
    switch (hit_type) {
    case CASTLE_KEEP_SURFACE_NONE:
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 4);
        return;
    case CASTLE_KEEP_SURFACE_DYNAMIC:
        StageCastleKeep_Math_0065(actor, surface_hit);
        work->vel_x = -((f32)coss((u16)work->move_angle) / 32768.0f) * work->speed;
        work->tilt_target = 0;
        work->vel_z = ((f32)sins((u16)work->move_angle) / 32768.0f) * work->speed;
        break;
    case CASTLE_KEEP_SURFACE_FLAT:
        StageCastleKeep_Leaf_0067(actor, surface_hit);
        break;
    case CASTLE_KEEP_SURFACE_SLOPE:
        StageCastleKeep_Leaf_0066(actor, surface_hit, 0);
        work->speed = 0.0f;
        work->move_angle = work->target_angle;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    default:
        break;
    }

    if ((f64)work->speed <= 0.0) {
        work->speed = 0.0f;
        work->move_angle = work->target_angle;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageCastleKeep_Math_0058(void *node) {
    CastleKeepActor *actor = node;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *player = StageCastleKeep_GetPlayerFigure();
    CastleKeepProbeScratch probe_scratch;
    CastleKeepSurfaceHit *surface_hit = NULL;
    Vec3f probe_pos;
    f32 dx;
    f32 dy;
    f32 dz;
    s32 hit_type;

    probe_pos = fig->pos;
    work->vel_x = work->delta_x;
    work->vel_z = work->delta_z;

    dx = StageCastleKeep_AbsF32(player->pos.x - fig->pos.x);
    dy = StageCastleKeep_AbsF32(player->pos.y - fig->pos.y);
    dz = StageCastleKeep_AbsF32(player->pos.z - fig->pos.z);
    if ((f64)dx < 200.0 && (f64)dy < 40.0 && (f64)dz < 200.0) {
        GfxVfx_Step_0068(actor, 1);
    } else {
        GfxVfx_Step_0068(actor, 0);
    }

    hit_type = StageCastleKeep_Math_0064(&probe_pos, &probe_scratch, &surface_hit);
    switch (hit_type) {
    case CASTLE_KEEP_SURFACE_NONE:
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        break;
    case CASTLE_KEEP_SURFACE_DYNAMIC:
        StageCastleKeep_Math_0065(actor, surface_hit);
        work->vel_x = -((f32)coss((u16)work->move_angle) / 32768.0f) * work->speed;
        work->tilt_target = 0;
        work->vel_z = ((f32)sins((u16)work->move_angle) / 32768.0f) * work->speed;
        break;
    case CASTLE_KEEP_SURFACE_FLAT:
        StageCastleKeep_Leaf_0067(actor, surface_hit);
        break;
    case CASTLE_KEEP_SURFACE_SLOPE:
        StageCastleKeep_Leaf_0066(actor, surface_hit, 0);
        work->speed = __osSdkHelper_118((work->delta_x * work->delta_x) + (work->delta_z * work->delta_z));
        break;
    default:
        break;
    }
}

s32 StageCastleKeep_Leaf_0059(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    f32 delta_x = work->delta_x;
    f32 delta_z = work->delta_z;
    f32 cur_vel_y;
    s16 target_pitch;
    s16 target_roll;

    work->vel_y = (f32)((f64)(work->vel_y + (-0.108888887f)) - (0.006 * (f64)work->vel_y));
    cur_vel_y = work->vel_y;
    GfxVfx_Step_0068(actor, 0);

    if ((f64)delta_z < 0.0) {
        delta_z = (f32)((f64)delta_z * -1.0);
        cur_vel_y = (f32)((f64)work->vel_y * -1.0);
    }
    if ((f64)delta_z == 0.0) {
        target_pitch = CASTLE_KEEP_DEFAULT_TILT;
    } else {
        target_pitch = (s16)CoreObj_Math_0112(-cur_vel_y, delta_z);
    }
    fig->rot.x = StageCastleKeep_StepAngle(fig->rot.x, target_pitch, CASTLE_KEEP_ANGLE_STEP);

    if ((f64)delta_x < 0.0) {
        delta_x = (f32)((f64)delta_x * -1.0);
        cur_vel_y = (f32)((f64)work->vel_y * -1.0);
    }
    if ((f64)delta_x == 0.0) {
        target_roll = CASTLE_KEEP_DEFAULT_TILT;
    } else {
        target_roll = (s16)CoreObj_Math_0112(cur_vel_y, delta_x);
    }
    fig->rot.z = StageCastleKeep_StepAngle(fig->rot.z, target_roll, CASTLE_KEEP_ANGLE_STEP);
    return 0;
}

void StageCastleKeep_Leaf_0060(void *node) {
    CastleKeepActor *actor = node;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    Vec3f fx_pos;
    Vec3f fx_scale;
    void *fx_handle;

    fx_pos.x = fig->pos.x;
    fx_pos.y = (f32)((f64)fig->pos.y + 12.5);
    fx_pos.z = fig->pos.z;
    fx_scale.x = 8.0f;
    fx_scale.y = 8.0f;
    fx_scale.z = 8.0f;

    fx_handle = UiSprite_Step_0113(0x1A, 0x1A, &fx_pos, 0x20000000);
    if (fx_handle != NULL) {
        UiSprite_Math_0138(fx_handle, &fx_scale, 0x2000);
    }

    actor->state_stack[actor->state_depth - 1].step = 0;
    CoreObj_Leaf_0037(actor->state_stack, &actor->state_depth);
}

void StageCastleKeep_Leaf_0061(void *node) {
    CastleKeepActor *actor = node;
    actor->destroy_cb(actor);
}

s32 StageCastleKeep_Leaf_0062(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    CastleKeepHitbox *hitbox;
    u32 mode_bits = 0;
    s16 dmg_primary = 0x5DC;
    s16 dmg_secondary = 0x514;

    memcpy(&mode_bits, &gWorkMem_0432, sizeof(mode_bits));
    if ((mode_bits & 0x10U) != 0U) {
        dmg_primary = 0x2BC;
        dmg_secondary = 0x3E8;
    }
    if ((mode_bits & 0x40U) != 0U) {
        dmg_primary = 0x7D0;
        dmg_secondary = 0x708;
    }

    hitbox = GfxVfx_Step_0012(fig, 0, 0xB00);
    if (hitbox == NULL) {
        return 0;
    }

    work->orig_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageCastleKeep_Step_0063;
    work->hitbox = hitbox;
    hitbox->type_flags = 0x4001U;
    hitbox->mode_flags = (u16)((hitbox->mode_flags & 0xF9FFU) | 0x400U);
    hitbox->mode_flags = (u16)((hitbox->mode_flags & 0xFFFCU) | 2U);
    hitbox->damage_a = dmg_primary;
    hitbox->damage_b = dmg_secondary;
    hitbox->active = 1;
    hitbox->offset_x = 0;
    hitbox->offset_y = 0;
    hitbox->offset_z = 0;
    hitbox->bound_min_x = 0.0f;
    hitbox->bound_radius = 100.0f;
    hitbox->bound_min_z = 0.0f;
    hitbox->bound_height = 140.0f;
    return 1;
}

void StageCastleKeep_Step_0063(void *node) {
    CastleKeepActor *actor = node;
    CastleKeepWork *work = actor->work;

    if (work->hitbox != NULL) {
        Flags_SetHighBit16(work->hitbox);
    }
    GfxVfx_Step_0087(actor);
    StageCastleKeep_Leaf_0074(actor);
    work->orig_destroy_cb(actor);
}

s32 StageCastleKeep_Math_0064(void *pos, void *scratch, void *out_hit) {
    CastleKeepSurfaceHit **hit_out = out_hit;
    CastleKeepSurfaceHit *hit;
    s32 surface_kind = 0;

    hit = StageCastleKeep_Math_0075(pos, 50.0f, scratch);
    *hit_out = hit;
    if (hit == NULL) {
        return CASTLE_KEEP_SURFACE_NONE;
    }

    if (hit->surface_obj != NULL) {
        if (Memory_IsInArenaBounds(hit->surface_obj) != 0) {
            surface_kind = CASTLE_KEEP_SURFACE_DYNAMIC;
        } else {
            surface_kind = CASTLE_KEEP_SURFACE_FLAT;
        }
    }
    if (surface_kind == CASTLE_KEEP_SURFACE_DYNAMIC) {
        return CASTLE_KEEP_SURFACE_DYNAMIC;
    }
    if (0.999 <= (f64)hit->normal_y) {
        return CASTLE_KEEP_SURFACE_FLAT;
    }
    return CASTLE_KEEP_SURFACE_SLOPE;
}

s32 StageCastleKeep_Math_0065(void *node, void *hit_ptr) {
    CastleKeepActor *actor = node;
    CastleKeepSurfaceHit *hit = hit_ptr;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    s32 surface_kind = 0;

    if (hit->surface_obj != NULL) {
        if (Memory_IsInArenaBounds(hit->surface_obj) != 0) {
            surface_kind = 1;
        } else {
            surface_kind = 2;
        }
    }

    if (surface_kind == 1) {
        CastleKeepSurfaceObj *surf = hit->surface_obj;
        CastleKeepProbeScratch probe_scratch;
        Vec3f probe_pos;
        s16 target_pitch;
        s16 target_roll;

        surf->on_contact(surf, fig);
        work->target_angle = surf->info->flow_angle;

        target_pitch = (s16)CoreObj_Math_0112(hit->normal_z, hit->normal_y);
        target_roll = (s16)CoreObj_Math_0112(-hit->normal_x, hit->normal_y);
        fig->rot.x = StageCastleKeep_StepAngle(fig->rot.x, target_pitch, CASTLE_KEEP_ANGLE_STEP);
        fig->rot.z = StageCastleKeep_StepAngle(fig->rot.z, target_roll, CASTLE_KEEP_ANGLE_STEP);

        work->speed = (f32)((f64)work->speed + (-0.0222222222222));
        if ((f64)work->speed <= 0.0) {
            work->speed = 0.0f;
        }
        if ((f64)hit->rel_height <= -10.0) {
            fig->pos.y = (f32)((f64)fig->pos.y - 0.1);
        }
        if (fig->pos.y < hit->surface_y) {
            fig->pos.y = hit->surface_y;
        }

        probe_pos.x = (f32)((f64)fig->pos.x - ((f64)((f32)coss((u16)work->move_angle) / 32768.0f) * 10.0));
        probe_pos.y = fig->pos.y;
        probe_pos.z = (f32)(((f64)((f32)sins((u16)work->move_angle) / 32768.0f) * 10.0) + (f64)fig->pos.z);
        if (StageCastleKeep_Math_0075(&probe_pos, 10.0f, &probe_scratch) == NULL) {
            fig->pos.y = (f32)((f64)fig->pos.y - 0.183333333333);
        }
        if (fig->pos.y < hit->surface_y) {
            fig->pos.y = hit->surface_y;
        }
    }

    return 0;
}

s32 StageCastleKeep_Leaf_0066(void *node, void *hit_ptr, s32 unused_mode) {
    CastleKeepActor *actor = node;
    CastleKeepSurfaceHit *hit = hit_ptr;
    CastleKeepWork *work = actor->work;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;
    s16 target_pitch;
    s16 target_roll;
    f32 abs_nz;

    (void)unused_mode;
    target_pitch = (s16)CoreObj_Math_0112(hit->normal_z, hit->normal_y);
    target_roll = (s16)CoreObj_Math_0112(-hit->normal_x, hit->normal_y);

    abs_nz = StageCastleKeep_AbsF32(hit->normal_z);
    if (0.1 < (f64)abs_nz) {
        s16 cur_rot = fig->rot.x;
        s16 tgt = work->tilt_target;

        if (tgt < cur_rot) {
            f32 abs_vz = StageCastleKeep_AbsF32(work->vel_z);
            fig->rot.x = (s16)(cur_rot - (s32)(512.0f * abs_vz));
            tgt = work->tilt_target;
            if (fig->rot.x < tgt) {
                fig->rot.x = tgt;
            }
        } else if (cur_rot < tgt) {
            f32 abs_vz = StageCastleKeep_AbsF32(work->vel_z);
            fig->rot.x = (s16)(cur_rot + (s32)(512.0f * abs_vz));
            tgt = work->tilt_target;
            if (tgt < fig->rot.x) {
                fig->rot.x = tgt;
            }
        }

        if (work->tilt_target == fig->rot.x) {
            s32 abs_tgt = StageCastleKeep_AbsS32(work->tilt_target);
            s32 abs_pitch = StageCastleKeep_AbsS32(target_pitch);
            s16 scaled_pitch = (s16)(s32)((f64)target_pitch * 0.6);
            s32 abs_scaled = StageCastleKeep_AbsS32(scaled_pitch);

            if (((abs_scaled + abs_pitch) / 2) < abs_tgt) {
                work->tilt_target = scaled_pitch;
            } else {
                work->tilt_target = target_pitch;
            }
        }
        work->vel_x = 0.0f;
    } else {
        s16 cur_rot = fig->rot.z;
        s16 tgt = work->tilt_target;

        if (tgt < cur_rot) {
            f32 abs_vx = StageCastleKeep_AbsF32(work->vel_x);
            fig->rot.z = (s16)(cur_rot - (s32)(512.0f * abs_vx));
            tgt = work->tilt_target;
            if (fig->rot.z < tgt) {
                fig->rot.z = tgt;
            }
        } else if (cur_rot < tgt) {
            f32 abs_vx = StageCastleKeep_AbsF32(work->vel_x);
            fig->rot.z = (s16)(cur_rot + (s32)(512.0f * abs_vx));
            tgt = work->tilt_target;
            if (tgt < fig->rot.z) {
                fig->rot.z = tgt;
            }
        }

        if (work->tilt_target == fig->rot.z) {
            s32 abs_tgt = StageCastleKeep_AbsS32(work->tilt_target);
            s32 abs_roll = StageCastleKeep_AbsS32(target_roll);
            s16 scaled_roll = (s16)(s32)((f64)target_roll * 0.6);
            s32 abs_scaled = StageCastleKeep_AbsS32(scaled_roll);

            if (((abs_scaled + abs_roll) / 2) < abs_tgt) {
                work->tilt_target = scaled_roll;
            } else {
                work->tilt_target = target_roll;
            }
        }
        work->vel_z = 0.0f;
    }

    work->vel_x *= work->bounce_scale;
    work->vel_z *= work->bounce_scale;
    fig->pos.y = hit->surface_y;
    return 0;
}

s32 StageCastleKeep_Leaf_0067(void *node, void *hit_ptr) {
    CastleKeepActor *actor = node;
    CastleKeepSurfaceHit *hit = hit_ptr;
    StageCastleKeepCastleKeepFigure *fig = actor->figure;

    fig->rot.x = 0;
    fig->rot.z = 0;
    fig->pos.y = hit->surface_y;
    return 0;
}
