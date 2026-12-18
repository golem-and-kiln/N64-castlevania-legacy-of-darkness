#ifndef STAGE_LAVA_BLADE_ALPHA_H
#define STAGE_LAVA_BLADE_ALPHA_H

#include "types/cvl_math.h"

typedef struct StageLavaBladeAnchor {
    u8 header_pad[0x50];
    Vec3f pos;
} StageLavaBladeAnchor;

typedef struct StageLavaBladeEmitter {
    u8 header_pad[0x24];
    StageLavaBladeAnchor *anchor;
    u8 mid_pad[0x10];
    f32 base_y;
} StageLavaBladeEmitter;

#endif /* STAGE_LAVA_BLADE_ALPHA_H */
