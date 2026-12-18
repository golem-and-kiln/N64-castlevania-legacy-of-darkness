#ifndef BOOT_ARCHIVE_AND_MEMORY_CORE_H
#define BOOT_ARCHIVE_AND_MEMORY_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Animation header entry inside a bank resolved via gWorkMem_0426 */
typedef struct ArchiveAnimHeader {
    u8 header_pad[6];
    u16 frame_info;
} ArchiveAnimHeader;

/* Animation playback controller state */
typedef struct ArchiveAnimCtrl {
    u8 flags;
    u8 pad_01[3];
    u8 step_cur;
    u8 step_max;
    u16 pad_06;
    s16 state_08;
    u16 frame_ctrl;
} ArchiveAnimCtrl;

/* Scene figure node layout with animation frame counters and bank/offset fields */
typedef struct ArchiveFigNode {
    s16 type_id;
    u16 flags;
    u32 attr_flags;
    struct ArchiveFigNode *parent;
    void *owner_link;
    struct ArchiveFigNode *next_sibling;
    struct ArchiveFigNode *first_child;
    u32 anim_data;
    void *draw_list;
    f32 pos_x;
    f32 pos_y;
    u16 frame_index;
    u16 frame_accum;
    Vec3s rot;
    s16 rot_pad;
    f32 scale_x;
    f32 scale_y;
    u32 anim_offset;
    u32 bank_index;
} ArchiveFigNode;

/* Raw 64-bit RDP/F3DEX2 display list command pair */
typedef struct ArchiveGfxCmd {
    u32 w0;
    u32 w1;
} ArchiveGfxCmd;

STATIC_ASSERT(sizeof(ArchiveAnimHeader) == 8, "ArchiveAnimHeader size");
STATIC_ASSERT(sizeof(ArchiveAnimCtrl) == 12, "ArchiveAnimCtrl size");
STATIC_ASSERT(sizeof(ArchiveGfxCmd) == 8, "ArchiveGfxCmd size");

#endif /* BOOT_ARCHIVE_AND_MEMORY_CORE_H */
