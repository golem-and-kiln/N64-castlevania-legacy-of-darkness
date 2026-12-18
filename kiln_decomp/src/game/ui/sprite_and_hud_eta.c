/* UI sprite and HUD animation, transform, tint, and fade controller helpers. */
#include "game_api.h"
#include "ui/sprite_and_hud_eta.h"

#define UI_SPRITE_CHILD_KIND      0x8C
#define UI_SPRITE_OP_MUL          0x2000U
#define UI_SPRITE_OP_ADD          0x4000U
#define UI_SPRITE_OP_SET          0x8000U
#define UI_SPRITE_CLEAR_MODE      0x40U
#define UI_SPRITE_COLOR_SEL_TINT  0x400U
#define UI_SPRITE_COLOR_SEL_PRIM  0x800U
#define UI_SPRITE_ARCHIVE_DONE    0x8000
#define UI_SPRITE_RATE_NUMERATOR  0x3BE0

static void UiSprite_ApplyVec3fOp(Vec3f *dst, const Vec3f *src, u16 mode) {
    switch (mode) {
    case UI_SPRITE_OP_ADD:
        dst->x += src->x;
        dst->y += src->y;
        dst->z += src->z;
        break;
    case UI_SPRITE_OP_MUL:
        dst->x *= src->x;
        dst->y *= src->y;
        dst->z *= src->z;
        break;
    case UI_SPRITE_OP_SET:
    default:
        dst->x = src->x;
        dst->y = src->y;
        dst->z = src->z;
        break;
    }
}

static void UiSprite_InitScaleStep(Vec3f *step, const Vec3f *cur_scale, u16 duration, s32 grow) {
    f32 denom = (f32)duration;

    if (grow) {
        step->x = (cur_scale->x < step->x) ? ((step->x - cur_scale->x) / denom) : 0.0f;
        step->y = (cur_scale->y < step->y) ? ((step->y - cur_scale->y) / denom) : 0.0f;
        step->z = (cur_scale->z < step->z) ? ((step->z - cur_scale->z) / denom) : 0.0f;
    } else {
        step->x = (step->x < cur_scale->x) ? (-(cur_scale->x - step->x) / denom) : 0.0f;
        step->y = (step->y < cur_scale->y) ? (-(cur_scale->y - step->y) / denom) : 0.0f;
        step->z = (step->z < cur_scale->z) ? (-(cur_scale->z - step->z) / denom) : 0.0f;
    }
}

void UiSprite_Step_0130(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;

    if (((sprite->flags & 0x0A000000U) == 0U) || ((sprite->archive_state.control_flags & 0x2000U) != 0U)) {
        if (Archive_Step_0003(&sprite->archive_state, sprite->figure) == UI_SPRITE_ARCHIVE_DONE) {
            u32 next_flags = sprite->sub_flags | 8U;

            sprite->sub_flags = next_flags;
            sprite->sub_flags = next_flags & 0xFEFFFFFFU;
        }
    }
}

void UiSprite_Math_0131(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig = sprite->figure;

    if ((sprite->flags & 0x10000000U) == 0U) {
        UiSpriteChildNode *child;

        sprite->sub_flags |= 0x10U;
        child = ObjectNode_CreateChild(gWorkMem_0458, UI_SPRITE_CHILD_KIND);
        sprite->child_node = child;
        if (child != NULL) {
            child->obj_index = 0U;
            CoreObj_Leaf_0039(child->obj_state, &child->obj_index);
            child->start_val = 10.0f;
            child->current_val = 10.0f + 50.0f;
            if (fig != NULL) {
                child->color_word = fig->tint.word;
            } else {
                child->color_word = -1;
            }
        } else {
            sprite->sub_flags &= ~0x10U;
        }
    }
}

void UiSprite_Math_0132(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteChildNode *child = sprite->child_node;
    UiSpriteFigure *fig = sprite->figure;

    if ((child->type_id & 0x7FF) != UI_SPRITE_CHILD_KIND) {
        sprite->child_node = NULL;
        sprite->sub_flags &= ~0x10U;
        return;
    }

    if (sprite->sub_flags & 0x10U) {
        child->color_word = fig->color_primary;
        if (fig->attr_flags & CVL_FLAG_HIGH_BIT16) {
            child->pos = fig->alt_pos;
        } else {
            child->pos = fig->pos;
        }

        if ((sprite->flags & 0x0E000000U) && (sprite->flags & 0x04000000U)) {
            if ((sprite->sub_flags & 0x4001U) == 0x4001U) {
                f32 ratio = (f32)sprite->timer / (f32)sprite->duration;
                s32 color_word = child->color_word;

                CoreMath_Leaf_0182(&color_word, ratio, 0U);
                child->color_word = color_word;
                return;
            }

            if (child->step_val == 0.0f) {
                u16 current_val = (u16)(u32)child->current_val;
                u16 step = (u16)((current_val / sprite->duration) & 0xFFU);

                child->step_val = (f32)step;
            }
            child->current_val -= child->step_val;
        }
    } else {
        child->destroy_fn(child);
        sprite->child_node = NULL;
    }
}

