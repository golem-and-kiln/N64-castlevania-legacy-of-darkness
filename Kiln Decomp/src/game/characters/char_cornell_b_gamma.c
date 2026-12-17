/* Cornell whip/grapple extension, collision tracking, trail rendering, and retraction logic. */

#include "game_api.h"
#include "characters/char_cornell_b_gamma.h"

static const u16 sGrappleSfxIds[] = {
    0x0232U,
    0x02FEU,
    0x02FFU,
    0x0000U,
};

void CharCornellB_Math_0065(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleConfig *config = obj->config;
    CornellGrappleState *state = obj->state;
    CornellGrappleOwnerWork *owner_work = obj->owner_work;
    CornellGrappleActor *actor = obj->actor;
    CornellGrappleHitbox *hitbox = obj->hitbox;
    CornellFigNode *target_fig = config->target_fig;
    CornellFigNode *tail_fig;
    CornellFigNode *seg;
    Vec3f target_offset;
    s32 i;
    s16 range_val;

    state->target_fig = target_fig;
    state->retract_timer = 0;
    state->target_part_idx = config->part_index;

    if ((target_fig == NULL) || ((target_fig->kind_flags & 0x8000) != 0)) {
        obj->flags_5C &= ~4U;
    }

    if ((obj->flags_5C & 4U) != 0) {
        u8 has_target = 1;
        CornellGrappleActor *target_actor;

        Archive_Step_0184(0x20A);
        if (GfxVfx_Math_0050(state->target_fig, &target_offset, state->target_part_idx) == 0) {
            has_target = 0;
        }
        target_actor = state->target_fig->actor;
        if (target_actor == NULL) {
            has_target = 0;
        }

        if (has_target != 0) {
            f32 ratio = (f32)state->frame_count / (f32)config->duration;

            state->target_rel_y = target_actor->pos.y - target_offset.y;
            state->arc_height_scaled = config->arc_height_scale * ratio;
            state->arc_step_scaled = (s16)(s32)((f32)config->arc_step_scale * ratio);

            if (target_actor->pos.y < state->owner_actor->pos.y) {
                state->arc_peak_y = (f32)((f64)state->owner_actor->pos.y + 135.0);
            } else {
                state->arc_peak_y = (f32)((f64)target_actor->pos.y + 135.0);
            }
        } else {
            obj->flags_5C &= ~4U;
        }
    }

    if ((obj->flags_5C & 4U) == 0) {
        tail_fig = actor->fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
        tail_fig->kind_flags &= 0x7FFF;
        tail_fig->next_sibling->kind_flags &= 0x7FFF;
        obj->flags_5C |= 2U;
        Archive_Step_0184(0x20A);
    }

    tail_fig = actor->fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
    if (state->alpha < 0x50U) {
        tail_fig->slot_1C.bytes.alpha = 0x50U;
        for (i = 0; i < 2; i++) {
            tail_fig->kind_flags &= 0x7FFF;
        }
    }

    actor->pos = actor->fig->extra.matrix.trans;
    actor->fig->pos.x = 0.0f;
    actor->fig->pos.y = 0.0f;
    actor->fig->pos.z = 0.0f;

    CharCornellB_Math_0071(obj);
    CharCornellB_Leaf_0072(obj);

    seg = actor->fig->first_child;
    for (i = 0; (i < 6) && (seg != NULL); i++) {
        seg->slot_1C.bytes.alpha = 0xFFU;
        seg = seg->next_sibling;
    }

    for (i = 0; i < 5; i++) {
        state->pos_history[i] = actor->pos;
    }

    target_offset.x = 0.0f;
    target_offset.y = 0.0f;
    target_offset.z = 0.0f;

    WorldCol_Leaf_0096(&config->target_pos, &target_offset, &state->pitch_angle, &state->yaw_angle);
    state->speed = CoreObj_Math_0099(&config->target_pos, &target_offset);
    if ((obj->flags_5C & 2U) != 0) {
        state->speed = 16.0f;
    }

    state->state_param_2E = 0;
    state->swing_param_8C = 0;
    state->frame_count = 0;
    state->state_param_3E = 0;
    state->state_param_3C = 0;
    state->active_frames = 0;
    state->bounce_count = 0;
    state->pull_dist_limit_94 = 300.0f;
    state->pull_dist_limit_90 = 300.0f;
    state->state_param_2C = state->state_param_2E;
    state->swing_param_8A = state->swing_param_8C;

    if (hitbox != NULL) {
        hitbox->flags |= 0x900;
    }

    range_val = (s16)(s32)((f32)config->max_range * (state->scale / 0.08f));
    if ((f32)range_val < 300.0f) {
        range_val = 300;
    }
    hitbox->range = range_val;

    state->step_count = 0;
    state->swing_param_86 = 0;
    obj->flags_5C &= ~0xE0U;
    state->swing_param_88 = 0;
    state->swing_param_88 = 0x1C0;
    state->sfx_variant = (s8)(CoreObj_Leaf_0102(0x1000) % 3);
    obj->flags_5C &= ~1U;
    obj->flags_5C &= ~0x20000000U;
    obj->flags_5C |= 0x08000000U;
    obj->flags_5C &= ~0x02000000U;

    owner_work->vel_limit_44 = 50.0f;
    owner_work->vel_step_40 = 50.0f / 3.0f;

    CharCornellB_Leaf_0079(obj);

    if (Archive_Step_0220(state->light_handle) != 0) {
        Archive_Step_0211(state->light_handle);
        state->light_handle = 0;
    }

    state->sfx_cooldown = 0;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void CharCornellB_Math_0066(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleState *state = obj->state;
    CornellGrappleConfig *config = obj->config;
    CornellGrappleActor *actor = obj->actor;
    CornellGrappleHitbox *hitbox = obj->hitbox;
    CornellFigNode *actor_fig;
    s16 cur_range;
    f32 ratio;
    f64 ratio_d;
    f32 scaled_alpha;
    s32 i;

    if (state->sfx_cooldown != 0) {
        state->sfx_cooldown--;
    }

    if ((obj->flags_5C & 4U) != 0) {
        CharCornellB_Math_0074(obj);
    } else {
        state->frame_count++;
    }

    for (i = 4; i > 0; i--) {
        state->pos_history[i] = state->pos_history[i - 1];
    }

    WorldCol_Math_0095(&actor->pos, state->speed, (s16)(~state->pitch_angle), state->yaw_angle);
    state->pos_history[0] = actor->pos;

    CharCornellB_Leaf_0070(obj);
    actor_fig = actor->fig;
    CoreMath_Step_0098(actor_fig);
    actor_fig->flags |= 0x2000U;
    CharCornellB_Math_0071(obj);

    if (CharCornellB_Math_0069(obj) != 0) {
        Archive_Math_0176(sGrappleSfxIds[state->grapple_kind], &actor->pos);
        state->sfx_cooldown = 0;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
        return;
    }

    cur_range = (hitbox != NULL) ? hitbox->range : 0;
    if ((hitbox != NULL) && (hitbox->hit_flag != 0)) {
        s16 hit_step = hitbox->hit_step;

        if (state->sfx_cooldown == 0) {
            Archive_Math_0176(sGrappleSfxIds[state->grapple_kind], &actor->pos);
            state->sfx_cooldown = 0x1EU;
        }

        if (hit_step >= cur_range) {
            if (obj->hitbox != NULL) {
                obj->hitbox->flags &= ~0x0900;
            }
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
        } else {
            hitbox->range -= hit_step;
            if (CharCornellB_Leaf_0076(obj) == 0) {
                obj->flags_5C &= ~4U;
                return;
            }
        }
    }

    ratio = ((f32)cur_range - 300.0f) / ((f32)config->max_range - 300.0f);
    ratio_d = (f64)ratio;
    if (ratio_d > 1.0) {
        ratio = 1.0f;
        ratio_d = 1.0;
    }

    scaled_alpha = 255.0f * ratio;
    state->scale = (f32)(ratio_d * 0.08);
    state->alpha = (scaled_alpha < 0.0f) ? 0xFFU : (u8)(u32)scaled_alpha;

    if ((300.0 < (f64)CoreObj_Math_0099(&actor->pos, &state->owner_actor->pos)) ||
        ((f32)state->frame_count > 15.0f) || ((f32)state->bounce_count > 3.0f)) {
        obj->flags_5C |= 0x01000000U;
    }

    if ((obj->flags_5C & 0x01000000U) != 0) {
        state->retract_timer++;
        hitbox->range -= (s16)(s32)((f32)config->max_range / (kFloatConst_0276 * 0.67f));
        if ((f32)hitbox->range < 300.0f) {
            if (obj->hitbox != NULL) {
                obj->hitbox->flags &= ~0x0900;
            }
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
        }
    }

    state->active_frames++;
    state->step_count++;
    if (((f32)state->active_frames > 90.0f) && ((obj->flags_5C & 0x01000000U) == 0)) {
        obj->flags_5C |= 0x01000000U;
    }

    CharCornellB_Leaf_0072(obj);
    CharCornellB_Leaf_0079(obj);
}

void CharCornellB_Math_0067(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleActor *actor = obj->actor;
    CornellGrappleState *state = obj->state;
    CornellGrappleOwnerWork *owner_work = obj->owner_work;
    f32 vfx_scale;
    Vec3f eff_scale;
    void *sprite;

    Archive_Step_0184(0x82DE);
    if (Archive_Step_0220(state->light_handle) != 0) {
        Archive_Step_0211(state->light_handle);
        state->light_handle = 0;
    }

    obj->flags_5C |= 0x04000000U;
    obj->flags_5C &= ~1U;
    obj->flags_5C &= ~0x02000000U;

    vfx_scale = actor->fig->scale.x * 5.0f;
    eff_scale.z = vfx_scale;
    eff_scale.y = vfx_scale;
    eff_scale.x = vfx_scale;

    sprite = UiSprite_Step_0114(0, 0x1A, 0x1A, &actor->pos, 0, 0x20000000);
    if (sprite != NULL) {
        CornellFigNode *eff_fig = UiSprite_Step_0160(sprite);

        UiSprite_Math_0138(sprite, &eff_scale, 0x8000);
        UiSprite_Step_0145(sprite, 1);
        UiSprite_Step_0147(sprite, 3);
        UiSprite_Step_0144(sprite, actor->fig->param_18, 0x800);
        UiSprite_Step_0144(sprite, actor->fig->slot_1C.word, 0x400);

        if ((obj->flags_5C & 0x40000000U) == 0) {
            Vec3f scaled_normal;
            u32 i;

            Archive_Math_0094(&scaled_normal, &state->hit_normal, 2.0f);
            Archive_Leaf_0095(&eff_fig->pos, &actor->pos, &scaled_normal);
            eff_fig->flags &= 0xFF9FU;
            eff_fig->flags |= 0x4000U;
            CoreMath_Math_0003(eff_fig, 0, state->hit_normal.x, state->hit_normal.y, state->hit_normal.z);

            if (gGameState.state_field_0024 != 0) {
                for (i = 0; i < (u32)gGameState.state_field_0024; i++) {
                    if (i != (u32)(s32)gGameState.state_field_00A0) {
                        CoreObj_Leaf_0011(eff_fig->parts[gGameState.state_field_00A0], eff_fig->parts[i], 0x40U);
                    }
                }
            }
        }
    }

    if (obj->hitbox != NULL) {
        obj->hitbox->flags &= ~0x0900;
    }

    owner_work->vel_limit_44 = 80.0f;
    owner_work->vel_step_40 = 80.0f / 3.0f;
    CharCornellB_Leaf_0079(obj);
    obj->flags_5C &= 0xAFFFFFFFU;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 CharCornellB_Math_0068(void *node, void *origin, void *dir, void *out_pos, u8 mode, void *out_normal) {
    CornellGrappleObj *obj = node;
    CornellGrappleState *state = obj->state;
    Vec3f *hit_out = out_pos;
    CornellColResult col_res;
    s32 hit_type = 0;

    if ((mode == 0) || (mode == 2)) {
        f32 radius = 0.1f;
        s32 radius_bits = 0;

        memcpy(&radius_bits, &radius, sizeof(radius_bits));
        GfxRender_Math_0095(origin, dir, radius_bits, radius_bits, &col_res);
        if ((col_res.flags & 0x10000000U) != 0) {
            *hit_out = col_res.pos;
            hit_type = 1;
        }
    }

    if (mode == 1) {
        GfxRender_Math_0093(origin, dir, &col_res);
        if ((col_res.flags & 0x10000000U) != 0) {
            *hit_out = col_res.pos;
            hit_type = 2;
        }
    }

    if (mode == 3) {
        GfxRender_Math_0094(origin, dir, &col_res);
        if ((col_res.flags & 0x10000000U) != 0) {
            *hit_out = col_res.pos;
            hit_type = 2;
        }
    }

    if ((hit_type != 0) && (out_normal != NULL)) {
        Archive_Math_0112(out_normal, dir, &col_res.normal);
        Archive_Math_0094(out_normal, out_normal, 10.0f);
    }

    if (hit_type != 0) {
        Archive_Leaf_0097(&state->hit_normal, &col_res.normal);
    }

    return hit_type;
}

u8 CharCornellB_Math_0069(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleState *state = obj->state;
    CornellGrappleActor *actor = obj->actor;
    u8 mode = (u8)(state->step_count & 3U);
    Vec3f prev_pos;
    Vec3f delta;
    Vec3f hit_pos;
    u8 hit = 0;

    if ((mode == 0) || (mode == 2)) {
        prev_pos = state->pos_history[2];
    } else {
        prev_pos = state->pos_history[4];
    }

    delta.x = actor->pos.x - prev_pos.x;
    delta.y = actor->pos.y - prev_pos.y;
    delta.z = actor->pos.z - prev_pos.z;

    if (CharCornellB_Math_0068(obj, &prev_pos, &delta, &hit_pos, mode, NULL) != 0) {
        hit = 1;
        actor->pos = hit_pos;
    }

    return hit;
}

void CharCornellB_Leaf_0070(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleActor *actor = obj->actor;
    CornellGrappleState *state = obj->state;
    CornellFigNode *actor_fig;
    CornellFigNode *seg;
    Vec3f *prev_pos;
    f32 seg_dist;
    f32 step_dist;
    f32 cur_scale;
    f32 cur_alpha;
    s32 i;

    seg = actor->fig->first_child;
    for (i = 1; (i < 7) && (seg != NULL); i++) {
        if ((seg->kind_flags & 0x8000) != 0) {
            seg->pos = state->pos_history[1];
            seg->kind_flags &= 0x7FFF;
            break;
        }
        seg = seg->next_sibling;
    }

    seg_dist = Archive_Step_0092(&actor->pos, &state->pos_history[1]);
    if ((obj->flags_5C & 4U) != 0) {
        step_dist = seg_dist * 8.0f;
    } else {
        step_dist = (f32)((f64)seg_dist * 3.5);
    }

    actor_fig = actor->fig;
    prev_pos = &actor->pos;
    cur_scale = state->scale;
    cur_alpha = (f32)actor_fig->slot_1C.bytes.alpha;
    seg = actor_fig->first_child;

    for (i = 1; (i < 7) && (seg != NULL); i++) {
        if ((seg->kind_flags & 0x8000) == 0) {
            Vec3f dir;

            cur_alpha *= 0.8f;
            seg->slot_1C.bytes.alpha = (cur_alpha < 0.0f) ? 0xFFU : (u8)(u32)cur_alpha;
            cur_scale *= 0.9f;
            seg->scale.z = cur_scale;
            seg->scale.y = cur_scale;
            seg->scale.x = cur_scale;

            Archive_Leaf_0096(&dir, &seg->pos, prev_pos);
            Archive_Math_0094(&dir, &dir, cur_scale * step_dist);
            seg->pos.x = dir.x + prev_pos->x;
            seg->pos.y = dir.y + prev_pos->y;
            seg->pos.z = dir.z + prev_pos->z;
            prev_pos = &seg->pos;
        }
        seg = seg->next_sibling;
    }
}

void CharCornellB_Math_0071(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleState *state = obj->state;
    CornellFigNode *actor_fig = obj->actor->fig;
    CornellFigNode *trail_fig;
    u32 idx = 0;

    if (state->grapple_kind == 0) {
        return;
    }

    trail_fig = actor_fig->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
    if ((gGameState.state_field_2B62 == 0) || (trail_fig == NULL)) {
        return;
    }

    while ((idx < (u32)gGameState.state_field_2B62) && (trail_fig != NULL)) {
        s16 base_rot = trail_fig->extra.anim.base_angle;
        s16 rot_x = 0;
        Vec3f dir_vec;

        if (actor_fig != NULL) {
            f32 scale_mul = (state->grapple_kind == 2) ? 1.4f : 1.2f;
            f32 phase;
            f32 scaled_phase;
            u16 angle_arg;

            Archive_Leaf_0097(&trail_fig->pos, &actor_fig->extra.matrix.trans);
            Archive_Leaf_0097(&trail_fig->scale, &actor_fig->scale);
            trail_fig->scale.x *= scale_mul;
            trail_fig->scale.y *= scale_mul;
            trail_fig->scale.z *= scale_mul;

            if (trail_fig->extra.anim.timer == 0) {
                s16 dur = (s16)(s32)((((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 30.0) + 150.0);

                trail_fig->extra.anim.timer = dur;
                trail_fig->extra.anim.duration = dur;
                trail_fig->extra.anim.amplitude =
                    (s16)(s32)((((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001) * 256.0) + 12032.0);
            } else {
                trail_fig->extra.anim.timer--;
            }

            phase = (f32)trail_fig->extra.anim.timer / (f32)trail_fig->extra.anim.duration;
            if (base_rot > 0) {
                phase = 1.0f - phase;
            }

            scaled_phase = 65536.0f * phase;
            angle_arg = (scaled_phase < 0.0f) ? 0xFFFFU : (u16)(u32)scaled_phase;
            rot_x = (s16)(s32)((((f32)sins(angle_arg) / 32768.0f) * (f32)trail_fig->extra.anim.amplitude) +
                               (f32)base_rot);
        }

        trail_fig->rot.x = rot_x;
        trail_fig->rot.y += trail_fig->extra.anim.rot_speed;
        UiSprite_Math_0198(&dir_vec, 1.0f, trail_fig->rot.x, 0U);
        CoreMath_Math_0004(trail_fig, trail_fig->rot.y, dir_vec.x, dir_vec.y, dir_vec.z);

        if ((gGameState.state_field_052C % 2) != 0) {
            trail_fig->slot_1C.bytes.alpha = state->alpha;
        } else {
            f32 dim_alpha = (f32)state->alpha * 0.825f;

            trail_fig->slot_1C.bytes.alpha = (dim_alpha < 0.0f) ? 0xFFU : (u8)(u32)dim_alpha;
        }

        idx++;
        trail_fig = trail_fig->next_sibling;
    }
}

f32 CharCornellB_Leaf_0072(void *node) {
    CornellGrappleObj *obj = node;
    CornellFigNode *actor_fig = obj->actor->fig;
    f32 target_scale = obj->state->scale;

    if (target_scale == actor_fig->scale.x) {
        actor_fig->scale.x = (f32)((f64)target_scale - ((f64)target_scale * 0.05));
    } else {
        actor_fig->scale.x = target_scale;
    }

    if ((f64)actor_fig->scale.x == 0.0) {
        actor_fig->scale.x = 0.001f;
    }

    actor_fig->scale.z = actor_fig->scale.x;
    actor_fig->scale.y = actor_fig->scale.x;
    return actor_fig->scale.x;
}

void CharCornellB_Leaf_0073(void *node) {
    CornellGrappleObj *obj = node;
    CornellGrappleState *state = obj->state;
    CornellGrappleActor *actor = obj->actor;
    CornellFigNode *hand_fig = state->hand_fig;
    CornellFigNode *actor_fig;
    Vec3f pos;
    Vec3s rot;
    Vec3f scale;

    CoreMath_Step_0098(hand_fig);
    state->pos_history[0] = actor->pos;
    CoreObj_Math_0088(&hand_fig->extra.matrix, &pos, &rot, &scale);

    actor_fig = actor->fig;
    actor->pos = pos;
    actor->rot = rot;
    CoreMath_Step_0098(actor_fig);
    actor_fig->flags |= 0x2000U;

    if (Archive_Step_0220(state->light_handle) != 0) {
        state->light_pos = pos;
        Archive_Step_0218(state->light_handle, &state->light_pos);
    }
}
