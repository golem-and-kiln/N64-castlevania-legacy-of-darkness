#ifndef EFFECTS_AND_PARTICLES_EPSILON_H
#define EFFECTS_AND_PARTICLES_EPSILON_H

#include "types/cvl_math.h"

/* Hit-test result slot populated on stack by GfxRender_Math_0089 (96 bytes each). */
typedef struct GfxVfxRayEntry {
    u32 hit_flags[3];
    u32 padding_0c[15];
    Vec3f pos;
    u32 padding_54[3];
} GfxVfxRayEntry;

typedef struct GfxVfxRayBuffer {
    GfxVfxRayEntry entries[6];
    u32 tail[7];
} GfxVfxRayBuffer;

#endif /* EFFECTS_AND_PARTICLES_EPSILON_H */
