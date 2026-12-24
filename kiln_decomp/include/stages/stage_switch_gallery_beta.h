#ifndef STAGE_SWITCH_GALLERY_BETA_H
#define STAGE_SWITCH_GALLERY_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Segment 6 display-list addresses for gallery overlay blocks */
#define GALLERY_SEG06_FALLING_OVERLAY  0x06024EC8U
#define GALLERY_SEG06_STATIC_OVERLAY   0x060245D0U
#define GALLERY_DLIST_ALT_TEX_FLAG     0x40000000U
#define GALLERY_TEX_VARIANT_NONE       0xFF

/* Actor & figure flag bitmasks */
#define GALLERY_ACTOR_ACTIVE_FLAGS     0x1800U
#define GALLERY_ACTOR_CLEAR_MASK       0xF7FFU
#define GALLERY_FIG_RENDER_FLAGS       0x0900U
#define GALLERY_FIG_HIDDEN_MASK        0x7FFF

/* Sound & dust particle constants */
#define GALLERY_SFX_BLOCK_RUMBLE       0x029E
#define GALLERY_SFX_STEP_CRUMBLE       0x035F
#define GALLERY_DUST_SPRITE_ID         0x001E
#define GALLERY_DUST_SPAWN_FLAGS       0x20000000
#define GALLERY_DUST_COLOR_RGBA        0x574830FFU
#define GALLERY_DUST_COLOR_FLAG        0x0800
#define GALLERY_DUST_SCALE_SET_FLAG    0x8000
#define GALLERY_DUST_SCALE_MUL_FLAG    0x2000
#define GALLERY_DUST_VEL_FLAG          0x4000
#define GALLERY_GAME_FLAG_HARD_MODE    0x0040

typedef s32 (*StageGalleryDestroyFn)(void *);
typedef s32 (*StageGalleryHitFn)(void *, void *);

/* Falling block top-level state IDs */
typedef enum StageGalleryFallState {
    GALLERY_FALL_STATE_ALLOC = 0,
    GALLERY_FALL_STATE_INIT = 1,
    GALLERY_FALL_STATE_WAIT_RISE = 2,
    GALLERY_FALL_STATE_RISE = 3,
    GALLERY_FALL_STATE_ACTIVE_FALL = 4
} StageGalleryFallState;

/* Static block top-level state IDs */
typedef enum StageGalleryStaticState {
    GALLERY_STATIC_STATE_ALLOC = 0,
    GALLERY_STATIC_STATE_INIT = 1,
    GALLERY_STATIC_STATE_IDLE = 2
} StageGalleryStaticState;

/* Crumbling step top-level and active sub-state IDs */
typedef enum StageGalleryStepState {
    GALLERY_STEP_STATE_ALLOC = 0,
    GALLERY_STEP_STATE_INIT = 1,
    GALLERY_STEP_STATE_ACTIVE = 2
} StageGalleryStepState;

typedef enum StageGalleryStepSubState {
    GALLERY_STEP_SUB_WAIT_CRUMBLE = 0,
    GALLERY_STEP_SUB_FALL_FADE = 1
} StageGalleryStepSubState;

/* State indices for the following gallery object dispatcher */
typedef enum StageGalleryTailState {
    GALLERY_TAIL_STATE_0 = 0,
    GALLERY_TAIL_STATE_1 = 1,
    GALLERY_TAIL_STATE_2 = 2,
    GALLERY_TAIL_STATE_3 = 3,
    GALLERY_TAIL_STATE_4 = 4,
    GALLERY_TAIL_STATE_5 = 5,
    GALLERY_TAIL_STATE_6 = 6,
    GALLERY_TAIL_STATE_7 = 7,
    GALLERY_TAIL_STATE_8 = 8,
    GALLERY_TAIL_STATE_9 = 9
} StageGalleryTailState;

