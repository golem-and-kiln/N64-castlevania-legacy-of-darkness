/* Particle trail, burst emitter, and ambient visual effect behavior helpers. */

#include <string.h>
#include "game_api.h"
#include "actor/entity_behavior_alpha.h"

static f32 Actor_GetFrameScale(void) {
    f32 frame_scale = 0.0f;

    memcpy(&frame_scale, &gWorkMem_0394, sizeof(frame_scale));
    return frame_scale;
}

static const ActorGameTimingView *Actor_GetTimingView(void) {
    void *raw = &gGameState;

    return raw;
}

static void Actor_DispatchState(void *node, void *table_raw) {
    ActorVfxNode *vfx = node;
    const ActorStateDispatchFn *table = table_raw;

    if (vfx->data == NULL) {
        UiSprite_Step_0153(node);
        return;
    }
    table[vfx->state_index](node);
}

static u32 Actor_StepTrailAlpha(u32 color_word, u32 fade_step) {
    u32 alpha = color_word & 0xFFU;

    if (alpha >= fade_step) {
        return ((alpha - fade_step) & 0xFFU) + (color_word & ~0xFFU);
    }
    return color_word;
}

static void Actor_UpdateTrailSlot(
    ActorTrailController *ctrl,
    s32 slot_idx,
    const Vec3f *delta,
    const ActorGameTimingView *timing,
    u32 fade_step,
    u32 seg06_off
) {
    ActorFigureModel *trail = ctrl->trail_figs[slot_idx];
    f32 dt = timing->dt_num / timing->dt_den;
    u32 seg_addr;
    void *seg_ptr = NULL;
    const ActorSeg06Header *seg_hdr;

    trail->pos.x += delta->x * ctrl->trail_scales[slot_idx];
    trail->pos.z += delta->z * ctrl->trail_scales[slot_idx];
    trail->scale.x = (f32)((f64)trail->scale.x + (0.02 * (f64)dt));
    trail->scale.y = (f32)((f64)trail->scale.y + (0.02 * (f64)dt));
    trail->scale.z = (f32)((f64)trail->scale.z + (0.02 * (f64)dt));
    ctrl->trail_scales[slot_idx] = (f32)((f64)ctrl->trail_scales[slot_idx] * ((-0.2 * (f64)dt) + 1.0));
    if ((f64)ctrl->trail_scales[slot_idx] < 1.0) {
        trail->pos.y = (f32)((f64)trail->pos.y + ((f64)dt * 0.5));
    }

    trail->color_a = Actor_StepTrailAlpha(trail->color_a, fade_step);
    trail->color_b = Actor_StepTrailAlpha(trail->color_b, fade_step);

    seg_addr = (u32)timing->seg06_base + (seg06_off & 0xFFFFFFU);
    memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr));
    seg_hdr = seg_ptr;
    if ((s32)trail->anim_frame >= ((s32)seg_hdr->frame_count - 2)) {
        trail->anim_frame = 0;
    } else {
        trail->anim_frame = (u16)(trail->anim_frame + 1U);
    }

    if ((trail->color_a & 0xFFU) < fade_step) {
        CoreObj_Step_0117(trail, 0);
        ctrl->trail_figs[slot_idx] = NULL;
    }
}

static s32 Actor_FindFreeTrailSlot(const ActorTrailController *ctrl, s16 start_idx, s16 end_idx) {
    s16 i;

    for (i = start_idx; i < end_idx; i++) {
        if (ctrl->trail_figs[i] == NULL) {
            return i;
        }
    }
    return 8;
}

