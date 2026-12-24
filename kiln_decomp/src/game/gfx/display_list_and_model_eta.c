/* Character/model locomotion, turning, jump physics, and animation state dispatch handlers. */

#include "game_api.h"
#include "gfx/display_list_and_model_eta.h"

static u32 CvlModel_ReadU32Global(void *raw) {
    u32 *ptr = raw;
    return *ptr;
}

static f32 CvlModel_ReadF32Global(void *raw) {
    f32 *ptr = raw;
    return *ptr;
}

static f64 CvlModel_ReadF64Global(void *raw) {
    f64 *ptr = raw;
    return *ptr;
}

static void CvlModel_DispatchFromPtrTable(void *raw_table_ptr, CvlModelCtrl *ctrl) {
    CvlModelStateFn **table_ptr = raw_table_ptr;
    CvlModelStateFn *table = *table_ptr;
    CvlModelStateSlot *slot = &ctrl->states[ctrl->state_depth];

    slot->step++;
    table[slot->id](ctrl);
}

static void CvlModel_DispatchFromTable(void *raw_table, CvlModelCtrl *ctrl) {
    CvlModelStateFn *table = raw_table;
    CvlModelStateSlot *slot = &ctrl->states[ctrl->state_depth];

    slot->step++;
    table[slot->id](ctrl);
}

static f32 CvlModel_Sqrtf(f32 value) {
    void *raw = __osSdkHelper_118;
    f32 (*fn)(f32) = raw;
    return fn(value);
}

static s32 CvlModel_Sins(s32 angle) {
    void *raw = sins;
    s32 (*fn)(s32) = raw;
    return fn(angle);
}

static s32 CvlModel_Coss(s32 angle) {
    void *raw = coss;
    s32 (*fn)(s32) = raw;
    return fn(angle);
}

static void CvlModel_PushState(void *stack, void *depth, s16 state_id) {
    void *raw = CoreObj_Leaf_0044;
    void (*fn)(void *, void *, s16) = raw;
    fn(stack, depth, state_id);
}

static void CvlModel_AdvanceState(void *stack, void *depth) {
    void *raw = CoreObj_Leaf_0039;
    void (*fn)(void *, void *) = raw;
    fn(stack, depth);
}

static void CvlModel_PopState(void *stack, void *depth, s16 state_id) {
    void *raw = CoreObj_Leaf_0046;
    void (*fn)(void *, void *, s16) = raw;
    fn(stack, depth, state_id);
}

static s16 CvlModel_Atan2(f32 y, f32 x) {
    void *raw = CoreObj_Math_0111;
    s16 (*fn)(f32, f32) = raw;
    return fn(y, x);
}

static void *CvlModel_InitAnimTrack(void *anim, void *fig, void *table, s32 anim_id, f32 dt) {
    void *raw = GfxModel_Step_0003;
    void *(*fn)(void *, void *, void *, s32, f32) = raw;
    return fn(anim, fig, table, anim_id, dt);
}

static DisplayListAndCvlAnimTrackSlot *CvlModel_StepTrack79(void *anim, void *data, void *keyframes, f32 dt) {
    void *raw = CoreMath_Step_0079;
    DisplayListAndCvlAnimTrackSlot *(*fn)(void *, void *, void *, f32) = raw;
    return fn(anim, data, keyframes, dt);
}

static DisplayListAndCvlAnimTrackSlot *CvlModel_StepTrack80(void *anim, void *data, void *keyframes, f32 dt) {
    void *raw = CoreMath_Step_0080;
    DisplayListAndCvlAnimTrackSlot *(*fn)(void *, void *, void *, f32) = raw;
    return fn(anim, data, keyframes, dt);
}

static s32 CvlModel_ReadS32FromTable(void *raw_table, s32 index) {
    s32 *table = raw_table;
    return table[index];
}

void GfxModel_Leaf_0091(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    u32 state_flags = body->state_flags & ~0x3800U;

    body->state_flags = state_flags;
    if ((body->motion_flags & 0x80000000U) == 0) {
        if ((state_flags & 0x3C000U) != 0) {
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 3);
            CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
            return;
        }
        {
            void *raw_check = &gWorkMem_0158;
            CvlModelCheckFn *check_fn = raw_check;
            if ((*check_fn)(ctrl) != 0) {
                CvlModel_PushState(ctrl->states, &ctrl->state_depth, 9);
                CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
                return;
            }
        }
        if ((body->motion_flags & 0x20000000U) != 0) {
            f32 speed;

            body->state_flags &= ~0x2000U;
            speed = CvlModel_Sqrtf((body->vel_x * body->vel_x) + (body->vel_z * body->vel_z));
            if (body->max_speed < speed) {
                f32 scale = body->max_speed / speed;
                body->vel_x *= scale;
                body->vel_z *= scale;
            }
            if ((f64)gWorkMem_0114 <= CvlModel_ReadF64Global(&gStaticData_0713)) {
                body->vel_z = 0.0f;
                body->vel_x = 0.0f;
            }
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 1);
            CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
            return;
        }
    }

    body->state_flags |= 0x2000U;
    ctrl->state_depth++;
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
    ctrl->state_depth--;
}

