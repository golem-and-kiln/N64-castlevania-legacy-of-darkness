#ifndef BOOT_ARCHIVE_AND_MEMORY_ALPHA_H
#define BOOT_ARCHIVE_AND_MEMORY_ALPHA_H

#include "common.h"
#include "types/cvl_structs.h"

typedef void (*ArchiveStateHandler)(void *);

typedef struct ArchiveStateSlot {
    u8 substate;
    u8 state;
} ArchiveStateSlot;

typedef struct ArchiveItemDesc {
    s16 id;
    u16 flags;
} ArchiveItemDesc;

typedef struct ArchiveLinkNode {
    struct ArchiveLinkNode *next;
    void *value;
} ArchiveLinkNode;

typedef struct ArchiveDmaRequest {
    s32 rom_offset;
    s32 dest_addr;
    s32 length;
    s32 file_id;
    s32 *status_out;
} ArchiveDmaRequest;

typedef struct ArchiveStreamState {
    u8 buffer[0x800];
    s32 current_rom_addr;
    s32 total_bytes_read;
    s32 rom_remaining;
    s32 stream_remaining;
    s32 chunk_remaining;
    s32 pad_814;
    u8 *read_cursor;
    u8 pad_81C[12];
    s32 rom_start;
    s32 dest_buf;
    s32 compressed_size;
    u32 status_flags;
    s32 block_size;
    s32 block_count;
    s32 file_id;
    u16 queue_head;
    u16 queue_count;
    ArchiveDmaRequest queue[16];
} ArchiveStreamState;

typedef struct ArchiveLoaderNode {
    s16 id;
    u16 flags;
    u32 attributes;
    ArchiveStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    ArchiveStreamState *stream;
} ArchiveLoaderNode;

typedef struct ArchiveListOwnerNode {
    s16 id;
    u16 flags;
    u32 attributes;
    ArchiveStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    ArchiveLinkNode *entries;
} ArchiveListOwnerNode;

typedef struct ArchiveSlotArrayNode {
    s16 id;
    u16 flags;
    u32 attributes;
    ArchiveStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    u32 slots[16];
} ArchiveSlotArrayNode;

typedef struct ArchiveDirectDescriptor {
    s32 rom_start;
    s32 rom_end;
    s32 dest_addr;
} ArchiveDirectDescriptor;

typedef struct ArchiveChunkSpec {
    u32 file_spec;
    s32 dest_addr;
} ArchiveChunkSpec;

typedef struct ArchiveNisitenmaHeader {
    char magic[16];
    CvlOverlayRomRange entries[1];
} ArchiveNisitenmaHeader;

typedef struct ArchiveFileCacheView {
    u8 pad_000[0x570];
    void *loaded_files[512];
} ArchiveFileCacheView;

#endif /* BOOT_ARCHIVE_AND_MEMORY_ALPHA_H */
