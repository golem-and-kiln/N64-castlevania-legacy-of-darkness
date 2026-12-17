/* Stage spawn record table management, ID lookup, and tracked pointer list pool. */

#include "game_api.h"
#include "world/stage_generator_delta.h"

void *WorldGen_Leaf_0105(s16 index) {
    void *table_raw = &gWorkMem_0315;
    WorldGenRecord *records = table_raw;
    void *count_raw = &gWorkMem_0316;
    const s16 *record_count = count_raw;

    if (*record_count < index) {
        return NULL;
    }
    return &records[index];
}

s32 WorldGen_Leaf_0106(void *target, s32 context_id, s32 kind) {
    void *table_raw = &gWorkMem_0315;
    const WorldGenRecord *records = table_raw;
    void *count_raw = &gWorkMem_0316;
    const s16 *record_count = count_raw;
    s32 target_id = 0;
    s32 i;

    memcpy(&target_id, &target, sizeof(target_id));

    for (i = 0; i < *record_count; i++) {
        if (records[i].entry_id == target_id &&
            records[i].context_id == context_id &&
            (kind == 0 || kind == records[i].kind)) {
            return i;
        }
    }
    return -1;
}

void *WorldGen_Leaf_0107(u16 kind) {
    void *table_raw = &gWorkMem_0315;
    WorldGenRecord *records = table_raw;
    s32 i;

    for (i = 0; i < WORLDGEN_RECORD_CAPACITY; i++) {
        if (records[i].kind == 0) {
            records[i].kind = kind;
            records[i].state = 0;
            return &records[i];
        }
    }
    return NULL;
}

s32 WorldGen_Step_0108(void *spawn_table, s32 context_id) {
    WorldGenSpawnDesc *entries = spawn_table;
    WorldGenSpawnDesc *entry = &entries[1];
    void *count_raw = &gWorkMem_0316;
    s16 *record_count = count_raw;
    u16 kind = 2;
    s32 entry_id = entry->id;

    do {
        if (entry_id == WORLDGEN_SPAWN_KIND_1) {
            kind = 1;
        } else if (entry_id == WORLDGEN_SPAWN_KIND_4) {
            kind = 4;
        } else {
            WorldGenRecord *rec = WorldGen_Leaf_0107(kind);

            rec->state = 0;
            rec->flags = 0;
            rec->context_id = context_id;
            rec->entry_id = entry->id;
            rec->pos_x = entry->x;
            rec->pos_y = entry->y;
            rec->pos_z = entry->z;
            (*record_count)++;

            if (kind == 1) {
                rec->lookup_index = WorldGen_Leaf_0121(entry->id);
            }
        }
        entry++;
        entry_id = entry->id;
    } while (entry_id != WORLDGEN_SPAWN_END);

    return WORLDGEN_SPAWN_END;
}

void WorldGen_Step_0109(void *spawn_list, s32 context_id) {
    WorldGenSpawnDesc *entry = spawn_list;
    void *count_raw = &gWorkMem_0316;
    s16 *record_count = count_raw;

    do {
        WorldGenRecord *rec = WorldGen_Leaf_0107(8);

        rec->state = 0;
        rec->flags = 0;
        rec->context_id = context_id;
        rec->entry_id = entry->id;
        rec->pos_x = entry->x;
        rec->pos_y = entry->y;
        rec->pos_z = entry->z;
        (*record_count)++;
        entry++;
    } while (entry->id != 0);
}

void WorldGen_Leaf_0110(s32 param_a, s32 param_b) {
    (void)param_a;
    (void)param_b;
}

void WorldGen_Leaf_0111(s32 param) {
    (void)param;
}

void WorldGen_Leaf_0112(void) {
}

void WorldGen_Leaf_0113(s32 param_a, s32 param_b, s32 param_c) {
    (void)param_a;
    (void)param_b;
    (void)param_c;
}

void WorldGen_Leaf_0114(void) {
}

void WorldGen_Leaf_0115(void) {
}

void WorldGen_Leaf_0116(void) {
}

void WorldGen_Leaf_0117(void) {
}

void WorldGen_Leaf_0118(void) {
}

void WorldGen_Leaf_0119(void) {
}

void WorldGen_Leaf_0120(s32 param) {
    (void)param;
}

s16 WorldGen_Leaf_0121(s32 target_id) {
    void *stage_raw = &gWorkMem_0445;
    const s16 *stage_index = stage_raw;
    void *table_raw = &gStaticData_1390;
    const WorldGenStageLookupEntry *table = table_raw;
    const WorldGenStageLookupEntry *stage_entry = &table[*stage_index];
    u32 count;
    u32 i;

    if (stage_entry->ids == NULL || stage_entry->count == NULL) {
        return 0;
    }

    count = *stage_entry->count;
    for (i = 0; i < count; i++) {
        if (stage_entry->ids[i] == target_id) {
            return (s16)(i + 1);
        }
    }
    return 0;
}

void WorldGen_Step_0122(void) {
    void *head_raw = &gWorkMem_0318;
    WorldGenListNode **list_head = head_raw;

    CoreObj_Leaf_0010(&gWorkMem_0317, WORLDGEN_LIST_POOL_BYTES);
    *list_head = NULL;
}

s32 WorldGen_Step_0123(void *data) {
    void *head_raw = &gWorkMem_0318;
    WorldGenListNode **list_head = head_raw;
    WorldGenListNode *node = WorldGen_Leaf_0124();

    if (node == NULL) {
        return 1;
    }

    if (*list_head == NULL) {
        node->data = data;
        *list_head = node;
    } else {
        WorldGenListNode *tail = *list_head;

        while (tail->next != NULL) {
            tail = tail->next;
        }
        node->data = data;
        tail->next = node;
    }
    return 0;
}

void *WorldGen_Leaf_0124(void) {
    void *pool_raw = &gWorkMem_0317;
    WorldGenListNode *pool = pool_raw;
    s32 i;

    for (i = 0; i < WORLDGEN_LIST_CAPACITY; i++) {
        if (pool[i].data == NULL) {
            return &pool[i];
        }
    }
    return NULL;
}

s32 WorldGen_Leaf_0125(void *data) {
    void *head_raw = &gWorkMem_0318;
    WorldGenListNode **list_head = head_raw;
    WorldGenListNode *prev = NULL;
    WorldGenListNode *cur;

    if (data == NULL) {
        return 1;
    }

    cur = *list_head;
    while (cur != NULL) {
        if (cur->data == data) {
            if (prev == NULL) {
                *list_head = cur->next;
            } else {
                prev->next = cur->next;
            }
            cur->data = NULL;
            cur->next = NULL;
            return 0;
        }
        prev = cur;
        cur = cur->next;
    }
    return 1;
}

void *WorldGen_Leaf_0126(s32 target_id) {
    void *head_raw = &gWorkMem_0318;
    WorldGenListNode **list_head = head_raw;
    WorldGenListNode *cur = *list_head;

    while (cur != NULL) {
        s32 node_id = 0;

        memcpy(&node_id, &cur->data, sizeof(node_id));
        if (target_id == node_id) {
            return cur;
        }
        cur = cur->next;
    }
    return NULL;
}
