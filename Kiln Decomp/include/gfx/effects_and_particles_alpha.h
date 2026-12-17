#ifndef GFX_EFFECTS_AND_PARTICLES_ALPHA_H
#define GFX_EFFECTS_AND_PARTICLES_ALPHA_H

#include "types/cvl_math.h"

/* Actor/transform owner reference whose yaw sits at offset 0x5E. */
typedef struct VfxTransformRef {
    u8 reserved_00[0x5E];
    s16 yaw;
} VfxTransformRef;

/* Shared pairwise distance and contact vector scratchpad (0xF8 bytes). */
typedef struct VfxPairHitContext {
    u8 reserved_00[0xCC];
    Vec3f origin;
    Vec3f target;
    Vec3f delta;
    f32 sum_radii;
    f32 distance;
} VfxPairHitContext;

/* Inline-mode hit/hurt payload at offset 0x20 of VfxColliderEntry. */
typedef struct VfxInlineHitState {
    Vec3f hit_pos;
    Vec3f hit_delta;
    f32 hit_dist;
    f32 hit_overlap;
    u16 hit_mask_a;
    u16 prev_hit_mask_a;
    u16 hit_tag;
    s16 hit_val_a;
    s16 hit_val_b;
    u8 hurt_bits;
    u8 hit_bits;
    u16 inline_tag;
    u16 pad_4E;
    u32 pad_50[2];
} VfxInlineHitState;

/* Composite-mode hit/hurt payload at offset 0x20 of VfxColliderEntry. */
typedef struct VfxCompHitState {
    void *hit_sub_node;
    Vec3f hit_pos;
    Vec3f hit_delta;
    f32 hit_dist;
    f32 hit_overlap;
    u16 hit_mask_b;
    u16 prev_hit_mask_b;
    u16 hit_tag;
    s16 hit_val;
    s32 hurt_mask_0;
    s32 hurt_mask_1;
    s32 hit_mask;
} VfxCompHitState;

/* Either a linked def-list pointer or a matching group ID at offset 0x68. */
typedef union VfxDefListOrGroup {
    void *def_list_1;
    s32 group_id;
} VfxDefListOrGroup;

/* Tagged union of inline vs composite hit-tracking fields at offset 0x20. */
typedef union VfxHitStateUnion {
    VfxInlineHitState inline_hit;
    VfxCompHitState comp_hit;
} VfxHitStateUnion;

/* Top-level collider table entry (stride 0x9C bytes). */
typedef struct VfxColliderEntry {
    s16 flags;
    u16 kind_id;
    s16 pad_04;
    s16 sub_id;
    s16 damage_or_priority;
    u16 category_flags;
    u16 pad_0C;
    s16 push_count;
    Vec3f push_accum;
    void *hit_target;
    VfxHitStateUnion hit_state;
    void *rot_owner;
    void *pad_5C;
    void *atk_list_head;
    void *def_list_0;
    VfxDefListOrGroup def_or_group;
    void *push_list_head;
    Vec3f shape_pos_a;
    Vec3f shape_pos_b;
    Vec3f shape_extent;
    f32 radius;
    u32 pad_98;
} VfxColliderEntry;

/* Linked child collider shape node attached to a composite VfxColliderEntry. */
typedef struct VfxColliderSubNode {
    s16 flags;
    u16 kind_id;
    s16 pad_04;
    s16 sub_id;
    s16 damage_or_priority;
    u16 category_flags;
    u16 tag_id;
    s16 pad_0E;
    u32 pad_10[3];
    void *hit_target;
    u32 pad_20[3];
    s32 group_id;
    struct VfxColliderSubNode *next_atk;
    struct VfxColliderSubNode *next_def_0;
    struct VfxColliderSubNode *next_def_1;
    struct VfxColliderSubNode *next_push;
    Vec3f shape_pos_a;
    Vec3f shape_pos_b;
    Vec3f shape_extent;
    f32 radius;
    u32 pad_68;
    void *hit_sub_a;
    Vec3f hit_pos;
    Vec3f hit_delta;
    f32 hit_dist;
    f32 hit_overlap;
    u16 hit_mask;
    u16 hit_tag;
    s16 hit_val_a;
    s16 hit_val_b;
} VfxColliderSubNode;

typedef f32 (*VfxShapeOverlapFn)(void *, void *, s16, s16);

/* Mode selector from bits 9..11 of category_flags in hit-mask mapping. */
typedef enum VfxHitMaskMode {
    VFX_HIT_MODE_LOW_BITS = 0,
    VFX_HIT_MODE_HIGH_BITS = 1,
    VFX_HIT_MODE_BIT_11 = 2,
    VFX_HIT_MODE_BIT_12 = 3,
    VFX_HIT_MODE_BIT_13 = 4,
    VFX_HIT_MODE_BIT_14 = 5
} VfxHitMaskMode;

/* Dispatch selector from bits 9..10 of def_cat in pairwise hit resolution. */
typedef enum VfxResolveDispatchMode {
    VFX_RESOLVE_DISPATCH_0 = 0,
    VFX_RESOLVE_DISPATCH_1 = 1,
    VFX_RESOLVE_DISPATCH_2 = 2,
    VFX_RESOLVE_DISPATCH_3 = 3
} VfxResolveDispatchMode;

#endif /* GFX_EFFECTS_AND_PARTICLES_ALPHA_H */
