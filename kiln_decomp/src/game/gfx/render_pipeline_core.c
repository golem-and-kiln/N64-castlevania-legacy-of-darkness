/* Core render-pipeline actor motion, targeting, lock-on, and state dispatch routines. */

#include "game_api.h"
#include "gfx/render_pipeline_core.h"

typedef void (*RenderVoidFn)(void);
typedef void (*RenderActorFn)(void *actor);
typedef s32 (*RenderHookCheckFn)(void *actor, void *ctrl);
typedef s32 (*RenderWorldCheckFn)(void *target, void *fig);
typedef s16 (*RenderAtan2Fn)(f32 dz, f32 dx);
typedef f32 (*RenderSqrtFn)(f32 val);
typedef u8 *(*RenderModelStep6Fn)(void *slot, void *fig, void *tbl, s32 id, f32 dt);
typedef u8 *(*RenderModelStepNoFigFn)(void *slot, void *tbl, s32 id, f32 dt);
typedef void *(*RenderModelMaskFn)(void *model_ref, s32 mask);
typedef void *(*RenderModelInit8Fn)(void *pose, void *fig, void *tbl, s32 id, f32 dt);
typedef f32 (*RenderModelMoveFn)(void *actor, f32 speed, f32 scale);
typedef void (*RenderStatePushFn)(void *stack, void *depth, s16 state);
typedef void (*RenderStatePopFn)(void *stack, void *depth);
typedef void (*RenderRaycastFn)(void *origin, void *ray, f32 upper, f32 lower, void *out_flags);

/* Push a new state onto the actor stack and dispatch via the static handler table. */
static void RenderPipeline_PushAndDispatchStatic(RenderActorObject *actor, s16 next_state) {
    RenderStatePushFn push_fn;
    void *raw_push = CoreObj_Leaf_0044;
    void *raw_table = gStaticData_0178;
    RenderActorFn *table = raw_table;
    s32 slot_base;
    u8 handler_id;

    push_fn = raw_push;
    push_fn(actor->state_stack, &actor->state_depth, next_state);
    slot_base = actor->state_depth * 2;
    actor->state_stack[slot_base] = (u8)(actor->state_stack[slot_base] + 1);
    handler_id = actor->state_stack[slot_base + 1];
    table[handler_id](actor);
}

/* Push a new state onto the actor stack and dispatch via the work-memory handler table. */
static void RenderPipeline_PushAndDispatchWork(RenderActorObject *actor, s16 next_state) {
    RenderStatePushFn push_fn;
    void *raw_push = CoreObj_Leaf_0044;
    void *raw_table_ptr = &gWorkMem_0118;
    RenderActorFn **table_ptr = raw_table_ptr;
    s32 slot_base;
    u8 handler_id;

    push_fn = raw_push;
    push_fn(actor->state_stack, &actor->state_depth, next_state);
    slot_base = actor->state_depth * 2;
    actor->state_stack[slot_base] = (u8)(actor->state_stack[slot_base] + 1);
    handler_id = actor->state_stack[slot_base + 1];
    (*table_ptr)[handler_id](actor);
}

/* Pop the current state from the actor stack and dispatch via the static handler table. */
static void RenderPipeline_PopAndDispatchStatic(RenderActorObject *actor) {
    RenderStatePopFn pop_fn;
    void *raw_pop = CoreObj_Leaf_0039;
    void *raw_table = gStaticData_0178;
    RenderActorFn *table = raw_table;
    s32 slot_base;
    u8 handler_id;

    pop_fn = raw_pop;
    pop_fn(actor->state_stack, &actor->state_depth);
    slot_base = actor->state_depth * 2;
    actor->state_stack[slot_base] = (u8)(actor->state_stack[slot_base] + 1);
    handler_id = actor->state_stack[slot_base + 1];
    table[handler_id](actor);
}

