/* Model hit-reaction evaluation, target angle computation, and state dispatch helpers. */

#include "game_api.h"
#include "gfx/display_list_and_model_zeta.h"

s32 GfxModel_Math_0085(void *node) {
    CvlZetaObject *obj = node;
    CvlZetaModelWork *work = obj->model_work;
    CvlZetaSubState *sub = &work->sub;
    CvlZetaModelDesc *desc = work->desc;
    CvlZetaFigure *fig = obj->figure_node;
    void *raw_atan2s = CoreObj_Math_0111;
    CvlZetaAtan2sFn atan2s_fn = raw_atan2s;
    void *raw_sqrtf = __osSdkHelper_118;
    CvlZetaSqrtfFn sqrtf_fn = raw_sqrtf;
    void *raw_scale = GfxModel_Leaf_0025;
    CvlZetaGetScaleFn get_scale_fn = raw_scale;
    void *raw_vfx = GfxVfx_Step_0051;
    CvlZetaStateHandler2Fn spawn_vfx_fn = raw_vfx;
    void *raw_wm124 = gWorkMem_0124;
    u32 *wm124 = raw_wm124;
    void *raw_frame_scale = &gGameState.state_field_0008;
    f32 *frame_rate_scale = raw_frame_scale;
    void *raw_target_ptr = &gGameState.state_field_2960;
    CvlZetaFigure **target_ptr = raw_target_ptr;
    void *raw_chance = gStaticData_0129;
    f32 *chance_table = raw_chance;
    void *raw_min = gStaticData_0130;
    f32 *min_table = raw_min;
    s32 run_vfx;
    s32 mode_mask;
    u16 hit_flags;
    u32 desc_flags;
    Vec3f hit_pos;
    Vec3f delta;
    f32 horiz_len;
    f32 inv_len;
    f32 force;
    f32 max_force;
    s16 yaw_diff;
    Vec3f fallback_pt;
    Vec3f *point_a;
    Vec3f *point_b;

    gGameState.state_field_2AE6 = 0;

    if ((desc->flags_4C & 7U) == 0U) {
        sub->flags_0A &= 0x7FFFU;
        gStaticData_0128 = 0U;
        return 1;
    }

    if ((work->flags_00 & 0x3C000U) == 0U) {
        sub->flags_04 |= 0x04000000U;
        run_vfx = 1;
    } else {
        run_vfx = 0;
    }

    if ((sub->flags_0A & 0x8000U) == 0U) {
        sub->flags_0A |= 0x4000U;
    }
    sub->flags_0A |= 0x8000U;

    if (gGameState.state_field_2B38 != 0x20DB) {
        if ((sub->flags_0A & 0x4000U) != 0U) {
            if (gStaticData_0128 != 0U) {
                sub->flags_0A &= 0xBFFFU;
            } else {
                gStaticData_0128 = 4U;
            }
        }
        if (gStaticData_0128 != 0U) {
            gStaticData_0128 -= 1U;
        }
    }

    if (((*wm124 & 0x10U) != 0U) && ((work->flags_00 & 0x4000U) != 0U) && ((sub->flags_0A & 0x20U) == 0U)) {
        sub->flags_0A |= 0x40U;
    } else {
        sub->flags_0A &= 0xFFBFU;
    }

    if ((work->flags_00 & 0x02000000U) != 0U) {
        sub->flags_0A |= 0x40U;
    }

    desc_flags = work->desc->flags_4C;
    if ((desc_flags & 2U) != 0U) {
        sub->flags_0A |= 0x800U;
        sub->flags_0A &= 0xFBFFU;
        sub->flags_0A &= 0xFDFFU;
        sub->target_fig = fig->first_child->first_child->first_child;
        mode_mask = 0x4000;
    } else if ((desc_flags & 1U) != 0U) {
        sub->flags_0A &= 0xF7FFU;
        sub->flags_0A |= 0x400U;
        sub->flags_0A &= 0xFDFFU;
        sub->target_fig = fig->first_child->first_child;
        mode_mask = 0x8000;
    } else {
        sub->flags_0A &= 0xF7FFU;
        sub->flags_0A &= 0xFBFFU;
        sub->flags_0A |= 0x200U;
        sub->target_fig = fig->first_child;
        mode_mask = 0x2000;
    }

    hit_pos = work->desc->hit_pos;
    hit_flags = work->desc->flags_48;
    sub->damage_param = work->desc->param_4A;

    delta.x = hit_pos.x - sub->target_fig->world_pos.x;
    delta.y = hit_pos.y - sub->target_fig->world_pos.y;
    delta.z = hit_pos.z - sub->target_fig->world_pos.z;

    sub->yaw_to_target = atan2s_fn(-delta.z, delta.x);
    yaw_diff = (s16)(sub->yaw_to_target - fig->rot_y);
    if ((-16384.0 <= (f64)yaw_diff) && ((f64)yaw_diff <= 16384.0)) {
        work->flags_00 |= 0x10000U;
    } else {
        work->flags_00 |= 0x8000U;
    }

    CoreObj_Math_0100(&delta, 1.0f);
    delta.x *= -1.0f;
    delta.y *= -1.0f;
    delta.z *= -1.0f;

    horiz_len = sqrtf_fn((delta.z * delta.z) + (delta.x * delta.x));
    if (horiz_len != 0.0f) {
        inv_len = (f32)(1.0 / (f64)horiz_len);
        delta.x *= inv_len;
        delta.z *= inv_len;
    } else {
        delta.x = -(f32)coss((u16)sub->yaw_to_target) / 32767.0f;
        delta.z = (f32)sins((u16)sub->yaw_to_target) / 32767.0f;
    }

    sub->dir_vec.x = delta.x;
    sub->dir_vec.y = delta.y;
    sub->dir_vec.z = delta.z;

    force = work->desc->hit_force;
    if ((f64)force < 0.0) {
        force = 0.0f;
    }
    max_force = (f32)((f64)get_scale_fn(desc, mode_mask)->scale_threshold * 0.1);
    if (max_force < force) {
        force = max_force;
    }
    sub->hit_ratio = force / max_force;

    if (((hit_flags & 0x10U) != 0U) &&
        ((gGameState.char_overlay_index != 2) ||
         ((gGameState.state_field_2876 != 4) && ((sub->flags_00 & 0x01000000U) == 0U)))) {
        f64 roll = (f64)(f32)(u32)CoreObj_Leaf_0102(10000) * 0.0001 * 100.0;
        if (roll < (f64)chance_table[gGameState.state_field_2B58]) {
            work->flags_00 |= 0x08000000U;
            gGameState.state_field_28C4 |= 0x08000000;
            if ((u32)(*frame_rate_scale * 1.0f) < (u32)(s32)gGameState.state_field_28C8) {
                u32 rand_val = (u32)CoreObj_Leaf_0102(10000);
                u32 decay = (u32)((f64)(*frame_rate_scale) * (0.1 + ((f64)(f32)rand_val * 0.0001 * 0.1)));
                u32 min_val;

                gGameState.state_field_28C8 = (s16)(gGameState.state_field_28C8 - (s16)decay);
                min_val = (u32)(min_table[gGameState.state_field_2B58] * (*frame_rate_scale));
                if ((u32)(s32)gGameState.state_field_28C8 < min_val) {
                    gGameState.state_field_28C8 = (s16)min_val;
                }
            } else {
                s32 rand_val = CoreObj_Leaf_0102(20000) - 10000;
                gGameState.state_field_28C8 = (s16)(u32)((((f64)(f32)rand_val * 0.0001) + 5.0) * (f64)(*frame_rate_scale));
            }
            sub->timer_E4 = gGameState.state_field_28C8;
        }
    }

    if ((hit_flags & 0x800U) != 0U) {
        CvlZetaHitbox *hitbox = desc->hitbox;

        fallback_pt.x = 0.0f;
        fallback_pt.y = 0.0f;
        fallback_pt.z = 0.0f;
        point_a = &fallback_pt;
        point_b = &fallback_pt;

        work->flags_00 |= 0x80000000U;
        sub->mode_F8 = 8;

        switch (hitbox->flags & 0x3000U) {
            case 0x1000U:
                point_a = &hitbox->pos_1b;
                point_b = &hitbox->pos_1a;
                break;
            case 0x3000U:
                point_a = &hitbox->pos_3b;
                point_b = &hitbox->pos_3a;
                break;
            default:
                break;
        }

        sub->hit_center.x = (f32)((f64)(point_a->x + point_b->x) * 0.5);
        sub->hit_center.y = (f32)((f64)(point_a->y + point_b->y) * 0.5);
        sub->hit_center.z = (f32)((f64)(point_a->z + point_b->z) * 0.5);
    } else if ((hit_flags & 0x1000U) != 0U) {
        sub->hit_ratio = 0.1f;
    } else if ((hit_flags & 0x2000U) != 0U) {
        sub->hit_kind = 0xB;
        sub->flags_0A |= 0x40U;
        GfxModel_Math_0078(obj);
    } else if ((hit_flags & 0x4000U) != 0U) {
        sub->hit_kind = 0xA;
    } else if ((hit_flags & 0x40U) != 0U) {
        sub->hit_kind = 7;
        run_vfx = 0;
    } else if ((hit_flags & 0x400U) != 0U) {
        sub->hit_kind = 0xD;
        run_vfx = 0;
    } else if ((hit_flags & 0x80U) != 0U) {
        run_vfx = 0;
        if ((sub->flags_04 & 0x04000000U) != 0U) {
            sub->hit_kind = 8;
        }
    } else if ((hit_flags & 0x8U) != 0U) {
        gGameState.state_field_2AE6 = 1;
        work->flags_00 &= 0xFFFE7FFFU;
        run_vfx = 0;
    }

    if (run_vfx != 0) {
        spawn_vfx_fn(desc, obj);
    }

    if (GfxRender_Step_0055() != 0) {
        CvlZetaFigure *cam_fig = (*target_ptr)->first_child->first_child->first_child->next_sibling->first_child->first_child;

        sub->hit_kind = 0xB;
        sub->damage_param = 10000;
        sub->flags_0A |= 0x40U;
        gGameState.state_field_2AEC = atan2s_fn(
            -((*target_ptr)->base_pos.z - cam_fig->world_pos.z),
            (*target_ptr)->base_pos.x - cam_fig->world_pos.x);
        gGameState.state_field_2AF8 = -1;
        gGameState.state_field_2AFC = (s16)0xFFFF;
        gGameState.state_field_2AF0 = 7.0f;
        gGameState.state_field_2AF4 = 3.0f;
        GfxModel_Math_0078(obj);
    }

    return 1;
}

