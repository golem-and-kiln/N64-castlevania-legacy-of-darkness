#ifndef ACTOR_ENTITY_BEHAVIOR_ALPHA_H
#define ACTOR_ENTITY_BEHAVIOR_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Extended figure/model node used by particle trail and sprite helpers */
typedef struct ActorFigureModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    u8 pad_08[0x10];
    u32 color_a;
    u32 color_b;
    u8 pad_20[0x08];
    u16 anim_frame;
    u16 pad_2A;
    u8 pad_2C[0x08];
    u32 palette_offset;
    u32 pad_38;
    u32 draw_list;
    s32 render_mode;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    u8 pad_74[0x34];
    f32 world_x;
    f32 world_y;
    f32 world_z;
} ActorFigureModel;

/* Segment 0x06 animation header (frame count at +0x06) */
typedef struct ActorSeg06Header {
    u16 header_00;
    u16 header_02;
    u16 header_04;
    u16 frame_count;
} ActorSeg06Header;

/* Sprite / particle behavior node */
typedef struct ActorVfxNode {
    u16 kind_id;
    u16 node_flags;
    u32 state_flags;
    u8 pad_08[0x14];
    void *data;
    u8 pad_20[0x54];
    u8 state_index;
    u8 pad_75[3];
} ActorVfxNode;

/* Trail controller extra block */
typedef struct ActorTrailController {
    u32 header;
    f32 prev_x;
    f32 prev_z;
    f32 timer;
    f32 pad_10;
    f32 interval;
    u32 pad_18;
    ActorFigureModel *target_fig;
    ActorFigureModel *trail_figs[7];
    f32 trail_scales[7];
} ActorTrailController;

/* Ambient effect controller extra block */
typedef struct ActorAmbientController {
    u32 header;
    s16 kind;
    s16 pad_06;
    f32 interval;
    f32 elapsed;
    f32 phase;
    f32 origin_x;
    f32 origin_z;
    f32 dt;
    f32 param_20;
    f32 param_24;
    f32 param_28;
    f32 param_2C;
    f32 param_30;
    f32 param_34;
} ActorAmbientController;

/* Trail emitter and child particle parameters */
typedef struct ActorTrailParams {
    u8 pad_00[0x78];
    Vec3f dir;
    f32 kind_val;
    f32 spawn_rate;
    f32 speed;
    f32 spread;
    f32 duration;
} ActorTrailParams;

/* Burst particle parameters */
typedef struct ActorBurstParams {
    u8 pad_00[0x78];
    Vec3f dir;
    f32 speed;
    f32 spread;
    f32 gravity;
} ActorBurstParams;

/* Timing and segment-base view of gGameState */
typedef struct ActorGameTimingView {
    u32 header_00;
    f32 dt_num;
    f32 dt_den;
    f32 frame_scale;
    u8 pad_10[0x828];
    s32 seg06_base;
} ActorGameTimingView;

typedef void (*ActorStateDispatchFn)(void *);

#endif /* ACTOR_ENTITY_BEHAVIOR_ALPHA_H */
