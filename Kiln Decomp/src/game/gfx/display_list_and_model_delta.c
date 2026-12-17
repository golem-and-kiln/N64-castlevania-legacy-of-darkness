/* Display-list limb visibility, model animation delta, and movement state transitions. */
#include "game_api.h"
#include "gfx/display_list_and_model_delta.h"

#define GFX_DELTA_DEG_10 (65536.0 / 36.0)
#define GFX_DELTA_DEG_30 (65536.0 / 12.0)

static CvlDeltaObject *sActiveDeltaObj = NULL;

static void *GfxModel_Int32ToPtr(s32 word_addr) {
    void *ptr = NULL;

    memcpy(&ptr, &word_addr, sizeof(ptr));
    return ptr;
}

static CvlDeltaGameState *GfxModel_GetGameStateView(void) {
    void *raw = &gGameState;
    CvlDeltaGameState *gs = raw;
    return gs;
}

static void GfxModel_PushStateSlot(CvlDeltaObject *obj, s16 state_id) {
    void *raw_fn = CoreObj_Leaf_0044;
    GfxModelPushStateFn push_fn = raw_fn;
    push_fn(obj->state_slots, &obj->state_depth, state_id);
}

static void GfxModel_AdvanceAndDispatch(CvlDeltaObject *obj, const void *table_raw) {
    const GfxModelDeltaHandler *table = table_raw;
    CvlDeltaStateSlot *slot = &obj->state_slots[obj->state_depth];

    slot->step++;
    sActiveDeltaObj = obj;
    table[slot->handler](obj);
}

static s16 GfxModel_ReadU32TableS16(const void *table_raw, s16 index) {
    const u32 *table = table_raw;
    return (s16)table[index];
}

static u16 GfxModel_ReadU16Table(const void *table_raw, s16 index) {
    const u16 *table = table_raw;
    return table[index];
}

static s32 GfxModel_ReadS32(const void *ptr_raw) {
    const s32 *ptr = ptr_raw;
    return *ptr;
}

static void GfxModel_WriteS32(void *ptr_raw, s32 val) {
    s32 *ptr = ptr_raw;
    *ptr = val;
}

static u16 GfxModel_ReadU16(const void *ptr_raw) {
    const u16 *ptr = ptr_raw;
    return *ptr;
}

static s16 GfxModel_ReadS16(const void *ptr_raw) {
    const s16 *ptr = ptr_raw;
    return *ptr;
}

static f32 GfxModel_ReadF32(const void *ptr_raw) {
    const f32 *ptr = ptr_raw;
    return *ptr;
}

static f32 GfxModel_SqrtF(f32 value) {
    void *raw_fn = __osSdkHelper_118;
    GfxModelSqrtFn sqrt_fn = raw_fn;
    return sqrt_fn(value);
}

static void GfxModel_ApplyTurnDelta(
    CvlDeltaObject *obj,
    const void *table_flag_set,
    const void *table_flag_clear,
    f64 yaw_blend,
    f64 speed_offset,
    s32 use_raw_speed,
    s32 scale_by_speed
) {
    CvlDeltaFigure *fig = obj->figure;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaActorBody *body = &actor->body;
    s16 char_idx = GfxModel_ReadS16(&gWorkMem_0436);
    s16 angle_diff = (s16)(body->target_yaw - fig->rot.y);
    void *turn_fn_raw = GfxModel_Math_0027;
    GfxModelTurnStepFn turn_fn = turn_fn_raw;

    if ((actor->flags & 0x10000U) != 0U) {
        body->anim_id = GfxModel_ReadU32TableS16(table_flag_set, char_idx);
    } else {
        angle_diff = (s16)(angle_diff + 0x8000);
        body->anim_id = GfxModel_ReadU32TableS16(table_flag_clear, char_idx);
    }

    body->yaw = (s16)((f64)fig->rot.y + ((f64)angle_diff * yaw_blend));
    body->vel_y = 0.0f;

    if (use_raw_speed) {
        f32 speed = body->move_speed;
        body->vel_x = body->move_dir_x * speed;
        body->vel_z = body->move_dir_z * speed;
    } else if (scale_by_speed) {
        f64 speed = (f64)body->move_speed + speed_offset;
        body->vel_x = (f32)((f64)body->move_dir_x * speed);
        body->vel_z = (f32)((f64)body->move_dir_z * speed);
    } else {
        body->vel_x = (f32)((f64)body->move_dir_x * speed_offset);
        body->vel_z = (f32)((f64)body->move_dir_z * speed_offset);
    }

    turn_fn(obj, NULL, 1);
    GfxModel_PushStateSlot(obj, 0xC);
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0125);
}