void UiSprite_Leaf_0133(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig = sprite->figure;

    if (fig == NULL) {
        return;
    }

    sprite->timer++;
    if (fig->flags < 0) {
        if ((s32)sprite->timer >= sprite->fade_out_time) {
            sprite->timer = 0U;
            fig->flags &= 0x7FFF;
        }
    } else {
        s16 blink_step;

        if (((s32)sprite->timer >= sprite->fade_in_time) && (sprite->fade_out_time != 0)) {
            sprite->timer = 0U;
            fig->flags |= (s16)CVL_FLAG_HIGH_BIT16;
        }

        blink_step = sprite->blink_step;
        if (blink_step != 0) {
            f32 half_alpha = (f32)sprite->base_alpha * 0.5f;
            s16 phase = (s16)((s32)sprite->timer % (blink_step + 1));
            f32 level = (f32)(phase / blink_step);

            fig->tint.channels.alpha = (u8)(u32)((half_alpha * level) + half_alpha);
        }
    }
}

void *UiSprite_Step_0134(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *node;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }
    if (sprite->aux_node != NULL) {
        return NULL;
    }

    sprite->flags |= 0x10U;
    node = ObjectNode_CreateChild(gWorkMem_0202, 0x8000);
    sprite->aux_node = node;
    if (node == NULL) {
        return NULL;
    }

    node->attr_flags |= 0x1000U;
    return sprite_ptr;
}

s16 UiSprite_Math_0135(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig = sprite->figure;
    s16 result = 0;
    u32 sub_flags;

    if ((sprite->sub_flags & 2U) && (fig != NULL) && (gWorkMem_0472 != 0)) {
        if (fig->attr_flags & CVL_FLAG_HIGH_BIT16) {
            if (sprite->state_timer < 3U) {
                CoreMath_Step_0098(fig);
            }
            if (WorldGen_Leaf_0011(&fig->alt_pos) != 0) {
                sprite->sub_flags |= 4U;
            }
        } else {
            if (WorldGen_Leaf_0011(&fig->pos) != 0) {
                sprite->sub_flags |= 4U;
            }
        }
    }

    if (sprite->flags & 0x100U) {
        if (UiSprite_Leaf_0167(sprite) != 0) {
            sprite->sub_flags |= 4U;
        }
    }

    sub_flags = sprite->sub_flags;
    if (sub_flags & 0x1000U) {
        if (sprite->state_timer >= sprite->end_time) {
            sub_flags |= 8U;
            sprite->sub_flags = sub_flags;
        }
    }

    if (sub_flags & 4U) {
        result = 1;
    }

    if (sub_flags & 8U) {
        if ((sprite->flags & 0x400000U) && (sprite->notify_target != NULL)) {
            UiSprite_Step_0166(sprite->notify_target, 8);
            sub_flags = sprite->sub_flags;
        }

        if (((sub_flags & 0x4000U) || (sub_flags & 0x40U)) && (fig != NULL)) {
            if (!(sprite->flags & 0x04000000U)) {
                u16 duration;

                if (!(sub_flags & 0x800U)) {
                    UiSprite_Step_0111(sprite);
                    sub_flags = sprite->sub_flags;
                }

                sprite->timer = 0U;
                if (sub_flags & 0x10000U) {
                    u32 cleared = sub_flags & 0xFFFEFFFFU;

                    sprite->sub_flags = cleared;
                    sprite->sub_flags = cleared | 0x20000U;
                }

                duration = sprite->duration;
                sprite->flags |= 0x04000000U;
                sprite->base_alpha = fig->tint.channels.alpha;

                if (duration != 0U) {
                    u32 cur_sub_flags = sprite->sub_flags;

                    if ((cur_sub_flags & 0x08000000U) && !(cur_sub_flags & 0x04000000U)) {
                        if (cur_sub_flags & 0x20000U) {
                            UiSprite_InitScaleStep(&sprite->scale_step, &fig->scale, duration, 1);
                        } else if (cur_sub_flags & 0x40U) {
                            UiSprite_InitScaleStep(&sprite->scale_step, &fig->scale, duration, 0);
                        }
                    } else if (cur_sub_flags & 0x04000000U) {
                        sprite->step_rate = (s16)(UI_SPRITE_RATE_NUMERATOR / duration);
                    } else if (cur_sub_flags & 0x20000U) {
                        sprite->step_rate = (s16)(u32)(fig->scale.x * 2000.0f);
                    } else if (cur_sub_flags & 0x40U) {
                        sprite->step_rate = (s16)(u32)(fig->scale.x * 1000.0f);
                    }
                }
            }
        } else {
            result = 1;
        }
    }

    return result;
}

