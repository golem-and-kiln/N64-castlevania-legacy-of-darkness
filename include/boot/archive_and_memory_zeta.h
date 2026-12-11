#ifndef BOOT_ARCHIVE_AND_MEMORY_ZETA_H
#define BOOT_ARCHIVE_AND_MEMORY_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Ring buffer entry (12 bytes) for queued archive/audio records. */
typedef struct ArchiveRingEntry {
    u32 word_00;
    u32 word_04;
    u32 word_08;
} ArchiveRingEntry;

/* Fixed-capacity 33-slot ring buffer header and entry storage. */
typedef struct ArchiveRingBuffer {
    s32 head;
    s32 tail;
    ArchiveRingEntry entries[33];
} ArchiveRingBuffer;

/* Distance attenuation curve parameters for spatial audio falloff. */
typedef struct ArchiveFalloffParams {
    f32 min_dist;
    f32 max_dist;
    f32 max_gain;
    f32 min_gain;
} ArchiveFalloffParams;

/* Audio listener source selector mode values. */
typedef enum ArchiveListenerMode {
    ARCHIVE_LISTENER_MODE_0 = 0,
    ARCHIVE_LISTENER_MODE_1 = 1,
    ARCHIVE_LISTENER_MODE_2 = 2
} ArchiveListenerMode;

/* Global audio listener configuration and update-stamp block. */
typedef struct ArchiveAudioListenerState {
    u32 flags;
    u32 reserved_04;
    u32 version;
    s32 mode;
} ArchiveAudioListenerState;

/* Camera / listener transform node with position at +0x50 and look vector at +0x68. */
typedef struct ArchiveCameraNode {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f forward;
} ArchiveCameraNode;

/* Shard-local view into CvlGameState for the camera override fields. */
typedef struct ArchiveGameStateView {
    u8 pad_0000[0x295C];
    s32 cam_override_active;
    ArchiveCameraNode *cam_override_node;
} ArchiveGameStateView;

/* 12-byte audio command payload submitted to the active sound slot. */
typedef struct ArchiveAudioCommand {
    u32 words[3];
} ArchiveAudioCommand;

#endif /* BOOT_ARCHIVE_AND_MEMORY_ZETA_H */
