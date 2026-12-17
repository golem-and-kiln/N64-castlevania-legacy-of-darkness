/*
 * Actor motion, attack impulse, and target-tracking state handlers for 3D model control nodes.
 */
#include "game_api.h"
static void *gfx_word_plus_50(u32 word_addr) {
    u8 *base = NULL;

    memcpy(&base, &word_addr, sizeof(base));
    return base + 0x50;
}

#include "gfx/display_list_and_model_epsilon.h"

#define GFX_MODEL_FLAG_MIRROR        0x00010000U
#define GFX_MODEL_FLAG_ACTIVE_MASK   0xFFFC7FFFU
#define GFX_MODEL_FLAG_FULL_MASK     0xFFFC3FFFU
#define GFX_MODEL_FLAG_STATE_4000    0x00004000U
#define GFX_MODEL_FLAG_TIMEOUT       0x04000000U

#define GFX_SUB_FLAG_BIT4            0x0010U
#define GFX_SUB_FLAG_BIT5            0x0020U
#define GFX_SUB_FLAG_BIT6            0x0040U
#define GFX_SUB_FLAG_BIT7            0x0080U
#define GFX_SUB_FLAG_BIT14           0x4000U

#define GFX_MOTION_DONE              (-1)
#define GFX_MOTION_FALL_CHECK        (-2)
#define GFX_MOTION_SET_FLAG          0x00F0
#define GFX_MOTION_CLR_FLAG          0x00F1
#define GFX_MOTION_FLIP_YAW          0x00FF

#define GFX_CHAR_ID_20CB             0x20CB
#define GFX_MODE_LOCKED              0x000B

static s16 GfxModel_ReadTableAnimId(void *raw_table, s16 index) {
    const s32 *table = raw_table;
    return (s16)table[index];
}

static void GfxModel_PushState(GfxModelCtrlNode *node, s16 state_code) {
    /* TODO: game_api.h declares CoreObj_Leaf_0044 param 0 as s32 instead of void * (node->state_stack). */
    CoreObj_Leaf_0044(0, &node->state_depth, state_code);
}

static void GfxModel_PopState(GfxModelCtrlNode *node) {
    /* TODO: game_api.h declares CoreObj_Leaf_0039 param 0 as s32 instead of void * (node->state_stack). */
    CoreObj_Leaf_0039(0, &node->state_depth);
}

static void GfxModel_ResetModeAndCheckComplete(GfxModelActorState *actor) {
    if (actor->sub.mode_10C != GFX_MODE_LOCKED) {
        actor->sub.mode_10C = 0;
    }
    GfxModel_Leaf_0063();
}

static void GfxModel_AdvanceStateAndDispatch(GfxModelCtrlNode *node) {
    void *raw_dispatch = gStaticData_0125;
    GfxModelStateFn *dispatch_table = raw_dispatch;
    s32 slot_base = node->state_depth * 2;
    u8 handler_id = node->state_stack[slot_base + 1];

    node->state_stack[slot_base] = (u8)(node->state_stack[slot_base] + 1);
    dispatch_table[handler_id](node);
}

