#ifndef UI_HUD_AND_PAUSE_BETA_H
#define UI_HUD_AND_PAUSE_BETA_H

#include "common.h"

typedef enum UiHudTimelineCommand {
    UI_HUD_CMD_0 = 0,   /* dispatches UiHud_Math_0046 (flag 1) and UiHud_Math_0050 */
    UI_HUD_CMD_1 = 1,   /* dispatches UiHud_Math_0046 (flag 1) and UiHud_Math_0050 */
    UI_HUD_CMD_4 = 4,   /* dispatches UiHud_Math_0046 (flag 0) */
    UI_HUD_CMD_8 = 8,   /* dispatches UiHud_Leaf_0040 */
    UI_HUD_CMD_10 = 10, /* dispatches UiHud_Math_0043 (flag 1) */
    UI_HUD_CMD_11 = 11, /* dispatches UiHud_Step_0047 (flag 0) */
    UI_HUD_CMD_12 = 12, /* dispatches UiHud_Math_0044 (flag 1) and UiHud_Math_0050 */
    UI_HUD_CMD_13 = 13  /* dispatches UiHud_Math_0045 (flag 1) and UiHud_Math_0050 */
} UiHudTimelineCommand;

typedef struct UiHudActor {
    u8 header_00[0x48];
    f32 anim_speed;
    u32 pad_4C;
    u8 target_block[0x18];
    u16 frame;
    u8 pad_6A[7];
    u8 use_rate_scale;
} UiHudActor;

typedef struct UiHudTimelineEntry {
    u8 command;
    u8 pad_01;
    s8 anim_slot;
    u8 pad_03[15];
    s16 start_frame;
    s16 end_frame;
} UiHudTimelineEntry;

typedef struct UiHudCollisionInfo {
    u32 flags;
    s16 *primary_ptr;
    u32 pad_08;
    f32 primary_dist;
    u8 pad_10[0x54];
    s16 *secondary_ptr;
    u32 pad_68;
    f32 secondary_dist;
    u8 pad_70[0x118];
} UiHudCollisionInfo;

STATIC_ASSERT(sizeof(UiHudTimelineEntry) == 0x16, "UiHudTimelineEntry size");

#endif /* UI_HUD_AND_PAUSE_BETA_H */
