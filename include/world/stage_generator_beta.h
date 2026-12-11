#ifndef WORLD_STAGE_GENERATOR_BETA_H
#define WORLD_STAGE_GENERATOR_BETA_H

#include "types/cvl_structs.h"

typedef void (*StageGenNodeHandler)(void *);
typedef void (*StageGenAttachHandler)(void *, void *, void *);

/* Shared actor/zone info descriptor attached at offset 0x70 */
typedef struct StageGenNodeInfo {
    u16 type_flags;
    u16 flags;
    Vec3f pos;
    u32 reserved_10;
    u32 reserved_14;
    u16 entry_id;
    u16 pad_1A;
} StageGenNodeInfo;

/* Variant entry in a spawner's randomized spawn table */
typedef struct StageGenSpawnVariant {
    u16 actor_kind;
    u16 param_a;
    u16 param_b;
    u16 param_c;
} StageGenSpawnVariant;

/* Individual spawn entry in a spawn group or zone entry list */
typedef struct StageGenSpawnEntry {
    s16 x;
    s16 y;
    s16 z;
    u16 actor_kind;
    u16 param_a;
    u16 param_b;
    u16 param_c;
    u16 variant_count;
    const StageGenSpawnVariant *variants;
    u32 condition_flags;
} StageGenSpawnEntry;

/* Stage spawner group descriptor (0x18 bytes) */
typedef struct StageGenSpawnGroup {
    s32 (*condition_fn)(s32);
    s32 condition_arg;
    const StageGenSpawnEntry *entries;
    s16 entry_count;
    s16 range;
    s16 initial_delay;
    s16 initial_lifetime;
    s16 max_records;
    s16 max_active;
} StageGenSpawnGroup;

/* Embedded runtime state at offset 0x34 of a StageGenSpawner */
typedef struct StageGenSpawnerState {
    u32 pad_00[3];
    const StageGenSpawnGroup *group;
    s32 reserved_10;
    u16 pad_14;
    u16 entry_index;
    s32 timer;
    s32 lifetime;
    s16 max_delay;
    s16 max_active;
    s16 max_records;
    u16 pad_26;
} StageGenSpawnerState;

/* Stage actor spawner object */
typedef struct StageGenSpawner {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlObjectNode *parent;
    struct CvlObjectNode *first_child;
    struct CvlObjectNode *next_sibling;
    void *prev_sibling;
    void *figure;
    u32 pad_28[3];
    StageGenSpawnerState spawn_state;
    u32 pad_5C[4];
    s32 extra_param;
    StageGenNodeInfo *info;
} StageGenSpawner;

/* Sub-visual entry for a zone visual effect (0x1C bytes) */
typedef struct StageGenZoneSubVisual {
    u16 field_00;
    u16 field_02;
    u16 field_04;
    u16 pad_06;
    f32 field_08;
    f32 field_0C;
    f32 field_10;
    f32 field_14;
    f32 field_18;
} StageGenZoneSubVisual;

/* Zone visual template entry (0x20 bytes) */
typedef struct StageGenZoneVisual {
    u32 pad_00[2];
    void *model_asset;
    s16 model_param;
    s16 sub_count;
    const StageGenZoneSubVisual *subs;
    u16 flags;
    u16 pad_16;
    s32 effect_param;
    u16 pad_1C;
    u16 archive_id;
} StageGenZoneVisual;

/* Stage zone descriptor entry (0x10 bytes) */
typedef struct StageGenZoneDesc {
    const StageGenSpawnEntry *entries;
    s16 entry_count;
    s16 visual_index;
    s32 palette_index;
    u32 completion_flag;
} StageGenZoneDesc;

/* Zone figure node (0x78 bytes) */
typedef struct StageGenFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlFigureNode *parent;
    void *owner_link;
    struct CvlFigureNode *next_sibling;
    struct CvlFigureNode *first_child;
    u8 primary_rgba[4];
    u32 field_1C;
    u32 field_20;
    u8 secondary_rgba[4];
    u32 field_28[4];
    u32 phys_addr;
    void *model_asset;
    s32 model_param;
    u32 field_44[3];
    f32 transform_x;
    f32 fade_height;
    u32 field_58;
    s16 field_5C;
    s16 palette_index;
    u32 field_60[5];
    void *bounds;
} StageGenFigure;

