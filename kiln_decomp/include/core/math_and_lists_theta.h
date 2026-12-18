#ifndef CORE_MATH_AND_LISTS_THETA_H
#define CORE_MATH_AND_LISTS_THETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Packed 64-bit fixed-point 3D vector (20-bit X, 20-bit Y, 20-bit Z) */
typedef struct CvlThetaPackedVec {
    s32 word0;
    u32 word1;
} CvlThetaPackedVec;

/* Scene/material animation target node with per-slot words and shorts */
typedef struct CvlThetaNode {
    u16 type_flags;
    u16 active_mask;
    u32 attr_flags;
    struct CvlThetaNode *parent;
    struct CvlThetaNode *next_sibling;
    struct CvlThetaNode *first_child;
    void *user_data;
    s32 slot_words[4];
    s16 slot_shorts[20];
    Vec3f pos;
} CvlThetaNode;

/* Keyframe interpolation state for color/parameter tracks */
typedef struct CvlInterpState {
    u8 flags;
    u8 state_pad;
    u8 speed;
    u8 keyframe_index;
    u8 progress;
    u8 duration;
    u8 stride;
    u8 group_mask;
    u32 *keyframes;
} CvlInterpState;

#endif /* CORE_MATH_AND_LISTS_THETA_H */
