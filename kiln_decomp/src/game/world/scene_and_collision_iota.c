/* Multi-stage radial VFX and beam ray controller for world scene effects. */

#include "game_api.h"
#include "world/scene_and_collision_iota.h"

static void update_sprite_flicker(IotaVfxSprite *sprite, f64 threshold) {
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 1.0) < threshold) {
        UiSprite_Step_0139(sprite, -0x8000, 0x80);
    } else {
        UiSprite_Step_0139(sprite, -0x8000, 0x40);
    }
}

static f32 sample_jitter_scale(f64 amplitude) {
    return (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * amplitude) + 1.0);
}

static f32 sample_random_angle(void) {
    return (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 32767.0);
}

static f32 sample_random_radius(void) {
    s32 sign = (CoreObj_Leaf_0102(2) == 0) ? 1 : -1;

    return (f32)((CoreObj_Leaf_0102(0x2800) + 0x800) * sign);
}

static void apply_xz_rot(IotaVfxSprite *sprite, const void *init_src, f32 angle_f, f32 radius) {
    const Vec3s *init_rot = init_src;
    Vec3s rot = *init_rot;
    u16 angle = (u16)angle_f;

    rot.x = (s16)(((f32)coss(angle) / 32768.0f) * radius);
    rot.z = (s16)(((f32)sins(angle) / 32768.0f) * radius);
    UiSprite_Step_0137(sprite, &rot, 0x8000);
}

static void destroy_beam_vfx(IotaVfxState *state) {
    s32 i;

    UiSprite_Step_0154(state->beam_sprite);
    state->beam_sprite = NULL;
    for (i = 0; i < 4; i++) {
        if (state->beams[i] != NULL) {
            Flags_SetHighBit16(state->beams[i]);
            state->beams[i] = NULL;
        }
    }
}

static void update_beam_variant2_height_and_yaw(IotaVfxHost *host, IotaVfxState *state) {
    f32 elapsed = (f32)host->elapsed_frames;
    f32 duration = state->duration;
    f32 start = duration * 0.05f;
    f32 angle_t = ((elapsed - start) * 16384.0f) / ((duration * 0.7f) - start);
    f32 sin_val = (f32)sins((u16)angle_t) / 32768.0f;
    IotaVfxTransform *model = state->beam_sprite->model;
    f32 yaw_step;

    model->scale.y = (sin_val * (-24.0f * state->base_scale)) + (25.0f * state->base_scale);
    elapsed = (f32)host->elapsed_frames;
    duration = state->duration;
    start = duration * 0.05f;
    yaw_step = 512.0f + ((5632.0f * (elapsed - start)) / ((duration * 0.7f) - start));
    model = state->beam_sprite->model;
    model->yaw = (s16)((f32)model->yaw + yaw_step);
}

