/* Core object pool allocation, scene-tree linkage, traversal, and teardown. */

#include "game_api.h"
#include "core/object_tree_beta.h"

static void *obj_from_word(u32 raw_address) {
    size_t wide = raw_address;
    void *target = NULL;

    memcpy(&target, &wide, sizeof(target));
    return target;
}

static u32 obj_to_word(const void *target) {
    size_t wide = 0;

    memcpy(&wide, &target, sizeof(target));
    return (u32)wide;
}

static u32 obj_read_word_table(const u8 *table, size_t byte_offset) {
    u32 value = 0;

    memcpy(&value, table + byte_offset, sizeof(value));
    return value;
}

static CvlObjectCallback obj_callback_from_word(u32 raw_address) {
    size_t wide = raw_address;
    CvlObjectCallback fn = NULL;

    memcpy(&fn, &wide, sizeof(fn));
    return fn;
}

static void obj_inc_kind_count(s32 kind_index) {
    void *raw = gObjectKindCounts;
    u16 *counts = raw;

    counts[kind_index - 1]++;
}

void * CoreObj_Step_0052(s32 kind_id) {
    CvlBetaObjectNode *cur = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));
    CvlBetaObjectNode *end = obj_from_word(gArenaEndAddr);

    while (cur < end) {
        if (cur->kind_id == 0) {
            CvlBetaObjectNode *high_water = obj_from_word(gWorkMem_0001);

            CoreObj_Leaf_0010(cur, sizeof(*cur));
            cur->kind_id = (s16)kind_id;
            if (cur >= high_water) {
                gWorkMem_0001 = obj_to_word(cur + 1);
            }
            return cur;
        }
        cur++;
    }

    return NULL;
}

void CoreObj_Leaf_0053(void) {
    CvlBetaObjectNode *start = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));
    CvlBetaObjectNode *end = obj_from_word(gArenaEndAddr);
    CvlBetaObjectNode *high_water = end;
    CvlBetaObjectNode *cur = end - 1;

    while (cur >= start && cur->kind_id == 0) {
        high_water = cur;
        cur--;
    }

    gWorkMem_0001 = obj_to_word(high_water);
}

static CvlBetaObjectNode *obj_create_linked(void *parent, s32 kind_id, s32 append_to_tail) {
    CvlBetaObjectNode *parent_node = parent;
    CvlBetaObjectNode *node = CoreObj_Step_0052(kind_id);

    if (node != NULL) {
        s32 kind_index = kind_id & CVL_OBJ_KIND_MASK;

        if (obj_read_word_table(gStaticData_0016, (size_t)kind_index * 4) != 0) {
            if (Archive_Step_0032(obj_from_word(gObjectTreeRoot), node) == CVL_INDEX_INVALID) {
                return NULL;
            }
        }

        node->state_depth = CVL_INDEX_INVALID;
        if (parent_node != NULL) {
            node->parent = parent_node;
            if (append_to_tail != 0) {
                CvlBetaObjectNode *first_child = parent_node->first_child;

                if (first_child != NULL) {
                    CvlBetaObjectNode *tail = first_child;

                    while (tail->next_sibling != NULL) {
                        tail = tail->next_sibling;
                    }
                    tail->next_sibling = node;
                } else {
                    parent_node->first_child = node;
                }
            } else {
                node->next_sibling = parent_node->first_child;
                parent_node->first_child = node;
            }
        }
        node->callback = CoreObj_Step_0075;
        obj_inc_kind_count(kind_index);
    }

    return node;
}

void * CoreObj_Step_0054(void *parent, s32 kind_id) {
    return obj_create_linked(parent, kind_id, 0);
}

void * ObjectNode_CreateChild(void *parent, s32 kind_id) {
    return obj_create_linked(parent, kind_id, 1);
}

void * CoreObj_Leaf_0055(s32 kind_id, void *prev_node) {
    CvlBetaObjectNode *high_water = obj_from_word(gWorkMem_0001);
    CvlBetaObjectNode *cur = prev_node;
    s32 target_kind = kind_id & CVL_OBJ_KIND_MASK;

    cur++;
    while (cur < high_water) {
        if ((cur->kind_id & CVL_OBJ_KIND_MASK) == target_kind) {
            return cur;
        }
        cur++;
    }

    return NULL;
}

void * CoreObj_Step_0056(s32 kind_id) {
    CvlBetaObjectNode *start = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));

    return CoreObj_Leaf_0055(kind_id, start - 1);
}

void * CoreObj_Leaf_0057(s32 min_kind, s32 max_kind, s32 prev_node) {
    CvlBetaObjectNode *high_water = obj_from_word(gWorkMem_0001);
    CvlBetaObjectNode *cur = obj_from_word((u32)prev_node);
    s32 min_masked = min_kind & CVL_OBJ_KIND_MASK;
    s32 max_masked = max_kind & CVL_OBJ_KIND_MASK;

    cur++;
    while (cur < high_water) {
        s32 node_kind = cur->kind_id & CVL_OBJ_KIND_MASK;

        if (node_kind >= min_masked && node_kind <= max_masked) {
            return cur;
        }
        cur++;
    }

    return NULL;
}

