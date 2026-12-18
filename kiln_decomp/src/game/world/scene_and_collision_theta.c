/* World collision and scene effect sprite spawning helpers. */
#include "game_api.h"
#include "world/scene_and_collision_theta.h"

#define WORLD_COL_SPRITE_FLAG_INIT  0x100010U
#define WORLD_COL_SPRITE_LAYER_MASK 0x20800000

#define WORLD_COL_DEFAULT_OUTER 0xA0A0FCFFU
#define WORLD_COL_DEFAULT_INNER 0x8080FCFFU
#define WORLD_COL_DEFAULT_ACCENT 0x0000F0FFU

#define WORLD_COL_TYPE1_OUTER  0xDCECECFFU
#define WORLD_COL_TYPE1_INNER  0xDDE6E6FFU
#define WORLD_COL_TYPE1_ACCENT 0xD71191FFU

#define WORLD_COL_TYPE2_OUTER  0xECECECFFU
#define WORLD_COL_TYPE2_INNER  0xFAFFE6FFU
#define WORLD_COL_TYPE2_ACCENT 0xFF2520FFU

s32 WorldCol_Leaf_0104(void *pos_arg, u8 effect_type, f32 scale_param) {
    Vec3f offset;
    WorldColSpriteInit init_cfg;
    void *sprite;
    WorldColSubLink *sub_link;
    WorldColEffectParams *params;
    WorldColColorState *color_state;
    u32 outer_color;
    u32 inner_color;
    u32 accent_color;
    s32 result = 0;

    {
        void *raw_vec = &gStaticData_0366;
        const Vec3f *src_vec = raw_vec;
        offset = *src_vec;
    }

    if (effect_type == 0) {
        return 0;
    }

    {
        void *raw_cfg = &gStaticData_0316;
        const WorldColSpriteInit *src_cfg = raw_cfg;
        init_cfg = *src_cfg;
    }
    init_cfg.flags |= WORLD_COL_SPRITE_FLAG_INIT;

    sprite = UiSprite_Step_0115(0, 0, pos_arg, NULL, &init_cfg, WORLD_COL_SPRITE_LAYER_MASK);
    if (sprite == NULL) {
        return 0;
    }

    sub_link = UiSprite_Step_0159(sprite);
    if (sub_link != NULL) {
        sub_link->sprite_node = sprite;
    }

    params = UiSprite_Step_0162(sprite);
    if (params == NULL) {
        UiSprite_Step_0154(sprite);
        return 0;
    }

    UiSprite_Math_0138(sprite, &offset, 0x8000U);
    UiSprite_Step_0151(sprite, 0x1000, 0x40U);
    UiSprite_Step_0151(sprite, 2, 0x40U);
    UiSprite_Step_0140(sprite, 0x40U, 0x80U);
    UiSprite_Step_0140(sprite, 0x20U, 0x40U);
    UiSprite_Step_0152(sprite, WorldCol_Leaf_0105);

    params->param_a = 0;
    params->param_c = 0;
    params->param_d = 0;
    params->param_e = 0;
    params->param_b = 0;
    params->param_f = 0;
    params->base_scale = 1.0f;
    params->scaled_rate = gStaticData_1049 * kFloatConst_0276;
    params->effect_type = effect_type;
    params->target_scale = scale_param;

    outer_color = WORLD_COL_DEFAULT_OUTER;
    inner_color = WORLD_COL_DEFAULT_INNER;
    accent_color = WORLD_COL_DEFAULT_ACCENT;

    if (effect_type == 1) {
        outer_color = WORLD_COL_TYPE1_OUTER;
        inner_color = WORLD_COL_TYPE1_INNER;
        accent_color = WORLD_COL_TYPE1_ACCENT;
    } else if (effect_type == 2) {
        outer_color = WORLD_COL_TYPE2_OUTER;
        inner_color = WORLD_COL_TYPE2_INNER;
        accent_color = WORLD_COL_TYPE2_ACCENT;
    }

    params->color_outer_a = outer_color;
    params->color_outer_b = outer_color;
    params->color_inner = inner_color;
    params->color_accent = accent_color;

    color_state = UiSprite_Step_0160(sprite);
    if (color_state != NULL) {
        color_state->color_inner = params->color_inner;
        color_state->color_accent = params->color_accent;
    }

    memcpy(&result, &sprite, sizeof(result));
    return result;
}

void WorldCol_Leaf_0105(void *node) {
    WorldColDispatchNode *dispatch_node = node;
    void *raw_table = &gStaticData_0367;
    const WorldColStateHandler *handlers = raw_table;

    handlers[dispatch_node->state_index](node);
}
