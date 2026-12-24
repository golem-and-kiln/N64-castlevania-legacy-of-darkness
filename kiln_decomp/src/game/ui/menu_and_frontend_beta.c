/* HUD widgets (HP bar, clock hands, day/night fade, slide panel) and object state dispatchers. */

#include "game_api.h"
#include "ui/menu_and_frontend_beta.h"

s32 UiMenu_Leaf_0019(void *node_arg) {
    MenuAndFrontendUiMenuHudNode *node = node_arg;
    UiMenuSharedState *shared = node->shared_state;
    MenuAndFrontendUiMenuSprite *frame = node->sprite_28;
    u8 flags = shared->flags_00;

    if ((flags & 1) || (flags & 0x40) || (gWorkMem_0496 & 1)) {
        if (frame->flags_00 >= 0) {
            CoreObj_Leaf_0115(frame, CoreObj_Leaf_0136, 0, 0);
        }
        return 0;
    }

    if (frame->flags_00 < 0) {
        CoreObj_Leaf_0115(frame, CoreObj_Leaf_0138, 0, 0);
    }

    s16 *hp_ptr = shared->target_hp_ptr;
    MenuAndFrontendUiMenuSprite *bar_main = node->sprite_4C;
    MenuAndFrontendUiMenuSprite *bar_trail = node->sprite_50;
    s16 cur_hp = 0;

    if (hp_ptr != NULL) {
        cur_hp = *hp_ptr;
    }
    if (cur_hp <= 0) {
        shared->target_hp_ptr = NULL;
        hp_ptr = NULL;
    }

    if (hp_ptr == NULL) {
        void *raw_fade_out = &gStaticData_1330;
        const f64 *fade_out_step = raw_fade_out;
        u8 alpha;

        frame->scale_y = (f32)((f64)frame->scale_y - *fade_out_step);
        alpha = (u8)(u32)(frame->scale_y * 255.0f);
        frame->alpha = alpha;
        bar_main->alpha = alpha;
        bar_trail->alpha = frame->alpha;

        if ((f64)frame->scale_y <= 0.0) {
            shared->bar_active = 0;
            shared->flags_00 &= 0xFFFB;
            shared->target_hp_ptr = NULL;
            shared->max_hp = 0;
            shared->prev_hp = 0;
            shared->delta_hp = 0;
            shared->trail_hp = 0.0f;
            return 0;
        }
    }

    if (node->bar_fade_state != 0) {
        void *raw_fade_in = &gStaticData_1331;
        const f64 *fade_in_step = raw_fade_in;
        u8 alpha;

        CoreObj_Leaf_0115(node->sprite_28, CoreObj_Leaf_0138, 0, 0);
        if (node->bar_fade_state == 1) {
            frame = node->sprite_28;
            frame->scale_y = 1.0f;
            frame->alpha = 0;
            bar_main->alpha = 0;
            bar_trail->alpha = 0;
            bar_main->scale_x = 0.0f;
            bar_trail->scale_x = 0.0f;
            node->bar_fade_state++;
        }

        bar_main->scale_x = (f32)((f64)bar_main->scale_x + *fade_in_step);
        alpha = (u8)(u32)(bar_main->scale_x * 255.0f);
        frame->alpha = alpha;
        bar_main->alpha = alpha;
        bar_trail->scale_x = 0.0f;
        bar_trail->alpha = frame->alpha;

        if ((f64)bar_main->scale_x >= 1.0) {
            node->bar_fade_state = 0;
            frame->alpha = 0xFF;
            bar_main->alpha = 0xFF;
            bar_trail->alpha = 0xFF;
            bar_main->scale_x = 1.0f;
        }
    } else {
        s16 delta;
        f32 trail;

        shared->delta_hp = shared->prev_hp - cur_hp;
        delta = shared->delta_hp;
        if (delta != 0) {
            shared->delta_hp = 0;
            shared->trail_hp += (f32)delta;
            bar_main->scale_x = (f32)cur_hp / (f32)shared->max_hp;
        }

        trail = shared->trail_hp;
        if (trail != 0.0f) {
            f32 main_x;

            shared->trail_hp = trail - (trail / (kFloatConst_0276 / 2.0f));
            if ((f64)shared->trail_hp < 0.0) {
                shared->trail_hp = 0.0f;
            }

            bar_trail->x = bar_main->x + (bar_main->scale_x * 99.0f);
            main_x = bar_main->x;
            if (bar_trail->x < main_x) {
                bar_trail->x = main_x;
            }

            bar_trail->scale_x = shared->trail_hp / (f32)shared->max_hp;
            if ((f64)bar_trail->scale_x < 0.0) {
                bar_trail->scale_x = 0.0f;
            }
        }
        shared->prev_hp = cur_hp;
    }

    return 0;
}