static void GfxModel_ApplyLaunchVelocity(
    void *node_ptr,
    void *table_mirrored,
    void *table_normal,
    f64 horiz_base,
    f64 horiz_scale,
    f32 time_factor_scale
) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    void *gs_raw = &gGameState;
    const GfxGameStateView *gs_view = gs_raw;
    s16 delta_yaw = (s16)(actor->sub.aim_yaw - target->yaw);
    f64 charge;
    f64 horiz_mult;
    u32 frame_ticks;

    actor->sub.state_flags |= GFX_SUB_FLAG_BIT4;
    if (actor->flags & GFX_MODEL_FLAG_MIRROR) {
        actor->sub.state_flags |= GFX_SUB_FLAG_BIT7;
        actor->sub.anim_id = GfxModel_ReadTableAnimId(table_mirrored, gGameState.state_field_2876);
    } else {
        delta_yaw = (s16)(delta_yaw + 0x8000);
        actor->sub.anim_id = GfxModel_ReadTableAnimId(table_normal, gGameState.state_field_2876);
    }

    actor->sub.target_yaw = (s16)(target->yaw + delta_yaw);
    charge = (f64)actor->sub.charge_ratio;
    horiz_mult = horiz_base + (horiz_scale * charge);
    actor->sub.vel_x = (f32)(actor->sub.move_vec_x * horiz_mult);

    frame_ticks = (u32)(gs_view->time_scale * time_factor_scale);
    actor->sub.vel_y = (f32)(((charge * 0.65) + 0.35) * (f64)(-actor->sub.speed_scale) * (f64)frame_ticks);
    actor->sub.vel_z = (f32)(actor->sub.move_vec_z * horiz_mult);

    GfxModel_Math_0027(node, NULL);
    GfxModel_PushState(node, 0xC);
    GfxModel_AdvanceStateAndDispatch(node);
}

void GfxModel_Math_0069(void *node_ptr) {
    GfxModel_ApplyLaunchVelocity(node_ptr, gStaticData_0111, gStaticData_0112, 0.3, 0.7, 0.25f);
}

void GfxModel_Math_0070(void *node_ptr) {
    GfxModel_ApplyLaunchVelocity(node_ptr, gStaticData_0113, gStaticData_0114, 0.5, 0.5, 0.3f);
}

void GfxModel_Math_0071(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    f32 scale;

    actor->sub.state_flags |= GFX_SUB_FLAG_BIT4;
    if (gGameState.state_field_2AF8 > 0) {
        actor->sub.anim_id = (s16)gGameState.state_field_2AF8;
        gGameState.state_field_2AF8 = -1;
    } else {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0114, gGameState.state_field_2876);
    }

    actor->sub.target_yaw = actor->sub.aim_yaw;
    scale = (f32)(((f64)actor->sub.charge_ratio * 0.2) + 0.8);
    if (gGameState.state_field_2B38 == GFX_CHAR_ID_20CB) {
        scale = 1.0f;
    }

    actor->sub.vel_x = actor->sub.move_vec_x * scale;
    actor->sub.vel_y = actor->sub.move_vec_y * scale;
    actor->sub.vel_z = actor->sub.move_vec_z * scale;

    GfxModel_Math_0027(node, NULL);
    GfxModel_PushState(node, 0xC);
    GfxModel_AdvanceStateAndDispatch(node);
}

void GfxModel_Math_0072(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    s16 delta_yaw = (s16)(actor->sub.aim_yaw - target->yaw);

    if ((actor->flags & GFX_MODEL_FLAG_MIRROR) == 0) {
        delta_yaw = (s16)(delta_yaw + 0x8000);
    }
    actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0120, (s16)gWorkMem_0436);
    actor->sub.target_yaw = (s16)(target->yaw + (s16)((f64)delta_yaw * 0.2));

    GfxModel_Math_0027(node, NULL);
    GfxModel_PushState(node, 0xC);
    GfxModel_AdvanceStateAndDispatch(node);
}

void GfxModel_Math_0073(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;

    if (actor->sub.state_flags & GFX_SUB_FLAG_BIT7) {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0118, (s16)gWorkMem_0436);
    } else {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0119, (s16)gWorkMem_0436);
    }

    actor->sub.vel_y = 0.0f;
    actor->sub.target_yaw = target->yaw;

    GfxModel_Math_0027(node, NULL);
    GfxModel_PushState(node, 0xC);
    GfxModel_AdvanceStateAndDispatch(node);
}

