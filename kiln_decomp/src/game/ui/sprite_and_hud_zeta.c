/* UI sprite and HUD figure initialization, hierarchy linking, and fade/scale animation updates. */

#include "game_api.h"
#include "ui/sprite_and_hud_zeta.h"

#define UI_SPRITE_SEG_OFFSET_MASK  0x00FFFFFFU
#define UI_SPRITE_TRIG_QUARTER_MAX 0x3BE0U
#define UI_SPRITE_DEFAULT_PARAM_40 0x00B2U

static u32 UiSprite_AddrToSegmentOffset(const void *ptr) {
    uintptr_t addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return (u32)(addr & UI_SPRITE_SEG_OFFSET_MASK);
}

static s32 UiSprite_SelectColorSlot(s32 init_flags) {
    switch ((u32)init_flags & UI_SPRITE_COLOR_SLOT_MASK) {
    case UI_SPRITE_COLOR_SLOT_0:
        return 0;
    case UI_SPRITE_COLOR_SLOT_1:
        return 1;
    case UI_SPRITE_COLOR_SLOT_3:
        return 3;
    case UI_SPRITE_COLOR_SLOT_4:
        return 4;
    default:
        return 2;
    }
}

static f32 UiSprite_TanScaled(u16 angle) {
    f32 sin_val = (f32)(s16)sins(angle) / 32768.0f;
    f32 cos_val = (f32)(s16)coss(angle) / 32768.0f;

    return sin_val / cos_val;
}

static void UiSprite_SetAlpha(SpriteAndHudUiSpriteFigureV2 *fig, u8 alpha) {
    fig->color_rgba = (fig->color_rgba & 0xFFFFFF00U) | (u32)alpha;
}

static u8 UiSprite_GetAlpha(const SpriteAndHudUiSpriteFigureV2 *fig) {
    return (u8)(fig->color_rgba & 0xFFU);
}

