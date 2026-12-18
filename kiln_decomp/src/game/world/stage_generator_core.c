/* Stage and chunk entity spawn generator core state machines and lifecycle helpers. */

#include "game_api.h"
#include "world/stage_generator_core.h"

#define WORLDGEN_SPAWN_END_BIT      0x8000U
#define WORLDGEN_STATE_ACTIVE_BIT   0x8000U
#define WORLDGEN_STATE_DONE_BIT     0x4000U
#define WORLDGEN_STATE_HOLD_BIT     0x2000U
#define WORLDGEN_STATE_SLEEP_BIT    0x1000U
#define WORLDGEN_STATE_BLOCKED_BIT  0x0800U
#define WORLDGEN_SPRITE_KIND_MIN    0x112
#define WORLDGEN_SPRITE_KIND_MAX    0x127

static void WorldGen_InvokeCurrentState(WorldGenObjectHeader *hdr, void *raw_table, void *node) {
    WorldGenStateFn const *table = raw_table;
    WorldGenStateSlot *slot = &hdr->state_stack[hdr->state_depth];

    slot->substate++;
    table[slot->step](node);
}

static void WorldGen_InvokeNestedState(WorldGenObjectHeader *hdr, void *raw_table, void *node) {
    WorldGenStateFn const *table = raw_table;
    WorldGenStateSlot *slot;

    hdr->state_depth++;
    slot = &hdr->state_stack[hdr->state_depth];
    slot->substate++;
    table[slot->step](node);
    hdr->state_depth--;
}

static s32 WorldGen_ResetSpawnFlags(WorldGenSpawnEntry *spawns) {
    WorldGenSpawnEntry *entry = spawns;
    s32 count = 0;
    u16 flags;

    do {
        entry->state_flags = 0;
        flags = entry->flags;
        entry++;
        count++;
    } while (!(flags & WORLDGEN_SPAWN_END_BIT));

    return count;
}

static void WorldGen_TrySpawnEntry(WorldGenSpawnEntry *entry, void *parent_obj) {
    void *raw_stats = &kFloatConst_0270;
    WorldGenStats *stats = raw_stats;
    s16 kind_id = entry->kind_id;

    if ((kind_id >= WORLDGEN_SPRITE_KIND_MIN) && (kind_id < WORLDGEN_SPRITE_KIND_MAX)) {
        if (UiSprite_Leaf_0121((u16)kind_id, entry, parent_obj) != NULL) {
            stats->sprite_count++;
        }
    } else if (WorldGen_Step_0033(NULL, kind_id, entry, parent_obj) != NULL) {
        stats->active_obj_count++;
    }
}

static void WorldGen_ProcessRangeSpawns(WorldGenSpawnEntry *spawns) {
    WorldGenSpawnEntry *entry = spawns;
    u16 flags;

    do {
        if ((entry->kind_id != CVL_INDEX_INVALID) && !(entry->state_flags & WORLDGEN_STATE_ACTIVE_BIT)) {
            if (WorldGen_Leaf_0011(&entry->pos) != 0) {
                entry->state_flags &= (u16)~WORLDGEN_STATE_SLEEP_BIT;
            } else if (!(entry->state_flags & WORLDGEN_STATE_SLEEP_BIT) && (WorldGen_Leaf_0010(entry) != 0)) {
                WorldGen_TrySpawnEntry(entry, NULL);
            }
        }
        flags = entry->flags;
        entry++;
    } while (!(flags & WORLDGEN_SPAWN_END_BIT));
}

static void WorldGen_ProcessChunkSpawns(WorldGenSpawnEntry *spawns, void *parent_obj) {
    WorldGenSpawnEntry *entry = spawns;
    u16 flags;

    do {
        if ((entry->kind_id != CVL_INDEX_INVALID) &&
            !(entry->state_flags & WORLDGEN_STATE_ACTIVE_BIT) &&
            !(entry->state_flags & WORLDGEN_STATE_SLEEP_BIT) &&
            (WorldGen_Leaf_0010(entry) != 0)) {
            WorldGen_TrySpawnEntry(entry, parent_obj);
        }
        flags = entry->flags;
        entry++;
    } while (!(flags & WORLDGEN_SPAWN_END_BIT));
}

