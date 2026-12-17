/* Multi-part actor visual effect spawning, RDP display list setup, and state updates. */

#include "game_api.h"
#include "actor/entity_behavior_epsilon.h"
#include <string.h>

static s32 ptr_to_s32(const void *ptr) {
    s32 val = 0;

    memcpy(&val, &ptr, sizeof(val));
    return val;
}

static u32 ptr_to_low24(const void *ptr) {
    size_t addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return (u32)(addr & 0xFFFFFFU);
}

static Vec3f read_static_vec3f(const void *src_ptr) {
    const Vec3f *vec = src_ptr;

    return *vec;
}

static void set_figure_uniform_scale(ActorEpsilonFigure *fig, f32 scale) {
    fig->scale.z = scale;
    fig->scale.y = scale;
    fig->scale.x = scale;
}

static void apply_sprite_colors(ActorEpsilonSprite *sprite, s32 primary_color, s32 secondary_color) {
    UiSprite_Step_0144(sprite, primary_color, 0x800U);
    UiSprite_Step_0144(sprite, secondary_color, 0x400U);
}

static u16 scale_frame_count(f64 factor) {
    return (u16)(u32)((f64)kFloatConst_0276 * factor);
}

s32 ActorCore_Leaf_0057(s32 style_flags, void *parent_pos, void *offset_ptr, f32 scale) {
    Vec3f unused_vec = read_static_vec3f(&gStaticData_0398);
    Vec3f offset_b = read_static_vec3f(&gStaticData_0399);
    Vec3f offset_c = read_static_vec3f(&gStaticData_0400);
    const Vec3f *input_offset = offset_ptr;
    Vec3f neg_offset;
    u32 alt_mode_flag;
    s32 style_index;
    const void *raw_palette = &gStaticData_0397;
    const ActorEpsilonPaletteEntry *palette_table = raw_palette;
    const ActorEpsilonPaletteEntry *palette;
    ActorEpsilonSprite *base;
    ActorEpsilonSprite *prev_part;
    ActorEpsilonSprite *part_a;
    ActorEpsilonSprite *part_b;
    ActorEpsilonSprite *part_c;
    ActorEpsilonSprite *part_d;
    ActorEpsilonSprite *part_e;
    s32 idx;

    (void)unused_vec;
    alt_mode_flag = (u32)style_flags & CVL_FLAG_HIGH_BIT32;
    style_index = style_flags & 0x7FFFFFFF;
    palette = &palette_table[style_index];

    neg_offset.x = -input_offset->x;
    neg_offset.y = -input_offset->y;
    neg_offset.z = -input_offset->z;

    base = ActorCore_Leaf_0048(0, 0, 0, parent_pos, NULL, 0x20000000, 0, &neg_offset);
    if (base == NULL) {
        return 0;
    }

    set_figure_uniform_scale(base->figure, scale);
    UiSprite_Step_0150(base, (u16)(u32)kFloatConst_0276);

    if (alt_mode_flag == 0U) {
        prev_part = base;
        part_a = UiSprite_Step_0114(ptr_to_s32(base->figure), 0, 0, &offset_c, base, 0x20000000);
        if (part_a != NULL) {
            Vec3f offset_d = read_static_vec3f(&gStaticData_0401);
            ActorEpsilonFigure *fig_a = part_a->figure;

            prev_part = part_a;
            UiSprite_Math_0138(part_a, &offset_d, CVL_FLAG_HIGH_BIT16);
            fig_a->rot.y += 0x4000;
            fig_a->flags |= 0x80U;
            UiSprite_Step_0151(part_a, 0x4000, 0x80U);
            UiSprite_Step_0151(part_a, 0x20000, 0x80U);
            UiSprite_Step_0147(part_a, scale_frame_count(0.2));
            UiSprite_Step_0153(part_a);
            part_a->scale.x = (f32)((f64)fig_a->scale.x * 5.0);
            part_a->scale.y = (f32)((f64)fig_a->scale.y * 5.0);
            part_a->scale.z = (f32)((f64)fig_a->scale.z * 5.0);
            UiSprite_Step_0151(part_a, 0x08000000, 0x80U);
        } else {
            UiSprite_Step_0154(base);
        }

        part_b = UiSprite_Step_0114(ptr_to_s32(prev_part->figure), 0, 0, &offset_b, prev_part, 0x20000000);
        if (part_b != NULL) {
            Vec3f offset_e = read_static_vec3f(&gStaticData_0402);
            ActorEpsilonFigure *fig_b = part_b->figure;

            fig_b->dl_offset = CVL_SEG06_OFF_03E3D8 | 0x40000000U;
            fig_b->tex_offset_a = ptr_to_low24(&gStaticData_0298);
            fig_b->flags |= 0x1080U;
            fig_b->type_id |= 0x200U;
            UiSprite_Math_0138(part_b, &offset_e, CVL_FLAG_HIGH_BIT16);
            apply_sprite_colors(part_b, palette->color_a0, palette->color_a1);
            UiSprite_Step_0151(part_b, 0x01000000, 0x80U);
            UiSprite_Step_0151(part_b, 0x4000, 0x80U);
            UiSprite_Step_0147(part_b, scale_frame_count(0.3));
        } else {
            UiSprite_Step_0154(base);
        }

        part_c = UiSprite_Step_0114(ptr_to_s32(base->figure), 0, 0, &offset_c, base, 0x20000000);
        if (part_c != NULL) {
            Vec3f offset_f = read_static_vec3f(&gStaticData_0403);
            ActorEpsilonFigure *fig_c = part_c->figure;

            fig_c->dl_offset = CVL_SEG06_OFF_03E0C0 | 0x40000000U;
            fig_c->tex_offset_b = ptr_to_low24(&gStaticData_0298);
            fig_c->flags |= 0x1080U;
            fig_c->type_id |= 0x200U;
            UiSprite_Math_0138(part_c, &offset_f, CVL_FLAG_HIGH_BIT16);
            apply_sprite_colors(part_c, palette->color_b0, palette->color_b1);
            UiSprite_Step_0151(part_c, 0x01000000, 0x80U);
            UiSprite_Step_0151(part_c, 0x4000, 0x80U);
            UiSprite_Step_0151(part_c, 0x20000, 0x80U);
            UiSprite_Step_0147(part_c, scale_frame_count(0.15));
            UiSprite_Step_0153(part_c);
            part_c->scale.x = 0.2f;
            part_c->scale.y = 0.2f;
            part_c->scale.z = 0.3f;
            UiSprite_Step_0151(part_c, 0x08000000, 0x80U);
        } else {
            UiSprite_Step_0154(base);
        }
    }

    part_d = UiSprite_Step_0114(0, 0x22, 0x22, parent_pos, NULL, 0x20000000);
    if (part_d != NULL) {
        f32 scaled = (f32)((f64)scale * 0.4);

        part_d->scale.x = scaled;
        part_d->scale.y = scaled;
        part_d->scale.z = scaled;
        UiSprite_Step_0151(part_d, 0x08000000, 0x80U);
        UiSprite_Step_0147(part_d, scale_frame_count(0.2));
        apply_sprite_colors(part_d, palette->color_c0, palette->color_c1);
    }

    for (idx = 0; idx < 2; idx++) {
        ActorEpsilonSprite *ring_part = UiSprite_Step_0114(0, 0x23, 0x23, parent_pos, NULL, 0x20000000);

        if (ring_part != NULL) {
            u32 rand_val;

            set_figure_uniform_scale(ring_part->figure, (f32)((f64)scale * 0.2));
            apply_sprite_colors(ring_part, palette->color_d0, palette->color_d1);
            rand_val = (u32)CoreObj_Leaf_0102(10000);
            ring_part->figure->rot.z = (s16)((f64)rand_val * 0.0001 * 65536.0);
            UiSprite_Step_0145(ring_part, 1U);
            UiSprite_Step_0149(ring_part, 2U);
        }
    }

    part_e = UiSprite_Step_0114(0, 0x2A, 0x2A, parent_pos, NULL, 0x20000000);
    if (part_e != NULL) {
        set_figure_uniform_scale(part_e->figure, (f32)((f64)scale * 0.2));
        apply_sprite_colors(part_e, palette->color_e0, palette->color_e1);
        UiSprite_Step_0145(part_e, 2U);
        UiSprite_Step_0149(part_e, 2U);
    }

    if (alt_mode_flag == 0U) {
        ActorEpsilonSprite *part_f = UiSprite_Step_0114(0, 0x2E, 0x2E, parent_pos, NULL, 0x20000000);
        ActorEpsilonSprite *part_g;

        if (part_f != NULL) {
            set_figure_uniform_scale(part_f->figure, (f32)((f64)scale * 0.15));
            apply_sprite_colors(part_f, palette->color_f0, palette->color_f1);
            UiSprite_Step_0145(part_f, 1U);
            UiSprite_Step_0149(part_f, 2U);
        }

        part_g = UiSprite_Step_0112(0, 0x49);
        if (part_g != NULL) {
            set_figure_uniform_scale(part_g->figure, (f32)((f64)scale * 0.05));
            UiSprite_Math_0136(part_g, parent_pos, CVL_FLAG_HIGH_BIT16);
            apply_sprite_colors(part_g, palette->color_g0, palette->color_g1);
            UiSprite_Step_0147(part_g, (u16)(u32)(kFloatConst_0276 / 5.0f));
        }
    } else {
        const void *raw_desc_a = &gStaticData_0318;
        const ActorEpsilonEffectDesc *desc_a = raw_desc_a;
        const void *raw_desc_b = &gStaticData_0316;
        const ActorEpsilonEffectDesc *desc_b = raw_desc_b;
        ActorEpsilonEffectDesc local_desc = *desc_a;
        ActorEpsilonSprite *alt_burst;
        ActorEpsilonSprite *alt_pillar;

        local_desc.words[0] |= 0x100000U;
        alt_burst = UiSprite_Step_0115(0, 0xF, parent_pos, NULL, &local_desc, 0x20800000);
        if (alt_burst != NULL) {
            f64 d_scale = (f64)scale;
            f32 scale_x = (f32)(d_scale * 0.2);

            UiSprite_Step_0140(alt_burst, 0x20U, 0x40U);
            apply_sprite_colors(alt_burst, palette->color_g0, palette->color_g1);
            UiSprite_Step_0151(alt_burst, 0x08000000, 0x80U);
            UiSprite_Step_0151(alt_burst, 0x10000, 0x80U);
            UiSprite_Step_0151(alt_burst, 0x20000, 0x80U);
            UiSprite_Step_0151(alt_burst, 0x4000, 0x80U);
            alt_burst->figure->scale.x = scale_x;
            alt_burst->figure->scale.y = (f32)(d_scale * 0.005);
            alt_burst->figure->scale.z = (f32)(d_scale * 0.1);
            alt_burst->scale.x = alt_burst->figure->scale.x * 5.0f;
            alt_burst->scale.y = (f32)(d_scale * 0.035);
            alt_burst->scale.z = alt_burst->figure->scale.z * 5.0f;
            UiSprite_Math_0155(alt_burst, (f32)((d_scale * 0.02) / ((f64)kFloatConst_0276 * 0.1)));
            UiSprite_Step_0150(alt_burst, scale_frame_count(0.1));
            UiSprite_Step_0147(alt_burst, scale_frame_count(0.1));
        }

        local_desc = *desc_b;
        local_desc.words[0] |= 0x100000U;
        alt_pillar = UiSprite_Step_0115(0, 0, parent_pos, NULL, &local_desc, 0x20800000);
        if (alt_pillar != NULL) {
            Vec3f offset_g = read_static_vec3f(&gStaticData_0404);
            f64 d_scale = (f64)scale;
            f32 scale_y = (f32)(d_scale * 0.2);
            f32 scale_xz = (f32)(d_scale * 0.005);
            f32 vel_xz = (f32)(d_scale * 0.035);
            ActorEpsilonSprite *alt_cap;

            UiSprite_Step_0140(alt_pillar, 0x40U, 0x80U);
            alt_pillar->figure->scale.x = scale_xz;
            alt_pillar->figure->scale.y = scale_y;
            alt_pillar->figure->scale.z = scale_xz;
            alt_pillar->scale.x = vel_xz;
            alt_pillar->scale.y = alt_pillar->figure->scale.y * 5.0f;
            alt_pillar->scale.z = vel_xz;
            UiSprite_Step_0151(alt_pillar, 0x08000000, 0x80U);
            UiSprite_Step_0151(alt_pillar, 0x20000, 0x80U);
            UiSprite_Step_0151(alt_pillar, 0x10000, 0x80U);
            UiSprite_Step_0151(alt_pillar, 0x4000, 0x80U);
            UiSprite_Math_0155(alt_pillar, (f32)((d_scale * 0.02) / ((f64)kFloatConst_0276 * 0.1)));
            UiSprite_Step_0150(alt_pillar, scale_frame_count(0.1));
            UiSprite_Step_0147(alt_pillar, scale_frame_count(0.1));

            alt_cap = UiSprite_Step_0114(ptr_to_s32(alt_pillar->figure), 0xF, 0xF, &offset_g, alt_pillar, 0x20000000);
            if (alt_cap != NULL) {
                UiSprite_Step_0140(alt_cap, 0x60U, 0x40U);
                set_figure_uniform_scale(alt_cap->figure, 1.0f);
                UiSprite_Step_0150(alt_cap, scale_frame_count(0.1));
                UiSprite_Step_0151(alt_cap, 0x4000, 0x80U);
                UiSprite_Step_0147(alt_cap, scale_frame_count(0.1));
                apply_sprite_colors(alt_cap, palette->color_g0, palette->color_g1);
            }
        }
    }

    return ptr_to_s32(base);
}

