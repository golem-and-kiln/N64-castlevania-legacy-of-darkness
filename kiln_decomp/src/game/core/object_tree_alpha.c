/*
 * Core object linked-list helpers, count-table mutators, object arena
 * initialization/bounds checks, and pre-order tree search/teardown.
 */
#include "game_api.h"
#include "core/object_tree_alpha.h"

#define CORE_OBJ_STRIDE_BYTES 0x74U
#define CORE_OBJ_KIND_MASK    0x7FF
#define CORE_OBJ_SLOT_COUNT   16
#define CORE_OBJ_CLEAR_COUNT  4

static void core_zero_u16_tail(u16 *start, u16 *end) {
    u16 *cur;

    for (cur = start; cur < end; cur++) {
        *cur = 0;
    }
}

void CoreObj_Step_0027(void *head_ptr_arg, void *item_arg) {
    CoreValueNode **head_ptr = head_ptr_arg;
    CoreValueNode *node = CoreObj_Leaf_0025(item_arg);
    CoreValueNode *cur;

    if (node != NULL) {
        cur = *head_ptr;
        if (cur != NULL) {
            while (cur->next != NULL) {
                cur = cur->next;
            }
            cur->next = node;
        } else {
            *head_ptr = node;
        }
    }
}

s32 CoreObj_Leaf_0028(void *head_ptr_arg) {
    CoreValueNode **head_ptr = head_ptr_arg;
    CoreValueNode *head = *head_ptr;
    s32 value;

    if (head == NULL) {
        return 0;
    }

    value = head->value;
    head->value = 0;
    *head_ptr = head->next;
    return value;
}

void * CoreObj_Leaf_0029(void *head_ptr_arg) {
    CoreValueNode **head_ptr = head_ptr_arg;
    CoreValueNode *head = *head_ptr;
    CoreValueNode *tail;
    CoreValueNode **tail_next_ptr;
    CoreValueNode *next;

    if (head == NULL) {
        return NULL;
    }

    next = head->next;
    tail_next_ptr = head_ptr;
    tail = head;
    while (next != NULL) {
        tail = next;
        tail_next_ptr = &next->next;
        next = next->next;
    }

    tail->value = 0;
    *tail_next_ptr = NULL;
    return head;
}

s32 CoreObj_Leaf_0030(void *head_ptr_arg, s32 target) {
    CoreValueNode **head_ptr = head_ptr_arg;
    CoreValueNode *cur = *head_ptr;

    while (cur != NULL) {
        if (target == cur->value) {
            return 1;
        }
        cur = cur->next;
    }
    return 0;
}

s32 CoreObj_Leaf_0031(void *head_ptr_arg, s32 target) {
    CoreValueNode **head_ptr = head_ptr_arg;
    CoreValueNode **prev_next = head_ptr;
    CoreValueNode *cur = *head_ptr;

    while (cur != NULL) {
        if (target == cur->value) {
            *prev_next = cur->next;
            cur->value = 0;
            return 1;
        }
        prev_next = &cur->next;
        cur = cur->next;
    }
    return 0;
}

void CoreObj_Leaf_0032(void *head_arg, void *node_arg) {
    CvlDoublyLinkedNode *head = head_arg;
    CvlDoublyLinkedNode *node = node_arg;
    CvlDoublyLinkedNode *prev = head->prev;

    node->prev = prev;
    prev->next = node;
    head->prev = node;
    node->next = head;
}

void CoreObj_Leaf_0033(void *head_slot_arg, void *node_arg) {
    CvlDoublyLinkedNode **head_slot = head_slot_arg;
    CvlDoublyLinkedNode *node = node_arg;

    node->prev = head_slot_arg;
    *head_slot = node;
    node->next = node;
    if (node != NULL) {
        node->prev = node;
    }
}

void CoreObj_Leaf_0034(void *head_arg, void *node_arg) {
    CvlDoublyLinkedNode *head = head_arg;
    CvlDoublyLinkedNode *node = node_arg;
    CvlDoublyLinkedNode *tail = node;
    CvlDoublyLinkedNode *prev;

    if (node != NULL) {
        while (tail->next != NULL) {
            tail = tail->next;
        }
        prev = head->prev;
        node->prev = prev;
        prev->next = node;
        head->prev = tail;
        tail->next = head;
    }
}

void CoreObj_Leaf_0035(void *head_slot_arg, void *node_arg) {
    CvlDoublyLinkedNode **head_slot = head_slot_arg;
    CvlDoublyLinkedNode *node = node_arg;

    node->prev = head_slot_arg;
    *head_slot = node;
    if (node != NULL) {
        CvlDoublyLinkedNode *tail = node;
        CvlDoublyLinkedNode *head;

        while (tail->next != NULL) {
            tail = tail->next;
        }
        head = *head_slot;
        tail->next = head;
        head->prev = tail;
    }
}

