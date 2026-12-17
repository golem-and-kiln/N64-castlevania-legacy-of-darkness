#ifndef CORE_OBJECT_TREE_EPSILON_H
#define CORE_OBJECT_TREE_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

#define CVL_OBJ_TREE_NODE_STRIDE 0xB8U

#define CVL_OBJ_FLAG_LINKED_CHILD 0x1000U
#define CVL_OBJ_FLAG_MODEL_NODE   0x8000U
#define CVL_OBJ_FLAG_CLEAR_2000   0xDFFFU

#define CVL_OBJ_TYPE_FLAG_TREE    0x0800
#define CVL_OBJ_TYPE_MASK_ACTIVE  0x7FFF

#define CVL_OBJ_DESC_FLAG_MODEL_HI  0x2000
#define CVL_OBJ_DESC_FLAG_HAS_CHILD 0x4000
#define CVL_OBJ_SCALE_MODE_MASK     0x19

#define CVL_OBJ_MODEL_ID_HI_BIT   0x40000000U
#define CVL_OBJ_POS_DIVISOR       15.0f

/* Extended figure/model tree node (0xB8-byte pool entry) */
typedef struct CvlObjTreeNode {
    s16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlObjTreeNode *parent;
    struct CvlObjTreeNode *owner_link;
    struct CvlObjTreeNode *next_sibling;
    struct CvlObjTreeNode *first_child;
    u8 pad_18[0x24];
    u32 model_id;
    u32 asset_group;
    u8 pad_44[0x0C];
    Vec3f offset_pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    u8 pad_74[0x44];
} CvlObjTreeNode;

/* Serialized child/part entry (0x0C bytes) */
typedef struct CvlObjTreePartDesc {
    u32 dlist_or_id;
    s16 flags;
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
} CvlObjTreePartDesc;

/* Serialized root hierarchy descriptor */
typedef struct CvlObjTreeRootDesc {
    u32 asset_group;
    CvlObjTreePartDesc root_part;
    CvlObjTreePartDesc parts[1];
} CvlObjTreeRootDesc;

/* Integer-to-node pointer bridge for work-pool range iteration */
typedef union CvlObjTreeAddrConv {
    uintptr_t addr;
    CvlObjTreeNode *node;
} CvlObjTreeAddrConv;

#endif /* CORE_OBJECT_TREE_EPSILON_H */
