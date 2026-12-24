#ifndef STAGE_CRYSTAL_PUZZLE_CORE_H
#define STAGE_CRYSTAL_PUZZLE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CrystalPulseState {
    CRYSTAL_PULSE_INIT = 0,
    CRYSTAL_PULSE_UPDATE = 1
} CrystalPulseState;

typedef enum CrystalFadePhase {
    CRYSTAL_FADE_ALLOC = 0,
    CRYSTAL_FADE_INIT = 1,
    CRYSTAL_FADE_UPDATE = 2
} CrystalFadePhase;

typedef enum CrystalFadeChannel {
    CRYSTAL_CH_AXIS_X = 0,
    CRYSTAL_CH_AXIS_Y = 1,
    CRYSTAL_CH_AXIS_XY = 2
} CrystalFadeChannel;

typedef enum CrystalPropState {
    CRYSTAL_PROP_INIT = 0,
    CRYSTAL_PROP_UPDATE = 1
} CrystalPropState;

typedef enum CrystalTimedState {
    CRYSTAL_TIMED_INIT = 0,
    CRYSTAL_TIMED_WAIT = 1,
    CRYSTAL_TIMED_CYCLE = 2
} CrystalTimedState;

typedef enum CrystalGlowPhase {
    CRYSTAL_GLOW_DELAY = 0,
    CRYSTAL_GLOW_FADE_IN = 1,
    CRYSTAL_GLOW_HOLD = 2,
    CRYSTAL_GLOW_FADE_OUT = 3
} CrystalGlowPhase;

typedef enum CrystalNodeState {
    CRYSTAL_NODE_INIT = 0,
    CRYSTAL_NODE_UPDATE = 1
} CrystalNodeState;

typedef struct StageCrystalPuzzleCrystalStateSlotV2 {
    u8 counter;
    u8 state;
} StageCrystalPuzzleCrystalStateSlotV2;

typedef union CrystalRgba {
    u32 rgba;
    u8 ch[4];
} CrystalRgba;

typedef struct CrystalPartDesc {
    u32 dl_offset;
    s16 mode;
    s16 y_offset;
} CrystalPartDesc;

typedef struct CrystalGroupDesc {
    const CrystalPartDesc *parts;
    s32 count;
} CrystalGroupDesc;

typedef struct CrystalSpawnInfo {
    u8 pad_00[0x18];
    u16 index;
} CrystalSpawnInfo;

typedef struct CrystalModel {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    CrystalRgba color_18;
    CrystalRgba color_1C;
    u32 pad_20;
    u32 render_mode;
    s16 pad_28;
    s16 part_mode;
    u8 pad_2C[0x10];
    u32 dl_offset;
    s32 seg_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *col_handle;
} CrystalModel;

typedef union CrystalPhaseWord {
    s32 val;
    u8 bytes[4];
} CrystalPhaseWord;

typedef struct CrystalFadeState {
    s32 timer;
    u8 ids[3];
    u8 extra_id;
    CrystalPhaseWord phase[3];
    s32 step[3];
    u32 mask[3];
    u32 color;
} CrystalFadeState;

typedef struct CrystalFadeBlock {
    u8 header[8];
    CrystalFadeState fade;
} CrystalFadeBlock;

typedef struct CrystalPuzzleData {
    s32 (*saved_callback)(void *);
    s16 timer;
    s16 alt_timer;
    Vec3f hit_pos;
    s16 fade_step_1;
    s16 fade_step_2;
    s16 hit_flag;
    s16 glow_level;
} CrystalPuzzleData;

typedef struct CrystalPuzzleObject {
    u16 flags;
    u16 pad_02;
    u32 pad_04;
    StageCrystalPuzzleCrystalStateSlotV2 slots[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CrystalModel *models[4];
    union {
        CrystalFadeBlock *fade_block;
        CrystalPuzzleData data;
    } extra;
    u8 pad_50[0x10];
    s32 (*hit_callback)(void *, void *);
    u32 pad_64;
    void *col_handle;
    u32 pad_6C;
    CrystalSpawnInfo *spawn_info;
} CrystalPuzzleObject;

#endif /* STAGE_CRYSTAL_PUZZLE_CORE_H */
