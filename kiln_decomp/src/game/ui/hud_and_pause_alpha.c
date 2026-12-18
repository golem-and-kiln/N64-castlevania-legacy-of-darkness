/* HUD, camera-follow, and keyframe motion interpolation helpers. */
#include "game_api.h"
#include "ui/hud_and_pause_alpha.h"

#define HUD_DEG_TO_BINANGLE 182.0444
#define HUD_SMOOTH_FACTOR   0.0833333333333
#define HUD_ANGLE_QUARTER   0x4000
#define HUD_ANGLE_WRAP      0xC000
#define HUD_NODE_CHAIN_FLAG 0x1000
#define HUD_FLAG_ROTATE     0x01U
#define HUD_FLAG_RESET      0x10U
#define HUD_DRAW_CLEAR_MASK 0x80CU
#define HUD_DRAW_BIT_2      0x04U
#define HUD_DRAW_BIT_3      0x08U

static u32 hud_f64_to_u32_clamped(f64 value) {
    if (!(value > -1.0) || (value >= 4294967296.0)) {
        return (u32)-1;
    }
    if (value < 0.0) {
        return 0U;
    }
    return (u32)value;
}

static f32 hud_pack_s16_to_f32(s16 value) {
    s32 raw = value;
    f32 bits = 0.0f;

    memcpy(&bits, &raw, sizeof(bits));
    return bits;
}

static s16 hud_unpack_f32_to_s16(f32 bits) {
    s32 raw = 0;

    memcpy(&raw, &bits, sizeof(raw));
    return (s16)raw;
}

static HudMotionTarget *hud_find_yaw_owner(HudMotionTarget *target) {
    HudMotionTarget *owner = target;
    HudMotionTarget *cur = target->parent;

    while ((cur != NULL) && ((cur->kind_id & HUD_NODE_CHAIN_FLAG) != 0) && (cur->parent != NULL)) {
        owner = cur;
        cur = cur->parent;
    }
    return owner;
}

static void hud_init_motion_deltas(const HudMotionSegment *seg, HudMotionState *state) {
    state->base_x = (f32)(seg->end_x - seg->start_x);
    state->delta_y = (f32)(seg->end_y - seg->start_y);
    state->base_z = (f32)(seg->end_z - seg->start_z);
    state->duration = (f32)(seg->end_frame - seg->start_frame);
    if (state->duration == 0.0f) {
        state->duration = 1.0f;
    }
}

static u32 hud_atan2_to_binangle(f32 dz, f32 dx) {
    f32 scaled = ((f32)CoreObj_Math_0112(dz, dx) / 32768.0f) * 32767.0f;

    return hud_f64_to_u32_clamped((f64)scaled);
}

static void hud_step_yaw_quarter(s16 *angle_out, s32 target_angle) {
    s16 cur_angle = *angle_out;
    s16 delta = (s16)(target_angle - (s32)cur_angle);

    if (delta <= HUD_ANGLE_QUARTER) {
        *angle_out = (s16)(cur_angle + (delta / 4));
        return;
    }
    *angle_out = (s16)(cur_angle - ((delta - HUD_ANGLE_WRAP) / 4));
}

static void hud_update_segment_draw_flags(HudTimelineObj *obj, const HudMotionSegment *seg, s32 cur_frame) {
    if (seg->start_frame == cur_frame) {
        obj->draw_ctrl->draw_flags &= ~HUD_DRAW_CLEAR_MASK;
    }
    if (seg->end_frame == cur_frame) {
        obj->draw_ctrl->draw_flags |= HUD_DRAW_BIT_2;
        obj->draw_ctrl->draw_flags |= HUD_DRAW_BIT_3;
    }
}

s32 UiHud_Leaf_0027(void *segment_ptr) {
    const HudMotionSegment *seg = segment_ptr;
    void *raw_cur = &gWorkMem_0433;
    const s16 *cur_frame_ptr = raw_cur;
    s16 cur_frame = *cur_frame_ptr;
    s16 start_frame = seg->start_frame;
    s16 end_frame = seg->end_frame;

    if (start_frame == end_frame) {
        return 1;
    }
    if (start_frame < end_frame) {
        if ((cur_frame >= start_frame) && (cur_frame <= end_frame)) {
            return 1;
        }
        return 0;
    }
    if ((cur_frame >= start_frame) || (cur_frame <= end_frame)) {
        return 1;
    }
    return 0;
}