/* Clear actor targeting/motion flags when environment checks require stopping. */
static void RenderPipeline_StopMotion(RenderMotionState *motion) {
    motion->flags_aux |= 0xC0000000U;
    motion->vel.z = 0.0f;
    motion->vel.x = 0.0f;
}

void GfxRender_Math_0001(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderFigureNode *fig = actor->figure;
    void *raw_target = &gStaticData_0149;
    void **target_ptr = raw_target;
    void *raw_pos = gStaticData_0150;
    Vec3f *pos_global = raw_pos;
    void *raw_angle = gStaticData_0153;
    s16 *angle_global = raw_angle;
    void *raw_scratch = gWorkMem_0115;
    RenderFigureNode *scratch_fig = raw_scratch;
    void *raw_world_fn = WorldGen_Leaf_0156;
    RenderWorldCheckFn world_check = raw_world_fn;
    f32 saved_x;
    f32 saved_y;
    f32 saved_z;
    f32 start_x;
    f32 start_z;

    if (gStaticData_0149 != 0U) {
        saved_x = pos_global->x;
        saved_y = pos_global->y;
        saved_z = pos_global->z;
        CoreObj_Leaf_0010(gWorkMem_0115, 0xB8U);
        scratch_fig->yaw = *angle_global;
        scratch_fig->pos.x = saved_x;
        scratch_fig->pos.y = saved_y;
        scratch_fig->pos.z = saved_z;
        world_check(*target_ptr, gWorkMem_0115);

        *angle_global = scratch_fig->yaw;
        pos_global->z = scratch_fig->pos.z;
        pos_global->y = scratch_fig->pos.y;
        pos_global->x = scratch_fig->pos.x;

        scratch_fig->yaw = fig->yaw;
        start_x = ctrl->motion.pos.x;
        start_z = ctrl->motion.pos.z;
        scratch_fig->pos.y = saved_y;
        scratch_fig->pos.x = start_x;
        scratch_fig->pos.z = start_z;
        world_check(*target_ptr, gWorkMem_0115);

        ctrl->motion.vel.x += scratch_fig->pos.x - start_x;
        ctrl->motion.vel.y += scratch_fig->pos.y - saved_y;
        ctrl->motion.vel.z += scratch_fig->pos.z - start_z;
    }
}

void GfxRender_Math_0002(void *dst_ptr, void *src_ptr) {
    Vec3f *dst = dst_ptr;
    Vec3f *src = src_ptr;
    void *raw_angle = gStaticData_0153;
    u16 *angle_ptr = raw_angle;
    void *raw_scale_x = &gStaticData_0772;
    f32 *scale_x = raw_scale_x;
    void *raw_scale_z = &gStaticData_0773;
    f32 *scale_z = raw_scale_z;
    void *raw_tbl_y = gStaticData_0147;
    f32 *tbl_y = raw_tbl_y;
    void *raw_tbl_xz = gStaticData_0148;
    f32 *tbl_xz = raw_tbl_xz;
    void *raw_idx_z = &gWorkMem_0436;
    s16 *idx_z = raw_idx_z;
    s16 idx_xy = gGameState.state_field_2876;

    dst->x = (((f32)coss(*angle_ptr) / *scale_x) * tbl_xz[idx_xy]) + src->x;
    dst->y = tbl_y[idx_xy] + src->y;
    dst->z = src->z - (((f32)sins(*angle_ptr) / *scale_z) * tbl_xz[*idx_z]);
}

void GfxRender_Math_0003(void *dst_ptr, void *src_ptr) {
    Vec3f *dst = dst_ptr;
    Vec3f *src = src_ptr;
    void *raw_angle = gStaticData_0153;
    u16 *angle_ptr = raw_angle;
    void *raw_scale_x = &gStaticData_0774;
    f32 *scale_x = raw_scale_x;
    void *raw_scale_z = &gStaticData_0775;
    f32 *scale_z = raw_scale_z;
    void *raw_tbl_y = gStaticData_0147;
    f32 *tbl_y = raw_tbl_y;
    void *raw_tbl_xz = gStaticData_0148;
    f32 *tbl_xz = raw_tbl_xz;
    void *raw_idx_z = &gWorkMem_0436;
    s16 *idx_z = raw_idx_z;
    s16 idx_xy = gGameState.state_field_2876;

    dst->x = src->x - (((f32)coss(*angle_ptr) / *scale_x) * tbl_xz[idx_xy]);
    dst->y = src->y - tbl_y[idx_xy];
    dst->z = (((f32)sins(*angle_ptr) / *scale_z) * tbl_xz[*idx_z]) + src->z;
}

