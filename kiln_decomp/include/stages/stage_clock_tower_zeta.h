#ifndef STAGES_STAGE_CLOCK_TOWER_ZETA_H
#define STAGES_STAGE_CLOCK_TOWER_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*ClockTowerNodeCallback)(void *node);

/* Main state indices in the Clock Tower hazard dispatch table. */
typedef enum ClockTowerMainState {
    CLOCK_TOWER_MAIN_STATE_0 = 0,
    CLOCK_TOWER_MAIN_STATE_1 = 1,
    CLOCK_TOWER_MAIN_STATE_CALLBACK = 2,
    CLOCK_TOWER_MAIN_STATE_DESCEND = 3,
    CLOCK_TOWER_MAIN_STATE_RESPAWN = 4,
    CLOCK_TOWER_MAIN_STATE_LOCKED = 5
} ClockTowerMainState;

/* Substate indices for the timer-wait handler. */
typedef enum ClockTowerWaitSubstate {
    CLOCK_TOWER_WAIT_INIT = 0,
    CLOCK_TOWER_WAIT_TICK = 1
} ClockTowerWaitSubstate;

/* Substate indices for the descend/deactivate sequence. */
typedef enum ClockTowerDescendSubstate {
    CLOCK_TOWER_DESCEND_CLEANUP = 0,
    CLOCK_TOWER_DESCEND_MOVE = 1,
    CLOCK_TOWER_DESCEND_FINISH = 2
} ClockTowerDescendSubstate;

/* Substate indices for the respawn/ascend sequence. */
typedef enum ClockTowerRespawnSubstate {
    CLOCK_TOWER_RESPAWN_SETUP = 0,
    CLOCK_TOWER_RESPAWN_DELAY = 1,
    CLOCK_TOWER_RESPAWN_ASCEND = 2,
    CLOCK_TOWER_RESPAWN_FINISH = 3
} ClockTowerRespawnSubstate;

/* State indices for the Clock Tower projectile callback dispatch table. */
typedef enum ClockTowerProjectileState {
    CLOCK_TOWER_PROJ_STATE_0 = 0,
    CLOCK_TOWER_PROJ_STATE_1 = 1,
    CLOCK_TOWER_PROJ_STATE_2 = 2,
    CLOCK_TOWER_PROJ_STATE_3 = 3
} ClockTowerProjectileState;

/* Player arena region classifications (0: outside, 1-4: interior zones). */
typedef enum ClockTowerArenaZone {
    CLOCK_TOWER_ZONE_0 = 0,
    CLOCK_TOWER_ZONE_1 = 1,
    CLOCK_TOWER_ZONE_2 = 2,
    CLOCK_TOWER_ZONE_3 = 3,
    CLOCK_TOWER_ZONE_4 = 4
} ClockTowerArenaZone;

/* Cycling attack pattern modes (0 -> 1 -> 2 -> 0). */
typedef enum ClockTowerAttackMode {
    CLOCK_TOWER_ATTACK_MODE_0 = 0,
    CLOCK_TOWER_ATTACK_MODE_1 = 1,
    CLOCK_TOWER_ATTACK_MODE_2 = 2
} ClockTowerAttackMode;

/* Two-byte nested state slot (step counter and state index). */
typedef struct StageClockTowerClockTowerStateSlotV8 {
    u8 step_count;
    u8 state_id;
} StageClockTowerClockTowerStateSlotV8;

/* Spawn placement and slot index data attached to a Clock Tower hazard actor. */
typedef struct StageClockTowerClockTowerSpawnInfoV5 {
    u32 header_00;
    Vec3f origin;
    u32 reserved_10[2];
    u16 slot_index;
    u16 pad_1a;
} StageClockTowerClockTowerSpawnInfoV5;

/* Scene figure instance holding visibility flags, lighting colors, and transform. */
typedef struct StageClockTowerClockTowerFigure {
    u16 flags;
    u16 pad_02;
    u8 reserved_04[0x14];
    u32 color_18;
    u8 reserved_1c[0x08];
    u32 color_24;
    u8 reserved_28[0x28];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
} StageClockTowerClockTowerFigure;

/* Combat hitbox descriptor linked from the actor work block. */
typedef struct ClockTowerHitbox {
    u16 flags;
    u16 pad_02;
    s16 active_flag;
    s16 pad_06;
    s16 hp;
    u16 attr_flags;
    u8 reserved_0c[0x3A];
    s16 damage;
    u8 reserved_48[2];
    u8 hit_flag;
    u8 pad_4b[3];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 radius;
    f32 height;
} ClockTowerHitbox;

/* Inner state block inside the Clock Tower actor work structure. */
typedef struct ClockTowerWorkBody {
    u32 reserved_00;
    ClockTowerNodeCallback cleanup_fn;
    Vec3f aim_dir;
    Vec3f target_dir;
    u8 reserved_20[0x18];
    s16 attack_mode;
    s16 timer;
    u8 reserved_3c[4];
    s16 zone_id;
    s16 effect_flag;
    f32 y_step;
    void *beam_sprite;
    s32 sfx_handle;
} ClockTowerWorkBody;

/* Per-actor work structure for Clock Tower turret/hazard controllers. */
typedef struct ClockTowerWork {
    u32 status_flags;
    ClockTowerHitbox *hitbox;
    ClockTowerWorkBody body;
} ClockTowerWork;

/* Clock Tower hazard actor node. */
typedef struct StageClockTowerClockTowerActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV8 states[3];
    s16 state_depth;
    ClockTowerNodeCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockTowerClockTowerFigure *figure;
    u8 reserved_28[0x0C];
    ClockTowerWork *work;
    u8 reserved_38[0x38];
    StageClockTowerClockTowerSpawnInfoV5 *spawn_info;
} StageClockTowerClockTowerActor;

/* Stack-allocated projectile hitbox configuration (0x9C bytes). */
typedef struct ClockTowerAttackConfig {
    u16 flags;
    s16 active_flag;
    u16 reserved_04;
    s16 power;
    u16 reserved_08;
    u16 attr_flags;
    u8 reserved_0c[0x54];
    f32 radius;
    u8 reserved_64[0x38];
} ClockTowerAttackConfig;

/* Sprite auxiliary data block for Clock Tower beams and projectiles. */
typedef struct ClockTowerSpriteData {
    u8 reserved_00[0x2C];
    Vec3f velocity;
    s16 stop_flag;
    s16 timer_a;
    s16 timer_b;
    s16 pad_3e;
    Vec3f spawn_pos;
    s16 state_flag;
    s16 pad_4e;
} ClockTowerSpriteData;

/* Clock Tower projectile sprite node with byte state index at offset 0x74. */
typedef struct StageClockTowerClockTowerProjectile {
    u8 reserved_00[0x74];
    u8 state;
    u8 pad_75[3];
} StageClockTowerClockTowerProjectile;

#endif /* STAGES_STAGE_CLOCK_TOWER_ZETA_H */
