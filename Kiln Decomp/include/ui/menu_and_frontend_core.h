#ifndef UI_MENU_AND_FRONTEND_CORE_H
#define UI_MENU_AND_FRONTEND_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Individual UI menu box corner, edge, or panel element */
typedef struct UiMenuElement {
    u16 flags;                     /* 0x00 */
    u8 pad_02[0x4E];               /* 0x02..0x4F */
    Vec3f pos;                     /* 0x50..0x5B */
    u8 pad_5C[0x0C];               /* 0x5C..0x67 */
    f32 scale_x;                   /* 0x68 */
    f32 scale_y;                   /* 0x6C */
} UiMenuElement;

/* Nine-slice UI menu box geometry and display-list state */
typedef struct UiMenuBox {
    UiMenuElement *corner_tl;      /* 0x00 */
    UiMenuElement *corner_bl;      /* 0x04 */
    UiMenuElement *corner_tr;      /* 0x08 */
    UiMenuElement *corner_br;      /* 0x0C */
    UiMenuElement *center;         /* 0x10 */
    UiMenuElement *edge_top;       /* 0x14 */
    UiMenuElement *edge_left;      /* 0x18 */
    UiMenuElement *edge_right;     /* 0x1C */
    UiMenuElement *edge_bottom;    /* 0x20 */
    UiMenuElement *extra_part;     /* 0x24 */
    UiMenuElement *text_anchor;    /* 0x28 */
    f32 anchor_x;                  /* 0x2C */
    f32 anchor_y;                  /* 0x30 */
    u8 pad_34[0x1E];               /* 0x34..0x51 */
    s16 box_w;                     /* 0x52 */
    s16 box_h;                     /* 0x54 */
    u16 dl_offset;                 /* 0x56 */
    u32 owner_tag;                 /* 0x58 */
    u16 cur_w;                     /* 0x5C */
    u16 cur_h;                     /* 0x5E */
} UiMenuBox;

/* Parent menu controller metadata referenced by a menu window */
typedef struct UiMenuOwnerInfo {
    u8 pad_00[0x14];               /* 0x00..0x13 */
    u32 tag;                       /* 0x14 */
    u16 pad_18;                    /* 0x18..0x19 */
    u16 flags;                     /* 0x1A */
} UiMenuOwnerInfo;

typedef struct UiMenuOwnerNode {
    u8 pad_00[0x34];               /* 0x00..0x33 */
    UiMenuOwnerInfo *info;         /* 0x34 */
} UiMenuOwnerNode;

/* Per-frame display list pointer table */
typedef struct UiMenuDlTable {
    u32 header;                    /* 0x00 */
    void *ptrs[2];                 /* 0x04 */
} UiMenuDlTable;

/* 3D integer offset entry for 9-slice menu box parts */
typedef struct UiMenuPartOffset {
    s32 x;
    s32 y;
    s32 z;
} UiMenuPartOffset;

/* 64-bit GBI command word pair */
typedef struct UiMenuGfxCmd {
    u32 w0;
    u32 w1;
} UiMenuGfxCmd;

/* Menu window object node */
typedef struct UiMenuNode {
    u16 kind_id;                   /* 0x00 */
    u16 flags;                     /* 0x02 */
    u32 attributes;                /* 0x04 */
    u8 state_stack[6];             /* 0x08..0x0D */
    s16 state_depth;               /* 0x0E */
    void (*callback)(void *);      /* 0x10 */
    u8 pad_14[0x24];               /* 0x14..0x37 */
    UiMenuBox *box;                /* 0x38 */
    s32 mode;                      /* 0x3C */
    u32 state;                     /* 0x40 */
    UiMenuDlTable *dl_table;       /* 0x44 */
    f32 duration;                  /* 0x48 */
    u32 elapsed;                   /* 0x4C */
    u8 pad_50[0x08];               /* 0x50..0x57 */
    f32 target_w;                  /* 0x58 */
    f32 target_h;                  /* 0x5C */
    UiMenuOwnerNode *owner_node;   /* 0x60 */
    u32 pending_flags;             /* 0x64 */
    f32 step_x;                    /* 0x68 */
    f32 step_y;                    /* 0x6C */
} UiMenuNode;

#endif /* UI_MENU_AND_FRONTEND_CORE_H */
