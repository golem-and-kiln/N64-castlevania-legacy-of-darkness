#ifndef ACTOR_ENTITY_BEHAVIOR_GAMMA_H
#define ACTOR_ENTITY_BEHAVIOR_GAMMA_H

#include "types/cvl_structs.h"

/* Axis selector for scale growth completion check. */
typedef enum ActorGammaAxisMode {
    ACTOR_GAMMA_AXIS_X = 0,
    ACTOR_GAMMA_AXIS_Y = 1,
    ACTOR_GAMMA_AXIS_Z = 2
} ActorGammaAxisMode;

/* Timing fields read from the global game state for scaling speed. */
typedef struct ActorGammaGameTiming {
    s16 mode;
    s16 submode;
    f32 frame_scale_num;
    f32 frame_scale_den;
} ActorGammaGameTiming;

/* Per-axis scale growth parameters attached to an effect sprite body. */
typedef struct ActorGammaScaleGrow {
    s32 reserved_00;
    f32 rate_x;
    f32 rate_y;
    f32 rate_z;
    f32 finished;
    f32 target_scale;
    s32 axis_mode;
} ActorGammaScaleGrow;

/* Sprite body layout containing transform vectors and scale growth state. */
typedef struct ActorGammaSpriteBody {
    u8 body_header[0x5C];
    Vec3s rot;
    u8 rot_pad[6];
    Vec3f scale;
    s32 reserved_74;
    ActorGammaScaleGrow scale_grow;
} ActorGammaSpriteBody;

/* Effect sprite node header used by actor scale and orientation helpers. */
typedef struct ActorGammaSpriteNode {
    u32 type_flags;
    u32 attr_flags;
    u8 node_links[0x14];
    ActorGammaSpriteBody *body;
} ActorGammaSpriteNode;

#endif /* ACTOR_ENTITY_BEHAVIOR_GAMMA_H */
