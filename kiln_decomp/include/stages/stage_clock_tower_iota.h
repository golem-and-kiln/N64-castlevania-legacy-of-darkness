#ifndef STAGE_CLOCK_TOWER_IOTA_H
#define STAGE_CLOCK_TOWER_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

#define CLOCK_TOWER_PHASE_0 0U
#define CLOCK_TOWER_PHASE_1 1U
#define CLOCK_TOWER_PHASE_2 2U
#define CLOCK_TOWER_PHASE_3 3U

typedef struct StageClockTowerClockTowerStateSlotV6 {
    u8 counter;
    u8 state_id;
} StageClockTowerClockTowerStateSlotV6;

typedef struct ClockTowerBounds {
    f32 min_y;
    f32 max_y;
    f32 target_y;
} ClockTowerBounds;

typedef struct ClockTowerEffect {
    u16 flags_low;
    s16 reserved_02;
    s16 kind;
    s16 reserved_06;
    s16 timer;
    u16 flags_high;
    u8 pad_0C[0x14];
    Vec3f pos;
    u8 pad_2C[0x1A];
    s16 damage;
    u8 pad_48[2];
    u8 active;
    u8 pad_4B[0x0D];
    f32 target_x;
    f32 reserved_5C;
    f32 target_y;
    f32 target_z;
} ClockTowerEffect;

typedef struct ClockTowerCutsceneWork {
    u32 flags;
    ClockTowerEffect *effect;
    s32 (*saved_callback)(void *);
} ClockTowerCutsceneWork;

typedef struct ClockTowerActor {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x38];
    s32 state_value;
    u32 reserved_40;
    void *draw_contexts[2];
    u32 reserved_4C;
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    f32 reserved_74;
    CvlMtx4f mtx;
} ClockTowerActor;

typedef struct ClockTowerCutsceneObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV6 state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerActor *actor;
    u8 pad_28[0x0C];
    ClockTowerCutsceneWork *work;
} ClockTowerCutsceneObj;

typedef struct ClockTowerLiftObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV6 state_slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerActor *actor;
    u8 pad_28[0x0C];
    void (*saved_callback)(void *);
    f32 step_y;
    s32 reserved_3C;
    s32 archive_handle;
    u8 pad_44[0x2C];
    ClockTowerBounds *bounds;
} ClockTowerLiftObj;

typedef struct ClockTowerRaycastData {
    f32 pad_00;
    f32 pad_04;
    f32 dist;
    u8 payload[0x178];
} ClockTowerRaycastData;

typedef struct StageClockTowerClockTowerRaycastHit {
    u32 flags;
    ClockTowerRaycastData data;
} StageClockTowerClockTowerRaycastHit;

#endif /* STAGE_CLOCK_TOWER_IOTA_H */
