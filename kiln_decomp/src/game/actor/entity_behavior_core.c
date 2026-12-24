/* Actor behavior helpers: color blending/jitter, particle bursts, sprite frame stepping, and trail emission. */

#include <string.h>
#include "game_api.h"
#include "actor/entity_behavior_core.h"

/* Interpolate one 8-bit color channel from base toward target using blend factor t. */
static u32 actor_lerp_channel(u32 base_chan, u32 target_chan, f32 blend) {
    s32 delta = (s32)target_chan - (s32)base_chan;
    return (u32)((f32)base_chan + ((f32)delta * blend));
}

/* Apply symmetric random jitter of amplitude range to one 8-bit color channel and clamp to [0, 255]. */
static u32 actor_jitter_channel(u32 base_chan, s16 range) {
    s16 delta;
    s32 result;

    if (range == 0) {
        return base_chan;
    }

    delta = (s16)(range - (s16)CoreObj_Leaf_0102((s32)(((s32)range * 2) & 0xFFFF)));
    result = (s16)(delta + (s16)base_chan);
    if (result < 0) {
        return 0U;
    }
    if (result >= 0x100) {
        return 0xFFU;
    }
    return (u32)result;
}

s32 ActorCore_Leaf_0001(void *node, s32 unused_a1, f32 unused_a2) {
    ActorBehaviorObj *obj = node;
    ActorFigNode *fig = obj->fig;
    ActorFigNode *target = fig->target_fig;
    u16 max_frames = fig->z_or_fade.fade.max_frames;
    u8 end_alpha = fig->z_or_fade.fade.end_alpha;
    u8 start_alpha = fig->z_or_fade.fade.start_alpha;

    (void)unused_a1;
    (void)unused_a2;

    if (target == NULL) {
        return UiSprite_Step_0154(node);
    }

    fig->pos.x = target->world_x;
    obj->fig->pos.y = target->world_y;
    obj->fig->pos.z = target->z_or_fade.world_z;

    if (obj->timer <= max_frames) {
        f32 t = (f32)obj->timer / (f32)max_frames;
        f32 alpha_f = (t * ((f32)end_alpha - (f32)start_alpha)) + (f32)start_alpha;
        obj->fig->color1.ch.a = (s8)(u32)alpha_f;
    }

    return 0;
}

void *ActorCore_Leaf_0002(s32 color_a, s32 color_b, f32 blend) {
    u32 r_a = ((u32)color_a >> 24) & 0xFFU;
    u32 g_a = ((u32)color_a >> 16) & 0xFFU;
    u32 b_a = ((u32)color_a >> 8) & 0xFFU;
    u32 a_a = (u32)color_a & 0xFFU;

    u32 r_b = ((u32)color_b >> 24) & 0xFFU;
    u32 g_b = ((u32)color_b >> 16) & 0xFFU;
    u32 b_b = ((u32)color_b >> 8) & 0xFFU;
    u32 a_b = (u32)color_b & 0xFFU;

    u32 r_out = actor_lerp_channel(r_a, r_b, blend);
    u32 g_out = actor_lerp_channel(g_a, g_b, blend);
    u32 b_out = actor_lerp_channel(b_a, b_b, blend);
    u32 a_out = actor_lerp_channel(a_a, a_b, blend);

    u32 packed = (r_out << 24) + ((g_out & 0xFFU) << 16) + ((b_out & 0xFFU) << 8) + (a_out & 0xFFU);
    void *result = NULL;

    memcpy(&result, &packed, sizeof(packed));
    return result;
}

