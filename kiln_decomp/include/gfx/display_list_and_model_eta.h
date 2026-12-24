#ifndef GFX_DISPLAY_LIST_AND_MODEL_ETA_H
#define GFX_DISPLAY_LIST_AND_MODEL_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte hierarchical state stack entry */
typedef struct CvlModelStateSlot {
    u8 step;
    u8 id;
} CvlModelStateSlot;

/* Keyframe record in 64-byte animation tables */
typedef struct DisplayListAndCvlAnimKeyframe {
    u32 words[15];
    u32 flags_3C;
} DisplayListAndCvlAnimKeyframe;

/* 28-byte animation track slot */
typedef struct DisplayListAndCvlAnimTrackSlot {
    u8 flags;
    u8 pad_01;
    u8 scale_byte;
    u8 frame_idx;
    u8 pad_04;
    u8 computed_05;
    u8 sub_idx;
    u8 pad_07;
    void *anim_data;
    DisplayListAndCvlAnimKeyframe *keyframes;
    u32 pad_10;
    s32 track_word_a;
    s32 track_word_b;
} DisplayListAndCvlAnimTrackSlot;

/* Dual-track animation controller embedded at offset 0x58 of body state */
typedef struct CvlAnimController {
    u8 active_flags;
    u8 pad_01[7];
    DisplayListAndCvlAnimTrackSlot tracks[2];
} CvlAnimController;

/* Model physics and animation state block (node->body) */
typedef struct CvlModelBodyState {
    u32 state_flags;
    u32 pad_04;
    u32 motion_flags;
    u32 sub_flags;
    u8 pad_10[8];
    s32 next_state;
    u32 pad_1C;
    f32 height_20;
    u8 pad_24[16];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    f32 pad_40;
    f32 scale_44;
    u8 pad_48[16];
    CvlAnimController anim;
    u8 pad_98[78];
    s16 target_yaw;
    s16 anim_id;
    u8 pad_EA[14];
    s16 grounded_flag;
    u8 pad_FA[410];
    f32 min_speed;
    u8 pad_298[12];
    f32 max_speed;
    f32 speed_scale;
    f32 gravity_2AC;
    f32 accel_base;
    f32 accel_slope;
    f32 accel_base_b;
    f32 accel_slope_b;
    f32 speed_scale_b;
    f32 turn_speed_a;
    f32 turn_speed_b;
    f32 turn_speed_c;
} CvlModelBodyState;

/* Figure transform data referenced by model controller */
typedef struct CvlModelFigure {
    u8 pad_00[80];
    Vec3f pos;
    s16 rot_x;
    s16 yaw;
} CvlModelFigure;

/* Hierarchical model state-machine controller node */
typedef struct CvlModelCtrl {
    u8 pad_00[8];
    CvlModelStateSlot states[3];
    s16 state_depth;
    u8 pad_10[20];
    CvlModelFigure *figure;
    u8 pad_28[12];
    CvlModelBodyState *body;
} CvlModelCtrl;

/* Global input and directional state block */
typedef struct CvlInputMotionState {
    u8 pad_00[4];
    u16 buttons_04;
    u16 buttons_06;
    u16 buttons_08;
    u8 pad_0A[24];
    s16 stick_angle;
    u8 pad_24[8];
    f32 stick_dir_x;
    f32 stick_dir_z;
    f32 stick_mag;
} CvlInputMotionState;

/* Global target direction block */
typedef struct CvlDirectionState {
    u8 pad_00[16];
    Vec3f dir;
} CvlDirectionState;

typedef void (*CvlModelStateFn)(void *);
typedef s32 (*CvlModelCheckFn)(void *);

#endif /* GFX_DISPLAY_LIST_AND_MODEL_ETA_H */
