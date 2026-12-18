#ifndef STAGE_SCIENCE_WING_CORE_H
#define STAGE_SCIENCE_WING_CORE_H

#include "common.h"
#include "types/cvl_math.h"

#define CVL_SEG06_OFF_0172C8 0x060172C8U
#define CVL_SEG06_OFF_017300 0x06017300U
#define CVL_SEG06_OFF_008500 0x06008500U
#define CVL_SEG06_OFF_00C000 0x0600C000U

typedef void (*StageScienceCallbackFn)(void *node);
typedef s32 (*StageScienceIntCallbackFn)(void *node);
typedef s32 (*StageScienceColCallbackFn)(void *node, void *col_arg);

typedef enum StageScienceCrateState {
    CRATE_STATE_INIT = 0,
    CRATE_STATE_IDLE = 1,
    CRATE_STATE_CHECK_HIT = 2,
    CRATE_STATE_SHATTER = 3,
    CRATE_STATE_FADE_OUT = 4
} StageScienceCrateState;

typedef enum StageScienceCrateSubstate {
    CRATE_SUBSTATE_CHECK_HIT = 0,
    CRATE_SUBSTATE_SHATTER = 1,
    CRATE_SUBSTATE_FADE_OUT = 2
} StageScienceCrateSubstate;

typedef enum StageScienceDebrisState {
    DEBRIS_STATE_WAIT_ACTIVE = 0,
    DEBRIS_STATE_INIT_FIG = 1,
    DEBRIS_STATE_UPDATE = 2
} StageScienceDebrisState;

typedef enum StageScienceDebrisSubstate {
    DEBRIS_SUBSTATE_MOVE = 0,
    DEBRIS_DISPATCH_SLOT_1 = 1,
    DEBRIS_DISPATCH_SLOT_2 = 2,
    DEBRIS_DISPATCH_SLOT_3 = 3,
    DEBRIS_DISPATCH_SLOT_4 = 4,
    DEBRIS_DISPATCH_SLOT_5 = 5
} StageScienceDebrisSubstate;

typedef enum StageScienceFloatState {
    FLOAT_STATE_FIND_TARGET = 0,
    FLOAT_STATE_INIT = 1,
    FLOAT_STATE_IDLE = 2,
    FLOAT_STATE_WAIT_RISE = 3,
    FLOAT_STATE_BOB = 4
} StageScienceFloatState;

typedef enum StageScienceFloatSubstate {
    FLOAT_SUBSTATE_WAIT_RISE = 0,
    FLOAT_SUBSTATE_BOB = 1
} StageScienceFloatSubstate;

typedef enum StageScienceSmokeState {
    SMOKE_STATE_INIT = 0,
    SMOKE_DISPATCH_SLOT_1 = 1,
    SMOKE_DISPATCH_SLOT_2 = 2,
    SMOKE_DISPATCH_SLOT_3 = 3,
    SMOKE_DISPATCH_SLOT_4 = 4,
    SMOKE_DISPATCH_SLOT_5 = 5
} StageScienceSmokeState;

typedef struct StageScienceStateSlot {
    u8 counter;
    u8 handler_id;
} StageScienceStateSlot;

typedef struct StageScienceModelNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct StageScienceModelNode *parent;
    void *owner_link;
    struct StageScienceModelNode *next_sibling;
    struct StageScienceModelNode *first_child;
    u8 color[4];
    void *reserved_1c;
    u32 reserved_20;
    u8 light_color[4];
    u32 reserved_28[4];
    void *matrix_ptr;
    void *dlist;
    s32 work_buf;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 reserved_64[4];
    void *anim_handle;
} StageScienceModelNode;

typedef struct StageScienceVfxNode {
    u32 header;
    s16 active;
    s16 reserved_06;
    s16 scale_rate;
    u16 flags;
    u8 reserved_0c[0x3E];
    u8 triggered;
    u8 reserved_4b;
    s16 reserved_4c;
    Vec3s rot;
    Vec3f pos;
    f32 radius;
    f32 height;
} StageScienceVfxNode;

typedef struct StageScienceItemEntry {
    u16 flags;
    u16 item_kind;
    s32 flag_id;
    u16 extra_param;
    u16 pad_0a;
} StageScienceItemEntry;

typedef struct StageScienceCrateWork {
    u32 reserved_00[2];
    StageScienceItemEntry *entry;
    u8 fade_alpha;
    u8 pad_0d[3];
    StageScienceVfxNode *vfx;
    StageScienceCallbackFn saved_callback;
} StageScienceCrateWork;

typedef struct StageScienceActorRef {
    u32 reserved_00;
    Vec3f pos;
    u32 reserved_10[2];
    u16 spawn_id;
    u16 pad_1a;
} StageScienceActorRef;

typedef struct StageScienceSmokeEffect {
    u32 reserved_00[10];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2b;
    s16 alpha_start;
    s16 alpha_end;
} StageScienceSmokeEffect;

typedef struct StageScienceSmokeConfig {
    u32 seg06_dlist_a;
    u32 seg06_dlist_b;
    u32 seg06_tex_a;
    u32 seg06_tex_b;
    f32 scale_a;
    f32 scale_b;
    f32 speed_a;
    f32 speed_b;
    u32 flags_a;
    u32 flags_b;
} StageScienceSmokeConfig;

typedef struct StageScienceSmokeWork {
    u32 reserved_00[2];
    StageScienceSmokeEffect *effect;
    u32 reserved_0c[3];
    StageScienceCallbackFn saved_callback;
} StageScienceSmokeWork;

typedef struct StageScienceCrateObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageScienceStateSlot state_stack[3];
    s16 state_depth;
    StageScienceCallbackFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageScienceModelNode *figure;
    s16 state_index;
    s16 timer;
    void *reserved_2c;
    u32 reserved_30;
    StageScienceCrateWork *work;
    u32 reserved_38[14];
    StageScienceActorRef *actor_ref;
} StageScienceCrateObj;

typedef struct StageScienceDebrisObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageScienceStateSlot state_stack[3];
    s16 state_depth;
    StageScienceCallbackFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageScienceModelNode *figure;
    s16 state_index;
    s16 timer;
    void *reserved_2c;
    u32 reserved_30;
    Vec3f vel;
    Vec3f init_pos;
    Vec3s rot_vel;
    s16 pad_52;
    u32 age;
    s32 lifetime;
    u8 active;
} StageScienceDebrisObj;

typedef struct StageScienceFloatObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageScienceStateSlot state_stack[3];
    s16 state_depth;
    StageScienceCallbackFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageScienceModelNode *figure;
    s16 state_index;
    s16 timer;
    void *reserved_2c;
    u32 reserved_30;
    StageScienceModelNode *target_fig;
    f32 offset_y;
    f32 step_y;
    u32 bob_phase;
    u8 hit_cur;
    u8 hit_prev;
    u16 pad_46;
    u32 col_box[3];
    StageScienceCallbackFn saved_callback;
    u32 reserved_58[2];
    StageScienceColCallbackFn col_callback;
    u32 reserved_64;
    void *col_data;
    u32 reserved_6c;
    StageScienceActorRef *actor_ref;
} StageScienceFloatObj;

typedef struct StageScienceSmokeObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageScienceStateSlot state_stack[3];
    s16 state_depth;
    StageScienceCallbackFn callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageScienceModelNode *figure;
    s16 state_index;
    s16 timer;
    void *reserved_2c;
    u32 reserved_30;
    StageScienceSmokeWork *work;
} StageScienceSmokeObj;

#endif /* STAGE_SCIENCE_WING_CORE_H */
