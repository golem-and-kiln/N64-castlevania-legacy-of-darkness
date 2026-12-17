#ifndef BOOT_ARCHIVE_AND_MEMORY_THETA_H
#define BOOT_ARCHIVE_AND_MEMORY_THETA_H

#include "common.h"
#include "types/cvl_math.h"

/* 0x38-byte archive/stream slot descriptor managed by the boot archive table. */
typedef struct ArchiveSlotEntry {
    u8 kind;
    u8 pad_01[3];
    u32 flags;
    u32 active_data;
    u16 id;
    u16 pad_0E;
    Vec3f primary_vec;
    Vec3f secondary_vec;
    f32 range_a0;
    f32 range_a1;
    f32 range_b0;
    f32 range_b1;
} ArchiveSlotEntry;

#define ARCHIVE_SLOT_FLAG_DISABLED  0x02U
#define ARCHIVE_SLOT_FLAG_BIT04     0x04U
#define ARCHIVE_SLOT_FLAG_RANGE_A   0x08U
#define ARCHIVE_SLOT_FLAG_RANGE_B   0x10U
#define ARCHIVE_SLOT_FLAG_BIT40     0x40U
#define ARCHIVE_SLOT_FLAG_BIT80     0x80U

#define ARCHIVE_ID_ALIAS_TARGET     0x17U
#define ARCHIVE_ID_ALIAS_SOURCE     0x18U

STATIC_ASSERT(sizeof(ArchiveSlotEntry) == 0x38, "ArchiveSlotEntry must be 0x38 bytes");

#endif /* BOOT_ARCHIVE_AND_MEMORY_THETA_H */
