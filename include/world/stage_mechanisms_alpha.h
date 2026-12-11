#ifndef WORLD_STAGE_MECHANISMS_ALPHA_H
#define WORLD_STAGE_MECHANISMS_ALPHA_H

#include "types/cvl_math.h"

typedef void (*WorldMechStateFn)(void *);
typedef s32 (*WorldMechStepFn)(void *);
typedef s32 (*WorldMechCollisionFn)(void *, void *);

typedef enum WorldMechVfxKind {
    WORLD_MECH_VFX_KIND_0 = 0,
    WORLD_MECH_VFX_KIND_1 = 1,
    WORLD_MECH_VFX_KIND_2 = 2
} WorldMechVfxKind;

typedef enum WorldMechDoorStageId {
    WORLD_MECH_STAGE_0 = 0,
    WORLD_MECH_STAGE_1 = 1,
    WORLD_MECH_STAGE_8 = 8,
    WORLD_MECH_STAGE_35 = 35,
    WORLD_MECH_STAGE_39 = 39
} WorldMechDoorStageId;

typedef struct WorldMechStateSlot {
    u8 step;
    u8 state;
} WorldMechStateSlot;

typedef union WorldMechColorWord {
    u32 rgba;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } ch;
} WorldMechColorWord;

typedef struct WorldMechModel {
    s16 flags_00;
    u16 flags_02;
    u8 pad_04[0x14];
    WorldMechColorWord color_18;
    u8 pad_1C[0x08];
    u32 fog_or_tint;
    s16 slot_id;
    u8 pad_2A[0x0E];
    u32 phys_addr;
    void *draw_list;
    s32 asset_bank;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    void *anim_data;
} WorldMechModel;

typedef struct WorldMechVfx {
    u16 pad_00;
    u16 kind;
    u16 pad_04;
    u16 aux_handle;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[0x42];
    u16 field_4E;
    u16 field_50;
    u16 state_52;
    Vec3f velocity;
    f32 field_60;
    f32 field_64;
} WorldMechVfx;

typedef struct WorldMechSpawnData {
    u16 id;
    u16 flags;
    Vec3f pos;
    u16 field_10;
    u16 packed_fields;
    u16 field_14;
    u16 field_16;
    u16 type;
} WorldMechSpawnData;

typedef struct WorldMechDebrisDesc {
    s32 active;
    Vec3f pos;
} WorldMechDebrisDesc;

typedef struct WorldMechDebrisVfx {
    u16 pad_00;
    u16 flags;
    Vec3f pos;
    u8 pad_10[0x04];
    u16 field_14;
    u16 field_16;
    s16 debris_index;
} WorldMechDebrisVfx;

typedef struct WorldMechDoorEntry {
    u8 mode;
    u8 pad_01;
    u16 flag_bit;
    u16 duration;
    u8 pad_06[0x0A];
    void *model_id;
    void *next_model_id;
    WorldMechDebrisDesc debris[7];
    u16 pad_88;
    u16 sfx_id;
} WorldMechDoorEntry;

typedef struct WorldMechBreakableVariant {
    void *model_id;
    u8 pad_04[0x0C];
} WorldMechBreakableVariant;

typedef struct WorldMechBreakableEntry {
    u8 mode;
    u8 pad_01[0x0B];
    u16 max_rand;
    u8 pad_0E[0x0A];
    WorldMechBreakableVariant variants[4];
} WorldMechBreakableEntry;

typedef struct WorldMechBaseObject {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    WorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechStateFn callback;
    struct WorldMechBaseObject *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    WorldMechModel *model;
    u8 pad_28[0x0C];
} WorldMechBaseObject;

typedef struct WorldMechVfxObject {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    WorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechStateFn callback;
    WorldMechBaseObject *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *work_target;
    u8 pad_28[0x0C];
    WorldMechVfx *vfx;
    WorldMechStateFn prev_callback;
    u8 pad_3C[0x34];
    WorldMechSpawnData *spawn_data;
} WorldMechVfxObject;

typedef struct WorldMechOrbObject {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    WorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechStateFn callback;
    WorldMechBaseObject *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    WorldMechModel *model;
    u8 pad_28[0x0C];
    s32 mode;
    WorldMechModel *parent_model;
    f32 alpha;
    s16 active;
    u16 pad_42;
    Vec3f pos;
    f32 scale_val;
    s16 slot_id;
} WorldMechOrbObject;

typedef struct WorldMechDoorObject {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    WorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechStepFn callback;
    WorldMechBaseObject *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    WorldMechModel *model;
    u8 pad_28[0x0C];
    WorldMechDoorEntry *entry;
    s32 timer;
    WorldMechStepFn saved_callback;
    s16 triggered;
    u16 pad_42;
    Vec3f bounds_vec;
    u8 pad_50[0x10];
    WorldMechCollisionFn collision_cb;
    u32 pad_64;
    void *anim_bbox;
    s32 extra_id;
    WorldMechSpawnData *spawn_data;
} WorldMechDoorObject;

typedef struct WorldMechBreakableObject {
    s16 flags_00;
    u16 flags_02;
    u32 attributes;
    WorldMechStateSlot state_stack[3];
    s16 state_depth;
    WorldMechStepFn callback;
    WorldMechBaseObject *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    WorldMechModel *model;
    u8 pad_28[0x0C];
    WorldMechBreakableEntry *entry;
    s32 counter;
    u8 alpha_byte;
    u8 pad_3D[0x03];
    WorldMechStepFn saved_callback;
    Vec3f bounds_vec;
    s16 rot_vel_x;
    s16 rot_vel_z;
    u8 active_flag;
    u8 pad_55[0x0B];
    WorldMechCollisionFn collision_cb;
    u32 pad_64;
    void *anim_bbox;
    s32 extra_id;
    WorldMechSpawnData *spawn_data;
} WorldMechBreakableObject;

#endif /* WORLD_STAGE_MECHANISMS_ALPHA_H */