void *UiSprite_Math_0136(void *sprite_ptr, void *vec_ptr, u16 mode) {
    void *raw = &gStaticData_0311;
    const Vec3f *default_src = raw;
    Vec3f fallback = *default_src;
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;
    const Vec3f *vec = vec_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (vec == NULL) {
        vec = &fallback;
    }

    UiSprite_ApplyVec3fOp(&fig->pos, vec, mode);
    return sprite_ptr;
}

void *UiSprite_Step_0137(void *sprite_ptr, void *rot_ptr, u16 mode) {
    void *raw = &gStaticData_0312;
    const Vec3s *default_src = raw;
    Vec3s fallback = *default_src;
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;
    const Vec3s *rot = rot_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (rot == NULL) {
        rot = &fallback;
    }

    switch (mode) {
    case UI_SPRITE_OP_ADD:
        fig->rot.x += rot->x;
        fig->rot.y += rot->y;
        fig->rot.z += rot->z;
        break;
    case UI_SPRITE_OP_MUL:
        fig->rot.x *= rot->x;
        fig->rot.y *= rot->y;
        fig->rot.z *= rot->z;
        break;
    case UI_SPRITE_OP_SET:
    default:
        fig->rot.x = rot->x;
        fig->rot.y = rot->y;
        fig->rot.z = rot->z;
        break;
    }

    return sprite_ptr;
}

void *UiSprite_Math_0138(void *sprite_ptr, void *scale_ptr, u16 mode) {
    void *raw = &gStaticData_0313;
    const Vec3f *default_src = raw;
    Vec3f fallback = *default_src;
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;
    const Vec3f *scale = scale_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (scale == NULL) {
        scale = &fallback;
    }

    UiSprite_ApplyVec3fOp(&fig->scale, scale, mode);
    return sprite_ptr;
}

void *UiSprite_Step_0139(void *sprite_ptr, s16 flag_bits, u16 mode) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (mode != UI_SPRITE_CLEAR_MODE) {
        fig->flags |= flag_bits;
    } else {
        fig->flags &= ~flag_bits;
    }

    return sprite_ptr;
}

void *UiSprite_Step_0140(void *sprite_ptr, u16 attr_bits, u16 mode) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (mode != UI_SPRITE_CLEAR_MODE) {
        fig->attr_flags |= attr_bits;
    } else {
        fig->attr_flags &= ~attr_bits;
    }

    return sprite_ptr;
}

void *UiSprite_Math_0141(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig = sprite->figure;
    void *gs_raw = &gGameState;
    const UiGameStateTiming *gs = gs_raw;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }
    if (fig == NULL) {
        return NULL;
    }

    sprite->sub_flags |= 0x20U;
    sprite->blink_step = 1;
    sprite->fade_in_time = (s16)(2.0f * gs->frame_scale);
    sprite->fade_out_time = (s16)(gs->frame_scale * 6.0f);
    sprite->base_alpha = fig->tint.channels.alpha;
    fig->flags |= (s16)CVL_FLAG_HIGH_BIT16;
    return sprite_ptr;
}

void *UiSprite_Step_0142(void *sprite_ptr, s16 fade_in, s16 fade_out, s16 blink_step) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    sprite->sub_flags |= 0x20U;
    sprite->blink_step = blink_step;
    sprite->fade_in_time = fade_in;
    sprite->fade_out_time = fade_out;
    sprite->base_alpha = fig->tint.channels.alpha;
    fig->flags |= (s16)CVL_FLAG_HIGH_BIT16;
    return sprite_ptr;
}

s32 UiSprite_Step_0143(void *sprite_ptr, u16 selector) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return 0;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return 0;
    }

    if (selector == UI_SPRITE_COLOR_SEL_TINT) {
        return fig->tint.word;
    }
    if (selector == UI_SPRITE_COLOR_SEL_PRIM) {
        return fig->color_primary;
    }

    return 0;
}

void *UiSprite_Step_0144(void *sprite_ptr, s32 color_word, u16 selector) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    if (selector == UI_SPRITE_COLOR_SEL_TINT) {
        fig->tint.word = color_word;
        return sprite_ptr;
    }
    if (selector == UI_SPRITE_COLOR_SEL_PRIM) {
        fig->color_primary = color_word;
        return sprite_ptr;
    }

    return NULL;
}