void GfxRender_Leaf_0004(void) {
    void *raw_table = gStaticData_0164;
    RenderVoidFn *table = raw_table;
    void *raw_mode = &gWorkMem_0435;
    s16 *mode_ptr = raw_mode;

    table[*mode_ptr]();
}

void GfxRender_Math_0005(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    void *model_ref = ctrl->model_ref;
    RenderFigureNode *fig = actor->figure;
    void *raw_mode_435 = &gWorkMem_0435;
    s16 *mode_435 = raw_mode_435;
    void *raw_idx_436 = &gWorkMem_0436;
    s16 *idx_436 = raw_idx_436;
    void *raw_work_466 = &gWorkMem_0466;
    s16 *work_466 = raw_work_466;
    void *raw_blend = &gStaticData_0165;
    f32 *blend_ptr = raw_blend;
    void *raw_blend_steps = &gStaticData_0166;
    s16 *blend_steps_ptr = raw_blend_steps;
    void *raw_saved_yaw = &gStaticData_0168;
    s16 *saved_yaw_ptr = raw_saved_yaw;
    void *raw_blend_step_d = &gStaticData_0776;
    f64 *blend_step_d = raw_blend_step_d;
    void *raw_ref_fig = gStaticData_1622;
    RenderFigureNode **ref_fig_ptr = raw_ref_fig;
    void *raw_atan2 = CoreObj_Math_0111;
    RenderAtan2Fn atan2_fn = raw_atan2;
    void *raw_model_mask = GfxModel_Leaf_0025;
    RenderModelMaskFn model_mask_fn = raw_model_mask;
    s16 fig_high_flag;

    if ((actor->state_stack[1] != 9) && (motion->anim_req_flags & 0x8880U)) {
        void *raw_step6 = GfxModel_Step_0006;
        RenderModelStep6Fn step6_fn = raw_step6;
        void *raw_step75 = InputSave_Step_0075;
        RenderModelStepNoFigFn step75_fn = raw_step75;
        void *raw_step68 = InputSave_Step_0068;
        RenderModelStepNoFigFn step68_fn = raw_step68;
        void *raw_tbl_159 = gStaticData_0159;
        s32 *tbl_159 = raw_tbl_159;
        void *raw_tbl_160 = gStaticData_0160;
        s32 *tbl_160 = raw_tbl_160;
        void *raw_tbl_161 = gStaticData_0161;
        s32 *tbl_161 = raw_tbl_161;
        u16 active_mask = 0;
        s32 check_mask = 0;
        s32 param_id = 0;
        u16 req_flags;
        u16 ack_flags;
        u8 *res_byte;

        ctrl->control_flags &= ~0x700U;
        req_flags = (u16)(motion->anim_req_flags & 0xFFF1U);
        motion->anim_req_flags = req_flags;
        motion->limb_flags |= 0xC000U;

        if (req_flags & 0x8000U) {
            ctrl->control_flags |= 0x200U;
            check_mask = 0x2000;
            motion->anim_req_flags |= 0x4008U;
            active_mask = 0x4000U;
            param_id = tbl_159[gGameState.state_field_2876];
        } else if (req_flags & 0x0800U) {
            ctrl->control_flags |= 0x100U;
            check_mask = 0x200;
            active_mask = 0x0400U;
            motion->anim_req_flags |= 0x0404U;
            param_id = tbl_160[*idx_436];
        } else if (req_flags & 0x0080U) {
            ctrl->control_flags |= 0x400U;
            check_mask = 0x20;
            active_mask = 0x0040U;
            motion->anim_req_flags |= 0x0042U;
            param_id = tbl_161[*idx_436];
        }

        ack_flags = motion->anim_ack_flags;
        if ((s32)ack_flags & check_mask) {
            res_byte = step6_fn(motion->anim_slot, fig, gStaticData_0056, param_id, gGameState.state_field_000C);
        } else if (ack_flags & active_mask) {
            res_byte = step75_fn(motion->anim_slot, gStaticData_0056, param_id, gGameState.state_field_000C);
        } else {
            res_byte = step68_fn(motion->anim_slot, gStaticData_0056, param_id, gGameState.state_field_000C);
        }

        if (res_byte != NULL) {
            if (*res_byte & 0x10U) {
                motion->anim_ack_flags |= active_mask;
            } else {
                motion->anim_ack_flags &= (u16)(~active_mask);
            }
        }

        if ((*mode_435 == 2) && ((ctrl->control_flags & 9U) == 9U) && (res_byte != NULL) &&
            (((s32)motion->anim_ack_flags & check_mask & 0x200) != 0)) {
            *res_byte ^= 0x10U;
            motion->anim_ack_flags ^= active_mask;
        }
    }

    CoreMath_Math_0094(&motion->limb_flags, fig);

    if (motion->anim_id == 0xF1) {
        motion->anim_req_flags &= 0x777FU;
        if ((*mode_435 == 3) && (motion->anim_req_flags & 0x4000U)) {
            ctrl->control_flags &= ~0x200U;
            motion->anim_req_flags &= 0xFFF7U;
        }
    }

    if (motion->anim_id == -1) {
        u16 req_flags = motion->anim_req_flags;

        if (req_flags & 0x4000U) {
            ctrl->control_flags &= ~0x200U;
            req_flags = (u16)(motion->anim_req_flags & 0xFFF7U);
            motion->anim_req_flags = req_flags;
        }
        if (req_flags & 0x0400U) {
            ctrl->control_flags &= ~0x100U;
            req_flags = (u16)(motion->anim_req_flags & 0xFFFBU);
            motion->anim_req_flags = req_flags;
        }
        if (req_flags & 0x0040U) {
            ctrl->control_flags &= ~0x400U;
            req_flags = (u16)(motion->anim_req_flags & 0xFFFDU);
            motion->anim_req_flags = req_flags;
        }
        motion->anim_req_flags = (u16)(req_flags & 0xBBBFU);
    }

    if (motion->limb_flags & 0x8000U) {
        motion->resolved_anim_id = motion->anim_id;
    } else {
        motion->resolved_anim_id = motion->fallback_anim_id;
    }

    fig_high_flag = (s16)(fig->flags & 0x8000);
    if (fig_high_flag != 0) {
        if (*work_466 != 0) {
            f32 next_blend = (f32)((f64)(*blend_ptr) + *blend_step_d);

            if (next_blend > 1.0) {
                next_blend = 1.0f;
            }
            *blend_steps_ptr = (s16)(*blend_steps_ptr + 1);
            *blend_ptr = next_blend;
        } else if (motion->flags_main & 0x01000000U) {
            *blend_steps_ptr = 0;
            *blend_ptr = 0.0f;
        }
    } else if (*blend_steps_ptr != 0) {
        *blend_steps_ptr = 0;
        fig->yaw = *saved_yaw_ptr;
        *blend_ptr = 0.0f;
    }

    if (*blend_ptr != 0.0f) {
        RenderFigureNode *ref_fig = *ref_fig_ptr;
        Vec3f delta;

        delta.x = ref_fig->look_pos.x - ref_fig->pos.x;
        delta.y = ref_fig->look_pos.y - ref_fig->pos.y;
        delta.z = ref_fig->look_pos.z - ref_fig->pos.z;
        *saved_yaw_ptr = atan2_fn(-delta.z, delta.x);
        CoreObj_Math_0100(&delta, 40.0f);

        delta.x = (delta.x + ref_fig->pos.x) - fig->pos.x;
        delta.y = (delta.y + ref_fig->pos.y) - fig->pos.y;
        delta.z = (delta.z + ref_fig->pos.z) - fig->pos.z;
        fig->yaw = (s16)(fig->yaw + GfxModel_Math_0019(&delta, &delta, 0, 0x471C, -0x471C, gStaticData_0167, *blend_steps_ptr));

        delta.x += fig->pos.x;
        delta.y += fig->pos.y;
        delta.z += fig->pos.z;
        GfxModel_Math_0021(actor, &delta, *blend_ptr, NULL);
    }

    if (fig_high_flag != 0) {
        fig->flags = (s16)(fig->flags & ~fig_high_flag);
        CoreMath_Step_0098(fig->child->child->child);
        GfxVfx_Leaf_0019(model_mask_fn(model_ref, 0x2000));
        GfxVfx_Leaf_0019(model_mask_fn(model_ref, 0x8000));
        GfxVfx_Leaf_0019(model_mask_fn(model_ref, 0x4000));
        fig->flags = (s16)(fig->flags | fig_high_flag);
    }
}