void GfxModel_Leaf_0054(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();

    GfxModel_WriteS32(&gWorkMem_0146, 1);
    GfxModel_WriteS32(&gWorkMem_0147, (s32)(u32)(gs->frame_dt * 1.2f));
    actor->flags |= 0x4000U;
    actor->body.anim_id = GfxModel_ReadU32TableS16(&gStaticData_0101, gs->char_index_2876);
    GfxModel_PushStateSlot(obj, 0xE);
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0104);
}

void GfxModel_Leaf_0055(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    s16 char_idx = GfxModel_ReadS16(&gWorkMem_0436);

    actor->body.anim_id = GfxModel_ReadU32TableS16(&gStaticData_0102, char_idx);
    GfxModel_PushStateSlot(obj, 0xE);
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0104);
}

void GfxModel_Leaf_0056(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();

    GfxModel_WriteS32(&gWorkMem_0146, (s32)(u32)(gs->frame_dt * 100.0f));
    actor->body.anim_id = GfxModel_ReadU32TableS16(&gStaticData_0103, gs->char_index_2876);
    GfxModel_PushStateSlot(obj, 0xE);
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0104);
}

void GfxModel_Math_0057(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaFigure *fig = obj->figure;
    CvlDeltaActorBody *body = &actor->body;
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();
    void *anim_fn_raw = GfxModel_Math_0008;
    GfxModelAnimStepFn anim_fn = anim_fn_raw;
    s32 countdown = GfxModel_ReadS32(&gWorkMem_0146);
    s32 prev_action;
    s32 frame_counter;
    u32 half_dur;
    f32 t;

    if (countdown != 0) {
        countdown--;
        GfxModel_WriteS32(&gWorkMem_0146, countdown);
        if (countdown == 0) {
            Archive_Leaf_0011(-0x8000, (s32)GfxModel_ReadU16(&gWorkMem_0148), 0, 0, 0);
        }
    } else if (Archive_Leaf_0012() == 0) {
        GfxModel_PushStateSlot(obj, 0xF);
        GfxModel_AdvanceAndDispatch(obj, &gStaticData_0104);
        return;
    }

    prev_action = GfxModel_ReadS32(&gWorkMem_0145);
    if (prev_action != 0) {
        s16 action_state = body->action_state;
        if (prev_action != action_state) {
            s16 char_idx = GfxModel_ReadS16(&gWorkMem_0436);
            s32 work_460 = GfxModel_ReadS32(&gWorkMem_0460);

            if (action_state == 6) {
                body->anim_id = GfxModel_ReadU32TableS16(&gStaticData_0100, char_idx);
                GfxModel_WriteS32(&gWorkMem_0149, 0);
                GfxRender_Leaf_0045(obj, NULL);
                Archive_Math_0176(0x25B, GfxModel_Int32ToPtr(work_460 + 0x50));
            } else if (action_state == 7) {
                body->anim_id = GfxModel_ReadU32TableS16(&gStaticData_0100, gs->char_index_2876);
                GfxModel_WriteS32(&gWorkMem_0149, 0);
                Archive_Math_0176(0x246, GfxModel_Int32ToPtr(gs->player_fig_addr + 0x50));
                Archive_Math_0176(0x2CB, GfxModel_Int32ToPtr(work_460 + 0x50));
            } else if (action_state == 0xA) {
                if ((actor->flags & 0x4000U) != 0U) {
                    if ((body->status_flags & 0x80U) != 0U) {
                        body->anim_id = GfxModel_ReadU32TableS16(&gStaticData_0098, char_idx);
                    } else {
                        body->anim_id = GfxModel_ReadU32TableS16(&gStaticData_0099, char_idx);
                    }
                } else {
                    body->anim_id = GfxModel_ReadU32TableS16(&gStaticData_0102, char_idx);
                }
                Archive_Math_0176(0x231, GfxModel_Int32ToPtr(work_460 + 0x50));
            }
        }
    }

    GfxModel_WriteS32(&gWorkMem_0145, body->action_state);
    anim_fn(body->anim_state, fig, &gStaticData_0056, body->anim_id, GfxModel_ReadF32(&gWorkMem_0394));
    GfxModel_Step_0023(obj);

    if (body->action_state == 0xB) {
        if (body->sub_state == 1) {
            GfxModel_WriteS32(&gWorkMem_0146, 1);
        } else if (body->sub_state == 0xF0) {
            GfxModel_Leaf_0060(obj);
        }
    }

    GfxModel_Math_0033(obj);
    body->vel_x = (f32)((f64)body->vel_x * 0.92);
    body->vel_z = (f32)((f64)body->vel_z * 0.92);

    frame_counter = GfxModel_ReadS32(&gWorkMem_0149) + 1;
    GfxModel_WriteS32(&gWorkMem_0149, frame_counter);
    half_dur = (u32)(GfxModel_ReadF32(&kFloatConst_0276) * 0.5f);
    t = (f32)frame_counter / (f32)half_dur;
    if ((f64)t > 1.0) {
        t = 1.0f;
    }

    if (body->action_state == 6) {
        f32 pos_y = (f32)((f64)body->ground_y - ((f64)body->body_height * 0.6));
        body->pos_y = pos_y;
        fig->pos.y = pos_y;
        body->vel_y = 0.0f;
        body->vel_x = (f32)((f64)body->vel_x * 0.85);
        body->vel_z = (f32)((f64)body->vel_z * 0.85);
        GfxRender_Leaf_0047(obj, 0, 0, NULL);
    }
    if (body->action_state == 7) {
        f64 blend = (0.2 * (1.0 - (f64)t)) + (0.6 * (f64)t);
        f32 pos_y = (f32)((f64)body->ground_y - ((f64)body->body_height * blend));
        body->pos_y = pos_y;
        fig->pos.y = pos_y;
        body->vel_y = 0.0f;
        body->vel_x = (f32)((f64)body->vel_x * 0.8);
        body->vel_z = (f32)((f64)body->vel_z * 0.8);
        GfxRender_Leaf_0047(obj, 0xFF, (s32)0xA07070FFU, NULL);
    }
}

