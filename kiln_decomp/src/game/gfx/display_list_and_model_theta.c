/* Character movement, ledge-climb, and physics state handlers for model theta. */

#include "game_api.h"
static void *gfx_word_plus_50(u32 word_addr) {
    u8 *base = NULL;

    memcpy(&base, &word_addr, sizeof(base));
    return base + 0x50;
}

#include "gfx/display_list_and_model_theta.h"

static void GfxModelTheta_AdvanceAndDispatch(GfxModelThetaNode *node, const void *table_raw) {
    const GfxModelThetaStateFn *table = table_raw;
    s32 idx = node->state_depth * 2;

    node->state_stack[idx] += 1;
    table[node->state_stack[idx + 1]](node);
}

static void GfxModelTheta_ZeroVelocity(GfxModelThetaBody *body) {
    body->vel.z = 0.0f;
    body->vel.y = 0.0f;
    body->vel.x = 0.0f;
}

static void GfxModelTheta_BlendAngle(GfxModelThetaFigure *fig, f64 factor) {
    const void *target_raw = &gStaticData_0153;
    const s16 *target_ptr = target_raw;
    s16 cur_angle = fig->angle_5E;
    s16 delta = *target_ptr - cur_angle;

    fig->angle_5E = cur_angle + (s16)((f64)delta * factor);
}

static s32 GfxModelTheta_ReadS32Table(const void *table_raw, s16 index) {
    const s32 *table = table_raw;

    return table[index];
}

static f32 GfxModelTheta_ReadF32Table(const void *table_raw, s16 index) {
    const f32 *table = table_raw;

    return table[index];
}

static f64 GfxModelTheta_ReadF64(const void *ptr_raw) {
    const f64 *ptr = ptr_raw;

    return *ptr;
}

static u32 GfxModelTheta_ReadU32(const void *ptr_raw) {
    const u32 *ptr = ptr_raw;

    return *ptr;
}

static s16 GfxModelTheta_ReadS16(const void *ptr_raw) {
    const s16 *ptr = ptr_raw;

    return *ptr;
}

static void GfxModelTheta_PopState(void *stack, void *depth) {
    void *fn_raw = CoreObj_Leaf_0039;
    void (*fn)(void *, void *) = fn_raw;

    fn(stack, depth);
}

static void GfxModelTheta_PushState(void *stack, void *depth, s16 state_id) {
    void *fn_raw = CoreObj_Leaf_0044;
    void (*fn)(void *, void *, s16) = fn_raw;

    fn(stack, depth, state_id);
}

static void GfxModelTheta_SetState(void *stack, void *depth, s16 state_id) {
    void *fn_raw = CoreObj_Leaf_0046;
    void (*fn)(void *, void *, s16) = fn_raw;

    fn(stack, depth, state_id);
}

static s32 GfxModelTheta_CheckLedge(void *node, s32 mode) {
    void *fn_raw = GfxModel_Math_0127;
    s32 (*fn)(void *, s32) = fn_raw;

    return fn(node, mode);
}

static void *GfxModelTheta_CallHitCheckA(void *block, const void *cfg, s32 param2, u32 param3) {
    void *fn_raw = InputSave_Step_0071;
    void *(*fn)(void *, const void *, s32, u32) = fn_raw;

    return fn(block, cfg, param2, param3);
}

static void *GfxModelTheta_CallHitCheckB(void *block, const void *cfg, s32 param2, u32 param3) {
    void *fn_raw = GfxModel_Step_0001;
    void *(*fn)(void *, const void *, s32, u32) = fn_raw;

    return fn(block, cfg, param2, param3);
}

static f32 GfxModelTheta_Sqrtf(f32 x) {
    void *fn_raw = __osSdkHelper_118;
    f32 (*fn)(f32) = fn_raw;

    return fn(x);
}

static s32 GfxModelTheta_SinS(u16 angle) {
    void *fn_raw = sins;
    s32 (*fn)(u16) = fn_raw;

    return fn(angle);
}

static s32 GfxModelTheta_CosS(u16 angle) {
    void *fn_raw = coss;
    s32 (*fn)(u16) = fn_raw;

    return fn(angle);
}

