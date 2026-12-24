#ifndef STAGE_CRYSTAL_PUZZLE_BETA_H
#define STAGE_CRYSTAL_PUZZLE_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Crystal actor lifecycle states dispatched by nested step index. */
typedef enum CrystalLifecycleStep {
    CRYSTAL_STEP_ALLOC = 0,
    CRYSTAL_STEP_INIT = 1,
    CRYSTAL_STEP_UPDATE = 2,
    CRYSTAL_STEP_SHATTER = 3
} CrystalLifecycleStep;

/* Two-byte nested state slot stored at offsets 0x08..0x0D of a crystal actor. */
typedef struct StageCrystalPuzzleCrystalStateSlot {
    u8 counter;
    u8 step;
} StageCrystalPuzzleCrystalStateSlot;

/* Crystal render/collision figure node (0x00..0x78). */
typedef struct StageCrystalPuzzleCrystalFigure {
    u16 type_id;
    u16 flags;
    u32 header_words[5];
    u32 prim_color;
    u32 reserved_1C[2];
    u32 env_color;
    u32 reserved_28[5];
    u32 display_list;
    s32 asset_table;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u32 reserved_64;
    Vec3f scale;
    void *world_col_handle;
} StageCrystalPuzzleCrystalFigure;

/* Crystal hitbox / damageable body descriptor (0x00..0x68). */
typedef struct CrystalHitbox {
    u16 flags;
    u16 pad_02;
    s16 kind;
    s16 pad_06;
    s16 hp;
    u16 state_flags;
    u8 pad_0C;
    u8 active_mode;
    u8 pad_0E[0x38];
    s16 damage;
    u16 pad_48;
    u8 hit_flag;
    u8 pad_4B[13];
    f32 y_offset;
    f32 pad_5C;
    f32 radius;
    f32 height;
} CrystalHitbox;

/* Static per-crystal spawn configuration referenced from actor offset 0x70. */
typedef struct CrystalSpawnConfig {
    f32 base_x;
    f32 base_z;
    f32 base_y;
    u32 reserved_0C[3];
    u16 variant_index;
    u16 pad_1A;
} CrystalSpawnConfig;

/* Static drop-table entry specifying item ID, save-flag index, and spawn flags. */
typedef struct CrystalDropSpec {
    u16 category;
    u16 item_id;
    s32 flag_id;
    u16 spawn_flags;
    u16 pad_0A;
} CrystalDropSpec;

/* Runtime state for a crystal that spawns a specific item on destruction (0x18 bytes). */
typedef struct CrystalDropState {
    s32 spawned_item;
    u16 pad_04;
    u16 drop_flags;
    f32 start_y;
    f32 spawn_y;
    u32 reserved_10[2];
} CrystalDropState;

/* Work buffer for standard destructible crystals (0x10 bytes). */
typedef struct CrystalStopWork {
    u32 reserved_00;
    CrystalHitbox *hitbox;
    void (*orig_destroy_cb)(void *);
    u16 bob_phase;
    u16 pad_0E;
} CrystalStopWork;

/* Work buffer for item-dropping crystals (0x24 bytes). */
typedef struct CrystalDropWork {
    u32 reserved_00;
    CrystalHitbox *hitbox;
    CrystalDropState *drop_state;
    s32 drop_count;
    void (*orig_destroy_cb)(void *);
    const CrystalDropSpec *drop_spec;
    u32 reserved_18;
    u32 reserved_1C;
    u16 bob_phase;
    u16 pad_22;
} CrystalDropWork;

/* Main crystal puzzle actor header (0x00..0x74). */
typedef struct CrystalActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageCrystalPuzzleCrystalStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageCrystalPuzzleCrystalFigure *figure;
    u32 reserved_28[3];
    void *work_data;
    u32 reserved_38[14];
    CrystalSpawnConfig *spawn_cfg;
} CrystalActor;

/* Spawned crystal shatter fragment object (object ID 0x23B). */
typedef struct StageCrystalPuzzleCrystalShardNode {
    u8 header[0x34];
    Vec3f pos;
    f32 scale_x;
    f32 scale_y;
    s16 rot_x;
    s16 rot_y;
    f32 launch_speed;
    f32 vel_x;
    f32 reserved_54;
    f32 vel_z;
    s32 color;
} StageCrystalPuzzleCrystalShardNode;

/* Sprite VFX wrapper node referencing a figure at offset 0x1C. */
typedef struct CrystalVfxNode {
    u32 header[7];
    StageCrystalPuzzleCrystalFigure *figure;
} CrystalVfxNode;

/* Camera data payload referenced from camera actor offset 0x34. */
typedef struct CrystalCameraData {
    u32 reserved_00[6];
    Vec3f eye_pos;
    Vec3f look_at;
} CrystalCameraData;

/* Camera actor wrapper exposing camera data at offset 0x34. */
typedef struct CrystalCameraActor {
    u32 reserved_00[13];
    CrystalCameraData *data;
} CrystalCameraActor;

#endif /* STAGE_CRYSTAL_PUZZLE_BETA_H */
