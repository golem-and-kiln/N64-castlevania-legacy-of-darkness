/* Reinhardt whip/impact visual effects, point-light fading, and particle burst helpers. */

#include "game_api.h"
#include "characters/char_reinhardt_delta.h"

static const Vec3f sDefaultEffectScale = { 0.3f, 0.1f, 0.0f };

static const ReinhardtEffectColorPair sEffectColorPresets[3] = {
    { 0xD9FFD7FFU, 0x0052FFFFU },
    { 0xFFF7DEFFU, 0xBB64D4FFU },
    { 0xE3FFCFFFU, 0xFF1E39FFU }
};

static void Reinhardt_SelectVariantColors(s32 variant_index, u32 *primary_color, u32 *secondary_color) {
    if ((variant_index >= 0) && (variant_index < 3)) {
        *primary_color = sEffectColorPresets[variant_index].primary;
        *secondary_color = sEffectColorPresets[variant_index].secondary;
    }
}

static void Reinhardt_ApplySpriteColors(void *sprite, u32 primary_color, u32 secondary_color) {
    UiSprite_Step_0144(sprite, (s32)primary_color, 0x800U);
    UiSprite_Step_0144(sprite, (s32)secondary_color, 0x400U);
}

static void Reinhardt_CopySpriteConfig(ReinhardtSpriteInitConfig *dst, const void *src_raw) {
    const ReinhardtSpriteInitConfig *src = src_raw;
    *dst = *src;
    dst->flags |= 0x00100000U;
}

void CharReinhardt_Leaf_0077(void *node) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;
    ReinhardtBaseFig *base_fig = effect->base_fig;
    ReinhardtEffectParams *params = &com_info->params;
    ReinhardtPointLight *point_light = params->point_light;
    ReinhardtEffectAtari *atari = com_info->atari;
    void *gs_raw = &gGameState;
    const ReinhardtGameStateTiming *timing = gs_raw;
    u32 total_frames;
    f32 progress_rem;
    f32 half_frames;
    f32 timer_f;

    if ((com_info->flags & 0x00800000U) != 0U) {
        atari->flags &= 0xF6FFU;
    }

    params->timer += 1;

    total_frames = (u32)(timing->frame_delta * params->duration);
    progress_rem = 1.0f - ((f32)params->timer / (f32)total_frames);

    base_fig->color.a = (u8)(u32)(255.0f * progress_rem);
    point_light->color.r = (u8)(u32)((f32)base_fig->color.r * progress_rem);
    point_light->color.g = (u8)(u32)((f32)base_fig->color.g * progress_rem);
    point_light->color.b = (u8)(u32)((f32)base_fig->color.b * progress_rem);

    point_light->pos = base_fig->pos;

    if (atari != NULL) {
        half_frames = (f32)(u32)(timing->frame_delta * params->duration) * 0.5f;
        timer_f = (f32)params->timer;
        if (half_frames < timer_f) {
            s16 base_power = params->power;
            s16 min_power = (s16)((f32)base_power * 0.385f);
            f32 ratio = (timer_f - half_frames) / half_frames;

            if (ratio > 1.0f) {
                ratio = 1.0f;
            }
            if (ratio < 0.0f) {
                ratio = 0.0f;
            }

            atari->damage = (s16)((1.0f - ratio) * (f32)(base_power - min_power));
            atari->damage += min_power;
        } else {
            atari->damage = params->power;
        }
    }

    base_fig->scale.x += params->scale_vel.x;
    base_fig->scale.y += params->scale_vel.y;
    base_fig->scale.z += params->scale_vel.z;

    if ((s32)(u32)(timing->frame_delta * params->duration) == params->timer) {
        com_info->flags |= 0x00400000U;
        CoreObj_Leaf_0039(effect->state_stack, &effect->state_depth);
    }
}

