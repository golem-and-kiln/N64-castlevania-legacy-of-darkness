/*
 * Visual effect animation, scaling, color fade, and sprite-chain spawning
 * helpers used by world scene and collision objects.
 */

#include "game_api.h"
#include "world/scene_and_collision_lambda.h"

/* Advance polar XZ drift, rising Y velocity, and exponential XYZ scale. */
static void WorldEffect_StepMotionAndScale(WorldEffectNode *effect, f32 pos_coeff, f32 neg_coeff) {
    WorldEffectVisual *visual = effect->visual;
    WorldEffectParams *params = &visual->params;
    void *raw_state = &gGameState;
    const WorldGameTimingView *timing = raw_state;
    f32 dt_factor_pos;
    f32 dt_factor_neg;
    f32 prev_accel;

    ActorCore_Leaf_0004(effect, params->target);

    visual = effect->visual;
    if (visual != NULL) {
        visual->pos.y = params->base_y;
    }

    visual = effect->visual;
    visual->pos.x += params->speed_or_total_frames * ((f32)coss(params->mode.polar.angle) / 32768.0f);

    visual = effect->visual;
    visual->pos.z += params->speed_or_total_frames * ((f32)sins(params->mode.polar.angle) / 32768.0f);

    dt_factor_pos = 1.0f + ((pos_coeff * timing->step_num) / timing->step_den);
    dt_factor_neg = 1.0f - ((neg_coeff * timing->step_num) / timing->step_den);

    prev_accel = params->accel_or_xz_scale;
    params->vel_y_or_y_scale += prev_accel;
    params->accel_or_xz_scale = prev_accel * dt_factor_pos;

    visual = effect->visual;
    visual->pos.y += params->vel_y_or_y_scale;

    visual = effect->visual;
    visual->scale.x *= dt_factor_neg;

    visual = effect->visual;
    visual->scale.y *= dt_factor_pos;

    visual = effect->visual;
    visual->scale.z *= dt_factor_neg;
}

/* Linearly interpolate a single scale axis between two target-relative bounds. */
static f32 WorldEffect_InterpolateScaleAxis(
    f32 base_scale,
    f32 min_coeff,
    f32 max_coeff,
    f32 scale_factor,
    f32 num,
    f32 denom
) {
    f32 start = base_scale * min_coeff * scale_factor;
    f32 end = base_scale * max_coeff * scale_factor;

    return ((num * (end - start)) / denom) + start;
}

void WorldCol_Math_0113(void *node) {
    WorldEffectNode *effect = node;
    WorldEffectParams *params = &effect->visual->params;

    WorldEffect_StepMotionAndScale(effect, gStaticData_1126, gStaticData_1127);

    if ((params->duration_or_y_step * gStaticData_1128) < (f32)(effect->timer + 1)) {
        effect->phase++;
    }
}

void WorldCol_Math_0114(void *node) {
    WorldEffectNode *effect = node;
    WorldEffectParams *params = &effect->visual->params;
    f32 duration;
    f32 elapsed;
    f32 alpha;

    WorldEffect_StepMotionAndScale(effect, gStaticData_1129, gStaticData_1130);

    duration = params->duration_or_y_step;
    elapsed = (f32)(u32)effect->timer;
    alpha = ((duration - elapsed) * 128.0f) / (duration - (duration * gStaticData_1131));
    effect->visual->color.rgba.a = (u8)(u32)alpha;

    if (params->duration_or_y_step < (f32)(effect->timer + 1)) {
        UiSprite_Step_0154(node);
    }
}

void WorldCol_Leaf_0115(void *node) {
    WorldEffectNode *effect = node;
    void *raw_table = &gStaticData_0381;
    WorldEffectPhaseFn *handlers = raw_table;

    handlers[effect->phase](node);
}

void WorldCol_Math_0116(void *node) {
    WorldEffectNode *effect = node;
    WorldEffectVisual *visual = effect->visual;
    WorldEffectParams *params = &visual->params;
    WorldEffectVisual *target;
    f32 total_span;
    f32 elapsed;

    ActorCore_Leaf_0004(node, params->target);

    effect->visual->pos.y += params->duration_or_y_step;

    target = params->target;
    total_span = params->speed_or_total_frames * params->mode.blend_ratio;

    elapsed = (f32)(u32)effect->timer;
    effect->visual->scale.x = WorldEffect_InterpolateScaleAxis(
        target->scale.x, gStaticData_1132, gStaticData_1133, params->accel_or_xz_scale, elapsed, total_span
    );
    effect->visual->scale.y = WorldEffect_InterpolateScaleAxis(
        target->scale.y, gStaticData_1134, gStaticData_1135, params->vel_y_or_y_scale, elapsed, total_span
    );
    effect->visual->scale.z = WorldEffect_InterpolateScaleAxis(
        target->scale.z, gStaticData_1136, gStaticData_1137, params->accel_or_xz_scale, elapsed, total_span
    );

    effect->visual->color.raw = ActorCore_Leaf_0002(
        WORLD_EFFECT_COLOR_LOW_ALPHA,
        WORLD_EFFECT_COLOR_HIGH_ALPHA,
        elapsed / total_span
    );

    if (total_span <= (f32)(effect->timer + 1)) {
        effect->phase++;
    }
}

