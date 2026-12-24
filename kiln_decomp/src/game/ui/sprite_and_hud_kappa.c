/* UI sprite state stubs, state-table dispatch, and randomized frame/scale animation. */

#include "game_api.h"
#include "types/cvl_constants.h"
#include "ui/sprite_and_hud_kappa.h"

void UiSprite_Leaf_0207(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0208(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0209(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0210(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0211(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0212(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0213(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0214(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0215(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0216(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0217(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0218(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0219(s32 value) {
    (void)value;
}

void UiSprite_Leaf_0220(void *node) {
    SpriteAndHudUiSpriteController *ctrl = node;
    void *table_raw = gStaticData_0334;
    const UiSpriteStateCallback *handlers = table_raw;

    if (ctrl->target == NULL) {
        UiSprite_Step_0153(node);
        return;
    }

    handlers[ctrl->state](node);
}

s32 UiSprite_Leaf_0221(void *node) {
    SpriteAndHudUiSpriteController *ctrl = node;
    SpriteAndHudUiSpriteTarget *target = ctrl->target;
    void *seg_raw = &gWorkMem_0429[CVL_SEG06_OFF_03DAA8 & 0x00FFFFFFU];
    const UiSpriteSeg06Header *seg_hdr = seg_raw;
    u16 max_idx = (u16)(seg_hdr->frame_count - 2U);
    u16 next_frame;
    f32 progress;
    u16 duration_limit;
    s32 rand_duration;

    next_frame = (u16)(target->frame_index + CoreObj_Leaf_0102((s32)max_idx));
    target->frame_index = next_frame;
    if ((s32)max_idx < (s32)next_frame) {
        target->frame_index = (u16)((s32)next_frame % ((s32)max_idx + 1));
    }

    target->direction = (u8)(CoreObj_Leaf_0102(0) % 2);
    progress = 1.0f - ((f32)ctrl->step_count / (f32)ctrl->max_steps);
    duration_limit = (u16)((f64)kFloatConst_0276 * gStaticData_0986);
    rand_duration = CoreObj_Leaf_0102((s32)duration_limit) + 1;
    target->timer = (u8)(((f32)rand_duration * progress) + 1.0f);

    target->flags &= (u16)~CVL_FLAG_HIGH_BIT16;
    target->scale.x = ((f32)(CoreObj_Leaf_0102(3) + 7) / 10.0f) * ctrl->base_scale.x;
    target->scale.y = ((f32)(CoreObj_Leaf_0102(3) + 7) / 10.0f) * ctrl->base_scale.y;
    target->scale.z = ((f32)(CoreObj_Leaf_0102(3) + 7) / 10.0f) * ctrl->base_scale.z;

    Archive_Math_0176(0x349U, &target->pos);
    ctrl->state++;
    return 0;
}

s32 UiSprite_Leaf_0222(void *node) {
    SpriteAndHudUiSpriteController *ctrl = node;
    SpriteAndHudUiSpriteTarget *target = ctrl->target;
    u16 flags = target->flags;
    u8 next_timer = (u8)(target->timer - 1U);

    target->timer = next_timer;
    if ((flags & CVL_FLAG_HIGH_BIT16) != 0U) {
        if (next_timer == 0U) {
            ctrl->state--;
        }
        return 0;
    }

    if (target->timer == 0U) {
        f32 ratio = (f32)ctrl->step_count / (f32)ctrl->max_steps;
        u16 half_limit = (u16)((f64)kFloatConst_0276 * 0.5);
        f32 rand_scaled = (f32)(u32)CoreObj_Leaf_0102((s32)half_limit) * ratio;

        target->flags = flags | (u16)CVL_FLAG_HIGH_BIT16;
        target->timer = (u8)((f64)rand_scaled + ((f64)kFloatConst_0276 * gStaticData_0987));
        return 0;
    }

    {
        void *seg_raw = &gWorkMem_0429[CVL_SEG06_OFF_03DAA8 & 0x00FFFFFFU];
        const UiSpriteSeg06Header *seg_hdr = seg_raw;
        s32 max_idx = (s32)(u16)(seg_hdr->frame_count - 2U);

        if (target->direction != 0U) {
            u16 next_frame = (u16)(target->frame_index + 1U);
            target->frame_index = next_frame;
            if (max_idx < (s32)next_frame) {
                target->frame_index = 0U;
            }
        } else {
            u16 prev_frame = (u16)(target->frame_index - 1U);
            target->frame_index = prev_frame;
            if (max_idx < (s32)prev_frame) {
                target->frame_index = (u16)max_idx;
            }
        }
    }

    return 0;
}