s32 UiMenu_Step_0020(void *node_arg) {
    MenuAndFrontendUiMenuHudNode *node = node_arg;
    UiMenuSharedState *shared = node->shared_state;
    MenuAndFrontendUiMenuSprite *minute_hand = node->sprite_38;

    if (shared->flags_00 & 0x20) {
        if (minute_hand->flags_00 >= 0) {
            MenuAndFrontendUiMenuSprite *state_box;

            CoreObj_Leaf_0115(minute_hand, CoreObj_Leaf_0136, 0, 0);
            CoreObj_Leaf_0115(node->sprite_38, CoreObj_Leaf_0136, 0, 0);
            state_box = node->sprite_24;
            state_box->box_flag_2A = 1;
            state_box->box_flag_28 = 1;
        }
    } else {
        UiMenu_Leaf_0021(node);
        if (minute_hand->flags_00 < 0) {
            MenuAndFrontendUiMenuSprite *state_box;

            CoreObj_Leaf_0115(minute_hand, CoreObj_Leaf_0138, 0, 0);
            CoreObj_Leaf_0115(node->sprite_3C, CoreObj_Leaf_0138, 0, 0);
            state_box = node->sprite_24;
            state_box->box_flag_28 = 0;
            state_box->box_flag_2A = 0;
        }
        minute_hand->rot_z = shared->minute_angle;
        node->sprite_3C->rot_z = shared->hour_angle;
        UiMenu_Leaf_0022(node, 0);
    }

    return 0;
}

s32 UiMenu_Leaf_0021(void *node_arg) {
    MenuAndFrontendUiMenuHudNode *node = node_arg;
    UiMenuSharedState *shared = node->shared_state;
    f32 minute_deg = (f32)(((f64)gGameState.state_field_2862 * 6.0) +
                           (f64)(gGameState.state_field_2864 * gStaticData_1333));
    s8 hour_mod = (s8)(gGameState.state_field_2860 % 12);

    shared->minute_angle = (s16)(-(minute_deg * gStaticData_1332));
    shared->hour_angle =
        (s16)(-((f32)(((f64)hour_mod * 30.0) + ((f64)minute_deg / 12.0)) * gStaticData_1332));
    return 0;
}

s32 UiMenu_Leaf_0022(void *node_arg, s32 immediate) {
    MenuAndFrontendUiMenuHudNode *node = node_arg;
    UiMenuSharedState *shared = node->shared_state;
    MenuAndFrontendUiMenuSprite *sprite = node->sprite_34;
    s16 hour = gGameState.state_field_2860;

    if (immediate != 0) {
        if ((hour < 6) || (hour >= 18)) {
            u8 state = shared->day_night_state & 0x0F;

            sprite->alpha = 0xFF;
            shared->day_night_state = state;
            shared->day_night_state = state & 0xF0;
            return 0;
        }
        if ((hour >= 6) && (hour < 18)) {
            u8 state = (shared->day_night_state & 0x0F) | 0x10;

            sprite->alpha = 0;
            shared->day_night_state = state;
            shared->day_night_state = (state & 0xF0) | 1;
        }
        return 0;
    }

    if (((hour < 6) || (hour >= 18)) && ((shared->day_night_state >> 4) != 0)) {
        void *raw_gs = &gGameState;
        const UiMenuGameTimeView *game_time = raw_gs;
        u8 state;

        sprite->alpha = 0;
        node->fade_timer = 0.0f;
        node->fade_step = 30.0f / game_time->frame_scale;
        state = shared->day_night_state;
        state = (state & 0xF0) | ((state >> 4) & 0x0F);
        shared->day_night_state = state;
        shared->day_night_state = state & 0x0F;
    } else if ((hour >= 6) && (hour < 18) && ((shared->day_night_state >> 4) != 1)) {
        void *raw_gs = &gGameState;
        const UiMenuGameTimeView *game_time = raw_gs;
        u8 state;

        sprite->alpha = 0xFF;
        node->fade_timer = 30.0f;
        node->fade_step = -30.0f / game_time->frame_scale;
        state = shared->day_night_state;
        state = (state & 0xF0) | ((state >> 4) & 0x0F);
        shared->day_night_state = state;
        shared->day_night_state = (state & 0x0F) | 0x10;
    }

    if (node->fade_step != 0.0f) {
        f32 progress;

        node->fade_timer += node->fade_step;
        progress = node->fade_timer / 30.0f;
        node->fade_progress = progress;
        if ((f64)progress >= 1.0) {
            node->fade_step = 0.0f;
            node->fade_progress = 1.0f;
        } else if ((f64)node->fade_progress <= 0.0) {
            node->fade_progress = 0.0f;
            node->fade_step = 0.0f;
        }
        sprite->alpha = (u8)(u32)(node->fade_progress * 255.0f);
    }

    return 0;
}

