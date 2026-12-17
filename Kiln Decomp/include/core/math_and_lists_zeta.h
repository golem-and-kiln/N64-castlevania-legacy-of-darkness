#ifndef CORE_MATH_AND_LISTS_ZETA_H
#define CORE_MATH_AND_LISTS_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

#define CVL_COLOR_KEYFRAME_LOOP_BIT 0x20000000U

typedef struct CvlColorNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x58];
    Vec3s primary_color;
    Vec3s secondary_color;
} CvlColorNode;

typedef struct CvlColorTrack {
    u8 pad_00[3];
    u8 keyframe_index;
    u8 elapsed;
    u8 duration;
    u8 stride;
    u8 pad_07[5];
    u32 *keyframes;
} CvlColorTrack;

#endif /* CORE_MATH_AND_LISTS_ZETA_H */
