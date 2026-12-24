#ifndef STAGE_CLOCK_TOWER_CORE_H
#define STAGE_CLOCK_TOWER_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum ClockTowerThreeStepState {
    CLOCK_TOWER_STATE_INIT = 0,
    CLOCK_TOWER_STATE_UPDATE = 1,
    CLOCK_TOWER_STATE_CLEANUP = 2
} ClockTowerThreeStepState;

typedef enum ClockTowerSteamBurstState {
    CLOCK_TOWER_STEAM_CHARGE = 0,
    CLOCK_TOWER_STEAM_EMIT = 1,
    CLOCK_TOWER_STEAM_BURST = 2,
    CLOCK_TOWER_STEAM_COOLDOWN = 3
} ClockTowerSteamBurstState;

typedef struct StageClockTowerClockTowerStateSlotV2 {
    u8 counter;
    u8 handler_idx;
} StageClockTowerClockTowerStateSlotV2;

typedef struct StageClockTowerClockTowerSpawnInfo {
    u8 pad_00[4];
    Vec3f pos;
    u8 pad_10[6];
    u16 facing_flag;
    u16 subtype_id;
} StageClockTowerClockTowerSpawnInfo;

typedef struct ClockTowerGearDesc {
    u32 asset_id;
    s16 param;
    s16 pad_06;
} ClockTowerGearDesc;

typedef struct StageClockTowerClockTowerModelNodeV2 {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 ambient_color;
    u8 pad_1C[0x08];
    u32 fog_color;
    s16 param_28;
    u8 pad_2A[0x0E];
    s32 scroll_id;
    void *asset_ptr;
    s32 scene_ctx;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *render_handle;
} StageClockTowerClockTowerModelNodeV2;

typedef struct ClockTowerTexScroll {
    u8 pad_00[0x13];
    u8 wrap_shift;
    u8 pad_14[0x0C];
    f32 uv_offset[2];
    u8 color[4];
    s16 alpha;
} ClockTowerTexScroll;

typedef struct ClockTowerVfxGroup {
    u8 pad_00[4];
    s16 state_04;
    u8 pad_06[2];
    s16 timer;
    u16 flags_0A;
    u8 pad_0C[0x3E];
    s16 step_4A;
    s32 active_4C;
} ClockTowerVfxGroup;

typedef struct ClockTowerVfxPart {
    u8 pad_00[0x18];
    Vec3f pos;
    f32 param_24;
    f32 param_28;
} ClockTowerVfxPart;

typedef struct ClockTowerObject {
    u16 flags_00;
    u16 pad_02;
    u32 attributes;
    StageClockTowerClockTowerStateSlotV2 state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    StageClockTowerClockTowerModelNodeV2 *model;
    u8 pad_28[0x0C];
    union {
        struct {
            const ClockTowerGearDesc *desc;
        } gear;
        struct {
            void (*saved_callback)(void *);
            u16 phase_angle;
        } pendulum;
        struct {
            ClockTowerTexScroll *scroll_state;
            void (*unused_04)(void *);
            const f32 *scroll_speed;
        } tex;
        struct {
            ClockTowerVfxGroup *vfx_group;
            void (*saved_callback)(void *);
            s16 delay_timer;
        } vfx;
        struct {
            s16 fog_active;
        } fog;
    } work;
    u8 pad_44[0x24];
    void *model_header;
    u32 pad_6C;
    StageClockTowerClockTowerSpawnInfo *spawn_info;
} ClockTowerObject;

#endif /* STAGE_CLOCK_TOWER_CORE_H */
