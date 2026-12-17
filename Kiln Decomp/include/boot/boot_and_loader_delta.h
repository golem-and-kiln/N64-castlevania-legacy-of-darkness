#ifndef BOOT_AND_LOADER_DELTA_H
#define BOOT_AND_LOADER_DELTA_H

#include "common.h"

/* Controller Pak save slot summary entry (32 bytes per slot) */
typedef struct BootSaveSlotSummary {
    u8 pad_00[4];
    s16 char_overlay_index;
    s16 pad_06;
    s32 gold;
    s16 stage_overlay_index;
    s16 room_index;
    s16 stage_param;
    s16 pad_12;
    s32 difficulty_flags;
    s32 checksum_sum;
    s32 checksum_xor;
} BootSaveSlotSummary;

/* Save data buffer layout for Controller Pak read/copy operations */
typedef struct BootSaveBuffer {
    u8 pad_00[0xB8];
    s32 difficulty_flags;
    u8 pad_BC[0x18];
    s16 char_overlay_index;
    u8 pad_D6[0x0A];
    s32 gold;
    u8 pad_E4[0x4C];
    s16 stage_overlay_index;
    s16 room_index;
    s16 stage_param;
    u8 pad_136[0x192];
    s32 checksum_sum;
    s32 checksum_xor;
} BootSaveBuffer;

#endif /* BOOT_AND_LOADER_DELTA_H */
