#ifndef GFX_DISPLAY_LIST_AND_MODEL_THETA_H
#define GFX_DISPLAY_LIST_AND_MODEL_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*GfxModelThetaStateFn)(void *);

typedef struct GfxModelThetaFigure {
    u8 pad_00[0x50];
    u8 render_data[0x0E];
    s16 angle_5E;
} GfxModelThetaFigure;

typedef struct GfxModelThetaBody {
    u32 flags;
    u32 attr_flags;
    u8 pad_08[0x08];
    s32 action_code;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f vel;
    f32 pad_38;
    f32 scale;
    u8 pad_40[0x10];
    u8 transform_block[0x90];
    s16 anim_id;
    s16 anim_status;
    u8 pad_E4[0x0C];
    s16 timer_f0;
    s16 pad_F2;
    s16 timer_f4;
    u8 pad_F6[0x1A];
    s32 fade_val;
    u8 pad_114[0x178];
    f32 dist_threshold;
} GfxModelThetaBody;

typedef struct GfxModelThetaWork {
    u32 flags;
    u32 pad_04;
    GfxModelThetaBody body;
} GfxModelThetaWork;

typedef struct GfxModelThetaNode {
    u8 pad_00[0x08];
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[0x14];
    GfxModelThetaFigure *figure;
    u8 pad_28[0x0C];
    GfxModelThetaWork *work;
} GfxModelThetaNode;

typedef struct GfxModelThetaGameState {
    u8 pad_00[0x08];
    f32 time_scale;
    f32 anim_rate;
    u8 pad_10[0x2866];
    s16 char_index;
} GfxModelThetaGameState;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_THETA_H */
