/*
 * Audio sequence stream delta/parameter command handlers and trigger queue helpers.
 */

#include "game_api.h"
#include "audio/sound_driver_delta.h"

static SoundDeltaTrack *Audio_GetActiveTrack(void) {
    void *raw = &gWorkMem_0260;
    SoundDeltaTrack **slot = raw;
    return *slot;
}

static u8 Audio_NextStreamByte(void) {
    void *raw = &gWorkMem_0259;
    u8 **slot = raw;
    u8 *stream = *slot;
    u8 value = *stream;

    *slot = stream + 1;
    return value;
}

static void Audio_AdvanceStream(s32 delta) {
    void *raw = &gWorkMem_0259;
    u8 **slot = raw;

    *slot = *slot + delta;
}

static SoundDeltaTrack *Audio_StopActiveVoiceIfPending(void) {
    SoundDeltaTrack *track = Audio_GetActiveTrack();

    if (track->stop_pending != 0) {
        void *raw_slots = &gWorkMem_0258;
        SoundDeltaVoiceSlot *slots = raw_slots;
        void *raw_idx = &gWorkMem_0232;
        u8 *channel_idx = raw_idx;
        void *raw_arg0 = &gStaticData_0484;
        u32 *arg0_ptr = raw_arg0;
        SoundDeltaGenericFn generic_fn = (SoundDeltaGenericFn)__osPopThread;
        SoundDeltaVoiceCmdFn stop_voice = (SoundDeltaVoiceCmdFn)generic_fn;

        track->stop_ack = 1;
        stop_voice(*arg0_ptr, &slots[*channel_idx], 0, 0x1388);
        track = Audio_GetActiveTrack();
    }

    return track;
}

void Audio_Leaf_0104(void) {
}

void Audio_Step_0105(void) {
    SoundDeltaTrack *track = Audio_StopActiveVoiceIfPending();

    track->volume = Audio_NextStreamByte();
    track = Audio_GetActiveTrack();
    track->volume_scale = 1;
}

void Audio_Step_0106(void) {
    SoundDeltaTrack *track = Audio_GetActiveTrack();
    void *raw_idx = &gWorkMem_0232;
    u8 *channel_idx = raw_idx;
    u8 scale;
    u8 scaled;

    track->volume = Audio_NextStreamByte();
    track = Audio_GetActiveTrack();
    track->volume_scale = Audio_NextStreamByte();

    if (*channel_idx < 0x14) {
        track = Audio_GetActiveTrack();
        scale = track->volume_scale;
        if (scale == 0) {
            track->effective_volume = 0;
        } else {
            scaled = (u8)((track->volume * scale) >> 7);
            track->effective_volume = scaled;
            if (track->effective_volume == 0) {
                track->effective_volume = 1;
            }
        }

        track = Audio_GetActiveTrack();
        track->flags_06 |= 1;
        if (track->sub_active != 0) {
            Audio_Step_0057();
            track = Audio_GetActiveTrack();
        }
        if ((track->flags_06 & 1) != 0) {
            Audio_Step_0050();
        }
    }
}

void Audio_Leaf_0107(void) {
    SoundDeltaTrack *track;
    u8 index = Audio_NextStreamByte();

    track = Audio_GetActiveTrack();
    track->table_b8[index] = Audio_NextStreamByte();
    track = Audio_GetActiveTrack();
    track->table_bb[index] = Audio_NextStreamByte();
}

