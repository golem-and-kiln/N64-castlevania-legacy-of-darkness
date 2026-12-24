#ifndef WORLD_DOORS_AND_GATES_LAMBDA_H
#define WORLD_DOORS_AND_GATES_LAMBDA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WorldDoorStateFn)(void *);

enum WorldDoorStageId {
    WORLD_DOOR_STAGE_39 = 39,
    WORLD_DOOR_STAGE_41 = 41
};

enum WorldGateKind {
    WORLD_GATE_KIND_0 = 0,
    WORLD_GATE_KIND_1 = 1,
    WORLD_GATE_KIND_2 = 2
};

typedef struct DoorsAndGatesWorldDoorStateSlot {
    u8 counter;
    u8 state_id;
} DoorsAndGatesWorldDoorStateSlot;

typedef struct WorldDoorSpawnData {
    u32 header_id;
    Vec3f pos;
    u8 reserved_10[8];
    u16 kind;
    u16 reserved_1A;
} WorldDoorSpawnData;

typedef struct DoorsAndGatesWorldDoorConfigV2 {
    void *primary_model;
    void *secondary_model;
    f32 vfx_param;
    f32 secondary_y_offset;
    s16 step_value;
    u16 flags;
} DoorsAndGatesWorldDoorConfigV2;

typedef struct WorldGateConfig {
    void *model_id;
    f32 y_offset;
    f32 range;
    u8 kind;
    u8 reserved_0D[3];
} WorldGateConfig;

typedef struct DoorsAndGatesWorldDoorVfx {
    s16 flags;
    s16 kind_flags;
    u16 reserved_04;
    s16 size_param;
    u16 reserved_08;
    u16 render_flags;
    u8 reserved_0C[0x42];
    s16 param_4E;
    s16 param_50;
    s16 param_52;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 scale;
    f32 radius;
} DoorsAndGatesWorldDoorVfx;

typedef struct WorldDoorDrawData {
    u8 reserved_00[0x18];
    u32 color_18;
    u8 reserved_1C[8];
    u32 color_24;
    u8 reserved_28[0x36];
    s16 angle_y;
} WorldDoorDrawData;

typedef struct DoorsAndGatesWorldDoorFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 reserved_08[0x0C];
    WorldDoorDrawData *draw_data;
    u32 color_18;
    u8 reserved_1C[8];
    u32 color_24;
    u8 reserved_28[0x14];
    void *model_id;
    s32 frame_id;
    u8 reserved_44[0x0C];
    Vec3f pos;
    u8 reserved_5C[0x18];
    void *asset_handle;
} DoorsAndGatesWorldDoorFigure;

typedef struct DoorsAndGatesWorldDoorWorkV2 {
    void *config;
    DoorsAndGatesWorldDoorVfx *vfx;
    s32 (*saved_callback)(void *);
    s16 angle_step;
    s16 reserved_0E;
    s32 frame_counter;
    s32 archive_handle;
    f32 speed_y;
    s16 wait_timer;
    u16 reserved_1E;
} DoorsAndGatesWorldDoorWorkV2;

typedef struct DoorsAndGatesWorldDoorObject {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    DoorsAndGatesWorldDoorStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    DoorsAndGatesWorldDoorFigure *figure;
    u8 reserved_28[0x0C];
    DoorsAndGatesWorldDoorWorkV2 work;
    u8 reserved_54[0x0C];
    s32 (*collision_callback)(void *, void *);
    u8 reserved_64[4];
    void *collision_handle;
    u8 reserved_6C[4];
    WorldDoorSpawnData *spawn_data;
} DoorsAndGatesWorldDoorObject;

#endif /* WORLD_DOORS_AND_GATES_LAMBDA_H */
