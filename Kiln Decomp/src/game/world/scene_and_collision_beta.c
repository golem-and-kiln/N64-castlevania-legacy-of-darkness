/* Scene and collision sprite initialization and state-table dispatch helpers. */

#include "game_api.h"
#include "world/scene_and_collision_beta.h"

static Vec3f worldcol_load_vec3f(void *raw_vec) {
    const Vec3f *src = raw_vec;
    return *src;
}

static s32 worldcol_ptr_to_handle(void *ptr) {
    s32 handle = 0;
    memcpy(&handle, &ptr, sizeof(handle));
    return handle;
}

void WorldCol_Leaf_0033(void *node) {
    WorldColSceneNode *scene_node = node;
    WorldColChildSprite *child = scene_node->child;
    Vec3f offset_vec = worldcol_load_vec3f(&gStaticData_0351);
    Vec3f scale_vec = worldcol_load_vec3f(&gStaticData_0352);
    void *data_ptr = &gStaticData_0298;
    u32 data_addr = 0;

    UiSprite_Math_0138(node, &scale_vec, 0x2000);

    memcpy(&data_addr, &data_ptr, sizeof(data_addr));
    child->data_addr = data_addr & 0x00FFFFFFU;
    child->flags |= 0x80U;

    if (child != NULL) {
        UiSprite_Step_0114(worldcol_ptr_to_handle(child), 0x2C, 0x2C, &offset_vec, NULL, 0x20000000);
    }

    scene_node->reset_state = 0;
}

void WorldCol_Leaf_0034(void *node) {
    WorldColSceneNode *scene_node = node;
    Vec3f secondary_scale = worldcol_load_vec3f(&gStaticData_0353);
    Vec3f primary_scale = worldcol_load_vec3f(&gStaticData_0354);
    Vec3f base_offset = worldcol_load_vec3f(&gStaticData_0355);
    void *base_sprite;
    s32 base_handle;
    void *primary_sprite;
    void *secondary_sprite;
    u16 step_arg;

    step_arg = (u16)(u32)(kFloatConst_0276 * gStaticData_1022);
    UiSprite_Step_0150(node, step_arg);

    base_sprite = UiSprite_Step_0160(node);
    base_handle = worldcol_ptr_to_handle(base_sprite);

    primary_sprite = UiSprite_Step_0114(base_handle, 0x1D, 0x1D, &base_offset, NULL, 0x20000000);
    UiSprite_Step_0144(primary_sprite, -1, 0x800);
    UiSprite_Step_0144(primary_sprite, 0xFFFF, 0x400);
    UiSprite_Math_0138(primary_sprite, &primary_scale, 0x2000);

    secondary_sprite = UiSprite_Step_0114(base_handle, 0x18, 0x18, &base_offset, NULL, 0x20000000);
    if (secondary_sprite != NULL) {
        s32 color_hi = 0;
        s32 color_lo = 0;

        UiSprite_Math_0138(secondary_sprite, &secondary_scale, 0x2000);
        memcpy(&color_hi, &gStaticData_0323, sizeof(color_hi));
        UiSprite_Step_0144(secondary_sprite, color_hi, 0x800);
        memcpy(&color_lo, &gStaticData_0324, sizeof(color_lo));
        UiSprite_Step_0144(secondary_sprite, color_lo, 0x400);
        UiSprite_Step_0140(secondary_sprite, 0x60, 0x40);
    }

    scene_node->reset_state = 0;
}

void WorldCol_Leaf_0035(void *node) {
    WorldColSceneNode *scene_node = node;
    void *raw_table = &gStaticData_0356;
    const WorldColStateEntry *state_table = raw_table;

    state_table[scene_node->state_index].handler(node);
}
