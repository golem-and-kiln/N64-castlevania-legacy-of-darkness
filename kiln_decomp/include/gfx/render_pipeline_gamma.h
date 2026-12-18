#ifndef GFX_RENDER_PIPELINE_GAMMA_H
#define GFX_RENDER_PIPELINE_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*GfxGammaStateHandler)(void *node);

typedef struct GfxGammaStateSlot {
    u8 step;
    u8 handler_id;
} GfxGammaStateSlot;

typedef struct GfxGammaFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x0C];
    struct GfxGammaFigure *link_10;
    struct GfxGammaFigure *link_14;
    u32 draw_mode;
    u8 pad_1C[0x08];
    struct GfxGammaFigure *child_fig;
    u8 pad_28[0x14];
    u32 dlist_addr;
    u8 pad_40[0x10];
    Vec3f world_pos;
    u8 pad_5C[0x4C];
    Vec3f anchor_pos;
    u8 pad_B4[0x50];
    f32 base_y;
} GfxGammaFigure;

typedef struct GfxGammaParticleExtra {
    Vec3f vel;
    f32 scale_acc;
} GfxGammaParticleExtra;

typedef struct GfxGammaSpriteData {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x4C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    void *owner_slot;
    Vec3f vel;
} GfxGammaSpriteData;

typedef struct GfxGammaSpriteObj {
    u8 pad_00[0x14];
    struct GfxGammaSpriteObj *inner;
    u8 pad_18[0x38];
    GfxGammaParticleExtra *particle_extra;
} GfxGammaSpriteObj;

typedef struct GfxGammaNode {
    u8 pad_00[0x08];
    GfxGammaStateSlot state_stack[3];
    s16 state_depth;
    GfxGammaStateHandler callback;
    struct GfxGammaNode *parent;
    u8 pad_18[0x0C];
    GfxGammaFigure *figure;
    u8 pad_28[0x0C];
    void *target_or_sprite;
    f32 param_x;
    f32 param_y;
    f32 param_z;
    s32 timer_44;
    s32 timer_48;
} GfxGammaNode;

typedef struct GfxGammaParamNode {
    u8 pad_00[0x34];
    s32 target_param;
    f32 param_x;
    f32 param_y;
    f32 param_z;
    s32 duration;
} GfxGammaParamNode;

typedef struct GfxGammaSpriteInitCfg {
    u32 flags;
    u32 words[8];
    GfxGammaStateHandler update_fn;
} GfxGammaSpriteInitCfg;

typedef struct GfxGammaSpriteSpawnParams {
    u8 pad_00[0x02];
    s16 kind_a;
    u8 pad_04[0x02];
    s16 kind_b;
    u8 pad_08[0x02];
    u16 flags;
    u8 pad_0C[0x54];
    f32 range_val;
    u8 pad_64[0x38];
} GfxGammaSpriteSpawnParams;

typedef struct GfxGammaBatchSlot {
    u32 flags;
    u8 pad_04[0x4A];
    s16 timer;
} GfxGammaBatchSlot;

typedef struct GfxGammaBatchBlock {
    u8 pad_00[0x134];
    GfxGammaBatchSlot slots[4];
} GfxGammaBatchBlock;

typedef struct GfxGammaGameStateView {
    u8 pad_00[0x08];
    f32 frame_scale;
    u8 pad_0C[0x284C];
    u32 flags_2858;
    u8 pad_285C[0xAC];
    u32 flags_2908;
    u8 pad_290C[0x10];
    void *parent_node_291C;
    u8 pad_2920[0x3C];
    GfxGammaFigure *obj_295C;
    GfxGammaFigure *player_2960;
    u8 pad_2964[0x04];
    GfxGammaBatchBlock *batch_2968;
    u8 pad_296C[0x180];
    s16 angle_2AEC;
    u8 pad_2AEE[0x02];
    f32 knockback_horiz_speed;
    f32 knockback_vert_speed;
    s32 knockback_anim_id;
    u16 knockback_sfx_id;
} GfxGammaGameStateView;

#endif /* GFX_RENDER_PIPELINE_GAMMA_H */