void WorldGen_Leaf_0001(void *node) {
    WorldGenObjectHeader *hdr = node;

    WorldGen_InvokeNestedState(hdr, &gStaticData_1372, node);
}

void *WorldGen_Leaf_0002(void *node) {
    WorldGenObjectHeader *hdr = node;
    void *raw_target = &gWorkMem_0478;
    void * const *target_ptr = raw_target;
    void *raw_enabled = &gWorkMem_0310;
    const s32 *enabled_ptr = raw_enabled;

    if ((*target_ptr != NULL) && (*enabled_ptr != 0)) {
        CoreObj_Leaf_0039(hdr->state_stack, &hdr->state_depth);
        WorldGen_InvokeCurrentState(hdr, &gStaticData_1372, node);
    }
    return NULL;
}

void *WorldGen_Math_0003(void *node) {
    WorldGenStageNode *stage = node;
    void *raw_stats = &kFloatConst_0270;
    WorldGenStats *stats = raw_stats;
    void *raw_stages = &gStaticData_1376;
    const WorldGenStageDesc *stage_descs = raw_stages;
    void *raw_param_idx = &gStaticData_1419;
    const u8 *stage_to_param = raw_param_idx;
    void *raw_param_vals = &gStaticData_1371;
    const s16 *param_vals = raw_param_vals;
    void *raw_stage_id = &gWorkMem_0445;
    const s16 *stage_id_ptr = raw_stage_id;
    void *raw_load_arg = &gWorkMem_0473;
    const s32 *load_arg_ptr = raw_load_arg;
    const WorldGenStageDesc *desc;
    s16 stage_id;

    CoreObj_Leaf_0010(stats, 0x28U);
    stage_id = *stage_id_ptr;
    WorldGen_Leaf_0031((f32)param_vals[stage_to_param[stage_id]]);

    desc = &stage_descs[*stage_id_ptr];
    if (desc->models != NULL) {
        WorldGen_Step_0109(desc->models, *load_arg_ptr);
    }

    ObjectNode_CreateChild(stage, 0x1B5);

    desc = &stage_descs[*stage_id_ptr];
    if (desc->secondary_spawns != NULL) {
        stage->secondary_spawns = desc->secondary_spawns;
        desc = &stage_descs[*stage_id_ptr];
    }
    if (desc->primary_spawns != NULL) {
        stage->primary_spawns = desc->primary_spawns;
    }

    if (stage->secondary_spawns != NULL) {
        s32 count = WorldGen_ResetSpawnFlags(stage->secondary_spawns);
        stats->secondary_spawn_count += count;
        stats->total_spawn_count += stats->secondary_spawn_count;
    }
    if (stage->primary_spawns != NULL) {
        s32 count = WorldGen_ResetSpawnFlags(stage->primary_spawns);
        stats->primary_spawn_count += count;
        stats->total_spawn_count += stats->primary_spawn_count;
    }

    if ((stage->secondary_spawns == NULL) && (stage->primary_spawns == NULL)) {
        void *raw_area = &gWorkMem_0309;
        WorldGenAreaState *area = raw_area;
        area->ready_counter++;
        stage->header.callback(stage);
        return NULL;
    }

    CoreObj_Leaf_0039(stage->header.state_stack, &stage->header.state_depth);
    WorldGen_InvokeCurrentState(&stage->header, &gStaticData_1372, stage);
    return NULL;
}

void *WorldGen_Leaf_0004(void *node) {
    WorldGenObjectHeader *hdr = node;
    void *raw_active = &gWorkMem_0307;
    const s32 *active_ptr = raw_active;

    if (*active_ptr != 0) {
        CoreObj_Leaf_0039(hdr->state_stack, &hdr->state_depth);
        WorldGen_InvokeCurrentState(hdr, &gStaticData_1372, node);
    }
    return NULL;
}