void CoreObj_Step_0058(void) {
    CvlBetaObjectNode *start = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));

    (void)CoreObj_Leaf_0057(0, 0, (s32)obj_to_word(start - 1));
}

void * CoreObj_Leaf_0059(s32 mask, s32 prev_node) {
    CvlBetaObjectNode *high_water = obj_from_word(gWorkMem_0001);
    CvlBetaObjectNode *cur = obj_from_word((u32)prev_node);

    cur++;
    while (cur < high_water) {
        if ((cur->kind_id & mask) != 0) {
            return cur;
        }
        cur++;
    }

    return NULL;
}

void CoreObj_Step_0060(void) {
    CvlBetaObjectNode *start = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));

    (void)CoreObj_Leaf_0059(0, (s32)obj_to_word(start - 1));
}

s32 CoreObj_Leaf_0061(void *node, s16 kind_id) {
    CvlBetaObjectNode *obj = node;
    s32 node_kind = obj->kind_id & CVL_OBJ_KIND_MASK;

    return (node_kind >= kind_id) && (kind_id >= node_kind);
}

s32 CoreObj_Leaf_0062(void *node, s32 mask) {
    CvlBetaObjectNode *obj = node;

    return obj->kind_id & mask;
}

void CoreObj_Step_0063(void) {
    (void)CoreObj_Leaf_0049(obj_from_word(gWorkMem_0449), NULL, CoreObj_Leaf_0062, 0x1000);
}

void CoreObj_Step_0064(void *node) {
    (void)CoreObj_Leaf_0049(obj_from_word(gWorkMem_0449), node, CoreObj_Leaf_0062, 0x1000);
}

void * CoreObj_Step_0065(s32 kind_id) {
    CvlBetaObjectNode *start = obj_from_word(obj_read_word_table(gArenaStartAddr, 0));

    if ((kind_id & CVL_OBJ_FLAG_ARCHIVE) != 0) {
        s32 masked_kind = kind_id & CVL_OBJ_KIND_MASK;
        CvlBetaObjectNode *cur = CoreObj_Leaf_0055(masked_kind, start - 1);

        while (cur != NULL) {
            if ((cur->flags & CVL_OBJ_FLAG_ARCHIVE) == 0) {
                return cur;
            }
            cur = CoreObj_Leaf_0055(masked_kind, cur);
        }
        return NULL;
    }

    return CoreObj_Leaf_0055(kind_id, start - 1);
}

void * CoreObj_Step_0066(void *node, s32 alloc_kind, u32 alloc_size, s32 slot) {
    CvlBetaObjectNode *obj = node;
    u32 alloc_addr;

    obj->primary_alloc_mask |= (u16)(1U << slot);
    alloc_addr = CoreObj_Step_0018(alloc_kind, alloc_size);
    obj->alloc_slots[slot] = alloc_addr;
    return obj_from_word(alloc_addr);
}

void * CoreObj_Step_0067(void *node, s32 alloc_kind, u32 alloc_size, s32 slot) {
    CvlBetaObjectNode *obj = node;
    u32 alloc_addr;

    obj->primary_alloc_mask |= (u16)(1U << slot);
    alloc_addr = CoreObj_Step_0018(alloc_kind, alloc_size);
    obj->alloc_slots[slot] = alloc_addr;
    if (alloc_addr != 0) {
        CoreObj_Leaf_0010(obj_from_word(alloc_addr), alloc_size);
    }

    return obj_from_word(obj->alloc_slots[slot]);
}

void * CoreObj_Step_0068(void *node, u32 alloc_arg, s32 unused_arg, s32 slot) {
    CvlBetaObjectNode *obj = node;
    u32 alloc_addr;

    (void)unused_arg;
    obj->secondary_alloc_mask |= (u16)(1U << slot);
    alloc_addr = (u32)CoreObj_Step_0021(alloc_arg);
    obj->alloc_slots[slot] = alloc_addr;
    return obj_from_word(alloc_addr);
}

void CoreObj_Step_0069(void *node, s32 slot) {
    CvlBetaObjectNode *obj = node;
    u16 bit_mask = (u16)(1U << slot);

    if ((obj->primary_alloc_mask & bit_mask) != 0) {
        CoreObj_Leaf_0022(obj_from_word(obj->alloc_slots[slot]));
    }
    if ((obj->secondary_alloc_mask & bit_mask) != 0) {
        CoreObj_Leaf_0023(obj_from_word(obj->alloc_slots[slot]));
    }
}

