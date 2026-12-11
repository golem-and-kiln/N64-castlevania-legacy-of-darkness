#ifndef UI_SPRITE_AND_HUD_ETA_H
#define UI_SPRITE_AND_HUD_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* UI sprite transform & figure block associated with a sprite controller */
typedef struct UiSpriteFigure {
    s16 flags;
    u16 attr_flags;
    u8 pad_04[20];
    s32 color_primary;
    union {
        s32 word;
        struct {
            u8 r;
            u8 g;
            u8 b;
            u8 alpha;
        } channels;
    } tint;
    u8 pad_20[48];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
    u8 pad_74[52];
    Vec3f alt_pos;
} UiSpriteFigure;

/* Child overlay/fade helper node allocated by UiSprite_Math_0131 */
typedef struct UiSpriteChildNode {
    s16 type_id;
    u16 flags;
    u8 pad_04[4];
    u8 obj_state[6];
    u16 obj_index;
    void (*destroy_fn)(void *);
    u8 pad_14[32];
    Vec3f pos;
    f32 start_val;
    f32 current_val;
    s32 color_word;
    u8 pad_4C[20];
    f32 step_val;
} UiSpriteChildNode;

/* Embedded archive/animation playback state at offset 0x34 of UiSpriteController */
typedef struct UiSpriteArchiveState {
    u8 flags;
    u8 pad_01;
    u8 active;
    u8 pad_03[2];
    u8 anim_id;
    u8 pad_06[4];
    u16 control_flags;
    u8 pad_0C[4];
} UiSpriteArchiveState;

/* UI sprite and HUD element controller state */
typedef struct UiSpriteController {
    u32 flags;
    u32 sub_flags;
    u8 pad_08[4];
    u16 timer;
    u16 state_timer;
    u8 pad_10[4];
    UiSpriteFigure *aux_node;
    UiSpriteChildNode *child_node;
    UiSpriteFigure *figure;
    u8 pad_20[8];
    void *notify_target;
    u8 pad_2C[8];
    UiSpriteArchiveState archive_state;
    void *callback;
    u8 pad_48[4];
    u16 anim_id_word;
    u16 mode_param;
    u16 fade_duration;
    u16 duration;
    u16 end_time;
    u8 base_alpha;
    u8 pad_57;
    s16 step_rate;
    u16 pad_5A;
    Vec3f scale_step;
    s16 fade_in_time;
    s16 fade_out_time;
    s16 blink_step;
    u16 pad_6E;
    f32 extra_weight;
} UiSpriteController;

/* Timing header view for global game state frame scale */
typedef struct UiGameStateTiming {
    u8 pad_00[8];
    f32 frame_scale;
} UiGameStateTiming;

#endif /* UI_SPRITE_AND_HUD_ETA_H */