s32 WorldGen_Step_0005(void *node) {
    WorldGenStageNode *stage = node;
    WorldGenSpawnEntry *entry = stage->secondary_spawns;

    if (entry != NULL) {
        u16 flags;
        do {
            if ((entry->kind_id != CVL_INDEX_INVALID) &&
                !(entry->state_flags & WORLDGEN_STATE_ACTIVE_BIT) &&
                (WorldGen_Leaf_0010(entry) != 0)) {
                WorldGen_TrySpawnEntry(entry, NULL);
            }
            flags = entry->flags;
            entry++;
        } while (!(flags & WORLDGEN_SPAWN_END_BIT));
    }

    CoreObj_Leaf_0039(stage->header.state_stack, &stage->header.state_depth);
    return 0;
}

s32 WorldGen_Step_0006(void *node) {
    WorldGenStageNode *stage = node;

    if (stage->primary_spawns != NULL) {
        WorldGen_ProcessRangeSpawns(stage->primary_spawns);
    }

    if (stage->primary_spawns == NULL) {
        stage->header.callback(stage);
        return 0;
    }

    CoreObj_Leaf_0039(stage->header.state_stack, &stage->header.state_depth);
    return 0;
}

void WorldGen_Step_0007(void *node) {
    WorldGenStageNode *stage = node;

    if (((stage->secondary_spawns == NULL) || (WorldGen_Leaf_0013(stage->secondary_spawns) == 0)) &&
        ((stage->primary_spawns == NULL) || (WorldGen_Leaf_0013(stage->primary_spawns) == 0))) {
        void *raw_area = &gWorkMem_0309;
        WorldGenAreaState *area = raw_area;
        area->ready_counter++;
        CoreObj_Leaf_0039(stage->header.state_stack, &stage->header.state_depth);
    }
}

s32 WorldGen_Step_0008(void *node) {
    WorldGenStageNode *stage = node;

    WorldGen_ProcessRangeSpawns(stage->primary_spawns);
    return 0;
}

void WorldGen_Step_0009(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenSpawnEntry *entry = chunk->spawn_entry;
    void *raw_stats = &kFloatConst_0270;
    WorldGenStats *stats = raw_stats;

    entry->state_flags &= (u16)~WORLDGEN_STATE_ACTIVE_BIT;
    entry->state_flags &= (u16)~WORLDGEN_STATE_DONE_BIT;
    stats->active_obj_count--;
    if (WorldGen_Leaf_0011(&entry->pos) == 0) {
        entry->state_flags |= WORLDGEN_STATE_SLEEP_BIT;
    }
    CoreObj_Step_0075(chunk);
}

