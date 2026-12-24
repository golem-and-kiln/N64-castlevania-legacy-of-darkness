#ifndef STAGE_CLOCK_TOWER_GAMMA_H
#define STAGE_CLOCK_TOWER_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum ClockTowerProjectileState {
    CLOCK_TOWER_PROJ_STATE_GROW = 0,
    CLOCK_TOWER_PROJ_STATE_FLY = 1,
    CLOCK_TOWER_PROJ_STATE_EXPIRE = 2
} ClockTowerProjectileState;

typedef enum ClockTowerPlatformMainState {
    CLOCK_TOWER_PLAT_MAIN_INIT = 0,
    CLOCK_TOWER_PLAT_MAIN_UPDATE = 1,
    CLOCK_TOWER_PLAT_MAIN_STATE_2 = 2
} ClockTowerPlatformMainState;

typedef enum ClockTowerPlatformSubState {
    CLOCK_TOWER_PLAT_SUB_SELECT = 0,
    CLOCK_TOWER_PLAT_SUB_ORBIT = 1,
    CLOCK_TOWER_PLAT_SUB_STATIC = 2,
    CLOCK_TOWER_PLAT_SUB_SLIDE = 3
} ClockTowerPlatformSubState;

typedef enum ClockTowerPlatformOrbitStep {
    CLOCK_TOWER_PLAT_ORBIT_STEP_0 = 0,
    CLOCK_TOWER_PLAT_ORBIT_STEP_1 = 1
} ClockTowerPlatformOrbitStep;

typedef enum ClockTowerPlatformStep {
    CLOCK_TOWER_PLAT_STEP_0 = 0,
    CLOCK_TOWER_PLAT_STEP_1 = 1,
    CLOCK_TOWER_PLAT_STEP_2 = 2,
    CLOCK_TOWER_PLAT_STEP_3 = 3
} ClockTowerPlatformStep;

typedef enum ClockTowerPlatformMotionMode {
    CLOCK_TOWER_PLAT_MODE_STATIC = 0,
    CLOCK_TOWER_PLAT_MODE_SLIDE = 1,
    CLOCK_TOWER_PLAT_MODE_ORBIT = 2
} ClockTowerPlatformMotionMode;

/* Clock Tower spawn descriptor referenced by turret and platform actors */
typedef struct StageClockTowerClockTowerSpawnInfoV3 {
    u8 pad_00[4];
    u32 trigger_info;
    u8 pad_08[16];
    u16 variant;
    u16 pad_1A;
} StageClockTowerClockTowerSpawnInfoV3;

/* Hierarchical state-machine slot (counter + state index) */
typedef struct StageClockTowerClockTowerStateSlotV5 {
    u8 step_count;
    u8 state_id;
} StageClockTowerClockTowerStateSlotV5;

/* Hitbox / hurtbox / beam volume descriptor (0x9C bytes) */
typedef struct ClockTowerHitVolume {
    u16 active_flags;
    u16 type_flags;
    u16 pad_04;
    s16 attack_power;
    s16 health;
    u16 attr_flags;
    u32 pad_0C;
    Vec3f hit_vec;
    u8 pad_1C[0x2E];
    s16 damage_taken;
    s32 hit_state;
    u32 pad_50;
    Vec3f offset;
    f32 radius;
    u8 pad_64[0x38];
} ClockTowerHitVolume;

/* Attached collision primitive on a hurtbox */
typedef struct ClockTowerHitShape {
    u8 pad_00[4];
    s16 shape_kind;
    u8 pad_06[12];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 radius;
    f32 height;
} ClockTowerHitShape;

/* Extended scene figure used by Clock Tower entities */
typedef struct ClockTowerFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 env_color;
    u8 pad_1C[8];
    u32 fog_color;
    u8 pad_28[0x14];
    u32 dlist_addr;
    s32 asset_handle;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    u16 yaw;
    s16 rot_z;
    u8 pad_62[0x0E];
    f32 scale_z;
    void *col_handle;
} ClockTowerFigure;

