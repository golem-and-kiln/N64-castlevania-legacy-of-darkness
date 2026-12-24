#ifndef UI_SPRITE_AND_HUD_THETA_H
#define UI_SPRITE_AND_HUD_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct UiSpriteSlotEntry {
    u32 header;
    void *target;
} UiSpriteSlotEntry;

typedef struct UiSpriteSlotObj {
    u8 pad_00[0x20];
    u16 active_mask;
    u16 locked_mask;
    u8 pad_24[0x10];
    UiSpriteSlotEntry *entries[16];
} UiSpriteSlotObj;

typedef struct UiSpriteFigureExtra {
    u8 pad_00[0x24];
    s16 *state_ptr;
} UiSpriteFigureExtra;

typedef struct SpriteAndHudUiSpriteFigure {
    s16 type_id;
    u16 flags;
    u8 pad_04[0x0C];
    struct SpriteAndHudUiSpriteFigure *next_sibling;
    struct SpriteAndHudUiSpriteFigure *first_child;
    u8 pad_18[0x0C];
    UiSpriteFigureExtra *extra;
    u8 pad_28[0x28];
    Vec3f local_pos;
    u8 pad_5C[0x4C];
    Vec3f world_pos;
} SpriteAndHudUiSpriteFigure;

typedef struct UiSpriteExtra {
    u8 pad_00[0x08];
    s32 flags;
    f32 extra_val_a;
    f32 extra_val_b;
    Vec3f pos;
    f32 scale;
} UiSpriteExtra;

typedef struct UiSpriteObj {
    u32 flags;
    u32 flags2;
    u8 pad_08[0x08];
    s32 user_value;
    UiSpriteSlotObj *slot_a;
    UiSpriteSlotObj *slot_b;
    SpriteAndHudUiSpriteFigure *figure;
    void *attached_node;
    UiSpriteExtra *extra;
    u8 pad_28[0x1C];
    s32 busy_flag;
    u8 pad_48[0x14];
    Vec3f pos;
    u8 pad_68[0x10];
} UiSpriteObj;

typedef struct UiCoreTreeNode {
    u8 pad_00[0x28];
    struct UiCoreTreeNode *next_sibling;
    struct UiCoreTreeNode *first_child;
} UiCoreTreeNode;

#endif /* UI_SPRITE_AND_HUD_THETA_H */