s16 GfxRender_Math_0006(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    void *raw_env = gWorkMem_0110;
    RenderEnvState *env = raw_env;
    void *raw_timer = &gStaticData_0169;
    s32 *timer_ptr = raw_timer;

    if ((env->active_flag != 0) && (env->mode_flags & 0x10U) && (((motion->track_buf_b | motion->track_buf_a) >> 29) != 0U)) {
        void *raw_w1 = &gStaticData_0777;
        f32 *weight_state_1 = raw_w1;
        void *raw_w10 = &gStaticData_0778;
        f32 *weight_state_10 = raw_w10;
        void *raw_cam_fig = &gWorkMem_0460;
        RenderFigureNode **cam_fig_ptr = raw_cam_fig;
        void *raw_sqrt = __osSdkHelper_118;
        RenderSqrtFn sqrt_fn = raw_sqrt;
        void *raw_atan2 = CoreObj_Math_0111;
        RenderAtan2Fn atan2_fn = raw_atan2;
        s32 next_timer = *timer_ptr + 1;
        f32 base_weight;
        f32 dist;
        f32 max_range;
        f32 falloff;
        f32 blend_weight;
        u8 state_id;
        Vec3f *target_pos;
        RenderFigureNode *cam_fig;
        Vec3f delta;
        s16 desired_yaw;
        s16 cur_yaw;

        motion->track_mask_b |= 0x20000000U;
        motion->track_mask_a |= 0x20000000U;
        *timer_ptr = next_timer;

        base_weight = (f32)((f64)next_timer / 6.0);
        if (base_weight > 1.0) {
            base_weight = 1.0f;
        }
        state_id = actor->state_stack[1];
        if (state_id == 1) {
            base_weight = *weight_state_1;
        }
        if (state_id == 0xA) {
            base_weight = *weight_state_10;
        }

        dist = sqrt_fn((motion->vel.x * motion->vel.x) + (motion->vel.z * motion->vel.z));
        max_range = motion->dist_threshold;
        falloff = (max_range - dist) / max_range;
        if (falloff < 0.0) {
            falloff = 0.0f;
        }
        blend_weight = base_weight * falloff;

        if ((motion->track_buf_a >> 29) != 0U) {
            target_pos = TransformNode_ResolveBuffer(&motion->track_buf_a);
        } else {
            target_pos = TransformNode_ResolveBuffer(&motion->track_buf_b);
        }

        cam_fig = *cam_fig_ptr;
        delta.x = target_pos->x - cam_fig->pos.x;
        delta.y = target_pos->y - cam_fig->pos.y;
        delta.z = target_pos->z - cam_fig->pos.z;
        desired_yaw = atan2_fn(-delta.z, delta.x);
        cur_yaw = cam_fig->yaw;
        cam_fig->yaw = (s16)(cur_yaw + (s16)((f32)(s16)(desired_yaw - cur_yaw) * blend_weight));
        return desired_yaw;
    }

    motion->track_mask_a &= 0xDFFFFFFFU;
    motion->track_mask_b &= 0xDFFFFFFFU;
    *timer_ptr = 0;
    return 0;
}

