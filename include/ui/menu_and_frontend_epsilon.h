#ifndef UI_MENU_AND_FRONTEND_EPSILON_H
#define UI_MENU_AND_FRONTEND_EPSILON_H

#include "common.h"

typedef enum UiWaveMode {
    UI_WAVE_MODE_0 = 0,
    UI_WAVE_MODE_1 = 1,
    UI_WAVE_MODE_2 = 2,
    UI_WAVE_MODE_3 = 3,
    UI_WAVE_MODE_4 = 4,
    UI_WAVE_MODE_5 = 5,
    UI_WAVE_MODE_6 = 6,
    UI_WAVE_MODE_7 = 7
} UiWaveMode;

typedef enum UiBonusItemId {
    UI_BONUS_ITEM_46 = 46,
    UI_BONUS_ITEM_47 = 47,
    UI_BONUS_ITEM_48 = 48
} UiBonusItemId;

typedef struct UiDistortVertex {
    s16 x;
    s16 y;
    u8 pad_04[11];
    u8 alpha;
} UiDistortVertex;

typedef struct UiDistortMesh {
    UiDistortVertex *src_verts;
    u32 pad_04[3];
    UiDistortVertex **frame_buffers;
} UiDistortMesh;

typedef struct UiWaveEffect {
    u16 flags;
    u16 mode;
    f32 center_x;
    f32 center_y;
    u32 pad_0C;
    f32 amp_x;
    f32 amp_y;
    u32 pad_18;
    s16 phase_acc;
    s16 angle_step;
    s16 angle;
    s16 phase_scale;
    u16 *vertex_indices;
} UiWaveEffect;

typedef struct UiVec2fEntry {
    f32 x;
    f32 y;
} UiVec2fEntry;

typedef struct UiMenuIconNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    union {
        s32 word;
        struct {
            u8 b0;
            u8 b1;
            u8 b2;
            u8 kind;
        } bytes;
    } slot;
    u8 pad_1C[0x0C];
    s16 tex_page;
    s16 tex_sub_id;
    u8 pad_2C[0x10];
    u32 attr_flags;
    u32 model_data;
    u8 pad_44[0x0C];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u32 pad_5C;
    s16 palette_id;
    u16 pad_62;
    u32 pad_64;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} UiMenuIconNode;

typedef struct UiEffectNode {
    u8 pad_00[0x24];
    s32 param_24;
    u8 pad_28[0x14];
    s32 flags;
    f32 color_r;
    f32 color_g;
    f32 color_b;
    f32 intensity;
    s32 mode;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    s32 owner_param;
} UiEffectNode;

typedef struct UiItemCatalogEntry {
    u32 asset_id;
    f32 scale;
    u8 tex_page;
    u8 tex_sub_id;
    u8 kind;
    u8 pad_0B;
    u8 item_id;
    u8 flags;
    u8 pad_0E[2];
} UiItemCatalogEntry;

typedef struct UiHudState {
    u8 flags;
    u8 pad_01;
    s16 counter_02;
    f32 float_04;
    u8 pad_08[0x0D];
    u8 mode;
    u8 pad_16[2];
    s32 param;
    s16 cur_duration;
    s16 init_duration;
    s16 step_count;
    u8 pad_22[2];
    f32 progress;
} UiHudState;

typedef struct UiHudController {
    u8 pad_00[0x60];
    UiHudState *sub_state;
    u8 pad_64[0x09];
    u8 active;
    u8 pad_6E[2];
    UiHudState *hud_state;
} UiHudController;

#endif /* UI_MENU_AND_FRONTEND_EPSILON_H */
