#ifndef STAGES_STAGE_MONSYO_BRIDGE_BETA_H
#define STAGES_STAGE_MONSYO_BRIDGE_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Four-byte RGBA color word matching scene lighting/fog slots */
typedef struct StageBridgeColorRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageBridgeColorRgba;

/* Nested state-machine frame slot (2 bytes per depth level) */
typedef struct StageMonsyoBridgeStageBridgeStateSlot {
    u8 ticks;
    u8 step;
} StageMonsyoBridgeStageBridgeStateSlot;

/* Spawn descriptor attached to bridge stage actors */
typedef struct StageBridgeSpawnParam {
    u32 header_flags;
    Vec3f pos;
    Vec3s rot;
    u16 pad_16;
    u16 variant;
    u16 pad_1A;
} StageBridgeSpawnParam;

/* Scene model instance used by crest wall, bridge, and stone door actors */
typedef struct StageBridgeModel {
    u16 type_flags;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    s32 joint_data;
    StageBridgeColorRgba tint;
    void *matrix_ptr;
    void *draw_list;
    StageBridgeColorRgba fog_color;
    s16 render_mode_a;
    s16 render_mode_b;
    u32 reserved_2c;
    u32 reserved_30;
    u32 reserved_34;
    u32 tex_phys_addr;
    u32 display_list_addr;
    s32 segment_base;
    u32 reserved_44;
    u32 reserved_48;
    u32 reserved_4c;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    void *extra_ptr;
    void *collision;
} StageBridgeModel;

/* Individual hitbox volume bound to a hitbox group */
typedef struct StageBridgeHitboxVolume {
    u16 flags;
    u16 kind;
    u16 layer;
    u16 pad_06;
    s16 health;
    u16 mode_flags;
    u16 pad_0c;
    u16 pad_0e;
    u16 pad_10;
    u16 volume_flags;
    u32 pad_14;
    Vec3f offset;
    f32 half_width;
    f32 half_depth;
} StageBridgeHitboxVolume;

/* Hitbox group / attack collider state */
typedef struct StageBridgeHitbox {
    u16 flags;
    u16 kind;
    u16 layer;
    s16 power;
    s16 health;
    u16 mode_flags;
    u8 pad_0c;
    u8 active_flag;
    u8 pad_0e[60];
    u8 hit_flag;
    u8 pad_4b[3];
    s16 angle_x;
    s16 angle_y;
    s16 angle_z;
    Vec3f center;
    f32 radius;
    f32 length;
} StageBridgeHitbox;

/* Sprite particle user payload for crest seal flash particles */
typedef struct StageBridgeParticleExtra {
    u32 header_00;
    u32 header_04;
    u32 header_08;
    u32 ref_handle;
    StageBridgeModel *target_model;
    s16 state_val;
    s16 pad_16;
    u32 pad_18;
    u32 pad_1c;
    Vec3f offset;
} StageBridgeParticleExtra;

/* Embedded animation controller block inside bridge seal work data */
typedef struct StageBridgeAnimState {
    u8 flags;
    u8 pad_01[27];
} StageBridgeAnimState;

/* Work buffer for destructible crest wall actor */
typedef struct StageCrestWallWork {
    u32 reserved_00;
    StageBridgeHitbox *hitbox;
    s32 fade_alpha;
    f32 fall_speed;
    s32 (*prev_cleanup)(void *);
} StageCrestWallWork;

/* Destructible crest wall actor node */
typedef struct StageCrestWallActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageMonsyoBridgeStageBridgeStateSlot state_slots[3];
    s16 state_depth;
    s32 (*cleanup_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageBridgeModel *main_model;
    void *aux_a;
    void *aux_b;
    void *aux_c;
    StageCrestWallWork *work;
    u32 pad_38[12];
    void *collision;
    u32 pad_6c;
    StageBridgeSpawnParam *spawn_param;
} StageCrestWallActor;

/* Work buffer for floating bridge seal mechanism (0x54 bytes on target) */
typedef struct StageBridgeSealWork {
    u32 header_00;
    u32 header_04;
    u32 sub_pad_08;
    u32 sub_pad_0c;
    u32 sub_pad_10;
    u32 sub_pad_14;
    StageBridgeHitbox *hitbox;
    void (*prev_cleanup)(void *);
    void *sprite_handle;
    StageBridgeAnimState anim;
    s32 sound_handle;
    StageBridgeModel *chain_model;
    StageBridgeModel *anim_model;
    s16 fade_alpha;
    s16 step_timer;
    s16 delay_timer;
    s16 state_flag;
} StageBridgeSealWork;