void GfxModel_Math_0092(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    CvlModelFigure *fig = ctrl->figure;
    void *raw_input = &gWorkMem_0110;
    CvlInputMotionState *input = raw_input;
    f32 speed;

    body->state_flags &= ~0xFU;
    gWorkMem_0157 = 0;
    Audio_TriggerIndexedEntry(&gStaticData_0140, 0);
    GfxRender_Step_0107(gWorkMem_0142, gWorkMem_0436, &fig->pos);

    if ((body->motion_flags & 0x02000000U) != 0) {
        CvlModel_PushState(ctrl->states, &ctrl->state_depth, 0x11);
        CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
        return;
    }

    speed = CvlModel_Sqrtf((body->vel_x * body->vel_x) + (body->vel_z * body->vel_z));
    if (speed < body->min_speed) {
        if (ctrl->states[ctrl->state_depth].step >= 2) {
            if (CvlModel_ReadF64Global(&gStaticData_0714) < (f64)input->stick_mag) {
                s16 cur_yaw = fig->yaw;
                s16 diff = (s16)(input->stick_angle - cur_yaw);
                f32 diff_f = (f32)diff;

                if ((diff_f < gStaticData_0715) || (gStaticData_0716 < diff_f)) {
                    s16 flipped = (s16)(diff + 0x8000);
                    s16 new_yaw = (s16)((s32)((f64)cur_yaw + ((f64)flipped * 0.25)));
                    s32 angle_idx = (new_yaw + 0x8000) & 0xFFFF;

                    body->target_yaw = new_yaw;
                    body->vel_x = ((f32)CvlModel_Coss(angle_idx) / gStaticData_0717) * body->turn_speed_a;
                    body->vel_z = -((f32)CvlModel_Sins(angle_idx) / gStaticData_0718) * body->turn_speed_a;
                    CvlModel_PushState(ctrl->states, &ctrl->state_depth, 9);
                    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
                    return;
                }
                if ((diff_f < gStaticData_0719) || (gStaticData_0720 < diff_f)) {
                    s16 flipped = (s16)(diff + 0x8000);

                    body->target_yaw = (s16)((s32)((f64)cur_yaw + ((f64)flipped * 0.25)));
                    body->vel_x = body->turn_speed_b * input->stick_dir_x;
                    body->vel_z = body->turn_speed_b * input->stick_dir_z;
                    body->target_yaw = fig->yaw;
                    CvlModel_PushState(ctrl->states, &ctrl->state_depth, 0xD);
                    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
                    return;
                }
                body->vel_x = body->turn_speed_c * input->stick_dir_x;
                body->vel_z = body->turn_speed_c * input->stick_dir_z;
                CvlModel_PushState(ctrl->states, &ctrl->state_depth, 1);
                CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
                return;
            }
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 1);
            CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
            return;
        }
        GfxModel_Step_0023(ctrl);
        GfxModel_Math_0033(ctrl);
        return;
    }

    CvlModel_PushState(ctrl->states, &ctrl->state_depth, 5);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Leaf_0093(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_state = &gGameState;
    CvlGameState *gs = raw_state;
    u32 step_count;

    body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0133, gs->state_field_2876);
    CvlModel_InitAnimTrack(&body->anim, ctrl->figure, &gStaticData_0056, body->anim_id, gs->state_field_000C);
    step_count = (u32)(kFloatConst_0276 * body->speed_scale);
    body->vel_y = (f32)((f64)body->scale_44 * -0.5 * (f64)step_count);
    CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Step_0094(void *node) {
    GfxModel_Leaf_0108(node);
    GfxModel_Math_0105(node);
}

void GfxModel_Step_0095(s32 node_handle) {
    void *raw_108 = GfxModel_Leaf_0108;
    void (*fn_108)(s32) = raw_108;
    void *raw_106 = GfxModel_Math_0106;
    void (*fn_106)(s32) = raw_106;

    fn_108(node_handle);
    fn_106(node_handle);
}

