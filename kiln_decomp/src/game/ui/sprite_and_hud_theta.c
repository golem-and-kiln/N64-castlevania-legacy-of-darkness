/* UI sprite pool object accessors, attachment helpers, and target-lock dispatchers. */

#include "game_api.h"
#include "ui/sprite_and_hud_theta.h"

static const f32 sUiSpriteScaleFactor = 0.300000012f;

static void UiSprite_AttachTargetNode(void *source_node, void *target_pos, void *state_ptr, s16 sprite_a, s16 sprite_b, u16 flags) {
    if ((flags & CVL_FLAG_HIGH_BIT16) || (flags & 0x200U)) {
        s32 source_bits = 0;

        memcpy(&source_bits, &source_node, sizeof(source_bits));
        UiSprite_Step_0175(source_bits, flags, sprite_a, sprite_b, state_ptr, 1U, target_pos);
        return;
    }

    {
        void *found = UiSprite_Step_0177(source_node, target_pos, 1000.0f, state_ptr);

        if (found != NULL) {
            void *sprite = UiSprite_Step_0114(0, sprite_a, sprite_b, NULL, NULL, 0x20000000);

            if (found != NULL) {
                UiSprite_Step_0170(sprite, found);
            }
        }
    }
}

void *UiSprite_Step_0156(void *node, s32 user_value) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    obj->user_value = user_value;
    return node;
}

s32 UiSprite_Step_0157(void *node) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return 0;
    }
    return obj->user_value;
}

u32 PoolObject_ValidateActive(void *node) {
    UiSpriteObj *obj = node;
    const s32 *count_ptr = gPoolObjectCountPtr;
    UiSpriteObj *base = gPoolObjectBasePtr;
    u32 result = 0U;

    if (obj == NULL) {
        return 0U;
    }
    if ((obj < base) && ((base + (*count_ptr - 1)) < obj)) {
        return 0U;
    }
    if ((obj->flags & CVL_FLAG_HIGH_BIT32) == 0U) {
        return 0U;
    }
    memcpy(&result, &node, sizeof(result));
    return result;
}

s32 UiSprite_Step_0158(void *node) {
    UiSpriteObj *obj = node;
    s32 slot_bits = 0;

    if (PoolObject_ValidateActive(node) == 0U) {
        return 0;
    }
    memcpy(&slot_bits, &obj->slot_b, sizeof(slot_bits));
    return slot_bits;
}

void *UiSprite_Step_0159(void *node) {
    UiSpriteObj *obj = node;
    UiSpriteSlotObj *slot_b;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    slot_b = obj->slot_b;
    if (slot_b == NULL) {
        return NULL;
    }
    return slot_b->entries;
}

void *UiSprite_Step_0160(void *node) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    return obj->figure;
}

void *UiSprite_Step_0161(void *node) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    return obj->slot_a;
}

void *UiSprite_Step_0162(void *node) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    return obj->extra;
}

void *UiSprite_Step_0163(void *node) {
    UiSpriteObj *obj = node;
    UiSpriteSlotObj *slot_a;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    if ((obj->flags & 0x10U) != 0U) {
        slot_a = obj->slot_a;
        if (slot_a != NULL) {
            return slot_a->entries[0]->target;
        }
    }
    return NULL;
}

void *UiSprite_Math_0164(void *node, void *pos_ptr) {
    UiSpriteObj *obj = node;
    const Vec3f *pos = pos_ptr;
    SpriteAndHudUiSpriteFigure *fig;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    fig = obj->figure;
    obj->pos.x = pos->x;
    obj->pos.y = pos->y;
    obj->pos.z = pos->z;
    if ((fig != NULL) && ((fig->flags & CVL_FLAG_HIGH_BIT16) != 0U)) {
        obj->pos.x *= 10.0f;
        obj->pos.y *= 10.0f;
        obj->pos.z *= 10.0f;
    }
    return node;
}