void CoreObj_Step_0070(void *node) {
    CvlBetaObjectNode *obj = node;
    s16 kind = obj->kind_id;
    u32 fn_addr;
    CvlObjectCallback update_fn;

    if ((kind & CVL_OBJ_FLAG_ARCHIVE) != 0) {
        if ((obj->flags & CVL_OBJ_FLAG_ARCHIVE) == 0) {
            Archive_Step_0033(obj);
            fn_addr = obj_read_word_table(gStaticData_0008, (size_t)(obj->kind_id & CVL_OBJ_KIND_MASK) * 4);
            update_fn = obj_callback_from_word(fn_addr);
            update_fn(obj);
            Archive_Step_0034((s32)obj_to_word(obj));
        }
    } else if ((obj->flags & CVL_OBJ_FLAG_ARCHIVE) == 0) {
        fn_addr = obj_read_word_table(gStaticData_0008, (size_t)(kind & CVL_OBJ_KIND_MASK) * 4);
        update_fn = obj_callback_from_word(fn_addr);
        update_fn(obj);
    }
}

void CoreObj_Step_0071(void *root) {
    CvlBetaObjectNode *root_node = root;
    CvlBetaObjectNode *cur = root_node;

    while (cur != NULL) {
        if (cur->kind_id > 0) {
            CoreObj_Step_0070(cur);
        }

        if (cur->first_child != NULL) {
            cur = cur->first_child;
            continue;
        }

        while (cur != root_node && cur->next_sibling == NULL) {
            cur = cur->parent;
            if (cur == NULL) {
                return;
            }
        }

        if (cur == root_node) {
            return;
        }
        cur = cur->next_sibling;
    }
}

void CoreObj_Step_0072(void *root) {
    CvlSdkBinaryOp64 mul64 = __osSdkHelper_015;
    CvlSdkBinaryOp64 div64 = __osSdkHelper_011;
    u64 start_time = (u64)(u32)__osSdkHelper_145();
    u64 end_time;
    u64 elapsed;
    u64 scaled;

    CoreObj_Step_0071(root);
    end_time = (u64)(u32)__osSdkHelper_145();
    elapsed = end_time - start_time;
    scaled = (u64)(u32)mul64((u32)(elapsed >> 32), (u32)elapsed, 0U, 0x40U);
    (void)div64((u32)(scaled >> 32), (u32)scaled, 0U, 0xBB8U);
}

void CoreObj_Step_0073(void *node) {
    CvlBetaObjectNode *obj = node;
    CvlBetaObjectNode *parent = obj->parent;
    CvlBetaObjectNode *first_child;
    s32 i;

    obj->kind_id = (s16)((u16)obj->kind_id | CVL_OBJ_FLAG_DESTROYED);
    obj->flags |= CVL_OBJ_FLAG_DESTROYED;

    if (parent != NULL) {
        CvlBetaObjectNode *replacement = (obj->first_child != NULL) ? obj->first_child : obj->next_sibling;

        if (obj == parent->first_child) {
            parent->first_child = replacement;
        } else {
            CvlBetaObjectNode *prev = parent->first_child;

            while (prev->next_sibling != obj) {
                prev = prev->next_sibling;
            }
            prev->next_sibling = replacement;
        }
    }

    first_child = obj->first_child;
    if (first_child != NULL) {
        CvlBetaObjectNode *next = first_child->next_sibling;
        CvlBetaObjectNode *tail = first_child;

        if (next != NULL) {
            do {
                if (tail->parent != NULL) {
                    tail->parent = parent;
                    next = tail->next_sibling;
                }
                tail = next;
                next = next->next_sibling;
            } while (next != NULL);
        }
        tail->next_sibling = obj->next_sibling;
    }

    for (i = 0; i < CVL_OBJ_FIGURE_SLOTS; i++) {
        if (CoreObj_Leaf_0114(obj_to_word(obj->figures[i])) != 0) {
            CvlFigureNode *fig = obj->figures[i];

            if ((s16)fig->type_id != (s16)CVL_OBJ_FLAG_DESTROYED) {
                if (fig->type_id != 0) {
                    CoreObj_Step_0117(fig, 0);
                }
                obj->figures[i] = NULL;
            }
        }
    }

    CoreObj_Step_0077(
        obj_from_word(gWorkMem_0002),
        obj_to_word(obj),
        obj_from_word((u32)(s32)(s16)gWorkMem_0397)
    );
}

void CoreObj_Leaf_0074(void *node) {
    CvlBetaObjectNode *obj = node;
    CvlBetaObjectNode *first_child = obj->first_child;

    if (first_child != NULL) {
        CvlBetaObjectNode *cur;

        first_child->callback(first_child);
        cur = first_child->next_sibling;
        while (cur != NULL) {
            CvlBetaObjectNode *next = cur->next_sibling;

            cur->callback(cur);
            cur = next;
        }
    }
}

void CoreObj_Step_0075(void *node) {
    CoreObj_Leaf_0074(node);
    CoreObj_Step_0073(node);
}

void CoreObj_Leaf_0076(s32 unused) {
    (void)unused;
}