void GfxModel_Leaf_0096(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_state = &gGameState;
    CvlGameState *gs = raw_state;
    u32 step_count;

    body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0134, gs->state_field_2876);
    CvlModel_InitAnimTrack(&body->anim, ctrl->figure, &gStaticData_0056, body->anim_id, gs->state_field_000C);
    step_count = (u32)(kFloatConst_0276 * body->speed_scale);
    body->vel_y = (f32)((f64)body->scale_44 * -0.5 * (f64)step_count);
    CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Step_0097(void *node) {
    GfxModel_Leaf_0109(node);
    GfxModel_Math_0105(node);
}

void GfxModel_Step_0098(s32 node_handle) {
    void *raw_109 = GfxModel_Leaf_0109;
    void (*fn_109)(s32) = raw_109;
    void *raw_106 = GfxModel_Math_0106;
    void (*fn_106)(s32) = raw_106;

    fn_109(node_handle);
    fn_106(node_handle);
}

void GfxModel_Leaf_0099(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_state = &gGameState;
    CvlGameState *gs = raw_state;
    u32 step_count;

    body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0135, gs->state_field_2876);
    CvlModel_InitAnimTrack(&body->anim, ctrl->figure, &gStaticData_0056, body->anim_id, gs->state_field_000C);
    step_count = (u32)(kFloatConst_0276 * body->speed_scale_b);
    body->vel_y = (f32)((f64)body->scale_44 * -0.5 * (f64)step_count);
    CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Math_0100(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelFigure *fig = ctrl->figure;
    CvlModelBodyState *body = ctrl->body;
    s16 cur_yaw = fig->yaw;

    fig->yaw = (s16)((s32)((f64)cur_yaw + ((f64)(s16)(body->target_yaw - cur_yaw) * CvlModel_ReadF64Global(&gStaticData_0721))));
    GfxModel_Leaf_0108(ctrl);
    GfxModel_Math_0105(ctrl);
    if ((f64)body->vel_y <= 0.0) {
        fig->yaw = body->target_yaw;
    }
}

void GfxModel_Leaf_0101(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    u32 step_count;

    if ((f64)(s16)(gWorkMem_0113 - body->target_yaw) < 0.0) {
        body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0137, gWorkMem_0436);
    } else {
        body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0136, gWorkMem_0436);
    }
    CvlModel_InitAnimTrack(&body->anim, ctrl->figure, &gStaticData_0056, body->anim_id, CvlModel_ReadF32Global(&gWorkMem_0394));
    step_count = (u32)(kFloatConst_0276 * gStaticData_0722);
    body->vel_y = (f32)((f64)body->scale_44 * -0.5 * (f64)step_count);
    CvlModel_PushState(ctrl->states, &ctrl->state_depth, 2);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Math_0102(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelFigure *fig = ctrl->figure;
    CvlModelBodyState *body = ctrl->body;
    s16 cur_yaw = fig->yaw;

    fig->yaw = (s16)((s32)((f64)cur_yaw + ((f64)(s16)(body->target_yaw - cur_yaw) * CvlModel_ReadF64Global(&gStaticData_0723))));
    GfxModel_Leaf_0108(ctrl);
    GfxModel_Math_0105(ctrl);
    if ((f64)body->vel_y <= 0.0) {
        fig->yaw = body->target_yaw;
    }
}

void GfxModel_Math_0103(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_state = &gGameState;
    CvlGameState *gs = raw_state;
    void *raw_dir = &gWorkMem_0141;
    CvlDirectionState *dir_state = raw_dir;
    Vec3f step_vec;
    u32 step_count;

    body->anim_id = (s16)CvlModel_ReadS32FromTable(&gStaticData_0134, gs->state_field_2876);
    CvlModel_InitAnimTrack(&body->anim, ctrl->figure, &gStaticData_0056, body->anim_id, gs->state_field_000C);
    step_vec.x = dir_state->dir.x;
    step_vec.y = 0.0f;
    step_vec.z = dir_state->dir.z;
    CoreObj_Math_0100(&step_vec, body->max_speed);
    body->vel_x = step_vec.x;
    body->vel_z = step_vec.z;
    step_count = (u32)(kFloatConst_0276 * body->speed_scale);
    body->vel_y = (f32)((f64)body->scale_44 * -0.5 * (f64)step_count);
    CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    CvlModel_DispatchFromTable(&gStaticData_0139, ctrl);
}