void *UiHud_Step_0028(u16 kind_id) {
    void *raw_parent = &gWorkMem_0455;
    void *const *parent_ptr = raw_parent;

    return ObjectNode_CreateChild(*parent_ptr, (s32)kind_id);
}

void UiHud_Leaf_0029(void *target_ptr, f32 x, f32 y, f32 z) {
    HudMotionTarget *target = target_ptr;

    target->pos.x = x;
    target->pos.y = y;
    target->pos.z = z;
}

void UiHud_Leaf_0030(void *segment_ptr, void *target_ptr) {
    const HudMotionSegment *seg = segment_ptr;
    HudMotionTarget *target = target_ptr;

    target->pos.x = (f32)seg->end_x;
    target->pos.y = (f32)seg->end_y;
    target->pos.z = (f32)seg->end_z;
}

void UiHud_Math_0031(void *segment_ptr, void *target_ptr, s32 unused_a2, s32 unused_a3) {
    const HudMotionSegment *seg = segment_ptr;
    HudMotionTarget *target = target_ptr;

    (void)unused_a2;
    (void)unused_a3;

    target->pos.x = (f32)seg->end_x;
    target->pos.y = (f32)seg->end_y;
    target->pos.z = (f32)seg->end_z;
    if (seg->mode == 1) {
        target->yaw = (s16)hud_f64_to_u32_clamped((f64)seg->param * HUD_DEG_TO_BINANGLE);
        return;
    }
    target->yaw = (s16)hud_atan2_to_binangle(-(f32)(seg->end_z - seg->start_z), (f32)(seg->end_x - seg->start_x));
}

void *UiHud_Step_0032(s16 kind_id, u16 tag_id, s32 active_id) {
    HudMotionTarget *node = CoreObj_Step_0056((s32)kind_id);

    while (node != NULL) {
        if (node->tag->id == tag_id) {
            node->active_id = active_id;
            return node;
        }
        node = CoreObj_Leaf_0055((s32)kind_id, node);
    }
    return NULL;
}

void UiHud_Math_0033(void *yaw_ptr, f32 vel_x, f32 vel_z, s32 unused_a3) {
    (void)unused_a3;
    hud_step_yaw_quarter(yaw_ptr, (s32)hud_atan2_to_binangle(-vel_z, vel_x));
}

s32 UiHud_Leaf_0034(f32 angle_bits, void *yaw_ptr) {
    s16 angle_deg = hud_unpack_f32_to_s16(angle_bits);
    s32 target_angle = (s32)hud_f64_to_u32_clamped((f64)angle_deg * HUD_DEG_TO_BINANGLE);

    hud_step_yaw_quarter(yaw_ptr, target_angle);
    return 0;
}

s32 UiHud_Leaf_0035(f32 angle_bits, void *yaw_ptr, f32 step_div) {
    s16 *angle_out = yaw_ptr;
    s16 angle_deg = hud_unpack_f32_to_s16(angle_bits);
    s16 cur_angle = *angle_out;
    s32 target_angle = (s32)hud_f64_to_u32_clamped((f64)angle_deg * HUD_DEG_TO_BINANGLE);
    s16 delta = (s16)(target_angle - cur_angle);

    if (delta <= HUD_ANGLE_QUARTER) {
        *angle_out = (s16)((s32)((f32)cur_angle + ((f32)delta / step_div)));
        return 0;
    }
    *angle_out = (s16)((s32)((f32)cur_angle - ((f32)(delta - HUD_ANGLE_WRAP) / step_div)));
    return 0;
}

void UiHud_Step_0036(void *yaw_ptr, f32 vel_x, f32 vel_z, void *segment_ptr) {
    const HudMotionSegment *seg = segment_ptr;

    if (seg->mode == 1) {
        UiHud_Leaf_0034(hud_pack_s16_to_f32(seg->param), yaw_ptr);
        return;
    }
    UiHud_Math_0033(yaw_ptr, vel_x, vel_z, 0);
}

