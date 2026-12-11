#ifndef CORE_OBJECT_TREE_GAMMA_H
#define CORE_OBJECT_TREE_GAMMA_H

#include "common.h"

/* Deferred destruction queue item holding a tagged object/allocation address */
typedef struct CoreDeferredFreeItem {
    struct CoreDeferredFreeItem *next;
    u32 tagged_addr;
} CoreDeferredFreeItem;

/* Bucket of deferred destruction items sharing a frame countdown */
typedef struct CoreDeferredFreeGroup {
    CoreDeferredFreeItem *items;
    s32 delay_frames;
} CoreDeferredFreeGroup;

/* Linked list entry referencing a deferred destruction bucket */
typedef struct CoreDeferredFreeGroupNode {
    struct CoreDeferredFreeGroupNode *next;
    CoreDeferredFreeGroup *group;
} CoreDeferredFreeGroupNode;

/* Execution context owning a deferred destruction queue at offset 0x34 */
typedef struct CoreObjQueueContext {
    u8 reserved_00[0x34];
    CoreDeferredFreeGroupNode *destroy_queue;
} CoreObjQueueContext;

#endif /* CORE_OBJECT_TREE_GAMMA_H */