s16 GfxModel_Leaf_0086(void *self_node, void *target_node) {
    CvlZetaObject *self = self_node;
    CvlZetaObject *target = target_node;
    CvlZetaFigure *self_fig = self->figure_node;
    void *raw_atan2s = CoreObj_Math_0111;
    CvlZetaAtan2sFn atan2s_fn = raw_atan2s;

    if ((target != NULL) && (target->kind_id > 0)) {
        CvlZetaFigure *target_fig = target->figure_node;

        if ((target_fig != NULL) && ((target->model_work->flags_00 & 0x80000000U) == 0U)) {
            return atan2s_fn(
                -(target_fig->base_pos.z - self_fig->base_pos.z),
                target_fig->base_pos.x - self_fig->base_pos.x);
        }
    }

    return -1;
}

void GfxModel_Leaf_0087(void *node, void *param) {
    CvlZetaObject *obj = node;
    CvlZetaModelWork *work = obj->model_work;
    void *state_param = param;
    void *raw_push = CoreObj_Leaf_0044;
    CvlZetaStatePushFn push_state_fn = raw_push;
    void *raw_counter = gWorkMem_0467;
    s16 *work_counter = raw_counter;
    void *raw_step_table = &gWorkMem_0118;
    CvlZetaStateHandler1Fn **step_table = raw_step_table;
    void *raw_pred = &gWorkMem_0158;
    CvlZetaPredicateFn *predicate_fn = raw_pred;
    void *raw_handlers = gStaticData_0132;
    CvlZetaStateHandler2Fn *handler_table = raw_handlers;
    CvlZetaStateSlot *slot;

    if ((work->sub.flags_00 & 0x80000000U) == 0U) {
        if ((work->flags_00 & 0x3C000U) != 0U) {
            *work_counter = 0;
            push_state_fn(&obj->state_slots[0], &obj->state_depth, 3);
            slot = &obj->state_slots[obj->state_depth];
            slot->sub_state += 1;
            (*step_table)[slot->handler_id](obj);
            return;
        }

        if ((*predicate_fn)(obj) != 0) {
            push_state_fn(&obj->state_slots[0], &obj->state_depth, 9);
            slot = &obj->state_slots[obj->state_depth];
            slot->sub_state += 1;
            (*step_table)[slot->handler_id](obj);
            return;
        }

        state_param = &obj->state_depth;
        if ((work->sub.flags_00 & 0x20000000U) != 0U) {
            *work_counter = 0;
            push_state_fn(&obj->state_slots[0], state_param, 1);
            slot = &obj->state_slots[obj->state_depth];
            slot->sub_state += 1;
            (*step_table)[slot->handler_id](obj);
            return;
        }
    }

    obj->state_depth += 1;
    slot = &obj->state_slots[obj->state_depth];
    slot->sub_state += 1;
    handler_table[slot->handler_id](obj, state_param);
    obj->state_depth -= 1;
}

