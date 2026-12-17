#ifndef UI_MENU_AND_FRONTEND_ALPHA_H
#define UI_MENU_AND_FRONTEND_ALPHA_H

#include "common.h"

/* Grid vertex entry matching the RSP vertex layout (16 bytes). */
typedef struct UiMenuGridVtx {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} UiMenuGridVtx;

/* Descriptor for a warped menu quad-grid texture mesh. */
typedef struct UiMenuMeshDesc {
    u8 reserved_00[0x48];
    f32 warp_pos;
    f32 warp_uv;
    u8 cols;
    u8 rows;
    s16 width;
    s16 height;
    u16 vtx_offset;
    u32 texture_addr;
} UiMenuMeshDesc;

/* Double-buffered vertex pool container referenced by menu mesh nodes. */
typedef struct UiMenuMeshBuffers {
    u32 header;
    u8 *vtx_pools[4];
} UiMenuMeshBuffers;

/* Display node driving warped menu mesh geometry and display-list setup. */
typedef struct UiMenuMeshNode {
    u8 reserved_00[0x38];
    UiMenuMeshDesc *desc;
    u8 reserved_3C[0x08];
    UiMenuMeshBuffers *buffers;
} UiMenuMeshNode;

/* HUD sprite element created by CoreObj_Math_0131 / CoreObj_Math_0132. */
typedef struct UiMenuSprite {
    s16 active_flag;
    u16 flags;
    u8 reserved_04[0x14];
    u32 color;
    u8 reserved_1C[0x0C];
    s16 frame_a;
    s16 frame_b;
    u8 reserved_2C[0x10];
    u32 gfx_offset;
    u32 render_layer;
    u8 reserved_44[0x0C];
    f32 pos_x;
    f32 pos_y;
    u8 reserved_58[0x08];
    s16 item_id;
    u8 reserved_62[0x06];
    f32 scale_x;
} UiMenuSprite;

/* Counter/text widget allocated via CombatCore_Leaf_0020. */
typedef struct UiMenuTextSlot {
    u8 reserved_00[0x6C];
    s32 slot_kind;
} UiMenuTextSlot;

/* Child panel object allocated via ObjectNode_CreateChild(node, 0x1A8). */
typedef struct UiMenuPanelNode {
    u8 reserved_00[0x24];
    u16 *display_flags;
    u8 reserved_28[0x18];
    u8 *close_flags;
    u32 panel_flags;
    f32 pos_x;
    f32 pos_y;
    f32 scale_x;
    f32 scale_y;
    u8 reserved_58[0x0C];
    s32 visible;
} UiMenuPanelNode;

/* HUD work block (0x40 bytes) allocated via CoreObj_Step_0067. */
typedef struct UiMenuHudState {
    u8 flags;
    u8 paused_hidden;
    s16 damage_pending;
    f32 trail_val;
    u8 reserved_08[2];
    s16 heal_pending;
    f32 heal_val;
    s16 count_a_init;
    s16 count_b_init;
    u8 reserved_14[0x14];
    UiMenuTextSlot *counter_a;
    UiMenuTextSlot *counter_b;
    UiMenuTextSlot *counter_c;
    s32 cached_subweapon;
    UiMenuPanelNode *panel;
    s16 full_heal_flag;
    u8 reserved_3E[2];
} UiMenuHudState;

/* Frontend HUD controller object node. */
typedef struct UiMenuHudNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    u8 reserved_14[0x10];
    UiMenuSprite *hud_root;
    UiMenuSprite *boss_root;
    UiMenuSprite *sub_root;
    UiMenuSprite *item_root;
    UiMenuSprite *status_frame;
    UiMenuSprite *count_icon_a;
    UiMenuSprite *count_icon_b;
    UiMenuSprite *hp_frame;
    UiMenuSprite *hp_bar_bg;
    UiMenuSprite *hp_bar_trail;
    UiMenuSprite *boss_bar_bg;
    UiMenuSprite *boss_bar_trail;
    UiMenuSprite *sub_icon;
    UiMenuSprite *card_icon;
    UiMenuSprite *card_overlay;
    u8 reserved_60[0x0C];
    u8 sub_state_id;
    u8 reserved_6D;
    s16 active_subweapon;
    UiMenuHudState *hud;
} UiMenuHudNode;

#endif /* UI_MENU_AND_FRONTEND_ALPHA_H */
