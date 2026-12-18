/* Gondola stage keyframe animation playback, interpolation, and door/gate state machine. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_gondola_alpha.h"

/* Convert floating-point playback speed to 8.8 fixed-point, saturating on overflow or negative values. */
static u16 StageGondola_FloatToFixed8(f32 value) {
    f32 scaled = value * 256.0f;

    if (scaled < 0.0f || scaled >= 4294967296.0f) {
        return 0xFFFFU;
    }
    return (u16)(u32)scaled;
}

/* Advance a 16-bit or 32-bit keyframe track one tick forward, returning an event code or negative status. */
static s32 StageGondola_StepForward(StageGondolaAnimTrack *track, const void *data, s32 stride, s32 is_32bit) {
    const s16 *entries16 = data;
    const s32 *entries32 = data;
    s32 stop_flag = is_32bit ? STAGE_GONDOLA_KEY32_STOP : STAGE_GONDOLA_KEY16_STOP;
    s32 loop_flag = is_32bit ? STAGE_GONDOLA_KEY32_LOOP : STAGE_GONDOLA_KEY16_LOOP;
    s32 end_mask = is_32bit ? STAGE_GONDOLA_KEY32_END_MASK : STAGE_GONDOLA_KEY16_END_MASK;
    s32 evt_flag = is_32bit ? STAGE_GONDOLA_KEY32_EVENT : STAGE_GONDOLA_KEY16_EVENT;
    s32 evt_mask = is_32bit ? 0x00FF0000 : 0x0F00;
    s32 evt_shift = is_32bit ? 16 : 8;
    s32 ctrl_offset;
    s32 curr_ctrl;
    s32 next_ctrl;
    u8 flags = track->flags;
    s32 event = 0;
    u16 next_timer;
    s32 duration;

    if (flags & STAGE_GONDOLA_FLAG_ENDED) {
        return -1;
    }
    if (flags & STAGE_GONDOLA_FLAG_HALTED) {
        return -2;
    }

    ctrl_offset = track->keyframe_index * stride + (stride - 1);
    curr_ctrl = is_32bit ? entries32[ctrl_offset] : entries16[ctrl_offset];
    if (curr_ctrl == stop_flag) {
        track->flags = flags | STAGE_GONDOLA_FLAG_ENDED;
        return -1;
    }

    if (flags & STAGE_GONDOLA_FLAG_WRAP) {
        flags &= (u8)~STAGE_GONDOLA_FLAG_WRAP;
        track->flags = flags;
        if (curr_ctrl & stop_flag) {
            if (curr_ctrl == stop_flag) {
                track->flags = flags | STAGE_GONDOLA_FLAG_ENDED;
                return -1;
            }
            track->flags |= STAGE_GONDOLA_FLAG_HALTED;
            return -2;
        }
        track->flags |= STAGE_GONDOLA_FLAG_LOOPED;
    } else {
        track->flags = flags & (u8)~STAGE_GONDOLA_FLAG_LOOPED;
    }

    flags = track->flags;
    if (flags & STAGE_GONDOLA_FLAG_EVENT) {
        track->flags = flags & (u8)~STAGE_GONDOLA_FLAG_EVENT;
        event = (curr_ctrl & evt_mask) >> evt_shift;
    }

    next_timer = (u16)(track->step_timer + 1U);
    track->step_timer = next_timer;
    if (next_timer < track->step_duration) {
        return event;
    }

    track->step_timer = 0;
    if (curr_ctrl & loop_flag) {
        track->keyframe_index = 0;
        next_ctrl = is_32bit ? entries32[stride - 1] : entries16[stride - 1];
        track->flags |= STAGE_GONDOLA_FLAG_WRAP;
    } else {
        track->keyframe_index += 1;
        next_ctrl = is_32bit ? entries32[ctrl_offset + stride] : entries16[ctrl_offset + stride];
        if ((next_ctrl & end_mask) == stop_flag) {
            track->flags |= STAGE_GONDOLA_FLAG_WRAP;
        }
    }

    if (next_ctrl & evt_flag) {
        track->flags |= STAGE_GONDOLA_FLAG_EVENT;
    }
    duration = (s32)(((u32)next_ctrl & 0xFFU) * track->speed) >> 8;
    track->step_duration = (u16)duration;
    if ((duration & 0xFFFF) <= 0) {
        track->step_duration = 1;
    }
    return event;
}

/* Advance door velocity toward the configured cap. */
static void StageGondola_StepDoorVelocity(StageGondolaDoorSub *sub) {
    if (STAGE_GONDOLA_DOOR_MAX_SPEED <= sub->velocity) {
        sub->velocity = STAGE_GONDOLA_DOOR_MAX_SPEED;
    } else {
        sub->velocity += STAGE_GONDOLA_DOOR_ACCEL;
    }
}

