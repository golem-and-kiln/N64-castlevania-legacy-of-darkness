#ifndef WORLD_STAGE_GENERATOR_CORE_H
#define WORLD_STAGE_GENERATOR_CORE_H

#include "common.h"

/* Two-byte nested state slot inside object nodes (0x08..0x0D) */
typedef struct WorldGenStateSlot {
    u8 substate;
    u8 step;
} WorldGenStateSlot;

typedef void (*WorldGenStateFn)(void *);

/* Spawn entry descriptor (0x20 bytes) */
typedef struct WorldGenSpawnEntry {
    u16 flags;
    u16 state_flags;
    Vec3f pos;
    s16 kind_id;
    u16 flag_id;
    u16 param_or_limit;
    u16 count_or_rot;
    u16 spawn_flags;
    u16 pad_1A;
    s32 (*condition_fn)(void *);
} WorldGenSpawnEntry;

/* Common object header prefix shared by stage and chunk generators (0x00..0x33) */
typedef struct WorldGenObjectHeader {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    WorldGenStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    void *figure;
    u8 pad_28[12];
} WorldGenObjectHeader;

/* Stage-level generator node */
typedef struct WorldGenStageNode {
    WorldGenObjectHeader header;
    WorldGenSpawnEntry *primary_spawns;
    WorldGenSpawnEntry *secondary_spawns;
} WorldGenStageNode;

/* Chunk/room-level generator node */
typedef struct WorldGenChunkNode {
    WorldGenObjectHeader header;
    WorldGenSpawnEntry *spawns;
    u8 active_flag;
    u8 prev_active_flag;
    u16 pad_3A;
    s32 ready_flag;
    u16 spawn_count;
    u8 pad_42[38];
    void *collision_handle;
    void *link_data;
    WorldGenSpawnEntry *spawn_entry;
} WorldGenChunkNode;

/* Stage chunk figure / model node (0x78 bytes) */
typedef struct WorldGenModelNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    u32 ambient_color;
    u8 pad_1C[8];
    u32 fog_color;
    u8 pad_28[20];
    void *model_data;
    s32 render_param;
    u8 pad_44[24];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 pad_62[18];
    void *collision_handle;
} WorldGenModelNode;

/* Global world generator statistics block (0x28 bytes) */
typedef struct WorldGenStats {
    f32 spawn_radius;
    s32 active_obj_count;
    s32 field_08;
    s32 sprite_count;
    s32 secondary_spawn_count;
    s32 primary_spawn_count;
    s32 total_spawn_count;
    s32 chunk_count;
    u8 pad_20[8];
} WorldGenStats;

/* Global area counter block */
typedef struct WorldGenAreaState {
    u8 pad_00[0x18];
    s32 ready_counter;
} WorldGenAreaState;

/* Stage model table entry (0x0C bytes) */
typedef struct WorldGenModelEntry {
    void *model_data;
    u32 param_04;
    u32 param_08;
} WorldGenModelEntry;

/* Per-stage generator descriptor (0x10 bytes) */
typedef struct WorldGenStageDesc {
    WorldGenModelEntry *models;
    WorldGenSpawnEntry *primary_spawns;
    WorldGenSpawnEntry *secondary_spawns;
    WorldGenSpawnEntry **chunk_spawns;
} WorldGenStageDesc;

/* Per-room entry in stage room table (0x16 bytes) */
typedef struct WorldGenRoomEntry {
    u16 room_id;
    u8 data[0x14];
} WorldGenRoomEntry;

/* Player / camera target with position at 0x50 */
typedef struct WorldGenTarget {
    u8 pad_00[0x50];
    Vec3f pos;
} WorldGenTarget;

#endif /* WORLD_STAGE_GENERATOR_CORE_H */