s32 UiHud_Leaf_0037(void *obj_ptr, s32 start_frame, s32 end_frame, s8 step, u16 max_frame) {
    const HudTimelineObj *obj = obj_ptr;
    u16 cur_frame = obj->frame;
    u32 min_bound = (u32)start_frame & 0xFFFFU;
    u32 max_bound = (u32)end_frame & 0xFFFFU;
    HudAnimSlot *slot;
    u16 anim_frame;

    if ((cur_frame < min_bound) || (cur_frame > max_bound)) {
        return 0;
    }
    slot = obj->anim_holder->slot;
    anim_frame = slot->anim_frame;
    if (step < 0) {
        if (anim_frame < 9U) {
            if (anim_frame > 0U) {
                slot->anim_frame = (u16)(anim_frame - 1U);
            }
        } else {
            s32 next = (s32)anim_frame + (s32)step;
            slot->anim_frame = (next < 8) ? 8U : (u16)next;
        }
    } else if (anim_frame < 8U) {
        slot->anim_frame = (u16)(anim_frame + 1U);
    } else if (max_frame != anim_frame) {
        s32 next = (s32)anim_frame + (s32)step;
        slot->anim_frame = ((s32)max_frame < next) ? max_frame : (u16)next;
    }
    return 0;
}

void UiHud_Math_0038(void *cam_ptr, void *follow_ptr) {
    HudCameraView *cam = cam_ptr;
    HudCameraFollow *follow = follow_ptr;
    u16 yaw = (u16)follow->target_rot->y;
    f32 target_x = ((f32)coss(yaw) / 32768.0f) * 2.0f;
    f32 sin_norm = (f32)(-sins(yaw)) / 32768.0f;
    f32 prev_x = follow->offset_x;
    f32 prev_z = follow->offset_z;
    f32 prev_y;

    follow->offset_x = (f32)((f64)prev_x + ((f64)(target_x - prev_x) * HUD_SMOOTH_FACTOR));
    follow->offset_z = (f32)((f64)prev_z + ((f64)((sin_norm * 2.0f) - prev_z) * HUD_SMOOTH_FACTOR));
    prev_y = cam->eye.y;
    cam->eye.x = follow->target_pos->x + follow->offset_x;
    cam->eye.z = follow->target_pos->z + follow->offset_z;
    cam->eye.y = prev_y + ((follow->target_pos->y + follow->offset_y) - prev_y);
}

s32 UiHud_Leaf_0039(s16 mode) {
    void *raw_gs = &gGameState;
    HudViewportState *gs = raw_gs;

    if ((gs->delta_x != 0) || (gs->delta_w != 0) || ((gs->transition_c + gs->transition_a + gs->transition_b) != 0)) {
        return 0;
    }
    if (gs->layout_mode != 0) {
        if (mode == 0) {
            if ((gs->screen_x == 0x30) && (gs->screen_w == 0x14A)) {
                gs->delta_x = (s16)(gs->delta_x - 0x20);
                gs->delta_w = (s16)(gs->delta_w + 0x16);
            }
        } else if ((mode == 1) && (gs->screen_x == 0x10) && (gs->screen_w == 0x160)) {
            gs->delta_x = (s16)(gs->delta_x + 0x20);
            gs->delta_w = (s16)(gs->delta_w - 0x16);
        }
    } else if (mode == 0) {
        if ((gs->screen_x == 0x20) && (gs->screen_w == 0xDA)) {
            gs->delta_x = (s16)(gs->delta_x - 0x18);
            gs->delta_w = (s16)(gs->delta_w + 0x0E);
        }
    } else if ((mode == 1) && (gs->screen_x == 8) && (gs->screen_w == 0xE8)) {
        gs->delta_x = (s16)(gs->delta_x + 0x18);
        gs->delta_w = (s16)(gs->delta_w - 0x0E);
    }
    return 0;
}

void UiHud_Leaf_0040(void *obj_ptr, s32 frame, void *segment_ptr) {
    HudTimelineObj *obj = obj_ptr;
    const HudMotionSegment *seg = segment_ptr;

    hud_update_segment_draw_flags(obj, seg, (s32)((u32)frame & 0xFFFFU));
}

