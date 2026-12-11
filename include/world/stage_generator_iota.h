#ifndef WORLD_STAGE_GENERATOR_IOTA_H
#define WORLD_STAGE_GENERATOR_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

#define STAGE_ZONE_COUNT 9

typedef struct StageZoneBounds {
    u8 pad_00[0x18];
    f32 size_x;
    u8 pad_1C[4];
    f32 size_z;
} StageZoneBounds;

typedef struct StageZoneEntry {
    StageZoneBounds *bounds;
    u8 pad_04[8];
    Vec3f center;
    u8 pad_18[0x3C];
} StageZoneEntry;

#endif /* WORLD_STAGE_GENERATOR_IOTA_H */