void GfxModel_Math_0104(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    CvlModelFigure *fig = ctrl->figure;
    s16 cur_yaw = fig->yaw;
    s16 target_yaw = CvlModel_Atan2(-body->vel_z, body->vel_x);

    fig->yaw = (s16)((s32)((f64)cur_yaw + ((f64)(s16)(target_yaw - cur_yaw) * CvlModel_ReadF64Global(&gStaticData_0724))));
    GfxModel_Math_0105(ctrl);
}

static void CvlModel_AdvanceLandingAnim(CvlModelBodyState *body) {
    CvlAnimController *anim = &body->anim;
    DisplayListAndCvlAnimTrackSlot *slot = &anim->tracks[anim->active_flags & 1U];
    DisplayListAndCvlAnimKeyframe *keyframes = slot->keyframes;
    s32 saved_word_a = slot->track_word_a;
    s32 saved_word_b = slot->track_word_b;
    u8 cur_idx = slot->frame_idx;
    s32 next_idx = cur_idx + 1;
    DisplayListAndCvlAnimTrackSlot *result;

    if ((keyframes[cur_idx].flags_3C & 0x40000000U) == 0) {
        u32 kf_flags;
        do {
            kf_flags = keyframes[next_idx].flags_3C;
            next_idx++;
        } while ((kf_flags & 0x40000000U) == 0);
    }

    if ((slot->flags & 0x10U) != 0) {
        result = CvlModel_StepTrack80(anim, slot->anim_data, keyframes, CvlModel_ReadF32Global(&gWorkMem_0394));
    } else {
        result = CvlModel_StepTrack79(anim, slot->anim_data, keyframes, CvlModel_ReadF32Global(&gWorkMem_0394));
    }

    if (result != NULL) {
        u32 byte_word = (result->sub_idx > 0) ? keyframes[next_idx].words[result->sub_idx - 1]
                                              : keyframes[next_idx - 1].flags_3C;
        result->frame_idx = (u8)(result->frame_idx + next_idx);
        result->computed_05 = (u8)((((byte_word & 0xFFU) * result->scale_byte) + 7U) >> 4);
        result->track_word_a = saved_word_a;
        result->track_word_b = saved_word_b;
    }
}

void GfxModel_Math_0105(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    CvlModelFigure *fig = ctrl->figure;
    void *raw_input = &gWorkMem_0110;
    CvlInputMotionState *input = raw_input;

    body->state_flags |= 0x1000U;
    GfxModel_Step_0023(ctrl);
    if ((ctrl->states[ctrl->state_depth].step < 7) && (input->buttons_04 != 0) && ((input->buttons_06 & 0x8000U) != 0)) {
        body->vel_y += body->gravity_2AC;
    }
    GfxModel_Math_0033(ctrl);
    if (((f64)body->vel_y <= 0.0) || ((CvlModel_ReadU32Global(&gWorkMem_0135) & 0x10U) != 0)) {
        CvlModel_AdvanceLandingAnim(body);
        if ((f64)body->vel_y > 0.0) {
            body->vel_y = 0.0f;
        }
        CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    }
    if ((CvlModel_ReadU32Global(&gWorkMem_0124) & 0x10U) != 0) {
        gWorkMem_0157++;
    }
    if (((CvlModel_ReadU32Global(&gWorkMem_0124) & 0x10000000U) != 0) || (gWorkMem_0157 >= 2)) {
        body->motion_flags |= 0x20000000U;
        GfxRender_Step_0108(gWorkMem_0142, gWorkMem_0436, &fig->pos);
    }
    if (GfxModel_Math_0126(ctrl) != 0) {
        body->state_flags &= ~0x3800U;
        body->motion_flags &= 0xEFFFFFFFU;
        CvlModel_PopState(ctrl->states, &ctrl->state_depth, 8);
    }
}

void GfxModel_Math_0106(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    CvlModelFigure *fig = ctrl->figure;

    body->state_flags |= 0x800U;
    GfxModel_Step_0023(ctrl);
    GfxModel_Math_0033(ctrl);
    if ((CvlModel_ReadU32Global(&gWorkMem_0124) & 0x10000010U) != 0) {
        if ((body->sub_flags & 0x02000000U) != 0) {
            if (CvlModel_ReadF64Global(&gStaticData_0725) < (f64)gWorkMem_0114) {
                body->motion_flags |= 0x20000000U;
            } else {
                CvlModel_AdvanceLandingAnim(body);
                body->vel_z = 0.0f;
                body->vel_x = 0.0f;
            }
        } else {
            body->motion_flags |= 0x20000000U;
        }
        GfxRender_Step_0108(gWorkMem_0142, gWorkMem_0436, &fig->pos);
        CvlModel_AdvanceState(ctrl->states, &ctrl->state_depth);
    }
    if (GfxModel_Math_0126(ctrl) != 0) {
        body->state_flags &= ~0x3800U;
        body->motion_flags &= 0xEFFFFFFFU;
        CvlModel_PopState(ctrl->states, &ctrl->state_depth, 8);
    }
}