void *UiSprite_Step_0165(void *node, s32 entry_param, s32 slot_index, u16 flags) {
    UiSpriteObj *obj = node;
    UiSpriteSlotObj *slot_a;
    u32 mask;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    if (obj->slot_a == NULL) {
        obj = UiSprite_Step_0134(obj);
        if (obj == NULL) {
            return NULL;
        }
    }
    slot_a = UiSprite_Step_0161(obj);
    mask = 1U << slot_index;
    if (((slot_a->active_mask & mask) != 0U) || ((slot_a->locked_mask & mask) != 0U)) {
        return NULL;
    }
    if ((flags & 1U) != 0U) {
        CoreObj_Step_0068(slot_a, 0U, entry_param, slot_index);
    } else {
        CoreObj_Step_0067(slot_a, 0, (u32)entry_param, slot_index);
    }
    if (obj->slot_a->entries[slot_index] == NULL) {
        return NULL;
    }
    return obj;
}

void UiSprite_Step_0166(void *node, s32 update_param) {
    UiCoreTreeNode *cur = node;

    while (cur != NULL) {
        UiCoreTreeNode *sibling;

        UiSprite_Step_0151(cur, update_param, 0x80U);
        sibling = cur->next_sibling;
        while (sibling != NULL) {
            if (sibling->first_child != NULL) {
                UiSprite_Step_0166(sibling->first_child, update_param);
            }
            UiSprite_Step_0151(cur, update_param, 0x80U);
            sibling = sibling->next_sibling;
        }
        cur = cur->first_child;
    }
}

s32 UiSprite_Leaf_0167(void *node) {
    UiSpriteObj *obj = node;

    if (*obj->figure->extra->state_ptr < 0) {
        return 1;
    }
    return 0;
}

s32 UiSprite_Step_0168(void *node, u16 mode) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return 0;
    }
    if ((obj->figure != NULL) && (obj->slot_a != NULL) && (obj->slot_a->entries[0]->target != NULL)) {
        s32 node_bits = 0;

        GfxVfx_Step_0068(obj->slot_a, mode);
        obj->flags |= 0x400U;
        memcpy(&node_bits, &node, sizeof(node_bits));
        return node_bits;
    }
    return 0;
}

void UiSprite_Step_0169(void *node) {
    UiSpriteObj *obj = node;

    if ((PoolObject_ValidateActive(node) != 0U) && ((obj->flags & 0x400U) != 0U) && (obj->figure != NULL)) {
        UiSpriteSlotObj *slot_a = obj->slot_a;

        if ((slot_a != NULL) && (slot_a->entries[0]->target != NULL)) {
            GfxVfx_Step_0087(slot_a);
            obj->flags &= ~0x400U;
        }
    }
}

void *UiSprite_Step_0170(void *node, void *attached) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    if ((obj->flags & 0x20000000U) == 0U) {
        return NULL;
    }
    if ((obj->flags & 2U) != 0U) {
        return NULL;
    }
    if (attached != NULL) {
        obj->attached_node = attached;
        obj->flags2 |= 0x40000U;
    }
    return node;
}

void *UiSprite_Step_0171(void *node) {
    UiSpriteObj *obj = node;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    if (((obj->flags2 & 0x40000U) != 0U) && (obj->attached_node != NULL)) {
        return obj->attached_node;
    }
    return NULL;
}

