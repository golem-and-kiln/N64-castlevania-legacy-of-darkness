#ifndef UI_MENU_AND_FRONTEND_GAMMA_H
#define UI_MENU_AND_FRONTEND_GAMMA_H

#include "common.h"

typedef enum UiGammaMode {
    UI_GAMMA_MODE_1 = 1, /* invokes UiMenu_Leaf_0035 */
    UI_GAMMA_MODE_2 = 2, /* invokes UiMenu_Leaf_0036 */
    UI_GAMMA_MODE_3 = 3  /* invokes UiMenu_Leaf_0037 */
} UiGammaMode;

typedef enum UiGammaFbSlot {
    UI_GAMMA_FB_SLOT_0 = 0, /* reads gGameState.state_field_003C */
    UI_GAMMA_FB_SLOT_1 = 1, /* reads gGameState.state_field_0040 */
    UI_GAMMA_FB_SLOT_2 = 2  /* reads gGameState.state_field_0044 */
} UiGammaFbSlot;

typedef struct UiGammaGfxCmd {
    u32 hi;
    u32 lo;
} UiGammaGfxCmd;

typedef struct UiGammaDisplaySlots {
    void *header;
    UiGammaGfxCmd *slots[3];
} UiGammaDisplaySlots;

typedef struct UiGammaVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 u;
    s16 v;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} UiGammaVtx;

typedef struct UiGammaXformNode {
    u8 pad_00[0x50];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} UiGammaXformNode;

typedef struct UiGammaDrawNode {
    u16 flags;
    u16 pad_02;
    u8 pad_04[0x34];
    void *vtx_ptr;
    u32 phys_addr;
    u8 pad_40[0x10];
    f32 pos_x;
    f32 pos_y;
    u8 pad_58[0x10];
    f32 scale_x;
    f32 scale_y;
} UiGammaDrawNode;

typedef struct UiGammaGridConfig {
    UiGammaVtx *vtx_buf;
    s16 cols;
    s16 rows;
    s16 param_40;
    s16 param_42;
    s16 param_44;
    s16 param_46;
} UiGammaGridConfig;

typedef struct UiGammaWork {
    UiGammaDisplaySlots *dlist_slots;
    u32 phys_addr;
    void *tex_buf;
    UiGammaVtx *vtx_buf;
    UiGammaXformNode *xform_node;
    void *tex_buf_copy;
    u16 mode;
    u16 flags;
    s16 src_y;
    s16 src_h;
    s16 x0;
    s16 y0;
    s16 x1;
    s16 y1;
    s16 strip_h;
    u16 num_strips;
    s16 counter_2C;
    s16 counter_2E;
    s16 counter_30;
    u16 timer;
    u8 pad_34[4];
    UiGammaGridConfig grid;
    u16 width;
    u16 height;
    s16 origin_x;
    s16 origin_y;
    s16 max_strips;
    s16 dlist_size;
    s16 default_strip_h;
    s16 default_x1;
    s16 default_y1;
    s16 default_u1;
    s16 default_dy;
    s16 grid_cols;
    s16 grid_rows;
    s16 grid_w;
    s16 grid_h;
} UiGammaWork;

typedef struct UiGammaSpriteHead {
    void *vtx_ptr;
    u32 reserved_04;
    u32 reserved_08;
    u8 pad_0C[0x14];
} UiGammaSpriteHead;

typedef struct UiGammaSpriteEx {
    u32 reserved_00;
    f32 pos_x;
    f32 pos_y;
    u32 reserved_0C;
    f32 vel_x;
    f32 vel_y;
    u8 pad_18[6];
    s16 scale;
    s16 angle;
    s16 flags;
    void *palette_ptr;
} UiGammaSpriteEx;

typedef struct UiGammaSpritePair {
    UiGammaSpriteHead head;
    UiGammaSpriteEx ex;
} UiGammaSpritePair;

typedef struct UiGammaObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    UiGammaDrawNode *draw_node;
    UiGammaXformNode *root_xform;
    void *pad_2C;
    UiGammaXformNode *child_xform;
    UiGammaWork *work;
    u8 pad_38[0x2C];
    UiGammaSpritePair *sprite_pair;
    s32 pad_68;
    s32 palette_index;
} UiGammaObj;

#endif /* UI_MENU_AND_FRONTEND_GAMMA_H */
