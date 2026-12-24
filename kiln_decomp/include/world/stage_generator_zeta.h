#ifndef WORLD_STAGE_GENERATOR_ZETA_H
#define WORLD_STAGE_GENERATOR_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Global bitmask flag block for world generator state */
typedef struct WorldGenFlagState {
    u8 pad_00[0x1C];
    s32 active_flags;
} WorldGenFlagState;

/* Metadata attached to a world generator entity */
typedef struct WorldGenEntityMeta {
    u8 pad_00[0x18];
    u16 sub_id;
} WorldGenEntityMeta;

/* World generator actor/model entity layout */
typedef struct WorldGenEntity {
    s16 flags;
    u8 pad_02[0x19];
    u8 alpha;
    u8 pad_1C[0x24];
    s32 asset_id;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    s32 (*action_fn)(void *self, void *context);
    s16 facing_yaw;
    u8 pad_66[0x0A];
    WorldGenEntityMeta *metadata;
    void *child_node;
} WorldGenEntity;

/* Vertical bounds and radius used for probe collision checks */
typedef struct WorldGenCollisionBounds {
    u8 pad_00[0x18];
    s16 bottom_y;
    s16 top_y;
    s16 radius;
} WorldGenCollisionBounds;

/* Raw 64-bit display list command pair */
typedef struct StageGeneratorZetaWorldGenGfxCmd {
    u32 hi;
    u32 lo;
} StageGeneratorZetaWorldGenGfxCmd;

/* Position and yaw reference used for relative transform updates */
typedef struct WorldGenTransformRef {
    Vec3f pos;
    s16 rot_x;
    u16 yaw;
} WorldGenTransformRef;

#endif /* WORLD_STAGE_GENERATOR_ZETA_H */
