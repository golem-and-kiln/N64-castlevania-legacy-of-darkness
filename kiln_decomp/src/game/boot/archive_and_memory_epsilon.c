/* Dual-buffered audio command queue, BGM transition controller, and sound parameter dispatch. */

#include "game_api.h"
#include "boot/archive_and_memory_epsilon.h"

static void Archive_DispatchSoundCmd(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;

    switch ((u8)entry->kind) {
    case SOUND_CMD_KIND_0:
        Archive_Step_0139(entry);
        break;
    case SOUND_CMD_KIND_1:
        Archive_Math_0140(entry);
        break;
    case SOUND_CMD_KIND_2:
        Archive_Math_0141(entry);
        break;
    case SOUND_CMD_KIND_3:
        Archive_Math_0142(entry);
        break;
    case SOUND_CMD_KIND_4:
        Archive_Math_0143(entry);
        break;
    case SOUND_CMD_KIND_5:
        Archive_Math_0144(entry);
        break;
    case SOUND_CMD_KIND_6:
        Archive_Math_0145(entry);
        break;
    case SOUND_CMD_KIND_7:
        Archive_Math_0146(entry);
        break;
    default:
        break;
    }
}

void Archive_Step_0131(void) {
    void *raw_state = gStaticData_0027;
    AudioManagerState *state = raw_state;
    SoundCmdQueue *prev_queue = System_GetActiveSlot();
    SoundCmdQueue *cur_queue;
    s32 remaining = 32;

    state->active_queue_index ^= 1;
    cur_queue = System_GetActiveSlot();

    while (remaining != 0 && Archive_Leaf_0148(cur_queue) == 0) {
        Archive_DispatchSoundCmd(Archive_Leaf_0153(cur_queue));
        Archive_Step_0151(cur_queue);
        remaining--;
    }

    while (Archive_Leaf_0148(cur_queue) == 0) {
        void *overflow_entry = Archive_Step_0154(cur_queue);

        if (Archive_Step_0149(prev_queue, overflow_entry) == 0) {
            Archive_Step_0152(prev_queue);
            Archive_Step_0149(prev_queue, overflow_entry);
        }
        Archive_Step_0152(cur_queue);
    }
}

void Archive_Step_0132(void) {
    void *raw_state = gStaticData_0027;
    AudioManagerState *state = raw_state;
    SoundChannelRecord *base = Archive_Leaf_0203();
    SoundChannelRecord *record = base;
    u32 end_addr = Archive_Leaf_0204();
    u32 cur_addr = 0;

    memcpy(&cur_addr, &record, sizeof(cur_addr));
    while (cur_addr != end_addr) {
        if (StatusRecord_IsActiveBitSet(record) != 0) {
            s32 frame_phase = state->frame_counter % 4;
            SoundChannelRecord *cur_base = Archive_Leaf_0203();
            s32 channel_index = (s32)(record - cur_base);

            if (frame_phase == (channel_index % 4)) {
                Archive_Step_0193(record);
            }
        }
        record++;
        memcpy(&cur_addr, &record, sizeof(cur_addr));
    }
}

void Archive_Step_0133(void) {
    Archive_Step_0134();
    Archive_Step_0135();
}

void Archive_Step_0134(void) {
    void *raw_state = gStaticData_0027;
    AudioManagerState *state = raw_state;
    u16 pending_id = state->pending_bgm_id;

    if (pending_id == 0) {
        return;
    }

    if (Archive_Step_0136(pending_id) == 0) {
        state->active_bgm_id = 0;
        state->pending_bgm_id = 0;
        return;
    }

    if (Range_IsWithin16To255((s32)pending_id) != 0) {
        switch (state->bgm_mode) {
        case BGM_MODE_1:
            Archive_Math_0174(7);
            break;
        case BGM_MODE_0:
            Archive_Math_0174(8);
            break;
        case BGM_MODE_2:
            Archive_Math_0174(9);
            break;
        default:
            break;
        }
    } else {
        Archive_Math_0174((u16)(pending_id | CVL_FLAG_HIGH_BIT16));
    }
}

void Archive_Step_0135(void) {
    void *raw_state = gStaticData_0027;
    AudioManagerState *state = raw_state;
    u16 requested_id = (u16)gStaticData_0037;

    if (requested_id == 0) {
        return;
    }

    if (Archive_Leaf_0231() != 0) {
        return;
    }

    if (Archive_Leaf_0229() != 0) {
        Archive_Step_0237();
    }

    if (Archive_Leaf_0229() == 0) {
        /* Archive_Math_0174 is declared void in game_api.h */
        Archive_Math_0174(requested_id);
        state->active_bgm_id = requested_id;
        state->bgm_timer = 0;
    }
}

s32 Archive_Step_0136(u16 sound_id) {
    return Audio_Leaf_0014((s32)sound_id) != 0;
}

s32 Range_IsWithin16To255(s32 value) {
    s32 masked = value & 0xFFFF;

    return (masked >= (s32)CVL_RANGE_MIN_16) && (masked < (s32)CVL_RANGE_MAX_256);
}

void * System_GetActiveSlot(void) {
    void *raw_state = gStaticData_0027;
    AudioManagerState *state = raw_state;

    return &state->queues[state->active_queue_index];
}