void GfxModel_Step_0058(s32 unused) {
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();
    (void)unused;

    gs->global_flags_28C4 = 0;
    gs->state_287A = 0x2710;
    gs->state_2904 = 0;
    Archive_Step_0184(0xA);
    CoreObj_Leaf_0002(0xB);
}

s32 GfxModel_Leaf_0059(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaActorBody *body = &actor->body;
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();
    u32 flags;

    if (obj->state_slots[0].handler == 2) {
        return 0;
    }

    if ((actor->flags & 0x40000000U) == 0U) {
        f64 dt = gs->frame_dt;
        f32 step_scale = (f32)((((f64)body->gravity * 0.1) * dt) * (1.0 - dt));
        f32 root_a = GfxModel_SqrtF((f32)(26.0 / (f64)step_scale));
        u32 thresh_a = (u32)(root_a * gs->frame_dt);
        f32 root_b;
        u32 thresh_b;

        if (body->vel_y < ((f32)thresh_a * body->gravity)) {
            Archive_Step_0184((s32)GfxModel_ReadU16Table(&gStaticData_0105, gs->char_index_2876));
        }

        root_b = GfxModel_SqrtF((f32)(40.0 / (f64)step_scale));
        thresh_b = (u32)(root_b * gs->frame_dt);
        if (body->vel_y < ((f32)thresh_b * body->gravity)) {
            actor->flags |= 0x80000000U;
            body->action_state = 9;
            return (s32)(actor->flags & 0x80000000U);
        }
    }

    if (((body->status_flags & 0x10U) != 0U) && (body->action_state != 8)) {
        return 0;
    }

    actor->flags |= (u32)gs->global_flags_28C4 & 0x80000000U;
    flags = actor->flags;
    if (((flags & 0x04000000U) != 0U) && ((flags & 0x3C000U) == 0U)) {
        if (gs->state_2860 == 0) {
            s16 masked = gs->state_28CA & 0x7FFF;
            if (masked == 0x17) {
                if ((gs->state_28CA & 0x8000) != 0) {
                    gs->state_28CA = masked;
                } else {
                    actor->flags = flags | 0x80000000U;
                    body->action_state = 0xB;
                }
            }
        }
        gs->state_28CA &= (s16)0x8000;
        gs->state_28CA |= gs->state_2860;
        flags = actor->flags;
    }

    return (s32)(flags & 0x80000000U);
}