static f32 GfxModelTheta_ReadF32(const void *ptr_raw) {
    const f32 *ptr = ptr_raw;

    return *ptr;
}

void GfxModel_Math_0112(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    u32 timer_limit = (u32)(kFloatConst_0276 * gStaticData_0728);
    s32 stack_idx = node->state_depth * 2;

    if (timer_limit < node->state_stack[stack_idx]) {
        GfxModelTheta_PopState(node->state_stack, &node->state_depth);
        GfxModelTheta_AdvanceAndDispatch(node, &gStaticData_0141);
        return;
    }

    work->flags |= 0x800;
    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);

    if (GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10000010U) {
        if (work->body.attr_flags & 0x02000000) {
            GfxModelTheta_PushState(node->state_stack, &node->state_depth, 3);
        } else {
            work->body.flags |= 0x20000000;
        }
        Audio_TriggerIndexedEntry(&gStaticData_0142, 0x8000);
        GfxRender_Step_0108(GfxModelTheta_ReadS16(&gWorkMem_0142), GfxModelTheta_ReadS16(&gWorkMem_0436), fig->render_data);
    }
}

void GfxModel_Math_0113(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    GfxModelThetaGameState *gs = gs_raw;

    work->flags |= 0x800;
    work->body.timer_f0 = (s16)(u32)(gs->time_scale * gStaticData_0729);
    work->body.anim_id = (s16)GfxModelTheta_ReadS32Table(&gStaticData_0138, gs->char_index);
    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);

    if (GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10000010U) {
        if (work->body.attr_flags & 0x02000000) {
            GfxModelTheta_PushState(node->state_stack, &node->state_depth, 3);
        } else {
            work->body.flags |= 0x20000000;
        }
        work->body.timer_f0 = 0;
        work->body.vel.z = 0.0f;
        work->body.vel.x = 0.0f;
        Audio_TriggerIndexedEntry(&gStaticData_0143, 0x8000);
        GfxRender_Step_0108(GfxModelTheta_ReadS16(&gWorkMem_0142), GfxModelTheta_ReadS16(&gWorkMem_0436), fig->render_data);
    }

    if (GfxModel_Math_0126(node) != 0) {
        work->flags &= ~0x3800;
        work->body.flags &= ~0x10000000;
        GfxModelTheta_SetState(node->state_stack, &node->state_depth, 8);
    }
}

void GfxModel_Math_0114(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    GfxModelThetaGameState *gs = gs_raw;
    s16 anim_status;

    if (GfxModelTheta_ReadF64(&gStaticData_0730) < (f64)GfxModelTheta_ReadF32(&gWorkMem_0114)) {
        work->body.flags |= 0x20000000;
    }

    work->body.anim_id = (s16)GfxModelTheta_ReadS32Table(&gStaticData_0138, gs->char_index);
    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);

    anim_status = work->body.anim_status;
    if (anim_status == -2) {
        CoreMath_Step_0087(work->body.transform_block);
    } else if (anim_status == -1) {
        work->body.flags |= 0x20000000;
    }

    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0115(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    const void *wm_0118_raw = &gWorkMem_0118;
    const void *const *table_0118_ptr = wm_0118_raw;
    const void *table_0118_raw = *table_0118_ptr;
    u32 flags = work->flags & ~0x14U;
    s16 next_depth;

    work->flags = flags;
    if (!(work->body.flags & 0x80000000U)) {
        if (flags & 0x3C000U) {
            GfxModelTheta_PushState(node->state_stack, &node->state_depth, 3);
            GfxModelTheta_AdvanceAndDispatch(node, table_0118_raw);
            return;
        }
        if (work->body.flags & 0x20000000U) {
            if (!(GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10U)) {
                work->body.timer_f0 = (s16)(u32)(kFloatConst_0276 * gStaticData_0731);
            }
            GfxModelTheta_ZeroVelocity(&work->body);
            GfxModelTheta_PushState(node->state_stack, &node->state_depth, 1);
            GfxModelTheta_AdvanceAndDispatch(node, table_0118_raw);
            return;
        }
    }

    next_depth = node->state_depth + 1;
    node->state_depth = next_depth;
    GfxModelTheta_AdvanceAndDispatch(node, &gStaticData_0155);
    node->state_depth -= 1;

    if (work->body.attr_flags & 0x80000000U) {
        u32 cleared_attr = work->body.attr_flags & 0x7FFFFFFFU;

        work->body.attr_flags = cleared_attr;
        work->body.flags &= 0x7FFFFFFFU;
        if ((cleared_attr >> 30) != 0) {
            work->body.action_code = 1;
        }
        work->flags &= ~0x14U;
        if (!(GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10U)) {
            work->body.timer_f0 = (s16)(u32)(kFloatConst_0276 * gStaticData_0732);
        }
        GfxModelTheta_ZeroVelocity(&work->body);
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, (s16)work->body.action_code);
        GfxModelTheta_AdvanceAndDispatch(node, table_0118_raw);
    }
}

