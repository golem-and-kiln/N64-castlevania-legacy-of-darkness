#ifndef STAGE_CLOCK_TOWER_EPSILON_H
#define STAGE_CLOCK_TOWER_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct ClockTowerBossStateSlot {
    u8 tick_count;
    u8 step_index;
} ClockTowerBossStateSlot;

typedef struct ClockTowerBossTransform {
    u8 header_pad[0x50];
    Vec3f pos;
} ClockTowerBossTransform;

typedef struct ClockTowerBossAnchor {
    u32 flags;
    Vec3f pos;
} ClockTowerBossAnchor;

typedef struct StageClockTowerClockTowerBossMotion {
    u8 header_pad[0x08];
    Vec3f current_dir;
    Vec3f target_dir;
    u8 body_pad[0x1A];
    s16 cooldown_timer;
    s16 reserved_3c;
    s16 action_timer;
    s16 attack_mode;
    s16 reserved_42;
    f32 vertical_step;
    void *beam_obj;
    s32 sound_handle;
} StageClockTowerClockTowerBossMotion;

typedef struct StageClockTowerClockTowerBossWork {
    u8 header_pad[0x08];
    StageClockTowerClockTowerBossMotion motion;
} StageClockTowerClockTowerBossWork;

typedef struct StageClockTowerClockTowerBossActor {
    u8 header_pad[0x08];
    ClockTowerBossStateSlot state_slots[3];
    s16 state_depth;
    u8 link_pad[0x14];
    ClockTowerBossTransform *transform;
    u8 mid_pad[0x0C];
    StageClockTowerClockTowerBossWork *work;
    u8 tail_pad[0x38];
    ClockTowerBossAnchor *anchor;
} StageClockTowerClockTowerBossActor;

typedef struct ClockTowerBeamState {
    u8 header_pad[0x08];
    Vec3f origin;
    u8 mid_pad[0x0C];
    Vec3f direction;
    Vec3f hit_pos;
    s16 terminate_flag;
    s16 reserved_3a;
} ClockTowerBeamState;

typedef struct ClockTowerPlayerJoint {
    u8 header_pad[0x14];
    struct ClockTowerPlayerJoint *next_joint;
    u8 body_pad[0x90];
    Vec3f world_pos;
} ClockTowerPlayerJoint;

typedef struct ClockTowerPlayerNode {
    u8 header_pad[0x14];
    ClockTowerPlayerJoint *root_joint;
    u8 body_pad[0x38];
    Vec3f pos;
} ClockTowerPlayerNode;

typedef enum ClockTowerBossSubStep {
    CLOCK_TOWER_SUBSTEP_INIT = 0,
    CLOCK_TOWER_SUBSTEP_AIM = 1,
    CLOCK_TOWER_SUBSTEP_ACTIVE = 2
} ClockTowerBossSubStep;

typedef enum ClockTowerBossMode {
    CLOCK_TOWER_MODE_0 = 0,
    CLOCK_TOWER_MODE_1 = 1,
    CLOCK_TOWER_MODE_2 = 2,
    CLOCK_TOWER_MODE_3 = 3,
    CLOCK_TOWER_MODE_4 = 4
} ClockTowerBossMode;

typedef enum ClockTowerAttackChoice {
    CLOCK_TOWER_CHOICE_0 = 0,
    CLOCK_TOWER_CHOICE_1 = 1,
    CLOCK_TOWER_CHOICE_2 = 2,
    CLOCK_TOWER_CHOICE_3 = 3,
    CLOCK_TOWER_CHOICE_4 = 4,
    CLOCK_TOWER_CHOICE_5 = 5
} ClockTowerAttackChoice;

#endif /* STAGE_CLOCK_TOWER_EPSILON_H */
