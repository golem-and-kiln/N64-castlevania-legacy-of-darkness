#ifndef STAGE_MONSYO_BRIDGE_ALPHA_H
#define STAGE_MONSYO_BRIDGE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum StageBreakableState {
    STAGE_BREAKABLE_STATE_ALLOC = 0,
    STAGE_BREAKABLE_STATE_INIT = 1,
    STAGE_BREAKABLE_STATE_UPDATE = 2
} StageBreakableState;

typedef enum StageBreakableSubState {
    STAGE_BREAKABLE_SUB_WAIT_HIT = 0,
    STAGE_BREAKABLE_SUB_FADE_FALL = 1,
    STAGE_BREAKABLE_SUB_DONE = 2
} StageBreakableSubState;

typedef enum StageBreakableVariant {
    STAGE_BREAKABLE_VARIANT_0 = 0,
    STAGE_BREAKABLE_VARIANT_1 = 1,
    STAGE_BREAKABLE_VARIANT_2 = 2,
    STAGE_BREAKABLE_VARIANT_3 = 3,
    STAGE_BREAKABLE_VARIANT_4 = 4
} StageBreakableVariant;

typedef enum StageLiftState {
    STAGE_LIFT_STATE_INIT = 0,
    STAGE_LIFT_STATE_IDLE = 1,
    STAGE_LIFT_STATE_RISE = 2,
    STAGE_LIFT_STATE_ACTIVE = 3
} StageLiftState;

typedef enum StagePillarState {
    STAGE_PILLAR_STATE_ALLOC = 0,
    STAGE_PILLAR_STATE_INIT = 1,
    STAGE_PILLAR_STATE_UPDATE = 2
} StagePillarState;

typedef enum StagePillarSubState {
    STAGE_PILLAR_SUB_WAIT_HIT = 0,
    STAGE_PILLAR_SUB_FADE_FALL = 1,
    STAGE_PILLAR_SUB_DONE = 2
} StagePillarSubState;

typedef enum StageBridgePartState {
    STAGE_BRIDGE_PART_STATE_ALLOC = 0,
    STAGE_BRIDGE_PART_STATE_INIT = 1,
    STAGE_BRIDGE_PART_STATE_UPDATE = 2
} StageBridgePartState;

typedef struct StageColorRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageColorRgba;

typedef struct StageStateSlot {
    u8 frame;
    u8 state;
} StageStateSlot;

typedef struct StageHitbox {
    u16 flags;
    u16 reserved_02;
    s16 active;
    s16 reserved_06;
    s16 max_hp;
    u16 attr_flags;
    u8 reserved_0c;
    u8 hit_type;
    u8 reserved_0e[60];
    u8 hit_flag;
    u8 reserved_4b[3];
    s16 yaw_offset;
    u8 reserved_50[4];
    f32 bounds_offset_y;
    f32 bounds_min_x;
    f32 bounds_min_y;
    f32 bounds_max_x;
    f32 bounds_max_z;
} StageHitbox;

typedef struct StageFigure {
    u16 flags;
    u16 render_flags;
    u32 reserved_04[5];
    StageColorRgba prim_color;
    u32 reserved_1c[2];
    StageColorRgba env_color;
    u32 reserved_28[4];
    u32 phys_mat_addr;
    u32 dl_addr;
    u32 seg_base;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 reserved_64[4];
    void *collision_handle;
} StageFigure;

typedef struct StageSpawnParams {
    u16 id;
    s16 flags;
    Vec3f pos;
    u16 kind;
    u16 sub_kind;
    s16 rot_x;
    u16 rot_y;
    u16 variant;
    u16 extra;
    u32 tail;
} StageSpawnParams;

typedef struct StageDropEntry {
    u16 reserved_00;
    u16 item_id;
    s32 item_param;
    u16 item_flags;
    u16 reserved_0a;
} StageDropEntry;

typedef struct StageBreakableWork {
    u32 flags;
    StageHitbox *hitbox;
    StageSpawnParams *child_params;
    void *spawned_child;
    f32 fall_speed;
    s32 fade_alpha;
    s32 (*prev_destroy_fn)(void *);
} StageBreakableWork;

typedef struct StagePillarWork {
    u32 flags;
    StageHitbox *hitbox;
    u32 reserved_08;
    s32 fade_alpha;
    f32 fall_speed;
    s32 (*prev_destroy_fn)(void *);
} StagePillarWork;

typedef struct StageBaseObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageFigure *figure;
    u32 reserved_28[3];
    void *work;
    u32 reserved_38[11];
    s32 state_flag;
    void *collision_handle;
    u32 reserved_6c;
    StageSpawnParams *spawn_params;
} StageBaseObj;

typedef struct StageCleanupObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageFigure *figure;
    u32 reserved_28[3];
    s32 (*prev_destroy_fn)(void *);
} StageCleanupObj;

typedef struct StageLiftObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    StageStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageFigure *figure;
    u32 reserved_28[3];
    f32 rise_speed;
    f32 target_y;
    u32 reserved_3c[10];
    s32 lift_state;
} StageLiftObj;

#endif /* STAGE_MONSYO_BRIDGE_ALPHA_H */