s32 ActorCore_Leaf_0003(s32 base_color, s32 jitter_mask) {
    u32 r = actor_jitter_channel(((u32)base_color >> 24) & 0xFFU, (s16)(((u32)jitter_mask >> 24) & 0xFFU));
    u32 g = actor_jitter_channel(((u32)base_color >> 16) & 0xFFU, (s16)(((u32)jitter_mask >> 16) & 0xFFU));
    u32 b = actor_jitter_channel(((u32)base_color >> 8) & 0xFFU, (s16)(((u32)jitter_mask >> 8) & 0xFFU));
    u32 a = actor_jitter_channel((u32)base_color & 0xFFU, (s16)((u32)jitter_mask & 0xFFU));

    return (s32)((r << 24) + ((g & 0xFFU) << 16) + ((b & 0xFFU) << 8) + (a & 0xFFU));
}

void *ActorCore_Leaf_0004(void *node, void *target) {
    ActorBehaviorObj *obj = node;
    ActorFigNode *target_fig = target;

    if (obj == NULL || target_fig == NULL) {
        return NULL;
    }

    if (target_fig->flags & CVL_FLAG_HIGH_BIT16) {
        CoreMath_Step_0098(target_fig);
        obj->fig->pos.x = target_fig->world_x;
        obj->fig->pos.y = target_fig->world_y;
        obj->fig->pos.z = target_fig->z_or_fade.world_z;
    } else {
        obj->fig->pos.x = target_fig->pos.x;
        obj->fig->pos.y = target_fig->pos.y;
        obj->fig->pos.z = target_fig->pos.z;
    }

    return obj;
}

s32 ActorCore_Leaf_0005(s16 kind_a, s16 kind_b, void *parent, f32 pos_x, f32 pos_y, f32 pos_z,
                        f32 rot_x, f32 rot_y, f32 rot_z, void *color0, void *color1,
                        s32 anim_mode, s32 life_mode) {
    Vec3f pos;
    Vec3f rot;
    void *sprite;
    s32 result = 0;

    pos.x = pos_x;
    pos.y = pos_y;
    pos.z = pos_z;
    sprite = UiSprite_Step_0114((s32)kind_b, kind_a, kind_a, &pos, parent, 0x20000000);
    if (sprite != NULL) {
        s32 col0_val = 0;
        s32 col1_val = 0;

        rot.x = rot_x;
        rot.y = rot_y;
        rot.z = rot_z;
        UiSprite_Math_0138(sprite, &rot, 0x8000U);

        memcpy(&col0_val, &color0, sizeof(col0_val));
        memcpy(&col1_val, &color1, sizeof(col1_val));
        UiSprite_Step_0144(sprite, col0_val, 0x800U);
        UiSprite_Step_0144(sprite, col1_val, 0x400U);

        if (anim_mode != 0) {
            UiSprite_Step_0150(sprite, (u16)(anim_mode & 0xFFFF));
        } else {
            UiSprite_Step_0151(sprite, 0x1000, 0x40U);
        }

        if (life_mode != 0) {
            UiSprite_Step_0147(sprite, (u16)(life_mode & 0xFFFF));
        }
    }

    memcpy(&result, &sprite, sizeof(result));
    return result;
}

s32 ActorCore_Leaf_0006(s32 owner, f32 pos_x, f32 pos_y, f32 pos_z, s32 anim_mode, s32 life_mode,
                        void *target_color, f32 extra_a, f32 extra_b) {
    Vec3f pos;
    Vec3f scale;
    void *owner_ptr = NULL;
    void *sprite;
    s32 result = 0;

    pos.x = pos_x;
    pos.y = pos_y;
    pos.z = pos_z;
    memcpy(&owner_ptr, &owner, sizeof(owner_ptr));
    sprite = UiSprite_Step_0114(0, 1, 1, &pos, owner_ptr, 0x20000000);
    if (sprite != NULL) {
        s32 col_val = 0;
        ActorSpriteExtra *extra;

        scale.x = gStaticData_1144;
        scale.y = gStaticData_1144;
        scale.z = gStaticData_1144;
        UiSprite_Math_0138(sprite, &scale, 0x8000U);

        memcpy(&col_val, &target_color, sizeof(col_val));
        UiSprite_Step_0144(sprite, col_val, 0x800U);
        UiSprite_Step_0144(sprite, col_val, 0x400U);

        if (anim_mode != 0) {
            UiSprite_Step_0150(sprite, (u16)(anim_mode & 0xFFFF));
        } else {
            UiSprite_Step_0151(sprite, 0x1000, 0x40U);
        }

        if (life_mode != 0) {
            UiSprite_Step_0147(sprite, (u16)(life_mode & 0xFFFF));
        }

        UiSprite_Step_0151(sprite, 2, 0x40U);
        UiSprite_Step_0140(sprite, 0x80U, 0x80U);

        extra = UiSprite_Step_0159(sprite);
        if (extra != NULL) {
            extra->target = target_color;
            extra->extra_val_c = extra_b;
            extra->extra_val_10 = extra_a;
        }
    }

    memcpy(&result, &sprite, sizeof(result));
    return result;
}