void GfxModel_Step_0116(void *node_arg) {
    GfxModelThetaNode *node = node_arg;

    GfxRender_Step_0055();
    GfxModelTheta_PushState(node->state_stack, &node->state_depth, 1);
    GfxModelTheta_AdvanceAndDispatch(node, &gStaticData_0155);
}

void GfxModel_Math_0117(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    Vec3f next_pos;
    f32 horiz_dist_sq;

    if (!(work->flags & 0x20000000U)) {
        f64 dt = (f64)kFloatConst_0276;
        f64 denom = (f64)(f32)(((f64)work->body.scale * GfxModelTheta_ReadF64(&gStaticData_0733)) * dt * (1.0 - dt));
        f32 min_steps = (f32)(u32)(GfxModelTheta_Sqrtf((f32)(24.0 / denom)) * kFloatConst_0276);
        f32 min_height = min_steps * work->body.scale;

        if (work->body.vel.y < min_height) {
            f32 max_steps = (f32)(u32)(GfxModelTheta_Sqrtf((f32)(40.0 / denom)) * kFloatConst_0276);
            f32 cur_vy = work->body.vel.y;
            f32 max_height = max_steps * work->body.scale;

            work->body.fade_val = (s32)(((f64)((cur_vy - min_height) / (max_height - min_height))) * GfxModelTheta_ReadF64(&gStaticData_0734));
            if (max_height < cur_vy) {
                GfxModel_Math_0027(node, NULL);
            } else {
                work->flags |= 0x80000000U;
                work->body.fade_val = 0x2710;
            }
        }
    }

    GfxRender_Math_0003(&next_pos, &gStaticData_0150);
    work->body.vel.x = next_pos.x - work->body.pos.x;
    work->body.vel.y = next_pos.y - work->body.pos.y;
    work->body.prev_pos.x -= work->body.vel.x;
    work->body.vel.z = next_pos.z - work->body.pos.z;
    work->body.prev_pos.y -= work->body.vel.y;
    work->body.prev_pos.z -= work->body.vel.z;

    if (work->body.timer_f4 == 0) {
        work->body.timer_f4 = (s16)(u32)(kFloatConst_0276 * 0.5f);
        Audio_TriggerIndexedEntry(&gStaticData_0156, 0);
    }

    horiz_dist_sq = (work->body.vel.x * work->body.vel.x) + (work->body.vel.z * work->body.vel.z);
    if (GfxModelTheta_Sqrtf(horiz_dist_sq) < work->body.dist_threshold) {
        Archive_Math_0176(0x22D, gfx_word_plus_50(gWorkMem_0460));
    } else {
        Archive_Math_0176(0x22C, gfx_word_plus_50(gWorkMem_0460));
    }

    GfxModelTheta_PopState(node->state_stack, &node->state_depth);
    GfxModelTheta_AdvanceAndDispatch(node, &gStaticData_0155);
}

