/* Hierarchical figure/model object tree construction, child linking, and flag helpers. */

#include "game_api.h"
#include "core/object_tree_epsilon.h"

/* Appends a child node to the end of a parent node's sibling list. */
static void CvlObj_AppendChild(CvlObjTreeNode *child, CvlObjTreeNode *parent_node) {
    CvlObjTreeNode *cur;

    cur = parent_node->first_child;
    if (cur == NULL) {
        parent_node->first_child = child;
        return;
    }
    while (cur->next_sibling != NULL) {
        cur = cur->next_sibling;
    }
    cur->next_sibling = child;
}

/* Reinterprets a 32-bit float bit pattern stored as a u32 global. */
static f32 CvlObj_BitsToF32(u32 bits) {
    f32 value;

    memcpy(&value, &bits, sizeof(value));
    return value;
}

/* Sets uniform x/y/z scale on a figure tree node. */
static void CvlObj_SetUniformScale(CvlObjTreeNode *node, f32 scale) {
    node->scale.z = scale;
    node->scale.y = scale;
    node->scale.x = scale;
}

/* Copies model ID and scaled offset vector from a part descriptor into a node. */
static void CvlObj_ApplyPartDesc(CvlObjTreeNode *node, const CvlObjTreePartDesc *part) {
    node->model_id = part->dlist_or_id;
    if ((part->flags & CVL_OBJ_DESC_FLAG_MODEL_HI) != 0) {
        node->model_id |= CVL_OBJ_MODEL_ID_HI_BIT;
    }
    node->offset_pos.x = (f32)part->offset_x / CVL_OBJ_POS_DIVISOR;
    node->offset_pos.y = (f32)part->offset_y / CVL_OBJ_POS_DIVISOR;
    node->offset_pos.z = (f32)part->offset_z / CVL_OBJ_POS_DIVISOR;
}

/* Stores the active part-cursor pointer into gGameState at offset 0x128. */
static void CvlObj_SetGameStatePartCursor(void *cursor) {
    void *dst = &gGameState.state_field_0128;

    memcpy(dst, &cursor, sizeof(cursor));
}

/* Converts a pool entry address into a typed figure tree node pointer. */
static CvlObjTreeNode *CvlObj_NodeFromAddr(u32 addr) {
    CvlObjTreeAddrConv conv;

    conv.addr = addr;
    return conv.node;
}

/* Reads the figure work-pool end address from gWorkMem_0004. */
static u32 CvlObj_ReadWorkPoolEnd(void) {
    u32 end_addr = 0;

    memcpy(&end_addr, gWorkMem_0004, sizeof(end_addr));
    return end_addr;
}

/* Returns non-zero when an active node matches the optional flag mask. */
static s32 CvlObj_MatchesMask(const CvlObjTreeNode *node, s32 flag_mask) {
    if (node->type_id == 0) {
        return 0;
    }
    return (flag_mask == 0) || ((node->flags & flag_mask) != 0);
}

void * CoreObj_Leaf_0127(void *node, void *parent) {
    CvlObjTreeNode *child = node;
    CvlObjTreeNode *parent_node = parent;

    child->flags |= CVL_OBJ_FLAG_LINKED_CHILD;
    if (parent_node != NULL) {
        child->parent = parent_node;
        CvlObj_AppendChild(child, parent_node);
    }
    return child;
}

void * CoreObj_Leaf_0128(void *node, void *parent) {
    CvlObjTreeNode *child = node;
    CvlObjTreeNode *parent_node = parent;

    if (parent_node != NULL) {
        child->parent = parent_node;
        child->owner_link = parent_node;
        CvlObj_AppendChild(child, parent_node);
    }
    return child;
}

void CoreObj_Leaf_0129(void *node) {
    CvlObjTreeNode *child = node;
    CvlObjTreeNode *parent = child->parent;
    CvlObjTreeNode *prev;

    if (parent != NULL) {
        if (child == parent->first_child) {
            parent->first_child = child->next_sibling;
        } else {
            prev = parent->first_child;
            while (prev->next_sibling != child) {
                prev = prev->next_sibling;
            }
            prev->next_sibling = child->next_sibling;
        }
        child->next_sibling = NULL;
        child->owner_link = NULL;
        child->parent = NULL;
    }
}

void * CoreObj_Math_0130(s32 flags, void *parent) {
    CvlObjTreeNode *node = CoreObj_Step_0122(flags);

    if (node != NULL) {
        if (parent != NULL) {
            CoreObj_Leaf_0126(node, parent);
        }
        if ((flags & CVL_OBJ_SCALE_MODE_MASK) != 0) {
            CvlObj_SetUniformScale(node, CvlObj_BitsToF32(gStaticData_0541));
        } else {
            CvlObj_SetUniformScale(node, 1.0f);
        }
    }
    return node;
}

void * CoreObj_Math_0131(s32 flags, void *parent) {
    CvlObjTreeNode *node = CoreObj_Step_0122(flags | (s32)CVL_OBJ_FLAG_LINKED_CHILD);

    if (node != NULL) {
        if (parent != NULL) {
            CoreObj_Leaf_0127(node, parent);
        }
        if ((flags & CVL_OBJ_SCALE_MODE_MASK) != 0) {
            CvlObj_SetUniformScale(node, CvlObj_BitsToF32(gStaticData_0542));
        } else {
            CvlObj_SetUniformScale(node, 1.0f);
        }
    }
    return node;
}

