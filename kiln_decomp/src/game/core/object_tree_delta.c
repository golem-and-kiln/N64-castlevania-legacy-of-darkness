/* Scene-graph object tree pool management, bitset allocators, and fixed-point atan2 utilities. */

#include "game_api.h"
#include "core/object_tree_delta.h"

#define DELTA_OBJ_NODE_STRIDE 0xB8U
#define DELTA_WORK_BLOCK_SHIFT 6
#define DELTA_WORK_BLOCK_ALIGN 0x3FU
#define DELTA_POOL_HEADER_PAD 0x48U
#define DELTA_ENTRY_STRIDE 0x18U
#define DELTA_ATAN_CLAMP_INDEX 0x1FFU
#define DELTA_ATAN_TABLE_SIZE 0x200U
#define DELTA_ABS_SHIFT_LIMIT 0x800001U

static inline void *addr_to_ptr(u32 addr) {
    void *ptr = NULL;
    memcpy(&ptr, &addr, sizeof(addr));
    return ptr;
}

static inline u32 ptr_to_addr(const void *ptr) {
    u32 addr = 0;
    memcpy(&addr, &ptr, sizeof(addr));
    return addr;
}

static inline s16 read_s16_global(void *global_ptr) {
    s16 *typed_ptr = global_ptr;
    return *typed_ptr;
}

static inline u16 read_u16_global(void *global_ptr) {
    u16 *typed_ptr = global_ptr;
    return *typed_ptr;
}

static inline void write_s16_global(void *global_ptr, s16 value) {
    s16 *typed_ptr = global_ptr;
    *typed_ptr = value;
}

/* Unlinks a scene-graph node, promotes its children, releases resources, and clears its slot. */
static void release_object_node(CvlDeltaObjNode *node, s32 release_tag) {
    CvlDeltaObjNode *parent = node->parent;
    CvlDeltaObjNode *first_child = node->first_child;
    void *work_mgr = addr_to_ptr(gWorkMem_0002);
    void *tag_arg = addr_to_ptr((u32)release_tag);

    if (parent != NULL) {
        CvlDeltaObjNode *parent_child = parent->first_child;

        if (node == parent_child) {
            if (first_child != NULL) {
                parent->first_child = first_child;
            } else {
                parent->first_child = node->next_sibling;
            }
        } else {
            CvlDeltaObjNode *prev = parent_child;
            CvlDeltaObjNode *it = parent_child->next_sibling;

            while (node != it) {
                prev = it;
                it = it->next_sibling;
            }
            if (first_child != NULL) {
                prev->next_sibling = first_child;
            } else {
                prev->next_sibling = node->next_sibling;
            }
        }
    }

    if (node->first_child != NULL) {
        CvlDeltaObjNode *child_it = node->first_child;

        while (child_it->next_sibling != NULL) {
            child_it->parent = parent;
            if (child_it->owner_link != NULL) {
                child_it->owner_link = parent;
            }
            child_it = child_it->next_sibling;
        }
        child_it->next_sibling = node->next_sibling;
    }

    if ((node->kind_id & 0xC0U) == 0) {
        if ((node->anim_handle & CVL_FLAG_HIGH_BIT32) != 0) {
            CoreObj_Step_0077(work_mgr, node->anim_handle, tag_arg);
        }
        if ((node->model_handle & CVL_FLAG_HIGH_BIT32) != 0) {
            CoreObj_Step_0077(work_mgr, node->model_handle, tag_arg);
        }
        if ((node->aux_handle & CVL_FLAG_HIGH_BIT32) != 0) {
            CoreObj_Step_0077(work_mgr, node->aux_handle, tag_arg);
        }
    }

    if (node->work_block_a != NULL) {
        CoreObj_Step_0077(work_mgr, ptr_to_addr(node->work_block_a), tag_arg);
        if (node->work_block_a != node->work_block_b) {
            CoreObj_Step_0077(work_mgr, ptr_to_addr(node->work_block_b), tag_arg);
        }
        if (node->work_block_a != node->work_block_c) {
            CoreObj_Step_0077(work_mgr, ptr_to_addr(node->work_block_c), tag_arg);
        }
    }

    if ((node->flags & 0x10U) != 0) {
        *(node->owner_ref) = 0;
    }

    node->kind_id = 0;
    node->flags = 0;
}