void GfxModel_Math_0118(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    void *flag_raw = &gStaticData_0154;
    s16 *turn_dir = flag_raw;
    const void *target_raw = &gStaticData_0153;
    const s16 *target_ptr = target_raw;
    s32 check_mode = -1;
    s32 res;

    work->flags |= 0x10;
    GfxRender_Math_0001(node);
    *turn_dir = 0;

    if ((u32)(kFloatConst_0276 * gStaticData_0735) < node->state_stack[node->state_depth * 2]) {
        check_mode = 0;
    }

    res = GfxModelTheta_CheckLedge(node, check_mode);
    if (res < 0) {
        work->body.action_code = 5;
        work->body.attr_flags |= 0x80000000U;
        return;
    }

    if (res == 1) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 5);
    } else if (*turn_dir != 0) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 4);
    }

    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);

    if (work->body.anim_status != 0) {
        fig->angle_5E = *target_ptr;
        GfxModelTheta_PopState(node->state_stack, &node->state_depth);
    }

    GfxModelTheta_BlendAngle(fig, GfxModelTheta_ReadF64(&gStaticData_0736));
    GfxModel_Math_0033(node);
    GfxRender_Math_0002(&gStaticData_0150, &work->body.pos);
    GfxModelTheta_ZeroVelocity(&work->body);
}

void GfxModel_Math_0119(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    void *flag_raw = &gStaticData_0154;
    s16 *turn_dir = flag_raw;
    s32 res;

    work->flags |= 0x10;
    GfxRender_Math_0001(node);
    *turn_dir = 0;

    res = GfxModelTheta_CheckLedge(node, 0);
    if (res < 0) {
        work->body.flags |= 0x20000000U;
    } else if (res == 1) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 5);
    } else if (*turn_dir != 0) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 4);
    }

    GfxModelTheta_BlendAngle(fig, GfxModelTheta_ReadF64(&gStaticData_0737));
    GfxModel_Math_0033(node);
    GfxRender_Math_0002(&gStaticData_0150, &work->body.pos);
    GfxModelTheta_ZeroVelocity(&work->body);
}

void GfxModel_Math_0120(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    GfxModelThetaGameState *gs = gs_raw;
    const void *flag_raw = &gStaticData_0154;
    const s16 *turn_dir = flag_raw;
    const void *target_raw = &gStaticData_0153;
    const s16 *target_ptr = target_raw;
    void *hit = NULL;
    s32 res;

    work->flags |= 0x14;
    GfxRender_Math_0001(node);

    res = GfxModelTheta_CheckLedge(node, 0);
    if (res < 0) {
        work->body.action_code = 5;
        work->body.attr_flags |= 0x80000000U;
        return;
    }

    if (res == 1) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 5);
    }

    if (*turn_dir != 0) {
        if (*turn_dir == -1) {
            const void *rate_raw = &gs->anim_rate;
            const u32 *rate_bits = rate_raw;

            hit = GfxModelTheta_CallHitCheckA(
                work->body.transform_block,
                &gStaticData_0056,
                GfxModelTheta_ReadS32Table(&gStaticData_0145, gs->char_index),
                *rate_bits
            );
        } else {
            hit = GfxModelTheta_CallHitCheckB(
                work->body.transform_block,
                &gStaticData_0056,
                GfxModelTheta_ReadS32Table(&gStaticData_0145, GfxModelTheta_ReadS16(&gWorkMem_0436)),
                GfxModelTheta_ReadU32(&gWorkMem_0394)
            );
        }
    }

    GfxModel_Step_0023(node);

    if (work->body.anim_status != 0) {
        GfxModelTheta_PushState(node->state_stack, &node->state_depth, 3);
    }

    if (hit != NULL) {
        Audio_TriggerIndexedEntry(&gStaticData_0157, 0);
        Archive_Math_0176(0x22D, gfx_word_plus_50(gWorkMem_0460));
    }

    GfxModelTheta_BlendAngle(fig, GfxModelTheta_ReadF64(&gStaticData_0738));

    if (*turn_dir != 0) {
        f64 offset = (*turn_dir == -1) ? GfxModelTheta_ReadF64(&gStaticData_0739) : GfxModelTheta_ReadF64(&gStaticData_0740);
        u16 angle = (u16)(s16)(offset + (f64)*target_ptr);
        f64 scale = 4.5 / (f64)kFloatConst_0276;

        work->body.vel.x += (f32)((f64)((f32)GfxModelTheta_CosS(angle) / gStaticData_0741) * scale);
        work->body.vel.z -= (f32)((f64)((f32)GfxModelTheta_SinS(angle) / gStaticData_0742) * scale);
    }

    GfxModel_Math_0033(node);
    GfxRender_Math_0002(&gStaticData_0150, &work->body.pos);
    GfxModelTheta_ZeroVelocity(&work->body);
}

