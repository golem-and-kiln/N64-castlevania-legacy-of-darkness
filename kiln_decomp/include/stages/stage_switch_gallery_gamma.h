#ifndef STAGE_SWITCH_GALLERY_GAMMA_H
#define STAGE_SWITCH_GALLERY_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*StageSwitchGalleryCallback)(void *);
typedef s32 (*StageSwitchGalleryStepCallback)(void *);
typedef void *(*StageSwitchGallerySpriteCallback)(void *);

typedef enum StageSwitchGalleryFullState {
    GALLERY_STATE_BLOCK_TRIGGER = 0,
    GALLERY_STATE_BLOCK_FALL = 1,
    GALLERY_STATE_ROCK_INIT = 2,
    GALLERY_STATE_ROCK_WAIT = 3,
    GALLERY_STATE_ROCK_FINISH = 4,
    GALLERY_STATE_ROCK_SPAWN = 5,
    GALLERY_STATE_ROCK_FALL = 6
} StageSwitchGalleryFullState;

typedef enum StageSwitchGalleryRockState {
    GALLERY_ROCK_STATE_INIT = 0,
    GALLERY_ROCK_STATE_WAIT = 1,
    GALLERY_ROCK_STATE_FINISH = 2,
    GALLERY_ROCK_STATE_SPAWN = 3,
    GALLERY_ROCK_STATE_FALL = 4
} StageSwitchGalleryRockState;

typedef enum StageSwitchGalleryRockFallState {
    GALLERY_ROCK_FALL_SPAWN = 0,
    GALLERY_ROCK_FALL_STEP = 1
} StageSwitchGalleryRockFallState;

typedef struct StageSwitchGalleryStateSlot {
    u8 sub_state;
    u8 state;
} StageSwitchGalleryStateSlot;

typedef struct StageSwitchGalleryVfx {
    u16 flags_00;
    u16 pad_02;
    s16 active_04;
    u16 pad_06;
    s16 duration_08;
    u16 flags_0A;
    u8 pad_0C;
    u8 mode_0D;
    u8 pad_0E[0x3C];
    u8 trigger_4A;
    u8 pad_4B[0x15];
    f32 param_60;
    f32 param_64;
} StageSwitchGalleryVfx;

typedef struct StageSwitchGalleryFigure {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    u8 color_rgba[4];
    u8 pad_1C[0x08];
    u32 fog_color;
    u8 pad_28[0x10];
    u32 phys_addr;
    u32 dl_addr;
    u32 param_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    void *atari_work;
} StageSwitchGalleryFigure;

typedef struct StageSwitchGalleryFallWork {
    u32 pad_00;
    StageSwitchGalleryVfx *vfx;
    StageSwitchGalleryCallback prev_callback;
    s32 fade_counter;
    f32 fall_speed;
} StageSwitchGalleryFallWork;

typedef struct StageSwitchGalleryRestWork {
    u8 pad_00[0x20];
    s32 step_counter;
} StageSwitchGalleryRestWork;

typedef struct StageSwitchGalleryBlockObj {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    StageSwitchGalleryStateSlot state_slots[3];
    s16 state_depth;
    StageSwitchGalleryCallback callback;
    u8 pad_14[0x10];
    StageSwitchGalleryFigure *figure;
    u8 pad_28[0x0C];
    void *work;
    u8 pad_38[0x30];
    void *atari_work;
} StageSwitchGalleryBlockObj;

typedef struct StageSwitchGalleryRockObj {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    StageSwitchGalleryStateSlot state_slots[3];
    s16 state_depth;
    StageSwitchGalleryCallback callback;
    u8 pad_14[0x10];
    StageSwitchGalleryFigure *figure;
    u8 pad_28[0x0C];
    Vec3f start_pos;
    s16 fall_timer;
    s16 spawn_count;
    s32 sfx_handle;
} StageSwitchGalleryRockObj;

typedef struct StageSwitchGalleryTrailState {
    u8 pad_00[0x08];
    f32 vel_y;
} StageSwitchGalleryTrailState;

#endif /* STAGE_SWITCH_GALLERY_GAMMA_H */
