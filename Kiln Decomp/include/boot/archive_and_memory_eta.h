#ifndef BOOT_ARCHIVE_AND_MEMORY_ETA_H
#define BOOT_ARCHIVE_AND_MEMORY_ETA_H

#include "types/cvl_structs.h"

/* Spatial audio listener/origin parameters copied into an emitter. */
typedef struct SoundListenerState {
    f32 param_0;
    f32 param_1;
    f32 param_2;
    f32 param_3;
} SoundListenerState;

/* Spatial sound emitter record (0x38 bytes). */
typedef struct SoundEmitterState {
    u8 mode;
    u8 pad_01[3];
    u32 flags;
    s32 is_playing;
    u16 sound_id;
    u16 pad_0E;
    Vec3f pos;
    Vec3f end_pos;
    SoundListenerState listener;
} SoundEmitterState;

STATIC_ASSERT(sizeof(SoundListenerState) == 16, "SoundListenerState size");
STATIC_ASSERT(sizeof(SoundEmitterState) == 0x38, "SoundEmitterState size");

#endif /* BOOT_ARCHIVE_AND_MEMORY_ETA_H */
