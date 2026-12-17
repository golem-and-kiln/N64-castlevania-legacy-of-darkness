#ifndef ENEMY_AI_CORE_ETA_H
#define ENEMY_AI_CORE_ETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void *(*EnemyStateHandler)(void *);

typedef struct EnemyMat3f {
    f32 m[3][3];
} EnemyMat3f;

typedef struct EnemyRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} EnemyRgba;

typedef struct EnemyStateSlot {
    u8 counter;
    u8 handler_index;
} EnemyStateSlot;

typedef struct EnemySpawnSpec {
    u16 flags_00;
    u16 flags_02;
    u8 payload[0x14];
    u16 attr_flags;
} EnemySpawnSpec;

typedef struct EnemyPoolNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct EnemyPoolNode *parent;
    void *owner_link;
    struct EnemyPoolNode *next_sibling;
    struct EnemyPoolNode *first_child;
    EnemyRgba tint;
    u8 pad_1C[8];
    EnemyRgba alt_tint;
    u8 pad_28[16];
    u32 model_phys;
    void *model_data;
    s32 anim_param;
    u8 pad_44[12];
    u8 transform_data[0x24];
    void *anim_state;
    EnemySpawnSpec *spec;
    void *spawn_ctx;
} EnemyPoolNode;

typedef struct EnemyCtrlObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    EnemyStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    EnemyPoolNode *pool_root;
    u8 pad_28[0x44];
    void *cur_ctx;
    EnemySpawnSpec *cur_spec;
} EnemyCtrlObject;

typedef struct EnemyStageAssetEntry {
    void *model_data;
    u32 reserved_04;
    u32 reserved_08;
} EnemyStageAssetEntry;

typedef struct EnemyStageAssetTable {
    const EnemyStageAssetEntry *entries;
    u32 reserved_04;
    u32 reserved_08;
    u32 reserved_0C;
} EnemyStageAssetTable;

typedef struct EnemyPoolCounters {
    s32 reserved_00;
    s32 active_count;
    s32 spawn_count;
} EnemyPoolCounters;

typedef struct EnemySortNode {
    struct EnemySortNode *prev;
    struct EnemySortNode *next;
    u32 reserved_08;
    s32 group_id;
    EnemyPoolNode *target_node;
    f32 distance;
    u8 sort_rank;
} EnemySortNode;

typedef struct EnemySortBucket {
    EnemySortNode *head;
    EnemySortNode *tail;
} EnemySortBucket;

#endif /* ENEMY_AI_CORE_ETA_H */