void GfxModel_Math_0074(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    void *work_flags_raw = gWorkMem_0124;
    const u32 *work_flags = work_flags_raw;
    f32 prev_vel_y = actor->sub.vel_y;
    s16 cur_yaw;
    s16 anim_id;
    u32 debug_flag;

    if ((actor->sub.state_flags & GFX_SUB_FLAG_BIT14) && (actor->sub.state_flags & GFX_SUB_FLAG_BIT6)) {
        actor->sub.state_flags |= GFX_SUB_FLAG_BIT5;
        GfxModel_ResetModeAndCheckComplete(actor);
        return;
    }

    GfxModel_Math_0033(node);
    actor->sub.vel_x = (f32)((f64)actor->sub.vel_x * 0.94);
    actor->sub.vel_z = (f32)((f64)actor->sub.vel_z * 0.94);

    cur_yaw = target->yaw;
    target->yaw = (s16)(cur_yaw + (s16)((f64)(s16)(actor->sub.target_yaw - cur_yaw) * (1.0 / 12.0)));

    anim_id = actor->sub.anim_id;
    if ((anim_id == GfxModel_ReadTableAnimId(gStaticData_0122, (s16)gWorkMem_0436)) &&
        (actor->sub.target_node_ref != 0)) {
        void *resolved_raw = TransformNode_ResolveBuffer(&actor->sub.target_node_ref);
        const Vec3f *pos_x = resolved_raw;
        f32 dx = pos_x->x - target->pos.x;
        const Vec3f *pos_y = TransformNode_ResolveBuffer(&actor->sub.target_node_ref);
        f32 dy = pos_y->y - target->pos.y;
        const Vec3f *pos_z = TransformNode_ResolveBuffer(&actor->sub.target_node_ref);
        f32 dz = pos_z->z - target->pos.z;
        s16 prev_yaw = target->yaw;
        f32 turn_rate = (f32)((f64)(s32)(node->state_stack[node->state_depth * 2] - 1) * 0.1);

        (void)dy;
        /* TODO: game_api.h declares CoreObj_Math_0111 as void; binary uses its s16 atan2 return value. */
        CoreObj_Math_0111(-dz, dx);
        if ((f64)turn_rate > 1.0) {
            turn_rate = 1.0f;
        }
        target->yaw = prev_yaw;
        (void)turn_rate;
    }

    /* TODO: game_api.h declares GfxModel_Math_0008 with 2 params; binary passes 5 (gStaticData_0056, anim_id, gWorkMem_0394). */
    GfxModel_Math_0008(actor->sub.transform_block, target, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(node);

    switch (actor->sub.motion_status) {
    case GFX_MOTION_SET_FLAG:
        actor->flags |= GFX_MODEL_FLAG_STATE_4000;
        actor->sub.state_flags &= (u16)(~GFX_SUB_FLAG_BIT4);
        debug_flag = *work_flags & 0x10U;
        break;
    case GFX_MOTION_CLR_FLAG:
        actor->flags &= ~GFX_MODEL_FLAG_STATE_4000;
        debug_flag = *work_flags & 0x10U;
        break;
    case GFX_MOTION_FLIP_YAW:
        target->yaw = (s16)(target->yaw + 0x8000);
        actor->sub.state_flags &= (u16)(~GFX_SUB_FLAG_BIT7);
        actor->sub.target_yaw = target->yaw;
        debug_flag = *work_flags & 0x10U;
        break;
    case GFX_MOTION_FALL_CHECK:
        debug_flag = *work_flags & 0x10U;
        if (((f64)(actor->sub.vel_y * prev_vel_y) < 0.0) || (debug_flag != 0U)) {
            CoreMath_Step_0087(actor->sub.transform_block);
            debug_flag = *work_flags & 0x10U;
        }
        break;
    case GFX_MOTION_DONE:
        target->yaw = actor->sub.target_yaw;
        actor->sub.state_flags &= (u16)(~GFX_SUB_FLAG_BIT4);
        GfxModel_PushState(node, 0x15);
        debug_flag = *work_flags & 0x10U;
        break;
    default:
        debug_flag = *work_flags & 0x10U;
        break;
    }

    if (debug_flag != 0U) {
        if ((gStaticData_0126 == 0U) && (actor->flags & GFX_MODEL_FLAG_STATE_4000)) {
            gStaticData_0126 = 1U;
            Archive_Math_0176(0x212U, gfx_word_plus_50(gWorkMem_0460));
            GfxRender_Leaf_0043(node);
        }
    } else {
        gStaticData_0126 = 0U;
    }
}

void GfxModel_Math_0075(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    void *work_flags_raw = gWorkMem_0124;
    const u32 *work_flags = work_flags_raw;

    if ((actor->sub.state_flags & GFX_SUB_FLAG_BIT14) && (actor->sub.state_flags & GFX_SUB_FLAG_BIT6)) {
        actor->sub.state_flags |= GFX_SUB_FLAG_BIT5;
        GfxModel_ResetModeAndCheckComplete(actor);
        return;
    }

    GfxModel_Math_0008(actor->sub.transform_block, target, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);
    actor->sub.vel_x = (f32)((f64)actor->sub.vel_x * 0.94);
    actor->sub.vel_z = (f32)((f64)actor->sub.vel_z * 0.94);

    if (*work_flags & 0x10U) {
        GfxModel_PopState(node);
    }
}

void GfxModel_Leaf_0076(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;

    actor->flags &= GFX_MODEL_FLAG_ACTIVE_MASK;
    if (actor->sub.state_flags & GFX_SUB_FLAG_BIT7) {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0121, (s16)gWorkMem_0436);
    } else {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0122, (s16)gWorkMem_0436);
    }
    actor->sub.vel_z = 0.0f;
    actor->sub.vel_x = 0.0f;

    GfxModel_PushState(node, 0xC);
    GfxModel_AdvanceStateAndDispatch(node);
}