s32 UiSprite_Math_0172(
    void *source_node,
    void *target_node,
    void *target_pos,
    void *extra_vec,
    s32 unused_4,
    s32 unused_5,
    s32 raw_flags,
    s32 clear_mask,
    s32 unused_8,
    void *state_ptr,
    s32 raw_mode
) {
    u16 flags = (u16)raw_flags;
    u16 mask = (u16)clear_mask;
    u16 mode = (u16)raw_mode;
    const void *work_0489_raw = &gWorkMem_0489;
    const void *work_0435_raw = &gWorkMem_0435;
    const s16 *work_0489 = work_0489_raw;
    const s16 *work_0435 = work_0435_raw;
    const f32 *float_const = &kFloatConst_0276;
    s32 source_bits = 0;

    (void)unused_4;
    (void)unused_5;
    (void)unused_8;

    if (state_ptr == NULL) {
        return 0;
    }
    if ((flags & mask) != 0U) {
        flags &= (u16)(~mask);
    }
    if ((mode & 0x100U) != 0U) {
        u32 actor_arg = (u32)(s32)(*work_0489 + 2) | CVL_FLAG_HIGH_BIT32;

        ActorCore_Leaf_0057((s32)actor_arg, target_pos, extra_vec, 1.0f);
        return 1;
    }

    memcpy(&source_bits, &source_node, sizeof(source_bits));

    switch (flags & 0x37U) {
    case 1U: {
        SpriteAndHudUiSpriteFigure *src_fig = source_node;
        const Vec3f *dst_pos = target_pos;
        Vec3f delta;
        void *sprite;

        if ((*work_0435 == 2) && (((mode & 8U) != 0U) || ((mode & 2U) != 0U))) {
            UiSprite_Step_0174(source_bits, flags, state_ptr, target_pos, mode);
        }

        if (source_node == target_node) {
            void *created = UiSprite_Step_0114(source_bits, 0, 0, &src_fig->local_pos, NULL, 0x20000000);
            void *attached = UiSprite_Step_0170(created, source_node);
            u16 dur = (u16)(u32)(*float_const * sUiSpriteScaleFactor);

            UiSprite_Step_0150(attached, dur);
            if (attached != NULL) {
                void *fig = UiSprite_Step_0160(attached);
                s32 fig_bits = 0;

                memcpy(&fig_bits, &fig, sizeof(fig_bits));
                sprite = UiSprite_Step_0114(fig_bits, 0, 0, &src_fig->local_pos, NULL, 0x20000000);
            } else {
                sprite = NULL;
            }
        } else {
            delta.x = dst_pos->x - src_fig->local_pos.x;
            delta.y = dst_pos->y - src_fig->local_pos.y;
            delta.z = dst_pos->z - src_fig->local_pos.z;
            if (target_node == NULL) {
                return 0;
            }
            {
                void *created = UiSprite_Step_0114(0, 0, 0, NULL, NULL, 0x20000000);
                void *attached = UiSprite_Step_0170(created, target_node);
                u16 dur = (u16)(u32)(*float_const * sUiSpriteScaleFactor);

                UiSprite_Step_0150(attached, dur);
                if (attached != NULL) {
                    void *fig = UiSprite_Step_0160(attached);
                    s32 fig_bits = 0;

                    memcpy(&fig_bits, &fig, sizeof(fig_bits));
                    sprite = UiSprite_Step_0114(fig_bits, 0, 0, &delta, NULL, 0x20000000);
                } else {
                    sprite = NULL;
                }
            }
        }

        if (sprite != NULL) {
            void (*cb)(void *node) = WorldCol_Math_0008;
            void *cb_ptr = NULL;
            Vec3f scale;
            u16 dur;

            memcpy(&cb_ptr, &cb, sizeof(cb));
            UiSprite_Step_0152(sprite, cb_ptr);
            scale.x = 1.0f;
            scale.y = 1.0f;
            scale.z = 1.0f;
            UiSprite_Math_0138(sprite, &scale, CVL_FLAG_HIGH_BIT16);
            dur = (u16)(u32)(*float_const * sUiSpriteScaleFactor);
            UiSprite_Step_0150(sprite, dur);
        }
        break;
    }
    case 4U:
        UiSprite_AttachTargetNode(source_node, target_pos, state_ptr, 6, 0x33, flags);
        break;
    case 16U:
        UiSprite_AttachTargetNode(source_node, target_pos, state_ptr, 0x1E, 0x34, flags);
        break;
    case 32U:
        UiSprite_AttachTargetNode(source_node, target_pos, state_ptr, 0x23, 0x36, flags);
        break;
    default:
        UiSprite_Step_0174(source_bits, flags, state_ptr, target_pos, mode);
        break;
    }

    return 1;
}

