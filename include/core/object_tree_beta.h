#ifndef CORE_OBJECT_TREE_BETA_H
#define CORE_OBJECT_TREE_BETA_H

#include "common.h"

#define CVL_OBJ_KIND_MASK        0x07FF
#define CVL_OBJ_FLAG_ARCHIVE     0x2000
#define CVL_OBJ_FLAG_DESTROYED   0x8000U
#define CVL_OBJ_FIGURE_SLOTS     4
#define CVL_OBJ_ALLOC_SLOTS      16

typedef void (*CvlObjectCallback)(void *);
typedef s32 (*CvlSdkBinaryOp64)(u32, u32, u32, u32);

typedef struct CvlBetaObjectNode {
    s16 kind_id;                            /* 0x00 */
    u16 flags;                              /* 0x02 */
    u32 attributes;                         /* 0x04 */
    u8 state_stack[6];                      /* 0x08 */
    s16 state_depth;                        /* 0x0E */
    CvlObjectCallback callback;             /* 0x10 */
    struct CvlBetaObjectNode *parent;       /* 0x14 */
    struct CvlBetaObjectNode *next_sibling; /* 0x18 */
    struct CvlBetaObjectNode *first_child;  /* 0x1C */
    u16 primary_alloc_mask;                 /* 0x20 */
    u16 secondary_alloc_mask;               /* 0x22 */
    void *figures[CVL_OBJ_FIGURE_SLOTS];    /* 0x24 */
    u32 alloc_slots[CVL_OBJ_ALLOC_SLOTS];   /* 0x34 */
} CvlBetaObjectNode;

#endif /* CORE_OBJECT_TREE_BETA_H */
