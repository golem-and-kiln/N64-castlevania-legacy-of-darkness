#ifndef STAGES_STAGE_CLOCK_TOWER_ALPHA_H
#define STAGES_STAGE_CLOCK_TOWER_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte state-machine stack entry stored at +0x08..+0x0D on stage actors. */
typedef struct ClockTowerStateSlot {
    u8 tick_count;
    u8 state_id;
} ClockTowerStateSlot;

/* Placement and variant descriptor pointed to by actor->spawn_info (+0x70). */
typedef struct ClockTowerSpawnInfo {
    u32 header;
    Vec3f pos;
    u32 reserved_10;
    u32 reserved_14;
    u16 variant;
    u16 pad_1A;
} ClockTowerSpawnInfo;

/* Scene-graph model node layout used by Clock Tower stage entities. */
typedef struct ClockTowerModelNode {
    u16 flags_lo;
    u16 flags_hi;
    u32 attr_flags;
    struct ClockTowerModelNode *parent;
    void *owner_link;
    struct ClockTowerModelNode *next_sibling;
    struct ClockTowerModelNode *first_child;
    u32 color_2b0c;
    u32 reserved_1C;
    u32 reserved_20;
    u32 color_007c;
    u32 reserved_28;
    u32 reserved_2C;
    u32 reserved_30;
    u32 reserved_34;
    u32 reserved_38;
    u32 display_list_seg;
    s32 dlist_bank;
    u32 reserved_44;
    u32 reserved_48;
    u32 reserved_4C;
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    Vec3f scale;
    u32 reserved_70;
    void *extra_handle;
} ClockTowerModelNode;

/* Dynamic work block attached to Clock Tower turret actors (0x24 bytes on N64). */
typedef struct ClockTowerEnemyWork {
    u32 status_flags;
    u16 *hitbox_flags;
    s32 work_state;
    u16 *hurtbox_flags;
    s32 (*prev_destroy_cb)(void *);
    s16 timer;
    s16 state_16;
    s16 attack_delay;
    s16 pad_1A;
    s16 turn_speed;
    s16 state_1E;
    s16 hit_flag;
    s16 pad_22;
} ClockTowerEnemyWork;

/* Lighting transition actor (fade_step at +0x34, spawn_info at +0x70). */
typedef struct ClockTowerLightActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    ClockTowerStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerModelNode *primary_figure;
    ClockTowerModelNode *secondary_figure;
    ClockTowerModelNode *aux_figure;
    u32 reserved_30;
    s16 fade_step;
    s16 pad_36;
    u32 reserved_38[14];
    ClockTowerSpawnInfo *spawn_info;
} ClockTowerLightActor;

/* Periodic projectile emitter actor (frame_counter at +0x34, spawn_info at +0x70). */
typedef struct ClockTowerShooterActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    ClockTowerStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerModelNode *primary_figure;
    ClockTowerModelNode *secondary_figure;
    ClockTowerModelNode *aux_figure;
    u32 reserved_30;
    s32 frame_counter;
    u32 reserved_38[14];
    ClockTowerSpawnInfo *spawn_info;
} ClockTowerShooterActor;

/* Clock Tower turret / hazard actor (work at +0x34, spawn_info at +0x70). */
typedef struct ClockTowerTurretActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    ClockTowerStateSlot state_stack[3];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    ClockTowerModelNode *primary_figure;
    ClockTowerModelNode *secondary_figure;
    ClockTowerModelNode *aux_figure;
    u32 reserved_30;
    ClockTowerEnemyWork *work;
    u32 reserved_38[14];
    ClockTowerSpawnInfo *spawn_info;
} ClockTowerTurretActor;

/* Configuration block passed to sprite spawning (0x9C bytes). */
typedef struct ClockTowerProjConfig {
    u16 reserved_00;
    s16 effect_id;
    s16 reserved_04;
    s16 damage_param;
    u16 reserved_08;
    u16 flags;
    u8 reserved_0C[0x50];
    f32 param_5C;
    f32 param_60;
    u8 reserved_64[0x38];
} ClockTowerProjConfig;

/* Sprite object header carrying a phase byte at +0x74. */
typedef struct ClockTowerProjSprite {
    u8 header_00[0x74];
    u8 phase;
    u8 pad_75[3];
} ClockTowerProjSprite;

/* Per-sprite projectile state returned by the sprite data accessor. */
typedef struct ClockTowerProjData {
    u32 reserved_00;
    u32 reserved_04;
    f32 vel_x;
    f32 scale;
    Vec3f pos;
} ClockTowerProjData;

/* Collision probe output buffer passed to world raycast helper. */
typedef struct ClockTowerColResult {
    u32 flags;
    u32 reserved[97];
} ClockTowerColResult;

STATIC_ASSERT(sizeof(ClockTowerProjConfig) == 0x9C, "ClockTowerProjConfig size");

#endif /* STAGES_STAGE_CLOCK_TOWER_ALPHA_H */