void *UiSprite_Step_0173(
    void *source_node,
    void *unused_1,
    void *target_pos,
    void *unused_3,
    s32 unused_4,
    s32 unused_5,
    u16 raw_flags,
    u16 clear_mask,
    s32 unused_8,
    void *state_ptr
) {
    u16 flags = raw_flags;

    (void)unused_1;
    (void)unused_3;
    (void)unused_4;
    (void)unused_5;
    (void)unused_8;

    if ((flags & clear_mask) != 0U) {
        flags &= (u16)(~clear_mask);
    }
    if ((flags & CVL_FLAG_HIGH_BIT16) || (flags & 0x200U)) {
        s32 source_bits = 0;

        memcpy(&source_bits, &source_node, sizeof(source_bits));
        return UiSprite_Step_0175(source_bits, flags, 0x2A, 0x3A, state_ptr, 2U, target_pos);
    }
    return UiSprite_Step_0113(1, 0x3A, target_pos, 0x20000000);
}

void UiSprite_Step_0174(s32 source_bits, s32 raw_flags, void *state_ptr, void *target_pos, u16 mode) {
    u16 flags = (u16)raw_flags;
    const s16 *state_half = state_ptr;
    const void *work_0435_raw = &gWorkMem_0435;
    const s16 *work_0435 = work_0435_raw;
    s16 kind = *state_half & 0x7FF;
    u16 sub_mode = 0U;
    s16 sprite_a;
    s16 sprite_b;

    if ((mode & 0x7FFU) != 0U) {
        if ((mode & 0x7C0U) != 0U) {
            sub_mode = (u16)gGameState.state_field_2B66;
        } else if (((gGameState.char_overlay_index == 0) && ((mode & 1U) != 0U))
                || ((gGameState.char_overlay_index == 1) && ((mode & 0x20U) != 0U))
                || ((gGameState.char_overlay_index == 2) && ((mode & 8U) != 0U))
                || ((gGameState.char_overlay_index == 3) && ((mode & 8U) != 0U))) {
            sub_mode = (u16)gGameState.state_field_2B62;
        }
    }

    if (sub_mode != 0U) {
        sprite_a = 1;
        sprite_b = (sub_mode == 1U) ? 0x4C : 0x4F;
    } else {
        sprite_a = 0x2A;
        sprite_b = 0x37;
    }

    if ((*work_0435 == 2) && (((mode & 8U) != 0U) || ((mode & 2U) != 0U))) {
        sprite_b = (s16)((sprite_b + 1) & 0xFFFF);
    } else if ((kind >= 0x8D) && (kind < 0xA3)) {
        sprite_b = (s16)((sprite_b + 2) & 0xFFFF);
    }

    if ((flags & CVL_FLAG_HIGH_BIT16) || (flags & 0x200U)) {
        UiSprite_Step_0175(source_bits, flags, sprite_a, sprite_b, state_ptr, 2U, target_pos);
        return;
    }
    UiSprite_Step_0113(sprite_a, sprite_b, target_pos, 0x20000000);
}

void *UiSprite_Step_0175(s32 node_bits, u16 flags, s16 sprite_a, s16 sprite_b, void *state_ptr, u16 mode, void *target_pos) {
    const s16 *state_half = state_ptr;
    s16 kind = *state_half & 0x7FF;
    void *target_node = NULL;

    if (((kind >= 0x1AB) && (kind < 0x285)) || ((kind >= 0x15E) && (kind < 0x184))) {
        return UiSprite_Step_0114(0, sprite_a, sprite_b, target_pos, NULL, 0x20000000);
    }
    memcpy(&target_node, &node_bits, sizeof(node_bits));
    UiSprite_Step_0176(target_node, (s16)flags, sprite_a, sprite_b, mode);
    return NULL;
}

void UiSprite_Step_0176(void *node, s16 raw_flags, s16 sprite_a, s16 sprite_b, u16 mode) {
    SpriteAndHudUiSpriteFigure *cur = node;
    u16 flags = (u16)raw_flags;

    while (cur != NULL) {
        if (cur->next_sibling != NULL) {
            UiSprite_Step_0176(cur->next_sibling, (s16)flags, sprite_a, sprite_b, mode);
        }
        if (((cur->type_id & 0x1008) == 0) && (((flags & 0x200U) == 0U) || (CoreObj_Leaf_0102(8) == 0))) {
            switch (mode) {
            case 1U: {
                void *sprite = UiSprite_Step_0114(0, sprite_a, sprite_b, NULL, NULL, 0x20000000);

                if (sprite != NULL) {
                    UiSprite_Step_0170(sprite, cur);
                }
                break;
            }
            case 2U:
                if ((cur->flags & CVL_FLAG_HIGH_BIT16) != 0U) {
                    UiSprite_Step_0114(0, sprite_a, sprite_b, &cur->world_pos, NULL, 0x20000000);
                } else {
                    UiSprite_Step_0114(0, sprite_a, sprite_b, &cur->local_pos, NULL, 0x20000000);
                }
                break;
            default:
                break;
            }
        }
        cur = cur->first_child;
    }
}