void ActorCore_Leaf_0058(void) {
    void *raw_dl = &gStaticData_0406;
    u32 *dl = raw_dl;
    u32 width_bits = (u32)(gGameState.state_field_004C - 1) & 0x3FFU;
    u32 height_bits = (u32)(gGameState.state_field_004E - 1) & 0x3FFU;

    dl[2] = 0xE3000A01U;
    dl[4] = 0xE200001CU;
    dl[5] = 0x00504340U;
    dl[6] = 0xFCFFFFFFU;
    dl[7] = 0xFFFDF6FBU;
    dl[0] = 0xE7000000U;
    dl[1] = 0U;
    dl[3] = 0U;
    dl[8] = (width_bits << 14) | 0xF6000000U | (height_bits * 4U);
    dl[9] = 0U;
    dl[10] = 0xE7000000U;
    dl[11] = 0U;
    dl[13] = 0x30U;
    dl[12] = 0xE3001A01U;
    dl[14] = 0xE3001801U;
    dl[15] = 0U;
    dl[16] = 0xE2001D00U;
    dl[17] = 0U;
    dl[18] = 0xE2001E01U;
    dl[19] = 0U;
    dl[20] = 0xDF000000U;
    dl[21] = 0U;
}

s32 ActorCore_Math_0059(void *owner, void *target_pos, f32 param) {
    Vec3f pos = { 0.0f, 0.0f, 0.0f };
    ActorEpsilonFigure *owner_fig = owner;
    ActorEpsilonSprite *effect;
    ActorEpsilonExtra *extra;
    void *root_fig = NULL;
    ActorEpsilonFigure *fig;
    const void *raw_pts = &gStaticData_0407;
    const ActorEpsilonOffsetPair *pts = raw_pts;
    s32 (*step_fn)(void *node) = ActorCore_Step_0060;
    void *step_fn_ptr = NULL;
    s32 idx;

    if (owner_fig != NULL) {
        if ((owner_fig->flags & CVL_FLAG_HIGH_BIT16) != 0U) {
            Archive_Leaf_0095(&pos, target_pos, &owner_fig->world_pos);
        } else {
            Archive_Leaf_0095(&pos, target_pos, &owner_fig->pos);
        }
    }

    effect = UiSprite_Step_0114(0, 0, 0, &pos, NULL, 0x20800000);
    if (effect == NULL) {
        return 0;
    }

    extra = UiSprite_Step_0162(effect);
    UiSprite_Step_0151(effect, 2, 0x40U);
    ActorCore_Leaf_0058();
    CoreObj_Step_0117(effect->figure, 0U);

    memcpy(&root_fig, gStaticData_1623, sizeof(u32));
    fig = CoreObj_Math_0131(0x10, root_fig);
    effect->figure = fig;
    if (fig != NULL) {
        fig->dl_offset = ptr_to_low24(&gStaticData_0406);
        CoreMath_Leaf_0187(effect->figure, 0, -0x100);
        CoreMath_Leaf_0187(effect->figure, 1, 0);
        Archive_Leaf_0097(&effect->figure->pos, &pos);
    }

    if (extra == NULL) {
        UiSprite_Step_0154(effect);
        return 0;
    }

    set_figure_uniform_scale(effect->figure, 1.0f);
    memcpy(&step_fn_ptr, &step_fn, sizeof(step_fn));
    UiSprite_Step_0152(effect, step_fn_ptr);

    for (idx = 0; idx < 6; idx++) {
        ActorEpsilonFigure *child = CoreObj_Math_0131(0x10, effect->figure);

        if (child == NULL) {
            UiSprite_Step_0154(effect);
            return 0;
        }

        child->type_id |= 0x200U;
        child->flags |= 0x10E0U;
        child->dl_offset = CVL_SEG06_OFF_03CF08;
        child->mat_index = 0xB2U;
        child->tex_offset_a = ptr_to_low24(&gStaticData_0405);
        CoreMath_Leaf_0187(child, 0, pts[idx].x);
        CoreMath_Leaf_0187(child, 1, pts[idx].y);
        set_figure_uniform_scale(child, 0.1f);
    }

    extra->flags = 0U;
    extra->owner = owner;
    CoreObj_Leaf_0011(target_pos, &extra->target_pos, 0xCU);
    extra->param = param;
    extra->progress = 0.0f;
    extra->duration = 36.0f;
    extra->threshold = 0.7f;

    for (idx = 5; idx >= 0; idx--) {
        u32 rand_val = (u32)CoreObj_Leaf_0102(10000);

        extra->rates[idx] = (f32)(((f64)rand_val * 0.0001 * 0.1) + 0.05);
    }

    return ptr_to_s32(effect);
}

