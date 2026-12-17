/* Dual-slot animation track initialization, switching, and state flag queries. */

#include "game_api.h"
#include "core/math_and_lists_gamma.h"

#define DUAL_SLOT_FLAG_INDEX_MASK  0x01U
#define DUAL_SLOT_FLAG_HAS_PREV    0x02U
#define SLOT_FLAG_ACTIVE           0x10U
#define SLOT_FLAG_SECONDARY_MASK   0x80U
#define QUERY_SELECT_SLOT0         0x0002
#define QUERY_SELECT_SLOT1         0x0004
#define QUERY_COMPARE_PRIMARY      0x1000
#define QUERY_COMPARE_TRACK_ID     0x2000

void CoreMath_Leaf_0047(void *slot_ptr, void *header_ptr, f32 rate) {
    CvlAnimTrackSlot *slot = slot_ptr;
    CvlAnimTrackHeader *header = header_ptr;
    u32 scaled_rate;
    u32 frame_byte;
    u32 duration;
    u8 duration_byte;

    slot->sub_id = 0;
    slot->aux_id = 0;
    slot->secondary.ptr = NULL;
    slot->primary.ptr = header;
    slot->track_id = 0;

    scaled_rate = (u32)(rate * 16.0f);
    slot->rate_fixed = (u8)scaled_rate;
    slot->flags = 0;
    slot->blend_counter = 0;
    slot->state_byte_04 = 0;
    slot->state_byte_03 = 0;

    frame_byte = (u32)(header->frame_info & 0xFFU);
    duration = ((frame_byte * (scaled_rate & 0xFFU)) + 7U) >> 4;
    duration_byte = (u8)duration;
    slot->step_duration = duration_byte;

    if ((duration_byte == 1) && ((header->frame_info & 0xFFU) == 2U)) {
        slot->step_duration = 2;
        return;
    }
    if (duration_byte == 0) {
        slot->step_duration = 1;
    }
}

void CoreMath_Leaf_0048(void *slot_ptr, void *table_ptr, f32 rate) {
    CvlAnimTrackSlot *slot = slot_ptr;
    u32 *entries = table_ptr;
    u32 scaled_rate;
    u32 frame_byte;
    u32 duration;
    u8 duration_byte;

    slot->sub_id = 0;
    slot->aux_id = 0;
    slot->secondary.ptr = table_ptr;
    slot->primary.ptr = NULL;
    slot->track_id = 0;

    scaled_rate = (u32)(rate * 16.0f);
    slot->rate_fixed = (u8)scaled_rate;
    slot->flags = 0;
    slot->blend_counter = 0;
    slot->state_byte_04 = 0;
    slot->state_byte_03 = 0;

    frame_byte = entries[(s32)slot->entry_index - 1] & 0xFFU;
    duration = ((frame_byte * (scaled_rate & 0xFFU)) + 7U) >> 4;
    duration_byte = (u8)duration;
    slot->step_duration = duration_byte;

    if ((duration_byte == 1) && ((entries[(s32)slot->entry_index - 1] & 0xFFU) == 2U)) {
        slot->step_duration = 2;
        return;
    }
    if (duration_byte == 0) {
        slot->step_duration = 1;
    }
}

void CoreMath_Step_0049(void *slot_ptr, s32 primary_id, void *table_ptr, void *rate_bits) {
    CvlAnimTrackSlot *slot = slot_ptr;
    CvlRateBits rate_conv;

    rate_conv.fval = 0.0f;
    rate_conv.ptr = rate_bits;
    CoreMath_Leaf_0048(slot, table_ptr, rate_conv.fval);
    slot->primary.id = primary_id;
}

void CoreMath_Step_0050(void *slot_ptr, s32 primary_id, void *table_ptr, s32 track_id, void *rate_bits) {
    CvlAnimTrackSlot *slot = slot_ptr;
    CvlRateBits rate_conv;

    rate_conv.fval = 0.0f;
    rate_conv.ptr = rate_bits;
    CoreMath_Leaf_0048(slot, table_ptr, rate_conv.fval);
    slot->primary.id = primary_id;
    slot->track_id = track_id;
}

void CoreMath_Step_0051(void *slot_ptr) {
    CvlAnimTrackSlot *slot = slot_ptr;

    CoreMath_Step_0139(slot, (s32)slot->channel_id);
    CoreMath_Step_0039(slot);
}

void CoreMath_Step_0052(void *slot_ptr, void *target_ptr) {
    CvlAnimTrackSlot *slot = slot_ptr;
    CvlAnimSourceTarget *target = target_ptr;
    u8 channel_id = slot->channel_id;

    (void)channel_id;
    CoreMath_Step_0139(slot, target->context.id);
    CoreMath_Step_0039(slot);
}

void CoreMath_Step_0053(void *slot_ptr, u8 rate_byte) {
    CvlAnimTrackSlot *slot = slot_ptr;
    u8 channel_id = slot->channel_id;

    (void)channel_id;
    CoreMath_Math_0144(slot, NULL, (f32)rate_byte);
    CoreMath_Step_0039(slot);
}

void CoreMath_Step_0054(void *slot_ptr, void *target_ptr, u8 rate_byte) {
    CvlAnimTrackSlot *slot = slot_ptr;
    CvlAnimSourceTarget *target = target_ptr;
    u8 channel_id = slot->channel_id;

    (void)channel_id;
    CoreMath_Math_0144(slot, target->context.ptr, (f32)rate_byte);
    CoreMath_Step_0039(slot);
}