void ActorCore_Leaf_0007(void *node, f32 scale_factor) {
    ActorFigNode *fig = node;
    Vec3f pos;
    void *sprite;

    pos.x = fig->world_x;
    pos.y = fig->world_y;
    pos.z = fig->z_or_fade.world_z;

    sprite = UiSprite_Step_0114(0, 0x23, 0x23, &pos, NULL, 0x30000000);
    if (sprite != NULL) {
        ActorBehaviorObj *sprite_obj = sprite;
        ActorFigNode *sfig = sprite_obj->fig;
        f32 scaled = gStaticData_1145 * scale_factor;
        u32 rand_angle;

        sfig->scale.z = scaled;
        sfig->scale.y = scaled;
        sfig->scale.x = scaled;

        UiSprite_Step_0144(sprite, 0x4000C0FF, 0x800U);
        UiSprite_Step_0144(sprite, 0x200080FF - CoreObj_Leaf_0102(0x40), 0x400U);

        rand_angle = (u32)CoreObj_Leaf_0102(0x2710);
        sprite_obj->fig->rot.z = (s16)((f64)rand_angle * 0.0001 * 65536.0);
    }
}

void ActorCore_Math_0008(void *node, f32 probability) {
    ActorFigNode *root = node;
    f64 threshold = (f64)probability;
    const f64 norm = 0.0001;

    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child, (f32)(((f64)r * norm * 0.4) + 0.6));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child, (f32)(((f64)r * norm * 0.4) + 0.6));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->first_child, (f32)(((f64)r * norm * 0.4) + 0.6));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->first_child->next_sibling->first_child,
                            (f32)(((f64)r * norm * 0.4) + 0.6));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->first_child->next_sibling->first_child->first_child,
                            (f32)(((f64)r * norm * 0.3) + 0.5));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->first_child->next_sibling->next_sibling->first_child,
                            (f32)(((f64)r * norm * 0.4) + 0.6));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child,
                            (f32)(((f64)r * norm * 0.3) + 0.5));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->next_sibling->first_child,
                            (f32)(((f64)r * norm * 0.3) + 0.5));
    }
    if (((f64)(u32)CoreObj_Leaf_0102(0x2710) * norm * 1.0) < threshold) {
        u32 r = (u32)CoreObj_Leaf_0102(0x2710);
        ActorCore_Leaf_0007(root->first_child->first_child->next_sibling->next_sibling->first_child,
                            (f32)(((f64)r * norm * 0.3) + 0.5));
    }
}

void *ActorCore_Leaf_0009(void *node) {
    ActorBehaviorObj *obj = node;
    s16 reset_frame = (s16)((obj->anim.ctrl & 0x9FFFU) - 2U);

    obj->fig->frame_prev = (u16)reset_frame;
    obj->fig->frame_cur = (u16)reset_frame;
    obj->anim.frame_counter = 0;

    return UiSprite_Step_0151(node, 0x01000000, 0x40U);
}

void ActorCore_Step_0010(void *node) {
    ActorBehaviorObj *obj = node;

    if (!(obj->flags & 0x0A000000U) || (obj->anim.ctrl & 0x2000U)) {
        if (ActorCore_Math_0011(&obj->anim, obj->fig) == 0x8000) {
            obj->state_flags |= 8U;
            obj->state_flags &= 0xFEFFFFFFU;
        }
    }
}

