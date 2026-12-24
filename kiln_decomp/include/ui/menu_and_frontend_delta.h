#ifndef UI_MENU_AND_FRONTEND_DELTA_H
#define UI_MENU_AND_FRONTEND_DELTA_H

#include "common.h"

typedef struct UiMenuDisplayWork {
    u8 pad_00[8];
    u32 addr_a;
    u8 pad_0c[8];
    u32 addr_b;
    s16 active_flag;
    u8 pad_1a[26];
    f32 step;
} UiMenuDisplayWork;

typedef struct UiMenuMeshData {
    u8 pad_00[96];
    s16 grid_size;
    u8 pad_62[6];
    f32 offset_x;
    f32 offset_y;
} UiMenuMeshData;

typedef struct UiMenuRenderTarget {
    u8 pad_00[34];
    s16 mode_flags;
} UiMenuRenderTarget;

typedef struct UiMenuEffectNode {
    u8 pad_00[36];
    UiMenuMeshData *mesh_data;
    u8 pad_28[12];
    UiMenuDisplayWork *display_work;
    u8 pad_38[44];
    UiMenuRenderTarget *render_target;
} UiMenuEffectNode;

typedef struct UiMenuVertex {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 u;
    s16 v;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} UiMenuVertex;

typedef struct UiMenuGridSpec {
    UiMenuVertex *vertices;
    u16 cols;
    u16 rows;
    s16 cell_w;
    s16 cell_h;
    s16 tex_u0;
    s16 tex_v0;
} UiMenuGridSpec;

typedef struct MenuAndFrontendUiMenuGfxCmd {
    u32 w0;
    u32 w1;
} MenuAndFrontendUiMenuGfxCmd;

typedef struct UiMenuFrameBuffers {
    u32 header;
    MenuAndFrontendUiMenuGfxCmd *dl_ptrs[3];
} UiMenuFrameBuffers;

typedef struct UiMenuAddrTable {
    u32 header;
    u32 addrs[3];
} UiMenuAddrTable;

typedef struct UiMenuRenderCtx {
    u8 pad_00[16];
    UiMenuAddrTable *vtx_table;
} UiMenuRenderCtx;

typedef struct UiMenuSpriteDesc {
    UiMenuFrameBuffers *dl_table;
    u32 setup_dl;
    u8 pad_08[4];
    u32 vtx_addr;
    u8 pad_10[4];
    u32 tex_addr;
    u8 pad_18[2];
    u16 flags;
    s16 v_offset;
    u8 pad_1e[2];
    s16 u0;
    s16 v0;
    s16 u1;
    s16 height;
    s16 v_step;
    u16 slice_count;
    u16 color_r;
    u16 color_g;
    u16 color_b;
    u16 color_a;
    u8 pad_34[12];
    s16 tile_w;
    s16 tile_h;
    s16 pad_w;
    s16 pad_h;
    u16 tex_width;
    u8 pad_4a[20];
    s16 cols;
    s16 rows;
    s16 total_w;
    s16 total_h;
} UiMenuSpriteDesc;

STATIC_ASSERT(sizeof(UiMenuVertex) == 16, "UiMenuVertex size");
STATIC_ASSERT(sizeof(MenuAndFrontendUiMenuGfxCmd) == 8, "UiMenuGfxCmd size");

#endif /* UI_MENU_AND_FRONTEND_DELTA_H */
