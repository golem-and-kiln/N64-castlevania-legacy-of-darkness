#ifndef CHAR_CORNELL_B_ETA_H
#define CHAR_CORNELL_B_ETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CornellHitboxSlot {
    Vec3s pos;
    u8 pad_06[10];
} CornellHitboxSlot;

typedef struct CornellHitboxGroup {
    CornellHitboxSlot slots[8];
} CornellHitboxGroup;

typedef struct CornellHitboxTable {
    s32 header;
    CornellHitboxGroup *groups[1];
} CornellHitboxTable;

typedef struct CornellHitboxOwner {
    u8 pad_00[0x10];
    CornellHitboxTable *hitbox_table;
} CornellHitboxOwner;

typedef struct CornellFigureNode {
    u8 pad_00[0x10];
    struct CornellFigureNode *next_sibling;
    struct CornellFigureNode *first_child;
    u8 pad_18[0x48];
    s16 joint_angle; /* 0x60: signed binary angle used for XY offset calculation */
} CornellFigureNode;

typedef struct CornellStateObj {
    u8 pad_00[0x24];
    CornellFigureNode *root_figure;
    u8 pad_28[0x3C];
    CornellHitboxOwner *hitbox_owner;
} CornellStateObj;

#endif /* CHAR_CORNELL_B_ETA_H */