void Audio_Leaf_0108(void) {
    void *raw_noise_table = &gStaticData_0476;
    u8 *noise_table = raw_noise_table;
    void *raw_sub_table = &gStaticData_0480;
    SoundDeltaSubEntry *sub_table = raw_sub_table;
    void *raw_events = &gWorkMem_0262;
    SoundDeltaNoiseEvent *events = raw_events;
    void *raw_count = &gWorkMem_0261;
    u8 *event_count = raw_count;
    void *raw_counter = &gWorkMem_0266;
    u16 *noise_counter = raw_counter;
    void *raw_seed = &gWorkMem_0231;
    u16 *noise_seed = raw_seed;
    void *raw_last_voice = &gStaticData_0482;
    u8 *last_voice = raw_last_voice;
    void *raw_last_slot = &gStaticData_0483;
    u8 *last_slot = raw_last_slot;
    u8 voice_idx = Audio_NextStreamByte();
    u8 threshold = (u8)((0xFFU - Audio_NextStreamByte()) & 0xFFU);
    u16 counter;
    u32 idx;
    u16 combined;
    u8 slot_idx;
    SoundDeltaNoiseEvent *event;
    SoundDeltaTrack *track;

    if (*event_count < 4) {
        counter = (u16)(*noise_counter + 1);
        *noise_counter = counter;
        idx = counter & 0x7FU;
        combined = (u16)(((u32)noise_table[idx] << 8) + noise_table[(idx + 1U) & 0x7FU] +
                         ((u32)counter >> 7) + ((u32)(*noise_seed) >> 1));

        if ((combined & 0xFFU) >= threshold) {
            slot_idx = (u8)((combined >> 8) & 3U);
            if ((*last_voice == voice_idx) && (*last_slot == slot_idx)) {
                slot_idx = (u8)((slot_idx + 1U) & 3U);
            }

            event = &events[*event_count];
            *last_voice = voice_idx;
            *last_slot = slot_idx;
            event->value = combined;
            event->data = &sub_table[((u32)voice_idx * 4U) + slot_idx];
            *event_count = (u8)(*event_count + 1);
            track = Audio_GetActiveTrack();
            event->track_hi = (u16)(track->header_word >> 16);
        }
    }
}

void Audio_Step_0109(void) {
    u8 table_index = Audio_NextStreamByte();

    Audio_Leaf_0114(0, table_index, 0, 0);
}

void Audio_Step_0110(void) {
    u8 table_index = Audio_NextStreamByte();
    u8 param = Audio_NextStreamByte();

    Audio_Leaf_0114(1, table_index, param, 0);
}

void Audio_Step_0111(void) {
    Audio_Step_0115(2);
}

void Audio_Step_0112(void) {
    Audio_Step_0115(3);
}

void Audio_Step_0113(void) {
    Audio_Step_0115(4);
}

void Audio_Leaf_0114(u8 kind, u8 table_index, u8 param, s16 pitch) {
    void *raw_table = &gStaticData_0481;
    u16 *table = raw_table;
    void *raw_queue = &gWorkMem_0264;
    SoundDeltaQueueEntry *queue = raw_queue;
    void *raw_qcount = &gWorkMem_0263;
    u8 *queue_count = raw_qcount;
    u16 entry_id;
    SoundDeltaQueueEntry *slot;

    entry_id = table[table_index];
    if ((entry_id != 0) && (*queue_count < CVL_AUDIO_QUEUE_CAP)) {
        slot = &queue[*queue_count];
        slot->entry_id = entry_id;
        slot->param = param;
        slot->pitch = pitch;
        *queue_count = (u8)(*queue_count + 1);
        slot->kind = kind;
    }
}

void Audio_Step_0115(s32 kind) {
    u8 table_index = Audio_NextStreamByte();
    u8 param = Audio_NextStreamByte();
    s8 pitch_hi = (s8)Audio_NextStreamByte();

    Audio_Leaf_0114((u8)((u32)kind & 0xFFU), table_index, param, (s16)((s32)pitch_hi * 256));
}

void Audio_Step_0116(void) {
    SoundDeltaTrack *track = Audio_StopActiveVoiceIfPending();

    track->header_word = 0;
    track = Audio_GetActiveTrack();
    track->status_04 = (u8)track->header_word;
}

void Audio_Leaf_0117(void) {
    Audio_AdvanceStream(1);
}

void Audio_Leaf_0118(void) {
    Audio_AdvanceStream(2);
}

void Audio_Leaf_0119(void) {
    Audio_AdvanceStream(3);
}
