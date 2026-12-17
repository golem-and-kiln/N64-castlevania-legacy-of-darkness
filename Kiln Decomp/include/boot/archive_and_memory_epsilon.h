#ifndef BOOT_ARCHIVE_AND_MEMORY_EPSILON_H
#define BOOT_ARCHIVE_AND_MEMORY_EPSILON_H

#include "common.h"

/* Sound command dispatch kinds handled by Archive_DispatchSoundCmd */
typedef enum SoundCmdKind {
    SOUND_CMD_KIND_0 = 0, /* Audio_EnqueueSoundCommand(id, 0, 0) */
    SOUND_CMD_KIND_1 = 1, /* Audio_EnqueueSoundCommand(id, 0, vol) when vol >= 0x21 */
    SOUND_CMD_KIND_2 = 2, /* Audio_EnqueueSoundCommand(id, pan, 0) */
    SOUND_CMD_KIND_3 = 3, /* Audio_EnqueueSoundCommand(id, pan, vol) when vol >= 0x21 */
    SOUND_CMD_KIND_4 = 4, /* Audio_EnqueueSoundCommand(id, pan, vol) */
    SOUND_CMD_KIND_5 = 5, /* Audio_Leaf_0008(id, 2, param_a * 127) */
    SOUND_CMD_KIND_6 = 6, /* Audio_Leaf_0008(id, 1, (param_a - 1) * 256) */
    SOUND_CMD_KIND_7 = 7  /* Audio_Leaf_0008(id, 0, param_a) */
} SoundCmdKind;

/* BGM transition modes inspected by Archive_Step_0134 */
typedef enum BgmTransitionMode {
    BGM_MODE_0 = 0, /* dispatches track code 8 */
    BGM_MODE_1 = 1, /* dispatches track code 7 */
    BGM_MODE_2 = 2  /* dispatches track code 9 */
} BgmTransitionMode;

/* Queued audio command entry (12 bytes) */
typedef struct SoundCmdEntry {
    s8 kind;
    u8 pad_01;
    u16 sound_id;
    f32 param_a;
    f32 param_b;
} SoundCmdEntry;

/* Ring buffer holding up to 33 queued audio commands */
typedef struct SoundCmdQueue {
    s32 head;
    s32 tail;
    SoundCmdEntry entries[33];
} SoundCmdQueue;

/* Global audio command queue manager and BGM state */
typedef struct AudioManagerState {
    u32 header_flags;
    s32 active_queue_index;
    s32 frame_counter;
    u8 pad_0c[52];
    u16 active_bgm_id;
    u16 pending_bgm_id;
    u16 bgm_timer;
    u16 pad_46;
    s32 bgm_mode;
    u8 pad_4c[16];
    SoundCmdQueue queues[2];
} AudioManagerState;

/* Audio status channel record (56 bytes) */
typedef struct SoundChannelRecord {
    u32 words[14];
} SoundChannelRecord;

STATIC_ASSERT(sizeof(SoundCmdEntry) == 12, "SoundCmdEntry size");
STATIC_ASSERT(sizeof(SoundCmdQueue) == 0x194, "SoundCmdQueue size");
STATIC_ASSERT(sizeof(AudioManagerState) == 0x384, "AudioManagerState size");
STATIC_ASSERT(sizeof(SoundChannelRecord) == 0x38, "SoundChannelRecord size");

#endif /* BOOT_ARCHIVE_AND_MEMORY_EPSILON_H */
