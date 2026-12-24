#ifndef STAGES_STAGE_CLOCK_TOWER_BETA_H
#define STAGES_STAGE_CLOCK_TOWER_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte nested state slot stored in the actor state stack */
typedef struct StageClockTowerClockTowerStateSlot {
    u8 sub_tick;
    u8 state_id;
} StageClockTowerClockTowerStateSlot;

/* Scene model part node used by Clock Tower turret/guardian actors */
typedef struct StageClockTowerClockTowerModelNode {
    u8 header_00[0x14];
    struct StageClockTowerClockTowerModelNode *child;
    u32 prim_color;
    u32 reserved_1C;
    u32 reserved_20;
    u32 env_color;
    u8 reserved_28[0x28];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
} StageClockTowerClockTowerModelNode;

/* Embedded AI control block inside the Clock Tower enemy work record */
typedef struct ClockTowerEnemyAi {
    u32 reserved_00;
    u16 *secondary_hitbox;
    void (*destroy_callback)(void *);
    s16 state_timer;
    s16 reserved_0E;
    s16 turn_timer;
    s16 burst_count;
    s16 turn_speed;
    s16 target_yaw;
    s16 alert_flag;
} ClockTowerEnemyAi;

/* Per-actor work structure for Clock Tower turret/guardian entities */
typedef struct StageClockTowerClockTowerEnemyWork {
    u32 status_flags;
    void *primary_hitbox;
    ClockTowerEnemyAi ai;
} StageClockTowerClockTowerEnemyWork;

/* Spawn/placement parameters attached to Clock Tower actors */
typedef struct ClockTowerSpawnParams {
    u32 header;
    Vec3f home_pos;
    u8 reserved_10[8];
    u16 variant_id;
    u16 reserved_1A;
} ClockTowerSpawnParams;

/* Clock Tower hierarchical actor node */
typedef struct ClockTowerActorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockTowerClockTowerModelNode *model;
    u32 reserved_28[3];
    StageClockTowerClockTowerEnemyWork *work;
    u32 reserved_38[14];
    ClockTowerSpawnParams *spawn_params;
} ClockTowerActorNode;

/* Line-of-sight collision probe result */
typedef struct ClockTowerRayHit {
    u32 words_00[3];
    void *hit_entity;
    u32 words_10[20];
} ClockTowerRayHit;

/* Burst-fire sub-states dispatched from StageClockTower_Math_0053 */
typedef enum ClockTowerBurstSubState {
    CLOCK_TOWER_BURST_INIT = 0,
    CLOCK_TOWER_BURST_FIRE = 1,
    CLOCK_TOWER_BURST_RECOIL = 2
} ClockTowerBurstSubState;

/* Top-level actor states dispatched from StageClockTower_Step_0060 */
typedef enum ClockTowerTopState {
    CLOCK_TOWER_TOP_STATE_0 = 0,
    CLOCK_TOWER_TOP_STATE_1 = 1,
    CLOCK_TOWER_TOP_STATE_2 = 2,
    CLOCK_TOWER_TOP_STATE_CALLBACK = 3,
    CLOCK_TOWER_TOP_STATE_EXPLODE = 4,
    CLOCK_TOWER_TOP_STATE_ACTIVE = 5
} ClockTowerTopState;

/* Turret sub-states dispatched from StageClockTower_Step_0060 */
typedef enum ClockTowerTurretSubState {
    CLOCK_TOWER_TURRET_IDLE = 0,
    CLOCK_TOWER_TURRET_TRACK = 1,
    CLOCK_TOWER_TURRET_RETURN = 2,
    CLOCK_TOWER_TURRET_FIRE = 3,
    CLOCK_TOWER_TURRET_COOLDOWN = 4
} ClockTowerTurretSubState;

#endif /* STAGES_STAGE_CLOCK_TOWER_BETA_H */
