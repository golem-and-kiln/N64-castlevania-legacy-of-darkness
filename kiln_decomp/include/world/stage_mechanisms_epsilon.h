#ifndef WORLD_STAGE_MECHANISMS_EPSILON_H
#define WORLD_STAGE_MECHANISMS_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*MechCallback)(void *);
typedef s32 (*MechIntCallback)(void *);

typedef enum MechStageIndex {
    MECH_STAGE_IDX_00 = 0,
    MECH_STAGE_IDX_03 = 3,
    MECH_STAGE_IDX_04 = 4,
    MECH_STAGE_IDX_05 = 5,
    MECH_STAGE_IDX_06 = 6,
    MECH_STAGE_IDX_07 = 7,
    MECH_STAGE_IDX_11 = 11,
    MECH_STAGE_IDX_15 = 15,
    MECH_STAGE_IDX_17 = 17,
    MECH_STAGE_IDX_27 = 27
} MechStageIndex;

typedef enum MechSoundRangeMode {
    MECH_SOUND_RANGE_DUAL = 0,
    MECH_SOUND_RANGE_CENTER = 1
} MechSoundRangeMode;

typedef struct MechStateSlot {
    u8 step;
    u8 mode;
} MechStateSlot;

typedef struct MechSpawnData {
    u32 pad_00;
    Vec3f pos;
    Vec3s rot;
    u16 pad_16;
    u16 entry_index;
} MechSpawnData;

typedef struct MechScrollEntry {
    u32 entry_id;
    void *asset_ref;
    u32 flags_08;
    u32 flags_0C;
    f32 rate_u[2];
    f32 rate_v[2];
    u32 param_20;
    u32 param_24;
} MechScrollEntry;

typedef struct MechStageSoundEntry {
    u16 sound_id;
    u16 flags;
    Vec3f pos1;
    Vec3f pos2;
    f32 param_1C;
    f32 param_20;
    f32 param_24;
} MechStageSoundEntry;

typedef struct MechMaterial {
    u8 pad_00[0x12];
    u8 shift_u;
    u8 shift_v;
    u32 pad_14;
    f32 uv_u[2];
    f32 uv_v[2];
    u8 r;
    u8 g;
    u8 b;
    u8 blend_mode;
    s16 alpha1;
    s16 alpha2;
} MechMaterial;

typedef struct MechFigureAttrBytes {
    u8 b0;
    u8 b1;
    u8 b2;
    u8 b3;
} MechFigureAttrBytes;

typedef union MechFigureAttr {
    s32 word;
    MechFigureAttrBytes bytes;
} MechFigureAttr;

typedef struct MechFigure {
    s16 type_flags;
    u16 flags;
    u8 pad_04[0x14];
    u32 color_rgba;
    MechFigureAttr attr_1C;
    u32 pad_20;
    u32 env_word;
    u8 pad_28[0x10];
    s32 material_id;
    void *asset_ref;
    s32 asset_ctx;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
    void *draw_handle;
} MechFigure;

typedef struct MechWaterWork {
    MechMaterial *mat;
    MechScrollEntry *entry;
    u16 flags;
    s16 angle;
    u16 prev_state;
    u16 pad_0E;
} MechWaterWork;

typedef struct MechScrollWork {
    MechMaterial *mat;
    MechScrollEntry *entry;
    f32 rate_u[2];
    f32 rate_v[2];
    s32 angle_accum;
    s16 step_flags;
    s16 pad_1E;
} MechScrollWork;

typedef struct MechSoundWork {
    MechCallback prev_callback;
    MechStageSoundEntry *entry;
    u16 entry_flags;
    u16 pad_0A;
    s32 audio_handle;
    Vec3f center;
} MechSoundWork;

typedef struct MechDoorWork {
    MechCallback prev_callback;
    void *flag_ref;
    s32 value;
    s32 velocity;
    s32 base_value;
} MechDoorWork;

typedef union MechWorkUnion {
    MechWaterWork water;
    MechScrollWork scroll;
    MechSoundWork sound;
    MechDoorWork door;
} MechWorkUnion;

typedef struct MechObject {
    s16 kind_id;
    u8 pad_02[6];
    MechStateSlot state_stack[3];
    s16 state_depth;
    MechCallback callback;
    u8 pad_14[0x10];
    MechFigure *fig;
    u8 pad_28[0x0C];
    MechWorkUnion work;
    u8 pad_54[0x10];
    s32 door_state;
    void *model_handle;
    u32 pad_6C;
    MechSpawnData *spawn_data;
} MechObject;

#endif /* WORLD_STAGE_MECHANISMS_EPSILON_H */
