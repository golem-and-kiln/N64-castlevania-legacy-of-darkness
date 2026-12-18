#ifndef AUDIO_SOUND_DRIVER_DELTA_H
#define AUDIO_SOUND_DRIVER_DELTA_H

#include "common.h"

/* Sound driver track state (layout accessed by delta stream opcodes) */
typedef struct SoundDeltaTrack {
    u32 header_word;
    u8 status_04;
    u8 pad_05;
    u8 flags_06;
    u8 pad_07[7];
    u8 stop_pending;
    u8 stop_ack;
    u8 pad_10[17];
    u8 volume;
    u8 volume_scale;
    u8 pad_23;
    u8 effective_volume;
    u8 pad_25[39];
    u16 sub_active;
    u8 pad_4E[106];
    u8 table_b8[3];
    u8 table_bb[3];
} SoundDeltaTrack;

/* 28-byte voice slot record */
typedef struct SoundDeltaVoiceSlot {
    u8 raw[28];
} SoundDeltaVoiceSlot;

/* 6-byte static parameter entry */
typedef struct SoundDeltaSubEntry {
    u8 bytes[6];
} SoundDeltaSubEntry;

/* 12-byte randomized noise/envelope event record */
typedef struct SoundDeltaNoiseEvent {
    u16 value;
    u16 pad_02;
    void *data;
    u16 track_hi;
    u16 pad_0A;
} SoundDeltaNoiseEvent;

/* 6-byte queued sound trigger entry */
typedef struct SoundDeltaQueueEntry {
    u16 entry_id;
    u8 kind;
    u8 param;
    s16 pitch;
} SoundDeltaQueueEntry;

typedef void (*SoundDeltaGenericFn)(void);
typedef void (*SoundDeltaVoiceCmdFn)(u32, void *, s32, s32);

#endif /* AUDIO_SOUND_DRIVER_DELTA_H */