void GfxModel_Leaf_0060(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaFigure *root = obj->figure;
    CvlDeltaFigure *child1 = root->first_child;
    CvlDeltaFigure *child2 = child1->first_child;
    CvlDeltaFigure *child3 = child2->first_child;
    CvlDeltaFigure *sib2 = child2->next_sibling;
    CvlDeltaFigure *sib3 = child3->next_sibling;
    CvlDeltaFigure *sib2_next = sib2->next_sibling;
    CvlDeltaFigure *sib2_child = sib2->first_child;
    CvlDeltaFigure *sib3_next = sib3->next_sibling;
    CvlDeltaFigure *sib3_child = sib3->first_child;
    CvlDeltaFigure *sib2_next_child = sib2_next->first_child;
    CvlDeltaFigure *sib3_next_child = sib3_next->first_child;
    CvlDeltaFigure *sib3_child_child = sib3_child->first_child;
    CvlDeltaFigure *sib3_next_grandchild = sib3_next_child->first_child;
    s16 mode = GfxModel_ReadS16(&gWorkMem_0435);
    s16 sub_mode = GfxModel_ReadS16(&gWorkMem_0437);

    switch (mode) {
    case GFX_DELTA_LIMB_MODE_0:
        if (sub_mode != 0) {
            root->limb_flag_b = 0;
        } else {
            child1->limb_flag_b = 1;
            child1->limb_flag_a = 1;
            sib3_child_child->limb_flag_a = 1;
            sib3_child_child->limb_flag_b = 1;
            sib3_next_grandchild->limb_flag_a = 1;
            sib3_next_grandchild->limb_flag_b = 1;
        }
        child2->limb_flag_b = 1;
        child2->limb_flag_a = 1;
        sib3->limb_flag_a = 1;
        sib3->limb_flag_b = 1;
        sib3_next->limb_flag_a = 1;
        sib3_next->limb_flag_b = 1;
        break;

    case GFX_DELTA_LIMB_MODE_1:
        if (sub_mode == 0) {
            root->limb_flag_b = 1;
        }
        child2->limb_flag_b = 1;
        child2->limb_flag_a = 1;
        if (sub_mode != 0) {
            sib3->limb_flag_b = 1;
            sib3->limb_flag_a = 1;
        }
        break;

    case GFX_DELTA_LIMB_MODE_2:
        if (sub_mode == 0) {
            child1->limb_flag_b = 1;
            child1->limb_flag_a = 1;
            child2->limb_flag_a = 1;
            child2->limb_flag_b = 1;
            sib3_child_child->limb_flag_a = 1;
            sib3_child_child->limb_flag_b = 1;
            break;
        }
        child2->limb_flag_b = 1;
        child2->limb_flag_a = 1;
        child3->limb_flag_a = 1;
        child3->limb_flag_b = 1;
        sib3->limb_flag_a = 1;
        sib3->limb_flag_b = 1;
        sib2->limb_flag_a = 1;
        sib2->limb_flag_b = 1;
        sib2_child->limb_flag_a = 1;
        sib2_child->limb_flag_b = 1;
        sib2_next->limb_flag_a = 1;
        sib2_next->limb_flag_b = 1;
        sib2_next_child->limb_flag_b = 1;
        sib2_next_child->limb_flag_a = sib2_next_child->limb_flag_b;
        break;

    case GFX_DELTA_LIMB_MODE_3:
    default:
        break;
    }
}

void GfxModel_Leaf_0061(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;
    CvlDeltaActorBody *body = &actor->body;
    CvlDeltaGameState *gs = GfxModel_GetGameStateView();

    obj->state_depth++;
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0125);
    obj->state_depth--;

    if ((actor->flags & 0x3C000U) == 0U) {
        body->sub_action = 0;
        body->status_flags = 0;
        actor->flags |= 0x20000000U;
        body->timer_ee = (s16)(u32)(gs->frame_dt * 0.8f);
        if ((actor->flags & 0x800U) == 0U) {
            body->vel_z = 0.0f;
            body->vel_y = 0.0f;
            body->vel_x = 0.0f;
        }
        GfxModel_PushStateSlot(obj, 1);
    }

    if ((gs->global_flags_28C4 & (s32)0x80000000U) != 0) {
        gs->state_2BD0 = 0;
        gs->state_2BC8 = 0;
    }
}