static void update_primary_sprite(IotaVfxHost *host, IotaVfxState *state, f32 *elapsed_out, f32 *sub_start_out) {
    const void *raw_scale = &gStaticData_0368;
    const void *raw_pos = &gStaticData_0369;
    const Vec3f *init_scale = raw_scale;
    const Vec3f *init_pos = raw_pos;
    Vec3f scale = *init_scale;
    Vec3f pos = *init_pos;
    f32 elapsed = (f32)host->elapsed_frames;
    f32 duration = state->duration;
    f32 sub_start;

    if (((duration * 0.05f) <= elapsed) && (elapsed < (duration * 0.15f))) {
        if (state->primary != NULL) {
            f32 start = duration * 0.05f;
            f32 scale_xz = (((elapsed - start) * (0.399999976f * state->base_scale)) / ((duration * 0.15f) - start)) + (0.5f * state->base_scale);

            state->primary->model->scale.z = scale_xz;
            state->primary->model->scale.x = scale_xz;
            update_sprite_flicker(state->primary, 0.2);
        } else {
            IotaVfxSprite *sprite;

            pos.y = 0.0f;
            pos.z = 0.0f;
            pos.x = state->base_scale * -75.0f;
            sprite = UiSprite_Step_0114(host->sprite_context, 0x28, 0x28, &pos, host, 0x20000000);
            if (sprite != NULL) {
                scale.z = state->base_scale * 0.5f;
                scale.x = scale.z;
                scale.y = state->base_scale * 0.6f;
                UiSprite_Math_0138(sprite, &scale, 0x8000);
                UiSprite_Step_0144(sprite, state->primary_color, 0x800);
                UiSprite_Step_0144(sprite, 0xFF, 0x400);
                UiSprite_Step_0151(sprite, 8, 0x40);
                UiSprite_Step_0151(sprite, 0x1000, 0x40);
                UiSprite_Step_0151(sprite, 0x400, 0x80);
                UiSprite_Step_0151(sprite, 0x10000000, 0x80);
                UiSprite_Step_0151(sprite, 2, 0x40);
                UiSprite_Step_0140(sprite, 0x40, 0x80);
                UiSprite_Step_0140(sprite, 0x20, 0x40);
                UiSprite_Step_0140(sprite, 0x80, 0x80);
                UiSprite_Step_0140(sprite, 0x200, 0x80);
                UiSprite_Step_0140(sprite, 0x100, 0x80);
                state->primary = sprite;
            }
        }
        elapsed = (f32)host->elapsed_frames;
        sub_start = 0.35f;
    } else if (((duration * 0.15f) <= elapsed) && (elapsed < (duration * 0.3f))) {
        if (state->primary != NULL) {
            f32 scale_xz = sample_jitter_scale(0.2) * (0.9f * state->base_scale);

            state->primary->model->scale.z = scale_xz;
            state->primary->model->scale.x = scale_xz;
            state->primary->model->scale.y = sample_jitter_scale(0.3) * (0.6f * state->base_scale);
            update_sprite_flicker(state->primary, 0.2);
            elapsed = (f32)host->elapsed_frames;
        }
        sub_start = 0.35f;
    } else if (((duration * 0.3f) <= elapsed) && (elapsed < (duration * 0.35f))) {
        if (state->primary != NULL) {
            f32 cur_elapsed;
            f32 cur_dur;
            f32 start;
            f32 scale_xz;

            CoreObj_Leaf_0102(0x7FFF);
            cur_elapsed = (f32)host->elapsed_frames;
            cur_dur = state->duration;
            start = cur_dur * 0.3f;
            scale_xz = (((cur_elapsed - start) * (-0.399999976f * state->base_scale)) / ((cur_dur * 0.35f) - start)) + (0.9f * state->base_scale);
            state->primary->model->scale.z = scale_xz;
            state->primary->model->scale.x = scale_xz;
            state->primary->model->scale.y = sample_jitter_scale(0.3) * (0.6f * state->base_scale);
            update_sprite_flicker(state->primary, 0.2);
            elapsed = (f32)host->elapsed_frames;
        }
        sub_start = 0.35f;
    } else {
        sub_start = 0.35f;
        if (((duration * 0.35f) <= elapsed) && (state->primary != NULL)) {
            UiSprite_Step_0154(state->primary);
            state->primary = NULL;
            elapsed = (f32)host->elapsed_frames;
        }
    }

    *elapsed_out = elapsed;
    *sub_start_out = sub_start;
}

