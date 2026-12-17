#ifndef CORE_MATH_AND_LISTS_ETA_H
#define CORE_MATH_AND_LISTS_ETA_H

#include "common.h"
#include "types/cvl_math.h"

#define CVL_ANGLE_HALF_TURN    0x7FFF
#define CVL_KEYFRAME_FLAG_LOOP 0x2000U
#define CVL_SCALE_DIVISOR      100.0f

/* Node layout with flags at 0x02, interpolated vector at 0x50, and target rotation at 0x62 */
typedef struct CvlPoseTargetNode {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x4C];
    Vec3f vec_50;
    u8 pad_5C[6];
    Vec3s vec_62;
} CvlPoseTargetNode;

/* 8-byte keyframe entry: 3x s16 components followed by a 16-bit control/loop flag */
typedef struct CvlAnimKeyframe {
    Vec3s value;
    u16 flags;
} CvlAnimKeyframe;

/* Animation track state passed to keyframe lookup */
typedef struct CvlAnimTrackState {
    u8 pad_00[3];
    u8 keyframe_index;
    u8 frame_timer;
    u8 frame_duration;
    u8 pad_06[2];
    CvlAnimKeyframe *keyframes;
} CvlAnimTrackState;

/* Pair of keyframe stream cursors stored in work memory */
typedef struct CvlKeyframeCursorPair {
    CvlAnimKeyframe *first;
    CvlAnimKeyframe *second;
} CvlKeyframeCursorPair;

#endif /* CORE_MATH_AND_LISTS_ETA_H */