s32 GfxRender_Math_0007(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderFigureNode *fig = actor->figure;
    RenderFigureNode *probe;
    void *raw_raycast = GfxRender_Math_0095;
    RenderRaycastFn raycast_fn = raw_raycast;
    Vec3f origin;
    Vec3f ray;
    s32 hit_flags = 0;

    if (ctrl->motion.anim_ack_flags & 0x40U) {
        probe = fig->child->child->child->sibling->child->child;
    } else {
        probe = fig->child->child->child->sibling->sibling->child->child;
    }

    CoreMath_Step_0098(probe);

    origin.x = ctrl->motion.pos.x;
    origin.y = probe->world_pos.y;
    origin.z = ctrl->motion.pos.z;
    ray.x = probe->world_pos.x - origin.x;
    ray.y = 0.0f;
    ray.z = probe->world_pos.z - origin.z;

    raycast_fn(&origin, &ray, 0.1f, -0.1f, &hit_flags);
    if (hit_flags & 0x10000000) {
        return 0;
    }
    return 1;
}

void GfxRender_Step_0008(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    void *raw_env = gWorkMem_0110;
    RenderEnvState *env = raw_env;
    void *raw_hook = &gWorkMem_0158;
    RenderHookCheckFn *hook_check = raw_hook;
    void *raw_static_tbl = gStaticData_0178;
    RenderActorFn *static_tbl = raw_static_tbl;
    s32 slot_base;
    u32 flags_aux;

    motion->state_bits &= 0xF7FFU;

    if (!(motion->flags_main & 0x80000000U)) {
        u32 flags_main;

        ctrl->control_flags &= ~7U;
        if ((env->active_flag == 0) || !(env->mode_flags & 0x2000U)) {
            ctrl->control_flags &= ~8U;
        }

        if (ctrl->control_flags & 0x3C000U) {
            RenderPipeline_PushAndDispatchWork(actor, 3);
            return;
        }

        flags_main = motion->flags_main;
        if (flags_main & 0x10000000U) {
            RenderPipeline_PushAndDispatchWork(actor, 5);
            return;
        }
        if (flags_main & 0x04000000U) {
            RenderPipeline_PushAndDispatchWork(actor, 6);
            return;
        }
        if (!(flags_main & 0x40000000U) && (motion->lock_counter == 0) && (env->active_flag != 0) &&
            (env->extra_flags & 0x8000U) && !(flags_main & 0x02000000U)) {
            RenderPipeline_PushAndDispatchWork(actor, 7);
            return;
        }

        GfxRender_Math_0006(actor);
        if ((*hook_check)(actor, ctrl) != 0) {
            RenderPipeline_PushAndDispatchWork(actor, 9);
            return;
        }
        if (motion->flags_main & 0x20000000U) {
            RenderPipeline_PushAndDispatchWork(actor, 1);
            return;
        }
    } else {
        (*hook_check)(actor, ctrl);
        ctrl->control_flags &= ~7U;
        if ((env->active_flag == 0) || !(env->mode_flags & 0x2000U)) {
            ctrl->control_flags &= ~8U;
        }
    }

    actor->state_depth = (s16)(actor->state_depth + 1);
    slot_base = actor->state_depth * 2;
    actor->state_stack[slot_base] = (u8)(actor->state_stack[slot_base] + 1);
    static_tbl[actor->state_stack[slot_base + 1]](actor);
    actor->state_depth = (s16)(actor->state_depth - 1);

    flags_aux = motion->flags_aux;
    if (flags_aux & 0x80000000U) {
        u32 cleared = flags_aux & 0x7FFFFFFFU;

        motion->flags_aux = cleared;
        motion->flags_main &= 0x7FFFFFFFU;
        if ((cleared >> 30) != 0U) {
            motion->next_state = 1;
        }
        RenderPipeline_PushAndDispatchWork(actor, (s16)motion->next_state);
    }
}

