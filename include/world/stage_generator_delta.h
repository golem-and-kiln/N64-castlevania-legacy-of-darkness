#ifndef WORLD_STAGE_GENERATOR_DELTA_H
#define WORLD_STAGE_GENERATOR_DELTA_H

#include "common.h"

#define WORLDGEN_RECORD_CAPACITY 128
#define WORLDGEN_LIST_CAPACITY   64
#define WORLDGEN_LIST_POOL_BYTES 0x200U

#define WORLDGEN_SPAWN_END       (-1)
#define WORLDGEN_SPAWN_KIND_1    (-2)
#define WORLDGEN_SPAWN_KIND_4    (-3)

/* Stage generator record slot in the active spawn table */
typedef struct WorldGenRecord {
    u16 kind;
    u16 pad_02;
    s32 reserved_04;
    s32 state;
    s32 flags;
    s32 entry_id;
    s32 context_id;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    s16 pad_1E;
    s16 lookup_index;
    s16 pad_22;
} WorldGenRecord;

STATIC_ASSERT(sizeof(WorldGenRecord) == 0x24, "WorldGenRecord size");

/* Input spawn entry descriptor */
typedef struct WorldGenSpawnDesc {
    s32 id;
    s16 x;
    s16 y;
    s16 z;
    s16 pad_0A;
} WorldGenSpawnDesc;

STATIC_ASSERT(sizeof(WorldGenSpawnDesc) == 0x0C, "WorldGenSpawnDesc size");

/* Per-stage ID table descriptor */
typedef struct WorldGenStageLookupEntry {
    s32 *ids;
    u32 *count;
} WorldGenStageLookupEntry;

/* Intrusive singly-linked pool node for tracked stage pointers */
typedef struct WorldGenListNode {
    struct WorldGenListNode *next;
    void *data;
} WorldGenListNode;

#endif /* WORLD_STAGE_GENERATOR_DELTA_H */