s32 UiMenu_Math_0023(void *node_arg, s32 force_update) {
    MenuAndFrontendUiMenuHudNode *node = node_arg;
    UiMenuSharedState *shared = node->shared_state;
    u8 flags = shared->flags_00;
    u8 table_idx = (u8)(((flags & 1) * 7) & 0xFF);
    MenuAndFrontendUiMenuSprite *primary;

    if ((((flags & 2) >> 1) != table_idx) || (force_update != 0)) {
        u8 masked_flags = flags & 0xFFFD;
        void *raw_layout = &gStaticData_0435;
        const UiMenuVec2f *layout_table = raw_layout;
        const UiMenuVec2f *entry = &layout_table[table_idx];
        MenuAndFrontendUiMenuSprite *sprite;

        shared->flags_00 = masked_flags;
        shared->flags_00 = (u8)(masked_flags | ((masked_flags & 1) * 2));

        sprite = node->sprite_24;
        sprite->flags_02 &= 0xBFFF;
        sprite->x = entry[0].x;
        sprite->y = entry[0].y;

        sprite = node->sprite_2C;
        sprite->flags_02 &= 0xBFFF;
        sprite->x = entry[1].x;
        sprite->y = entry[1].y;

        sprite = node->sprite_58;
        sprite->flags_02 &= 0xBFFF;
        sprite->x = entry[2].x;
        sprite->y = entry[2].y;

        sprite = node->sprite_30;
        sprite->flags_02 &= 0xBFFF;
        sprite->x = entry[3].x;
        sprite->y = entry[3].y;

        CombatCore_Leaf_0029(shared->panel_0, entry[4].x, entry[4].y);
        CombatCore_Leaf_0029(shared->panel_1, entry[5].x, entry[5].y);
        CombatCore_Leaf_0029(shared->panel_2, entry[6].x, entry[6].y);

        sprite = shared->widget_38->sprite_24;
        if (table_idx != 0) {
            sprite->flags_00 = (s16)((u16)sprite->flags_00 | 0x8000U);
        } else {
            sprite->flags_00 &= 0x7FFF;
        }
        node->slide_timer = 0xA;
        return 0;
    }

    primary = node->sprite_24;
    if ((primary->flags_00 >= 0) && (node->slide_timer > 0)) {
        node->slide_timer--;
        return 0;
    }

    if (node->slide_timer == 0) {
        primary->flags_02 |= 0x4000;
        node->sprite_2C->flags_02 |= 0x4000;
        node->sprite_58->flags_02 |= 0x4000;
        node->sprite_30->flags_02 |= 0x4000;
        node->slide_timer = -1;
    }

    return 0;
}

void UiMenu_Leaf_0024(void *sprite_arg, f32 pos_x, f32 pos_y, f32 pos_z,
                      f32 scale_x, f32 scale_y, f32 scale_z) {
    MenuAndFrontendUiMenuSprite *sprite = sprite_arg;

    sprite->x = pos_x;
    sprite->y = pos_y;
    sprite->z = pos_z;
    sprite->scale_x = scale_x;
    sprite->scale_y = scale_y;
    sprite->scale_z = scale_z;
}

void UiMenu_Leaf_0025(void *obj_arg) {
    UiMenuStateObject *obj = obj_arg;
    s16 depth = (s16)(obj->state_depth + 1);
    void *raw_states = &gStaticData_0443;
    const UiMenuStateFn *state_table = raw_states;

    obj->state_depth = depth;
    obj->state_stack[depth].substate++;
    state_table[obj->state_stack[depth].state](obj);
    obj->state_depth--;
}

void UiMenu_Leaf_0026(void *obj_arg) {
    UiMenuStateObject *obj = obj_arg;

    CoreObj_Step_0067(obj, 0, 0x68, 0);
    CoreObj_Step_0067(obj, 0, 0x48, 0xC);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 UiMenu_Leaf_0027(void *obj_arg) {
    UiMenuTaskNode *obj = obj_arg;
    UiMenuTriggerState *trigger = obj->trigger_state;
    u16 flags = trigger->trigger_flags;

    if (flags & 2) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        flags = trigger->trigger_flags;
    }
    if (flags & 1) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
    }

    return 0;
}