void GfxModel_Step_0121(void *node_arg) {
    GfxModelThetaNode *node = node_arg;

    Audio_TriggerIndexedEntry(&gStaticData_0158, 0);
    GfxModelTheta_PopState(node->state_stack, &node->state_depth);
    GfxModelTheta_AdvanceAndDispatch(node, &gStaticData_0155);
}

static void GfxModelTheta_StepSlideCommon(GfxModelThetaNode *node, const void *speed_table, f64 blend_factor) {
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    const void *work_0394_raw = &gWorkMem_0394;
    const f32 *work_0394_f32 = work_0394_raw;
    void *speed_out_raw = &gStaticData_0152;
    f32 *speed_out = speed_out_raw;
    s16 anim_status;

    work->flags |= 0x10;
    GfxRender_Math_0001(node);
    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);

    anim_status = work->body.anim_status;
    if (anim_status != 0) {
        f32 divisor = (anim_status == 2) ? 2.0f : ((f32)anim_status * *work_0394_f32);

        *speed_out = GfxModelTheta_ReadF32Table(speed_table, GfxModelTheta_ReadS16(&gWorkMem_0436)) / (f32)(s32)divisor;
        GfxModelTheta_PopState(node->state_stack, &node->state_depth);
    }

    GfxModelTheta_BlendAngle(fig, blend_factor);
    GfxModel_Math_0033(node);
    GfxModelTheta_ZeroVelocity(&work->body);
}

void GfxModel_Math_0122(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;

    GfxModelTheta_StepSlideCommon(node, &gStaticData_0147, GfxModelTheta_ReadF64(&gStaticData_0743));

    if ((GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10U) &&
        (((gStaticData_0151 - GfxModelTheta_ReadF32Table(&gStaticData_0147, GfxModelTheta_ReadS16(&gWorkMem_0436))) + GfxModelTheta_ReadF64(&gStaticData_0744)) < (f64)work->body.pos.y)) {
        work->body.flags |= 0x20000000U;
    }
}

void GfxModel_Math_0123(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;

    work->flags |= 0x10;
    GfxRender_Math_0001(node);
    work->body.vel.y += gStaticData_0152;
    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);

    if (work->body.anim_status == -2) {
        CoreMath_Step_0087(work->body.transform_block);
        work->flags |= 0x8;
        GfxModelTheta_PopState(node->state_stack, &node->state_depth);
    }

    GfxModelTheta_BlendAngle(fig, GfxModelTheta_ReadF64(&gStaticData_0745));
    GfxModel_Math_0033(node);
    GfxModelTheta_ZeroVelocity(&work->body);

    if (GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10U) {
        work->body.flags |= 0x20000000U;
    }
}

void GfxModel_Math_0124(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;

    GfxModelTheta_StepSlideCommon(node, &gStaticData_0148, GfxModelTheta_ReadF64(&gStaticData_0746));

    if (GfxModelTheta_ReadU32(gWorkMem_0124) & 0x10U) {
        work->body.flags |= 0x20000000U;
    }
}

void GfxModel_Math_0125(void *node_arg) {
    GfxModelThetaNode *node = node_arg;
    GfxModelThetaWork *work = node->work;
    GfxModelThetaFigure *fig = node->figure;
    const void *target_raw = &gStaticData_0153;
    const u16 *target_u16 = target_raw;
    u16 angle;

    work->flags |= 0x10;
    GfxRender_Math_0001(node);
    angle = *target_u16;
    work->body.vel.x += gStaticData_0152 * ((f32)GfxModelTheta_CosS(angle) / gStaticData_0747);
    work->body.vel.z -= gStaticData_0152 * ((f32)GfxModelTheta_SinS(angle) / gStaticData_0748);
    GfxModel_Math_0008(work->body.transform_block, fig, &gStaticData_0056, work->body.anim_id, 0.0f);
    GfxModel_Step_0023(node);

    if (work->body.anim_status == -1) {
        work->body.flags |= 0x20000000U;
    }

    GfxModelTheta_BlendAngle(fig, GfxModelTheta_ReadF64(&gStaticData_0749));
    GfxModel_Math_0033(node);
    GfxModelTheta_ZeroVelocity(&work->body);
}