s32 ActorCore_Math_0011(void *anim_ptr, void *fig_ptr) {
    ActorAnimState *anim = anim_ptr;
    ActorFigNode *fig = fig_ptr;
    u16 frame_ret;
    f32 progress;

    if (anim->frame_duration == 0) {
        return 0;
    }

    if (anim->frame_counter < anim->frame_duration) {
        anim->frame_counter = (u8)(anim->frame_counter + 1U);
        frame_ret = fig->frame_cur;
    } else {
        u16 ctrl = anim->ctrl;

        anim->frame_counter = 1;
        fig->frame_cur = (u16)(fig->frame_cur - 1U);
        fig->frame_prev = (u16)(fig->frame_prev - 1U);

        if (ctrl & 0x2000U) {
            if (fig->frame_cur == 0xFFFFU) {
                frame_ret = (u16)((ctrl & 0x9FFFU) - 2U);
                fig->frame_prev = frame_ret;
                fig->frame_cur = frame_ret;
            } else {
                frame_ret = fig->frame_cur;
            }
        } else {
            frame_ret = fig->frame_cur;
            if (frame_ret == 0xFFFFU) {
                frame_ret = 0x8000U;
                fig->frame_prev = 0;
                fig->frame_cur = 0;
            }
        }
    }

    progress = (1.0f / (f32)anim->frame_duration) * (f32)anim->frame_counter;
    if (anim->flags & 2U) {
        u32 alpha = (u32)((1.0f - progress) * 255.0f) & 0xFFU;
        u32 color_val = (fig->color0 & ~0xFFU) | alpha;
        CoreMath_Leaf_0187(fig, 0, (s32)color_val);
    }

    return (s32)frame_ret;
}

void *ActorCore_Leaf_0012(void *owner, s16 mode) {
    Vec3f pos = { 0.0f, 0.0f, 0.0f };
    s32 owner_val = 0;
    void *sprite = NULL;
    ActorBehaviorObj *sprite_obj;
    ActorTrailState *state;
    ActorFigNode *sfig;
    ActorBehaviorCallback cb = ActorCore_Leaf_0013;
    void *cb_ptr = NULL;

    memcpy(&owner_val, &owner, sizeof(owner_val));

    switch (mode) {
    case ACTOR_TRAIL_MODE_0:
        UiSprite_Step_0114(owner_val, 0, 0, &pos, NULL, 0x20000000);
        /* fallthrough */
    case ACTOR_TRAIL_MODE_1:
        sprite = UiSprite_Step_0114(owner_val, 0x2B, 0x2B, &pos, NULL, 0x20800000);
        if (sprite != NULL) {
            ActorSpriteExtra *extra = UiSprite_Step_0159(sprite);
            if (extra != NULL) {
                extra->linked_sprite = sprite;
            }
        }
        break;
    case ACTOR_TRAIL_MODE_2:
        sprite = UiSprite_Step_0114(owner_val, 0x2C, 0x2C, &pos, NULL, 0x20800000);
        if (sprite != NULL) {
            ActorSpriteExtra *extra = UiSprite_Step_0159(sprite);
            if (extra != NULL) {
                extra->linked_sprite = sprite;
            }
        }
        break;
    default:
        break;
    }

    if (sprite == NULL) {
        return NULL;
    }
    if (mode == ACTOR_TRAIL_MODE_0) {
        return sprite;
    }

    memcpy(&cb_ptr, &cb, sizeof(cb_ptr));
    UiSprite_Step_0152(sprite, cb_ptr);

    state = UiSprite_Step_0162(sprite);
    if (state == NULL) {
        UiSprite_Step_0154(sprite);
        return NULL;
    }

    sprite_obj = sprite;
    sfig = sprite_obj->fig;
    sfig->rot.y = -0x4000;

    switch (mode) {
    case ACTOR_TRAIL_MODE_1: {
        u32 rand_val = (u32)CoreObj_Leaf_0102(0x2710);
        f32 scale_1 = 0.8f;

        state->spawn_interval = (f32)(((f64)rand_val * 0.0001 * 2.0) - 1.0);
        UiSprite_Step_0144(sprite, (s32)0xFF7722FFU, 0x800U);
        UiSprite_Step_0144(sprite, 0x772200FF, 0x400U);
        sfig->scale.x = scale_1;
        sfig->scale.y = scale_1;
        sfig->scale.z = scale_1;
        break;
    }
    case ACTOR_TRAIL_MODE_2: {
        u32 rand_val = (u32)CoreObj_Leaf_0102(0x2710);
        f32 scale_2 = 1.2f;

        state->spawn_interval = (f32)(((f64)rand_val * 0.0001 * 2.0) - 1.0);
        UiSprite_Step_0144(sprite, (s32)0xEEEEFFFFU, 0x800U);
        UiSprite_Step_0144(sprite, 0x002277FF, 0x400U);
        sfig->scale.x = scale_2;
        sfig->scale.y = scale_2;
        sfig->scale.z = scale_2;
        break;
    }
    default:
        break;
    }

    state->elapsed = 0.0f;
    state->target_fig = owner;
    state->mode = mode;

    return sprite;
}

