#ifndef COMBAT_AND_HITBOXES_DELTA_H
#define COMBAT_AND_HITBOXES_DELTA_H

#include "common.h"

typedef struct CombatDlCmd {
    u32 w0;
    u32 w1;
} CombatDlCmd;

typedef struct CombatFrameDlSet {
    u32 header;
    CombatDlCmd *lists[4];
} CombatFrameDlSet;

typedef struct CombatUiNode {
    u16 type_flags;
    u16 flags;
    u8 pad_04[0x14];
    s32 color_rgba;
    u8 pad_1C[0x20];
    void *gfx_data;
    s32 render_layer;
    u8 pad_44[0x0C];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 pad_5C[0x0C];
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} CombatUiNode;

typedef struct CombatMenuLayout {
    CombatUiNode *frame_tl;
    CombatUiNode *frame_tr;
    CombatUiNode *frame_bl;
    CombatUiNode *frame_br;
    CombatUiNode *bg_panel;
    CombatUiNode *edge_top;
    CombatUiNode *edge_left;
    CombatUiNode *edge_right;
    CombatUiNode *edge_bottom;
    CombatUiNode *accent;
    CombatUiNode *grid_node;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    u8 pad_38[0x08];
    s16 alloc_size;
    s16 pad_42;
    CombatFrameDlSet *dl_set;
    f32 scale_x;
    f32 scale_y;
    u8 cols;
    u8 rows;
    s16 aligned_width;
    s16 aligned_height;
    s16 dl_stride;
    s32 panel_data;
} CombatMenuLayout;

typedef struct CombatPanelInfo {
    u8 pad_00[0x14];
    s32 data_14;
    u16 pad_18;
    u16 flags_1A;
} CombatPanelInfo;

typedef struct CombatChildObj {
    u8 active_flag;
    u8 pad_01[0x33];
    CombatPanelInfo *panel_info;
    u8 pad_38[0x1C];
    void *textbox_handle;
    u8 pad_58[0x08];
    s32 child_state;
} CombatChildObj;

typedef struct CombatMenuObject {
    u16 kind_id;
    u16 flags;
    u32 attr_flags;
    u8 step_state[6];
    s16 state_depth;
    u8 pad_10[0x14];
    void *display_root;
    u8 pad_28[0x10];
    CombatMenuLayout *layout;
    s32 mode;
    u8 pad_40[0x0C];
    s32 timer_4C;
    f32 pos_x;
    f32 pos_y;
    f32 width_58;
    f32 height_5C;
    CombatChildObj *owner_panel;
    u8 pad_64[0x08];
    u32 active_flags;
    u32 pending_flags;
} CombatMenuObject;

typedef struct CombatWorkObj {
    u8 pad_00[0x5C];
    s32 text_handle;
} CombatWorkObj;

typedef struct CombatMenuItem {
    u8 pad_00[0x0E];
    u16 text_index;
} CombatMenuItem;

typedef struct CombatPlayerState {
    u8 pad_00[0xF0];
    s16 timer_f0;
} CombatPlayerState;

typedef struct CombatLabelEntry {
    char text[16];
} CombatLabelEntry;

typedef struct CombatIntVec3 {
    s32 x;
    s32 y;
    s32 z;
} CombatIntVec3;

typedef void (*CombatStepFn)(void *);

enum {
    COMBAT_TEXT_STATE_4 = 4,
    COMBAT_TEXT_STATE_6 = 6
};

enum {
    COMBAT_WINDOW_MODE_2 = 2,
    COMBAT_WINDOW_MODE_3 = 3
};

#endif /* COMBAT_AND_HITBOXES_DELTA_H */
