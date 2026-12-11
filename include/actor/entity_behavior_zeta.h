#ifndef ACTOR_ENTITY_BEHAVIOR_ZETA_H
#define ACTOR_ENTITY_BEHAVIOR_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct ZetaFigNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct ZetaFigNode *parent;
    void *owner_link;
    struct ZetaFigNode *next_sibling;
    struct ZetaFigNode *first_child;
    u8 color0_rgb[3];
    u8 color0_alpha;
    u8 color1_rgb[3];
    u8 color1_alpha;
    u8 pad_20[0x14];
    u32 seg_asset_ptr;
    u32 pad_38;
    u32 dl_offset;
    u32 render_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    void *extra_ptr;
    u8 pad_78[0x30];
    Vec3f world_pos;
} ZetaFigNode;

typedef struct ZetaEffectObj {
    u8 pad_00[0x0C];
    u16 timer;
    u8 pad_0E[0x0E];
    ZetaFigNode *fig;
    u8 pad_20[0x04];
    ZetaFigNode *owner_fig;
    u8 pad_28[0x4C];
    u8 phase;
} ZetaEffectObj;

typedef struct ZetaParticleObj {
    u8 pad_00[0x52];
    u16 duration;
    u8 pad_54[0x08];
    Vec3f scale;
} ZetaParticleObj;

typedef struct ZetaEffectDataA {
    u32 reserved_00;
    u32 flags;
    ZetaFigNode *parent_fig;
    Vec3f base_offset;
    f32 scale_base;
    f32 progress;
    f32 reserved_20;
    f32 angle_metric;
    f32 segment_scales[16];
} ZetaEffectDataA;

typedef struct ZetaEffectDataB {
    u32 reserved_00;
    u32 flags;
    ZetaFigNode *trail_root;
    ZetaFigNode *core_fig;
    ZetaEffectObj *aura_sprite;
} ZetaEffectDataB;

typedef struct ZetaRayHit {
    u32 flags;
    u16 *surface_flags;
    u8 payload[0x1A8];
} ZetaRayHit;

typedef struct ZetaSpriteParams {
    u32 words[10];
} ZetaSpriteParams;

typedef struct ZetaBoneScale {
    f32 xz;
    f32 y;
} ZetaBoneScale;

typedef struct ZetaGameStateHead {
    s16 state_00;
    s16 state_02;
    s16 state_04;
    s16 state_06;
    f32 frame_rate;
} ZetaGameStateHead;

typedef void (*ZetaPhaseFn)(void *);

#endif /* ACTOR_ENTITY_BEHAVIOR_ZETA_H */
