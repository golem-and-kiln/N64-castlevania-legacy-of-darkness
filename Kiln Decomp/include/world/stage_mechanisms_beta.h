#ifndef WORLD_STAGE_MECHANISMS_BETA_H
#define WORLD_STAGE_MECHANISMS_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Object kind IDs handled by the stage gate initializer. */
enum {
    STAGE_MECH_KIND_01D5 = 0x1D5,
    STAGE_MECH_KIND_01D6 = 0x1D6,
    STAGE_MECH_KIND_01D7 = 0x1D7,
    STAGE_MECH_KIND_01D8 = 0x1D8
};

typedef void (*StageMechVoidFn)(void *);
typedef s32 (*StageMechStepFn)(void *);
typedef s32 (*StageMechHitFn)(void *, void *);
typedef void (*StageMechStateWithCtxFn)(void *, void *, void *);

typedef struct StageMechModel {
    u16 flags;
    u16 flags2;
    u8 pad_04[0x14];
    u8 matrix_bytes[3];
    u8 alpha_1B;
    u8 pad_1C[8];
    u32 draw_slot;
    s16 anim_a;
    s16 anim_b;
    u8 pad_2C[0x0C];
    u32 phys_addr;
    u32 dlist_id;
    s32 extra_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x12];
    void *collider;
} StageMechModel;

typedef struct StageMechSpriteExtra {
    u8 pad_00[8];
    f32 speed;
} StageMechSpriteExtra;

typedef struct StageMechVfx {
    u8 pad_00[4];
    s16 kind;
    u8 pad_06[2];
    s16 scale_val;
    u16 flags;
    u8 pad_0C;
    u8 active;
    u8 pad_0E[0x40];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 pos_x;
    f32 offset_x;
    f32 pos_z;
    f32 offset_y;
    f32 offset_z;
} StageMechVfx;

typedef struct StageMechSpawnInfo {
    u8 pad_00[8];
    f32 target_y;
    u8 pad_0C[0x0C];
    u16 entry_idx;
} StageMechSpawnInfo;

typedef struct StageMechPlatformData {
    u8 kind;
    u8 pad_01[7];
    f32 base_y;
} StageMechPlatformData;

typedef struct StageMechWaterState {
    u8 pad_00[0x30];
    f32 level_y;
} StageMechWaterState;

typedef struct StageMechBEntry {
    u32 dlist_id;
    u8 anim_a;
    u8 anim_b;
    u16 pad_06;
} StageMechBEntry;

typedef struct StageMechCEntry {
    u32 dlist_id;
    u32 pad_04;
    f32 offset_y;
    s32 flag_id;
} StageMechCEntry;

typedef struct StageMechDEntry {
    u16 type_id;
    u16 param_02;
    u8 pad_04[8];
} StageMechDEntry;

typedef struct StageMechDDesc {
    u32 pad_00;
    void *vram_addr;
    u32 pad_08;
    u32 dlist_id;
    s16 extra_param;
    s16 vfx_x;
    s16 vfx_y;
    s16 vfx_z;
    u16 flags;
    u16 pad_1A;
    u32 sprite_pack;
    u32 pad_20[2];
} StageMechDDesc;

typedef struct StageMechDAlloc {
    u32 slot_00;
    u16 param_02;
    u16 slot_06;
    u8 pad_08[0x10];
} StageMechDAlloc;

typedef struct StageMechGateWork {
    u8 pad_00[8];
    StageMechVoidFn saved_cb;
} StageMechGateWork;

typedef struct StageMechDWork {
    u32 slot_00;
    StageMechVfx *vfx;
    StageMechDAlloc *alloc_block;
    s32 active;
    StageMechVoidFn saved_cb;
    void *sprite;
    const StageMechDEntry *entry;
} StageMechDWork;

typedef struct StageMechFallNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    StageMechVoidFn callback;
    void *links[4];
    StageMechModel *fig;
    u8 pad_28[0x0C];
    const StageMechPlatformData *platform_data;
    s32 fall_timer;
    u8 fade_alpha;
    u8 pad_3D[0x13];
    s16 rot_vel_x;
    s16 rot_vel_y;
    u8 fall_flag;
    u8 pad_55[0x0B];
    void *on_hit_cb;
    u8 pad_64[0x0C];
    const StageMechSpawnInfo *spawn_info;
} StageMechFallNode;

typedef struct StageMechGateNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    StageMechVoidFn callback;
    void *links[4];
    StageMechModel *fig;
    u8 pad_28[0x0C];
    StageMechGateWork *gate_work;
    u8 pad_38[8];
    StageMechVoidFn saved_cb;
    u8 work_bytes[16];
    u8 triggered;
    u8 pad_55[0x0B];
    void *on_hit_cb;
    u32 pad_64;
    void *collider;
    u32 pad_6C;
    const StageMechSpawnInfo *spawn_info;
} StageMechGateNode;

typedef struct StageMechLiftNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    StageMechVoidFn callback;
    void *links[4];
    StageMechModel *fig;
    u8 pad_28[0x0C];
    StageMechVoidFn saved_cb;
    const StageMechCEntry *table;
    Vec3f hit_vec;
    s32 triggered;
    f32 timer;
    f32 target_y;
    s32 sfx_handle;
    u8 pad_58[8];
    StageMechHitFn on_hit_cb;
    u32 pad_64;
    void *collider;
    u32 pad_6C;
    const StageMechSpawnInfo *spawn_info;
} StageMechLiftNode;

typedef struct StageMechPropNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    StageMechVoidFn callback;
    void *links[4];
    StageMechModel *fig;
    u8 pad_28[0x0C];
    StageMechDWork *prop_work;
    u8 pad_38[0x38];
    const StageMechSpawnInfo *spawn_info;
} StageMechPropNode;

#endif /* WORLD_STAGE_MECHANISMS_BETA_H */