/* Floating bridge seal mechanism actor node */
typedef struct StageBridgeSealActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageMonsyoBridgeStageBridgeStateSlot state_slots[3];
    s16 state_depth;
    void (*cleanup_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageBridgeModel *main_model;
    void *reserved_28;
    StageBridgeModel *anim_model;
    StageBridgeModel *seal_model;
    StageBridgeSealWork *work;
    u32 pad_38[12];
    void *collision;
    u32 pad_6c;
    StageBridgeSpawnParam *spawn_param;
} StageBridgeSealActor;

/* Sliding stone door actor node with inline movement state */
typedef struct StageSlideDoorActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageMonsyoBridgeStageBridgeStateSlot state_slots[3];
    s16 state_depth;
    s32 (*cleanup_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageBridgeModel *main_model;
    void *reserved_28;
    void *reserved_2c;
    void *reserved_30;
    f32 slide_speed;
    s16 dust_timer;
    s16 pad_3a;
    f32 target_x;
    s32 (*prev_cleanup)(void *);
    s32 sound_handle;
    u32 pad_48[8];
    void *collision;
    u32 pad_6c;
    StageBridgeSpawnParam *spawn_param;
} StageSlideDoorActor;

/* Rising drawbridge platform actor node with inline rise state */
typedef struct StageDrawbridgeActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageMonsyoBridgeStageBridgeStateSlot state_slots[3];
    s16 state_depth;
    s32 (*cleanup_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageBridgeModel *main_model;
    void *reserved_28;
    void *reserved_2c;
    void *reserved_30;
    s32 (*prev_cleanup)(void *);
    f32 rise_speed;
    f32 target_y;
    s16 rise_timer;
    s16 pad_42;
    u32 pad_44[9];
    void *collision;
    u32 pad_6c;
    StageBridgeSpawnParam *spawn_param;
} StageDrawbridgeActor;

/* Sound attenuation profile passed to 3D SFX spatializer */
typedef struct StageBridgeSfxRange {
    f32 min_dist;
    f32 max_dist;
    f32 falloff;
    f32 reserved;
} StageBridgeSfxRange;

/* Dynamic lighting flash configuration for bridge activation */
typedef struct StageBridgeLightingParams {
    u32 primary_color;
    u32 override_color;
    u32 ambient_color;
    u32 diffuse_color_a;
    u32 diffuse_color_b;
    u32 reserved_14;
    u32 reserved_18;
} StageBridgeLightingParams;

/* Integer 3D spawn point for sliding door dust clouds */
typedef struct StageBridgePoint3i {
    s32 x;
    s32 y;
    s32 z;
} StageBridgePoint3i;

/* State-machine step enums for the four bridge stage actor dispatchers */
typedef enum StageCrestWallState {
    STAGE_CREST_WALL_WAIT_HIT = 0,
    STAGE_CREST_WALL_FADE_FALL = 1
} StageCrestWallState;

typedef enum StageBridgeSealState {
    STAGE_BRIDGE_SEAL_ALLOC_WORK = 0,
    STAGE_BRIDGE_SEAL_INIT = 1,
    STAGE_BRIDGE_SEAL_RUN = 2
} StageBridgeSealState;

typedef enum StageBridgeSealSubState {
    STAGE_BRIDGE_SEAL_SUB_WAIT_TRIGGER = 0,
    STAGE_BRIDGE_SEAL_SUB_DELAY = 1,
    STAGE_BRIDGE_SEAL_SUB_CHARGE = 2,
    STAGE_BRIDGE_SEAL_SUB_ANIMATE = 3,
    STAGE_BRIDGE_SEAL_SUB_HOLD = 4
} StageBridgeSealSubState;

typedef enum StageSlideDoorState {
    STAGE_SLIDE_DOOR_INIT = 0,
    STAGE_SLIDE_DOOR_WAIT_FLAG = 1,
    STAGE_SLIDE_DOOR_SLIDE = 2,
    STAGE_SLIDE_DOOR_IDLE = 3
} StageSlideDoorState;

typedef enum StageDrawbridgeStep {
    STAGE_DRAWBRIDGE_STEP_INIT = 0,
    STAGE_DRAWBRIDGE_STEP_1 = 1,
    STAGE_DRAWBRIDGE_STEP_2 = 2,
    STAGE_DRAWBRIDGE_STEP_3 = 3,
    STAGE_DRAWBRIDGE_STEP_4 = 4
} StageDrawbridgeStep;

#endif /* STAGES_STAGE_MONSYO_BRIDGE_BETA_H */