void WorldCol_Math_0117(void *node) {
    WorldEffectNode *effect = node;
    WorldEffectVisual *visual = effect->visual;
    WorldEffectParams *params = &visual->params;
    WorldEffectVisual *target;
    f32 total_frames;
    f32 fade_span;
    f32 remaining;

    ActorCore_Leaf_0004(node, params->target);

    effect->visual->pos.y += params->duration_or_y_step;

    target = params->target;
    total_frames = params->speed_or_total_frames;
    fade_span = total_frames * (1.0f - params->mode.blend_ratio);
    remaining = total_frames - (f32)(u32)effect->timer;

    effect->visual->scale.x = WorldEffect_InterpolateScaleAxis(
        target->scale.x, gStaticData_1138, gStaticData_1139, params->accel_or_xz_scale, remaining, fade_span
    );
    effect->visual->scale.y = WorldEffect_InterpolateScaleAxis(
        target->scale.y, gStaticData_1140, gStaticData_1141, params->vel_y_or_y_scale, remaining, fade_span
    );
    effect->visual->scale.z = WorldEffect_InterpolateScaleAxis(
        target->scale.z, gStaticData_1142, gStaticData_1143, params->accel_or_xz_scale, remaining, fade_span
    );

    effect->visual->color.raw = ActorCore_Leaf_0002(
        WORLD_EFFECT_COLOR_ZERO_ALPHA,
        WORLD_EFFECT_COLOR_HIGH_ALPHA,
        remaining / fade_span
    );

    if (total_frames < (f32)(effect->timer + 1)) {
        UiSprite_Step_0154(node);
    }
}

void * WorldCol_Leaf_0118(void *entries_ptr, void *parent_node, s32 sprite_type, void *attach_target, f32 duration, f32 fade_rate, u8 flag_b2, void *user_data, s32 user_param) {
    const s32 *entry = entries_ptr;
    void *result = parent_node;
    u8 type_idx = (u8)(sprite_type & 0xFF);
    void *raw_table = &gStaticData_0316;
    const WorldSpriteSpawnDesc *spawn_table = raw_table;

    if (*entry != 0) {
        s32 entry_val;

        do {
            WorldSpriteSpawnDesc desc = spawn_table[type_idx];
            Vec3f zero_pos = { 0.0f, 0.0f, 0.0f };
            void *created;

            entry_val = *entry;
            desc.flags |= 0x00100000U;
            created = UiSprite_Step_0115(0, (s16)type_idx, &zero_pos, result, &desc, 0x20000000);
            if (created == NULL) {
                return NULL;
            }

            {
                s16 duration_int = (s16)(u32)duration;
                u8 flag_b3 = (u8)(user_param & 0xFF);
                s32 user_data_word = 0;
                WorldEffectNode *created_node = created;
                u16 scaled_duration = (u16)((u32)(duration * kFloatConst_0276) & 0xFFFFU);
                u16 scaled_fade = (u16)((u32)(fade_rate * kFloatConst_0276) & 0xFFFFU);

                memcpy(&user_data_word, &user_data, sizeof(user_data_word));
                UiSprite_Math_0138(created, attach_target, 0x8000U);
                UiSprite_Step_0144(created, user_data_word, 0x800U);
                UiSprite_Step_0144(created, user_param, 0x400U);
                UiSprite_Step_0151(created, 0x200000, 0x80U);
                UiSprite_Step_0151(created, 8, 0x40U);
                UiSprite_Step_0151(created, 0x1000, 0x40U);
                UiSprite_Step_0140(created, 0x60U, 0x80U);
                UiSprite_Step_0150(created, scaled_duration);
                UiSprite_Step_0147(created, scaled_fade);
                UiSprite_Step_0152(created, ActorCore_Leaf_0001);

                created_node->visual->param_b4 = entry_val;
                created_node->visual->param_b0 = duration_int;
                created_node->visual->param_b2 = flag_b2;
                created_node->visual->param_b3 = flag_b3;
            }

            if (result == parent_node) {
                result = created;
            }
            entry++;
        } while (entry_val != 0);
    }

    return result;
}
