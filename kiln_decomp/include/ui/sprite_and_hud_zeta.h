#ifndef UI_SPRITE_AND_HUD_ZETA_H
#define UI_SPRITE_AND_HUD_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct UiSpriteVisualEntry {
    u32 reserved_00;
    u32 prim_color;
    u32 env_color;
    u8 reserved_0C[0x1C];
} UiSpriteVisualEntry;

typedef struct UiSpriteDescEntry {
    u32 flags;
    u32 frame_desc;
} UiSpriteDescEntry;

typedef struct SpriteAndHudUiSpriteFigureV2 {
    s16 kind_flags;
    u16 flags;
    u8 pad_04[0x14];
    u32 prim_color;
    u32 color_rgba;
    u8 pad_20[0x14];
    u32 anim_data_addr;
    u32 pad_38;
    u32 frame_desc;
    u32 param_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    void *ctrl_data;
    u8 pad_78[0x30];
    Vec3f world_pos;
} SpriteAndHudUiSpriteFigureV2;

typedef struct SpriteAndHudUiSpriteControllerV2 {
    u32 flags;
    u32 mode_flags;
    s32 slot_state;
    u16 frame_counter;
    u16 pad_0E;
    s32 state_10;
    u8 pad_14[0x08];
    SpriteAndHudUiSpriteFigureV2 *figure;
    SpriteAndHudUiSpriteFigureV2 *target_figure;
    u32 pad_24;
    struct SpriteAndHudUiSpriteControllerV2 *first_child;
    struct SpriteAndHudUiSpriteControllerV2 *next_sibling;
    struct SpriteAndHudUiSpriteControllerV2 *prev_sibling;
    u8 pad_34[0x18];
    u16 speed_div;
    u16 delay_frames;
    u16 fade_in_frames;
    u16 fade_out_frames;
    u16 hold_frames;
    u8 target_alpha;
    u8 pad_57;
    u16 angle_step;
    u16 pad_5A;
    Vec3f target_scale;
    u8 pad_68[0x08];
    f32 pulse_scale;
} SpriteAndHudUiSpriteControllerV2;

typedef struct UiSpriteInitParams {
    u32 pad_00;
    u32 prim_color;
    u32 color_rgba;
    Vec3f scale;
    u8 pad_18;
    u8 param_19;
    u16 param_1A;
    u16 param_1C;
    u16 param_1E;
    u16 pad_20;
    u16 param_22;
} UiSpriteInitParams;

typedef struct UiSpritePoolState {
    u8 pad_00[6];
    s16 active_count;
    void *default_parent;
    SpriteAndHudUiSpriteControllerV2 *list_head;
    SpriteAndHudUiSpriteControllerV2 *list_tail;
} UiSpritePoolState;

#define UI_SPRITE_COLOR_SLOT_MASK  0x70000000U
#define UI_SPRITE_COLOR_SLOT_0     0x00000000U
#define UI_SPRITE_COLOR_SLOT_1     0x10000000U
#define UI_SPRITE_COLOR_SLOT_3     0x30000000U
#define UI_SPRITE_COLOR_SLOT_4     0x40000000U

#define UI_SPRITE_ANIM_MODE_MASK   0x0700
#define UI_SPRITE_ANIM_MODE_000    0x0000
#define UI_SPRITE_ANIM_MODE_100    0x0100
#define UI_SPRITE_ANIM_MODE_300    0x0300
#define UI_SPRITE_ANIM_MODE_400    0x0400

#endif /* UI_SPRITE_AND_HUD_ZETA_H */
