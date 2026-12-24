#ifndef INPUT_CONTROLLER_AND_SAVE_GAMMA_H
#define INPUT_CONTROLLER_AND_SAVE_GAMMA_H

#include "common.h"

#define INPUT_SAVE_FLAG_ACTIVE_SLOT 0x01U
#define INPUT_SAVE_FLAG_DISABLED    0x02U

/* 0x1C-byte slot storing coordinate inputs and outputs for a save/input entry */
typedef struct InputSaveSlot {
    s32 header_a;
    s32 header_b;
    s32 out_x;
    s32 out_y;
    s32 step_value;
    s32 target_a;
    s32 target_b;
} InputSaveSlot;

/* 0x40-byte entry containing state flags and two alternating slot buffers */
typedef struct ControllerAndSaveInputSaveEntry {
    u8 flags;
    u8 reserved[7];
    InputSaveSlot slots[2];
} ControllerAndSaveInputSaveEntry;

STATIC_ASSERT(sizeof(InputSaveSlot) == 0x1C, "InputSaveSlot size");
STATIC_ASSERT(sizeof(ControllerAndSaveInputSaveEntry) == 0x40, "InputSaveEntry size");

#endif /* INPUT_CONTROLLER_AND_SAVE_GAMMA_H */
