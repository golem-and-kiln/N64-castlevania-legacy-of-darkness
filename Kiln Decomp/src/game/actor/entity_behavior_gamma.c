/* Actor effect sprite creation, scale-growth update, and directional orientation helpers. */

#include "game_api.h"
#include "actor/entity_behavior_gamma.h"

#define ACTOR_GAMMA_SCALE_LIMIT 50.0
#define ACTOR_GAMMA_SCALE_LIMIT_F 50.0f
#define ACTOR_GAMMA_RATE_XZ_FACTOR 1.1
#define ACTOR_GAMMA_RATE_Y_FACTOR 1.25
#define ACTOR_GAMMA_FLAG_AUTO_FREE 0x1000U
#define ACTOR_GAMMA_SPAWN_FLAGS 0x20000000

static void ActorGamma_ApplyMatrixRotation(ActorGammaSpriteNode *sprite, f32 matrix[4][4]) {
    Vec3f out_pos;
    Vec3f out_scale;
    Vec3s out_rot;

    CoreObj_Math_0088(matrix, &out_pos, &out_rot, &out_scale);
    sprite->body->rot = out_rot;
}

void * ActorCore_Leaf_0045(void *origin, s16 sprite_id, f32 max_scale, void *target) {
    ActorGammaSpriteNode *sprite = UiSprite_Step_0114(0, sprite_id, sprite_id, origin, NULL, ACTOR_GAMMA_SPAWN_FLAGS);
    void *game_state_raw = &gGameState;
    const ActorGammaGameTiming *timing = game_state_raw;
    ActorGammaSpriteBody *body;
    ActorGammaScaleGrow *grow;
    f32 frame_ratio;

    if (sprite == NULL) {
        return NULL;
    }

    UiSprite_Step_0152(sprite, ActorCore_Leaf_0047);
    UiSprite_Math_0138(sprite, target, CVL_FLAG_HIGH_BIT16);
    UiSprite_Math_0136(sprite, origin, CVL_FLAG_HIGH_BIT16);

    body = sprite->body;
    if (body != NULL) {
        grow = &body->scale_grow;
        grow->target_scale = max_scale;
        grow->finished = 0.0f;
        frame_ratio = timing->frame_scale_num / timing->frame_scale_den;
        grow->rate_x = (f32)(frame_ratio * ACTOR_GAMMA_RATE_XZ_FACTOR);
        grow->rate_y = (f32)(frame_ratio * ACTOR_GAMMA_RATE_Y_FACTOR);
        grow->axis_mode = ACTOR_GAMMA_AXIS_Y;
        grow->rate_z = (f32)(frame_ratio * ACTOR_GAMMA_RATE_XZ_FACTOR);
        return sprite;
    }

    UiSprite_Step_0154(sprite);
    return NULL;
}

s32 ActorCore_Leaf_0046(void *node, f32 rate_x, f32 rate_y, f32 rate_z) {
    ActorGammaSpriteNode *sprite = node;
    ActorGammaScaleGrow *grow = &sprite->body->scale_grow;

    grow->rate_x = rate_x;
    grow->rate_y = rate_y;
    grow->rate_z = rate_z;
    return 0;
}

void ActorCore_Leaf_0047(void *node) {
    ActorGammaSpriteNode *sprite = node;
    ActorGammaSpriteBody *body = sprite->body;
    ActorGammaScaleGrow *grow = &body->scale_grow;
    s32 reached_target = 0;

    if (grow->finished != 0.0f) {
        return;
    }

    body->scale.x *= grow->rate_x;
    body->scale.y *= grow->rate_y;
    body->scale.z *= grow->rate_z;

    if (body->scale.x > ACTOR_GAMMA_SCALE_LIMIT) {
        body->scale.x = ACTOR_GAMMA_SCALE_LIMIT_F;
    }
    if (body->scale.y > ACTOR_GAMMA_SCALE_LIMIT) {
        body->scale.y = ACTOR_GAMMA_SCALE_LIMIT_F;
    }
    if (body->scale.z > ACTOR_GAMMA_SCALE_LIMIT) {
        body->scale.z = ACTOR_GAMMA_SCALE_LIMIT_F;
    }

    switch (grow->axis_mode) {
    case ACTOR_GAMMA_AXIS_X:
        if (grow->target_scale < body->scale.x) {
            reached_target = 1;
        }
        break;
    case ACTOR_GAMMA_AXIS_Y:
        if (grow->target_scale < body->scale.y) {
            reached_target = 1;
        }
        break;
    case ACTOR_GAMMA_AXIS_Z:
        if (grow->target_scale < body->scale.z) {
            reached_target = 1;
        }
        break;
    }

    if (reached_target != 0) {
        if (sprite->attr_flags & ACTOR_GAMMA_FLAG_AUTO_FREE) {
            UiSprite_Step_0153(sprite);
        }
        grow->finished = 1.0f;
    }
}

void * ActorCore_Leaf_0048(s32 slot_kind, s16 primary_id, s16 secondary_id, void *owner, void *config, s32 flags, s16 orient_mode, void *direction) {
    void *sprite = UiSprite_Step_0114(slot_kind, primary_id, secondary_id, owner, config, flags);

    if (sprite != NULL) {
        ActorCore_Leaf_0050(sprite, orient_mode, direction);
    }
    return sprite;
}

void * ActorCore_Leaf_0049(s32 slot_kind, s16 primary_id, s16 secondary_id, void *owner, void *config, s32 flags, s16 orient_mode, void *direction) {
    void *sprite = UiSprite_Step_0114(slot_kind, primary_id, secondary_id, owner, config, flags);

    if (sprite != NULL) {
        ActorCore_Leaf_0051(sprite, orient_mode, direction);
    }
    return sprite;
}

s32 ActorCore_Leaf_0050(void *node, s16 orient_mode, void *direction) {
    ActorGammaSpriteNode *sprite = node;
    const Vec3f *dir = direction;
    f32 matrix[4][4];
    f32 dx = dir->x;
    f32 dy = dir->y;
    f32 dz = dir->z;

    if ((dx == 0.0f) && (dz == 0.0f)) {
        if (dy == 0.0f) {
            dz = 1.0f;
        } else {
            dz = dy / 1000.0f;
        }
    }

    UiSprite_Step_0140(sprite, 0x60, 0x40);
    CoreObj_Math_0094(matrix, orient_mode, dx, dy, dz);
    ActorGamma_ApplyMatrixRotation(sprite, matrix);
    return 0;
}

s32 ActorCore_Leaf_0051(void *node, s16 orient_mode, void *direction) {
    ActorGammaSpriteNode *sprite = node;
    const Vec3f *dir = direction;
    f32 matrix[4][4];
    f32 dx = dir->x;
    f32 dy = dir->y;
    f32 dz = dir->z;

    if ((dx == 0.0f) && (dz == 0.0f)) {
        if (dy == 0.0f) {
            dx = 1.0f;
        } else {
            dx = dy / 1000.0f;
        }
    }

    UiSprite_Step_0140(sprite, 0x60, 0x40);
    CoreObj_Math_0092(matrix, (u16)orient_mode, dx, dy, dz);
    ActorGamma_ApplyMatrixRotation(sprite, matrix);
    return 0;
}

s32 ActorCore_Leaf_0052(void *node, void *from_pos, void *to_pos) {
    ActorGammaSpriteNode *sprite = node;
    f32 matrix[4][4];

    UiSprite_Step_0140(sprite, 0x60, 0x40);
    ActorCore_Math_0087(matrix, from_pos, to_pos);
    ActorGamma_ApplyMatrixRotation(sprite, matrix);
    return 0;
}