void CoreMath_Step_0055(void *ctrl_ptr, s32 init_param, s8 mode, s32 owner_data, u16 init_flags) {
    CvlDualAnimController *ctrl = ctrl_ptr;

    ctrl->mode = mode;
    ctrl->blend_active = 0;
    ctrl->active_flags = 0;
    ctrl->owner_data = owner_data;
    CoreMath_Step_0043(&ctrl->slots[0], init_param, init_flags);
    CoreMath_Step_0043(&ctrl->slots[1], init_param, init_flags);
}

void CoreMath_Leaf_0056(void *ctrl_ptr, s8 mode) {
    CvlDualAnimController *ctrl = ctrl_ptr;

    ctrl->mode = mode;
}

s32 CoreMath_Leaf_0057(void *ctrl_ptr, s32 value, s32 query_flags) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot;

    if (query_flags & QUERY_SELECT_SLOT0) {
        slot = &ctrl->slots[0];
    } else if (query_flags & QUERY_SELECT_SLOT1) {
        slot = &ctrl->slots[1];
    } else {
        slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];
    }

    if (query_flags & QUERY_COMPARE_PRIMARY) {
        return slot->primary.id == value;
    }
    if (query_flags & QUERY_COMPARE_TRACK_ID) {
        return slot->track_id == value;
    }
    return slot->secondary.id == value;
}

void * CoreMath_Step_0058(void *ctrl_ptr, void *table_ptr) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *next_slot;
    u8 prev_index;
    u8 next_flags;

    prev_index = ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK;
    ctrl->active_flags = prev_index;
    next_flags = prev_index ^ DUAL_SLOT_FLAG_INDEX_MASK;
    ctrl->active_flags = next_flags;

    if (ctrl->slots[prev_index].secondary.ptr != NULL) {
        ctrl->active_flags = next_flags | DUAL_SLOT_FLAG_HAS_PREV;
    }

    next_slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];
    /* Original MIPS ABI passed an f32 rate in $a2 alongside table_ptr */
    CoreMath_Leaf_0048(next_slot, table_ptr, 0.0f);
    ctrl->blend_active = 0;
    return next_slot;
}

void *CoreMath_Step_0059(void *ctrl_ptr) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot;

    slot = CoreMath_Step_0058(ctrl, NULL);
    slot->flags |= SLOT_FLAG_ACTIVE;
    return slot;
}

void * CoreMath_Step_0060(void *ctrl_ptr, void *table_ptr, void *rate_bits, void *predicate_ptr) {
    CvlPredicateFn predicate;

    (void)rate_bits;
    predicate.ptr = predicate_ptr;
    if (predicate.call() != 0) {
        return CoreMath_Step_0058(ctrl_ptr, table_ptr);
    }
    return NULL;
}

s32 CoreMath_Step_0061(void *ctrl_ptr, s32 unused_param, void *rate_bits, void *predicate_ptr) {
    CvlPredicateFn predicate;

    (void)unused_param;
    (void)rate_bits;
    predicate.ptr = predicate_ptr;
    if (predicate.call() != 0) {
        CoreMath_Step_0059(ctrl_ptr);
        return 1;
    }
    return 0;
}

s32 DualSlot_TestActiveFlags(void *ctrl_ptr, s32 mask) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return (s32)(slot->flags & (u16)mask);
}

s32 CoreMath_Leaf_0062(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value == slot->track_id;
}

s32 CoreMath_Leaf_0063(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value == slot->sub_id;
}

s32 CoreMath_Leaf_0064(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value == slot->aux_id;
}

s32 CoreMath_Leaf_0065(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value != slot->track_id;
}

s32 CoreMath_Leaf_0066(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value != slot->sub_id;
}

s32 CoreMath_Leaf_0067(void *ctrl_ptr, s32 value) {
    CvlDualAnimController *ctrl = ctrl_ptr;
    CvlAnimTrackSlot *slot = &ctrl->slots[ctrl->active_flags & DUAL_SLOT_FLAG_INDEX_MASK];

    return value != slot->aux_id;
}

void CoreMath_Step_0068(s32 ctrl_handle) {
    CvlDualHandle handle;

    handle.ptr = NULL;
    handle.raw = ctrl_handle;
    DualSlot_TestActiveFlags(handle.ptr, SLOT_FLAG_ACTIVE);
}

s32 CoreMath_Step_0069(s32 ctrl_handle) {
    CvlDualHandle handle;

    handle.ptr = NULL;
    handle.raw = ctrl_handle;
    return DualSlot_TestActiveFlags(handle.ptr, SLOT_FLAG_ACTIVE) == 0;
}

void CoreMath_Step_0070(s32 ctrl_handle) {
    CvlDualHandle handle;

    handle.ptr = NULL;
    handle.raw = ctrl_handle;
    DualSlot_TestActiveFlags(handle.ptr, SLOT_FLAG_SECONDARY_MASK);
}

s32 CoreMath_Step_0071(s32 ctrl_handle) {
    CvlDualHandle handle;

    handle.ptr = NULL;
    handle.raw = ctrl_handle;
    return DualSlot_TestActiveFlags(handle.ptr, SLOT_FLAG_SECONDARY_MASK) == 0;
}