void GfxRender_Leaf_0009(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;

    RenderPipeline_PushAndDispatchStatic(actor, 2);
}

void GfxRender_Math_0010(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    RenderFigureNode *fig = actor->figure;
    void *raw_env = gWorkMem_0110;
    RenderEnvState *env = raw_env;
    void *raw_limit = &gStaticData_0779;
    f64 *metric_limit = raw_limit;
    void *raw_atan2 = CoreObj_Math_0111;
    RenderAtan2Fn atan2_fn = raw_atan2;
    void *raw_init8 = GfxModel_Math_0008;
    RenderModelInit8Fn model_init8 = raw_init8;
    void *raw_tbl_170 = gStaticData_0170;
    s32 *tbl_170 = raw_tbl_170;
    f64 base_step;
    s16 cur_yaw;

    if ((f64)env->metric < *metric_limit) {
        RenderPipeline_StopMotion(motion);
        return;
    }

    if (!(motion->flags_main & 0x40000000U) && ((env->active_flag == 0) || !(env->mode_flags & 0x2000U))) {
        RenderPipeline_PushAndDispatchStatic(actor, 2);
        return;
    }

    ctrl->control_flags |= 0xCU;
    base_step = 5.0 / (f64)kFloatConst_0276;
    GfxModel_Leaf_0017(actor, (f32)base_step, (f32)(base_step / 2.0));
    motion->move_yaw = atan2_fn(-motion->vel.z, motion->vel.x);

    cur_yaw = fig->yaw;
    fig->yaw = (s16)((f64)cur_yaw + ((f64)(s16)(env->target_yaw - cur_yaw) * 0.125));

    model_init8(motion->model_pose_buf, fig, gStaticData_0056, tbl_170[gGameState.state_field_2876], gGameState.state_field_000C);
    GfxModel_Step_0023(actor);
    GfxModel_Math_0033(actor);
}

