#ifndef GFX_EFFECTS_AND_PARTICLES_ZETA_H
#define GFX_EFFECTS_AND_PARTICLES_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Figure node used by VFX motion and terrain probes. */
typedef struct GfxVfxFigureNode {
    s16 flags;
    s16 kind;
    u32 words_04[4];
    struct GfxVfxFigureNode *sub_node;
    u32 words_18[14];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
} GfxVfxFigureNode;

/* Offset vector referenced by an owner work block. */
typedef struct GfxVfxWorkOffsetVec {
    u32 words_00[4];
    Vec3f offset;
} GfxVfxWorkOffsetVec;

/* Work buffer attached to a VFX owner object. */
typedef struct GfxVfxOwnerWork {
    u32 header_word;
    GfxVfxWorkOffsetVec *offset_vec;
    u8 slot_a[0xD4];
    u8 slot_b[4];
} GfxVfxOwnerWork;

/* Owner object passed into VFX motion and collision helpers. */
typedef struct GfxVfxOwner {
    u32 words_00[9];
    GfxVfxFigureNode *figure;
    u32 words_28[3];
    GfxVfxOwnerWork *work_data;
} GfxVfxOwner;

/* Sub-slot inside the secondary animation channel. */
typedef struct GfxVfxAnimSlot {
    u8 data_00[6];
    u8 slot_param_a;
    u8 slot_param_b;
    u8 data_08[0x14];
} GfxVfxAnimSlot;

/* Primary animation channel header. */
typedef struct GfxVfxPrimaryChannel {
    u16 flags;
    u8 slot_id;
    u8 pad_03;
    u32 words_04[15];
} GfxVfxPrimaryChannel;

/* Secondary animation channel header with dual sub-slots. */
typedef struct GfxVfxSecondaryChannel {
    u8 flags;
    u8 pad_01[7];
    GfxVfxAnimSlot slot_a;
    GfxVfxAnimSlot slot_b;
} GfxVfxSecondaryChannel;

/* Sorted animation track descriptor entry. */
typedef struct GfxVfxTrackEntry {
    s32 key;
    u32 words_04[5];
} GfxVfxTrackEntry;

/* Command record returned by lookup-table dispatch. */
typedef struct EffectsAndParticlesGfxVfxLookupEntry {
    u32 flags;
    u32 pad_04;
    u16 pad_08;
    s8 param_a;
    u8 slot_id;
    s32 track_key;
    s32 track_param;
    f32 scale_factor;
} EffectsAndParticlesGfxVfxLookupEntry;

/* Track selection result block. */
typedef struct GfxVfxTrackResult {
    u32 words[4];
    void *owner_ref;
} GfxVfxTrackResult;

/* Motion, gravity, and terrain-probe state block. */
typedef struct GfxVfxMotionState {
    GfxVfxTrackEntry *tracks;
    GfxVfxPrimaryChannel primary_anim;
    GfxVfxSecondaryChannel secondary_anim;
    s32 primary_result;
    s32 secondary_result;
    u8 blend_max;
    u8 blend_step;
    u8 pad_8e[2];
    u32 flags_90;
    Vec3f vel;
    u32 pad_a0;
    u32 flags_a4;
    u32 flags_a8;
    u32 pad_ac;
    s16 yaw_b0;
    s16 yaw_b2;
    u8 pad_b4[8];
    f32 ground_offset;
    f32 dist_remaining;
    f32 gravity;
    f32 move_speed;
    f32 step_height;
    f32 surface_val;
} GfxVfxMotionState;

/* Stack-allocated terrain raycast and probe result buffer. */
typedef struct GfxVfxCollisionResult {
    u32 hit_flags;
    u16 *surface_a;
    u32 pad_08;
    f32 height_a;
    u8 pad_10[0x34];
    f32 slope_a;
    u8 pad_48[0x1C];
    u16 *surface_b;
    u32 pad_68;
    f32 height_b;
    u8 pad_70[0x34];
    f32 slope_b;
    u8 pad_a8[0xE4];
} GfxVfxCollisionResult;

#endif /* GFX_EFFECTS_AND_PARTICLES_ZETA_H */