static void update_sub_sprites(IotaVfxHost *host, IotaVfxState *state, f32 elapsed, f32 sub_start) {
    f32 duration = state->duration;
    s32 i;

    if (((duration * sub_start) <= elapsed) && (elapsed < (duration * 0.5f))) {
        for (i = 0; i < 4; i++) {
            IotaVfxSprite *sub = state->sub_sprites[i];

            if (sub != NULL) {
                f32 scale_xz;

                if (((s32)host->elapsed_frames % (s32)(state->duration * 0.25f)) == 0) {
                    f32 angle_f = sample_random_angle();
                    f32 radius = sample_random_radius();

                    apply_xz_rot(sub, &gStaticData_0370, angle_f, radius);
                }
                scale_xz = sample_jitter_scale(0.5) * (0.1f * state->base_scale);
                sub->model->scale.z = scale_xz;
                sub->model->scale.x = scale_xz;
                sub->model->scale.y = sample_jitter_scale(0.5) * (0.4f * state->base_scale);
                sub->model->color_handle = ActorCore_Leaf_0003(state->sub_color, 0x10100020);
                update_sprite_flicker(sub, 0.3);
            } else {
                s16 kind = 0x28;
                f32 angle_f = sample_random_angle();
                f32 radius = sample_random_radius();
                Vec3f pos;
                IotaVfxSprite *sprite;

                if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 1.0) <= 0.5) {
                    kind = 0x29;
                }
                pos.z = 0.0f;
                pos.y = 0.0f;
                pos.x = 0.0f;
                sprite = UiSprite_Step_0114(host->sprite_context, kind, kind, &pos, host, 0x20000000);
                if (sprite != NULL) {
                    Vec3f scale;

                    scale.z = state->base_scale * 0.1f;
                    scale.x = scale.z;
                    scale.y = state->base_scale * 0.4f;
                    UiSprite_Math_0138(sprite, &scale, 0x8000);
                    apply_xz_rot(sprite, &gStaticData_0371, angle_f, radius);
                    UiSprite_Step_0144(sprite, state->sub_color, 0x800);
                    UiSprite_Step_0144(sprite, 0xFF, 0x400);
                    UiSprite_Step_0151(sprite, 8, 0x40);
                    UiSprite_Step_0151(sprite, 0x1000, 0x40);
                    UiSprite_Step_0151(sprite, 0x400, 0x80);
                    UiSprite_Step_0151(sprite, 0x10000000, 0x80);
                    UiSprite_Step_0151(sprite, 2, 0x40);
                    UiSprite_Step_0140(sprite, 0x60, 0x40);
                    UiSprite_Step_0140(sprite, 0x80, 0x80);
                    UiSprite_Step_0140(sprite, 0x200, 0x80);
                    UiSprite_Step_0140(sprite, 0x100, 0x80);
                    state->sub_sprites[i] = sprite;
                }
            }
        }
    } else if (((duration * 0.5f) <= elapsed) && (elapsed < (duration * 0.9f))) {
        for (i = 0; i < 4; i++) {
            IotaVfxSprite *sub = state->sub_sprites[i];

            if (sub != NULL) {
                f32 half_dur;
                f32 scale_xz;
                f32 cur_dur;
                f32 blend_t;
                void *color_ptr;
                s32 color_val;

                if (((s32)host->elapsed_frames % (s32)(state->duration * 0.25f)) == 0) {
                    f32 angle_f = sample_random_angle();
                    f32 radius = sample_random_radius();

                    apply_xz_rot(sub, &gStaticData_0372, angle_f, radius);
                }
                half_dur = state->duration * 0.5f;
                scale_xz = ((((f32)host->elapsed_frames - half_dur) * (-0.08f * state->base_scale)) / ((state->duration * 0.9f) - half_dur)) + (0.1f * state->base_scale);
                sub->model->scale.z = scale_xz;
                sub->model->scale.x = scale_xz;
                sub->model->scale.y = sample_jitter_scale(0.5) * (0.4f * state->base_scale);
                cur_dur = state->duration;
                half_dur = cur_dur * 0.5f;
                blend_t = ((f32)host->elapsed_frames - half_dur) / ((cur_dur * 0.9f) - half_dur);
                color_ptr = ActorCore_Leaf_0002(state->sub_color, (state->sub_color & ~0xFF) + 0x20, blend_t);
                memcpy(&color_val, &color_ptr, sizeof(color_val));
                sub->model->color_handle = ActorCore_Leaf_0003(color_val, 0x10100020);
                update_sprite_flicker(sub, 0.3);
            }
        }
    } else if ((duration * 0.9f) <= elapsed) {
        for (i = 0; i < 4; i++) {
            if (state->sub_sprites[i] != NULL) {
                UiSprite_Step_0154(state->sub_sprites[i]);
                state->sub_sprites[i] = NULL;
            }
        }
    }
}