void GfxModel_Leaf_0077(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    u32 flags = actor->flags;

    if (flags & GFX_MODEL_FLAG_STATE_4000) {
        GfxModel_PushState(node, 0xD);
        GfxModel_AdvanceStateAndDispatch(node);
        return;
    }
    actor->flags = flags & GFX_MODEL_FLAG_FULL_MASK;
}

void GfxModel_Math_0078(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    Vec3f impulse;
    u16 sfx_id;

    GfxVfx_Math_0131(&impulse, gGameState.state_field_2AEC, gGameState.state_field_2AF0);
    actor->sub.aim_yaw = gGameState.state_field_2AEC;
    target->yaw = actor->sub.aim_yaw;
    actor->sub.move_vec_x = impulse.x;
    actor->sub.move_vec_y = gGameState.state_field_2AF4;
    actor->sub.move_vec_z = impulse.z;

    sfx_id = (u16)gGameState.state_field_2AFC;
    if (sfx_id != 0U) {
        if (sfx_id != CVL_ID_NONE) {
            Archive_Math_0176(sfx_id, gGameState.state_field_2960 + 0x50);
        }
        gGameState.state_field_2AFC = 0;
    } else {
        Archive_Math_0176(0x231U, gGameState.state_field_2960 + 0x50);
    }

    if (gGameState.state_field_2B38 == GFX_CHAR_ID_20CB) {
        void *flag_raw = gWorkMem_0531;
        s32 *flag_ptr = flag_raw;
        *flag_ptr = 1;
    }
}