void *UiSprite_Step_0145(void *sprite_ptr, u8 anim_id) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if ((fig == NULL) || (anim_id == 0U)) {
        return NULL;
    }

    sprite->anim_id_word = anim_id;
    sprite->archive_state.anim_id = anim_id;
    if (sprite->archive_state.active == 0U) {
        CoreMath_Step_0201(&sprite->archive_state, 0U);
        if (sprite->sub_flags & 0x200000U) {
            Archive_Step_0001(&sprite->archive_state, fig, (u8)sprite->anim_id_word, 1.0f);
        } else {
            Archive_Step_0002(&sprite->archive_state, fig, (u8)sprite->anim_id_word, 1.0f);
        }
        if (sprite->sub_flags & 0x80U) {
            sprite->archive_state.flags &= 0xFDU;
        }
    }

    sprite->sub_flags |= 0x01000000U;
    return sprite_ptr;
}

void *UiSprite_Step_0146(void *sprite_ptr, u16 duration) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    sprite->timer = 0U;
    sprite->state_timer = 0U;
    sprite->flags |= 0x08000000U;
    sprite->sub_flags |= 0x8000U;
    sprite->fade_duration = duration;
    sprite->base_alpha = fig->tint.channels.alpha;
    fig->tint.channels.alpha = 0U;

    if ((sprite->fade_duration != 0U) && (sprite->sub_flags & 0x04000000U)) {
        sprite->step_rate = (s16)(UI_SPRITE_RATE_NUMERATOR / sprite->fade_duration);
    }

    return sprite_ptr;
}

void *UiSprite_Step_0147(void *sprite_ptr, u16 duration) {
    UiSpriteController *sprite = sprite_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    sprite->sub_flags |= 0x4000U;
    sprite->duration = duration;
    return sprite_ptr;
}

void *UiSprite_Step_0148(void *sprite_ptr, u16 duration) {
    UiSpriteController *sprite = sprite_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    sprite->sub_flags |= 0x40U;
    sprite->duration = duration;
    return sprite_ptr;
}

void *UiSprite_Step_0149(void *sprite_ptr, u16 mode_param) {
    UiSpriteController *sprite = sprite_ptr;
    UiSpriteFigure *fig;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }
    if (sprite->state_timer >= 2U) {
        return NULL;
    }

    fig = sprite->figure;
    if (fig == NULL) {
        return NULL;
    }

    sprite->flags |= 0x02000000U;
    sprite->sub_flags |= 0x2000U;
    fig->flags |= (s16)CVL_FLAG_HIGH_BIT16;
    sprite->mode_param = mode_param;
    return sprite_ptr;
}

u32 UiSprite_Step_0150(void *sprite_ptr, u16 end_time) {
    UiSpriteController *sprite = sprite_ptr;
    u32 active = PoolObject_ValidateActive(sprite_ptr);

    if (active == 0U) {
        return 0U;
    }

    sprite->state_timer = 0U;
    sprite->sub_flags |= 0x1000U;
    sprite->end_time = end_time;
    return active;
}

void *UiSprite_Step_0151(void *sprite_ptr, s32 flag_bits, u16 mode) {
    UiSpriteController *sprite = sprite_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    if (mode != UI_SPRITE_CLEAR_MODE) {
        sprite->sub_flags |= (u32)flag_bits;
    } else {
        sprite->sub_flags &= ~(u32)flag_bits;
    }

    return sprite_ptr;
}

u32 UiSprite_Step_0152(void *sprite_ptr, void *callback) {
    UiSpriteController *sprite = sprite_ptr;
    u32 active = PoolObject_ValidateActive(sprite_ptr);

    if (active == 0U) {
        return 0U;
    }

    sprite->callback = callback;
    return active;
}

s32 UiSprite_Step_0153(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    u32 prev_flags;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return 0;
    }

    prev_flags = sprite->sub_flags;
    if (prev_flags & 8U) {
        return 0;
    }

    sprite->sub_flags = prev_flags | 8U;
    return (s32)prev_flags;
}

s32 UiSprite_Step_0154(void *sprite_ptr) {
    UiSpriteController *sprite = sprite_ptr;
    u32 prev_flags;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return 0;
    }

    prev_flags = sprite->sub_flags;
    if (prev_flags & 4U) {
        return 0;
    }

    sprite->sub_flags = prev_flags | 0xCU;
    return (s32)prev_flags;
}

void *UiSprite_Math_0155(void *sprite_ptr, f32 extra_weight) {
    UiSpriteController *sprite = sprite_ptr;

    if (PoolObject_ValidateActive(sprite_ptr) == 0U) {
        return NULL;
    }

    sprite->extra_weight = extra_weight;
    return sprite_ptr;
}