s32 WorldGen_Leaf_0010(void *entry_ptr) {
    WorldGenSpawnEntry *entry = entry_ptr;
    void *raw_diff = &gWorkMem_0435;
    const s16 *diff_ptr = raw_diff;
    void *raw_mode = &gWorkMem_0432;
    const u32 *mode_ptr = raw_mode;
    u16 flags;

    if (entry->state_flags & WORLDGEN_STATE_BLOCKED_BIT) {
        return 0;
    }

    flags = entry->flags;
    if (flags & 0x7800U) {
        s16 slot = *diff_ptr;
        if ((slot >= 0) && (slot < 4) && !(flags & (0x0800U << slot))) {
            return 0;
        }
    }

    if (flags & 0x0700U) {
        u32 mode = *mode_ptr;
        if ((mode & 0x10U) && !(flags & 0x0100U)) {
            return 0;
        }
        if ((mode & 0x20U) && !(flags & 0x0200U)) {
            return 0;
        }
        if ((mode & 0x40U) && !(flags & 0x0400U)) {
            return 0;
        }
    }

    if ((flags & 0x0004U) && (entry->param_or_limit < entry->count_or_rot)) {
        return 0;
    }

    if (flags & 0x0020U) {
        s32 set = 0;
        if (entry->flag_id != 0) {
            set = CoreObj_Leaf_0106(&gWorkMem_0431, entry->flag_id);
        }
        if (set == 0) {
            return 0;
        }
        flags = entry->flags;
    }

    if (flags & 0x0080U) {
        s32 set = 0;
        if (entry->flag_id != 0) {
            set = CoreObj_Leaf_0106(&gWorkMem_0431, entry->flag_id);
        }
        if (set != 0) {
            return 0;
        }
        flags = entry->flags;
    }

    if ((flags & 0x0001U) && (entry->state_flags & 0x0001U)) {
        return 0;
    }

    if ((flags & 0x0008U) && (entry->condition_fn(entry) == 0)) {
        return 0;
    }

    if (entry->flags & 0x0002U) {
        u16 toggled = entry->state_flags ^ 0x0002U;
        entry->state_flags = toggled;
        if (!(toggled & 0x0002U)) {
            entry->state_flags = toggled | WORLDGEN_STATE_SLEEP_BIT;
            return 0;
        }
    }

    flags = entry->flags;
    if (flags & 0x0004U) {
        entry->count_or_rot++;
        flags = entry->flags;
    }
    if (flags & 0x0010U) {
        Bitset_SetBit(&gWorkMem_0431, entry->flag_id);
        flags = entry->flags;
    }
    if (flags & 0x0040U) {
        Bitset_ClearBit(&gWorkMem_0431, entry->flag_id);
    }

    return 1;
}

s32 WorldGen_Leaf_0011(void *pos_ptr) {
    const Vec3f *pos = pos_ptr;
    void *raw_stats = &kFloatConst_0270;
    const WorldGenStats *stats = raw_stats;
    void *raw_target = &gWorkMem_0478;
    const WorldGenTarget * const *target_ptr = raw_target;
    const WorldGenTarget *target = *target_ptr;
    s32 max_dist = (s32)stats->spawn_radius;
    s32 target_x = (s32)target->pos.x;
    s32 target_y = (s32)target->pos.y;
    s32 target_z = (s32)target->pos.z;
    s32 pos_x = (s32)pos->x;
    s32 pos_y = (s32)pos->y;
    s32 pos_z = (s32)pos->z;
    s32 dx;
    s32 dz;
    s32 dy;

    dx = pos_x - target_x;
    if (dx < 0) {
        dx = -dx;
    }
    if (max_dist < dx) {
        return 1;
    }

    dz = pos_z - target_z;
    if (dz < 0) {
        dz = -dz;
    }
    if (max_dist < dz) {
        return 1;
    }

    dy = pos_y - target_y;
    if (dy < 0) {
        dy = -dy;
    }
    if (max_dist < dy) {
        return 1;
    }

    return 0;
}

s32 WorldGen_Step_0012(void *pos_ptr) {
    return WorldGen_Leaf_0011(pos_ptr);
}

s32 WorldGen_Leaf_0013(void *spawns_ptr) {
    WorldGenSpawnEntry *entry = spawns_ptr;
    s32 all_done = 1;
    u16 flags;

    if (entry == NULL) {
        return CVL_INDEX_INVALID;
    }

    do {
        u16 state_flags = entry->state_flags;
        if ((state_flags & WORLDGEN_STATE_ACTIVE_BIT) && !(state_flags & WORLDGEN_STATE_DONE_BIT)) {
            all_done = 0;
        }
        flags = entry->flags;
        entry++;
    } while (!(flags & WORLDGEN_SPAWN_END_BIT));

    if (all_done != 1) {
        return 1;
    }
    return 0;
}

void *WorldGen_Leaf_0014(void *node) {
    WorldGenObjectHeader *hdr = node;

    WorldGen_InvokeNestedState(hdr, &gStaticData_1373, node);
    return NULL;
}

