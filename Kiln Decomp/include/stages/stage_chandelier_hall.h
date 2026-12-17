#ifndef STAGE_CHANDELIER_HALL_H
#define STAGE_CHANDELIER_HALL_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*ChandelierActionFn)(void *node);
typedef s32 (*ChandelierCollisionFn)(void *node, void *col_ctx);

/* Moving fire platform outer state-machine indices */
typedef enum FirePlatformState {
    FIRE_PLATFORM_STATE_ALLOC = 0,
    FIRE_PLATFORM_STATE_INIT = 1,
    FIRE_PLATFORM_STATE_UPDATE = 2
} FirePlatformState;

/* Stage drop-selector switch indices for gGameState.state_field_287E */
typedef enum ChandelierDropSlot {
    CHANDELIER_DROP_SLOT_0 = 0,
    CHANDELIER_DROP_SLOT_1 = 1,
    CHANDELIER_DROP_SLOT_2 = 2,
    CHANDELIER_DROP_SLOT_3 = 3,
    CHANDELIER_DROP_SLOT_4 = 4
} ChandelierDropSlot;

/* State-machine stack slot embedded at offset 0x08 in stage objects */
typedef struct ChandelierStateSlot {
    u8 counter;
    u8 state_id;
} ChandelierStateSlot;

/* Per-variant configuration for swinging chandelier display lists and sound */
typedef struct ChandelierConfig {
    u32 primary_dl_off;
    u32 secondary_dl_off;
    u16 reserved_08;
    u16 sound_id;
} ChandelierConfig;

/* Placement / spawn record referenced by stage objects and item selector */
typedef struct ChandelierPlacement {
    u32 reserved_00;
    u8 spawn_info[20];
    u16 variant_id;
} ChandelierPlacement;

/* Scene-graph figure node layout used by chandelier hall stage objects */
typedef struct ChandelierFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct ChandelierFigure *parent;
    struct ChandelierFigure *prev_sibling;
    struct ChandelierFigure *next_sibling;
    struct ChandelierFigure *first_child;
    u8 light_color[4];
    u32 reserved_1C;
    u32 reserved_20;
    u8 fog_color[4];
    u32 reserved_28[5];
    void *dl_handle;
    s32 asset_bank;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 reserved_64[4];
    void *dl_data;
} ChandelierFigure;

/* Hitbox group handle allocated by the VFX/hitbox manager */
typedef struct ChandelierHitboxGroup {
    u16 flags_00;
    u16 flags_02;
    u16 reserved_04;
    s16 damage;
    u16 reserved_08;
    u16 attr_flags;
    u32 reserved_0C[18];
    s32 hit_triggered;
    u32 reserved_58;
    f32 knockback_param;
} ChandelierHitboxGroup;

/* Individual oriented hitbox volume attached to a hitbox group */
typedef struct ChandelierHitbox {
    u16 active_flags;
    u16 shape_flags;
    u16 reserved_04;
    s16 damage;
    u16 reserved_08[5];
    Vec3s rot;
    Vec3f offset;
    f32 radius;
    f32 height;
    u8 reserved_2C[31];
    u8 hit_state;
} ChandelierHitbox;

/* Swinging chandelier actor object */
typedef struct ChandelierObj {
    u16 flags;
    u16 header_pad;
    u32 attributes;
    ChandelierStateSlot state_slots[3];
    s16 state_depth;
    ChandelierActionFn destroy_cb;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ChandelierFigure *figure;
    u32 reserved_28[3];
    const ChandelierConfig *config;
    u16 swing_phase;
    u16 phase_pad;
    ChandelierHitboxGroup *hitbox_group;
    ChandelierActionFn prev_destroy_cb;
    f32 swing_speed;
    s32 sound_handle;
    u32 reserved_4C[9];
    ChandelierPlacement *placement;
} ChandelierObj;

/* Dynamically allocated work block (0x48 bytes) for the moving fire platform */
typedef struct FirePlatformWork {
    u32 header_reserved[2];
    u16 move_phase;
    u8 direction;
    u8 direction_pad;
    u16 wait_timer;
    u16 timer_pad;
    f32 speed;
    Vec3f target_pos;
    ChandelierActionFn prev_destroy_cb;
    Vec3f collision_sync;
    ChandelierHitboxGroup *hitbox_group;
    ChandelierHitbox *side_hitbox_a;
    ChandelierHitbox *side_hitbox_b;
    ChandelierHitbox *top_fire_hitbox;
    s32 sound_handle;
    void *flame_sprite_group;
} FirePlatformWork;

/* Moving flaming platform actor object */
typedef struct FirePlatformObj {
    u16 flags;
    u16 header_pad;
    u32 attributes;
    ChandelierStateSlot state_slots[3];
    s16 state_depth;
    ChandelierActionFn destroy_cb;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ChandelierFigure *figure;
    u32 reserved_28[3];
    FirePlatformWork *work;
    u32 reserved_38[10];
    ChandelierCollisionFn collision_cb;
    u32 reserved_64;
    void *collision_mesh;
    u32 reserved_6C;
    ChandelierPlacement *placement;
} FirePlatformObj;

#endif /* STAGE_CHANDELIER_HALL_H */
