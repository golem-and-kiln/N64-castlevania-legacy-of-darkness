#ifndef WORLD_DOORS_AND_GATES_EPSILON_H
#define WORLD_DOORS_AND_GATES_EPSILON_H

#include "common.h"

/* Door / gate state-machine slot pair */
typedef struct WorldDoorStateSlot {
    u8 counter;
    u8 fn_index;
} WorldDoorStateSlot;

/* Door / gate motion parameters */
typedef struct WorldDoorConfig {
    u32 pad_00;
    u8 mode;
    u8 pad_05[7];
    f32 target_offset;
    f32 max_speed;
    f32 accel;
} WorldDoorConfig;

/* Door / gate anchor base position */
typedef struct WorldDoorAnchor {
    u8 pad_00[8];
    f32 base_x;
    f32 base_y;
} WorldDoorAnchor;

/* Door / gate scene transform and collision target */
typedef struct WorldDoorTransform {
    u16 flags;
    u8 pad_02[0x3A];
    void *scene_ctx;
    s32 entry_id;
    u8 pad_44[0x10];
    f32 pos_x;
    f32 pos_y;
    u8 pad_5C[0x18];
    void *gate_handle;
} WorldDoorTransform;

/* Embedded door / gate motion state */
typedef struct WorldDoorMotion {
    WorldDoorConfig *config;
    u8 pad_04;
    u8 door_state;
    u8 phase;
    u8 prev_phase;
    f32 speed;
    u32 pad_0C;
    s8 direction;
    u8 pad_11[3];
    f32 offset;
} WorldDoorMotion;

/* Door / gate controller object */
typedef struct WorldDoorObject {
    u16 flags;
    u8 pad_02[6];
    WorldDoorStateSlot state_slots[3];
    s16 state_depth;
    u8 pad_10[0x14];
    WorldDoorTransform *transform;
    u8 pad_28[0x0C];
    WorldDoorMotion motion;
    u8 pad_4C[0x1C];
    void *world_handle;
    u32 pad_6C;
    WorldDoorAnchor *anchor;
} WorldDoorObject;

#endif /* WORLD_DOORS_AND_GATES_EPSILON_H */
