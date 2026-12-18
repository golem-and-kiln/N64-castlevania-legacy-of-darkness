#ifndef STAGE_TOWER_CORRIDOR_ALPHA_H
#define STAGE_TOWER_CORRIDOR_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Primary state machine indices for the corridor spawner */
typedef enum TowerCorridorStateId {
    TOWER_CORRIDOR_STATE_INIT = 0,
    TOWER_CORRIDOR_STATE_WAIT_PROXIMITY = 1,
    TOWER_CORRIDOR_STATE_UPDATE_WAVE = 2,
    TOWER_CORRIDOR_STATE_CALLBACK = 3,
    TOWER_CORRIDOR_STATE_SUB_POLL = 4,
    TOWER_CORRIDOR_STATE_SUB_SPAWN = 5,
    TOWER_CORRIDOR_STATE_SUB_IDLE = 6
} TowerCorridorStateId;

/* Sub-state indices dispatched during active wave updates */
typedef enum TowerCorridorSubStateId {
    TOWER_CORRIDOR_SUBSTATE_POLL = 0,
    TOWER_CORRIDOR_SUBSTATE_SPAWN = 1,
    TOWER_CORRIDOR_SUBSTATE_IDLE = 2
} TowerCorridorSubStateId;

/* Axis-aligned 3D bounding box for position containment checks */
typedef struct TowerCorridorBounds {
    Vec3f min;
    Vec3f max;
} TowerCorridorBounds;

/* Actor node layout with world position at offset 0x50 */
typedef struct TowerCorridorActor {
    u8 header_data[0x50];
    Vec3f pos;
} TowerCorridorActor;

/* Object node layout for dispatch handler at offset 0x34 */
typedef struct TowerCorridorDispatchNode {
    u8 header_data[0x34];
    s32 (*handler)(void *);
} TowerCorridorDispatchNode;

/* Per-slot enemy spawn descriptor (0x20 bytes) */
typedef struct TowerCorridorSpawnSlot {
    u16 slot_id;
    u16 flags;
    Vec3f pos;
    u16 kind_id;
    u16 reserved_12;
    u16 rot_x;
    u16 rot_y;
    u16 spawn_param;
    u8 tail_pad[6];
} TowerCorridorSpawnSlot;

/* Static spawn table entry (0x14 bytes) */
typedef struct TowerCorridorSpawnEntry {
    Vec3f pos;
    u16 kind_id;
    u16 spawn_param;
    u16 rot_x;
    u16 rot_y;
} TowerCorridorSpawnEntry;

/* Tower corridor wave spawner object (0x00..0x74) */
typedef struct TowerCorridorSpawnerObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    s32 reserved_30;
    TowerCorridorSpawnSlot *slots;
    s32 reserved_38;
    s32 owner_param;
    void *active_actors[2];
    s32 spawn_timer;
    u8 middle_pad[0x20];
    s32 init_param;
    TowerCorridorSpawnSlot *slot_ref;
} TowerCorridorSpawnerObj;

#endif /* STAGE_TOWER_CORRIDOR_ALPHA_H */
