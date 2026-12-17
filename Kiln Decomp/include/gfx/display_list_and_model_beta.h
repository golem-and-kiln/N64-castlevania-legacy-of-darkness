#ifndef GFX_DISPLAY_LIST_AND_MODEL_BETA_H
#define GFX_DISPLAY_LIST_AND_MODEL_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CvlActorStateSlot {
    u8 step;
    u8 mode;
} CvlActorStateSlot;

typedef struct CvlModelDisplayState {
    u8 pad_00[0x50];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
} CvlModelDisplayState;

typedef struct CvlPlatformMotion {
    u8 pad_00[0x10];
    Vec3f vel;
} CvlPlatformMotion;

typedef struct CvlPhysicsState {
    u32 flags_00;
    u32 flags_04;
    u16 state_flags_08;
    u16 move_flags_0A;
    u16 action_flags_0C;
    u16 pad_0E;
    u32 pad_10;
    Vec3f pos;
    Vec3f step_offset;
    Vec3f vel;
    f32 horiz_speed;
    f32 gravity;
    Vec3f impulse;
    u8 pad_4C[0x8C];
    s16 air_action_counter;
    u8 pad_DA[0x0E];
    s16 slope_timer;
    u8 pad_EA[0x06];
    s16 action_lock;
    u8 pad_F2[0x06];
    s16 landing_state;
    u8 pad_FA[0x16];
    s32 fall_damage;
    u8 pad_114[0x160];
    f32 radius_or_height;
    f32 step_height;
} CvlPhysicsState;

typedef struct CvlPhysicsObj {
    u32 flags;
    CvlPlatformMotion *platform;
    CvlPhysicsState state;
} CvlPhysicsObj;

typedef struct CvlBetaActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CvlActorStateSlot state_stack[3];
    s16 state_depth;
    u8 pad_10[0x14];
    CvlModelDisplayState *model;
    u8 pad_28[0x0C];
    CvlPhysicsObj *phys;
} CvlBetaActor;

typedef struct CvlSurfaceHit {
    u16 *poly;
    u32 pad_04;
    f32 height_delta;
    u32 pad_0C;
    Vec3f normal;
    f32 plane_dist;
} CvlSurfaceHit;

typedef struct CvlCeilingProbeState {
    u32 flags;
    u32 pad_04[2];
    f32 hit_height;
    u32 pad_10;
    Vec3f normal;
    f32 plane_dist;
} CvlCeilingProbeState;

typedef struct CvlGroundProbeState {
    u32 flags;
    CvlSurfaceHit primary_hit;
    u8 pad_24[0x40];
    CvlSurfaceHit secondary_hit;
} CvlGroundProbeState;

typedef struct CvlCameraSlopeContext {
    u8 pad_00[0x22];
    s16 yaw;
    u8 pad_24[0x10];
    f32 frame_scale;
} CvlCameraSlopeContext;

typedef struct CvlGameStateOverlayView {
    u8 pad_00[0x08];
    f32 frame_scale;
    u8 pad_0C[0x2954];
    s32 archive_base;
} CvlGameStateOverlayView;

typedef void (*CvlActorStepFn)(void *);
typedef void (*CvlActorActionFn)(void *, void *, s32);
typedef f32 (*CvlSqrtFn)(f32);
typedef s16 (*CvlAtan2Fn)(f32, f32);
typedef void (*CvlCollisionStepFn)(void *, void *, void *, void *, void *, void *);
typedef void (*CvlCeilProbeFn)(void *, void *, void *);
typedef void (*CvlPushStateFn)(void *, void *, s16);
typedef s32 (*CvlPlatformQueryFn)(void *, void *);
typedef s32 (*CvlActorHookFn)(void *, void *);

#endif /* GFX_DISPLAY_LIST_AND_MODEL_BETA_H */
