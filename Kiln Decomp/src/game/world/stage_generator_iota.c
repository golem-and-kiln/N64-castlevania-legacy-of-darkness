/* World stage zone bounds and active sector containment checks. */

#include "game_api.h"
#include "world/stage_generator_iota.h"

s32 WorldGen_Leaf_0211(void *pos_ptr, f32 scale) {
    const Vec3f *pos = pos_ptr;
    void *extents_raw = &gWorkMem_0331;
    const Vec3f *extents = extents_raw;
    void *zones_raw = &gWorkMem_0332;
    const StageZoneEntry *zones = zones_raw;
    const StageZoneEntry *zone;
    s32 zone_index = 0;
    f32 half_x;
    f32 half_y;
    f32 half_z;
    f32 min_x;
    f32 max_x;
    f32 min_y;
    f32 max_y;
    f32 min_z;
    f32 max_z;

    memcpy(&zone_index, &gWorkMem_0330, sizeof(zone_index));
    if (zone_index < 0) {
        return 0;
    }

    zone = &zones[zone_index];
    half_x = extents->x * scale;
    half_y = extents->y * scale;
    half_z = extents->z * scale;

    min_x = zone->center.x - half_x;
    max_x = zone->center.x + half_x;
    min_y = zone->center.y - half_y;
    max_y = zone->center.y + half_y;
    min_z = zone->center.z - half_z;
    max_z = zone->center.z + half_z;

    if ((pos->x < min_x) || (max_x < pos->x)) {
        return 0;
    }
    if ((pos->y < min_y) || (max_y < pos->y)) {
        return 0;
    }
    if ((pos->z < min_z) || (max_z < pos->z)) {
        return 0;
    }
    return 1;
}

s32 WorldGen_Leaf_0212(void *pos_ptr) {
    const Vec3f *pos = pos_ptr;
    void *zones_raw = &gWorkMem_0332;
    const StageZoneEntry *zones = zones_raw;
    s32 i;

    for (i = 0; i < STAGE_ZONE_COUNT; i++) {
        const StageZoneBounds *bounds = zones[i].bounds;
        f32 min_x = (f32)((f64)zones[i].center.x - ((f64)bounds->size_x * 0.5));
        f32 max_x = (f32)((f64)zones[i].center.x + ((f64)bounds->size_x * 0.5));

        if ((min_x <= pos->x) && (pos->x < max_x)) {
            f32 min_z = (f32)((f64)zones[i].center.z - ((f64)bounds->size_z * 0.5));
            f32 max_z = (f32)((f64)zones[i].center.z + ((f64)bounds->size_z * 0.5));

            if ((min_z <= pos->z) && (pos->z < max_z)) {
                return i;
            }
        }
    }

    return -1;
}