void ActorCore_Leaf_0013(void *node) {
    ActorBehaviorObj *obj = node;

    if (obj->fig == NULL) {
        UiSprite_Step_0153(node);
    } else {
        void *raw = &gStaticData_0383;
        const ActorBehaviorCallback *table = raw;
        table[obj->step_index](node);
    }
}

s32 ActorCore_Leaf_0014(void *node) {
    ActorBehaviorObj *obj = node;
    ActorTrailState *state = UiSprite_Step_0162(node);
    ActorFigNode *target;

    CoreMath_Step_0098(state->target_fig);
    target = state->target_fig;
    state->prev_x = target->world_x;
    state->prev_z = target->z_or_fade.world_z;

    obj->step_index = (u8)(obj->step_index + 1U);
    if (state->mode == ACTOR_TRAIL_MODE_2) {
        obj->step_index = (u8)(obj->step_index + 1U);
    }

    return 0;
}

void ActorCore_Math_0015(void *node) {
    ActorTrailState *state = UiSprite_Step_0162(node);
    void *gs_raw = &gGameState;
    const ActorGameStateView *gs = gs_raw;
    Vec3f cur_pos;
    Vec3f prev_pos;
    Vec3f delta;
    u32 seg_off = CVL_SEG06_OFF_03CE20 & 0xFFFFFFU;
    u32 seg_addr;
    void *seg_raw = NULL;
    const EntityBehaviorCoreActorSeg06Header *seg_hdr;
    s16 i;
    s16 free_slot = 8;

    UiSprite_Step_0160(node);
    CoreMath_Step_0098(state->target_fig);

    cur_pos.x = state->target_fig->world_x;
    cur_pos.y = 0.0001f;
    cur_pos.z = state->target_fig->z_or_fade.world_z;

    prev_pos.x = state->prev_x;
    prev_pos.y = 0.0001f;
    prev_pos.z = state->prev_z;

    state->elapsed += 1.0f;
    ActorCore_Leaf_0039(&delta, &cur_pos, &prev_pos, 0);

    if (((f64)(cur_pos.x - prev_pos.x) == 0.0) && ((f64)(cur_pos.z - prev_pos.z) == 0.0)) {
        delta.x = 0.0f;
        delta.y = 0.0f;
        delta.z = 0.0f;
    }

    seg_addr = gs->segment_base + seg_off;
    memcpy(&seg_raw, &seg_addr, sizeof(seg_addr));
    seg_hdr = seg_raw;

    for (i = 0; i < 7; i++) {
        ActorFigNode *part = state->particles[i];
        if (part != NULL) {
            u32 c0;
            u32 c1;
            u32 alpha0;
            u32 alpha1;
            u16 frame;

            part->pos.x += delta.x * state->velocities[i];
            part->pos.z += delta.z * state->velocities[i];
            state->velocities[i] = (f32)((f64)state->velocities[i] *
                ((-0.2 * (f64)(gs->delta_time / gs->base_delta_time)) + 1.0));

            c0 = part->color0;
            alpha0 = c0 & 0xFFU;
            if (alpha0 >= 0x0FU) {
                part->color0 = ((alpha0 - 0x0FU) & 0xFFU) + (c0 & ~0xFFU);
            }

            c1 = part->color1.rgba;
            alpha1 = c1 & 0xFFU;
            if (alpha1 >= 0x0FU) {
                part->color1.rgba = ((alpha1 - 0x0FU) & 0xFFU) + (c1 & ~0xFFU);
            }

            frame = part->frame_cur;
            if ((s32)frame >= ((s32)seg_hdr->frame_count - 2)) {
                part->frame_cur = 0;
            } else {
                part->frame_cur = (u16)(frame + 1U);
            }

            if ((f64)state->velocities[i] < 1.0) {
                part->pos.y = (f32)((f64)part->pos.y + ((f64)(gs->delta_time / gs->base_delta_time) * 0.5));
            }

            if ((part->color0 & 0xFFU) < 0x10U) {
                CoreObj_Step_0117(part, 0U);
                state->particles[i] = NULL;
            }
        }
    }

    if (state->elapsed < (state->spawn_interval * gs->time_scale)) {
        state->prev_x = cur_pos.x;
        state->prev_z = cur_pos.z;
        return;
    }

    for (i = 0; i < 7; i++) {
        if (state->particles[i] == NULL) {
            free_slot = i;
            break;
        }
    }

    if (free_slot != 8) {
        u32 interval_rand;
        ActorFigNode *new_part;

        state->prev_x = cur_pos.x;
        state->elapsed = 0.0f;
        state->prev_z = cur_pos.z;

        interval_rand = (u32)CoreObj_Leaf_0102(0x2710);
        state->spawn_interval = (f32)((f64)interval_rand * 0.0001 * 2.0);

        new_part = CoreObj_Math_0131(0x10, state->target_fig);
        state->particles[free_slot] = new_part;
        if (new_part != NULL) {
            void *tex_ptr = &gStaticData_0296;
            u32 tex_addr = 0;
            u32 scale_rand;
            f32 part_scale;
            s32 col0;
            s32 col1;

            new_part->dlist_offset = CVL_SEG06_OFF_03CE20 | 0x40000000U;
            new_part->material_id = 0xB2U;

            memcpy(&tex_addr, &tex_ptr, sizeof(tex_addr));
            new_part->tex_offset = tex_addr & 0xFFFFFFU;

            new_part->type_id |= 0x200U;
            new_part->flags |= 0x1060U;
            new_part->frame_cur = 0;

            new_part->pos.x = state->prev_x;
            new_part->pos.y = state->target_fig->pos.y;
            new_part->pos.z = state->prev_z;

            scale_rand = (u32)CoreObj_Leaf_0102(0x2710);
            part_scale = 0.1f + (f32)(((f64)scale_rand * 0.0001 * 50.0) / 1000.0);
            new_part->scale.x = part_scale;
            new_part->scale.y = part_scale;
            new_part->scale.z = part_scale;

            col0 = UiSprite_Step_0143(node, 0x800U);
            CoreMath_Leaf_0187(new_part, 0, col0);
            col1 = UiSprite_Step_0143(node, 0x400U);
            CoreMath_Leaf_0187(new_part, 1, col1);

            UiSprite_Step_0144(node, 0x002277FF, 0x400U);
            state->velocities[free_slot] = (gs->delta_time / gs->base_delta_time) * 4.0f;
        }
    }
}