static void update_beam_geometry(IotaVfxState *state) {
    IotaVfxTransform *model = state->beam_sprite->model;
    f32 beam_radius = (f32)((f64)(model->scale.x * 50.0f) * 0.1);
    f32 beam_height = (f32)((f64)(model->scale.y * 10.0f) * 0.1);
    f32 ray_thickness;
    s32 i;

    if (beam_radius < beam_height) {
        state->beams[0]->flags |= 0x100;
        for (i = 1; i < 4; i++) {
            state->beams[i]->flags &= (u16)~0x100;
        }
        Archive_Leaf_0097(&state->beams[0]->start_pos, &model->world_pos);
        Archive_Leaf_0097(&state->beams[0]->end_pos, &model->world_pos);
        state->beams[0]->end_pos.y += beam_height;
        ray_thickness = beam_radius;
    } else {
        s32 angle = 0;

        for (i = 0; i < 4; i++) {
            IotaVfxBeam *beam = state->beams[i];
            u16 a0 = (u16)(s16)angle;
            u16 a1 = (u16)(s16)(angle + 0x4000);

            beam->flags |= 0x100;
            beam->end_pos.y = 0.0f;
            beam->end_pos.x = (f32)((f64)(((f32)sins(a0) / 32768.0f) * beam_radius) * 1.2);
            beam->end_pos.z = (f32)((f64)(((f32)coss(a0) / 32768.0f) * beam_radius) * 1.2);
            beam->start_pos.y = 0.0f;
            beam->start_pos.x = (f32)((f64)(((f32)sins(a1) / 32768.0f) * beam_radius) * 1.2);
            beam->start_pos.z = (f32)((f64)(((f32)coss(a1) / 32768.0f) * beam_radius) * 1.2);
            Archive_Leaf_0095(&beam->start_pos, &beam->start_pos, &model->world_pos);
            Archive_Leaf_0095(&beam->end_pos, &beam->end_pos, &model->world_pos);
            ray_thickness = ((f64)beam_height < 10.0) ? 10.0f : beam_height;
            angle += 0x4000;
        }
    }

    for (i = 0; i < 4; i++) {
        IotaVfxBeam *beam = state->beams[i];

        if (beam->flags & 0x100) {
            f32 len;

            Archive_Leaf_0096(&beam->dir_vec, &beam->start_pos, &beam->end_pos);
            beam->thickness = ray_thickness;
            len = Archive_Math_0093(&beam->dir_vec);
            beam->length = len;
            if (len == 0.0f) {
                beam->start_pos.y = (f32)((f64)beam->start_pos.y + (-1.0));
                beam->dir_vec.y = 1.0f;
                beam->length = 1.0f;
            }
            beam->flags |= 0x60;
        }
    }
}