void GfxRender_Leaf_0011(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;

    actor->ctrl->motion.turn_step_count = 0;
    RenderPipeline_PopAndDispatchStatic(actor);
}

void GfxRender_Math_0012(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    RenderFigureNode *fig = actor->figure;
    void *raw_env = gWorkMem_0110;
    RenderEnvState *env = raw_env;
    void *raw_push = CoreObj_Leaf_0044;
    RenderStatePushFn push_fn = raw_push;
    void *raw_move = GfxModel_Leaf_0017;
    RenderModelMoveFn move_fn = raw_move;
    void *raw_atan2 = CoreObj_Math_0111;
    RenderAtan2Fn atan2_fn = raw_atan2;
    void *raw_init8 = GfxModel_Math_0008;
    RenderModelInit8Fn model_init8 = raw_init8;
    void *raw_yaw_blend = &gStaticData_0780;
    f64 *yaw_blend = raw_yaw_blend;
    void *raw_tbl_171 = gStaticData_0171;
    s32 *tbl_171 = raw_tbl_171;
    void *raw_142 = &gWorkMem_0142;
    s16 *work_142 = raw_142;
    void *raw_436 = &gWorkMem_0436;
    s16 *work_436 = raw_436;
    f32 speed;

    if (GfxRender_Math_0042(actor) != 0) {
        motion->next_state = 0xB;
        motion->flags_aux |= 0x80000000U;
        return;
    }

    if ((motion->flags_main & 0x40000000U) || ((env->active_flag != 0) && (env->mode_flags & 0x2000U))) {
        RenderPipeline_PushAndDispatchStatic(actor, 1);
        return;
    }

    speed = GfxModel_Leaf_0016(actor);
    if ((f64)speed == 0.0) {
        RenderPipeline_StopMotion(motion);
        return;
    }

    ctrl->control_flags |= 4U;
    if (motion->dist_threshold < move_fn(actor, speed, motion->move_speed_scale)) {
        push_fn(actor->state_stack, &actor->state_depth, 4);
    }

    motion->move_yaw = atan2_fn(-motion->vel.z, motion->vel.x);
    motion->turn_step_count = (s16)(motion->turn_step_count + 1);
    if (motion->turn_step_count >= 2) {
        s16 cur_yaw = fig->yaw;

        fig->yaw = (s16)((f64)cur_yaw + ((f64)(s16)(motion->move_yaw - cur_yaw) * *yaw_blend));
    }

    model_init8(motion->model_pose_buf, fig, gStaticData_0056, tbl_171[gGameState.state_field_2876], gGameState.state_field_000C);
    if (GfxModel_Step_0023(actor) == 0xFE) {
        GfxRender_Step_0106(*work_142, *work_436, &fig->pos);
    }
    GfxModel_Math_0033(actor);
}