static void Actor_SpawnTrailFigure(
    void *node,
    ActorTrailController *ctrl,
    s32 slot_idx,
    u32 seg06_off,
    u32 palette_offset,
    const ActorGameTimingView *timing
) {
    ActorFigureModel *trail = CoreObj_Math_0131(0x10, ctrl->target_fig);
    f32 scale;

    ctrl->trail_figs[slot_idx] = trail;
    if (trail == NULL) {
        return;
    }

    trail->draw_list = seg06_off | 0x40000000U;
    trail->render_mode = 0xB2;
    trail->palette_offset = palette_offset;
    trail->type_id |= 0x200U;
    trail->flags |= 0x1060U;
    trail->anim_frame = 0;
    trail->pos.x = ctrl->prev_x;
    trail->pos.y = ctrl->target_fig->pos.y;
    trail->pos.z = ctrl->prev_z;

    scale = 0.01f + (f32)(((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 50.0) / 1000.0);
    trail->scale.x = scale;
    trail->scale.y = scale;
    trail->scale.z = scale;

    CoreMath_Leaf_0187(trail, 0, UiSprite_Step_0143(node, 0x800U));
    CoreMath_Leaf_0187(trail, 1, UiSprite_Step_0143(node, 0x400U));
    ctrl->trail_scales[slot_idx] = (timing->dt_num / timing->dt_den) * 4.0f;
}

static f32 Actor_RandomJitter(f32 denom) {
    return (f32)((((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 4.0) / (f64)denom) - (f64)(2.0f / denom));
}

s32 ActorCore_Math_0016(void *node) {
    ActorTrailController *ctrl = UiSprite_Step_0162(node);
    const ActorGameTimingView *timing = Actor_GetTimingView();
    Vec3f target_pos;
    Vec3f prev_pos;
    Vec3f delta;
    s16 i;
    s32 slot_idx;
    void *palette_ptr = &gStaticData_0296;
    u32 palette_addr = 0;
    u32 palette_offset;

    UiSprite_Step_0160(node);
    CoreMath_Step_0098(ctrl->target_fig);

    target_pos.x = ctrl->target_fig->world_x;
    target_pos.y = 0.0001f;
    target_pos.z = ctrl->target_fig->world_z;

    prev_pos.x = ctrl->prev_x;
    prev_pos.y = 0.0001f;
    prev_pos.z = ctrl->prev_z;

    ctrl->timer += 1.0f;
    ActorCore_Leaf_0039(&delta, &target_pos, &prev_pos, 0);

    if (((f64)(target_pos.x - prev_pos.x) == 0.0) && ((f64)(target_pos.z - prev_pos.z) == 0.0)) {
        delta.x = 0.0f;
        delta.y = 0.0f;
        delta.z = 0.0f;
    }

    for (i = 0; i < 7; i++) {
        if (ctrl->trail_figs[i] != NULL) {
            if (i < 5) {
                Actor_UpdateTrailSlot(ctrl, i, &delta, timing, 0x30U, CVL_SEG06_OFF_03C730);
            } else {
                Actor_UpdateTrailSlot(ctrl, i, &delta, timing, 0x18U, CVL_SEG06_OFF_03CE20);
            }
        }
    }

    if (ctrl->timer < (ctrl->interval * timing->frame_scale)) {
        ctrl->prev_x = target_pos.x;
        ctrl->prev_z = target_pos.z;
        return 0;
    }

    slot_idx = Actor_FindFreeTrailSlot(ctrl, 0, 5);
    if (slot_idx == 8) {
        return 0;
    }

    ctrl->prev_x = target_pos.x;
    ctrl->prev_z = target_pos.z;
    ctrl->timer = 0.0f;
    ctrl->interval = (f32)((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 2.0);

    memcpy(&palette_addr, &palette_ptr, sizeof(palette_addr));
    palette_offset = palette_addr & 0xFFFFFFU;
    Actor_SpawnTrailFigure(node, ctrl, slot_idx, CVL_SEG06_OFF_03C730, palette_offset, timing);

    if (ctrl->trail_figs[slot_idx] != NULL) {
        if ((CoreObj_Leaf_0102(0) % 5) == 0) {
            s32 extra_slot = Actor_FindFreeTrailSlot(ctrl, 5, 7);

            if (extra_slot != 8) {
                Actor_SpawnTrailFigure(node, ctrl, extra_slot, CVL_SEG06_OFF_03CE20, palette_offset, timing);
            }
        }
    }

    return 0;
}

void *ActorCore_Leaf_0017(s16 kind, void *pos, void *dir, f32 speed) {
    ActorVfxNode *vfx = UiSprite_Step_0114(0, 0, 0, pos, NULL, 0x20000000);
    ActorTrailParams *params;
    const Vec3f *dir_vec = dir;

    if (vfx == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(vfx, ActorCore_Leaf_0018);
    params = vfx->data;
    params->kind_val = (f32)kind;
    params->dir = *dir_vec;
    params->speed = speed;
    params->duration = 8.0f;
    params->spread = 5.0f;
    params->spawn_rate = 2.0f;

    UiSprite_Step_0144(vfx, 0, 0x800U);
    UiSprite_Step_0144(vfx, 0, 0x400U);
    UiSprite_Step_0151(vfx, 8, 0x40U);
    UiSprite_Step_0151(vfx, 0x4000, 0x80U);
    UiSprite_Step_0147(vfx, (u16)(u32)(((f64)params->duration + 1.0) * (f64)Actor_GetFrameScale()));
    return vfx;
}

void ActorCore_Leaf_0018(void *node) {
    Actor_DispatchState(node, &gStaticData_0384);
}

void ActorCore_Leaf_0019(void *node) {
    ActorVfxNode *vfx = node;
    ActorTrailParams *params = vfx->data;
    ActorFigureModel *fig;
    Vec3f spawn_pos;
    Vec3f child_scale;
    f32 frame_scale = Actor_GetFrameScale();
    u16 chance_bound;
    s16 kind_id;
    ActorVfxNode *child;
    ActorTrailParams *child_params;
    f32 denom;

    if ((vfx->state_flags & 8U) != 0U) {
        return;
    }

    fig = UiSprite_Step_0160(node);
    spawn_pos = fig->pos;
    chance_bound = (u16)(u32)(((params->spawn_rate * params->spawn_rate) / 3.0f) * frame_scale);
    if ((f32)(u32)CoreObj_Leaf_0102((s32)chance_bound) != 0.0f) {
        return;
    }

    kind_id = (s16)params->kind_val;
    child = UiSprite_Step_0114(0, kind_id, kind_id, &spawn_pos, node, 0x20000000);
    if (child == NULL) {
        return;
    }

    UiSprite_Step_0152(child, ActorCore_Leaf_0020);
    if (UiSprite_Step_0143(node, 0x800U) == 0) {
        UiSprite_Step_0144(child, -1, 0x800U);
    } else {
        UiSprite_Step_0144(child, UiSprite_Step_0143(node, 0x800U), 0x800U);
    }
    if (UiSprite_Step_0143(node, 0x400U) == 0) {
        UiSprite_Step_0144(child, -0x90, 0x400U);
    } else {
        UiSprite_Step_0144(child, UiSprite_Step_0143(node, 0x400U), 0x400U);
    }

    UiSprite_Step_0151(child, 0x1000, 0x40U);
    UiSprite_Step_0151(child, 0x4000, 0x80U);
    UiSprite_Step_0147(child, (u16)(u32)(((f32)(u32)CoreObj_Leaf_0102(2) + 10.0f) * frame_scale));
    UiSprite_Step_0145(child, (u8)(u32)(10.0f * frame_scale));

    child_params = child->data;
    child_params->speed = params->speed / 3.0f;
    child_params->duration = params->duration / 2.0f;

    denom = params->spread * 10.0f;
    child_params->dir.x = params->dir.x + Actor_RandomJitter(denom);
    denom = params->spread * 10.0f;
    child_params->dir.y = params->dir.y + Actor_RandomJitter(denom);
    denom = params->spread * 10.0f;
    child_params->dir.z = params->dir.z + Actor_RandomJitter(denom);

    child_scale.x = fig->scale.x + (f32)(((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 10.0) / 150.0);
    child_scale.y = fig->scale.y + (f32)(((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 10.0) / 150.0);
    child_scale.z = fig->scale.z + (f32)(((f64)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 10.0) / 150.0);
    UiSprite_Math_0138(child, &child_scale, 0x8000U);
}

void ActorCore_Leaf_0020(void *node) {
    Actor_DispatchState(node, &gStaticData_0385);
}

void ActorCore_Leaf_0021(void *node) {
    ActorVfxNode *vfx = node;
    ActorTrailParams *params = vfx->data;
    ActorFigureModel *fig = UiSprite_Step_0160(node);
    const ActorGameTimingView *timing = Actor_GetTimingView();
    f32 dt = timing->dt_num / timing->dt_den;
    f64 scale_mul = (0.02 * (f64)dt) + 1.0;
    f32 dur_scaled;

    fig->pos.x += params->dir.x * params->speed * dt;
    fig->pos.y += params->dir.y * params->speed * dt;
    fig->pos.z += params->dir.z * params->speed * dt;

    fig->scale.x = (f32)((f64)fig->scale.x * scale_mul);
    fig->scale.y = (f32)((f64)fig->scale.y * scale_mul);
    fig->scale.z = (f32)((f64)fig->scale.z * scale_mul);

    dur_scaled = params->duration * timing->frame_scale;
    params->speed = (f32)((f64)params->speed / (1.0 + (f64)((2.0f * dt) / (dur_scaled * dur_scaled))));
    if (params->speed < 0.5f) {
        UiSprite_Step_0151(node, 8, 0x80U);
        fig->pos.y += 1.2f * (timing->dt_num / timing->dt_den) * fig->scale.y;
    }
}

s32 ActorCore_Leaf_0022(void *node, f32 duration, f32 spread, f32 spawn_rate) {
    ActorVfxNode *vfx = node;
    ActorTrailParams *params;
    const ActorGameTimingView *timing;
    f32 dt;

    if (vfx != NULL) {
        timing = Actor_GetTimingView();
        dt = timing->dt_num / timing->dt_den;
        params = vfx->data;
        params->duration = (f32)((((f64)duration - 1.0) * (f64)dt) + 1.0);
        params->spread = spread;
        params->spawn_rate = spawn_rate;
        if (params->duration == 0.0f) {
            params->duration = (f32)(((f64)dt * 4.0) + 1.0);
        }
        if (params->spread == 0.0f) {
            params->spread = 5.0f;
        }
        if (params->spawn_rate == 0.0f) {
            params->spawn_rate = 2.0f;
        }
    }
    return 0;
}

void ActorCore_Leaf_0023(void *node, void *dir) {
    ActorVfxNode *vfx = node;
    ActorTrailParams *params;
    const Vec3f *dir_vec = dir;

    if (vfx != NULL) {
        params = vfx->data;
        params->dir = *dir_vec;
    }
}

void *ActorCore_Leaf_0024(s16 kind, void *pos, f32 spread, f32 speed) {
    ActorVfxNode *vfx = UiSprite_Step_0114(0, kind, kind, pos, NULL, 0x20000000);
    ActorBurstParams *params;

    if (vfx == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(vfx, ActorCore_Leaf_0025);
    params = vfx->data;
    params->dir.x = 0.0f;
    params->dir.y = 1.0f;
    params->dir.z = 0.0f;
    params->speed = speed / 3.0f;
    params->spread = spread / 2.0f;
    params->gravity = 0.3f;

    if (speed == 0.0f) {
        params->speed = 2.0f;
    }
    if (spread == 0.0f) {
        params->spread = 2.0f;
    }

    UiSprite_Step_0144(vfx, -1, 0x800U);
    UiSprite_Step_0144(vfx, -0x90, 0x400U);
    UiSprite_Step_0151(vfx, 0x4000, 0x80U);
    UiSprite_Step_0147(vfx, (u16)(u32)((f32)(CoreObj_Leaf_0102(2) + 10) * Actor_GetFrameScale()));
    UiSprite_Step_0151(vfx, 0x1000, 0x40U);
    return vfx;
}

void ActorCore_Leaf_0025(void *node) {
    Actor_DispatchState(node, &gStaticData_0386);
}

void ActorCore_Leaf_0026(void *node) {
    ActorVfxNode *vfx = node;
    ActorBurstParams *params = vfx->data;
    ActorFigureModel *fig = UiSprite_Step_0160(node);
    const ActorGameTimingView *timing = Actor_GetTimingView();
    f32 dt = timing->dt_num / timing->dt_den;
    f64 scale_mul = (0.02 * (f64)dt) + 1.0;
    f32 spread_scaled;

    fig->pos.x += params->dir.x * params->speed * dt;
    fig->pos.y += params->dir.y * params->speed * dt;
    fig->pos.z += params->dir.z * params->speed * dt;

    fig->scale.x = (f32)((f64)fig->scale.x * scale_mul);
    fig->scale.y = (f32)((f64)fig->scale.y * scale_mul);
    fig->scale.z = (f32)((f64)fig->scale.z * scale_mul);

    spread_scaled = params->spread * timing->frame_scale;
    params->speed = (f32)((f64)params->speed / (1.0 + (f64)((2.0f * dt) / (spread_scaled * spread_scaled))));
    if (params->speed < 0.5f) {
        UiSprite_Step_0151(node, 8, 0x80U);
        fig->pos.y += params->gravity * (timing->dt_num / timing->dt_den);
    }
}

void ActorCore_Leaf_0027(void *node, f32 gravity) {
    ActorVfxNode *vfx = node;
    ActorBurstParams *params;

    if (vfx != NULL) {
        params = vfx->data;
        params->gravity = gravity;
    }
}

void ActorCore_Leaf_0028(void *node, void *dir) {
    ActorVfxNode *vfx = node;
    ActorBurstParams *params;
    const Vec3f *dir_vec = dir;

    if (vfx != NULL) {
        params = vfx->data;
        params->dir = *dir_vec;
    }
}

void *ActorCore_Leaf_0029(void *parent_unused, s16 kind, f32 interval) {
    void *default_pos_raw = &gStaticData_0387;
    const Vec3f *default_pos = default_pos_raw;
    Vec3f spawn_pos = *default_pos;
    Vec3f scale_vec;
    ActorVfxNode *vfx;
    ActorAmbientController *ctrl;
    const ActorGameTimingView *timing;
    ActorFigureModel *fig;

    if (parent_unused == NULL) {
        return NULL;
    }

    vfx = UiSprite_Step_0114(0, 0, 0, &spawn_pos, NULL, 0x20800000);
    if (vfx == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(vfx, ActorCore_Leaf_0030);
    ctrl = UiSprite_Step_0162(vfx);
    if (ctrl == NULL) {
        UiSprite_Step_0154(vfx);
        return NULL;
    }

    timing = Actor_GetTimingView();
    ctrl->kind = kind;
    ctrl->elapsed = 0.0f;
    ctrl->phase = 0.0f;
    ctrl->interval = interval;
    ctrl->dt = (f32)(f64)(timing->dt_num / timing->dt_den);
    ctrl->param_20 = 10.58f;
    ctrl->param_24 = 3.7f;
    ctrl->param_28 = 15.0f;
    ctrl->param_2C = 0.2f;
    ctrl->param_30 = 0.05f;
    ctrl->param_34 = 30.0f;

    scale_vec.x = 1.0f;
    scale_vec.y = 1.0f;
    scale_vec.z = 1.0f;
    UiSprite_Math_0138(vfx, &scale_vec, 0x8000U);
    UiSprite_Step_0151(vfx, 2, 0x40U);
    UiSprite_Step_0144(vfx, 0, 0x800U);
    UiSprite_Step_0144(vfx, 0, 0x400U);

    fig = UiSprite_Step_0160(vfx);
    if (fig != NULL) {
        CoreMath_Step_0098(fig);
        ctrl->origin_x = fig->pos.x;
        ctrl->origin_z = fig->pos.z;
    } else {
        ctrl->origin_x = 0.0f;
        ctrl->origin_z = 0.0f;
    }
    return vfx;
}

void ActorCore_Leaf_0030(void *node) {
    Actor_DispatchState(node, &gStaticData_0388);
}
