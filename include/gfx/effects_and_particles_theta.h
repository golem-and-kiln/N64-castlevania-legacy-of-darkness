#ifndef GFX_EFFECTS_AND_PARTICLES_THETA_H
#define GFX_EFFECTS_AND_PARTICLES_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct VfxPartSubInfo {
    s16 type_flags;
    u16 pad_02[2];
    s16 power;
} VfxPartSubInfo;

typedef struct VfxHitboxVariantA {
    u16 cur_flags;
    u16 prev_flags;
    s16 pad_44;
    s16 damage;
    u16 pad_48;
    u8 effect_id;
    u8 pad_4B;
} VfxHitboxVariantA;

typedef struct VfxHitboxVariantB {
    u32 pad_40;
    u16 cur_flags;
    u16 prev_flags;
    u16 pad_48;
    s16 damage;
    s32 effect_id;
} VfxHitboxVariantB;

typedef struct VfxHitboxData {
    s16 type_flags;
    u16 pad_02[3];
    s16 remaining_hp;
    u16 pad_0A[9];
    VfxPartSubInfo *part_info;
    u32 pad_20;
    Vec3f center;
    u32 pad_30[4];
    union {
        VfxHitboxVariantA compact;
        VfxHitboxVariantB full;
    } mode;
} VfxHitboxData;

typedef struct VfxHitboxHolder {
    u32 flags;
    VfxHitboxData *target;
} VfxHitboxHolder;

typedef struct VfxFigureNode {
    s16 type_flags;
    u16 flags;
    u32 attr_flags;
    struct VfxFigureNode *parent;
    void *owner_link;
    struct VfxFigureNode *next_sibling;
    struct VfxFigureNode *first_child;
    u8 pad_18[3];
    u8 alpha;
    void *draw_list;
    u32 pad_20[6];
    u32 phys_addr_lo;
    u32 phys_addr_hi;
    u32 pad_40[4];
    Vec3f world_pos;
    s16 pad_5C;
    s16 yaw;
    u32 pad_60[18];
    Vec3f ref_pos;
} VfxFigureNode;

typedef struct VfxActorNode {
    u32 pad_00[2];
    u8 state_a[6];
    u8 state_b[22];
    VfxFigureNode *figure;
    u32 pad_28[3];
    VfxHitboxHolder *hitbox_holder;
    u32 pad_38[28];
    u8 pad_A8[3];
    u8 hit_flags;
} VfxActorNode;

typedef struct VfxFigurePtrSlot {
    VfxFigureNode *node;
} VfxFigurePtrSlot;

#endif /* GFX_EFFECTS_AND_PARTICLES_THETA_H */