void CharReinhardt_Leaf_0078(void *node) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;
    ReinhardtBaseFig *base_fig = effect->base_fig;
    ReinhardtEffectAtari *atari = com_info->atari;
    ReinhardtPointLight *point_light;

    com_info->flags &= ~0x00800000U;
    com_info->flags |= 0x02000000U;
    com_info->flags |= 0x00400000U;
    point_light = com_info->params.point_light;

    base_fig->flags |= 0x8000U;
    atari->flags &= 0xF6FFU;
    point_light->flags |= 0x8000U;
    point_light->color.r = 0;
    point_light->color.g = 0;
    point_light->color.b = 0;
    point_light->color.a = 0;
    point_light->fade_b = 0.0f;
    point_light->fade_a = 0.0f;

    CoreObj_Leaf_0044(effect->state_stack, &effect->state_depth, 1);
}

void CharReinhardt_Leaf_0079(void *node) {
    ReinhardtEffectObj *effect = node;
    effect->callback(effect);
}

void CharReinhardt_Leaf_0080(void *node) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;
    ReinhardtPointLight *point_light = com_info->params.point_light;
    ReinhardtEffectAtari *atari = com_info->atari;

    if (point_light != NULL) {
        point_light->callback(point_light);
    }
    if (atari != NULL) {
        Flags_SetHighBit16(atari);
    }
    CoreObj_Step_0075(effect);
}

void * CharReinhardt_Leaf_0081(void *node, void *pos, s16 target_half, s16 effect_half, s16 mode, f32 duration) {
    ReinhardtEffectObj *effect = node;
    const Vec3f *target_pos = pos;
    ReinhardtBaseFig *base_fig = effect->base_fig;
    ReinhardtEffectComInfo *com_info = effect->com_info;
    Vec3f initial_scale = sDefaultEffectScale;

    if (com_info != NULL) {
        com_info->params.target_half = target_half;
        com_info->params.effect_half = effect_half;
        com_info->params.mode = (u8)mode;
        com_info->params.duration = duration;
        base_fig->scale = initial_scale;
        base_fig->pos = *target_pos;
        return effect;
    }
    return NULL;
}

void * CharReinhardt_Leaf_0082(void *node, s32 mask) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;

    if (com_info != NULL) {
        com_info->flags |= (u32)mask;
        return effect;
    }
    return NULL;
}

void * CharReinhardt_Leaf_0083(void *node, s32 mask) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;

    if (com_info != NULL) {
        com_info->flags &= ~(u32)mask;
        return effect;
    }
    return NULL;
}

s32 CharReinhardt_Leaf_0084(void *node, s32 mask) {
    ReinhardtEffectObj *effect = node;
    ReinhardtEffectComInfo *com_info = effect->com_info;

    if (com_info != NULL) {
        return (s32)(com_info->flags & (u32)mask);
    }
    return 0;
}

void * CharReinhardt_Leaf_0085(void *pos, s16 tag_id, s32 unused_arg, s16 variant) {
    void *defaults_raw = gStaticData_0316;
    const ReinhardtSpriteColorDefaults *defaults = defaults_raw;
    u32 primary_color = defaults->primary_color;
    u32 secondary_color = defaults->secondary_color;
    void *sprite;

    (void)unused_arg;

    sprite = UiSprite_Step_0113(0x2F, 0x2F, pos, 0x20000000);
    if (sprite != NULL) {
        ReinhardtSpriteSubData *sub_data;

        Reinhardt_SelectVariantColors((s32)variant - 1, &primary_color, &secondary_color);
        Reinhardt_ApplySpriteColors(sprite, primary_color, secondary_color);

        sub_data = UiSprite_Step_0160(sprite);
        sub_data->tag_id = tag_id;
    }
    return sprite;
}

