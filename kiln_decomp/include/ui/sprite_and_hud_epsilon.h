#ifndef UI_SPRITE_AND_HUD_EPSILON_H
#define UI_SPRITE_AND_HUD_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"
#include "types/cvl_structs.h"

/* Target holder referenced by a sprite's auxiliary object at offset 0x34. */
typedef struct UiSpriteAuxTarget {
    u32 reserved_00;
    void *target_obj;
} UiSpriteAuxTarget;

/* Auxiliary object attached to a sprite node (offset 0x14). */
typedef struct UiSpriteAuxObj {
    s16 flags;
    u16 type_flags;
    u32 reserved_04[3];
    void (*callback)(void *);
    u32 reserved_14[4];
    void *figure_ref;
    u32 reserved_28[3];
    UiSpriteAuxTarget *target;
} UiSpriteAuxObj;

/* Sprite asset descriptor linked via figure->asset_desc. */
typedef struct UiSpriteAssetDesc {
    u16 id;
    u16 flags;
    u32 payload[3];
    s16 type_code;
    s16 pad_12;
    u32 packed_dims;
    s32 param_18;
    s32 param_1C;
} UiSpriteAssetDesc;

/* Sprite figure/display-list state block (offset 0x1C of UiSpriteNode). */
typedef struct UiSpriteFigure {
    u32 words_00[8];
    UiSpriteAssetDesc *asset_desc;
    void *extra_ctx;
    u32 words_28[3];
    u32 draw_flags;
    u32 reserved_38;
    u32 seg_offset;
    u32 work_mem;
} UiSpriteFigure;

/* Hierarchical UI sprite node (0x78 bytes in the sprite node pool). */
typedef struct SpriteAndHudUiSpriteNode {
    u32 flags;
    u32 attr_flags;
    s32 active_flag;
    u16 state_counter;
    u16 frame_counter;
    CvlObjectNode *owner_obj;
    UiSpriteAuxObj *aux_obj;
    CvlObjectNode *extra_obj;
    UiSpriteFigure *figure;
    u32 reserved_20;
    struct SpriteAndHudUiSpriteNode *sub_node;
    struct SpriteAndHudUiSpriteNode *first_child;
    struct SpriteAndHudUiSpriteNode *next_sibling;
    struct SpriteAndHudUiSpriteNode *prev_sibling;
    u32 reserved_34[4];
    void (*step_cb)(void *);
    void (*cleanup_cb)(void *);
    u32 reserved_4C[11];
} SpriteAndHudUiSpriteNode;

/* Sprite pool header referenced by gPoolObjectCountPtr. */
typedef struct SpriteAndHudUiSpritePoolHeader {
    u32 max_count;
    u16 flags_04;
    s16 active_count;
    u32 reserved_08;
    SpriteAndHudUiSpriteNode *head;
    SpriteAndHudUiSpriteNode *tail;
} SpriteAndHudUiSpritePoolHeader;

/* Static sprite template table entry (0x28 bytes). */
typedef struct UiSpriteTemplateEntry {
    s32 flags;
    u32 data_04[8];
    s32 init_param;
} UiSpriteTemplateEntry;

/* Static sprite preset table entry (0x0C bytes). */
typedef struct UiSpritePresetEntry {
    s16 sprite_id;
    s16 template_id;
    s32 param_a;
    s32 param_b;
} UiSpritePresetEntry;

/* Render parameters block attached via CoreObj_Step_0067 / GfxVfx_Step_0012. */
typedef struct UiSpriteRenderParams {
    s16 flags_00;
    u16 hit_type;
    u16 param_04;
    s16 damage;
    s16 param_08;
    u16 flags_0A;
    u8 pad_0C;
    u8 draw_mode_0D;
    u8 pad_0E[0x40];
    s16 angle_x;
    s16 angle_y;
    s16 angle_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_width;
    f32 half_length;
} UiSpriteRenderParams;

/* Work entry pair returned by CoreObj_Step_0067. */
typedef struct UiSpriteWorkEntry {
    u32 header_00;
    UiSpriteRenderParams *params;
} UiSpriteWorkEntry;

/* Global sprite manager state located at kFloatConst_0270. */
typedef struct UiSpriteManagerState {
    u32 words_00[3];
    s32 active_attached_count;
} UiSpriteManagerState;

/* Compact sprite slot copy record (offsets 0x1B and 0x28). */
typedef struct UiSpriteSlotInfo {
    u8 pad_00[0x1B];
    u8 primary_alpha;
    u32 pad_1C;
    u8 pad_20[8];
    u16 fig_param_28;
} UiSpriteSlotInfo;

/* Compact sprite link copy record (offsets 0x18, 0x1C, and 0x28). */
typedef struct UiSpriteLinkInfo {
    u8 pad_00[0x18];
    u32 primary_color;
    u32 secondary_color;
    u8 pad_20[8];
    u16 fig_param_28;
} UiSpriteLinkInfo;

#endif /* UI_SPRITE_AND_HUD_EPSILON_H */