static void update_beam_sprite(IotaVfxHost *host, IotaVfxState *state, f32 *elapsed_out) {
    f32 elapsed = (f32)host->elapsed_frames;
    f32 duration = state->duration;
    s32 i;

    if (((duration * 0.05f) <= elapsed) && (elapsed < (duration * 0.15f))) {
        if (state->beam_sprite != NULL) {
            if (state->beam_variant == 2) {
                update_beam_variant2_height_and_yaw(host, state);
                elapsed = (f32)host->elapsed_frames;
            }
        } else {
            Vec3f pos;
            IotaVfxSprite *sprite;

            pos.z = 0.0f;
            pos.y = 0.0f;
            pos.x = 0.0f;
            sprite = UiSprite_Step_0114(host->sprite_context, 0xE, 0xE, &pos, host, 0x20000000);
            if (sprite != NULL) {
                Vec3f scale;

                if (state->beam_variant == 1) {
                    scale.z = 2.0f * state->base_scale;
                    scale.x = scale.z;
                    scale.y = (state->base_scale * 25.0f) * 3.0f;
                } else {
                    scale.z = 2.0f * state->base_scale;
                    scale.x = scale.z;
                    scale.y = state->base_scale * 25.0f;
                }
                UiSprite_Math_0138(sprite, &scale, 0x8000);
                if (state->beam_variant == 2) {
                    UiSprite_Step_0144(sprite, state->beam_color_a, 0x800);
                    UiSprite_Step_0144(sprite, state->beam_color_b, 0x400);
                } else {
                    UiSprite_Step_0144(sprite, 0, 0x800);
                    UiSprite_Step_0144(sprite, 0, 0x400);
                }
                UiSprite_Step_0151(sprite, 8, 0x40);
                UiSprite_Step_0151(sprite, 0x1000, 0x40);
                UiSprite_Step_0151(sprite, 2, 0x40);
                UiSprite_Step_0151(sprite, 0x400, 0x80);
                UiSprite_Step_0151(sprite, 0x20000000, 0x80);
                UiSprite_Step_0140(sprite, 0x60, 0x40);
                state->beam_sprite = sprite;
                for (i = 0; i < 4; i++) {
                    IotaVfxBeam *beam = GfxVfx_Step_0012(state->beam_sprite->model, 1, 0x100);

                    state->beams[i] = beam;
                    if (beam != NULL) {
                        beam->render_flags &= (u16)~3;
                        beam->render_flags &= (u16)~0x600;
                        beam->render_flags |= 0x800;
                        beam->beam_mode = 0x2002;
                        beam->max_width = 50.0f;
                        beam->min_width = 10.0f;
                        beam->flags &= (u16)~0x100;
                        beam->damage_or_param = (s16)state->beam_param;
                    }
                }
            }
            elapsed = (f32)host->elapsed_frames;
        }
    } else {
        f32 start = duration * 0.15f;
        f32 end = duration * 0.7f;

        if ((start <= elapsed) && (elapsed < end)) {
            if (state->beam_sprite != NULL) {
                if (state->beam_variant == 2) {
                    f32 angle_t = ((end - elapsed) * 16384.0f) / (end - start);
                    f32 scale_xz = ((1.0f - ((f32)sins((u16)angle_t) / 32768.0f)) * (12.0f * state->base_scale)) + (2.0f * state->base_scale);
                    f32 cur_elapsed;
                    f32 cur_dur;
                    f32 blend_start;

                    state->beam_sprite->model->scale.z = scale_xz;
                    state->beam_sprite->model->scale.x = scale_xz;
                    update_beam_variant2_height_and_yaw(host, state);
                    cur_elapsed = (f32)host->elapsed_frames;
                    cur_dur = state->duration;
                    blend_start = cur_dur * 0.15f;
                    state->beam_sprite->model->anim_handle = ActorCore_Leaf_0002(
                        state->beam_color_b,
                        state->beam_color_b & ~0xFF,
                        (cur_elapsed - blend_start) / ((cur_dur * 0.7f) - blend_start));
                    elapsed = (f32)host->elapsed_frames;
                } else if ((duration * 0.25f) <= elapsed) {
                    destroy_beam_vfx(state);
                    elapsed = (f32)host->elapsed_frames;
                }
            }
        } else if (((duration * 0.7f) <= elapsed) && (state->beam_sprite != NULL)) {
            destroy_beam_vfx(state);
            elapsed = (f32)host->elapsed_frames;
        }
    }

    *elapsed_out = elapsed;
}

void * WorldCol_Math_0106(void *node) {
    IotaVfxHost *host = node;
    IotaVfxState *state = UiSprite_Step_0162(host);
    f32 elapsed;
    f32 sub_start;

    update_primary_sprite(host, state, &elapsed, &sub_start);
    update_sub_sprites(host, state, elapsed, sub_start);
    if (state->beam_sprite != NULL) {
        update_beam_geometry(state);
    }
    update_beam_sprite(host, state, &elapsed);
    if (state->duration <= elapsed) {
        host->completed_count++;
    }
    return NULL;
}