void *UiSprite_Step_0177(void *node, void *target_pos, f32 max_dist, void *state_ptr) {
    const s16 *state_half = state_ptr;
    s16 kind = *state_half & 0x7FF;
    s32 match_bits;
    void *match_ptr = NULL;

    if (((kind >= 0x1AB) && (kind < 0x285)) || ((kind >= 0x15E) && (kind < 0x184))) {
        return node;
    }
    match_bits = UiSprite_Math_0178(node, target_pos, max_dist);
    memcpy(&match_ptr, &match_bits, sizeof(match_bits));
    return match_ptr;
}

s32 UiSprite_Math_0178(void *node, void *target_pos, f32 max_dist) {
    SpriteAndHudUiSpriteFigure *cur = node;
    const Vec3f *target = target_pos;
    SpriteAndHudUiSpriteFigure *best = NULL;
    f32 best_dist = max_dist;
    s32 result_bits = 0;

    while (cur != NULL) {
        s16 type_id = cur->type_id;

        if ((type_id & CVL_FLAG_HIGH_BIT16) != 0) {
            break;
        }
        if ((type_id & 0x1008) == 0) {
            f32 dx = cur->world_pos.x - target->x;
            f32 dy = cur->world_pos.y - target->y;
            f32 dz = cur->world_pos.z - target->z;
            f32 dist = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));

            if (dist < best_dist) {
                best = cur;
                best_dist = dist;
            }
        }
        if (cur->first_child != NULL) {
            s32 child_res = UiSprite_Math_0178(cur->first_child, target_pos, best_dist);

            if (child_res != 0) {
                best = NULL;
                memcpy(&best, &child_res, sizeof(child_res));
            }
        }
        cur = cur->next_sibling;
    }
    memcpy(&result_bits, &best, sizeof(result_bits));
    return result_bits;
}

void *UiSprite_Math_0179(void *node, s32 flags, f32 extra_val_a, f32 extra_val_b, void *vec_ptr, f32 scale) {
    UiSpriteObj *obj = node;
    const Vec3f *vec = vec_ptr;
    UiSpriteExtra *extra;
    void (*cb)(void *target) = WorldCol_Math_0009;
    void *cb_ptr = NULL;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    if (((obj->flags & 0x800000U) == 0U) && (obj->extra == NULL) && (UiSprite_Step_0103(obj) == NULL)) {
        return NULL;
    }
    extra = obj->extra;
    if (extra == NULL) {
        return NULL;
    }
    if (((obj->flags2 & 4U) != 0U) || (obj->busy_flag != 0)) {
        return NULL;
    }

    memcpy(&cb_ptr, &cb, sizeof(cb));
    UiSprite_Step_0152(obj, cb_ptr);
    extra->flags = flags;
    extra->extra_val_a = extra_val_a;
    extra->extra_val_b = extra_val_b;
    extra->pos.x = vec->x;
    extra->pos.y = vec->y;
    extra->pos.z = vec->z;
    extra->scale = scale;
    return node;
}

void *UiSprite_Step_0180(void *node, s32 mask, s32 mode) {
    UiSpriteObj *obj = node;
    UiSpriteExtra *extra;

    if (PoolObject_ValidateActive(node) == 0U) {
        return NULL;
    }
    extra = obj->extra;
    if (extra == NULL) {
        return NULL;
    }
    if ((mode & 1) != 0) {
        extra->flags |= mask;
    } else if ((mode & 2) != 0) {
        extra->flags &= ~mask;
    }
    return node;
}