void CoreObj_Step_0103(void) {
    __osSdkHelper_152(NULL, NULL, NULL);
}

void CoreObj_Step_0104(void) {
    __osSdkHelper_122();
}

void CoreObj_Math_0105(void) {
    s32 (*raw_fn)() = __osSdkHelper_142;
    void (*fn)(s32, s32, s32, s32, f32, f32, f32, f32) = NULL;

    memcpy(&fn, &raw_fn, sizeof(fn));
    fn(0, 0, 0, 0, 0.0f, 0.0f, 0.0f, 0.0f);
}

s32 CoreObj_Leaf_0106(void *bitset, s32 bit_index) {
    u32 *words = bitset;
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (bit_index & 0x1F);

    return (s32)(words[bit_index >> 5] & mask);
}

void Bitset_SetBit(void *bitset, s32 bit_index) {
    u32 *words = bitset;
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (bit_index & 0x1F);

    words[bit_index >> 5] |= mask;
}

void Bitset_ClearBit(void *bitset, s32 bit_index) {
    u32 *words = bitset;
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (bit_index & 0x1F);

    words[bit_index >> 5] &= ~mask;
}

void CoreObj_Leaf_0107(s32 bitset_addr, s32 bit_index) {
    u32 *words = addr_to_ptr((u32)bitset_addr);
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (bit_index & 0x1F);

    words[bit_index >> 5] ^= mask;
}

s32 CoreObj_Leaf_0108(void *bitset, s32 start_bit, s32 end_bit) {
    u32 *words = bitset;
    s32 bit_index = start_bit;
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (start_bit & 0x1F);
    u32 *word_ptr;
    u32 word;

    if (start_bit >= end_bit) {
        return -1;
    }

    word_ptr = &words[start_bit >> 5];
    word = *word_ptr;

    while (bit_index < end_bit) {
        while ((word & mask) != 0) {
            mask >>= 1;
            bit_index++;
        }
        if (mask != 0) {
            return bit_index;
        }
        word_ptr++;
        word = *word_ptr;
        mask = CVL_FLAG_HIGH_BIT32;
        while (word == 0xFFFFFFFFU && bit_index < end_bit) {
            bit_index += 32;
            word_ptr++;
            word = *word_ptr;
        }
    }

    return -1;
}

s32 CoreObj_Leaf_0109(s32 bitset_addr, s32 start_bit, s32 end_bit) {
    u32 *words = addr_to_ptr((u32)bitset_addr);
    s32 bit_index = start_bit;
    s32 word_idx = start_bit >> 5;
    u32 mask = CVL_FLAG_HIGH_BIT32 >> (start_bit & 0x1F);
    u32 word;

    if (start_bit >= end_bit) {
        return -1;
    }

    while (bit_index < end_bit) {
        if (mask != 0) {
            word = words[word_idx];
            while (mask != 0 && (word & mask) == 0) {
                mask >>= 1;
                bit_index++;
            }
        }
        word_idx++;
        if (mask != 0) {
            return bit_index;
        }
        word = words[word_idx];
        mask = CVL_FLAG_HIGH_BIT32;
        while (word == 0 && bit_index < end_bit) {
            bit_index += 32;
            word_idx++;
            word = words[word_idx];
        }
    }

    return -1;
}

