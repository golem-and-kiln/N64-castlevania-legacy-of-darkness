/*
 * Particle ring, spark, and skeleton-orb effect spawners and dispatchers.
 */

#include "game_api.h"
#include "world/scene_and_collision_kappa.h"

static void worldcol_read_figure_pos(WorldColFigure *fig, Vec3f *out_pos) {
    if ((fig->flags & 0x8000U) != 0U) {
        CoreMath_Step_0098(fig);
        *out_pos = fig->world_pos;
    } else {
        *out_pos = fig->pos;
    }
}

static WorldColFigure *worldcol_step_ring_sprite(
    WorldColEffectState *state,
    const WorldColGameTiming *timing,
    f32 timer_f) {
    WorldColFigure *ring_fig;
    f32 min_spin;
    f32 max_spin;

    ActorCore_Leaf_0004(state->ring_sprite, state->owner);
    ring_fig = state->ring_sprite->model_data;
    if (ring_fig != NULL) {
        ring_fig->pos.y = state->base_y;
        ring_fig = state->ring_sprite->model_data;
    }

    min_spin = (1024.0f * timing->frame_step) / timing->frame_rate;
    max_spin = (5120.0f * timing->frame_step) / timing->frame_rate;
    ring_fig->rot_y = (s16)((f32)ring_fig->rot_y + (min_spin + (((max_spin - min_spin) * timer_f) / state->duration)));

    ring_fig = state->ring_sprite->model_data;
    if (ring_fig->scale.y < 50.0f) {
        ring_fig->scale.y += (3.0f * timing->frame_step) / timing->frame_rate;
        ring_fig = state->ring_sprite->model_data;
    }
    return ring_fig;
}

s32 WorldCol_Leaf_0107(void *sprite) {
    return UiSprite_Step_0154(sprite);
}

void *WorldCol_Leaf_0108(void *owner_ptr, u8 variant) {
    WorldColFigure *owner = owner_ptr;
    void *raw_scale = &gStaticData_0373;
    const Vec3f *init_scale = raw_scale;
    void *raw_pos = &gStaticData_0374;
    const Vec3f *init_pos = raw_pos;
    Vec3f scale = *init_scale;
    Vec3f pos = *init_pos;
    void *sprite;
    WorldColEffectState *state;

    sprite = UiSprite_Step_0114(0, 0, 0, &pos, NULL, 0x20800000);
    if (sprite == NULL) {
        return NULL;
    }

    state = UiSprite_Step_0162(sprite);
    if (state == NULL) {
        UiSprite_Step_0154(sprite);
        return NULL;
    }

    scale.y = gStaticData_1102;
    scale.x = gStaticData_1102;
    scale.z = gStaticData_1102;
    UiSprite_Math_0138(sprite, &scale, 0x8000U);
    UiSprite_Step_0144(sprite, 0, 0x800U);
    UiSprite_Step_0144(sprite, 0, 0x400U);
    UiSprite_Step_0151(sprite, 2, 0x40U);
    UiSprite_Step_0152(sprite, WorldCol_Leaf_0109);

    state->owner = owner;
    state->duration = gStaticData_1103 * kFloatConst_0276;
    state->variant = variant;

    if ((owner->flags & 0x8000U) != 0U) {
        CoreMath_Step_0098(owner);
        state->base_y = state->owner->world_pos.y;
    } else {
        state->base_y = state->owner->pos.y;
    }

    state->ring_sprite = NULL;
    state->angle = 0;

    if ((state->owner->flags & 0x8000U) != 0U) {
        CoreMath_Step_0098(state->owner);
        state->height_threshold = state->owner->world_pos.y;
    } else {
        state->height_threshold = state->owner->pos.y;
    }

    state->primary_color = 0xF8F8F880U;
    state->secondary_color = 0xF0F00000U;
    state->unused_68 = 0.0f;
    return sprite;
}

void WorldCol_Leaf_0109(void *sprite) {
    WorldColSpriteNode *node = sprite;
    void *raw = &gStaticData_0375;
    WorldColCallback const *handlers = raw;

    handlers[node->phase](sprite);
}

