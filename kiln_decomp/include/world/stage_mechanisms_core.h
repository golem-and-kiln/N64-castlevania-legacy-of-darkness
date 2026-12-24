#ifndef WORLD_STAGE_MECHANISMS_CORE_H
#define WORLD_STAGE_MECHANISMS_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct WorldMechStateEntry {
    u8 step;
    u8 state;
} WorldMechStateEntry;

typedef struct WorldMechFigure {
    u8 pad_00[2];
    u16 flags_02;
    u8 pad_04[20];
    s32 slot_18;
    u8 pad_1C[8];
    s32 slot_24;
    u8 pad_28[20];
    void *model_data;
    s32 stage_ctx;
    u8 pad_44[12];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    u8 pad_60[20];
    void *anim_ctx;
} WorldMechFigure;

typedef struct WorldMechVfxNode {
    u8 pad_00[2];
    u16 kind;
    u8 pad_04[2];
    s16 duration;
    u8 pad_08[2];
    u16 mode_flags;
    u8 pad_0C[66];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 scale_min;
    f32 scale_max;
} WorldMechVfxNode;

typedef struct StageMechanismsCoreWorldMechSpawnData {
    u8 pad_00[4];
    u32 trigger;
    f32 target_y;
    u8 pad_0C[12];
    u16 entry_index;
} StageMechanismsCoreWorldMechSpawnData;

typedef struct WorldMechDropDesc {
    u8 pad_00[8];
    f32 spread_size;
} WorldMechDropDesc;

typedef struct WorldMechFloatDesc {
    void *model_data;
    f32 rise_limit;
    u16 switch_id;
    u8 mode_kind;
    u8 pad_0B;
} WorldMechFloatDesc;

typedef struct WorldMechStageTableEntry16 {
    u32 words[4];
} WorldMechStageTableEntry16;

typedef struct WorldMechGridOffset {
    s16 x;
    s16 z;
} WorldMechGridOffset;

typedef struct WorldMechFlagsTarget {
    s16 flags;
} WorldMechFlagsTarget;

typedef struct WorldMechPlayerMotion {
    u8 pad_00[48];
    f32 vel_y;
} WorldMechPlayerMotion;

typedef struct WorldMechDropWork {
    WorldMechDropDesc *desc;
    u8 pad_04[20];
    f32 vel_y;
    s16 timer;
    u8 pad_1E[14];
} WorldMechDropWork;

typedef struct WorldMechVfxWork {
    u8 pad_00[4];
    WorldMechVfxNode *vfx_node;
    void (*step_fn)(void *);
    s32 col_data[8];
} WorldMechVfxWork;

typedef struct WorldMechFloatWork {
    WorldMechFloatDesc *desc;
    s32 (*saved_callback)(void *);
    u8 col_data[12];
    f32 vel_y;
    s16 active;
    s16 prev_active;
    f32 bump_vel;
    f32 pos_y;
    s16 phase_a;
    s16 phase_b;
    s16 state_5c;
    s16 col_state;
} WorldMechFloatWork;

typedef struct WorldMechObject {
    u16 flags;
    u8 pad_02[6];
    WorldMechStateEntry state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    u8 pad_14[16];
    WorldMechFigure *figure;
    u8 pad_28[12];
    union {
        WorldMechDropWork drop;
        WorldMechVfxWork vfx;
        WorldMechFloatWork platform;
        WorldMechFlagsTarget *flags_target;
    } work;
    s32 (*collision_cb)(void *, void *);
    u8 pad_64[4];
    void *model_handle;
    u8 pad_6C[4];
    StageMechanismsCoreWorldMechSpawnData *spawn_data;
} WorldMechObject;

typedef void (*WorldMechStateFn)(void *);

enum {
    /* Stage indices matched in table lookup helpers */
    WORLD_MECH_STAGE_08 = 8,
    WORLD_MECH_STAGE_14 = 14,
    WORLD_MECH_STAGE_30 = 30,
    WORLD_MECH_STAGE_32 = 32,
    WORLD_MECH_STAGE_39 = 39
};

enum {
    /* Floating platform descriptor mode_kind values */
    WORLD_MECH_FLOAT_MODE_3 = 3,
    WORLD_MECH_FLOAT_MODE_5 = 5
};

enum {
    /* Spawn entry_index substate selectors */
    WORLD_MECH_ENTRY_INDEX_0 = 0,
    WORLD_MECH_ENTRY_INDEX_1 = 1,
    WORLD_MECH_ENTRY_INDEX_2 = 2
};

#endif /* WORLD_STAGE_MECHANISMS_CORE_H */
