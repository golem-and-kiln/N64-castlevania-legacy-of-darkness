#ifndef STAGE_SAW_BOSS_BETA_H
#define STAGE_SAW_BOSS_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Hierarchical state-machine slot (step counter + active state id) */
typedef struct SawBossStateSlot {
    u8 step;
    u8 state;
} SawBossStateSlot;

/* Scene-graph figure instance referenced by saw-boss stage objects */
typedef struct SawBossFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 pad_08[0x10];
    u32 packed_18;
    u8 pad_1C[0x08];
    u32 packed_24;
    u8 pad_28[0x14];
    void *seg_addr;
    s32 anim_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *model_part;
} SawBossFigure;

/* Spawn/target descriptor attached at object offset 0x70 */
typedef struct SawBossTarget {
    u32 flags;
    Vec3f pos;
} SawBossTarget;

/* Sliding gate/boulder actor node used by the saw-boss gate step callbacks */
typedef struct SawBossActorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawBossStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    SawBossFigure *figure;
    u8 pad_28[0x0C];
    s32 (*saved_callback)(void *);
    s32 sound_handle;
    u32 col_header[3];
    f32 speed;
    u16 col_pad;
    u16 hit_flags;
    u8 pad_50[0x20];
    SawBossTarget *target;
} SawBossActorNode;

/* Collidable pillar/prop node used by the saw-boss pillar state machine */
typedef struct SawBossPillarNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawBossStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    SawBossFigure *figure;
    u8 pad_28[0x0C];
    s32 (*saved_callback)(void *);
    u32 col_header[3];
    u16 timer;
    u16 hit_flags;
    u8 pad_48[0x18];
    s32 (*col_callback)(void *, void *);
    u32 pad_64;
    void *model_info;
    u32 pad_6C;
    SawBossTarget *target;
} SawBossPillarNode;

/* Ambient wind trigger-zone node */
typedef struct SawBossZoneNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    SawBossStateSlot state_stack[3];
    s16 state_depth;
    s32 (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *figure;
    u8 pad_28[0x0C];
    s32 zone_index;
    s32 in_zone;
    u8 pad_3C[0x34];
    void *trigger_data;
} SawBossZoneNode;

/* Read-only packed 32-bit view of gGameState fields copied into figure slots */
typedef struct SawBossGameStateView {
    u8 pad_00[0x7C];
    u32 packed_007C;
    u8 pad_80[0x2B0C - 0x80];
    u32 packed_2B0C;
    s32 pad_2B10;
    s32 segment_table;
} SawBossGameStateView;

/* 2D integer offset for spawning dust particles around a prop */
typedef struct SawBossOffsetXZ {
    s16 dx;
    s16 dz;
} SawBossOffsetXZ;

/* Axis-aligned bounding box for ambient wind audio trigger zones */
typedef struct SawBossZoneBounds {
    s16 max_x;
    s16 min_x;
    s16 max_y;
    s16 min_y;
    s16 max_z;
    s16 min_z;
} SawBossZoneBounds;

/* State codes for the saw-boss pillar state machine */
typedef enum SawBossPillarState {
    SAW_BOSS_PILLAR_STATE_INIT = 0,
    SAW_BOSS_PILLAR_STATE_ACTIVE = 1,
    SAW_BOSS_PILLAR_STATE_SPAWN_DUST = 2,
    SAW_BOSS_PILLAR_STATE_DROP = 3,
    SAW_BOSS_PILLAR_STATE_WAIT = 4,
    SAW_BOSS_PILLAR_STATE_SLIDE = 5,
    SAW_BOSS_PILLAR_STATE_IDLE = 6
} SawBossPillarState;

/* State codes for the ambient wind trigger-zone handler */
typedef enum SawBossZoneState {
    SAW_BOSS_ZONE_STATE_INIT = 0,
    SAW_BOSS_ZONE_STATE_CHECK = 1
} SawBossZoneState;

/* Per-stage configuration entry for ambient wind trigger-zone initialization */
typedef struct SawBossZoneStageConfig {
    s32 sound_id;
    s32 wind_off;
    s32 zone_id;
} SawBossZoneStageConfig;

/* Camera/cutscene target setup block initialized for the saw-boss intro */
typedef struct SawBossCameraTarget {
    void *target;
    s16 param;
    s16 flags;
    Vec3f dir;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 look_y;
    f32 look_z;
    s32 state;
} SawBossCameraTarget;

#endif /* STAGE_SAW_BOSS_BETA_H */