void GfxModel_Math_0079(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    void *gs_raw = &gGameState;
    const GfxGameStateView *gs_view = gs_raw;
    s16 hit_val;
    s32 prev_target_ref;
    u32 cur_frame;
    u32 elapsed;

    /* TODO: game_api.h declares GfxModel_Leaf_0086 with 2 params; binary receives node in $a0 plus 2 args. */
    hit_val = GfxModel_Leaf_0086(node, actor);
    if (hit_val < 0) {
        actor->flags &= GFX_MODEL_FLAG_FULL_MASK;
        gGameState.state_field_2B3C = 0;
        GfxModel_Step_0023(node);
        GfxModel_Math_0033(node);
        return;
    }

    actor->sub.step_timer = 0;
    prev_target_ref = gGameState.state_field_2B3C;
    gGameState.state_field_2B3C = 0;
    gGameState.state_field_2B40 = prev_target_ref;
    gGameState.state_field_2B46 = (s16)(GfxModel_ReadTableAnimId(gStaticData_0127, (s16)gGameState.state_field_2B58) + 0x96);
    gWorkMem_0482 = (u32)(s32)hit_val;
    gGameState.state_field_2B44 = (s16)(gGameState.state_field_2B44 - target->yaw);
    actor->sub.vel_x = 0.0f;
    actor->sub.vel_z = 0.0f;

    cur_frame = (u32)gs_view->frame_counter;
    elapsed = cur_frame - gWorkMem_0152;
    if (elapsed < 0x258U) {
        gGameState.state_field_2B46 = (s16)(gGameState.state_field_2B46 + 0x2D);
    }
    if (elapsed < 0x4B0U) {
        gGameState.state_field_2B46 = (s16)(gGameState.state_field_2B46 + 0x1E);
    }
    if (elapsed < 0x708U) {
        gGameState.state_field_2B46 = (s16)(gGameState.state_field_2B46 + 0x18);
    }
    gWorkMem_0152 = cur_frame;

    if ((gGameState.state_field_2B44 < -0x4000) || (gGameState.state_field_2B44 >= 0x4001)) {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0124, gGameState.state_field_2876);
    } else {
        actor->sub.anim_id = GfxModel_ReadTableAnimId(gStaticData_0123, gGameState.state_field_2876);
    }

    GfxModel_Math_0027(node, NULL);
    GfxModel_Step_0023(node);
    actor->sub.vel_z = 0.0f;
    actor->sub.vel_x = 0.0f;
    GfxModel_Math_0033(node);
    GfxModel_PopState(node);
}

