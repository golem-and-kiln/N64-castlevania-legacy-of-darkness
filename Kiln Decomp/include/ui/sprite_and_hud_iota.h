#ifndef UI_SPRITE_AND_HUD_IOTA_H
#define UI_SPRITE_AND_HUD_IOTA_H

#include "common.h"

/* Local 3D vector types for sprite and particle transforms */
typedef struct UiIotaVec3f {
    f32 x;
    f32 y;
    f32 z;
} UiIotaVec3f;

typedef struct UiIotaVec3s {
    s16 x;
    s16 y;
    s16 z;
} UiIotaVec3s;

/* Sprite render parameter block attached to pool node */
typedef struct UiIotaRenderParams {
    s32 header_words[3];
    f32 primary_scale;
    f32 secondary_scale;
    UiIotaVec3f offset;
    f32 intensity;
} UiIotaRenderParams;

/* Transform container referenced by sprite pool nodes */
typedef struct UiIotaTransform {
    u32 header_words[20];
    UiIotaVec3f pos;
    UiIotaVec3s rot;
    s16 rot_pad;
    s32 extra_word;
    UiIotaVec3f scale;
    u32 middle_words[13];
    UiIotaVec3f alt_pos;
} UiIotaTransform;

/* Pool-managed UI/effect sprite handle */
typedef struct UiIotaSpriteObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u16 state_a;
    u16 state_b;
    u16 angle_step;
    u16 spawn_count;
    void *links[3];
    UiIotaTransform *transform;
    void *prev_link;
    UiIotaRenderParams *render_params;
} UiIotaSpriteObj;

/* Active draw instance created for particle/sprite effects */
typedef struct UiIotaDrawInstance {
    u32 flags;
    u32 header_a;
    u32 header_b;
    u16 anim_frame;
    u16 anim_pad;
    u32 body_words[18];
    u16 angle_rate;
    u16 rate_pad;
    u32 tail_words[6];
    void *owner;
} UiIotaDrawInstance;

#endif /* UI_SPRITE_AND_HUD_IOTA_H */
