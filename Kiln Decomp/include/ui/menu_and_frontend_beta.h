#ifndef UI_MENU_AND_FRONTEND_BETA_H
#define UI_MENU_AND_FRONTEND_BETA_H

#include "common.h"

struct UiMenuHudNode;

typedef void (*UiMenuStateFn)(void *node);

typedef struct UiMenuVec2f {
    f32 x;
    f32 y;
} UiMenuVec2f;

typedef struct UiMenuStateEntry {
    u8 substate;
    u8 state;
} UiMenuStateEntry;

typedef struct UiMenuGameTimeView {
    u8 pad_00[0x08];
    f32 frame_scale;
} UiMenuGameTimeView;

typedef struct UiMenuSprite {
    s16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    u8 color_rgb[3];
    u8 alpha;
    u8 pad_1C[0x0C];
    s16 box_flag_28;
    s16 box_flag_2A;
    u8 pad_2C[0x24];
    f32 x;
    f32 y;
    f32 z;
    s16 pad_5C[2];
    s16 rot_z;
    s16 pad_62[3];
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} UiMenuSprite;

typedef struct UiMenuSharedState {
    u8 flags_00;
    u8 pad_01[0x0F];
    s16 hour_angle;
    s16 minute_angle;
    u8 day_night_state;
    u8 bar_active;
    u8 pad_16[2];
    s16 *target_hp_ptr;
    s16 max_hp;
    s16 prev_hp;
    s16 delta_hp;
    u8 pad_22[2];
    f32 trail_hp;
    void *panel_0;
    void *panel_1;
    void *panel_2;
    u8 pad_34[4];
    struct UiMenuHudNode *widget_38;
} UiMenuSharedState;

typedef struct UiMenuHudNode {
    u8 pad_00[0x24];
    UiMenuSprite *sprite_24;
    UiMenuSprite *sprite_28;
    UiMenuSprite *sprite_2C;
    UiMenuSprite *sprite_30;
    UiMenuSprite *sprite_34;
    UiMenuSprite *sprite_38;
    UiMenuSprite *sprite_3C;
    u8 pad_40[0x0C];
    UiMenuSprite *sprite_4C;
    UiMenuSprite *sprite_50;
    void *pad_54;
    UiMenuSprite *sprite_58;
    u8 pad_5C[4];
    f32 fade_progress;
    f32 fade_timer;
    f32 fade_step;
    s8 slide_timer;
    s8 bar_fade_state;
    u8 pad_6E[2];
    UiMenuSharedState *shared_state;
} UiMenuHudNode;

typedef struct UiMenuStateObject {
    u8 pad_00[0x08];
    UiMenuStateEntry state_stack[3];
    s16 state_depth;
} UiMenuStateObject;

typedef struct UiMenuTriggerState {
    u8 pad_00[0x1A];
    u16 trigger_flags;
} UiMenuTriggerState;

typedef struct UiMenuTaskNode {
    u8 pad_00[0x08];
    UiMenuStateEntry state_stack[3];
    s16 state_depth;
    u8 pad_10[0x24];
    UiMenuTriggerState *trigger_state;
} UiMenuTaskNode;

#endif /* UI_MENU_AND_FRONTEND_BETA_H */
