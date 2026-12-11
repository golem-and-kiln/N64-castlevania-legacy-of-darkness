#ifndef BOOT_AND_LOADER_DELTA_H
#define BOOT_AND_LOADER_DELTA_H

#include "common.h"

/* Controller Pak save slot summary entry (32 bytes per slot) */
typedef struct BootSaveSlotSummary {
    u8 pad_00[4];
    s16 field_04;
    s16 pad_06;
    s32 field_08;
    s16 field_0C;
    s16 field_0E;
    s16 field_10;
    s16 pad_12;
    s32 field_14;
    s32 field_18;
    s32 field_1C;
} BootSaveSlotSummary;

/* Save data buffer layout for Controller Pak read/copy operations */
typedef struct BootSaveBuffer {
    u8 pad_00[0xB8];
    s32 field_B8;
    u8 pad_BC[0x18];
    s16 field_D4;
    u8 pad_D6[0x0A];
    s32 field_E0;
    u8 pad_E4[0x4C];
    s16 field_130;
    s16 field_132;
    s16 field_134;
    u8 pad_136[0x192];
    s32 field_2C8;
    s32 field_2CC;
} BootSaveBuffer;

#endif /* BOOT_AND_LOADER_DELTA_H */
