#ifndef STAGE_CRYSTAL_CAVERN_CORE_H
#define STAGE_CRYSTAL_CAVERN_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CavernLifecycleState {
    CAVERN_STATE_INIT = 0,
    CAVERN_STATE_UPDATE = 1
} CavernLifecycleState;

typedef enum CavernCrystalPhase {
    CAVERN_CRYSTAL_IDLE = 0,
    CAVERN_CRYSTAL_ACTIVE = 1
} CavernCrystalPhase;

typedef enum CavernCrestSubState {
    CAVERN_CREST_ACTIVE = 0,
    CAVERN_CREST_FADEOUT = 1
} CavernCrestSubState;

typedef struct CavernStateSlot {
    u8 step;
    u8 state;
} CavernStateSlot;

typedef struct CavernFigure {
    u16 kind_flags;
    u16 draw_flags;
    u32 header_words[5];
    u32 prim_color;
    u32 alt_color;
    u32 extra_color;
    u32 env_color;
    s16 anim_frame;
    s16 render_layer;
    u32 reserved_2c[3];
    void *material_list;
    void *display_list;
    s32 asset_bank;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 reserved_64[4];
    void *collision_mesh;
} CavernFigure;

typedef struct CavernGenericObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
} CavernGenericObj;

typedef struct CavernNoticeObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
    u32 reserved_28[3];
    void *light_effect;
    void (*prev_destroy_fn)(void *);
} CavernNoticeObj;

typedef struct CavernCrystalObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
    u32 reserved_28[3];
    u16 phase;
    u16 spin_speed;
    u16 red_angle;
    u16 green_angle;
    u16 blue_angle;
    u16 pad_3e;
    void (*prev_destroy_fn)(void *);
    u32 reserved_44[9];
    void *collision_data;
} CavernCrystalObj;

typedef struct CavernWallObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
    u32 reserved_28[3];
    u16 is_broken;
    u16 pad_36;
    s32 (*prev_destroy_fn)(void *);
    u32 reserved_3c[11];
    void *collision_data;
} CavernWallObj;

typedef struct CavernCrestObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
    u32 reserved_28[3];
    u32 pulse_phase;
    u16 pulse_active;
    u16 pad_3a;
    u32 reserved_3c[10];
    s32 command;
} CavernCrestObj;

typedef struct CavernCameraWork {
    u32 header_words[6];
    Vec3f eye_pos;
    Vec3f look_pos;
} CavernCameraWork;

typedef struct CavernCameraObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    CavernStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *links[4];
    CavernFigure *figure;
    u32 reserved_28[3];
    CavernCameraWork *cam_work;
} CavernCameraObj;

typedef struct CavernBossCameraA {
    s32 mode;
    s32 timer;
    s32 yaw_initialized;
    s32 cam_pos_initialized;
    s16 reserved_10;
    u16 pitch_angle;
    s16 yaw_offset;
    s16 pad_16;
    f32 dist_divisor;
    f32 orbit_gain;
    f32 prev_dist;
    s16 prev_yaw;
    s16 pad_26;
    Vec3f target_override;
    s32 active_flag;
} CavernBossCameraA;

typedef struct CavernBossCameraB {
    u16 pitch_angle;
    s16 yaw_offset;
    f32 dist_divisor;
    f32 orbit_gain;
    s32 yaw_initialized;
    s16 prev_yaw;
    s16 pad_12;
} CavernBossCameraB;

#endif /* STAGE_CRYSTAL_CAVERN_CORE_H */
