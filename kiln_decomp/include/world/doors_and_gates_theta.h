#ifndef WORLD_DOORS_AND_GATES_THETA_H
#define WORLD_DOORS_AND_GATES_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WorldDoorStateFn)(void *);

typedef enum WorldDoorInitMode {
    WORLD_DOOR_INIT_CLOSED = 0,
    WORLD_DOOR_INIT_OPEN = 1,
    WORLD_DOOR_INIT_PARTIAL_40 = 2,
    WORLD_DOOR_INIT_PARTIAL_75 = 3
} WorldDoorInitMode;

typedef enum WorldDoorBlockState {
    WORLD_DOOR_BLOCK_NONE = 0,
    WORLD_DOOR_BLOCK_PLAYER = 1,
    WORLD_DOOR_BLOCK_PAUSED = 2
} WorldDoorBlockState;

typedef struct WorldDoorStageTableEntry {
    s16 stage_overlay_index;
    void *config_table;
} WorldDoorStageTableEntry;

typedef struct DoorsAndGatesWorldDoorStateEntryV2 {
    u8 step;
    u8 state_id;
} DoorsAndGatesWorldDoorStateEntryV2;

typedef struct DoorsAndGatesWorldDoorConfigV3 {
    u32 model_asset;
    f32 speed;
    f32 closed_y;
    f32 open_y;
    u32 reserved_10;
    u16 init_flags;
    u16 bounds_id;
    u16 loop_sfx_id;
    u16 stop_sfx_id;
} DoorsAndGatesWorldDoorConfigV3;

typedef struct WorldDoorBounds {
    s16 min_x;
    s16 min_z;
    s16 max_x;
    s16 max_z;
} WorldDoorBounds;

typedef struct DoorsAndGatesWorldDoorFigureV2 {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    u32 env_color_a;
    u8 pad_1C[8];
    u32 env_color_b;
    u8 pad_28[20];
    u32 model_asset;
    s32 segment_base;
    u8 pad_44[12];
    Vec3f pos;
    u8 pad_5C[24];
    void *collision_mesh;
} DoorsAndGatesWorldDoorFigureV2;

typedef struct DoorsAndGatesWorldDoorSpawnInfo {
    u8 pad_00[4];
    Vec3f pos;
    u8 pad_10[8];
    u16 table_index;
} DoorsAndGatesWorldDoorSpawnInfo;

typedef struct DoorsAndGatesWorldDoorWorkV3 {
    void (*saved_callback)(void *);
    const DoorsAndGatesWorldDoorConfigV3 *config;
    s32 sound_handle;
    Vec3f offset;
    s16 timer;
    u16 door_flags;
    f32 progress;
    u16 cooldown;
    u16 pad_22;
} DoorsAndGatesWorldDoorWorkV3;

typedef struct DoorsAndGatesWorldDoorObjectV2 {
    u16 flags;
    u16 type_id;
    u32 attributes;
    DoorsAndGatesWorldDoorStateEntryV2 state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    DoorsAndGatesWorldDoorFigureV2 *figure;
    u8 pad_28[12];
    DoorsAndGatesWorldDoorWorkV3 work;
    u16 sfx_id;
    u16 pad_5A;
    u32 pad_5C;
    s32 (*message_cb)(void *, void *);
    u32 pad_64;
    void *col_handle;
    u32 pad_6C;
    DoorsAndGatesWorldDoorSpawnInfo *spawn_info;
} DoorsAndGatesWorldDoorObjectV2;

typedef struct WorldDoorManager {
    u8 pad_00[0x34];
    DoorsAndGatesWorldDoorObjectV2 *doors[8];
    u16 state;
    u8 pad_56[0x1A];
    void *target;
} WorldDoorManager;

typedef struct WorldFlagRefObject {
    u8 pad_00[0x38];
    u16 *flags_ptr;
} WorldFlagRefObject;

typedef struct WorldDoorSparkData {
    u8 pad_00[8];
    u16 timer;
    u16 angle;
    f32 speed;
    f32 start_y;
} WorldDoorSparkData;

typedef struct WorldCameraShakeState {
    u8 pad_00[0x30];
    f32 target_y;
} WorldCameraShakeState;

#endif /* WORLD_DOORS_AND_GATES_THETA_H */