s32 ActorCore_Step_0060(void *node) {
    ActorEpsilonSprite *sprite = node;
    ActorEpsilonExtra *extra = UiSprite_Step_0162(sprite);
    const void *raw_tick = &gWorkMem_0421;
    const u16 *tick_ptr = raw_tick;
    const void *raw_table = &gStaticData_0408;
    const ActorEpsilonStateFn *state_table = raw_table;

    if ((*tick_ptr % 3U) == 0U) {
        if (ActorCore_Leaf_0066(sprite) != 0) {
            extra->flags |= 1U;
        } else {
            extra->flags &= ~1U;
        }
    }

    ActorCore_Leaf_0067(sprite);
    state_table[sprite->state](sprite);
    return 0;
}

void ActorCore_Leaf_0061(void *node) {
    ActorEpsilonSprite *sprite = node;
    ActorEpsilonExtra *extra = UiSprite_Step_0162(sprite);

    if ((extra->flags & 1U) != 0U) {
        sprite->state += 1U;
    }
}

void ActorCore_Leaf_0062(void *node) {
    ActorEpsilonSprite *sprite = node;
    ActorEpsilonExtra *extra = UiSprite_Step_0162(sprite);
    const void *raw_gs_time = &gGameState.state_field_0008;
    const f32 *gs_time_ptr = raw_gs_time;
    f32 gs_time = *gs_time_ptr;
    u32 total_steps = (u32)(gs_time * 0.2f);

    extra->progress += 1.0f / (f32)total_steps;
    if ((extra->flags & 1U) == 0U) {
        u32 rem_steps = (u32)(gs_time * 0.2f);

        sprite->state = 3U;
        sprite->timer = (s16)((f64)rem_steps * (1.0 - (f64)extra->progress));
        return;
    }

    if ((f64)extra->progress >= 1.0) {
        sprite->timer = 0;
        sprite->state += 1U;
    }
}
