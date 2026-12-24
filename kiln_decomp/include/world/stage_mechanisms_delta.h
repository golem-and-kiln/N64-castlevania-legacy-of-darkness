#ifndef WORLD_STAGE_MECHANISMS_DELTA_H
#define WORLD_STAGE_MECHANISMS_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WorldMechVoidFn)(void *);
typedef s32 (*WorldMechIntFn)(void *);

typedef struct WorldMechPtrSlot {
    void *ptr;
} WorldMechPtrSlot;

typedef struct StageMechanismsDeltaWorldMechStateSlot {
    u8 substate;
    u8 handler_id;
} StageMechanismsDeltaWorldMechStateSlot;

typedef struct WorldMechDropData {
    u16 type_id;
    u16 flags;
    Vec3f pos;
    u32 pad_10;
    s16 drop_mode;
    u16 drop_flags;
    u16 entry_id;
    u8 pad_1A[6];
} WorldMechDropData;

typedef struct WorldMechTarget {
    u16 flags;
    u8 pad_02[0x4A];
    s32 active;
} WorldMechTarget;

typedef struct WorldMechDropSlot {
    s32 obj_handle;
    u32 pad_04;
    f32 pos_y_a;
    f32 pos_y_b;
    u32 pad_10[2];
} WorldMechDropSlot;

typedef struct WorldMechBreakWork {
    u32 pad_00;
    WorldMechTarget *target;
    WorldMechDropSlot *drop_slots;
    u32 pad_0C;
    WorldMechVoidFn on_destroy;
    void *sprite;
    u32 pad_18;
    f32 fall_speed;
    s32 fade_alpha;
    s16 delay_timer;
    u16 saved_flags;
} WorldMechBreakWork;

typedef struct WorldMechTimeWork {
    u32 pad_00[2];
    s32 flash_counter;
    s32 enabled;
    s32 day_ticks;
    u16 flash_interval;
    u16 pad_16;
} WorldMechTimeWork;

typedef struct WorldMechFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    union {
        u32 rgba;
        struct {
            u8 r;
            u8 g;
            u8 b;
            u8 a;
        } chan;
    } color;
    u8 pad_1C[0x1C];
    u32 dlist_phys;
    u32 model_data;
    s32 palette_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    u16 rot_y;
} WorldMechFigure;

typedef struct WorldMechBounds {
    u8 pad_00[0x18];
    s16 min_x;
    s16 max_x;
    s16 half_depth;
} WorldMechBounds;

typedef struct WorldMechBreakTableEntry {
    u16 kind;
    u16 count;
    u16 *item_ids;
    s32 bit_index;
} WorldMechBreakTableEntry;

typedef struct WorldMechBreakPreset {
    u8 pad_00[0x08];
    void *dlist;
    u8 pad_0C[0x0E];
    s16 spread;
    s32 effect_param;
    u16 pad_20;
    u16 archive_id;
} WorldMechBreakPreset;

typedef struct WorldMechObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageMechanismsDeltaWorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechIntFn callback;
    u8 pad_14[0x10];
    WorldMechFigure *fig;
    u8 pad_28[0x0C];
    union {
        void *raw;
        WorldMechBreakWork *brk;
        WorldMechTimeWork *time;
        WorldMechIntFn saved_cb;
        f32 floor_y;
    } work;
    s32 fade_value;
    u8 pad_3C[0x2C];
    union {
        WorldMechBounds *bounds;
        f32 ground_y;
    } aux_68;
    s32 owner_tag;
    WorldMechDropData *spawn;
} WorldMechObject;

typedef struct WorldMechSpriteAux {
    u32 pad_00;
    f32 alpha_step;
} WorldMechSpriteAux;

typedef struct WorldMechRayResult {
    u32 pad_00;
    s32 has_ceil;
    u32 pad_08;
    f32 ceil_y;
    s32 has_floor;
    u32 pad_14;
    f32 floor_y;
    u32 pad_1C;
} WorldMechRayResult;

#endif /* WORLD_STAGE_MECHANISMS_DELTA_H */
