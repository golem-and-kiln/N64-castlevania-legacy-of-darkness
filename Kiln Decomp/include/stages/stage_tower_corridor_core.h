#ifndef STAGE_TOWER_CORRIDOR_CORE_H
#define STAGE_TOWER_CORRIDOR_CORE_H

#include "types/cvl_math.h"

#define TOWER_SEG06_PENDULUM_A 0x06027F88U
#define TOWER_SEG06_PENDULUM_B 0x06028200U

typedef void (*TowerNodeCallback)(void *);
typedef s32 (*TowerStepCallback)(void *);
typedef s32 (*TowerCollisionCallback)(void *, void *);

typedef enum TowerLifecyclePhase {
    TOWER_PHASE_INIT = 0,
    TOWER_PHASE_UPDATE = 1,
    TOWER_PHASE_CLEANUP = 2
} TowerLifecyclePhase;

typedef enum TowerPendulumStateId {
    TOWER_PENDULUM_SWING = 0,
    TOWER_PENDULUM_TIMED_SWING = 1
} TowerPendulumStateId;

typedef enum TowerPendulumCyclePhase {
    TOWER_CYCLE_BACKWARD_A = 0,
    TOWER_CYCLE_FORWARD_A = 1,
    TOWER_CYCLE_FORWARD_B = 2,
    TOWER_CYCLE_FORWARD_C = 3,
    TOWER_CYCLE_BACKWARD_B = 4
} TowerPendulumCyclePhase;

typedef enum TowerTrapStateId {
    TOWER_TRAP_IDLE = 0,
    TOWER_TRAP_ARMING = 1,
    TOWER_TRAP_DROPPING = 2,
    TOWER_TRAP_SETTLED = 3,
    TOWER_TRAP_RISING = 4
} TowerTrapStateId;

typedef enum TowerGateStateId {
    TOWER_GATE_CLOSED = 0,
    TOWER_GATE_OPENING = 1,
    TOWER_GATE_OPEN_WAIT = 2,
    TOWER_GATE_CLOSING = 3
} TowerGateStateId;

typedef struct TowerStateSlot {
    u8 counter;
    u8 mode;
} TowerStateSlot;

typedef struct TowerActorParam {
    u32 flags;
    u8 collision_info[0x14];
    u16 type_index;
} TowerActorParam;

typedef struct TowerCorridorFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 state_2b0c;
    u8 pad_1c[0x08];
    u32 state_007c;
    u8 pad_28[0x14];
    u32 asset_offset;
    s32 state_2b14;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    u8 pad_60[0x14];
    void *extra_handle;
} TowerCorridorFigure;

typedef struct TowerPendulumConfig {
    u32 asset_offset;
    s32 angle_step;
} TowerPendulumConfig;

typedef struct TowerGateBounds {
    Vec3f min;
    Vec3f max;
} TowerGateBounds;

typedef struct TowerPendulumState {
    TowerNodeCallback saved_callback;
    u32 pad_04;
    Vec3f pos;
    u8 pad_14[0x08];
    s32 angle;
    s32 angle_step;
    s16 timer;
    s16 pad_26;
    s32 pad_28;
} TowerPendulumState;

typedef struct TowerTrapState {
    TowerNodeCallback saved_callback;
    Vec3s rot;
    u16 pad_0a;
    u32 pad_0c;
    Vec3f origin;
    f32 velocity;
    f32 offset_y;
    s16 timer;
    s16 delay_limit;
    s32 triggered;
} TowerTrapState;

typedef struct TowerGateState {
    TowerNodeCallback saved_callback;
    s32 base_angle;
    s32 offset;
    s32 vel;
    s32 timer;
    u8 pad_14[0x18];
} TowerGateState;

typedef union TowerCorridorWork {
    TowerNodeCallback saved_callback;
    TowerPendulumState pendulum;
    TowerTrapState trap;
    TowerGateState gate;
} TowerCorridorWork;

typedef struct TowerCorridorNode {
    u16 flags;
    u16 pad_02;
    u32 attributes;
    TowerStateSlot state_stack[3];
    s16 state_depth;
    TowerNodeCallback callback;
    u8 pad_14[0x10];
    TowerCorridorFigure *figure;
    u8 pad_28[0x0C];
    TowerCorridorWork work;
    TowerCollisionCallback collision_cb;
    u32 pad_64;
    void *collision_data;
    u32 pad_6c;
    TowerActorParam *actor_param;
} TowerCorridorNode;

#endif /* STAGE_TOWER_CORRIDOR_CORE_H */