void UiHud_Math_0041(s32 frame, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    HudMotionTarget *target = target_ptr;
    const HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    s32 cur_frame = (s32)((u32)frame & 0xFFFFU);
    f32 dx;
    f32 dz;
    f32 radius;
    f64 sweep;
    u16 sweep_angle;
    u16 base_angle;
    u16 angle;

    if (((cur_frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        state->base_x = (f32)((f64)(seg->end_x + seg->start_x) * 0.5);
        state->delta_y = (f32)(seg->end_y - seg->start_y);
        state->base_z = (f32)((f64)(seg->end_z + seg->start_z) * 0.5);
        state->duration = (f32)(seg->end_frame - seg->start_frame);
        if (state->duration == 0.0f) {
            state->duration = 1.0f;
        }
        state->step_x = (f32)(seg->end_x - seg->start_x) / state->duration;
        state->step_z = (f32)(seg->end_z - seg->start_z) / state->duration;
    }
    if ((flags & HUD_FLAG_ROTATE) == HUD_FLAG_ROTATE) {
        UiHud_Math_0033(&target->yaw, state->step_x, state->step_z, 0);
    }
    dx = (f32)(seg->end_x - seg->start_x);
    dz = (f32)(seg->end_z - seg->start_z);
    radius = (f32)((f64)__osSdkHelper_118((dx * dx) + (dz * dz)) * 0.5);
    sweep = (f64)((f32)(cur_frame - seg->start_frame) * (65535.0f / state->duration)) * 0.5;
    sweep_angle = (u16)hud_f64_to_u32_clamped(sweep);
    base_angle = (u16)hud_atan2_to_binangle((f32)seg->start_z - state->base_z, (f32)seg->start_x - state->base_x);
    angle = (u16)((sweep_angle + base_angle) & 0xFFFFU);
    target->pos.x = (((f32)coss(angle) / 32768.0f) * radius) + state->base_x;
    target->pos.z = (((f32)sins(angle) / 32768.0f) * radius) + state->base_z;
    target->pos.y = (f32)seg->start_y + ((f32)(cur_frame - seg->start_frame) * (state->delta_y / state->duration));
}

void UiHud_Math_0042(s32 frame, void *target_ptr, void *origin_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    HudMotionTarget *target = target_ptr;
    const HudMotionTarget *origin = origin_ptr;
    HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    s32 cur_frame = (s32)((u32)frame & 0xFFFFU);
    f32 elapsed;
    f32 scaled_elapsed;
    f32 radius_offset;
    u16 angle;

    if (((cur_frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        f32 dx = origin->pos.x - (f32)seg->start_x;
        f32 dz = origin->pos.z - (f32)seg->start_z;
        u32 base_angle_u16;

        state->base_x = origin->pos.x;
        state->delta_y = (f32)(seg->end_y - seg->start_y);
        state->base_z = origin->pos.z;
        state->duration = (f32)(seg->end_frame - seg->start_frame);
        if (state->duration == 0.0f) {
            state->duration = 1.0f;
        }
        state->step_x = __osSdkHelper_118((dx * dx) + (dz * dz));
        state->step_y = (f32)seg->end_z / state->duration;
        base_angle_u16 = hud_atan2_to_binangle((f32)seg->start_z - state->base_z, (f32)seg->start_x - state->base_x) & 0xFFFFU;
        state->step_z = (f32)base_angle_u16;
    }
    if (seg->end_x <= 0) {
        seg->end_x = 1;
    }
    elapsed = (f32)(cur_frame - seg->start_frame);
    scaled_elapsed = elapsed * (f32)seg->end_x;
    radius_offset = state->step_y * elapsed;
    if (seg->mode == 6) {
        f32 dur = state->duration;
        f32 ang_f = ((dur - scaled_elapsed) * (65535.0f / dur)) + state->step_z;
        angle = (u16)(hud_f64_to_u32_clamped((f64)ang_f) & 0xFFFFU);
    } else {
        f32 ang_f = ((65535.0f / state->duration) * scaled_elapsed) + state->step_z;
        angle = (u16)(hud_f64_to_u32_clamped((f64)ang_f) & 0xFFFFU);
    }
    target->pos.x = (((f32)coss(angle) / 32768.0f) * (state->step_x + radius_offset)) + origin->pos.x;
    target->pos.z = (((f32)sins(angle) / 32768.0f) * (state->step_x + radius_offset)) + origin->pos.z;
    target->pos.y = (f32)seg->start_y + ((f32)(cur_frame - seg->start_frame) * (state->delta_y / state->duration));
}

void UiHud_Math_0043(s32 frame, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    HudMotionTarget *target = target_ptr;
    const HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    s32 cur_frame = (s32)((u32)frame & 0xFFFFU);
    f64 elapsed;
    f64 factor;

    if (((cur_frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        f64 dur;
        f64 sum_t;

        hud_init_motion_deltas(seg, state);
        dur = (f64)state->duration;
        sum_t = dur * (dur + 1.0) * 0.5;
        state->step_x = (f32)((f64)state->base_x / sum_t);
        state->step_y = (f32)((f64)state->delta_y / sum_t);
        state->step_z = (f32)((f64)state->base_z / sum_t);
    }
    if ((flags & HUD_FLAG_ROTATE) == HUD_FLAG_ROTATE) {
        UiHud_Leaf_0034(hud_pack_s16_to_f32(seg->param), &target->yaw);
    }
    elapsed = (f64)(cur_frame - seg->start_frame);
    factor = elapsed * (elapsed + 1.0) * 0.5;
    target->pos.x = (f32)((f64)seg->start_x + ((f64)state->step_x * factor));
    target->pos.y = (f32)((f64)seg->start_y + ((f64)state->step_y * factor));
    target->pos.z = (f32)((f64)seg->start_z + ((f64)state->step_z * factor));
}

s32 UiHud_Math_0044(void *obj_ptr, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    const HudTimelineObj *obj = obj_ptr;
    HudMotionTarget *target = target_ptr;
    const HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    f32 dur;
    s16 elapsed;
    f32 elapsed_f;
    s16 half_dur;
    s32 rem;

    if ((((s32)obj->frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        f64 dur_d;
        f64 sum_t;
        f64 half_d;

        hud_init_motion_deltas(seg, state);
        dur_d = (f64)state->duration;
        sum_t = dur_d * (dur_d + 1.0) * 0.5;
        state->step_x = (f32)((f64)state->base_x / sum_t);
        half_d = (f64)(state->duration / 2.0f);
        state->step_y = (f32)((f64)state->delta_y / (half_d * (half_d + 1.0) * 0.5));
        state->step_z = (f32)((f64)state->base_z / sum_t);
    }
    UiHud_Leaf_0034(hud_pack_s16_to_f32(seg->param), &target->yaw);
    dur = state->duration;
    elapsed = (s16)((s32)obj->frame - seg->start_frame);
    elapsed_f = (f32)elapsed;
    half_dur = (s16)(s32)(dur / 2.0f);
    rem = (s32)half_dur - (s32)elapsed;
    target->pos.x = (f32)seg->start_x + (elapsed_f * (state->base_x / dur));
    target->pos.z = (f32)seg->start_z + (elapsed_f * (state->base_z / state->duration));
    if (half_dur >= elapsed) {
        s32 diff = (s32)elapsed - (s32)half_dur;
        s32 abs_half = (half_dur < 0) ? -(s32)half_dur : (s32)half_dur;
        s32 abs_diff = (diff < 0) ? -diff : diff;
        f64 peak = (f64)abs_half * ((f64)abs_half + 1.0) * 0.5;
        f64 curr = ((f64)abs_diff + 1.0) * (f64)abs_diff * 0.5;

        target->pos.y = (f32)(((peak - curr) * (f64)state->step_y) + (f64)seg->start_y);
        return 0;
    }
    {
        s32 abs_rem = (rem < 0) ? -rem : rem;
        f64 drop = ((f64)abs_rem + 1.0) * (f64)abs_rem * 0.5 * (f64)state->step_y;

        target->pos.y = (f32)((f64)seg->end_y - drop);
    }
    return 0;
}

s32 UiHud_Math_0045(void *obj_ptr, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    const HudTimelineObj *obj = obj_ptr;
    HudMotionTarget *target = target_ptr;
    const HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    HudMotionTarget *yaw_owner = hud_find_yaw_owner(target);
    f32 elapsed;

    if ((((s32)obj->frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        hud_init_motion_deltas(seg, state);
    }
    UiHud_Leaf_0035(hud_pack_s16_to_f32(seg->param), &yaw_owner->yaw, state->duration);
    elapsed = (f32)((s32)obj->frame - seg->start_frame);
    target->pos.x = (elapsed * (state->base_x / state->duration)) + (f32)seg->start_x;
    target->pos.y = (elapsed * (state->delta_y / state->duration)) + (f32)seg->start_y;
    target->pos.z = (elapsed * (state->base_z / state->duration)) + (f32)seg->start_z;
    return 0;
}

s32 UiHud_Math_0046(s32 frame, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    HudMotionTarget *target = target_ptr;
    HudMotionSegment *seg = segment_ptr;
    HudMotionState *state = state_ptr;
    HudMotionTarget *yaw_owner = hud_find_yaw_owner(target);
    s32 cur_frame = (s32)((u32)frame & 0xFFFFU);
    s32 elapsed;

    if (((cur_frame - seg->start_frame) <= 0) || ((flags & HUD_FLAG_RESET) == HUD_FLAG_RESET)) {
        hud_init_motion_deltas(seg, state);
        state->step_x = state->base_x / state->duration;
        state->step_z = state->base_z / state->duration;
    }
    if ((flags & HUD_FLAG_ROTATE) == HUD_FLAG_ROTATE) {
        UiHud_Step_0036(&yaw_owner->yaw, state->step_x, state->step_z, seg);
    }
    elapsed = cur_frame - seg->start_frame;
    if (state->base_x != 0.0f) {
        f32 slope = state->base_z / state->base_x;

        target->pos.x = (elapsed <= 0) ? (f32)seg->start_x : ((f32)seg->start_x + (state->step_x * (f32)elapsed));
        target->pos.z = ((slope * target->pos.x) - (slope * (f32)seg->start_x)) + (f32)seg->start_z;
    } else {
        target->pos.x = (f32)seg->start_x;
        target->pos.z = (elapsed <= 0) ? (f32)seg->start_z : ((f32)seg->start_z + (state->step_z * (f32)elapsed));
    }
    target->pos.y = (f32)seg->start_y + ((f32)elapsed * (state->delta_y / state->duration));
    return 0;
}

s32 UiHud_Step_0047(void *obj_ptr, void *target_ptr, void *segment_ptr, void *state_ptr, u8 flags) {
    HudTimelineObj *obj = obj_ptr;
    const HudMotionSegment *seg = segment_ptr;

    hud_update_segment_draw_flags(obj, seg, (s32)obj->frame);
    UiHud_Math_0046((s32)obj->frame, target_ptr, segment_ptr, state_ptr, flags);
    return 0;
}

void UiHud_Math_0048(s32 unused_a0, void *target_ptr) {
    HudMotionTarget *target = target_ptr;
    Vec3f *pos_ptr = &target->pos;
    HudSurfaceProbe probe = {0};
    s16 *surface = NULL;

    (void)unused_a0;

    GfxRender_Math_0090(pos_ptr, &probe);
    if ((probe.flags & 0x20000000U) && (probe.flags & 0x08000000U)) {
        if (probe.flags & 0x00400000U) {
            if (-probe.secondary_height < probe.primary_height) {
                surface = probe.secondary_surface;
            } else {
                surface = probe.primary_surface;
            }
        } else if (probe.flags & 0x00800000U) {
            if (probe.flags & 0x8000U) {
                surface = probe.primary_surface;
            } else if (probe.flags & 0x0800U) {
                surface = probe.secondary_surface;
            }
        }
    }
    if (surface != NULL) {
        void *raw_arg = &gWorkMem_0435;
        const s16 *surface_param = raw_arg;

        GfxRender_Step_0106(*surface, *surface_param, pos_ptr);
    }
}
