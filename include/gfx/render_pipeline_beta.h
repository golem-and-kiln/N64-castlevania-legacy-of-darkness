#ifndef GFX_RENDER_PIPELINE_BETA_H
#define GFX_RENDER_PIPELINE_BETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum GfxDoorKind {
    GFX_DOOR_KIND_1 = 1,
    GFX_DOOR_KIND_2 = 2,
    GFX_DOOR_KIND_3 = 3,
    GFX_DOOR_KIND_6 = 6,
    GFX_DOOR_KIND_7 = 7
} GfxDoorKind;

typedef enum GfxHudInteractMode {
    GFX_HUD_MODE_1 = 1,
    GFX_HUD_MODE_2 = 2
} GfxHudInteractMode;

typedef struct GfxFigureTransform {
    u8 pad_00[0xA8];
    f32 world_x;
    f32 pad_AC;
    f32 world_z;
} GfxFigureTransform;

typedef struct GfxFigureProxy {
    u8 pad_00[0x14];
    GfxFigureTransform *transform;
    u8 pad_18[0x38];
    Vec3f pos;
    s16 rot_x;
    s16 yaw;
} GfxFigureProxy;

typedef struct GfxActorMotion {
    u32 flags0;
    u32 flags1;
    u8 pad_08[0x0C];
    Vec3f pos;
    u8 pad_20[0x0C];
    Vec3f vel;
    f32 pad_38;
    f32 scale_factor;
    u8 pad_40[0x10];
    u8 anim_state;
    u8 pad_51[0x91];
    s16 door_action;
    u8 pad_E4[0x12];
    s16 disable_flag;
    u8 pad_F8[0x24];
    f32 step_rate_0;
    u8 pad_120[0x04];
    f32 step_rate_1;
    u8 pad_128[0x154];
    s32 ray_mask;
    f32 move_radius;
    u8 pad_284[0x08];
    f32 move_speed;
} GfxActorMotion;

typedef struct GfxActorState {
    u32 flags_00;
    u32 flags_04;
    GfxActorMotion motion;
} GfxActorState;

typedef struct GfxRenderActorObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[0x14];
    GfxFigureProxy *figure;
    u8 pad_28[0x0C];
    GfxActorState *actor_state;
} GfxRenderActorObj;

typedef struct GfxInteractableNode {
    s16 kind;
    u8 pad_02[0x22];
    GfxFigureProxy *figure;
    u8 pad_28[0x14];
    s32 lock_state;
} GfxInteractableNode;

typedef struct GfxHudMonitorState {
    u8 pad_00[0x04];
    u16 active_flag;
    u8 pad_06[0x02];
    u16 mode_flags;
} GfxHudMonitorState;

typedef struct GfxRayHitRecord {
    u32 hit_flags;
    u8 pad_04[0x0C];
    GfxInteractableNode *hit_obj_a;
    f32 hit_nx_a;
    f32 pad_18;
    f32 hit_nz_a;
    u8 pad_20[0x50];
    GfxInteractableNode *hit_obj_b;
    f32 hit_nx_b;
    f32 pad_78;
    f32 hit_nz_b;
} GfxRayHitRecord;

typedef struct GfxParticleDesc {
    u32 flags;
    u32 params[8];
    void *callback;
} GfxParticleDesc;

typedef struct GfxParticleInstance {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    u32 pad_74;
    Vec3f vel;
} GfxParticleInstance;

typedef void (*GfxStateHandlerFn)(void *);

#endif /* GFX_RENDER_PIPELINE_BETA_H */
