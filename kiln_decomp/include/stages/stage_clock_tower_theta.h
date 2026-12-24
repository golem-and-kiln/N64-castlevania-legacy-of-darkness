#ifndef STAGES_STAGE_CLOCK_TOWER_THETA_H
#define STAGES_STAGE_CLOCK_TOWER_THETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Main state indices for the electric barrier actor */
typedef enum ClockTowerBarrierMainState {
    CLOCK_TOWER_BARRIER_MAIN_INIT = 0,
    CLOCK_TOWER_BARRIER_MAIN_ACTIVE = 1,
    CLOCK_TOWER_BARRIER_MAIN_DESTROY = 2,
    CLOCK_TOWER_BARRIER_MAIN_FADEOUT = 3
} ClockTowerBarrierMainState;

/* Sub-state indices for the electric barrier cycle */
typedef enum ClockTowerBarrierSubState {
    CLOCK_TOWER_BARRIER_SUB_IDLE = 0,
    CLOCK_TOWER_BARRIER_SUB_FADE_DOWN = 1,
    CLOCK_TOWER_BARRIER_SUB_OFF = 2,
    CLOCK_TOWER_BARRIER_SUB_RECHARGE = 3
} ClockTowerBarrierSubState;

/* Screen flash phases driven by the electric barrier */
typedef enum ClockTowerFlashState {
    CLOCK_TOWER_FLASH_IDLE = 0,
    CLOCK_TOWER_FLASH_TRIGGER = 1,
    CLOCK_TOWER_FLASH_HOLD = 2,
    CLOCK_TOWER_FLASH_WAIT_END = 3
} ClockTowerFlashState;

/* Main state indices for the falling crusher actor */
typedef enum ClockTowerCrusherMainState {
    CLOCK_TOWER_CRUSHER_MAIN_INIT = 0,
    CLOCK_TOWER_CRUSHER_MAIN_ACTIVE = 1,
    CLOCK_TOWER_CRUSHER_MAIN_EXIT = 2
} ClockTowerCrusherMainState;

/* Sub-state indices for the falling crusher cycle */
typedef enum ClockTowerCrusherSubState {
    CLOCK_TOWER_CRUSHER_SUB_WAIT_TRIGGER = 0,
    CLOCK_TOWER_CRUSHER_SUB_FALL = 1,
    CLOCK_TOWER_CRUSHER_SUB_REST = 2,
    CLOCK_TOWER_CRUSHER_SUB_RISE = 3
} ClockTowerCrusherSubState;

/* Two-byte state stack entry used by Clock Tower stage actors */
typedef struct StageClockTowerClockTowerStateSlotV7 {
    u8 step_count;
    u8 state_id;
} StageClockTowerClockTowerStateSlotV7;

/* Stage spawn descriptor header and world position */
typedef struct StageClockTowerClockTowerSpawnInfoV4 {
    u32 header;
    Vec3f pos;
    u8 reserved_10[8];
    u16 variant;
} StageClockTowerClockTowerSpawnInfoV4;

/* Scene model node referenced by Clock Tower hazards */
typedef struct StageClockTowerClockTowerModelNodeV4 {
    u16 flags;
    u16 render_flags;
    u8 reserved_04[20];
    u32 light_color;
    u8 reserved_1c[8];
    u32 fog_color;
    u8 reserved_28[16];
    s32 dlist_param;
    void *asset_addr;
    s32 segment_base;
    u8 reserved_44[12];
    Vec3f pos;
    Vec3s rot;
    u8 reserved_62[18];
    void *col_handle;
} StageClockTowerClockTowerModelNodeV4;

/* Projectile parameter block initialized by Clock Tower turrets */
typedef struct ClockTowerProjectileParams {
    u8 reserved_00[64];
    f32 speed;
    f32 radius;
    s32 life;
    u32 color;
} ClockTowerProjectileParams;

/* Spawned projectile instance */
typedef struct ClockTowerProjectile {
    u8 reserved_00[52];
    ClockTowerProjectileParams *params;
    u32 flags;
} ClockTowerProjectile;

/* Texture scroll and alpha descriptor for the electric barrier */
typedef struct ClockTowerScrollDesc {
    u8 reserved_00[19];
    u8 tex_shift;
    u8 reserved_14[12];
    f32 uv_offset[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 blend_mode;
    s16 env_scale;
    s16 alpha;
} ClockTowerScrollDesc;

/* Cylindrical hazard hitbox attached to the electric barrier */
typedef struct ClockTowerHitboxNode {
    u16 flags;
    u16 active_flags;
    u16 reserved_04;
    s16 damage;
    u16 reserved_08;
    u16 shape_flags;
    u8 reserved_0c[72];
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 radius;
    f32 height;
} ClockTowerHitboxNode;

/* Particle / visual effect sprite node */
typedef struct ClockTowerVfxNode {
    u8 reserved_00[92];
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} ClockTowerVfxNode;

/* Player velocity workspace block */
typedef struct ClockTowerPlayerPhysics {
    u8 reserved_00[44];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
} ClockTowerPlayerPhysics;

/* Tracking turret hazard actor */
typedef struct ClockTowerTurretObj {
    u16 flags;
    u8 reserved_02[6];
    StageClockTowerClockTowerStateSlotV7 state_slots[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    u8 reserved_14[16];
    StageClockTowerClockTowerModelNodeV4 *primary_model;
    StageClockTowerClockTowerModelNodeV4 *secondary_model;
    u8 reserved_2c[8];
    s16 cooldown_timer;
    s16 turn_timer;
    s16 yaw_step;
} ClockTowerTurretObj;

/* Electric barrier hazard actor */
typedef struct ClockTowerBarrierObj {
    u16 flags;
    u8 reserved_02[6];
    StageClockTowerClockTowerStateSlotV7 state_slots[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 reserved_14[16];
    StageClockTowerClockTowerModelNodeV4 *model;
    u8 reserved_28[12];
    ClockTowerScrollDesc *scroll_desc;
    u32 reserved_38;
    ClockTowerHitboxNode *hitbox;
    s32 (*saved_destroy_cb)(void *);
    s16 phase_timer;
    s16 active_timer;
    s16 shock_flag;
    s16 warn_flag;
    s16 push_state;
    s16 flash_state;
    s16 flash_timer;
    s16 reserved_52;
    s32 sound_handle;
    u8 reserved_58[16];
    void *geom_data;
    u32 reserved_6c;
    StageClockTowerClockTowerSpawnInfoV4 *spawn_info;
} ClockTowerBarrierObj;

/* Falling crusher block hazard actor */
typedef struct ClockTowerCrusherObj {
    u16 flags;
    u8 reserved_02[6];
    StageClockTowerClockTowerStateSlotV7 state_slots[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    u8 reserved_14[16];
    StageClockTowerClockTowerModelNodeV4 *model;
    u8 reserved_28[12];
    s32 (*saved_destroy_cb)(void *);
    f32 vel_y;
    s16 wait_timer;
    s16 reserved_3e;
    s32 sound_handle;
    u8 reserved_44[36];
    void *geom_data;
    u32 reserved_6c;
    StageClockTowerClockTowerSpawnInfoV4 *spawn_info;
} ClockTowerCrusherObj;

#endif /* STAGES_STAGE_CLOCK_TOWER_THETA_H */
