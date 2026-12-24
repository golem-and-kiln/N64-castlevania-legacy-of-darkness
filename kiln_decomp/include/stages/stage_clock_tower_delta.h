#ifndef STAGE_CLOCK_TOWER_DELTA_H
#define STAGE_CLOCK_TOWER_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

#define CLOCK_TOWER_RGBA(r, g, b, a) \
    ((s32)((((u32)(r) & 0xFFU) << 24) | (((u32)(g) & 0xFFU) << 16) | (((u32)(b) & 0xFFU) << 8) | ((u32)(a) & 0xFFU)))

typedef void (*ClockTowerActorCallback)(void *);

typedef enum ClockTowerRootState {
    CT_ROOT_STATE_INIT = 0,
    CT_ROOT_STATE_ACTIVE = 1,
    CT_ROOT_STATE_STEP_2 = 2,
    CT_ROOT_STATE_STEP_3 = 3,
    CT_ROOT_STATE_STEP_4 = 4,
    CT_ROOT_STATE_STEP_5 = 5
} ClockTowerRootState;

typedef enum ClockTowerBossState {
    CT_BOSS_STATE_0 = 0,
    CT_BOSS_STATE_1 = 1,
    CT_BOSS_STATE_2 = 2,
    CT_BOSS_STATE_3 = 3,
    CT_BOSS_STATE_4 = 4,
    CT_BOSS_STATE_5 = 5,
    CT_BOSS_STATE_6 = 6,
    CT_BOSS_STATE_7 = 7,
    CT_BOSS_STATE_8 = 8,
    CT_BOSS_STATE_9 = 9,
    CT_BOSS_STATE_10 = 10
} ClockTowerBossState;

typedef enum ClockTowerIdleSubState {
    CT_IDLE_SUB_INIT = 0,
    CT_IDLE_SUB_UPDATE = 1
} ClockTowerIdleSubState;

typedef enum ClockTowerChaseSubState {
    CT_CHASE_SUB_0 = 0,
    CT_CHASE_SUB_1 = 1
} ClockTowerChaseSubState;

typedef enum ClockTowerZoneState {
    CT_ZONE_0 = 0,
    CT_ZONE_1 = 1,
    CT_ZONE_2 = 2,
    CT_ZONE_3 = 3,
    CT_ZONE_4 = 4
} ClockTowerZoneState;

typedef enum ClockTowerActionChoice {
    CT_ACTION_0 = 0,
    CT_ACTION_1 = 1,
    CT_ACTION_2 = 2,
    CT_ACTION_3 = 3,
    CT_ACTION_4 = 4,
    CT_ACTION_5 = 5
} ClockTowerActionChoice;

typedef struct StageClockTowerClockTowerStateSlotV3 {
    u8 step;
    u8 state;
} StageClockTowerClockTowerStateSlotV3;

typedef struct ClockTowerBoundsDesc {
    u32 header[6];
    Vec3s half_extents;
    s16 pad_1E;
    u32 tail;
} ClockTowerBoundsDesc;

typedef struct ClockTowerModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u32 env_color;
    void *matrix_ptr;
    void *draw_list;
    u32 fog_color;
    void *extra_links[5];
    u32 dlist_seg_addr;
    s32 texture_bank;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    s32 pad_64;
    Vec3f scale;
    ClockTowerBoundsDesc *bounds_desc;
} ClockTowerModel;

typedef struct ClockTowerTrapActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV3 state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerModel *model;
    void *links[3];
    u8 trap_data[10];
    s16 burst_count;
    s16 delay_timer;
} ClockTowerTrapActor;

typedef struct StageClockTowerClockTowerSpawnInfoV2 {
    u32 flags;
    Vec3f target_pos;
    u32 reserved[2];
    u16 slot_index;
    u16 pad_1A;
} StageClockTowerClockTowerSpawnInfoV2;

typedef struct ClockTowerBossMotion {
    u32 inner_flags;
    void (*saved_callback)(void *);
    Vec3f cur_offset;
    Vec3f target_offset;
    u8 reserved_20[24];
    s16 spawn_mode;
    s16 vertical_timer;
    s16 move_timer;
    s16 pad_3E;
    s16 zone_state;
    s16 sub_flag;
    f32 vertical_vel;
    s32 extra_48;
    s32 extra_4C;
} ClockTowerBossMotion;

typedef struct ClockTowerBossWork {
    u32 status_flags;
    u32 reserved_04;
    ClockTowerBossMotion motion;
} ClockTowerBossWork;

typedef struct ClockTowerBossActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV3 state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerModel *model;
    void *links[3];
    ClockTowerBossWork *work;
    void *extra_fields[14];
    StageClockTowerClockTowerSpawnInfoV2 *spawn_info;
} ClockTowerBossActor;

typedef struct ClockTowerFlameDesc {
    u16 header_00;
    s16 behavior_id;
    s16 pad_04;
    s16 speed_param;
    u16 pad_08;
    u16 flags;
    u8 body_a[66];
    s16 pitch_angle;
    s16 yaw_angle;
    u8 body_b[10];
    f32 offset_x;
    f32 offset_y;
    f32 max_dist;
    u8 tail[52];
} ClockTowerFlameDesc;

typedef struct ClockTowerProjectileState {
    u32 header[2];
    Vec3f start_pos;
    Vec3f prev_pos;
    Vec3f velocity;
    s16 tick_count;
    s16 ray_phase;
} ClockTowerProjectileState;

typedef struct ClockTowerEffectInfo {
    u8 reserved[75];
    u8 expired_flag;
} ClockTowerEffectInfo;

typedef struct StageClockTowerClockTowerRayHit {
    u32 pad_00;
    u32 hit_flags;
    u8 reserved_08[116];
    Vec3f hit_normal;
    u8 reserved_88[32];
    Vec3f hit_pos;
    u8 tail[420];
} StageClockTowerClockTowerRayHit;

#endif /* STAGE_CLOCK_TOWER_DELTA_H */
