#ifndef GFX_EFFECTS_AND_PARTICLES_BETA_H
#define GFX_EFFECTS_AND_PARTICLES_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* 3D line segment defined by two endpoints */
typedef struct VfxSegment3f {
    Vec3f pts[2];
} VfxSegment3f;

/* Output buffer for closest-point queries between segments */
typedef struct VfxClosestPairResult {
    u8 pad_00[0xCC];
    Vec3f point_a;
    Vec3f point_b;
} VfxClosestPairResult;

/* Secondary target list node for bounding/center queries */
typedef struct VfxTargetSubNode {
    s16 flags;
    u8 pad_02[0x32];
    struct VfxTargetSubNode *next;
    u8 pad_38[0x08];
    Vec3f pos_a;
    Vec3f pos_b;
} VfxTargetSubNode;

/* Primary target header referenced by figure wrappers */
typedef struct VfxTargetHead {
    s16 flags;
    u8 pad_02[0x62];
    VfxTargetSubNode *sub_list;
    u8 pad_68[0x08];
    Vec3f pos_a;
    Vec3f pos_b;
} VfxTargetHead;

/* Figure wrapper storing the active target header */
typedef struct VfxFigureWrapper {
    u8 pad_00[0x04];
    VfxTargetHead *head;
} VfxFigureWrapper;

/* Scene object wrapper holding a target figure at offset 0x34 */
typedef struct VfxOwnerObj {
    u8 pad_00[0x34];
    VfxFigureWrapper *target;
} VfxOwnerObj;

/* Sprite descriptor referenced by particle emitters */
typedef struct VfxSpriteDataDesc {
    s16 flags;
    u8 pad_02[0x0A];
    s16 sprite_id_a;
    u8 pad_0E[0x3E];
    s16 sprite_id_b;
} VfxSpriteDataDesc;

/* Payload container referenced by single-part emitters */
typedef struct VfxSpriteDataHolder {
    u8 pad_00[0x2C];
    void *payload;
} VfxSpriteDataHolder;

/* Linked particle/sprite sub-part node */
typedef struct VfxPartNode {
    s16 flags;
    u8 pad_02[0x2A];
    void *payload;
    u8 pad_30[0x04];
    struct VfxPartNode *next_primary;
    struct VfxPartNode *next_secondary;
    u8 pad_3C[0x30];
    VfxSpriteDataDesc *desc;
    Vec3f pos;
    Vec3f rot;
    f32 scale_a;
    f32 scale_b;
    u16 anim_id;
    u16 draw_flags;
} VfxPartNode;

/* Standard particle/sprite emitter descriptor */
typedef struct VfxEffectEmitter {
    s16 flags_00;
    u8 pad_02[0x02];
    u16 param_04;
    u8 pad_06[0x04];
    u16 mode_flags;
    u8 pad_0C[0x01];
    u8 slot_idx;
    u8 pad_0E[0x0E];
    VfxSpriteDataDesc *desc;
    VfxSpriteDataHolder *holder;
    Vec3f pos;
    Vec3f rot;
    f32 scale_a;
    f32 scale_b;
    u16 param_44;
    u8 pad_46[0x02];
    u16 draw_flags;
    u8 pad_4A[0x02];
    u32 primary_mask;
    u32 secondary_mask;
    u8 pad_54[0x04];
    void *ctx_58;
    u8 pad_5C[0x08];
    VfxPartNode *primary_list;
    VfxPartNode *secondary_list;
} VfxEffectEmitter;

/* Alternate compact emitter descriptor (when flags_00 & 0x1000 is set) */
typedef struct VfxEffectEmitterAlt {
    s16 flags_00;
    u8 pad_02[0x02];
    u16 param_04;
    u8 pad_06[0x04];
    u16 mode_flags;
    u8 pad_0C[0x01];
    u8 slot_idx;
    u8 pad_0E[0x0E];
    VfxSpriteDataDesc *desc;
    Vec3f pos;
    Vec3f rot;
    f32 scale_a;
    f32 scale_b;
    u16 anim_id;
    u8 pad_42[0x02];
    u16 draw_flags;
    u8 pad_46[0x22];
    void *ctx_68;
} VfxEffectEmitterAlt;

/* Dual-bank bitmask state for edge-triggered queries */
typedef struct VfxInputState {
    s16 flags;
    u8 pad_02[0x3E];
    u16 held_a;
    u16 prev_a;
    u16 held_b;
    u16 prev_b;
} VfxInputState;

/* Waypoint pathfinding and collision avoidance state */
typedef struct VfxPathTracker {
    Vec3f current_pos;
    s16 state;
    s16 param_0e;
    s16 flags;
    s16 initialized;
    s16 pad_14;
    s16 count;
    Vec3f waypoints[8];
    f32 step_dist;
    f32 step_dist_sq;
    f32 probe_height;
    Vec3f *start_pos;
    Vec3f *target_pos;
} VfxPathTracker;

/* Strided collision probe hit entry */
typedef struct VfxRayHitEntry {
    s16 hit_flag;
    u8 pad_02[0xC6];
} VfxRayHitEntry;

/* Collision probe result buffer returned by WorldMech_Math_0181 */
typedef struct VfxRayHitBuffer {
    u8 pad_00[0x290];
    VfxRayHitEntry entries[3];
} VfxRayHitBuffer;

/* Sprite table lookup modes (indices 1..5 from table entry +0x0C) */
typedef enum VfxSpriteSlotMode {
    VFX_SLOT_MODE_1 = 1, /* selects base + state_field_2B62 * 2 */
    VFX_SLOT_MODE_2 = 2, /* selects base + state_field_2B62 * 2 + 1 */
    VFX_SLOT_MODE_3 = 3, /* selects +1 offset when char_overlay_index == 2 */
    VFX_SLOT_MODE_4 = 4, /* selects +1 offset when char_overlay_index == 3 */
    VFX_SLOT_MODE_5 = 5  /* alternates parity via cycle counter + state_field_2B66 * 2 */
} VfxSpriteSlotMode;

/* Lookup table record for effect/particle registration */
typedef struct VfxLookupEntry {
    u32 flags;
    u8 pad_04[0x14];
    void *key;
} VfxLookupEntry;

#endif /* GFX_EFFECTS_AND_PARTICLES_BETA_H */