void GfxModel_Leaf_0107(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;

    if (CvlModel_ReadF64Global(&gStaticData_0726) < (f64)gWorkMem_0114) {
        body->motion_flags |= 0x20000000U;
    }
    if (GfxModel_Step_0023(ctrl) == -1) {
        body->motion_flags |= 0x20000000U;
    }
    if ((body->motion_flags & 0x20000000U) == 0) {
        body->vel_z = 0.0f;
        body->vel_x = 0.0f;
    }
    GfxModel_Math_0033(ctrl);
}

void GfxModel_Leaf_0108(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_input = &gWorkMem_0110;
    CvlInputMotionState *input = raw_input;
    f32 speed = CvlModel_Sqrtf((body->vel_x * body->vel_x) + (body->vel_z * body->vel_z));
    f32 accel = (((speed / body->max_speed) * body->accel_slope) + body->accel_base) * input->stick_mag;

    body->vel_x += input->stick_dir_x * accel;
    body->vel_z += input->stick_dir_z * accel;
}

void GfxModel_Leaf_0109(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    CvlModelFigure *fig = ctrl->figure;
    void *raw_input = &gWorkMem_0110;
    CvlInputMotionState *input = raw_input;
    f32 speed = CvlModel_Sqrtf((body->vel_x * body->vel_x) + (body->vel_z * body->vel_z));
    f32 accel = (((speed / body->max_speed) * body->accel_slope_b) + body->accel_base_b) * input->stick_mag;
    s16 cur_yaw;
    s16 target_yaw;

    body->vel_x += input->stick_dir_x * accel;
    body->vel_z += input->stick_dir_z * accel;
    cur_yaw = fig->yaw;
    target_yaw = CvlModel_Atan2(-body->vel_z, body->vel_x);
    fig->yaw = (s16)((s32)((f64)cur_yaw + ((f64)(s16)(target_yaw - cur_yaw) * CvlModel_ReadF64Global(&gStaticData_0727))));
}

void GfxModel_Leaf_0110(void *node) {
    CvlModelCtrl *ctrl = node;
    CvlModelBodyState *body = ctrl->body;
    void *raw_input = &gWorkMem_0110;
    CvlInputMotionState *input = raw_input;
    u32 state_flags = body->state_flags & ~0x800U;

    body->state_flags = state_flags;
    if ((body->motion_flags & 0x80000000U) == 0) {
        if ((state_flags & 0x3C000U) != 0) {
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 3);
            CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
            return;
        }
        if ((body->grounded_flag == 0) && (input->buttons_04 != 0) && ((input->buttons_08 & 0x8000U) != 0) &&
            (((f64)kFloatConst_0002 - 1.0) < (f64)body->height_20)) {
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 7);
            CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
            return;
        }
        if ((body->motion_flags & 0x20000000U) != 0) {
            if ((body->motion_flags & 0x04000000U) == 0) {
                body->vel_z = 0.0f;
                body->vel_x = 0.0f;
            }
            CvlModel_PushState(ctrl->states, &ctrl->state_depth, 1);
            CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
            return;
        }
    }

    ctrl->state_depth++;
    CvlModel_DispatchFromTable(&gStaticData_0141, ctrl);
    ctrl->state_depth--;

    if ((body->sub_flags & 0x80000000U) != 0) {
        u32 cleared = body->sub_flags & 0x7FFFFFFFU;

        body->sub_flags = cleared;
        body->motion_flags &= 0x7FFFFFFFU;
        if ((cleared >> 30) != 0) {
            body->next_state = 1;
        }
        CvlModel_PushState(ctrl->states, &ctrl->state_depth, (s16)body->next_state);
        CvlModel_DispatchFromPtrTable(&gWorkMem_0118, ctrl);
    }
}

void GfxModel_Leaf_0111(void *node) {
    CvlModelCtrl *ctrl = node;

    CvlModel_PushState(ctrl->states, &ctrl->state_depth, 1);
    CvlModel_DispatchFromTable(&gStaticData_0141, ctrl);
}