/* 4-byte RGBA color slot stored on gallery figure nodes */
typedef struct StageGalleryColor {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageGalleryColor;

/* 2-byte hierarchical state slot (step counter + current state index) */
typedef struct StageSwitchGalleryStageGalleryStateSlot {
    u8 step_count;
    u8 state_id;
} StageSwitchGalleryStageGalleryStateSlot;

/* Spawn descriptor attached to gallery platform/step actors */
typedef struct StageGallerySpawnInfo {
    u32 header;
    Vec3f origin;
    u32 reserved_10;
    u32 reserved_14;
    u16 variant_id;
    u16 reserved_1A;
} StageGallerySpawnInfo;

/* Renderable model/figure node for gallery blocks and breakable steps */
typedef struct StageGalleryFigure {
    s16 flags;
    u16 render_flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    StageGalleryColor prim_color;
    u32 reserved_1C;
    u32 reserved_20;
    StageGalleryColor env_color;
    s16 tex_param_a;
    s16 tex_param_b;
    u32 reserved_2C;
    u32 reserved_30;
    u32 reserved_34;
    u32 palette_phys_addr;
    u32 dlist_addr;
    s32 asset_base;
    u32 reserved_44;
    u32 reserved_48;
    u32 reserved_4C;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    s32 reserved_70;
    void *collider;
} StageGalleryFigure;

/* Overlay model variant entry for falling and static gallery blocks */
typedef struct StageGalleryOverlaySpec {
    u32 dlist_addr;
    s16 tex_param_a;
    s16 tex_param_b;
} StageGalleryOverlaySpec;

/* Work-data payload for falling gallery blocks (0x28 bytes inside 0x30 work block) */
typedef struct StageGalleryFallData {
    StageGalleryDestroyFn prev_destroy_fn;
    s32 sound_handle;
    Vec3f motion_delta;
    s32 triggered;
    s32 fall_timer;
    u16 fast_drop_started;
    s16 rise_trigger;
    u16 dust_enabled;
    s16 fast_drop_active;
    u8 sound_started;
    u8 pad_25[3];
} StageGalleryFallData;

typedef struct StageGalleryFallWork {
    u32 header_00;
    u32 header_04;
    StageGalleryFallData data;
} StageGalleryFallWork;

/* Minimal work block for static gallery blocks (0x0C bytes) */
typedef struct StageGalleryStaticWork {
    u32 header_00;
    u32 header_04;
    StageGalleryDestroyFn prev_destroy_fn;
} StageGalleryStaticWork;

/* Work-data payload for crumbling/breakable steps (0x24 bytes inside 0x2C work block) */
typedef struct StageGalleryStepData {
    StageGalleryDestroyFn prev_destroy_fn;
    s32 reserved_04;
    Vec3f motion_delta;
    s32 triggered;
    f32 fade_progress;
    s32 alpha_fixed;
    s16 delay_frames;
    s16 pad_22;
} StageGalleryStepData;

typedef struct StageGalleryStepWork {
    u32 header_00;
    u32 header_04;
    StageGalleryStepData data;
} StageGalleryStepWork;

/* Gallery stage actor node layout */
typedef struct StageGalleryActor {
    u16 flags;
    u16 kind_id;
    u32 frame_timer;
    StageSwitchGalleryStageGalleryStateSlot state_slots[3];
    s16 state_depth;
    StageGalleryDestroyFn destroy_fn;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageGalleryFigure *figure;
    u32 reserved_28;
    u32 reserved_2C;
    u32 reserved_30;
    void *work;
    u32 reserved_38;
    u32 reserved_3C;
    u32 reserved_40;
    u32 reserved_44;
    u32 reserved_48;
    u32 reserved_4C;
    u32 reserved_50;
    u32 reserved_54;
    u32 reserved_58;
    u32 reserved_5C;
    StageGalleryHitFn hit_cb;
    u32 reserved_64;
    void *collider;
    u32 reserved_6C;
    StageGallerySpawnInfo *spawn_info;
} StageGalleryActor;

#endif /* STAGE_SWITCH_GALLERY_BETA_H */