s32 CharReinhardt_Math_0086(s32 unused_arg, void *pos, void *vec_a, void *vec_b, f32 scale, s32 variant) {
    Vec3f cross_dir;
    Vec3f mid_dir;
    Vec3f neg_dir;
    Vec3f offset_pos;
    Vec3f burst_scale;
    ReinhardtSpriteInitConfig sprite_cfg;
    const Vec3f *dir_b = vec_b;
    u32 primary_color = 0;
    u32 secondary_color = 0;
    void *sprite;

    (void)unused_arg;

    Reinhardt_SelectVariantColors(variant, &primary_color, &secondary_color);

    Archive_Math_0102(vec_a, vec_a);
    Archive_Math_0102(vec_b, vec_b);
    Archive_Math_0109(&cross_dir, vec_a, vec_b);
    Archive_Math_0112(&mid_dir, vec_a, vec_b);

    if (Archive_Leaf_0103(vec_a, vec_b) < 0.0f) {
        Archive_Leaf_0103(vec_a, vec_b);
    } else {
        Archive_Leaf_0103(vec_a, vec_b);
    }

    if (Archive_Math_0093(&mid_dir) == 0.0f) {
        mid_dir.y = 1.0e-5f;
    }

    neg_dir.x = -dir_b->x;
    neg_dir.y = -dir_b->y;
    neg_dir.z = -dir_b->z;

    Reinhardt_CopySpriteConfig(&sprite_cfg, gStaticData_0326);
    sprite = UiSprite_Step_0115(0, 0x2F, pos, NULL, &sprite_cfg, 0x20800000);
    if (sprite != NULL) {
        ReinhardtSpriteInstance *inst = sprite;
        ReinhardtBaseFig *fig = inst->fig;
        f32 scaled = (f32)((f64)scale * 0.1);

        inst->lifetime = (s16)(u32)((f64)kFloatConst_0276 * 0.2);
        fig->scale.x = 0.0f;
        fig->scale.z = scaled;
        fig->scale.y = scaled;
        Reinhardt_ApplySpriteColors(sprite, primary_color, secondary_color);
        UiSprite_Step_0145(sprite, 1U);
        ActorCore_Leaf_0051(sprite, 0, &neg_dir);
    }

    Reinhardt_CopySpriteConfig(&sprite_cfg, gStaticData_0320);
    sprite = UiSprite_Step_0115(0, 0x1E, pos, NULL, &sprite_cfg, 0x20800000);
    if (sprite != NULL) {
        ReinhardtSpriteInstance *inst = sprite;
        ReinhardtBaseFig *fig = inst->fig;
        f32 scaled = (f32)((f64)scale * 0.2);

        fig->kind = 3;
        inst->lifetime = (s16)(u32)((f64)kFloatConst_0276 * 0.4);
        UiSprite_Math_0155(sprite, (f32)((f64)scale * 0.02));
        UiSprite_Step_0151(sprite, 0x10000, 0x80U);
        UiSprite_Step_0153(sprite);
        fig->scale.z = scaled;
        fig->scale.y = scaled;
        fig->scale.x = scaled;
        Reinhardt_ApplySpriteColors(sprite, primary_color, (secondary_color & ~0xFFU) | 0x80U);
        UiSprite_Step_0145(sprite, 1U);
        ActorCore_Leaf_0050(sprite, 0, vec_b);
    }

    Archive_Math_0094(&offset_pos, vec_b, 0.5f);
    Archive_Leaf_0095(&offset_pos, &offset_pos, pos);

    Reinhardt_CopySpriteConfig(&sprite_cfg, gStaticData_0325);
    sprite = UiSprite_Step_0115(0, 0x27, pos, NULL, &sprite_cfg, 0x20800000);
    if (sprite != NULL) {
        f32 scaled = (f32)((f64)scale * 0.09);

        burst_scale.z = scaled;
        burst_scale.y = scaled;
        burst_scale.x = scaled;
        UiSprite_Math_0138(sprite, &burst_scale, 0x8000U);
        UiSprite_Step_0147(sprite, (u16)((u32)((f64)kFloatConst_0276 * 0.2) & 0xFFFFU));
        UiSprite_Step_0153(sprite);
        UiSprite_Step_0145(sprite, 1U);
        ActorCore_Leaf_0052(sprite, vec_b, &mid_dir);
        Reinhardt_ApplySpriteColors(sprite, primary_color, secondary_color);
    }

    return 0;
}
