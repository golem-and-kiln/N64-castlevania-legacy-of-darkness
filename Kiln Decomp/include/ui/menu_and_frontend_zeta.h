#ifndef UI_MENU_AND_FRONTEND_ZETA_H
#define UI_MENU_AND_FRONTEND_ZETA_H

#include "common.h"

/* Sub-object holding a signed halfword menu counter at offset 0x0A. */
typedef struct UiMenuCounterBlock {
    u8 pad_00[0x0A];
    s16 counter;
} UiMenuCounterBlock;

/* Menu holder object exposing the counter sub-object pointer at offset 0x70. */
typedef struct UiMenuHolderObject {
    u8 pad_00[0x70];
    UiMenuCounterBlock *counter_block;
} UiMenuHolderObject;

/* Menu task object initialized by UiMenu_Step_0071 and queried by leaf helpers. */
typedef struct UiMenuTaskObject {
    u8 pad_00[0x34];
    s32 flags;
    s32 param;
    s32 state;
    s32 pad_40;
    s32 status;
    s32 pad_48;
    s32 value;
} UiMenuTaskObject;

/* Typed view of the menu scratch arrays inside the global game state block. */
typedef struct UiMenuGameStateScratch {
    u8 pad_0000[0x27A0];
    s32 slots_27a0[46];
    u8 pad_2858[0x2C];
    u8 bytes_2884[48];
} UiMenuGameStateScratch;

#endif /* UI_MENU_AND_FRONTEND_ZETA_H */
