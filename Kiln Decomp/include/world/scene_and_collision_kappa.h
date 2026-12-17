#ifndef WORLD_SCENE_AND_COLLISION_KAPPA_H
#define WORLD_SCENE_AND_COLLISION_KAPPA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WorldColCallback)(void *);

struct WorldColFigure;

typedef struct WorldColSparkData {
    struct WorldColFigure *owner;
    f32 speed;
    f32 rise_vel;
    f32 accel_y;
    f32 radius;
    s16 angle;
    u16 pad_16;
    f32 base_y;
} WorldColSparkData;

typedef struct WorldColOrbData {
    struct WorldColFigure *part;
    f32 y_offset;
    f32 size_xz;
    f32 size_y;
    f32 duration;
    f32 fade_rate;
} WorldColOrbData;

typedef struct WorldColFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x0C];
    struct WorldColFigure *next_sibling;
    struct WorldColFigure *first_child;
    void *palette_or_tex;
    u8 pad_1C[0x34];
    Vec3f pos;
    s16 pad_5C;
    s16 rot_y;
    u8 pad_60[0x08];
    Vec3f scale;
    u8 pad_74[0x04];
    union {
        WorldColSparkData spark;
        WorldColOrbData orb;
    } payload;
    u8 pad_94[0x14];
    Vec3f world_pos;
} WorldColFigure;

typedef struct WorldColSpriteNode {
    u8 pad_00[0x0E];
    u16 timer;
    u8 pad_10[0x0C];
    WorldColFigure *model_data;
    u8 pad_20[0x54];
    u8 phase;
    u8 pad_75[3];
} WorldColSpriteNode;

typedef struct WorldColEffectState {
    u8 pad_00[0x04];
    WorldColFigure *owner;
    f32 duration;
    u8 variant;
    u8 pad_0D[3];
    f32 base_y;
    WorldColSpriteNode *ring_sprite;
    WorldColSpriteNode *child_sprites[16];
    s16 angle;
    u16 pad_5A;
    f32 height_threshold;
    u32 primary_color;
    u32 secondary_color;
    f32 unused_68;
} WorldColEffectState;

typedef struct WorldColColorBlock {
    u8 pad_00[0x14];
    u32 color;
} WorldColColorBlock;

typedef struct WorldColGameTiming {
    u32 reserved_00;
    f32 frame_step;
    f32 frame_rate;
} WorldColGameTiming;

typedef struct WorldColOrbSize {
    f32 xz;
    f32 y;
} WorldColOrbSize;

#endif /* WORLD_SCENE_AND_COLLISION_KAPPA_H */
