#ifndef WORLD_SCENE_AND_COLLISION_ZETA_H
#define WORLD_SCENE_AND_COLLISION_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct WorldColEffectPreset {
    u32 flags;
    u32 words[9];
} WorldColEffectPreset;

typedef struct SceneAndCollisionWorldColSpriteNode {
    u8 pad_00[4];
    u32 flags;
    u8 pad_08[6];
    u16 age;
    u8 pad_10[12];
    void *target;
    u8 pad_20[50];
    u16 duration;
    u16 start_tick;
    u8 pad_56[6];
    Vec3f scale_vec;
} SceneAndCollisionWorldColSpriteNode;

typedef struct WorldColModelNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[20];
    s32 color_18;
    s32 color_1C;
    u8 pad_20[8];
    u16 step_index;
    u8 pad_2A[38];
    Vec3f pos;
    u8 pad_5C[12];
    Vec3f scale;
    u8 pad_74[4];
    u32 matrix_words[12];
    Vec3f alt_pos;
} WorldColModelNode;

typedef struct WorldColBeamData {
    u8 pad_00[4];
    u32 flags;
    Vec3f offset;
    Vec3f pos_14;
    Vec3f pos_20;
    Vec3f pos_2C;
    void *owner;
    u8 pad_3C[8];
    f32 rate;
    f32 lifetime;
    u8 pad_4C[11];
    s8 mode;
    u8 state;
    u8 pad_59;
    u8 blend_sum;
    u8 pad_5B;
} WorldColBeamData;

typedef struct WorldColTrackData {
    u8 pad_00[4];
    f32 scale;
    s16 alpha;
    s16 pad_0A;
    f32 speed;
    void *target_pos;
} WorldColTrackData;

typedef struct SceneAndCollisionWorldColOrbData {
    u8 pad_00[8];
    u32 flags;
    u8 pad_0C[8];
    f32 base_y;
    u8 pad_18[8];
    s16 angle;
    u8 kind;
    u8 sub_kind;
} SceneAndCollisionWorldColOrbData;

#endif /* WORLD_SCENE_AND_COLLISION_ZETA_H */