void *SpriteEntity_InitFromTables(void *node, s16 table_index, s32 init_flags) {
    SpriteAndHudUiSpriteFigureV2 *fig = node;
    void *visual_raw = &gStaticData_0316;
    const UiSpriteVisualEntry *visual_table = visual_raw;
    void *desc_raw = &gStaticData_0314;
    const UiSpriteDescEntry *desc_table = desc_raw;
    u16 flags;

    if (fig == NULL) {
        return NULL;
    }

    UiSprite_Leaf_0125(fig, init_flags);

    flags = (u16)(fig->flags | 0x1000U);
    fig->flags = flags;
    fig->prim_color = visual_table[table_index].prim_color;
    fig->flags = (u16)(flags | 0x0C00U);
    fig->color_rgba = visual_table[table_index].env_color;

    if ((desc_table[table_index].flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        fig->frame_desc = desc_table[table_index].frame_desc | 0x40000000U;
    } else {
        fig->frame_desc = desc_table[table_index].frame_desc;
    }

    fig->param_40 = UI_SPRITE_DEFAULT_PARAM_40;

    if ((init_flags & 0x02000000) != 0) {
        fig->flags |= 0x0080U;
    }
    if ((init_flags & 0x00800000) != 0) {
        fig->flags |= 0x0020U;
    }
    if ((init_flags & 0x00400000) != 0) {
        fig->flags |= 0x0040U;
    }

    return fig;
}

void *UiSprite_Leaf_0125(void *node, s32 init_flags) {
    static const void * const kAnimTables[5][5] = {
        { NULL, &gStaticData_0280, &gStaticData_0281, &gStaticData_0282, &gStaticData_0283 },
        { &gStaticData_0299, &gStaticData_0300, &gStaticData_0301, &gStaticData_0302, &gStaticData_0303 },
        { &gStaticData_0289, &gStaticData_0290, &gStaticData_0291, &gStaticData_0292, &gStaticData_0293 },
        { &gStaticData_0284, &gStaticData_0285, &gStaticData_0286, &gStaticData_0287, &gStaticData_0288 },
        { &gStaticData_0294, &gStaticData_0295, &gStaticData_0296, &gStaticData_0297, &gStaticData_0298 },
    };
    SpriteAndHudUiSpriteFigureV2 *fig = node;
    s32 row;
    s32 col;
    const void *target_data;

    if (fig == NULL) {
        return NULL;
    }

    switch (init_flags & UI_SPRITE_ANIM_MODE_MASK) {
    case UI_SPRITE_ANIM_MODE_000:
        row = 0;
        break;
    case UI_SPRITE_ANIM_MODE_100:
        fig->kind_flags = (s16)((u16)fig->kind_flags | 0x0200U);
        row = 1;
        break;
    case UI_SPRITE_ANIM_MODE_300:
        fig->kind_flags = (s16)((u16)fig->kind_flags & 0xFDFFU);
        row = 2;
        break;
    case UI_SPRITE_ANIM_MODE_400:
        fig->kind_flags = (s16)((u16)fig->kind_flags & 0xFDFFU);
        row = 3;
        break;
    default:
        fig->kind_flags = (s16)((u16)fig->kind_flags | 0x0200U);
        row = 4;
        break;
    }

    col = UiSprite_SelectColorSlot(init_flags);
    target_data = kAnimTables[row][col];
    if (target_data != NULL) {
        fig->anim_data_addr = UiSprite_AddrToSegmentOffset(target_data);
    }

    return fig;
}

void *UiSprite_Math_0126(void *node, void *params_ptr) {
    SpriteAndHudUiSpriteControllerV2 *ctrl = node;
    const UiSpriteInitParams *params = params_ptr;
    SpriteAndHudUiSpriteFigureV2 *fig;
    void *pool_raw = gPoolObjectCountPtr;
    UiSpritePoolState *pool = pool_raw;

    if (ctrl == NULL) {
        return NULL;
    }

    fig = ctrl->figure;
    if (fig == NULL) {
        return NULL;
    }

    ctrl->state_10 = 0;
    ctrl->flags |= CVL_FLAG_HIGH_BIT32;
    pool->active_count += 1;
    ctrl->slot_state = 1;

    if ((ctrl->flags & 0x02U) != 0U) {
        fig->kind_flags = (s16)((u16)fig->kind_flags | 0x0008U);
        fig->flags |= 0x0010U;
        fig->ctrl_data = &ctrl->slot_state;
    }

    if ((ctrl->mode_flags & 0x01000000U) != 0U) {
        UiSprite_Step_0145(ctrl, params->param_19);
    }
    if ((ctrl->mode_flags & 0x00002000U) != 0U) {
        UiSprite_Step_0149(ctrl, params->param_1A);
    }
    if ((ctrl->mode_flags & 0x00008000U) != 0U) {
        UiSprite_Step_0146(ctrl, params->param_1C);
    }
    if ((ctrl->mode_flags & 0x00004000U) != 0U) {
        UiSprite_Step_0147(ctrl, params->param_1E);
    }
    if ((ctrl->mode_flags & 0x00000020U) != 0U) {
        UiSprite_Math_0141(ctrl);
    }
    if ((ctrl->mode_flags & 0x00001000U) != 0U) {
        UiSprite_Step_0150(ctrl, params->param_22);
    }
    if ((ctrl->mode_flags & 0x00000040U) != 0U) {
        UiSprite_Step_0148(ctrl, params->param_1E);
    }

    if (((ctrl->mode_flags & 0x00008000U) == 0U) && ((ctrl->mode_flags & 0x00010000U) != 0U)) {
        ctrl->angle_step = (u16)(UI_SPRITE_TRIG_QUARTER_MAX / (u32)(((s32)ctrl->speed_div * 0x10) + 0x10));
    }

    if (kFloatConst_0276 != 30.0f) {
        f32 frame_scale = kFloatConst_0276 / 30.0f;

        ctrl->delay_frames = (u16)((f32)ctrl->delay_frames * frame_scale);
        ctrl->fade_in_frames = (u16)((f32)ctrl->fade_in_frames * frame_scale);
        ctrl->fade_out_frames = (u16)((f32)ctrl->fade_out_frames * frame_scale);
        ctrl->hold_frames = (u16)((f32)ctrl->hold_frames * frame_scale);

        if (ctrl->speed_div != 0U) {
            u16 scaled_speed = (u16)((f32)ctrl->speed_div * frame_scale);

            ctrl->speed_div = (scaled_speed == 0U) ? 1U : scaled_speed;
        }
    }

    fig->prim_color = params->prim_color;
    fig->color_rgba = params->color_rgba;
    ctrl->target_scale = params->scale;

    if ((fig->flags & CVL_FLAG_HIGH_BIT16) != 0U) {
        ctrl->target_scale.x *= 10.0f;
        ctrl->target_scale.y *= 10.0f;
        ctrl->target_scale.z *= 10.0f;
    }

    if ((ctrl->mode_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        fig->scale = ctrl->target_scale;
    }

    if ((ctrl->mode_flags & 0x00010000U) != 0U) {
        if ((ctrl->mode_flags & 0x04000000U) != 0U) {
            ctrl->pulse_scale = gStaticData_0984;
        } else {
            ctrl->pulse_scale = gStaticData_0985;
        }
    }

    return ctrl;
}

void *UiSprite_Step_0127(s32 owner, s32 init_flags) {
    void *pool_raw = gPoolObjectCountPtr;
    UiSpritePoolState *pool = pool_raw;

    if ((init_flags & 0x00100000) != 0) {
        void *global_parent = NULL;

        memcpy(&global_parent, gStaticData_1623, sizeof(u32));
        return CoreObj_Math_0131(0x10, global_parent);
    }

    if (owner == 0) {
        return CoreObj_Math_0131(0x10, pool->default_parent);
    }

    {
        void *owner_ptr = NULL;

        memcpy(&owner_ptr, &owner, sizeof(owner));
        return CoreObj_Math_0132(0x10, owner_ptr);
    }
}

void *UiSprite_Step_0128(void *parent_node, void *child_node) {
    SpriteAndHudUiSpriteControllerV2 *parent = parent_node;
    SpriteAndHudUiSpriteControllerV2 *child = child_node;
    void *pool_raw = gPoolObjectCountPtr;
    UiSpritePoolState *pool = pool_raw;
    SpriteAndHudUiSpriteControllerV2 *tail = pool->list_tail;

    if (child == NULL) {
        return NULL;
    }

    if (parent != NULL) {
        if (PoolObject_ValidateActive(parent) == 0U) {
            return NULL;
        }
    }

    if (PoolObject_ValidateActive(child) == 0U) {
        return NULL;
    }

    if (parent != NULL) {
        SpriteAndHudUiSpriteControllerV2 *first_child = parent->first_child;

        if (first_child != NULL) {
            SpriteAndHudUiSpriteControllerV2 *cur = first_child;

            while (cur->next_sibling != NULL) {
                cur = cur->next_sibling;
            }
            cur->next_sibling = child;
            child->prev_sibling = cur;
            child->flags |= 0x00100000U;
        } else {
            parent->first_child = child;
            parent->flags |= 0x00400000U;
            child->prev_sibling = parent;
            child->flags |= 0x00200000U;
        }
    } else {
        if (pool->list_head == NULL) {
            pool->list_head = child;
        }
        if (tail != NULL) {
            tail->next_sibling = child;
            child->prev_sibling = tail;
        }
        pool->list_tail = child;
    }

    return child;
}

static void UiSprite_StepFadeOutScale(SpriteAndHudUiSpriteControllerV2 *ctrl, SpriteAndHudUiSpriteFigureV2 *fig) {
    u32 mode = ctrl->mode_flags;

    if ((mode & 0x00020000U) != 0U) {
        if ((mode & 0x04000000U) != 0U) {
            u16 angle = (u16)(UI_SPRITE_TRIG_QUARTER_MAX - (u16)(ctrl->frame_counter * ctrl->angle_step));

            if ((mode & 0x08000000U) != 0U) {
                Vec3f vec;
                f32 factor = 1.0f - (UiSprite_TanScaled(angle) / 10.0f);

                vec.x = factor * ctrl->target_scale.x;
                vec.y = factor * ctrl->target_scale.y;
                vec.z = factor * ctrl->target_scale.z;
                UiSprite_Math_0138(ctrl, &vec, 0x8000U);
            } else {
                f32 val = (UiSprite_TanScaled(angle) / 100.0f) + 1.0f;
                Vec3f vec = { val, val, val };

                UiSprite_Math_0138(ctrl, &vec, 0x2000U);
            }
        } else if ((mode & 0x08000000U) != 0U) {
            UiSprite_Math_0138(ctrl, &ctrl->target_scale, 0x4000U);
        } else if (ctrl->fade_out_frames != 0U) {
            f32 val = (f32)(ctrl->angle_step / ctrl->fade_out_frames) / 1000.0f;
            Vec3f vec = { val, val, val };

            UiSprite_Math_0138(ctrl, &vec, 0x4000U);
        }
    }

    mode = ctrl->mode_flags;
    if ((mode & 0x00000040U) != 0U) {
        if ((mode & 0x04000000U) != 0U) {
            u16 angle = (u16)(UI_SPRITE_TRIG_QUARTER_MAX - (u16)(ctrl->frame_counter * ctrl->angle_step));

            if ((mode & 0x08000000U) != 0U) {
                Vec3f vec;
                f32 factor = UiSprite_TanScaled(angle) / 10.0f;

                vec.x = (factor * fig->scale.x) + ctrl->target_scale.x;
                vec.y = (factor * fig->scale.y) + ctrl->target_scale.y;
                vec.z = (factor * fig->scale.z) + ctrl->target_scale.z;
                UiSprite_Math_0138(ctrl, &vec, 0x8000U);
            } else {
                f32 val = 1.0f - (UiSprite_TanScaled(angle) / 100.0f);
                Vec3f vec = { val, val, val };

                UiSprite_Math_0138(ctrl, &vec, 0x2000U);
            }
        } else if ((mode & 0x08000000U) != 0U) {
            UiSprite_Math_0138(ctrl, &ctrl->target_scale, 0x4000U);
        } else if (ctrl->fade_out_frames != 0U) {
            s32 neg_step = -(s32)(ctrl->angle_step / ctrl->fade_out_frames);
            f32 val = (f32)neg_step / 1000.0f;
            Vec3f vec = { val, val, val };

            UiSprite_Math_0138(ctrl, &vec, 0x4000U);
        }
    }
}

void UiSprite_Leaf_0129(void *node) {
    SpriteAndHudUiSpriteControllerV2 *ctrl = node;
    SpriteAndHudUiSpriteFigureV2 *fig = ctrl->figure;

    if (fig == NULL) {
        return;
    }

    if ((ctrl->mode_flags & 0x00040000U) != 0U) {
        SpriteAndHudUiSpriteFigureV2 *target = ctrl->target_figure;

        if ((target != NULL) && (target->kind_flags != 0)) {
            if ((target->flags & CVL_FLAG_HIGH_BIT16) != 0U) {
                fig->pos = target->world_pos;
            } else {
                fig->pos = target->pos;
            }
        } else {
            ctrl->mode_flags &= ~0x00040000U;
            ctrl->target_figure = NULL;
        }
    }

    if ((ctrl->flags & 0x02000000U) != 0U) {
        ctrl->frame_counter += 1U;
        if (ctrl->frame_counter >= ctrl->delay_frames) {
            ctrl->frame_counter = 0U;
            fig->kind_flags = (s16)((u16)fig->kind_flags & 0x7FFFU);
            ctrl->flags &= ~0x02000000U;
        }
        return;
    }

    if ((ctrl->flags & 0x08000000U) != 0U) {
        ctrl->frame_counter += 1U;
        if (ctrl->frame_counter > ctrl->fade_in_frames) {
            ctrl->frame_counter = 0U;
            UiSprite_SetAlpha(fig, ctrl->target_alpha);
            ctrl->flags &= ~0x08000000U;
            if ((ctrl->mode_flags & 0x00010000U) != 0U) {
                ctrl->angle_step = (u16)(UI_SPRITE_TRIG_QUARTER_MAX / (u32)(((s32)ctrl->speed_div * 0x10) + 0x10));
            }
            return;
        }

        if ((ctrl->mode_flags & 0x04000000U) != 0U) {
            u16 angle = (u16)(ctrl->frame_counter * ctrl->angle_step);
            f32 factor = UiSprite_TanScaled(angle) / 10.0f;

            UiSprite_SetAlpha(fig, (u8)(u32)(factor * (f32)ctrl->target_alpha));
            return;
        }

        if (ctrl->fade_in_frames != 0U) {
            u8 step = (u8)((s32)ctrl->target_alpha / (s32)ctrl->fade_in_frames);
            u8 next_alpha = (u8)(UiSprite_GetAlpha(fig) + step);

            UiSprite_SetAlpha(fig, next_alpha);
            if (UiSprite_GetAlpha(fig) < step) {
                UiSprite_SetAlpha(fig, 0xFFU);
            }
        }
        return;
    }

    if ((ctrl->flags & 0x04000000U) != 0U) {
        ctrl->frame_counter += 1U;
        if (ctrl->frame_counter > ctrl->fade_out_frames) {
            ctrl->mode_flags &= ~(0x00004000U | 0x00020000U | 0x00000040U);
            ctrl->frame_counter = 0U;
            ctrl->flags &= ~0x04000000U;
        } else {
            if ((ctrl->mode_flags & 0x04000000U) != 0U) {
                u16 angle = (u16)(UI_SPRITE_TRIG_QUARTER_MAX - (u16)(ctrl->frame_counter * ctrl->angle_step));
                f32 factor = UiSprite_TanScaled(angle) / 10.0f;

                UiSprite_SetAlpha(fig, (u8)(u32)(factor * (f32)ctrl->target_alpha));
            } else if (ctrl->fade_out_frames != 0U) {
                f32 ratio = (f32)ctrl->frame_counter / (f32)ctrl->fade_out_frames;

                UiSprite_SetAlpha(fig, (u8)(u32)((1.0f - ratio) * (f32)ctrl->target_alpha));
            }

            UiSprite_StepFadeOutScale(ctrl, fig);
        }
    }

    if ((ctrl->mode_flags & 0x00010000U) != 0U) {
        Vec3f vec = { ctrl->pulse_scale, ctrl->pulse_scale, ctrl->pulse_scale };

        if ((ctrl->mode_flags & 0x04000000U) != 0U) {
            UiSprite_Math_0138(ctrl, &vec, 0x2000U);
        } else {
            UiSprite_Math_0138(ctrl, &vec, 0x4000U);
        }
    }
}