void *WorldGen_Step_0015(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenSpawnEntry *spawn_entry = chunk->spawn_entry;
    void *raw_pool = &gWorkMem_0319;
    void * const *pool_ptr = raw_pool;
    void *raw_stages = &gStaticData_1376;
    const WorldGenStageDesc *stage_descs = raw_stages;
    void *raw_stats = &kFloatConst_0270;
    WorldGenStats *stats = raw_stats;
    void *raw_rooms = &gStaticData_1420;
    const WorldGenRoomEntry * const *room_tables = raw_rooms;
    void *raw_total = &gWorkMem_0306;
    s32 *total_out = raw_total;
    WorldGenModelNode *fig;
    WorldGenSpawnEntry **chunk_spawns;
    s32 alloc_flags = 0x10;
    u16 spawn_flags;

    if (spawn_entry->spawn_flags & 0x0400U) {
        alloc_flags = 1;
    }

    fig = CoreObj_Math_0131(alloc_flags | 0x2000, *pool_ptr);
    chunk->header.figure = fig;
    fig->render_param = gGameState.state_field_2B14;
    fig->flags |= 0x0100U;
    fig->model_data = stage_descs[gGameState.stage_overlay_index].models[spawn_entry->spawn_flags & 0xFFU].model_data;

    spawn_flags = spawn_entry->spawn_flags;
    if (spawn_flags & 0x0400U) {
        void *handle;
        chunk->header.kind_id |= 0x1000U;
        handle = WorldGen_Step_0103(fig->model_data, fig->render_param);
        chunk->collision_handle = handle;
        fig->collision_handle = handle;
        spawn_flags = spawn_entry->spawn_flags;
    }
    if (spawn_flags & 0x0800U) {
        fig->flags |= 0x0800U;
    }

    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(u32));
    WorldGen_Leaf_0035(chunk, fig);

    fig->rot_z = 0;
    fig->rot_x = fig->rot_z;
    fig->rot_y = (s16)spawn_entry->count_or_rot;

    chunk_spawns = stage_descs[gGameState.stage_overlay_index].chunk_spawns;
    if (chunk_spawns != NULL) {
        WorldGenSpawnEntry *spawns = chunk_spawns[spawn_entry->param_or_limit];
        if (spawns != NULL) {
            chunk->spawns = spawns;
        }
    }

    if (chunk->spawns != NULL) {
        s32 count = WorldGen_ResetSpawnFlags(chunk->spawns);
        chunk->spawn_count += (u16)count;
        *total_out = stats->total_spawn_count + chunk->spawn_count;
    }

    stats->chunk_count++;
    chunk->active_flag = 0;
    chunk->prev_active_flag = 0;
    chunk->ready_flag = 0;
    if (room_tables[gGameState.stage_overlay_index][gGameState.state_field_28D2].room_id == spawn_entry->param_or_limit) {
        chunk->active_flag = 1;
    }

    CoreObj_Leaf_0039(chunk->header.state_stack, &chunk->header.state_depth);
    WorldGen_InvokeCurrentState(&chunk->header, &gStaticData_1373, chunk);
    return NULL;
}

void *WorldGen_Leaf_0016(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenModelNode *fig = chunk->header.figure;

    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(u32));

    if (chunk->prev_active_flag != chunk->active_flag) {
        CoreObj_Leaf_0047(chunk->header.state_stack, &chunk->header.state_depth, 0);
    }

    if (chunk->active_flag & 1U) {
        WorldGen_InvokeNestedState(&chunk->header, &gStaticData_1374, chunk);
    } else {
        WorldGen_InvokeNestedState(&chunk->header, &gStaticData_1375, chunk);
    }

    chunk->prev_active_flag = chunk->active_flag;
    return NULL;
}

