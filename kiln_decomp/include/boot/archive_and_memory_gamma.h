#ifndef ARCHIVE_AND_MEMORY_GAMMA_H
#define ARCHIVE_AND_MEMORY_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*ArchiveNodeCallback)(void *);

typedef struct ArchiveAndMemoryArchiveStateSlot {
    u8 step;
    u8 handler;
} ArchiveAndMemoryArchiveStateSlot;

typedef struct ArchiveControllerNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    ArchiveAndMemoryArchiveStateSlot states[3];
    s16 state_depth;
    ArchiveNodeCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *audio_handle;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30;
    void *slots[16];
} ArchiveControllerNode;

typedef struct ArchiveWorkEntry {
    s32 id;
    u32 param;
} ArchiveWorkEntry;

typedef struct ArchiveWorkState {
    u8 header[0x40];
    s32 count;
    u8 body[0x34];
    s32 bank_id;
    s32 reserved_7C;
    ArchiveWorkEntry entries[2];
} ArchiveWorkState;

typedef struct ArchiveSoundEmitter {
    s16 flags;
    u16 type_id;
    u8 pad_04[0x30];
    Vec3f pos;
    f32 inner_radius;
    f32 outer_radius;
    s32 sound_id;
} ArchiveSoundEmitter;

STATIC_ASSERT(sizeof(ArchiveAndMemoryArchiveStateSlot) == 2, "ArchiveStateSlot size");
STATIC_ASSERT(sizeof(ArchiveWorkEntry) == 8, "ArchiveWorkEntry size");
STATIC_ASSERT(sizeof(ArchiveWorkState) == 0x90, "ArchiveWorkState size");
STATIC_ASSERT(sizeof(ArchiveSoundEmitter) == 0x4C, "ArchiveSoundEmitter size");

#endif /* ARCHIVE_AND_MEMORY_GAMMA_H */
