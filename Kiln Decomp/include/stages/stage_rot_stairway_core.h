#ifndef STAGE_ROT_STAIRWAY_CORE_H
#define STAGE_ROT_STAIRWAY_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct RotStairwayStateSlot {
    u8 sub_step;
    u8 state;
} RotStairwayStateSlot;

typedef struct RotStairwaySpawnInfo {
    u32 header_00;
    Vec3f pos;
    u32 extra_10;
    u16 pad_14;
    s16 yaw;
    u16 variant;
    u16 pad_1A;
} RotStairwaySpawnInfo;

typedef struct RotStairwayCollider {
    u16 active_flags;
    u16 active_type;
    u16 pad_04;
    u16 kind_code;
    u16 pad_08;
    u16 col_flags;
    u8 pad_0C[0x42];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 size_x;
    f32 size_y;
} RotStairwayCollider;

typedef struct RotStairwayFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 pad_08[0x10];
    u8 color_2B0C[4];
    u8 pad_1C[0x08];
    u8 param_007C[4];
    u8 pad_28[0x14];
    void *seg_offset;
    s32 bank_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *anim_handle;
} RotStairwayFigure;

typedef struct RotStairwayObj {
    u16 obj_flags;
    u16 flags;
    u32 attributes;
    RotStairwayStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    RotStairwayFigure *figure;
    u8 pad_28[0x0C];
    s32 (*saved_callback)(void *);
    RotStairwayCollider *collider;
    u8 hit_work[12];
    u16 timer;
    u16 step_index;
    u16 work_flags;
    u16 pad_4E;
    u8 pad_50[0x10];
    s32 (*event_cb)(void *, void *);
    u8 pad_64[0x04];
    void *world_handle;
    u8 pad_6C[0x04];
    RotStairwaySpawnInfo *spawn_info;
} RotStairwayObj;

typedef struct GuillotineObj {
    u16 obj_flags;
    u16 flags;
    u32 attributes;
    RotStairwayStateSlot state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    RotStairwayFigure *figure;
    u8 pad_28[0x0C];
    s32 (*saved_callback)(void *);
    RotStairwayCollider *collider;
    u16 mode_flags;
    u16 wait_timer;
    f32 player_dist;
    u8 pad_44[0x24];
    void *world_handle;
    u8 pad_6C[0x04];
    RotStairwaySpawnInfo *spawn_info;
} GuillotineObj;

typedef struct GuillotineVariantConfig {
    u32 seg_offset;
    u16 mode_flags;
    u16 pad_06;
} GuillotineVariantConfig;

typedef enum RotStairwayDispatchSlot {
    ROT_STAIRWAY_SLOT_INIT = 0,
    ROT_STAIRWAY_SLOT_MAIN = 1,
    ROT_STAIRWAY_SLOT_WAIT_TRIGGER = 2,
    ROT_STAIRWAY_SLOT_PRE_DELAY_A = 3,
    ROT_STAIRWAY_SLOT_ROTATE_HALF_A = 4,
    ROT_STAIRWAY_SLOT_MID_DELAY_A = 5,
    ROT_STAIRWAY_SLOT_ROTATE_END_A = 6,
    ROT_STAIRWAY_SLOT_PRE_DELAY_B = 7,
    ROT_STAIRWAY_SLOT_ROTATE_HALF_B = 8,
    ROT_STAIRWAY_SLOT_MID_DELAY_B = 9,
    ROT_STAIRWAY_SLOT_ROTATE_END_B = 10,
    ROT_STAIRWAY_SLOT_STATIC_IDLE = 11
} RotStairwayDispatchSlot;

typedef enum GuillotineDispatchSlot {
    GUILLOTINE_SLOT_INIT = 0,
    GUILLOTINE_SLOT_MAIN = 1,
    GUILLOTINE_SLOT_TIMED_WAIT_A = 2,
    GUILLOTINE_SLOT_DROP_A = 3,
    GUILLOTINE_SLOT_HOLD_A = 4,
    GUILLOTINE_SLOT_RAISE_A = 5,
    GUILLOTINE_SLOT_PROX_WAIT_B = 6,
    GUILLOTINE_SLOT_DROP_B = 7,
    GUILLOTINE_SLOT_HOLD_B = 8,
    GUILLOTINE_SLOT_RAISE_B = 9,
    GUILLOTINE_SLOT_PROX_WAIT_C = 10,
    GUILLOTINE_SLOT_TIMED_WAIT_C = 11,
    GUILLOTINE_SLOT_DROP_C = 12,
    GUILLOTINE_SLOT_HOLD_C = 13,
    GUILLOTINE_SLOT_RAISE_C = 14
} GuillotineDispatchSlot;

typedef enum GuillotineMode {
    GUILLOTINE_MODE_TIMED = 0,
    GUILLOTINE_MODE_PROXIMITY = 1,
    GUILLOTINE_MODE_DUAL = 2
} GuillotineMode;

typedef enum StairwayFlagCase {
    STAIRWAY_FLAG_CASE_ZERO = 0,
    STAIRWAY_FLAG_CASE_ONE = 1,
    STAIRWAY_FLAG_CASE_TWO = 2,
    STAIRWAY_FLAG_CASE_THREE = 3,
    STAIRWAY_FLAG_CASE_FOUR = 4
} StairwayFlagCase;

#endif /* STAGE_ROT_STAIRWAY_CORE_H */