s32 CoreObj_Leaf_0110(s32 x, s32 y) {
    void *table_raw = gStaticData_0010;
    const u16 *atan_table = table_raw;
    u32 abs_y = (y < 0) ? (0U - (u32)y) : (u32)y;
    u32 abs_x = (x < 0) ? (0U - (u32)x) : (u32)x;
    u16 base_angle = 0;
    s32 result;

    while (abs_y >= DELTA_ABS_SHIFT_LIMIT || abs_x >= DELTA_ABS_SHIFT_LIMIT) {
        abs_y >>= 1;
        abs_x >>= 1;
    }

    if (abs_x < abs_y) {
        u32 ratio_idx;

        if (y == 0) {
            return 0;
        }
        ratio_idx = (abs_x << 9) / abs_y;
        if (ratio_idx >= DELTA_ATAN_TABLE_SIZE) {
            ratio_idx = DELTA_ATAN_CLAMP_INDEX;
        }
        base_angle = atan_table[ratio_idx];
    } else if (abs_y < abs_x) {
        u32 ratio_idx;

        if (x == 0) {
            return 0;
        }
        ratio_idx = (abs_y << 9) / abs_x;
        if (ratio_idx >= DELTA_ATAN_TABLE_SIZE) {
            ratio_idx = DELTA_ATAN_CLAMP_INDEX;
        }
        base_angle = (u16)(0x4000U - atan_table[ratio_idx]);
    } else {
        base_angle = 0x2000U;
    }

    if (y < 0 && x >= 0) {
        result = 0x8000 - (s32)base_angle;
    } else if (y < 0 && x < 0) {
        result = (s32)base_angle + 0x8000;
    } else if (y >= 0 && x < 0) {
        result = 0x10000 - (s32)base_angle;
    } else {
        result = (s32)base_angle;
    }

    return result;
}

s16 CoreObj_Math_0111(f32 x, f32 y) {
    f32 scale = 0.0f;

    memcpy(&scale, &gStaticData_0539, sizeof(scale));
    return (s16)CoreObj_Leaf_0110((s32)(x * scale), (s32)(y * scale));
}

s16 CoreObj_Math_0112(f32 x, f32 y) {
    f32 scale = 0.0f;

    memcpy(&scale, &gStaticData_0540, sizeof(scale));
    return (s16)CoreObj_Leaf_0110((s32)(x * scale), (s32)(y * scale));
}

s32 CoreObj_Step_0113(s32 max_nodes, s32 max_blocks, s32 max_entries) {
    s32 bitset_words = (max_blocks + 31) / 32;
    u32 alloc_size = (u32)(max_nodes * (s32)DELTA_OBJ_NODE_STRIDE) +
                     (u32)(bitset_words * 4) +
                     ((u32)max_blocks << DELTA_WORK_BLOCK_SHIFT) +
                     (u32)(max_entries * (s32)DELTA_ENTRY_STRIDE) +
                     DELTA_POOL_HEADER_PAD;
    u32 pool_base = CoreObj_Step_0018(0, alloc_size);
    void *end_raw = gWorkMem_0004;
    u32 *end_ptr = end_raw;
    void *count_raw = gWorkMem_0005;
    s32 *count_ptr = count_raw;
    u32 node_pool_end;
    u32 *sentinel_ptr;
    u32 bitset_base;
    u32 blocks_raw;
    u32 blocks_aligned;
    u32 blocks_end;

    gWorkMem_0003 = pool_base;
    if (pool_base == 0) {
        return 0;
    }

    node_pool_end = pool_base + (u32)(max_nodes * (s32)DELTA_OBJ_NODE_STRIDE);
    *end_ptr = node_pool_end;
    gWorkMem_0007 = node_pool_end;
    *count_ptr = max_nodes;
    sentinel_ptr = addr_to_ptr(node_pool_end);
    *sentinel_ptr = 0;

    bitset_base = gWorkMem_0007 + 4U;
    gWorkMem_0008 = bitset_base;
    blocks_raw = bitset_base + (u32)(bitset_words * 4);
    gWorkMem_0009 = blocks_raw;
    blocks_aligned = (blocks_raw + DELTA_WORK_BLOCK_ALIGN) & ~DELTA_WORK_BLOCK_ALIGN;
    gWorkMem_0009 = blocks_aligned;

    blocks_end = blocks_aligned + ((u32)max_blocks << DELTA_WORK_BLOCK_SHIFT);
    gWorkMem_0011 = (u32)max_blocks;
    gWorkMem_0010 = blocks_end;
    gWorkMem_0012 = blocks_end;
    sentinel_ptr = addr_to_ptr(blocks_end);
    *sentinel_ptr = 0;

    gWorkMem_0013 = gWorkMem_0012 + 4U;
    gWorkMem_0015 = (u32)max_entries;
    gWorkMem_0014 = gWorkMem_0013 + (u32)(max_entries * (s32)DELTA_ENTRY_STRIDE);

    CoreObj_Leaf_0118();
    return *count_ptr;
}

