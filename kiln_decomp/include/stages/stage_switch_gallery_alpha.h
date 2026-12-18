#ifndef STAGE_SWITCH_GALLERY_ALPHA_H
#define STAGE_SWITCH_GALLERY_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* RSP segment 0x06 display list offsets for platform symbol decals */
#define STAGE_GALLERY_SYMBOL_DL_PRIMARY  0x06024EC8U
#define STAGE_GALLERY_SYMBOL_DL_ALT      0x060245D0U

/* Common flag and geometry constants for switch gallery platforms */
#define STAGE_GALLERY_ROW_COUNT          7
#define STAGE_GALLERY_SYMBOL_COUNT       21
#define STAGE_GALLERY_SYMBOL_NO_TEX      0xFF
#define STAGE_GALLERY_RENDER_FLAGS       0x0900U
#define STAGE_GALLERY_FLAG_HIDDEN        0x8000U
#define STAGE_GALLERY_FLAG_VISIBLE_MASK  0x7FFFU

typedef enum StageSwitchBlockState {
    STAGE_SWITCH_BLOCK_WAIT_TRIGGER = 0,
    STAGE_SWITCH_BLOCK_FALLING = 1,
    STAGE_SWITCH_BLOCK_FADE_RESPAWN = 2
} StageSwitchBlockState;

typedef enum StageGalleryCtrlState {
    STAGE_GALLERY_CTRL_INIT = 0,
    STAGE_GALLERY_CTRL_WAIT_START = 1,
    STAGE_GALLERY_CTRL_STEP_CENTER = 2,
    STAGE_GALLERY_CTRL_STEP_SIDE = 3,
    STAGE_GALLERY_CTRL_FINISH = 4
} StageGalleryCtrlState;

typedef enum StagePlatformStateId {
    STAGE_PLATFORM_ALLOC_WORK = 0,
    STAGE_PLATFORM_INIT_MODEL = 1,
    STAGE_PLATFORM_WAIT_RISE = 2,
    STAGE_PLATFORM_RISING = 3,
    STAGE_PLATFORM_ACTIVE_SINK = 4
} StagePlatformStateId;

typedef struct StageGalleryRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageGalleryRgba;

typedef struct StageGalleryStateSlot {
    u8 step_count;
    u8 state_id;
} StageGalleryStateSlot;

typedef struct StageGalleryPlacement {
    u32 header_flags;
    Vec3f spawn_pos;
    u8 reserved_10[8];
    u16 slot_index;
    u16 reserved_1A;
} StageGalleryPlacement;

typedef struct StageGalleryModel {
    u16 flags;
    u16 render_flags;
    u8 reserved_04[0x14];
    StageGalleryRgba prim_color;
    u8 reserved_1C[0x08];
    StageGalleryRgba env_color;
    s16 tex_param_a;
    s16 tex_param_b;
    u8 reserved_2C[0x0C];
    u32 material_phys_addr;
    void *dlist_seg_addr;
    s32 segment_base;
    u8 reserved_44[0x0C];
    Vec3f pos;
    u8 reserved_5C[0x18];
    void *collision_handle;
} StageGalleryModel;

typedef struct StageGalleryHitbox {
    u16 flags;
    u16 reserved_02;
    s16 active_flag;
    s16 damage_param;
    u16 reserved_08;
    u16 mode_flags;
    u8 reserved_0C;
    u8 hit_type;
    u8 reserved_0E[0x4A];
    f32 min_x;
    f32 reserved_5C;
    f32 max_x;
    f32 max_y;
} StageGalleryHitbox;

typedef struct StageGallerySwitchWork {
    u32 reserved_00;
    StageGalleryHitbox *hitbox;
    s32 (*orig_destroy)(void *);
    u8 reserved_0C[0x0C];
    f32 fall_speed;
    s32 fade_alpha;
} StageGallerySwitchWork;

typedef struct StageGalleryPlatformState {
    s32 (*orig_destroy)(void *);
    s32 sound_handle;
    Vec3f motion_pos;
    s32 stepped_on;
    s32 sink_timer;
    u16 alarm_triggered;
    s16 rise_enabled;
    u16 reserved_20;
    s16 force_fall;
    u8 sfx_started;
    u8 reserved_25[3];
} StageGalleryPlatformState;

typedef struct StageGalleryPlatformWork {
    u32 reserved_00;
    void *aux_ptr;
    StageGalleryPlatformState state;
} StageGalleryPlatformWork;

typedef struct StageGalleryObject {
    u16 flags;
    u16 kind_id;
    u32 timer;
    StageGalleryStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 reserved_14[0x10];
    StageGalleryModel *model;
    u8 reserved_28[0x0C];
    void *work;
    s32 row_index;
    u8 reserved_3C[0x24];
    s32 (*collision_cb)(void *, void *);
    u32 reserved_64;
    void *collision_data;
    u32 reserved_6C;
    StageGalleryPlacement *placement;
} StageGalleryObject;

typedef struct StageGallerySparkNode {
    u8 header[0x34];
    Vec3f pos;
} StageGallerySparkNode;

typedef struct StageGallerySymbolDesc {
    u32 dlist_seg_addr;
    s16 tex_param_a;
    s16 tex_param_b;
} StageGallerySymbolDesc;

#endif /* STAGE_SWITCH_GALLERY_ALPHA_H */