void Archive_Leaf_0137(void *entry_ptr, s8 kind, u16 sound_id, f32 param_a, f32 param_b) {
    SoundCmdEntry *entry = entry_ptr;

    entry->kind = kind;
    entry->sound_id = sound_id;
    entry->param_a = param_a;
    entry->param_b = param_b;
}

s32 Archive_Step_0138(void) {
    void *entry = Archive_Leaf_0153(System_GetActiveSlot());

    if (entry != NULL) {
        Archive_DispatchSoundCmd(entry);
    }
    return 0;
}

void Archive_Step_0139(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;

    Audio_EnqueueSoundCommand((s32)entry->sound_id, 0, 0);
}

void Archive_Math_0140(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    u32 volume = (u32)Archive_Leaf_0115((entry->param_b * 254.0f) + 1.0f) & 0xFFU;

    if (volume >= 0x21U) {
        Audio_EnqueueSoundCommand((s32)entry->sound_id, 0, (s32)volume);
    }
}

void Archive_Math_0141(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    u32 pan = (u32)Archive_Leaf_0115((((entry->param_a + 1.0f) / 2.0f) * 126.0f) + 1.0f) & 0xFFU;

    Audio_EnqueueSoundCommand((s32)entry->sound_id, (s32)pan, 0);
}

void Archive_Math_0142(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    u8 pan = (u8)(u32)Archive_Leaf_0115((((entry->param_a + 1.0f) / 2.0f) * 126.0f) + 1.0f);
    u32 volume = (u32)Archive_Leaf_0115((entry->param_b * 254.0f) + 1.0f) & 0xFFU;

    if (volume >= 0x21U) {
        Audio_EnqueueSoundCommand((s32)entry->sound_id, (s32)pan, (s32)volume);
    }
}

void Archive_Math_0143(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    u8 pan = (u8)(u32)Archive_Leaf_0115((((entry->param_a + 1.0f) / 2.0f) * 126.0f) + 1.0f);
    u32 volume = (u32)Archive_Leaf_0115((entry->param_b * 254.0f) + 1.0f) & 0xFFU;

    Audio_EnqueueSoundCommand((s32)entry->sound_id, (s32)pan, (s32)volume);
}

void Archive_Math_0144(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    s16 value = (s16)Archive_Leaf_0115(entry->param_a * 127.0f);

    Audio_Leaf_0008((s32)entry->sound_id, 2, value);
}

void Archive_Math_0145(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    s16 value = (s16)Archive_Leaf_0115((entry->param_a - 1.0f) * 256.0f);

    Audio_Leaf_0008((s32)entry->sound_id, 1, value);
}

void Archive_Math_0146(void *entry_ptr) {
    SoundCmdEntry *entry = entry_ptr;
    s16 value = (s16)Archive_Leaf_0115(entry->param_a);

    Audio_Leaf_0008((s32)entry->sound_id, 0, value);
}

void Archive_Leaf_0147(void *queue_ptr) {
    SoundCmdQueue *queue = queue_ptr;

    queue->head = 0;
    queue->tail = 0;
}

s32 Archive_Leaf_0148(void *queue_ptr) {
    SoundCmdQueue *queue = queue_ptr;

    return queue->tail == queue->head;
}

s32 Math_WrapMod33(s32 value) {
    s32 rem = value % CVL_ANGLE_MOD_33;

    if (rem < 0) {
        rem += CVL_ANGLE_MOD_33;
    }
    return rem;
}

s32 Archive_Step_0149(void *queue_ptr, void *entry_ptr) {
    SoundCmdQueue *queue = queue_ptr;
    SoundCmdEntry *src = entry_ptr;
    s32 next_head = Math_WrapMod33(queue->head - 1);

    if (next_head != queue->tail) {
        queue->entries[next_head] = *src;
        queue->head = next_head;
        return 1;
    }
    return 0;
}

s32 Archive_Step_0150(void *queue_ptr, void *entry_ptr) {
    SoundCmdQueue *queue = queue_ptr;
    SoundCmdEntry *src = entry_ptr;
    s32 next_tail = Math_WrapMod33(queue->tail + 1);

    if (next_tail != queue->head) {
        queue->entries[queue->tail] = *src;
        queue->tail = next_tail;
        return 1;
    }
    return 0;
}

s32 Archive_Step_0151(void *queue_ptr) {
    SoundCmdQueue *queue = queue_ptr;
    s32 head = queue->head;

    if (queue->tail != head) {
        queue->head = Math_WrapMod33(head + 1);
        return 1;
    }
    return 0;
}

s32 Archive_Step_0152(void *queue_ptr) {
    SoundCmdQueue *queue = queue_ptr;
    s32 tail = queue->tail;

    if (tail != queue->head) {
        queue->tail = Math_WrapMod33(tail - 1);
        return 1;
    }
    return 0;
}

void * Archive_Leaf_0153(void *queue_ptr) {
    SoundCmdQueue *queue = queue_ptr;
    s32 head = queue->head;

    if (queue->tail != head) {
        return &queue->entries[head];
    }
    return NULL;
}
