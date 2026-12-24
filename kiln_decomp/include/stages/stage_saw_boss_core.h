#ifndef STAGES_STAGE_SAW_BOSS_CORE_H
#define STAGES_STAGE_SAW_BOSS_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Hierarchical state-machine slot (2 bytes per nesting level) */
typedef struct SawStateSlot {
    u8 step_count;
    u8 state_id;
} SawStateSlot;

/* 2D horizontal waypoint on a circular-saw track */
typedef struct SawWaypoint2s {
    s16 x;
    s16 z;
} SawWaypoint2s;

/* Per-variant circular track saw configuration (0x24 bytes) */
typedef struct SawTrackConfig {
    SawWaypoint2s waypoints[4];
    f32 speeds[3];
    u16 init_flags;
    u16 move_sfx_id;
    u16 spark_sfx_id;
    u16 pad_22;
} SawTrackConfig;

/* Per-variant ceiling drop saw configuration (0x0A bytes) */
typedef struct SawCeilingConfig {
    s16 target_x;
    s16 target_y;
    s16 target_z;
    u16 wait_frames;
    u16 sfx_id;
} SawCeilingConfig;

/* Stage spawn descriptor attached to saw actors */
typedef struct SawSpawnData {
    u32 flags;
    Vec3f pos;
    u16 rot_x;
    u16 pad_12;
    u16 pad_14;
    u16 yaw;
    u16 variant_index;
    u16 pad_1a;
} SawSpawnData;

/* Scene-graph model node layout used by saw-boss entities */
typedef struct StageSawBossSawBossFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct StageSawBossSawBossFigure *parent;
    void *owner_link;
    struct StageSawBossSawBossFigure *next_sibling;
    struct StageSawBossSawBossFigure *first_child;
    u32 color_18;
    u32 reserved_1c[2];
    u32 color_24;
    u32 reserved_28[5];
    void *dlist;
    s32 asset_bank;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    u32 reserved_70;
    void *collision_mesh;
} StageSawBossSawBossFigure;

/* Attached hitbox part for the circular track saw */
typedef struct SawHitboxPart {
    u16 flags_00;
    u16 mode;
    u16 pad_04;
    s16 damage;
    u32 pad_08;
    s16 hit_type;
    u16 pad_0e;
    u16 pad_10;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 radius;
    f32 height;
    u32 pad_2c;
    struct SawHitboxPart *next;
} SawHitboxPart;

/* Hitbox owner node for the circular track saw */
typedef struct SawHitboxOwner {
    u16 flags_00;
    u16 pad_02;
    u32 pad_04;
    u16 pad_08;
    u16 flags_0a;
    u32 reserved_0c[21];
    SawHitboxPart *part_list;
} SawHitboxOwner;

/* Single-volume hitbox node for the ceiling drop saw */
typedef struct SawCeilingHitbox {
    u16 flags_00;
    u16 mode;
    u16 pad_04;
    s16 damage;
    u16 pad_08;
    u16 flags_0a;
    u32 reserved_0c[16];
    s16 hit_type;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    Vec3f offset;
    f32 radius;
    f32 height;
} SawCeilingHitbox;

/* Circular track saw actor state */
typedef struct SawTrackActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSawBossSawBossFigure *figure;
    u32 reserved_28[3];
    void (*prev_destroy_fn)(void *);
    SawHitboxOwner *hitbox_owner;
    const SawTrackConfig *config;
    void *spark_vfx;
    s32 move_sfx_handle;
    s32 spark_sfx_handle;
    s32 reserved_4c;
    f32 segment_dist;
    f32 traveled_dist;
    u16 track_flags;
    u16 move_angle;
    u8 difficulty;
    u8 pad_5d[19];
    SawSpawnData *spawn_data;
} SawTrackActor;

/* Ceiling drop saw actor state */
typedef struct SawCeilingActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSawBossSawBossFigure *figure;
    u32 reserved_28[3];
    void (*prev_destroy_fn)(void *);
    SawCeilingHitbox *hitbox;
    const SawCeilingConfig *config;
    s32 sfx_handle;
    u16 timer;
    u16 state_flags;
    u16 drop_angle;
    u16 difficulty;
    u8 pad_4c[36];
    SawSpawnData *spawn_data;
} SawCeilingActor;

/* Boss step platform actor state */
typedef struct SawStepActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageSawBossSawBossFigure *figure;
    u32 reserved_28[3];
    u8 pad_34[20];
    s16 step_state_14;
    s16 step_state_16;
    u8 pad_4c[36];
    SawSpawnData *spawn_data;
} SawStepActor;

#endif /* STAGES_STAGE_SAW_BOSS_CORE_H */