void GfxRender_Math_0013(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderActorCtrl *ctrl = actor->ctrl;
    RenderMotionState *motion = &ctrl->motion;
    RenderFigureNode *fig = actor->figure;
    void *raw_env = gWorkMem_0110;
    RenderEnvState *env = raw_env;
    void *raw_push = CoreObj_Leaf_0044;
    RenderStatePushFn push_fn = raw_push;
    void *raw_move = GfxModel_Leaf_0017;
    RenderModelMoveFn move_fn = raw_move;
    void *raw_atan2 = CoreObj_Math_0111;
    RenderAtan2Fn atan2_fn = raw_atan2;
    void *raw_init8 = GfxModel_Math_0008;
    RenderModelInit8Fn model_init8 = raw_init8;
    void *raw_tbl_172 = gStaticData_0172;
    s32 *tbl_172 = raw_tbl_172;
    void *raw_142 = &gWorkMem_0142;
    s16 *work_142 = raw_142;
    void *raw_436 = &gWorkMem_0436;
    s16 *work_436 = raw_436;
    f32 move_dist;
    s16 cur_yaw;

    if (GfxRender_Math_0042(actor) != 0) {
        motion->next_state = 0xB;
        motion->flags_aux |= 0x80000000U;
        return;
    }

    if ((motion->flags_main & 0x40000000U) || ((env->active_flag != 0) && (env->mode_flags & 0x2000U))) {
        RenderPipeline_PushAndDispatchStatic(actor, 1);
        return;
    }

    ctrl->control_flags |= 2U;
    move_dist = move_fn(actor, GfxModel_Leaf_0016(actor), motion->chase_speed_scale);
    if (move_dist < motion->dist_threshold) {
        push_fn(actor->state_stack, &actor->state_depth, 2);
    }
    if (motion->max_range_threshold < move_dist) {
        push_fn(actor->state_stack, &actor->state_depth, 5);
    }

    motion->move_yaw = atan2_fn(-motion->vel.z, motion->vel.x);
    cur_yaw = fig->yaw;
    fig->yaw = (s16)((f64)cur_yaw + ((f64)(s16)(motion->move_yaw - cur_yaw) * 0.25));

    model_init8(motion->model_pose_buf, fig, gStaticData_0056, tbl_172[gGameState.state_field_2876], gGameState.state_field_000C);
    if (GfxModel_Step_0023(actor) == 0xFE) {
        GfxRender_Step_0106(*work_142, *work_436, &fig->pos);
    }
    GfxModel_Math_0033(actor);
}

void GfxRender_Leaf_0014(void *actor_ptr) {
    RenderActorObject *actor = actor_ptr;
    RenderMotionState *motion = &actor->ctrl->motion;

    motion->flags_main &= 0xF7FFFFFFU;
    motion->turn_step_count = 0;
    RenderPipeline_PopAndDispatchStatic(actor);
}
