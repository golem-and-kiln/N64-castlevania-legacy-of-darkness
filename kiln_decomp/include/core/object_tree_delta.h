#ifndef CORE_OBJECT_TREE_DELTA_H
#define CORE_OBJECT_TREE_DELTA_H

#include "common.h"

/* Scene-graph object tree node allocated from the main object pool (0xB8 bytes on target). */
typedef struct CvlDeltaObjNode {
    u16 kind_id;
    u16 flags;
    u32 attr_flags;
    struct CvlDeltaObjNode *parent;
    struct CvlDeltaObjNode *owner_link;
    struct CvlDeltaObjNode *next_sibling;
    struct CvlDeltaObjNode *first_child;
    u8 transform_data[0x1C];
    u32 aux_handle;
    u32 anim_handle;
    u32 model_handle;
    s32 slot_index;
    void *work_block_a;
    void *work_block_b;
    void *work_block_c;
    u8 payload_data[0x24];
    u32 *owner_ref;
    u8 tail_data[0x40];
} CvlDeltaObjNode;

/* Figure resource table entry (16 bytes). */
typedef struct CvlDeltaFigureEntry {
    u32 anim_table_addr;
    u32 static_model_addr;
    u32 dynamic_model_addr;
    u32 palette_table_addr;
} CvlDeltaFigureEntry;

#endif /* CORE_OBJECT_TREE_DELTA_H */