void GfxModel_Math_0080(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    GfxModelTargetTransform *target = node->target;
    void *gs_raw = &gGameState;
    const GfxGameStatePtr2B40 *gs_ptr_2b40 = gs_raw;
    s16 prev_step;

    if (gs_ptr_2b40->ptr == NULL) {
        actor->flags &= GFX_MODEL_FLAG_FULL_MASK;
        gGameState.state_field_2B46 = 0;
        GfxModel_Step_0023(node);
        GfxModel_Math_0033(node);
        return;
    }

    if ((u32)gGameState.state_field_2858 & 0x20000000U) {
        gGameState.state_field_2858 = (s32)((u32)gGameState.state_field_2858 & 0xDFFFFFFFU);
        actor->sub.step_timer = 0;
    }

    if ((gGameState.state_field_2876 == 4) ||
        ((gGameState.char_overlay_index == 2) && (actor->sub.sub_flags & 0x01000000U))) {
        actor->sub.step_timer = 0;
    }

    prev_step = actor->sub.step_timer;
    actor->sub.step_timer = (s16)(prev_step + 1);
    if (((u16)prev_step >= 0x79U) && !(actor->flags & GFX_MODEL_FLAG_TIMEOUT) && (*gs_ptr_2b40->ptr != 0x20EE)) {
        if (gGameState.state_field_2860 == 0x17) {
            gGameState.state_field_28CA = (s16)0x8000;
        } else {
            gGameState.state_field_28CA = 0;
        }
        gGameState.state_field_28C4 = (s32)((u32)gGameState.state_field_28C4 | GFX_MODEL_FLAG_TIMEOUT);
        actor->flags |= GFX_MODEL_FLAG_TIMEOUT;
    }

    GfxModel_Leaf_0013(gWorkMem_0483);

    if (gGameState.state_field_2B46 < 0) {
        void *anim_raw = gStaticData_0106;
        const GfxModelAnimTable *anim_tbl = anim_raw;
        s16 idx = gGameState.state_field_2876;

        gGameState.state_field_2B40 = 0;
        gGameState.state_field_2B3C = 0;
        if (actor->sub.anim_id == (s16)anim_tbl->group_a[idx]) {
            actor->sub.anim_id = (s16)anim_tbl->group_c[idx];
        } else {
            actor->sub.anim_id = (s16)anim_tbl->group_b[idx];
        }
        GfxModel_PopState(node);
    } else if (gGameState.state_field_2B3C != 0) {
        /* TODO: game_api.h declares trailing params as s32 instead of void *, s16, f32. */
        GfxModel_Step_0003(
            actor->sub.transform_block,
            target,
            0,
            actor->sub.anim_id,
            0
        );
        actor->sub.lock_target = gGameState.state_field_2B3C;
        gGameState.state_field_2B3C = 0;
        GfxModel_Math_0027(node, NULL);
    }

    GfxModel_Math_0008(actor->sub.transform_block, target, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0081(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;

    GfxModel_Math_0008(actor->sub.transform_block, node->target, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(node);
    if (actor->sub.motion_status == 1) {
        GfxModel_PopState(node);
    }
    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0082(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    void *thresh_raw = &gWorkMem_0114;
    const f32 *thresh_ptr = thresh_raw;

    GfxModel_Math_0008(actor->sub.transform_block, node->target, &gStaticData_0056, 0, gGameState.state_field_000C);
    GfxModel_Step_0023(node);
    if ((actor->sub.motion_status == GFX_MOTION_DONE) || ((f64)(*thresh_ptr) >= 0.5)) {
        actor->flags &= GFX_MODEL_FLAG_FULL_MASK;
    }
    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0083(void *node_ptr) {
    GfxModelCtrlNode *node = node_ptr;
    GfxModelActorState *actor = node->actor;
    void *gs_raw = &gGameState;
    const GfxGameStatePtr2B3C *gs_ptr_2b3c = gs_raw;

    if (gs_ptr_2b3c->ptr == NULL) {
        actor->flags &= GFX_MODEL_FLAG_FULL_MASK;
        gGameState.state_field_2B46 = 0;
        gGameState.state_field_2B40 = 0;
        gGameState.state_field_2B3C = 0;
        return;
    }

    gWorkMem_0153 = (u32)(s32)(*gs_ptr_2b3c->ptr);
    GfxModel_PopState(node);
    GfxModel_AdvanceStateAndDispatch(node);
}

s32 GfxModel_Step_0084(void) {
    /* TODO: game_api.h declares GfxModel_Step_0084(void), whereas the binary takes a node pointer in $a0. */
    GfxModelCtrlNode *node = NULL;
    GfxModelActorState *actor = node != NULL ? node->actor : NULL;
    s16 saved_obj_id;
    s16 item_id;

    if (node == NULL) {
        return 0;
    }

    saved_obj_id = node->obj_id;
    node->obj_id = (s16)gWorkMem_0153;
    Archive_Step_0033(node);
    node->obj_id = saved_obj_id;

    item_id = (s16)gWorkMem_0153;
    if (item_id >= 0x2132) {
        if (item_id == 0x2171) {
            /* TODO: overlay segment 0x0F callback dispatch for item 0x2171. */
            node->obj_id = (s16)gWorkMem_0153;
        } else {
            node->obj_id = item_id;
        }
    } else if (item_id >= 0x20DC) {
        if (item_id == 0x2131) {
            /* TODO: overlay segment 0x0F callback dispatch for item 0x2131. */
            node->obj_id = (s16)gWorkMem_0153;
        } else {
            node->obj_id = item_id;
        }
    } else if ((u32)(item_id - 0x20B6) < 0x26U) {
        /* TODO: overlay segment 0x0F jump-table callback dispatch for items 0x20B6..0x20DB. */
        node->obj_id = (s16)gWorkMem_0153;
    } else {
        node->obj_id = (s16)gWorkMem_0153;
    }

    /* TODO: game_api.h declares Archive_Step_0034 param 0 as s32 instead of void * (node). */
    Archive_Step_0034(0);
    node->obj_id = saved_obj_id;

    if ((actor != NULL) && (actor->sub.ctrl_flags & 0x20000000U)) {
        GfxModel_ResetModeAndCheckComplete(actor);
    }
    return 0;
}