void WorldCol_Math_0110(void *sprite) {
    WorldColSpriteNode *self = sprite;
    WorldColEffectState *state = UiSprite_Step_0162(sprite);
    void *raw_scale = &gStaticData_0376;
    const Vec3f *init_scale = raw_scale;
    void *raw_pos = &gStaticData_0377;
    const Vec3f *init_pos = raw_pos;
    void *raw_timing = &gGameState;
    const WorldColGameTiming *timing = raw_timing;
    Vec3f scale = *init_scale;
    Vec3f spawn_pos = *init_pos;
    WorldColFigure *parts[16];
    WorldColFigure *root;
    WorldColFigure *child_a;
    WorldColFigure *child_b;
    f32 age = (f32)self->timer;

    if ((age >= 0.0f) && (age < (state->duration * gStaticData_1104))) {
        if (state->ring_sprite == NULL) {
            WorldColSpriteNode *ring;

            worldcol_read_figure_pos(state->owner, &spawn_pos);
            spawn_pos.y = state->base_y;
            ring = UiSprite_Step_0114(0, 0x2D, 0x2D, &spawn_pos, sprite, 0x20000000);
            if (ring != NULL) {
                WorldColColorBlock *color_block;
                u32 ring_primary;

                scale.x = gStaticData_1105;
                scale.z = gStaticData_1105;
                scale.y = gStaticData_1106;
                UiSprite_Math_0138(ring, &scale, 0x8000U);

                ring_primary = (state->primary_color & ~0xFFU) + 0x10U;
                UiSprite_Step_0144(ring, (s32)ring_primary, 0x800U);
                UiSprite_Step_0144(ring, (s32)state->secondary_color, 0x400U);
                UiSprite_Step_0151(ring, 0x1000, 0x40U);

                color_block = UiSprite_Step_0159(ring);
                if (color_block != NULL) {
                    color_block->color = 0xF8F8F080U;
                } else {
                    UiSprite_Step_0154(ring);
                    UiSprite_Step_0154(sprite);
                }
                state->ring_sprite = ring;
            } else {
                UiSprite_Step_0154(sprite);
            }
        } else {
            f32 blend;
            u32 start_color;

            worldcol_step_ring_sprite(state, timing, (f32)self->timer);
            start_color = (state->primary_color & ~0xFFU) + 0x10U;
            blend = (f32)self->timer / (state->duration * gStaticData_1104);
            state->ring_sprite->model_data->palette_or_tex =
                ActorCore_Leaf_0002((s32)start_color, (s32)state->primary_color, blend);
        }
        age = (f32)self->timer;
    } else if ((state->duration * gStaticData_1107 <= age) && (age < state->duration)) {
        if (state->ring_sprite != NULL) {
            WorldColFigure *ring_fig;
            f32 fade_scale;
            f32 fade_start;
            f32 fade_t;

            ring_fig = worldcol_step_ring_sprite(state, timing, (f32)self->timer);
            fade_start = state->duration * gStaticData_1107;
            fade_scale = (((state->duration - (f32)self->timer) * gStaticData_1108) / (state->duration - fade_start)) + gStaticData_1109;
            ring_fig->scale.z = fade_scale;
            state->ring_sprite->model_data->scale.x = fade_scale;

            fade_t = ((f32)self->timer - fade_start) / (state->duration - fade_start);
            state->ring_sprite->model_data->palette_or_tex =
                ActorCore_Leaf_0002((s32)state->primary_color, (s32)(state->primary_color & ~0xFFU), fade_t);

            age = (f32)self->timer;
        }
    } else if ((state->duration <= age) && (state->ring_sprite != NULL)) {
        UiSprite_Step_0154(state->ring_sprite);
        state->ring_sprite = NULL;
        age = (f32)self->timer;
    }

    if (((state->duration * gStaticData_1110) <= age) && (age < (state->duration * gStaticData_1111))) {
        void *raw_rand_scale = &gStaticData_1112;
        const f64 *rand_scale_ptr = raw_rand_scale;
        f64 rand_scale = *rand_scale_ptr;
        f64 roll_prob = ((f64)(f32)CoreObj_Leaf_0102(0x2710) * rand_scale) * 1.0;
        f64 spawn_thresh = (f64)(((20.0f * timing->frame_rate) / timing->frame_step) / timing->frame_rate);

        if (roll_prob <= spawn_thresh) {
            f32 radius;
            f32 fade_start;
            f32 timer_f;
            WorldColSpriteNode *spark;

            worldcol_read_figure_pos(state->owner, &spawn_pos);
            spawn_pos.y = state->base_y;
            state->angle = (s16)(CoreObj_Leaf_0102(0x7FFF) + state->angle + 0x4000);

            timer_f = (f32)self->timer;
            radius = ((f32)(((f64)(f32)CoreObj_Leaf_0102(0x2710) * rand_scale) * 1.0) * 0.0f) + 5.0f;
            fade_start = state->duration * gStaticData_1113;
            if (fade_start <= timer_f) {
                f32 fade_end = state->duration * gStaticData_1114;
                radius *= (fade_end - timer_f) / (fade_end - fade_start);
            }

            spawn_pos.x += radius * ((f32)coss((u16)state->angle) / 32768.0f);
            spawn_pos.z += radius * ((f32)sins((u16)state->angle) / 32768.0f);
            spark = UiSprite_Step_0114(0, 0x0F, 0x0F, &spawn_pos, sprite, 0x20000000);
            if (spark != NULL) {
                void *raw_spark_scale = &gStaticData_1117;
                const f64 *spark_scale_ptr = raw_spark_scale;
                WorldColSparkData *spark_data = &spark->model_data->payload.spark;
                f32 speed;
                f32 size_mul;

                speed = (f32)(((f64)(f32)CoreObj_Leaf_0102(0x2710) * rand_scale) * (f64)(gStaticData_1115 * timing->frame_rate) +
                              (f64)(gStaticData_1116 * timing->frame_rate));
                size_mul = (f32)(((f64)(f32)CoreObj_Leaf_0102(0x2710) * rand_scale) * (*spark_scale_ptr) + 1.0);

                scale.x = gStaticData_1118 * size_mul;
                scale.z = gStaticData_1118 * size_mul;
                scale.y = gStaticData_1119 * size_mul;
                UiSprite_Math_0138(spark, &scale, 0x8000U);
                UiSprite_Step_0144(spark, (s32)0xE0FF80FFU, 0x800U);
                UiSprite_Step_0144(spark, (s32)0xE0FF0080U, 0x400U);
                UiSprite_Step_0151(spark, 0x1000, 0x40U);
                UiSprite_Step_0140(spark, 0x20U, 0x40U);
                UiSprite_Step_0152(spark, WorldCol_Leaf_0112);

                spark_data->owner = state->owner;
                spark_data->speed = speed;
                spark_data->rise_vel = (f32)(((f64)(f32)CoreObj_Leaf_0102(0x2710) * rand_scale) * (f64)(timing->frame_step / timing->frame_rate) +
                                             (f64)((3.0f * timing->frame_step) / timing->frame_rate));
                spark_data->accel_y = 0.0f / timing->frame_rate;
                spark_data->angle = state->angle;
                spark_data->radius = radius;
                spark_data->base_y = state->base_y;
            }
        }
    }

    root = state->owner->first_child;
    child_a = root->first_child;
    child_b = child_a->first_child;
    parts[0] = child_b;
    parts[1] = child_b->next_sibling;
    parts[2] = child_b->next_sibling->first_child;
    parts[3] = child_b->next_sibling->first_child->first_child;
    parts[4] = child_b->next_sibling->next_sibling;
    parts[5] = child_b->next_sibling->next_sibling->first_child;
    parts[6] = child_b->next_sibling->next_sibling->first_child->first_child;
    parts[7] = child_a;
    parts[8] = root;
    parts[9] = child_a->next_sibling;
    parts[10] = child_a->next_sibling->first_child;
    parts[11] = child_a->next_sibling->first_child->first_child;
    parts[12] = child_a->next_sibling->next_sibling;
    parts[13] = child_a->next_sibling->next_sibling->first_child;
    parts[14] = child_a->next_sibling->next_sibling->first_child->first_child;
    parts[15] = NULL;

    if (((state->duration * gStaticData_1120) <= (f32)self->timer) && ((f32)self->timer < (state->duration * gStaticData_1121))) {
        void *raw_y_offsets = &gStaticData_0379;
        const f32 *y_offsets = raw_y_offsets;
        void *raw_orb_sizes = &gStaticData_0378;
        const WorldColOrbSize *orb_sizes = raw_orb_sizes;
        s32 idx;

        state->height_threshold += 20.0f / (state->duration * gStaticData_1122);
        for (idx = 0; parts[idx] != NULL; idx++) {
            if (state->child_sprites[idx] == NULL) {
                WorldColFigure *part = parts[idx];

                worldcol_read_figure_pos(part, &spawn_pos);
                spawn_pos.y += y_offsets[idx];
                if (!(state->height_threshold < spawn_pos.y)) {
                    WorldColSpriteNode *orb = UiSprite_Step_0114(0, 0x0F, 0x0F, &spawn_pos, sprite, 0x20000000);
                    if (orb != NULL) {
                        WorldColOrbData *orb_data = &orb->model_data->payload.orb;
                        f32 scale_unit = gStaticData_1123;

                        part = parts[idx];
                        scale.x = orb_sizes[idx].xz * (part->scale.x * scale_unit);
                        scale.y = orb_sizes[idx].y * (part->scale.y * scale_unit);
                        scale.z = orb_sizes[idx].xz * (part->scale.z * scale_unit);
                        UiSprite_Math_0138(orb, &scale, 0x8000U);
                        UiSprite_Step_0144(orb, (s32)0xE0FFE0FFU, 0x800U);
                        UiSprite_Step_0144(orb, (s32)0xE0FF0020U, 0x400U);
                        UiSprite_Step_0151(orb, 8, 0x40U);
                        UiSprite_Step_0151(orb, 0x1000, 0x40U);
                        UiSprite_Step_0151(orb, 0x200000, 0x80U);
                        UiSprite_Step_0140(orb, 0x60U, 0x80U);
                        UiSprite_Step_0152(orb, WorldCol_Leaf_0115);

                        orb_data->part = parts[idx];
                        orb_data->y_offset = y_offsets[idx];
                        orb_data->size_xz = orb_sizes[idx].xz;
                        orb_data->size_y = orb_sizes[idx].y;
                        orb_data->duration = state->duration * gStaticData_1124;
                        orb_data->fade_rate = gStaticData_1125;
                        state->child_sprites[idx] = orb;
                    }
                }
            }
        }
    }

    if (state->duration <= (f32)self->timer) {
        self->phase++;
    }
}

s32 WorldCol_Leaf_0111(void *sprite) {
    return UiSprite_Step_0154(sprite);
}

void WorldCol_Leaf_0112(void *sprite) {
    WorldColSpriteNode *node = sprite;
    void *raw = &gStaticData_0380;
    WorldColCallback const *handlers = raw;

    handlers[node->phase](sprite);
}