s32 CoreObj_Leaf_0114(u32 addr) {
    void *end_raw = gWorkMem_0004;
    u32 *end_ptr = end_raw;

    if (addr < gWorkMem_0003) {
        return 0;
    }
    return addr < *end_ptr;
}

void CoreObj_Leaf_0115(void *root, void *callback, s32 ctx_a, s32 ctx_b) {
    CvlDeltaObjNode *root_node = root;
    CvlDeltaObjNode *cur = root;
    void (*visit)(void *, s32, s32) = NULL;

    memcpy(&visit, &callback, sizeof(visit));

    for (;;) {
        CvlDeltaObjNode *child;
        CvlDeltaObjNode *next;
        CvlDeltaObjNode *parent;

        visit(cur, ctx_a, ctx_b);
        child = cur->first_child;
        while (child != NULL) {
            visit(child, ctx_a, ctx_b);
            cur = child;
            child = cur->first_child;
        }
        if (cur == root_node) {
            break;
        }
        next = cur->next_sibling;
        if (next != NULL) {
            cur = next;
            continue;
        }
        parent = cur->parent;
        while (parent != NULL && parent != root_node) {
            cur = parent;
            next = parent->next_sibling;
            if (next != NULL) {
                break;
            }
            parent = cur->parent;
        }
        if (parent == NULL || parent == root_node) {
            break;
        }
        cur = next;
    }
}

void CoreObj_Step_0116(void *node_ptr) {
    CvlDeltaObjNode *cur = node_ptr;
    s16 release_tag = read_s16_global(&gWorkMem_0397);

    if (cur == NULL) {
        return;
    }

    do {
        u16 filter;

        if (cur->first_child != NULL) {
            CoreObj_Step_0116(cur->first_child);
        }

        filter = read_u16_global(&gWorkMem_0418);
        if (filter == 0 || (filter & cur->flags) != 0) {
            release_object_node(cur, release_tag);
        }

        cur = cur->next_sibling;
    } while (cur != NULL);
}

void CoreObj_Step_0117(void *node_ptr, u16 mask) {
    CvlDeltaObjNode *node = node_ptr;
    s32 release_tag = gGameState.state_field_0024;

    gGameState.state_field_0128 = (s16)mask;

    if (node->first_child != NULL) {
        CoreObj_Step_0116(node->first_child);
    }

    if (mask == 0 || (node->flags & mask) != 0) {
        release_object_node(node, release_tag);
    }
}

void CoreObj_Leaf_0118(void) {
    void *end_raw = gWorkMem_0004;
    u32 *end_ptr = end_raw;
    u32 addr;
    u32 *bitset;
    s32 i;

    write_s16_global(&gWorkMem_0412, 0);

    for (addr = gWorkMem_0003; addr < *end_ptr; addr += DELTA_OBJ_NODE_STRIDE) {
        u32 *slot_header = addr_to_ptr(addr);
        *slot_header = 0;
    }

    gWorkMem_0006 = gWorkMem_0003;

    bitset = addr_to_ptr(gWorkMem_0008);
    for (i = 0; i < ((s32)gWorkMem_0011 + 31) / 32; i++) {
        bitset[i] = 0;
    }
}

s32 CoreObj_Leaf_0119(u32 addr) {
    if (addr < gWorkMem_0009) {
        return 0;
    }
    return addr < gWorkMem_0010;
}

void * CoreObj_Step_0120(void *hint) {
    u32 start_addr = (hint == NULL) ? gWorkMem_0009 : ptr_to_addr(hint);
    s32 start_bit = (s32)(start_addr - gWorkMem_0009) >> DELTA_WORK_BLOCK_SHIFT;
    s32 bit_index = CoreObj_Leaf_0108(addr_to_ptr(gWorkMem_0008), start_bit, (s32)gWorkMem_0011);

    if (bit_index < 0) {
        return NULL;
    }

    Bitset_SetBit(addr_to_ptr(gWorkMem_0008), bit_index);
    return addr_to_ptr(gWorkMem_0009 + ((u32)bit_index << DELTA_WORK_BLOCK_SHIFT));
}

void CoreObj_Step_0121(s32 block_addr) {
    if (CoreObj_Leaf_0119((u32)block_addr) != 0) {
        s32 bit_index = (s32)((u32)block_addr - gWorkMem_0009) >> DELTA_WORK_BLOCK_SHIFT;
        Bitset_ClearBit(addr_to_ptr(gWorkMem_0008), bit_index);
    }
}

