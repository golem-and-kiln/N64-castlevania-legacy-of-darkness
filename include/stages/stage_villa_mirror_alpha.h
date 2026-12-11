#ifndef STAGE_VILLA_MIRROR_ALPHA_H
#define STAGE_VILLA_MIRROR_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte slot on the per-object hierarchical state stack */
typedef struct VillaMirrorStateSlot {
    u8 sub_step;
    u8 state_id;
} VillaMirrorStateSlot;

/* Spawn configuration data attached to mirror/curtain objects */
typedef struct VillaMirrorSpawnData {
    u32 header;
    Vec3f pos;
    u8 pad_10[8];
    u16 type;
} VillaMirrorSpawnData;

/* Door mechanism tracking block allocated via CoreObj_Step_0067 */
typedef struct VillaMirrorDoorWork {
    u8 header[8];
    void *tracks[2];
    void *door_handle;
} VillaMirrorDoorWork;

/* Figure/render node allocated via CoreObj_Math_0131 */
typedef struct VillaMirrorFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u8 color_bytes[4];
    u8 pad_1C[0x08];
    s32 active_room;
    s16 mech_state;
    u8 pad_2A[0x0E];
    u32 draw_list;
    u32 asset_addr;
    s32 work_mem;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} VillaMirrorFigure;

/* Primary mirror / curtain / alpha-fade actor object */
typedef struct VillaMirrorActor {
    u32 header_flags;
    u32 timer;
    VillaMirrorStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    VillaMirrorFigure *fig;
    VillaMirrorFigure *sub_fig;
    u8 pad_2C[0x08];
    void (*saved_callback)(void *);
    s32 audio_handle;
    f32 alpha;
    u8 pad_40[0x30];
    VillaMirrorSpawnData *spawn_data;
} VillaMirrorActor;

/* Door controller actor holding a VillaMirrorDoorWork pointer at offset 0x34 */
typedef struct VillaMirrorDoorActor {
    u32 header_flags;
    u32 timer;
    VillaMirrorStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    VillaMirrorDoorWork *door_work;
} VillaMirrorDoorActor;

/* Time-of-day watcher actor holding elapsed day ticks at offset 0x34 */
typedef struct VillaMirrorTimeActor {
    u32 header_flags;
    u32 timer;
    VillaMirrorStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    s32 time_ticks;
} VillaMirrorTimeActor;

/* State IDs for the mirror/curtain actor dispatcher */
typedef enum VillaMirrorWaveState {
    VILLA_MIRROR_WAVE_INIT = 0,
    VILLA_MIRROR_WAVE_SPAWN = 1,
    VILLA_MIRROR_WAVE_IDLE = 2,
    VILLA_MIRROR_WAVE_SPAWN_CURTAIN = 3,
    VILLA_MIRROR_WAVE_ANIMATE = 4
} VillaMirrorWaveState;

/* State IDs for the mirror room door controller */
typedef enum VillaMirrorDoorState {
    VILLA_MIRROR_DOOR_ALLOC = 0,
    VILLA_MIRROR_DOOR_SETUP = 1,
    VILLA_MIRROR_DOOR_WATCH = 2
} VillaMirrorDoorState;

/* Top-level states for the time-of-day watcher */
typedef enum VillaMirrorTimeState {
    VILLA_MIRROR_TIME_SYNC = 0,
    VILLA_MIRROR_TIME_WATCH = 1
} VillaMirrorTimeState;

/* Sub-states for time-of-day phase transitions */
typedef enum VillaMirrorDayPhase {
    VILLA_MIRROR_DAY_MORNING = 0,
    VILLA_MIRROR_DAY_AFTERNOON = 1,
    VILLA_MIRROR_DAY_EVENING = 2,
    VILLA_MIRROR_DAY_NIGHT = 3
} VillaMirrorDayPhase;

/* Top-level states for the daylight glow overlay */
typedef enum VillaMirrorGlowState {
    VILLA_MIRROR_GLOW_SPAWN = 0,
    VILLA_MIRROR_GLOW_RUN = 1,
    VILLA_MIRROR_GLOW_DONE = 2
} VillaMirrorGlowState;

/* Sub-states for the daylight glow alpha fade */
typedef enum VillaMirrorFadeState {
    VILLA_MIRROR_FADE_IN = 0,
    VILLA_MIRROR_FADE_WAIT_EXIT = 1,
    VILLA_MIRROR_FADE_OUT = 2,
    VILLA_MIRROR_FADE_WAIT_ACTIVE = 3
} VillaMirrorFadeState;

#endif /* STAGE_VILLA_MIRROR_ALPHA_H */
