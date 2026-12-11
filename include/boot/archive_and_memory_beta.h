#ifndef ARCHIVE_AND_MEMORY_BETA_H
#define ARCHIVE_AND_MEMORY_BETA_H

#include "common.h"

#define ARCHIVE_WINDOW_SIZE 0x800
#define ARCHIVE_QUEUE_CAP 16
#define ARCHIVE_COLOR_MAX_ENTRIES 7
#define ARCHIVE_PACK_RGBA(r, g, b, a) \
    ((s32)(((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a)))

typedef void (*ArchiveStateHandler)(void *node);

typedef struct ArchiveQueueEntry {
    u32 rom_addr;
    void *dst_addr;
    u32 size_flags;
    s32 chunk_size;
    u8 **done_out;
} ArchiveQueueEntry;

typedef struct ArchiveDecompState {
    u8 window_buf[ARCHIVE_WINDOW_SIZE];
    u32 rom_start;
    u32 rom_cur;
    u32 total_size;
    s32 remaining_in;
    s32 buf_avail;
    u16 plane_idx;
    u16 stride;
    u8 *read_ptr;
    u32 rom_end;
    u8 *out_plane_base;
    u32 block_header;
    u32 queue_rom_start;
    u8 *out_ptr;
    u32 queue_total_size;
    u32 stream_flags;
    s32 chunk_bytes;
    s32 block_budget;
    s32 bitset_index;
    u16 queue_head;
    u16 queue_count;
    ArchiveQueueEntry queue[ARCHIVE_QUEUE_CAP];
} ArchiveDecompState;

typedef struct ArchiveZStream {
    u8 *next_in;
    u32 avail_in;
    u32 total_in;
    u8 *next_out;
    s32 avail_out;
    u32 total_out;
    char *msg;
    void *state;
    void *zalloc;
    void *zfree;
    void *opaque;
    s32 data_type;
    u32 adler;
    u32 reserved;
} ArchiveZStream;

typedef struct ArchiveDecompNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *work_ptr;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30;
    ArchiveDecompState *state;
} ArchiveDecompNode;

typedef struct ArchiveDmaTaskNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *work_ptr;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30;
    s32 *done_ptr;
    s32 rom_addr;
    s32 ram_addr;
    s32 remaining;
    s32 chunk_size;
    s32 bitset_index;
    s32 active_flag;
} ArchiveDmaTaskNode;

typedef struct ArchiveColorEntry {
    s32 color;
    u8 c0;
    u8 c1;
    u8 c2;
    u8 id;
} ArchiveColorEntry;

typedef struct ArchiveColorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *work_ptr;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30[4];
    s32 entry_count;
    s32 reserved_44[13];
    s32 base_color;
    s32 reserved_7C;
    ArchiveColorEntry entries[8];
} ArchiveColorNode;

typedef s32 (*ArchiveZlibInitFn)(void *strm, const void *version, s32 stream_size);
typedef s32 (*ArchiveZlibInflateFn)(void *strm, s32 flush);
typedef s32 (*ArchiveZlibEndFn)(void *strm);

#endif /* ARCHIVE_AND_MEMORY_BETA_H */