void * CoreObj_Step_0122(s32 obj_type) {
    void *block_a = NULL;
    void *block_b = NULL;
    void *block_c = NULL;
    void *end_raw = gWorkMem_0004;
    u32 *end_ptr = end_raw;
    u32 addr;

    if ((obj_type & 0x10DF) != 0) {
        block_a = CoreObj_Step_0120(NULL);
        block_c = block_a;
        if ((obj_type & 0x2000) != 0) {
            block_b = block_a;
        } else {
            block_b = CoreObj_Step_0120(block_a);
            if (read_s16_global(&gWorkMem_0397) >= 3) {
                block_c = CoreObj_Step_0120(block_b);
            }
        }

        if (block_a == NULL || block_b == NULL || (read_s16_global(&gWorkMem_0397) >= 3 && block_c == NULL)) {
            if (block_a != NULL) {
                CoreObj_Step_0121((s32)ptr_to_addr(block_a));
            }
            if (block_b != NULL) {
                CoreObj_Step_0121((s32)ptr_to_addr(block_b));
            }
            if (block_c != NULL) {
                CoreObj_Step_0121((s32)ptr_to_addr(block_c));
            }
            return NULL;
        }
    }

    for (addr = gWorkMem_0003; addr < *end_ptr; addr += DELTA_OBJ_NODE_STRIDE) {
        CvlDeltaObjNode *node = addr_to_ptr(addr);

        if ((s16)node->kind_id == 0) {
            CoreObj_Leaf_0010(node, DELTA_OBJ_NODE_STRIDE);
            node->kind_id = (u16)obj_type;
            if ((obj_type & 0x2000) != 0) {
                node->flags |= 0x4000U;
            }
            if (addr >= gWorkMem_0006) {
                gWorkMem_0006 = addr + DELTA_OBJ_NODE_STRIDE;
            }
            node->work_block_a = block_a;
            node->work_block_b = block_b;
            node->work_block_c = block_c;
            return node;
        }
    }

    return NULL;
}

void CoreObj_Leaf_0123(void *node_ptr, s32 table_idx) {
    CvlDeltaObjNode *node = node_ptr;
    void *table_raw = gStaticData_0011;
    CvlDeltaFigureEntry *entries = table_raw;
    CvlDeltaFigureEntry *entry = &entries[table_idx];
    u32 *palette_table = addr_to_ptr(entry->palette_table_addr);

    node->flags |= 0x8000U;
    node->anim_handle = entry->anim_table_addr + (u32)(gGameState.state_field_0034 * 0x10);
    if ((node->kind_id & 0x40U) != 0) {
        node->model_handle = entry->dynamic_model_addr + (u32)(gGameState.state_field_0034 * 0x1C);
    } else {
        node->model_handle = entry->static_model_addr;
    }
    node->slot_index = (s32)palette_table[gGameState.state_field_0034];
}

void * CoreObj_Step_0124(s32 obj_type, s32 child_slot) {
    void *node = CoreObj_Step_0122(obj_type);

    if (node != NULL) {
        CoreObj_Leaf_0123(node, child_slot);
    }
    return node;
}

void * CoreObj_Step_0125(void) {
    CvlDeltaObjNode *node = CoreObj_Step_0122(0);

    if (node != NULL) {
        s32 model_alloc;

        node->flags |= 0x6000U;
        node->slot_index = -1;
        model_alloc = CoreObj_Step_0021(0);
        node->model_handle = (u32)model_alloc;
        if (model_alloc == 0) {
            node->kind_id = 0;
            return NULL;
        }
    }
    return node;
}

void * CoreObj_Leaf_0126(void *node_ptr, void *sibling_ptr) {
    CvlDeltaObjNode *node = node_ptr;
    CvlDeltaObjNode *sibling = sibling_ptr;

    node->flags |= 0x1000U;
    if (sibling != NULL) {
        CvlDeltaObjNode *tail = sibling;

        node->parent = sibling->parent;
        while (tail->next_sibling != NULL) {
            tail = tail->next_sibling;
        }
        tail->next_sibling = node;
    }
    return node;
}