void * CoreObj_Math_0132(s32 flags, void *parent) {
    CvlObjTreeNode *node = CoreObj_Step_0122(flags);
    CvlObjTreeNode *parent_node = parent;

    if (node != NULL) {
        node->flags |= CVL_OBJ_FLAG_MODEL_NODE;
        if (parent_node != NULL) {
            CoreObj_Leaf_0128(node, parent_node);
            parent_node->flags |= CVL_OBJ_FLAG_MODEL_NODE;
            CvlObj_SetUniformScale(node, 1.0f);
        } else if ((flags & CVL_OBJ_SCALE_MODE_MASK) != 0) {
            CvlObj_SetUniformScale(node, CvlObj_BitsToF32(gStaticData_0543));
        } else {
            CvlObj_SetUniformScale(node, 1.0f);
        }
    }
    return node;
}

void * CoreObj_Math_0133(void *parent, void *desc) {
    CvlObjTreeNode *parent_node = parent;
    CvlObjTreePartDesc *cur_desc = desc;

    for (;;) {
        CvlObjTreeNode *child = CoreObj_Math_0132(parent_node->type_id, parent_node);
        CvlObjTreePartDesc *next_desc;

        if (child == NULL) {
            return NULL;
        }
        child->asset_group = parent_node->asset_group;
        CvlObj_ApplyPartDesc(child, cur_desc);
        next_desc = cur_desc + 1;
        if ((cur_desc->flags & CVL_OBJ_DESC_FLAG_HAS_CHILD) != 0) {
            next_desc = CoreObj_Math_0133(child, next_desc);
            CvlObj_SetGameStatePartCursor(next_desc);
            if (next_desc == NULL) {
                return NULL;
            }
        } else {
            CvlObj_SetGameStatePartCursor(next_desc);
        }
        if (cur_desc->flags < 0) {
            return next_desc;
        }
        cur_desc = next_desc;
    }
}

void * CoreObj_Math_0134(void *desc_ptr) {
    CvlObjTreeRootDesc *desc = desc_ptr;
    CvlObjTreeNode *node;

    /* Canonical prototype omits pass-through flags/parent registers. */
    node = CoreObj_Math_0131(0, NULL);
    if (node != NULL) {
        node->asset_group = desc->asset_group;
        CvlObj_ApplyPartDesc(node, &desc->root_part);
        if ((desc->root_part.flags & CVL_OBJ_DESC_FLAG_HAS_CHILD) != 0) {
            if (CoreObj_Math_0133(node, desc->parts) == NULL) {
                CoreObj_Step_0117(node, 0);
                return NULL;
            }
            node->type_id |= CVL_OBJ_TYPE_FLAG_TREE;
        }
    }
    return node;
}

void * CoreObj_Math_0135(s32 flags, void *parent, void *desc_ptr) {
    CvlObjTreeRootDesc *desc = desc_ptr;
    CvlObjTreeNode *root;
    CvlObjTreeNode *child;

    root = CoreObj_Math_0131(flags | (s32)CVL_OBJ_FLAG_LINKED_CHILD, parent);
    if (root != NULL) {
        root->asset_group = desc->asset_group;
        child = CoreObj_Math_0132(flags, root);
        if (child == NULL) {
            CoreObj_Step_0117(root, 0);
            return NULL;
        }
        child->asset_group = desc->asset_group;
        CvlObj_ApplyPartDesc(child, &desc->root_part);
        if ((desc->root_part.flags & CVL_OBJ_DESC_FLAG_HAS_CHILD) != 0) {
            if (CoreObj_Math_0133(child, desc->parts) == NULL) {
                CoreObj_Step_0117(root, 0);
                return NULL;
            }
            child->type_id |= CVL_OBJ_TYPE_FLAG_TREE;
        }
    }
    return root;
}

void CoreObj_Leaf_0136(void *node, s32 flag_mask, s32 unused) {
    CvlObjTreeNode *obj = node;

    (void)unused;
    if (CvlObj_MatchesMask(obj, flag_mask) != 0) {
        obj->type_id = (s16)((u16)obj->type_id | CVL_FLAG_HIGH_BIT16);
    }
}

void CoreObj_Leaf_0137(void) {
    u32 cur_addr = gWorkMem_0003;
    u32 end_addr = CvlObj_ReadWorkPoolEnd();

    while (cur_addr < end_addr) {
        CvlObjTreeNode *obj = CvlObj_NodeFromAddr(cur_addr);

        if (obj->type_id != 0) {
            obj->type_id = (s16)((u16)obj->type_id | CVL_FLAG_HIGH_BIT16);
            end_addr = CvlObj_ReadWorkPoolEnd();
        }
        cur_addr += CVL_OBJ_TREE_NODE_STRIDE;
    }
}

void CoreObj_Leaf_0138(void *node, s32 flag_mask, s32 unused) {
    CvlObjTreeNode *obj = node;

    (void)unused;
    if (CvlObj_MatchesMask(obj, flag_mask) != 0) {
        obj->type_id &= CVL_OBJ_TYPE_MASK_ACTIVE;
    }
}

void CoreObj_Leaf_0139(void) {
    u32 cur_addr = gWorkMem_0003;
    u32 end_addr = CvlObj_ReadWorkPoolEnd();

    while (cur_addr < end_addr) {
        CvlObjTreeNode *obj = CvlObj_NodeFromAddr(cur_addr);

        if (obj->type_id != 0) {
            obj->type_id &= CVL_OBJ_TYPE_MASK_ACTIVE;
            end_addr = CvlObj_ReadWorkPoolEnd();
        }
        cur_addr += CVL_OBJ_TREE_NODE_STRIDE;
    }
}

void CoreObj_Leaf_0140(void *node, s32 flag_mask, s32 unused) {
    CvlObjTreeNode *obj = node;

    (void)unused;
    if (CvlObj_MatchesMask(obj, flag_mask) != 0) {
        obj->flags &= CVL_OBJ_FLAG_CLEAR_2000;
    }
}
