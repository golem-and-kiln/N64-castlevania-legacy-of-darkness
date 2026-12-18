#ifndef STAGES_STAGE_TORCH_GENERATOR_CORE_H
#define STAGES_STAGE_TORCH_GENERATOR_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* State indices for the Stage 37 rail-trolley generator */
typedef enum StageTorchGeneratorState {
    STAGE_TORCH_GEN_STATE_INIT = 0,
    STAGE_TORCH_GEN_STATE_RUN = 1
} StageTorchGeneratorState;

/* Top-level state indices for single-run rail trolleys */
typedef enum StageTorchTrolleyState {
    STAGE_TORCH_TROLLEY_STATE_INIT = 0,
    STAGE_TORCH_TROLLEY_STATE_UPDATE = 1
} StageTorchTrolleyState;

/* Sub-state indices for active rail trolleys */
typedef enum StageTorchTrolleySubState {
    STAGE_TORCH_TROLLEY_SUB_MOVE = 0,
    STAGE_TORCH_TROLLEY_SUB_BURN = 1,
    STAGE_TORCH_TROLLEY_SUB_EXPLODE = 2
} StageTorchTrolleySubState;

/* Top-level state indices for reversible looping rail lifts */
typedef enum StageTorchLiftState {
    STAGE_TORCH_LIFT_STATE_INIT = 0,
    STAGE_TORCH_LIFT_STATE_UPDATE = 1
} StageTorchLiftState;

/* Two-byte nested state slot (tick counter + state index) */
typedef struct StageTorchStateSlot {
    u8 tick;
    u8 state;
} StageTorchStateSlot;

/* Spawn descriptor attached to generator and spawned trolley actors */
typedef struct StageTorchSpawnData {
    u16 header_type;
    u16 flags;
    Vec3f pos;
    u8 pad_10[8];
    u16 variant_id;
    u8 pad_1A[6];
} StageTorchSpawnData;

/* Generator actor that periodically spawns rail-trolley actors */
typedef struct StageTorchGeneratorActor {
    u16 flags;
    u16 kind_flags;
    u32 attributes;
    StageTorchStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy)(void *);
    u8 pad_14[0x20];
    u16 spawn_index;
    u16 spawn_interval;
    u32 spawn_timer;
    u8 pad_3C[0x30];
    void *room_set;
    StageTorchSpawnData *spawn_data;
} StageTorchGeneratorActor;

/* Renderable model / figure node for Stage 37 rail trolleys and lifts */
typedef struct StageTorchModel {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 color_18;
    u8 pad_1C[0x08];
    u32 color_24;
    u8 pad_28[0x14];
    void *dlist;
    s32 asset_id;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *mesh_handle;
} StageTorchModel;

/* Attack/hazard hitbox attached to rail trolleys and lifts */
typedef struct StageTorchHitbox {
    u16 header_00;
    u16 hit_type;
    u16 pad_04;
    s16 damage;
    u16 pad_08;
    u16 flags;
    u8 pad_0C[0x3F];
    u8 hit_triggered;
    u16 pad_4C;
    s16 angle_x;
    s16 angle_y;
    s16 angle_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_width;
    f32 half_length;
} StageTorchHitbox;

/* Work buffer for single-run rail trolley actors */
typedef struct StageTorchTrolleyWork {
    u32 header[2];
    u32 wait_timer;
    f32 move_speed;
    void (*orig_destroy)(void *);
    Vec3f prev_pos;
    StageTorchHitbox *hitbox;
    u8 touch_any;
    u8 prev_touch_any;
    u8 touch_player;
    u8 prev_touch_player;
    u16 prev_player_flags;
    u16 pad_2A;
    s32 sound_handle;
    u32 tail_30;
} StageTorchTrolleyWork;

/* Work buffer for reversible looping rail lift actors */
typedef struct StageTorchLiftWork {
    u32 header[2];
    s16 move_state;
    u8 pad_0A[6];
    f32 velocity;
    void (*orig_destroy)(void *);
    Vec3f prev_pos;
    StageTorchHitbox *hitbox;
    u8 touch_any;
    u8 prev_touch_any;
    u8 touch_player;
    u8 prev_touch_player;
    u16 prev_player_flags;
    u16 pad_2E;
    s32 sound_handle;
    u32 tail_34;
} StageTorchLiftWork;

/* Shared actor layout for rail trolley and rail lift entities */
typedef struct StageTorchTrolleyActor {
    u16 flags;
    u16 kind_flags;
    u32 attributes;
    StageTorchStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy)(void *);
    u8 pad_14[0x10];
    StageTorchModel *model;
    u8 pad_28[0x0C];
    void *work;
    u8 pad_38[0x28];
    s32 (*collide_cb)(void *, void *);
    u32 pad_64;
    void *col_mesh;
    void *room_set;
    StageTorchSpawnData *spawn_data;
} StageTorchTrolleyActor;

/* Player carrier target used when riding a moving trolley or lift */
typedef struct StageTorchPlayerCarrier {
    u8 pad_00[0x2C];
    Vec3f pos;
} StageTorchPlayerCarrier;

#endif /* STAGES_STAGE_TORCH_GENERATOR_CORE_H */