/* Work block for the Clock Tower beam/projectile turret */
typedef struct ClockTowerTurretWork {
    u32 status_flags;
    ClockTowerHitVolume *hurtbox;
    u32 pad_08;
    ClockTowerHitVolume *beam_box;
    u8 pad_10[6];
    s16 hit_invuln_timer;
    s16 pad_18;
    s16 shot_index;
    u32 pad_1C;
    s16 stagger_flag;
    s16 pad_22;
} ClockTowerTurretWork;

/* Actor instance for the Clock Tower turret */
typedef struct StageClockTowerClockTowerTurretActor {
    u8 pad_00[0x24];
    ClockTowerFigure *body_fig;
    u8 pad_28[4];
    ClockTowerFigure *beam_fig;
    u8 pad_30[4];
    ClockTowerTurretWork *work;
    u8 pad_38[0x38];
    StageClockTowerClockTowerSpawnInfoV3 *spawn_info;
} StageClockTowerClockTowerTurretActor;

/* Raycast result buffer populated by Clock Tower collision query */
typedef struct StageClockTowerClockTowerRayHitV2 {
    u8 pad_00[8];
    f32 hit_dist;
    void *hit_obj;
    Vec3f hit_normal;
    u8 pad_1C[0x20];
    Vec3f hit_pos;
    u8 pad_48[0x18];
} StageClockTowerClockTowerRayHitV2;

/* Sprite object header for turret projectiles */
typedef struct ClockTowerProjectileSprite {
    u8 pad_00[0x74];
    u8 state;
    u8 pad_75[3];
} ClockTowerProjectileSprite;

/* Collision status block attached to a projectile sprite */
typedef struct ClockTowerProjectileHitInfo {
    u8 pad_00[0x4B];
    u8 hit_detected;
} ClockTowerProjectileHitInfo;

/* Per-projectile flight and raycast state */
typedef struct ClockTowerProjectileData {
    u8 pad_00[8];
    Vec3f ray_origin;
    Vec3f hit_pos;
    Vec3f hit_normal;
    Vec3f velocity;
    s16 ray_interval;
    s16 ray_timer;
    s16 has_pending_hit;
    s16 hit_is_arena_obj;
    Vec3f start_pos;
    s16 step_counter;
    s16 variant_kind;
    f32 scale;
} ClockTowerProjectileData;

/* Motion configuration entry for a Clock Tower moving platform */
typedef struct ClockTowerPlatformConfig {
    f32 origin_x;
    f32 origin_y;
    s16 period;
    s16 phase_offset;
    f32 amplitude;
    s16 motion_mode;
    s16 pad_12;
} ClockTowerPlatformConfig;

/* Embedded work state inside a Clock Tower platform actor */
typedef struct ClockTowerPlatformWork {
    u32 pad_00;
    const ClockTowerPlatformConfig *config;
    s16 player_standing;
    s16 crush_timer;
    s16 cooldown_timer;
    s16 pad_0E;
    s32 cycle_frame;
} ClockTowerPlatformWork;

/* Actor instance for Clock Tower moving/crushing platforms */
typedef struct ClockTowerPlatformActor {
    u8 pad_00[8];
    StageClockTowerClockTowerStateSlotV5 state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    u8 pad_14[0x10];
    ClockTowerFigure *fig;
    u8 pad_28[0x0C];
    ClockTowerPlatformWork work;
    u8 pad_48[0x28];
    StageClockTowerClockTowerSpawnInfoV3 *spawn_info;
} ClockTowerPlatformActor;

/* Player motion block referenced through game state */
typedef struct ClockTowerPlayerMotion {
    u8 pad_00[0x1C];
    f32 pos_z;
    u8 pad_20[0x14];
    f32 vel_z;
} ClockTowerPlayerMotion;

#endif /* STAGE_CLOCK_TOWER_GAMMA_H */