/* Dispatch a hierarchical door substate handler from the shared stage table slice. */
static void StageGondola_DispatchSubState(StageGondolaObj *obj, s32 table_offset) {
    StageGondolaData *data = obj->data;
    StageGondolaRef *ref = obj->ref;
    StageGondolaWork *work = obj->work;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 phase;

    obj->state_depth = depth;
    obj->state_stack[depth].counter += 1;
    phase = obj->state_stack[depth].phase;
    switch (table_offset + phase) {
    case STAGE_GONDOLA_SUB_SLOT_00:
    case STAGE_GONDOLA_SUB_SLOT_11:
        WorldDoor_Leaf_0090(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_01:
        WorldDoor_Step_0085(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_02:
        StageGondola_Leaf_0049(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_03:
        WorldDoor_Step_0086(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_04:
    case STAGE_GONDOLA_SUB_SLOT_10:
    case STAGE_GONDOLA_SUB_SLOT_13:
    case STAGE_GONDOLA_SUB_SLOT_16:
    case STAGE_GONDOLA_SUB_SLOT_17:
        WorldDoor_Leaf_0094(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_05:
        WorldDoor_Step_0087(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_06:
        StageGondola_Leaf_0052(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_07:
        WorldDoor_Step_0088(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_08:
        WorldDoor_Step_0089(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_09:
    case STAGE_GONDOLA_SUB_SLOT_15:
        WorldDoor_Step_0093(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_12:
        StageGondola_Leaf_0050(obj);
        break;
    case STAGE_GONDOLA_SUB_SLOT_14:
        StageGondola_Leaf_0053(obj);
        break;
    default:
        break;
    }
    obj->state_depth -= 1;
    work->height = ref->base_height + data->sub.position;
}

void StageGondola_Step_0027(void *track_ptr, s32 channel_count, u16 mode) {
    StageGondolaAnimTrack *track = track_ptr;

    CoreObj_Leaf_0010(track, sizeof(StageGondolaAnimTrack));
    track->channel_count = (u8)channel_count;
    track->mode = (u8)mode;
}

void StageGondola_Leaf_0028(void *track_ptr, f32 speed) {
    StageGondolaAnimTrack *track = track_ptr;

    track->speed = StageGondola_FloatToFixed8(speed);
}

void StageGondola_Leaf_0029(void *track_ptr, void *data32, f32 speed) {
    StageGondolaAnimTrack *track = track_ptr;
    u32 *entries = data32;
    u16 speed_fixed;
    u32 duration;

    track->data32 = data32;
    track->data16 = NULL;
    track->extra_data = 0;
    speed_fixed = StageGondola_FloatToFixed8(speed);
    track->speed = speed_fixed;
    track->flags = 0;
    track->reserved_01 = 0;
    track->step_timer = 0;
    track->keyframe_index = 0;
    duration = ((entries[track->channel_count - 1] & 0xFFU) * speed_fixed) >> 8;
    track->step_duration = (u16)duration;
    if (track->step_duration == 0) {
        track->step_duration = 1;
    }
}

void StageGondola_Leaf_0030(void *track_ptr, void *data16, f32 speed) {
    StageGondolaAnimTrack *track = track_ptr;
    StageGondolaKey16 *entries = data16;
    u16 speed_fixed;
    s32 duration;

    track->data32 = NULL;
    track->data16 = data16;
    track->extra_data = 0;
    speed_fixed = StageGondola_FloatToFixed8(speed);
    track->speed = speed_fixed;
    track->flags = 0;
    track->reserved_01 = 0;
    track->step_timer = 0;
    track->keyframe_index = 0;
    duration = (s32)(((entries[track->channel_count - 1].ctrl & 0xFFU) * speed_fixed) + 7U) >> 8;
    track->step_duration = (u16)duration;
    if ((duration & 0xFFFF) <= 0) {
        track->step_duration = 1;
    }
}

void StageGondola_Step_0031(void *track_ptr, s32 data16_bits, void *data32, f32 speed) {
    StageGondolaAnimTrack *track = track_ptr;
    void *data16 = NULL;

    StageGondola_Leaf_0029(track, data32, speed);
    memcpy(&data16, &data16_bits, sizeof(data16) < sizeof(data16_bits) ? sizeof(data16) : sizeof(data16_bits));
    track->data16 = data16;
}

void StageGondola_Step_0032(void *track_ptr, s32 data16_bits, void *data32, s32 extra_data, s32 speed_bits) {
    StageGondolaAnimTrack *track = track_ptr;
    void *data16 = NULL;
    f32 speed = 0.0f;

    memcpy(&speed, &speed_bits, sizeof(speed) < sizeof(speed_bits) ? sizeof(speed) : sizeof(speed_bits));
    StageGondola_Leaf_0029(track, data32, speed);
    memcpy(&data16, &data16_bits, sizeof(data16) < sizeof(data16_bits) ? sizeof(data16) : sizeof(data16_bits));
    track->data16 = data16;
    track->extra_data = extra_data;
}

void *StageGondola_Leaf_0033(void *track_ptr, void *data16, s32 stride) {
    s32 status = StageGondola_StepForward(track_ptr, data16, stride, 0);
    void *result = NULL;

    memcpy(&result, &status, sizeof(result) < sizeof(status) ? sizeof(result) : sizeof(status));
    return result;
}

s32 StageGondola_Leaf_0034(void *track_ptr, void *data32, s32 stride) {
    return StageGondola_StepForward(track_ptr, data32, stride, 1);
}

s32 StageGondola_Step_0035(void *track_ptr) {
    StageGondolaAnimTrack *track = track_ptr;

    if (track->flags & STAGE_GONDOLA_FLAG_REVERSE) {
        if (track->data32 != NULL) {
            return StageGondola_Leaf_0037(track, track->data32, track->channel_count);
        }
        return StageGondola_Leaf_0036(track, track->data16, 4);
    }

    if (track->data32 != NULL) {
        return StageGondola_Leaf_0034(track, track->data32, track->channel_count);
    } else {
        void *raw = StageGondola_Leaf_0033(track, track->data16, 4);
        s32 result = 0;

        memcpy(&result, &raw, sizeof(result) < sizeof(raw) ? sizeof(result) : sizeof(raw));
        return result;
    }
}

s32 StageGondola_Leaf_0036(void *track_ptr, void *data16, s32 stride) {
    StageGondolaAnimTrack *track = track_ptr;
    s16 *entries = data16;
    u16 prev_idx;
    s16 ctrl;
    s32 event = 0;

    if (track->keyframe_index == 0 && track->step_timer == 0) {
        return -1;
    }

    track->step_timer -= 1;
    track->flags &= (u8)~(STAGE_GONDOLA_FLAG_ENDED | STAGE_GONDOLA_FLAG_LOOPED);
    if ((s8)(track->step_timer & 0xFFU) >= 0) {
        return 0;
    }

    prev_idx = track->keyframe_index;
    ctrl = entries[prev_idx * stride + (stride - 1)];
    if (ctrl & STAGE_GONDOLA_KEY16_EVENT) {
        event = (ctrl & 0x0F00) >> 8;
    }
    track->keyframe_index = (u16)(prev_idx - 1U);
    track->step_duration = 1;
    track->step_timer = 0;
    return event;
}

s32 StageGondola_Leaf_0037(void *track_ptr, void *data32, s32 stride) {
    StageGondolaAnimTrack *track = track_ptr;
    s32 *entries = data32;
    u16 prev_idx;
    u16 next_idx;
    s32 ctrl;
    s32 event = 0;
    s32 duration;
    s32 clamped_dur;

    if (track->keyframe_index == 0 && track->step_timer == 0) {
        return -1;
    }

    track->step_timer -= 1;
    track->flags &= (u8)~(STAGE_GONDOLA_FLAG_ENDED | STAGE_GONDOLA_FLAG_LOOPED);
    if ((s8)(track->step_timer & 0xFFU) >= 0) {
        return 0;
    }

    prev_idx = track->keyframe_index;
    ctrl = entries[prev_idx * stride + (stride - 1)];
    if (ctrl & STAGE_GONDOLA_KEY32_EVENT) {
        event = (ctrl & 0x00FF0000) >> 16;
    }
    next_idx = (u16)(prev_idx - 1U);
    track->keyframe_index = next_idx;
    duration = (s32)((entries[next_idx * stride + (stride - 1)] & 0xFFU) * track->speed) >> 8;
    clamped_dur = duration & 0xFFFF;
    track->step_duration = (u16)duration;
    if (clamped_dur <= 0) {
        track->step_duration = 1;
        clamped_dur = 1;
    }
    track->step_timer = (u16)(clamped_dur - 1);
    return event;
}

s32 StageGondola_Step_0038(void *track_ptr) {
    StageGondolaAnimTrack *track = track_ptr;

    if (track->data32 != NULL) {
        return StageGondola_Leaf_0037(track, track->data32, track->channel_count);
    }
    return StageGondola_Leaf_0036(track, track->data16, 4);
}

void *StageGondola_Math_0039(void *obj_ptr, void *track_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaAnimTrack *track = track_ptr;
    StageGondolaKey16 *entries = track->data16;
    StageGondolaKey16 *curr = &entries[track->keyframe_index];
    StageGondolaKey16 *next = curr + 1;
    f32 step_t = (f32)((f64)track->step_timer / (f64)track->step_duration);

    if (curr->ctrl & STAGE_GONDOLA_KEY16_LOOP) {
        next = entries;
    }
    return CoreMath_Step_0155(&obj->interp_pos, step_t, curr, next);
}

void StageGondola_Math_0040(void *target, void *track_ptr, u16 count) {
    StageGondolaAnimTrack *track = track_ptr;
    s32 *entries = track->data32;
    u8 stride = track->channel_count;
    s32 *curr = &entries[track->keyframe_index * stride];
    s32 *next = curr + stride;
    f32 step_t = (f32)((f64)track->step_timer / (f64)track->step_duration);

    if (curr[stride - 1] & STAGE_GONDOLA_KEY32_LOOP) {
        next = entries;
    }
    CoreMath_Leaf_0131(target, count, step_t, curr, next);
}

s32 StageGondola_Step_0041(void *obj_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaDoorSub *sub = &obj->data->sub;
    u16 flag_id;
    s32 is_set = 0;

    if (WorldDoor_Step_0013(obj) == 0) {
        return 0;
    }
    flag_id = sub->cfg->flag_id;
    if (flag_id != 0) {
        is_set = CoreObj_Leaf_0106(&gWorkMem_0431, flag_id);
    }
    if (is_set != 0) {
        sub->state = STAGE_GONDOLA_DOOR_STATE_03;
    }
    return 1;
}

s32 StageGondola_Step_0042(void *obj_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaDoorSub *sub = &obj->data->sub;
    u8 state;

    if (sub->state != 0 && sub->state != sub->prev_state) {
        CoreObj_Leaf_0047(&obj->state_stack, &obj->state_depth, 0);
    }
    state = sub->state;
    switch (state) {
    case STAGE_GONDOLA_DOOR_STATE_01:
    case STAGE_GONDOLA_DOOR_STATE_10:
        StageGondola_Leaf_0043(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_02:
        StageGondola_Leaf_0044(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_03:
        StageGondola_Leaf_0045(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_04:
        StageGondola_Leaf_0046(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_11:
        StageGondola_Leaf_0047(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_12:
        WorldDoor_Leaf_0074(obj);
        break;
    case STAGE_GONDOLA_DOOR_STATE_13:
        WorldDoor_Leaf_0075(obj);
        break;
    default:
        break;
    }
    state = sub->state;
    sub->prev_state = state;
    return state;
}

void *StageGondola_Leaf_0043(void *obj_ptr) {
    StageGondola_DispatchSubState(obj_ptr, 0);
    return NULL;
}

void *StageGondola_Leaf_0044(void *obj_ptr) {
    StageGondola_DispatchSubState(obj_ptr, 5);
    return NULL;
}

void *StageGondola_Leaf_0045(void *obj_ptr) {
    StageGondola_DispatchSubState(obj_ptr, 11);
    return NULL;
}

void *StageGondola_Leaf_0046(void *obj_ptr) {
    StageGondola_DispatchSubState(obj_ptr, 14);
    return NULL;
}

void *StageGondola_Leaf_0047(void *obj_ptr) {
    StageGondola_DispatchSubState(obj_ptr, 17);
    return NULL;
}

void StageGondola_Leaf_0048(void) {
}

void StageGondola_Leaf_0049(void *obj_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaDoorSub *sub = &obj->data->sub;

    StageGondola_StepDoorVelocity(sub);
    sub->position += sub->velocity;
    if (STAGE_GONDOLA_DOOR_OPEN_DIST <= sub->position) {
        sub->position = STAGE_GONDOLA_DOOR_OPEN_DIST;
        sub->reached_flag = 1;
        sub->velocity = 0.0f;
        Bitset_SetBit(&gWorkMem_0431, sub->cfg->flag_id);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}

void StageGondola_Leaf_0050(void *obj_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaDoorSub *sub = &obj->data->sub;

    sub->reached_flag = 1;
    sub->position = STAGE_GONDOLA_DOOR_OPEN_DIST;
    CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
}

void StageGondola_Leaf_0051(void) {
}

void StageGondola_Leaf_0052(void *obj_ptr) {
    StageGondolaObj *obj = obj_ptr;
    StageGondolaDoorSub *sub = &obj->data->sub;

    StageGondola_StepDoorVelocity(sub);
    sub->position -= sub->velocity;
    if (sub->position <= 0.0f) {
        sub->position = 0.0f;
        sub->reached_flag = 2;
        sub->velocity = 0.0f;
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}
