#ifndef CORE_MATH_AND_LISTS_BETA_H
#define CORE_MATH_AND_LISTS_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* View of the global game state exposing the scale animation blend factor. */
typedef struct CoreAnimGameState {
    u8 pad_00[0x128];
    f32 anim_blend;
} CoreAnimGameState;

/* Scene-graph node with hierarchical links and interpolated scale vector. */
typedef struct CoreAnimNode {
    s16 flags;
    u16 part_mask;
    u32 attr_flags;
    struct CoreAnimNode *parent;
    void *owner_link;
    struct CoreAnimNode *next_sibling;
    struct CoreAnimNode *first_child;
    void *matrix_ptr;
    void *draw_list;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    void *extra_ptr;
    f32 reserved_44[9];
    Vec3f interp_scale;
} CoreAnimNode;

/* Packed 20-bit fixed-point XYZ scale keyframe plus 4-bit hold count. */
typedef struct CoreScaleKeyframe {
    s32 word0;
    u32 word1;
} CoreScaleKeyframe;

/* Track header preceding a sequence of packed scale keyframes. */
typedef struct CoreScaleTrackHeader {
    u16 flags;
    s16 entry_count;
    u16 reserved_04;
    u16 initial_hold;
} CoreScaleTrackHeader;

/* Scale animation descriptor containing frame interpolation ratio and tracks. */
typedef struct CoreScaleAnimHeader {
    u8 reserved_00[3];
    u8 track_index;
    u8 frame_num;
    u8 frame_den;
    u8 reserved_06[10];
    CoreScaleTrackHeader *tracks;
} CoreScaleAnimHeader;

/* Dual hold-counter state for two-track keyframe blending. */
typedef struct CoreScaleHoldPair {
    u16 hold_a;
    u16 hold_b;
} CoreScaleHoldPair;

/* Dual-keyframe stream state for intra-animation frame interpolation. */
typedef struct CoreScalePairState {
    CoreScaleKeyframe *kf_a;
    CoreScaleKeyframe *kf_b;
    f32 blend;
    u16 hold_a;
    u16 hold_b;
} CoreScalePairState;

/* Timeline / sprite-frame sequence player state. */
typedef struct CoreSeqPlayer {
    u8 flags;
    u8 reserved_01;
    u8 speed;
    u8 frame_index;
    u8 tick;
    u8 duration;
    u8 track_count;
    u8 seq_id;
    void *seq_u16;
    void *seq_u32;
    void *seq_alt;
} CoreSeqPlayer;

#endif /* CORE_MATH_AND_LISTS_BETA_H */
