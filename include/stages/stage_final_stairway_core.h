#ifndef STAGE_FINAL_STAIRWAY_CORE_H
#define STAGE_FINAL_STAIRWAY_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum StairwayClockPieceStep {
    STAIRWAY_CLOCK_STEP_INIT_CLOCK = 0,
    STAIRWAY_CLOCK_STEP_UPDATE_CLOCK = 1,
    STAIRWAY_CLOCK_STEP_INIT_PIECE = 2,
    STAIRWAY_CLOCK_STEP_UPDATE_PIECE = 3,
    STAIRWAY_CLOCK_STEP_CHECK_TRIGGER = 4,
    STAIRWAY_CLOCK_STEP_SHAKE = 5,
    STAIRWAY_CLOCK_STEP_FALL = 6,
    STAIRWAY_CLOCK_STEP_FADE_OUT = 7,
    STAIRWAY_CLOCK_STEP_DESTROY = 8
} StairwayClockPieceStep;

typedef enum StairwayBgmStep {
    STAIRWAY_BGM_STEP_INIT = 0,
    STAIRWAY_BGM_STEP_DISPATCH = 1,
    STAIRWAY_BGM_STEP_WAIT_ENTER = 2,
    STAIRWAY_BGM_STEP_WAIT_EXIT = 3,
    STAIRWAY_BGM_STEP_CHECK_TOP = 4,
    STAIRWAY_BGM_STEP_NOOP_A = 5,
    STAIRWAY_BGM_STEP_CHECK_FLAG = 6,
    STAIRWAY_BGM_STEP_TRIGGER_ALT = 7,
    STAIRWAY_BGM_STEP_NOOP_B = 8
} StairwayBgmStep;

typedef enum StairwayDoorStep {
    STAIRWAY_DOOR_STEP_0 = 0,
    STAIRWAY_DOOR_STEP_1 = 1,
    STAIRWAY_DOOR_STEP_2 = 2,
    STAIRWAY_DOOR_STEP_3 = 3,
    STAIRWAY_DOOR_STEP_4 = 4,
    STAIRWAY_DOOR_STEP_5 = 5,
    STAIRWAY_DOOR_STEP_6 = 6,
    STAIRWAY_DOOR_STEP_7 = 7,
    STAIRWAY_DOOR_STEP_8 = 8,
    STAIRWAY_DOOR_STEP_9 = 9,
    STAIRWAY_DOOR_STEP_10 = 10,
    STAIRWAY_DOOR_STEP_11 = 11,
    STAIRWAY_DOOR_STEP_12 = 12,
    STAIRWAY_DOOR_STEP_13 = 13,
    STAIRWAY_DOOR_STEP_14 = 14,
    STAIRWAY_DOOR_STEP_15 = 15,
    STAIRWAY_DOOR_STEP_16 = 16,
    STAIRWAY_DOOR_STEP_17 = 17,
    STAIRWAY_DOOR_STEP_18 = 18,
    STAIRWAY_DOOR_STEP_19 = 19,
    STAIRWAY_DOOR_STEP_20 = 20,
    STAIRWAY_DOOR_STEP_21 = 21,
    STAIRWAY_DOOR_STEP_22 = 22,
    STAIRWAY_DOOR_STEP_23 = 23,
    STAIRWAY_DOOR_STEP_24 = 24,
    STAIRWAY_DOOR_STEP_25 = 25,
    STAIRWAY_DOOR_STEP_26 = 26
} StairwayDoorStep;

typedef enum StairwayDoorType {
    STAIRWAY_DOOR_TYPE_1 = 1,
    STAIRWAY_DOOR_TYPE_2 = 2,
    STAIRWAY_DOOR_TYPE_3 = 3,
    STAIRWAY_DOOR_TYPE_4 = 4,
    STAIRWAY_DOOR_TYPE_10 = 10,
    STAIRWAY_DOOR_TYPE_11 = 11,
    STAIRWAY_DOOR_TYPE_12 = 12,
    STAIRWAY_DOOR_TYPE_13 = 13
} StairwayDoorType;

typedef struct StairwaySpawnInfo {
    u32 header;
    Vec3f pos;
    u32 flags;
    u16 rot_x;
    u16 rot_y;
    u16 piece_index;
    u16 pad_1A;
} StairwaySpawnInfo;

typedef struct StairwayPieceDesc {
    u32 dlist_offset;
    u16 flags;
    u16 pad_06;
} StairwayPieceDesc;

typedef struct StairwayFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct StairwayFigure *parent;
    void *owner_link;
    struct StairwayFigure *next_sibling;
    struct StairwayFigure *first_child;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    void *draw_list;
    f32 pos_20;
    u32 color_extra;
    f32 pos_28;
    u32 pad_2C[3];
    u32 phys_dlist;
    void *dlist;
    s32 model_ctx;
    u32 pad_44[3];
    Vec3f pos;
    s16 angle_5C;
    s16 pad_5E;
    u32 pad_60[5];
    void *anim_data;
} StairwayFigure;

typedef struct StairwayPlayer {
    u32 pad_00[20];
    Vec3f pos;
} StairwayPlayer;

typedef struct StairwayDoorData {
    u32 pad_00[2];
    u8 anim_state[23];
    u8 door_type;
    u32 pad_20[3];
    s16 dir_sign;
    s16 pad_2E;
    f32 open_offset;
} StairwayDoorData;

typedef struct StairwayPieceNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StairwayFigure *fig_primary;
    StairwayFigure *fig_secondary;
    void *figure;
    f32 pos_x;
    s32 (*saved_callback)(void *);
    const StairwayPieceDesc *piece_desc;
    u8 collision_buf[12];
    u16 timer_48;
    u16 flags_4A;
    s32 fade_timer;
    u32 pad_50[4];
    s32 (*hit_callback)(void *, void *);
    u32 pad_64;
    void *col_handle;
    u32 pad_6C;
    StairwaySpawnInfo *spawn_info;
} StairwayPieceNode;

typedef struct StairwayBgmNode {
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
    StairwayFigure *fig_primary;
    StairwayFigure *fig_secondary;
    void *figure;
    f32 pos_x;
    u32 pad_34;
    u16 bgm_flags;
    u16 bgm_substate;
    u32 pad_3C[13];
    StairwaySpawnInfo *spawn_info;
} StairwayBgmNode;

typedef struct StairwayDoorNode {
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
    StairwayFigure *fig_primary;
    StairwayFigure *fig_secondary;
    void *figure;
    f32 pos_x;
    StairwayDoorData *door_data;
    u32 pad_38[14];
    StairwaySpawnInfo *spawn_info;
} StairwayDoorNode;

#endif /* STAGE_FINAL_STAIRWAY_CORE_H */
