/* Lava blade stage particle spawner and upward drift callback. */

#include "game_api.h"
#include "stages/stage_lava_blade_alpha.h"

void StageLavaBlade_Leaf_0027(void *node) {
    StageLavaBladeEmitter *emitter = node;
    StageLavaBladeAnchor *anchor = emitter->anchor;
    Vec3f spawn_pos;
    Vec3f scale;
    void *sprite;
    void *update_cb = NULL;
    void * (*update_fn)(void *sprite) = StageLavaBlade_Leaf_0028;

    spawn_pos.x = (f32)(u32)CoreObj_Leaf_0102(0x18) + anchor->pos.x;
    spawn_pos.y = (f32)(emitter->base_y + 3.0);
    spawn_pos.z = (f32)(u32)CoreObj_Leaf_0102(0x18) + anchor->pos.z;

    sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
    if (sprite != NULL) {
        scale.x = 3.0f;
        scale.y = 3.0f;
        scale.z = 3.0f;
        UiSprite_Math_0138(sprite, &scale, 0x2000);
        UiSprite_Step_0144(sprite, 0x602020FF, 0x800);
        memcpy(&update_cb, &update_fn,
               sizeof(update_cb) < sizeof(update_fn) ? sizeof(update_cb) : sizeof(update_fn));
        UiSprite_Step_0152(sprite, update_cb);
    }
}

void * StageLavaBlade_Leaf_0028(void *sprite) {
    Vec3f velocity;

    velocity.x = 0.0f;
    velocity.y = 0.2f;
    velocity.z = 0.0f;
    return UiSprite_Math_0136(sprite, &velocity, 0x4000);
}