void GfxModel_Leaf_0088(void *node) {
    CvlZetaObject *obj = node;
    CvlZetaModelWork *work = obj->model_work;
    void *raw_push = CoreObj_Leaf_0044;
    CvlZetaStatePushFn push_state_fn = raw_push;
    void *raw_anim_step = &gWorkMem_0155;
    s16 *anim_step = raw_anim_step;
    void *raw_handlers = gStaticData_0132;
    CvlZetaStateHandler1Fn *handler_table = raw_handlers;
    CvlZetaStateSlot *slot;

    *anim_step = 0;
    work->flags_00 &= 0xFFC01818U;
    work->sub.flags_00 &= 0x73FFFFFFU;
    work->sub.flags_0A = 0U;
    work->sub.state_0C = 0;
    work->sub.flags_08 &= 0xF7FFU;
    work->sub.val_34 = 0.0f;
    work->sub.val_2C = 0.0f;
    if ((f64)work->sub.val_30 > 0.0) {
        work->sub.val_30 = 0.0f;
    }

    push_state_fn(&obj->state_slots[0], &obj->state_depth, 1);
    slot = &obj->state_slots[obj->state_depth];
    slot->sub_state += 1;
    handler_table[slot->handler_id](obj);
}

void GfxModel_Math_0089(void *node) {
    CvlZetaObject *obj = node;
    CvlZetaModelWork *work = obj->model_work;
    CvlZetaFigure *fig = obj->figure_node;
    void *raw_atan2s = CoreObj_Math_0111;
    CvlZetaAtan2sFn atan2s_fn = raw_atan2s;
    void *raw_sqrtf = __osSdkHelper_118;
    CvlZetaSqrtfFn sqrtf_fn = raw_sqrtf;
    void *raw_anim_fn = GfxModel_Math_0008;
    CvlZetaAnimStepFn anim_step_fn = raw_anim_fn;
    void *raw_init_fn = GfxModel_Leaf_0013;
    CvlZetaStateHandler2Fn init_work_fn = raw_init_fn;
    void *raw_slot_table = gStaticData_0131;
    s32 *slot_table = raw_slot_table;
    void *raw_base_yaw = &gWorkMem_0154;
    s16 *base_yaw = raw_base_yaw;
    void *raw_anim_step = &gWorkMem_0155;
    s16 *anim_step = raw_anim_step;
    void *raw_yaw_vel = &gWorkMem_0156;
    s16 *yaw_vel = raw_yaw_vel;
    void *raw_cam = gWorkMem_0110;
    CvlZetaControlState *cam_input = raw_cam;

    init_work_fn(gWorkMem_0467, obj);
    if (gGameState.state_field_2AEA <= 0) {
        work->sub.flags_00 |= 0x20000000U;
    }

    work->sub.slot_index = (s16)slot_table[gGameState.state_field_2876];
    anim_step_fn(&work->sub.anim_block[0], fig, gStaticData_0056, work->sub.slot_index, gGameState.state_field_000C);
    GfxModel_Step_0023(obj);

    if (*anim_step != 0) {
        CvlZetaFigure *child = fig->first_child;
        CvlZetaFigure *grandchild = child->first_child;
        s16 target_yaw;
        s16 yaw_diff;
        f64 yaw_diff_d;
        s16 delta_yaw;
        f32 stick_mag;

        if (*anim_step == 1) {
            *base_yaw = (s16)(atan2s_fn(-child->local_pos.z, child->local_pos.x) + 0x8000);
            *yaw_vel = 0;
        }

        if ((f64)cam_input->input_strength < 0.5) {
            target_yaw = *base_yaw;
        } else {
            target_yaw = cam_input->target_yaw;
        }

        yaw_diff = (s16)(target_yaw - *base_yaw);
        yaw_diff_d = (f64)yaw_diff;
        if (yaw_diff_d < (-65536.0 / 4.5)) {
            yaw_diff = -0x38E3;
            yaw_diff_d = (f64)yaw_diff;
        }
        if ((65536.0 / 4.5) < yaw_diff_d) {
            yaw_diff = 0x38E3;
        }

        delta_yaw = (s16)((f64)*yaw_vel + ((f64)(s16)(yaw_diff - *yaw_vel) * (1.0 / 12.0)));
        grandchild->rot_x = (s16)(grandchild->rot_x + delta_yaw);
        *yaw_vel = delta_yaw;

        stick_mag = sqrtf_fn((cam_input->stick_x * cam_input->stick_x) + (cam_input->stick_y * cam_input->stick_y));
        fig->rot_y = (s16)((f32)*base_yaw + ((f32)(s16)(cam_input->target_yaw - *base_yaw) * (f32)((f64)stick_mag * 0.05)));
    }

    GfxModel_Math_0033(obj);
    *anim_step += 1;
}

s32 GfxModel_Leaf_0090(void *node) {
    CvlZetaObject *obj = node;
    void *raw_counter = gWorkMem_0467;
    s16 *work_counter = raw_counter;

    if (obj->state_slots[0].handler_id == 4) {
        return 0;
    }
    if (*work_counter <= 0) {
        return 0;
    }
    return 1;
}
