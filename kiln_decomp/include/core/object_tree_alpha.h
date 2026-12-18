#ifndef CORE_OBJECT_TREE_ALPHA_H
#define CORE_OBJECT_TREE_ALPHA_H

#include "common.h"

/* Singly-linked value node used in core object queues */
typedef struct CoreValueNode {
    struct CoreValueNode *next;
    s32 value;
} CoreValueNode;

/* Core arena object node (0x74 bytes on target hardware) */
typedef struct CoreTreeObject {
    s16 kind_id;
    u16 flags;
    u32 header_words[4];
    struct CoreTreeObject *parent;
    struct CoreTreeObject *next_sibling;
    struct CoreTreeObject *first_child;
    u16 active_slot_mask;
    u16 cleanup_slot_mask;
    s32 *clear_targets[4];
    void *attached_slots[16];
} CoreTreeObject;

/* Address-to-pointer conversion union for integer address arguments */
typedef union CoreAddrView {
    uintptr_t addr;
    void *ptr;
} CoreAddrView;

/* Predicate callback used during pre-order object tree search */
typedef s32 (*CoreTreePredicate)(void *, s32);

#endif /* CORE_OBJECT_TREE_ALPHA_H */