void GfxModel_Leaf_0062(void *node) {
    CvlDeltaObject *obj = node;
    CvlDeltaActor *actor = obj->actor;

    actor->body.status_flags |= 0x20U;
    GfxModel_PushStateSlot(obj, 1);
    GfxModel_AdvanceAndDispatch(obj, &gStaticData_0125);
}

static s32 GfxModel_DispatchSubstate(CvlDeltaObject *obj) {
    static const s16 kCaseToNextState[15] = {
        0, 0x2, 0x3, 0x4, 0x5, 0x6, 0xF, 0x13,
        0x7, 0x8, 0x9, 0xA, 0x13, 0, 0xB
    };
    CvlDeltaActor *actor;
    CvlDeltaActorBody *body;
    void *pitch_fn_raw = CoreObj_Math_0111;
    GfxModelPitchFn pitch_fn = pitch_fn_raw;

    if (obj == NULL) {
        return 0;
    }

    actor = obj->actor;
    body = &actor->body;
    body->status_flags &= (u16)~0x4000U;

    while (1) {
        s16 sub = body->sub_action;

        if ((sub >= 1) && (sub <= 14) && (sub != 13)) {
            GfxModel_PushStateSlot(obj, kCaseToNextState[sub]);
            GfxModel_AdvanceAndDispatch(obj, &gStaticData_0125);
            return 0;
        }

        if ((actor->flags & 0x4000U) != 0U) {
            body->sub_action = 0xE;
        } else if ((actor->flags & 0x20000U) != 0U) {
            body->sub_action = 0xC;
        } else if ((GfxModel_ReadS32(&gWorkMem_0124) & 0x10) == 0) {
            body->sub_action = 0xA;
        } else {
            f32 horiz_sq = (body->move_dir_z * body->move_dir_z) + (body->move_dir_x * body->move_dir_x);
            f32 horiz_speed = GfxModel_SqrtF(horiz_sq);
            s16 pitch = pitch_fn(body->move_dir_y, horiz_speed);
            f64 speed = body->move_speed;

            if (speed < 0.25) {
                if ((actor->flags & 0x8U) != 0U) {
                    body->sub_action = 5;
                } else {
                    body->sub_action = 1;
                }
            } else if (speed < 0.75) {
                if ((actor->flags & 0x8U) != 0U) {
                    body->sub_action = 6;
                } else if ((body->status_flags & 0x800U) != 0U) {
                    body->sub_action = 9;
                } else if ((body->status_flags & 0x200U) != 0U) {
                    body->sub_action = 4;
                } else {
                    body->sub_action = 2;
                }
            } else if ((body->status_flags & 0x800U) != 0U) {
                if ((f64)pitch < -GFX_DELTA_DEG_30) {
                    body->sub_action = 9;
                } else {
                    body->sub_action = 0xA;
                }
            } else if ((body->status_flags & 0x200U) != 0U) {
                if ((f64)pitch < -GFX_DELTA_DEG_10) {
                    body->sub_action = 9;
                } else {
                    body->sub_action = 0xA;
                }
            } else if ((f64)pitch < -GFX_DELTA_DEG_10) {
                body->sub_action = 9;
            } else if (((f64)pitch < GFX_DELTA_DEG_10) && ((actor->flags & 0x8U) == 0U)) {
                body->sub_action = 2;
            } else {
                body->sub_action = 0xA;
            }
        }
    }
}

s32 GfxModel_Leaf_0063(void) {
    return GfxModel_DispatchSubstate(sActiveDeltaObj);
}

void GfxModel_Math_0064(void *node) {
    GfxModel_ApplyTurnDelta(node, &gStaticData_0106, &gStaticData_0106, 0.2, 0.0, 1, 0);
}

void GfxModel_Math_0065(void *node) {
    GfxModel_ApplyTurnDelta(node, &gStaticData_0107, &gStaticData_0108, 0.3, -0.25, 0, 1);
}

void GfxModel_Math_0066(void *node) {
    GfxModel_ApplyTurnDelta(node, &gStaticData_0109, &gStaticData_0110, 0.4, -0.25, 0, 1);
}

void GfxModel_Math_0067(void *node) {
    GfxModel_ApplyTurnDelta(node, &gStaticData_0115, &gStaticData_0115, 0.2, 0.0, 1, 0);
}

void GfxModel_Math_0068(void *node) {
    GfxModel_ApplyTurnDelta(node, &gStaticData_0116, &gStaticData_0117, 0.2, 0.25, 0, 0);
}