s32 WorldGen_Step_0017(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenModelNode *fig = chunk->header.figure;

    fig->type_id |= WORLDGEN_STATE_ACTIVE_BIT;
    if (chunk->spawns != NULL) {
        WorldGenSpawnEntry *entry = chunk->spawns;
        u16 flags;
        do {
            flags = entry->flags;
            entry->state_flags &= (u16)~WORLDGEN_STATE_SLEEP_BIT;
            entry++;
        } while (!(flags & WORLDGEN_SPAWN_END_BIT));
    }

    WorldGen_Leaf_0039(chunk);
    chunk->ready_flag = 0;
    CoreObj_Leaf_0039(chunk->header.state_stack, &chunk->header.state_depth);
    return 0;
}

void *WorldGen_Leaf_0018(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenModelNode *fig = chunk->header.figure;
    void *raw_active = &gWorkMem_0308;
    void **active_ptr = raw_active;

    fig->type_id &= (u16)~WORLDGEN_STATE_ACTIVE_BIT;
    *active_ptr = chunk;
    CoreObj_Leaf_0039(chunk->header.state_stack, &chunk->header.state_depth);
    WorldGen_InvokeCurrentState(&chunk->header, &gStaticData_1374, chunk);
    return NULL;
}

s32 WorldGen_Step_0019(void *node) {
    WorldGenChunkNode *chunk = node;

    if (chunk->spawns != NULL) {
        WorldGen_ProcessChunkSpawns(chunk->spawns, chunk);
    }

    CoreObj_Leaf_0039(chunk->header.state_stack, &chunk->header.state_depth);
    return 0;
}

void WorldGen_Step_0020(void *node) {
    WorldGenChunkNode *chunk = node;

    if ((chunk->spawns == NULL) || (WorldGen_Leaf_0013(chunk->spawns) == 0)) {
        WorldGen_Leaf_0039(chunk);
        chunk->ready_flag = 1;
        CoreObj_Leaf_0039(chunk->header.state_stack, &chunk->header.state_depth);
    }
}

s32 WorldGen_Step_0021(void *node) {
    WorldGenChunkNode *chunk = node;

    if (chunk->spawns != NULL) {
        WorldGen_ProcessChunkSpawns(chunk->spawns, chunk);
    }
    return 0;
}

void WorldGen_Step_0022(void *node) {
    WorldGenChunkNode *chunk = node;
    WorldGenSpawnEntry *entry = chunk->spawn_entry;
    void *raw_stats = &kFloatConst_0270;
    WorldGenStats *stats = raw_stats;

    entry->state_flags &= (u16)~WORLDGEN_STATE_ACTIVE_BIT;
    entry->state_flags &= (u16)~WORLDGEN_STATE_DONE_BIT;
    stats->active_obj_count--;
    if (WorldGen_Leaf_0028(chunk->link_data) != 0) {
        entry->state_flags |= WORLDGEN_STATE_SLEEP_BIT;
    }
    entry->state_flags &= (u16)~WORLDGEN_STATE_HOLD_BIT;
    CoreObj_Step_0075(chunk);
}

s32 WorldGen_Leaf_0023(void *node) {
    WorldGenChunkNode *chunk = node;

    return chunk->ready_flag;
}

u16 WorldGen_Step_0024(void) {
    void *raw_active = &gWorkMem_0308;
    WorldGenChunkNode * const *active_ptr = raw_active;
    WorldGenChunkNode *chunk = *active_ptr;

    if ((chunk != NULL) && (WorldGen_Leaf_0028(chunk) != 0)) {
        return chunk->spawn_entry->param_or_limit;
    }
    return CVL_ID_NONE;
}

void *WorldGen_Step_0025(void) {
    void *raw_active = &gWorkMem_0308;
    WorldGenChunkNode * const *active_ptr = raw_active;
    WorldGenChunkNode *chunk = *active_ptr;

    if ((chunk != NULL) && (WorldGen_Leaf_0028(chunk) != 0)) {
        return chunk;
    }
    return NULL;
}

s32 WorldGen_Leaf_0026(void *node) {
    WorldGenChunkNode *chunk = node;

    chunk->active_flag |= 1U;
    return 0;
}