void CoreObj_Leaf_0036(s32 table_addr, void *cursor_ptr) {
    CoreAddrView base_view;
    u16 *table;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    base_view.addr = (u32)table_addr;
    table = base_view.ptr;
    slot = &table[*cursor];
    *slot = (u16)(*slot + 1U);
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0037(void *table_ptr, void *cursor_ptr) {
    s16 *cursor = cursor_ptr;
    s16 index = *cursor;

    if (index > 0) {
        u16 *table = table_ptr;
        u16 *end = cursor_ptr;
        u16 *slot;

        slot = &table[index - 1];
        *slot = (u16)(*slot + 1U);
        core_zero_u16_tail(slot + 1, end);
    }
}

void CoreObj_Leaf_0038(s32 table_addr, void *cursor_ptr) {
    CoreAddrView base_view;
    u16 *table;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    base_view.addr = (u32)table_addr;
    table = base_view.ptr;
    slot = &table[*cursor + 1];
    if (slot < end) {
        *slot = (u16)(*slot + 1U);
        core_zero_u16_tail(slot + 1, end);
    }
}

void CoreObj_Leaf_0039(void *table_ptr, void *cursor_ptr) {
    u16 *table = table_ptr;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    slot = &table[*cursor];
    *slot = (u16)((*slot + 1U) & 0x00FFU);
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0040(s32 table_addr, void *cursor_ptr) {
    CoreAddrView base_view;
    u16 *table;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    base_view.addr = (u32)table_addr;
    table = base_view.ptr;
    slot = &table[*cursor];
    *slot = (u16)(*slot - 1U);
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0041(s32 table_addr, void *cursor_ptr) {
    s16 *cursor = cursor_ptr;
    s16 index = *cursor;

    if (index > 0) {
        CoreAddrView base_view;
        u16 *table;
        u16 *end = cursor_ptr;
        u16 *slot;

        base_view.addr = (u32)table_addr;
        table = base_view.ptr;
        slot = &table[index - 1];
        *slot = (u16)(*slot - 1U);
        core_zero_u16_tail(slot + 1, end);
    }
}

void CoreObj_Leaf_0042(s32 table_addr, void *cursor_ptr) {
    CoreAddrView base_view;
    u16 *table;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    base_view.addr = (u32)table_addr;
    table = base_view.ptr;
    slot = &table[*cursor + 1];
    if (slot < end) {
        *slot = (u16)(*slot - 1U);
        core_zero_u16_tail(slot + 1, end);
    }
}

void CoreObj_Leaf_0043(s32 table_addr, void *cursor_ptr) {
    CoreAddrView base_view;
    u16 *table;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    base_view.addr = (u32)table_addr;
    table = base_view.ptr;
    slot = &table[*cursor];
    *slot = (u16)((*slot - 1U) & 0x00FFU);
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0044(void *table_ptr, void *cursor_ptr, s16 value) {
    u16 *table = table_ptr;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    slot = &table[*cursor];
    *slot = (u16)value;
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0045(void *table_raw, void *end_raw, s16 index, s16 value) {
    u16 *table = table_raw;
    u16 *end = end_raw;
    u16 *slot = &table[index];

    *slot = (u16)value;
    core_zero_u16_tail(slot + 1, end);
}

void CoreObj_Leaf_0046(s32 table_addr, void *cursor_ptr, s16 value) {
    s16 *cursor = cursor_ptr;
    s16 index = *cursor;

    if (index > 0) {
        CoreAddrView base_view;
        u16 *table;
        u16 *end = cursor_ptr;
        u16 *slot;

        base_view.addr = (u32)table_addr;
        table = base_view.ptr;
        slot = &table[index - 1];
        *slot = (u16)value;
        core_zero_u16_tail(slot + 1, end);
    }
}

void CoreObj_Leaf_0047(void *table_ptr, void *cursor_ptr, s16 value) {
    u16 *table = table_ptr;
    s16 *cursor = cursor_ptr;
    u16 *end = cursor_ptr;
    u16 *slot;

    slot = &table[*cursor + 1];
    if (slot < end) {
        *slot = (u16)value;
        core_zero_u16_tail(slot + 1, end);
    }
}

s32 CoreObj_Step_0048(s32 count) {
    u32 alloc_size = (u32)count * CORE_OBJ_STRIDE_BYTES;
    u32 alloc_addr = CoreObj_Step_0018(0, alloc_size);
    void *arena_start_mem = gArenaStartAddr;
    u32 *arena_start_slot = arena_start_mem;

    *arena_start_slot = alloc_addr;
    if (alloc_addr == 0U) {
        return 0;
    }

    gBootPrimaryNode = (u32)count;
    gArenaEndAddr = alloc_addr + alloc_size;
    CoreObj_Leaf_0051();
    return (s32)gBootPrimaryNode;
}

s32 Memory_IsInArenaBounds(void *addr_ptr) {
    size_t addr_wide = 0;
    u32 addr;
    void *arena_start_mem = gArenaStartAddr;
    u32 *arena_start_slot = arena_start_mem;
    u32 arena_start = *arena_start_slot;

    memcpy(&addr_wide, &addr_ptr, sizeof(addr_ptr));
    addr = (u32)addr_wide;
    if (addr < arena_start) {
        return 0;
    }
    return addr < gArenaEndAddr;
}

void * CoreObj_Leaf_0049(void *root_arg, void *start_arg, void *pred_arg, s32 param) {
    CoreTreeObject *root = root_arg;
    CoreTreeObject *cur = start_arg;
    CoreTreePredicate pred = pred_arg;

    if (cur == NULL) {
        cur = root;
        if (pred(cur, param) != 0) {
            return cur;
        }
    }

    for (;;) {
        CoreTreeObject *next;

        while (cur->first_child != NULL) {
            cur = cur->first_child;
            if (pred(cur, param) != 0) {
                return cur;
            }
        }

        if (cur == root) {
            return NULL;
        }

        next = cur->next_sibling;
        while (next == NULL) {
            cur = cur->parent;
            if (cur == NULL || cur == root) {
                return NULL;
            }
            next = cur->next_sibling;
        }

        cur = next;
        if (pred(cur, param) != 0) {
            return cur;
        }
    }
}

void CoreObj_Step_0050(void *obj_arg) {
    CoreTreeObject *obj = obj_arg;
    void *kind_counts_mem = gObjectKindCounts;
    u16 *kind_counts = kind_counts_mem;
    s32 bit_index;
    u32 bit_mask;
    s32 i;
    s32 kind_slot;

    bit_mask = 1U;
    for (bit_index = 0; bit_index < CORE_OBJ_SLOT_COUNT; bit_index++) {
        if ((obj->active_slot_mask & bit_mask) != 0U) {
            CoreObj_Leaf_0022(obj->attached_slots[bit_index]);
        }
        if ((obj->cleanup_slot_mask & bit_mask) != 0U) {
            CoreObj_Leaf_0023(obj->attached_slots[bit_index]);
        }
        bit_mask <<= 1;
    }

    for (i = 0; i < CORE_OBJ_CLEAR_COUNT; i++) {
        if (obj->clear_targets[i] != NULL) {
            *obj->clear_targets[i] = 0;
        }
    }

    kind_slot = obj->kind_id & CORE_OBJ_KIND_MASK;
    kind_counts[kind_slot - 1] = (u16)(kind_counts[kind_slot - 1] - 1U);
    obj->kind_id = 0;
}

void CoreObj_Leaf_0051(void) {
    void *kind_counts_mem = gObjectKindCounts;
    u16 *kind_counts = kind_counts_mem;
    void *slot_386_mem = &gWorkMem_0386;
    u16 *slot_386 = slot_386_mem;
    void *slot_387_mem = &gWorkMem_0387;
    u16 *slot_387 = slot_387_mem;
    void *table_cur_mem = gWorkMem_0388;
    u16 *table_cur = table_cur_mem;
    void *table_end_mem = gWorkMem_0389;
    u16 *table_end = table_end_mem;
    void *arena_start_mem = gArenaStartAddr;
    u32 *arena_start_slot = arena_start_mem;
    u32 arena_start = *arena_start_slot;
    u32 cur_addr;

    *kind_counts = 0;
    *slot_386 = 0;
    *slot_387 = 0;
    while (table_cur != table_end) {
        table_cur[0] = 0;
        table_cur[1] = 0;
        table_cur[2] = 0;
        table_cur[3] = 0;
        table_cur += 4;
    }

    for (cur_addr = arena_start; cur_addr < gArenaEndAddr; cur_addr += CORE_OBJ_STRIDE_BYTES) {
        CoreAddrView obj_view;
        u32 *obj_header;

        obj_view.addr = cur_addr;
        obj_header = obj_view.ptr;
        *obj_header = 0;
    }

    gWorkMem_0001 = *arena_start_slot;
}