/* Zone VFX part descriptor */
typedef struct StageGenVfxPart {
    u32 pad_00[4];
    u16 pad_10;
    u16 field_12;
    u16 field_14;
    u16 field_16;
    f32 field_18;
    f32 field_1C;
    f32 field_20;
    f32 field_24;
    f32 field_28;
} StageGenVfxPart;

/* Zone VFX group descriptor */
typedef struct StageGenVfxGroup {
    s16 flags;
    u16 pad_02;
    s16 field_04;
    s16 pad_06;
    s16 field_08;
    u16 mode_flags;
    u8 field_0C;
    u8 field_0D;
    u8 pad_0E[0x3E];
    s32 active_flag;
} StageGenVfxGroup;

/* Zone bounds descriptor at offset 0x68 */
typedef struct StageGenAreaBounds {
    u32 pad_00[6];
    s16 min_x;
    s16 max_x;
    s16 half_z;
    u16 pad_1E;
} StageGenAreaBounds;

/* Zone controller runtime state pointed to by StageGenZone::zone_state */
typedef struct StageGenZoneState {
    u32 pad_00;
    StageGenVfxGroup *vfx;
    u32 pad_08[2];
    void (*saved_callback)(void *);
    const StageGenZoneDesc *zone_desc;
    u32 pad_18[2];
    s32 fade_level;
    u32 pad_24;
    u16 pad_28;
    s16 spawn_count;
    u16 pad_2C;
    s16 vfx_timer;
    s32 saved_vfx_flags;
} StageGenZoneState;

/* Stage zone controller object */
typedef struct StageGenZone {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlObjectNode *parent;
    struct CvlObjectNode *first_child;
    struct CvlObjectNode *next_sibling;
    void *prev_sibling;
    StageGenFigure *figure;
    u32 pad_28[3];
    StageGenZoneState *zone_state;
    u32 pad_38[12];
    StageGenAreaBounds *bounds;
    u32 pad_6C;
    StageGenNodeInfo *info;
} StageGenZone;

/* Oriented bounding box used for player proximity checks */
typedef struct StageGenBoxBounds {
    f32 half_x;
    f32 half_y;
    f32 half_z;
    s32 yaw;
} StageGenBoxBounds;

/* Minimal player transform layout for position checks */
typedef struct StageGenPlayer {
    u32 pad_00[20];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} StageGenPlayer;

/* Work block allocated for spawned stage actors (0x20 bytes) */
typedef struct StageGenActorWork {
    u16 pad_00;
    u16 flags;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u16 actor_kind;
    u16 pad_12;
    u16 param_b;
    u16 param_c;
    u16 param_a;
    u16 pad_1A[3];
} StageGenActorWork;

/* Spawned child actor object */
typedef struct StageGenSpawnedActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    StageGenSpawner *parent;
    struct CvlObjectNode *first_child;
    struct CvlObjectNode *next_sibling;
    void *prev_sibling;
    void *figure;
    u32 pad_28[17];
    s32 extra_param;
    StageGenNodeInfo *info;
} StageGenSpawnedActor;

/* Floor collision probe result buffer (0x1A4 bytes) */
typedef struct StageGenFloorProbeResult {
    u32 flags;
    u32 pad_04[16];
    f32 primary_y;
    u32 pad_48[23];
    f32 secondary_y;
    u32 pad_A8[63];
} StageGenFloorProbeResult;

/* Water/surface collision probe result buffer (0x1C bytes) */
typedef struct StageGenWaterProbeResult {
    u32 pad_00;
    s32 hit_a;
    u32 pad_08[2];
    s32 hit_b;
    u32 pad_14[2];
} StageGenWaterProbeResult;

#endif /* WORLD_STAGE_GENERATOR_BETA_H */
