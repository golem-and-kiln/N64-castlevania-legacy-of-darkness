#ifndef ACTOR_ENTITY_BEHAVIOR_EPSILON_H
#define ACTOR_ENTITY_BEHAVIOR_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

/* Scene-graph figure/model node layout used by behavior epsilon effects */
typedef struct ActorEpsilonFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x30];
    u32 tex_offset_a;
    u32 tex_offset_b;
    u32 dl_offset;
    u32 mat_index;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[6];
    Vec3f scale;
    u8 pad_74[0x34];
    Vec3f world_pos;
} ActorEpsilonFigure;

/* Sprite/effect node managed by behavior epsilon routines */
typedef struct ActorEpsilonSprite {
    u8 pad_00[0x0C];
    s16 timer;
    u8 pad_0E[0x0E];
    ActorEpsilonFigure *figure;
    u8 pad_20[0x3C];
    Vec3f scale;
    u8 pad_68[0x0C];
    u8 state;
} ActorEpsilonSprite;

/* Per-instance tracking block attached via UiSprite_Step_0162 */
typedef struct ActorEpsilonExtra {
    u32 pad_00;
    u32 flags;
    void *owner;
    Vec3f target_pos;
    f32 param;
    f32 progress;
    f32 duration;
    f32 pad_24;
    f32 threshold;
    f32 rates[6];
} ActorEpsilonExtra;

/* 56-byte color/palette pair table entry for multi-part spawn effects */
typedef struct ActorEpsilonPaletteEntry {
    s32 color_a0;
    s32 color_a1;
    s32 color_b0;
    s32 color_b1;
    s32 color_c0;
    s32 color_c1;
    s32 color_d0;
    s32 color_d1;
    s32 color_e0;
    s32 color_e1;
    s32 color_f0;
    s32 color_f1;
    s32 color_g0;
    s32 color_g1;
} ActorEpsilonPaletteEntry;

/* 40-byte sprite descriptor template copied onto the stack */
typedef struct ActorEpsilonEffectDesc {
    u32 words[10];
} ActorEpsilonEffectDesc;

/* 8-byte integer coordinate offset entry */
typedef struct ActorEpsilonOffsetPair {
    s32 x;
    s32 y;
} ActorEpsilonOffsetPair;

typedef void (*ActorEpsilonStateFn)(void *node);

#endif /* ACTOR_ENTITY_BEHAVIOR_EPSILON_H */
