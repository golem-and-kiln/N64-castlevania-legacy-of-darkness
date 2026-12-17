#ifndef WORLD_SCENE_AND_COLLISION_IOTA_H
#define WORLD_SCENE_AND_COLLISION_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct IotaVfxTransform {
    u8 pad_00[0x18];
    s32 color_handle;
    void *anim_handle;
    u8 pad_20[0x3E];
    s16 yaw;
    u8 pad_60[0x08];
    Vec3f scale;
    u8 pad_74[0x34];
    Vec3f world_pos;
} IotaVfxTransform;

typedef struct IotaVfxSprite {
    u8 pad_00[0x1C];
    IotaVfxTransform *model;
} IotaVfxSprite;

typedef struct IotaVfxBeam {
    u16 flags;
    u16 beam_mode;
    u8 pad_04[2];
    s16 damage_or_param;
    u8 pad_08[2];
    u16 render_flags;
    u8 pad_0C[0x54];
    f32 min_width;
    f32 max_width;
    u8 pad_68[0x08];
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f dir_vec;
    f32 thickness;
    f32 length;
} IotaVfxBeam;

typedef struct IotaVfxState {
    u8 pad_00[0x04];
    IotaVfxSprite *primary;
    IotaVfxSprite *sub_sprites[4];
    IotaVfxSprite *beam_sprite;
    f32 base_scale;
    f32 duration;
    u8 beam_variant;
    u8 pad_25[3];
    f32 beam_param;
    IotaVfxBeam *beams[4];
    s32 primary_color;
    s32 sub_color;
    s32 beam_color_a;
    s32 beam_color_b;
} IotaVfxState;

typedef struct IotaVfxHost {
    u8 pad_00[0x0E];
    u16 elapsed_frames;
    u8 pad_10[0x0C];
    s32 sprite_context;
    u8 pad_20[0x54];
    u8 completed_count;
} IotaVfxHost;

#endif /* WORLD_SCENE_AND_COLLISION_IOTA_H */
