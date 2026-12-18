/* Character physics integration, collision resolution, slope sliding, and state dispatch. */
#include "game_api.h"
static void *gfx_word_plus_50(u32 word_addr) {
    u8 *base = NULL;

    memcpy(&base, &word_addr, sizeof(base));
    return base + 0x50;
}

#include "gfx/display_list_and_model_beta.h"

static f32 fall_speed_threshold(CvlSqrtFn sqrt_fn, f64 height, f64 fall_denom, f32 gravity) {
    u32 ticks = (u32)(sqrt_fn((f32)(height / fall_denom)) * kFloatConst_0276);

    return (f32)ticks * gravity;
}

static void dispatch_actor_state(CvlBetaActor *actor, CvlActorStepFn *table) {
    CvlActorStateSlot *slot = &actor->state_stack[actor->state_depth];

    slot->step++;
    table[slot->mode](actor);
}

static void enter_actor_substate(CvlBetaActor *actor, CvlActorStepFn *table, s16 state_id) {
    void *push_state_raw = CoreObj_Leaf_0044;
    CvlPushStateFn push_state_fn = push_state_raw;

    push_state_fn(actor->state_stack, &actor->state_depth, state_id);
    dispatch_actor_state(actor, table);
}

void GfxModel_Math_0031(void *actor_ptr, void *prev_pos_ptr, void *vel_ptr, void *next_pos_ptr) {
    CvlBetaActor *actor = actor_ptr;
    Vec3f *prev_pos = prev_pos_ptr;
    Vec3f *next_pos = next_pos_ptr;
    CvlPhysicsObj *phys = actor->phys;
    CvlPhysicsState *state = &phys->state;
    void *probe_raw = &gWorkMem_0135;
    CvlCeilingProbeState *ceil_probe = probe_raw;
    void *ground_raw = &gWorkMem_0124;
    CvlGroundProbeState *ground_probe = ground_raw;
    void *ceil_fn_raw = GfxRender_Math_0091;
    CvlCeilProbeFn ceil_probe_fn = ceil_fn_raw;
    f32 penetration;
    f32 plane_eval;

    (void)vel_ptr;
    ceil_probe_fn(next_pos, &gWorkMem_0135, prev_pos);
    state->flags_00 &= ~0x40000000U;

    if ((ceil_probe->flags & 0x8000U) == 0U) {
        return;
    }

    if ((ground_probe->flags & 0x10U) != 0U) {
        if (ceil_probe->hit_height < state->step_height) {
            ceil_probe->flags |= 0x10U;
            state->flags_00 |= 0x40000000U;
            *next_pos = *prev_pos;
            return;
        }
        if (ceil_probe->hit_height < state->radius_or_height) {
            ceil_probe->flags |= 0x10U;
            state->flags_00 |= 0x40000000U;
        }
        return;
    }

    penetration = ((ceil_probe->normal.x * next_pos->x + ceil_probe->normal.y * next_pos->y +
                    ceil_probe->normal.z * next_pos->z + ceil_probe->plane_dist) /
                   ceil_probe->normal.y) +
                  state->radius_or_height;
    if ((f64)penetration > 0.0) {
        ceil_probe->flags |= 0x10U;
        next_pos->y -= penetration;
    }

    plane_eval = ground_probe->secondary_hit.normal.x * next_pos->x +
                 ground_probe->secondary_hit.normal.y * next_pos->y +
                 ground_probe->secondary_hit.normal.z * next_pos->z +
                 ground_probe->secondary_hit.plane_dist;
    if ((f64)plane_eval < 0.0) {
        *next_pos = *prev_pos;
    }
}

void GfxModel_Math_0032(void *actor_ptr) {
    CvlBetaActor *actor = actor_ptr;
    CvlPhysicsObj *phys = actor->phys;
    CvlModelDisplayState *model = actor->model;
    CvlPlatformMotion *platform = phys->platform;
    CvlPhysicsState *state = &phys->state;
    void *ground_raw = &gWorkMem_0124;
    CvlGroundProbeState *ground_probe = ground_raw;
    void *platform_ctx_raw = &gWorkMem_0115;
    CvlModelDisplayState *platform_ctx = platform_ctx_raw;
    void *cam_ctx_raw = &gWorkMem_0110;
    CvlCameraSlopeContext *cam_ctx = cam_ctx_raw;
    void *gs_raw = &gGameState;
    CvlGameStateOverlayView *gs = gs_raw;
    void *sqrt_raw = __osSdkHelper_118;
    CvlSqrtFn sqrt_fn = sqrt_raw;
    void *atan2_raw = CoreObj_Math_0111;
    CvlAtan2Fn atan2_fn = atan2_raw;
    void *step28_raw = GfxModel_Math_0028;
    CvlCollisionStepFn step28_fn = step28_raw;
    void *plat_fn_raw = WorldGen_Leaf_0156;
    CvlPlatformQueryFn plat_query_fn = plat_fn_raw;
    void *plat_ptr_raw = &gWorkMem_0140;
    void **plat_ptr_slot = plat_ptr_raw;
    Vec3f prev_pos;
    Vec3f vel;
    Vec3f next_pos;
    Vec3f step_disp;
    CvlSurfaceHit *hit;
    f32 slope_vy;
    f32 slide_scale;
    f32 horiz_speed;
    f64 fall_denom;
    f32 thresh_v_18;
    f32 thresh_v_40;
    u32 count_val;
    s16 angle_diff;
    s16 abs_diff;
    s16 clamped_diff;
    f32 damp;
    u32 half_rate;
    u32 three_quarter_rate;
    u8 actor_mode;
    f32 thresh_spd;
    f32 air_scale;

    prev_pos = state->pos;
    vel.x = state->vel.x + state->impulse.x;
    vel.y = state->vel.y + state->impulse.y;
    vel.z = state->vel.z + state->impulse.z;
    state->impulse.x = 0.0f;
    state->impulse.y = 0.0f;
    state->impulse.z = 0.0f;

    if ((ground_probe->flags & 1U) != 0U) {
        CoreObj_Leaf_0010(&gWorkMem_0115, 0xB8U);
        platform_ctx->pos = state->pos;
        plat_query_fn(*plat_ptr_slot, &gWorkMem_0115);
        vel.x += platform_ctx->pos.x - state->pos.x;
        vel.y += platform_ctx->pos.y - state->pos.y;
        vel.z += platform_ctx->pos.z - state->pos.z;
        model->rot.x += platform_ctx->rot.x;
        model->rot.y += platform_ctx->rot.y;
        model->rot.z += platform_ctx->rot.z;
    }

    if ((state->flags_04 & 0x01000000U) == 0U) {
        vel.x += platform->vel.x;
        vel.y += platform->vel.y;
        vel.z += platform->vel.z;
    }

    step_disp.x = 0.0f;
    step_disp.y = 0.0f;
    step_disp.z = 0.0f;
    next_pos.x = vel.x + prev_pos.x;
    next_pos.y = vel.y + prev_pos.y;
    next_pos.z = vel.z + prev_pos.z;

    step28_fn(actor, &prev_pos, &vel, &next_pos, &vel, &step_disp);
    GfxModel_Math_0030(actor, &prev_pos, &vel, &next_pos, &vel, &step_disp);
    GfxModel_Math_0029(actor, &prev_pos, &vel, &next_pos, &vel, &step_disp);
    GfxModel_Math_0031(actor, &prev_pos, &vel, &next_pos);

    state->pos = next_pos;
    state->flags_04 &= ~0x02000000U;

    if ((ground_probe->flags & 0x10U) != 0U) {
        if (gStaticData_0084 != 0) {
            gStaticData_0084 = 0;
            fall_denom = (f64)(f32)((f64)state->gravity * (f64)gStaticData_0645 * (f64)kFloatConst_0276 *
                                    (1.0 - (f64)kFloatConst_0276));
            if (!(fall_speed_threshold(sqrt_fn, 3.0, fall_denom, state->gravity) < state->vel.y)) {
                thresh_v_18 = fall_speed_threshold(sqrt_fn, 18.0, fall_denom, state->gravity);
                if (thresh_v_18 < state->vel.y || (phys->flags & 0x20000000U) != 0U) {
                    state->flags_04 |= 0x02000000U;
                } else {
                    thresh_v_40 = fall_speed_threshold(sqrt_fn, 40.0, fall_denom, state->gravity);
                    state->fall_damage =
                        (s32)((f64)((state->vel.y - thresh_v_18) / (thresh_v_40 - thresh_v_18)) *
                              (f64)gStaticData_0646);
                    if (!(fall_speed_threshold(sqrt_fn, 24.0, fall_denom, state->gravity) < state->vel.y)) {
                        if (fall_speed_threshold(sqrt_fn, 40.0, fall_denom, state->gravity) < state->vel.y) {
                            phys->flags |= 0x20000U;
                            state->move_flags_0A |= 0x10U;
                        } else {
                            phys->flags |= 0x80000000U;
                            state->landing_state = 0xA;
                            state->fall_damage = 0x2710;
                        }
                    }
                    state->flags_04 |= 0x02000000U;
                    Archive_Math_0176(0x212U, gfx_word_plus_50(gWorkMem_0460));
                }
            }
            if ((phys->flags & 0x2000U) != 0U ||
                state->vel.y < fall_speed_threshold(sqrt_fn, 1.0, fall_denom, state->gravity)) {
                GfxRender_Step_0055();
            }
        }

        if ((ground_probe->flags & 8U) != 0U) {
            hit = &ground_probe->primary_hit;
        } else if ((ground_probe->flags & 4U) != 0U) {
            hit = &ground_probe->secondary_hit;
        } else {
            hit = NULL;
        }

        if (hit == NULL || ((*hit->poly & 0xFFU) == 0x25U)) {
            slope_vy = 0.0f;
        } else {
            f64 ny = (f64)hit->normal.y;
            if ((f64)gStaticData_0647 < ny) {
                slope_vy = 0.0f;
            } else if ((f64)gStaticData_0648 < ny) {
                slope_vy = (f32)((f64)state->gravity * 4.0);
            } else if ((f64)gStaticData_0649 < ny) {
                slope_vy = (f32)((f64)state->gravity * 8.0);
            } else {
                slope_vy = (f32)((f64)state->gravity * 10.0);
            }
        }

        if (state->vel.y < slope_vy) {
            state->vel.y = slope_vy;
        }

        if (slope_vy != 0.0f) {
            state->flags_00 |= 0x02000000U;
            if ((state->flags_00 & 0x04000000U) == 0U) {
                state->slope_timer++;
                if ((u32)(kFloatConst_0276 * 0.25f) < (u32)state->slope_timer) {
                    state->flags_00 |= 0x04000000U;
                }
            }
            if (*hit->poly == 0x1FU) {
                state->flags_00 |= 0x04000000U;
            }
            if ((state->flags_00 & 0x04000000U) != 0U) {
                state->slope_timer++;
                half_rate = (u32)(kFloatConst_0276 * 0.5f);
                if ((u32)state->slope_timer < half_rate) {
                    state->slope_timer = (s16)half_rate;
                } else {
                    three_quarter_rate = (u32)(kFloatConst_0276 * 0.75f);
                    if (three_quarter_rate < (u32)state->slope_timer) {
                        state->slope_timer = (s16)three_quarter_rate;
                    }
                }
            }

            slide_scale = hit->normal.y * state->gravity;
            state->vel.x -= hit->normal.x * slide_scale;
            state->vel.y += hit->normal.y * slide_scale;
            state->vel.z -= hit->normal.z * slide_scale;

            angle_diff = (s16)(cam_ctx->yaw - atan2_fn(-state->vel.z, state->vel.x));
            if ((f64)angle_diff < (f64)gStaticData_0650 || (f64)gStaticData_0651 < (f64)angle_diff) {
                abs_diff = (angle_diff < 0) ? (s16)(-angle_diff) : angle_diff;
                clamped_diff = (s16)((f64)abs_diff - (f64)gStaticData_0652);
                damp = (f32)(1.0 - ((f64)(f32)((f64)(f32)clamped_diff / (f64)gStaticData_0653) *
                                    (f64)gStaticData_0654 * (f64)cam_ctx->frame_scale));
                state->vel.x *= damp;
                state->vel.y *= damp;
                state->vel.z *= damp;
            }

            air_scale = (f32)((f64)state->gravity * (f64)gStaticData_0655 * (f64)kFloatConst_0276 *
                              (1.0 - (f64)kFloatConst_0276));
            if ((gWorkMem_0142 & 0xFFU) == 0x21U) {
                count_val = (u32)(sqrt_fn((f32)((f64)gStaticData_0656 / (f64)air_scale)) *
                                  gs->frame_scale);
                if (state->vel.y < ((f32)count_val * state->gravity)) {
                    s16 prev_cnt = gStaticData_0085;
                    gStaticData_0085 = prev_cnt + 1;
                    if (prev_cnt == 0) {
                        Archive_Math_0176(0x1C1U, gfx_word_plus_50((u32)gs->archive_base));
                    }
                }
            }
        } else {
            state->flags_00 &= ~0x02000000U;
            if (state->slope_timer != 0) {
                state->slope_timer--;
                if (actor->state_stack[0].mode == 0xA) {
                    state->slope_timer = 0;
                }
                if (state->slope_timer != 0) {
                    if (hit != NULL) {
                        f32 drag = GfxRender_Math_0109((s16)(*hit->poly));
                        state->vel.x *= drag;
                        state->vel.z *= drag;
                    }
                    horiz_speed = sqrt_fn(state->vel.x * state->vel.x +
                                          state->vel.z * state->vel.z);
                    state->horiz_speed = horiz_speed;
                    thresh_spd = (f32)((f64)gStaticData_0657 / (f64)kFloatConst_0276);
                    if (thresh_spd < horiz_speed) {
                        state->slope_timer++;
                    }
                    if ((u32)state->slope_timer < (u32)(kFloatConst_0276 * 0.5f)) {
                        state->flags_00 &= ~0x04000000U;
                    }
                } else {
                    state->flags_00 &= ~0x04000000U;
                    actor_mode = actor->state_stack[0].mode;
                    if (actor_mode == 1U || actor_mode == 9U || actor_mode == 0xBU) {
                        state->vel.z = 0.0f;
                        state->vel.x = 0.0f;
                    }
                }
            } else {
                state->flags_00 &= ~0x04000000U;
            }
            if (gStaticData_0085 != 0) {
                gStaticData_0085 = 0;
                Archive_Math_0176(0x81C1U, gfx_word_plus_50(gWorkMem_0460));
            }
        }
    } else {
        gStaticData_0084 += 1;
        state->vel.y += state->gravity;
        if ((ground_probe->flags & 0x800U) == 0U ||
            (f64)ground_probe->secondary_hit.height_delta < -1.0 ||
            ((*ground_probe->secondary_hit.poly & 0xFFU) != 0x21U)) {
            if (gStaticData_0085 != 0) {
                gStaticData_0085 = 0;
                Archive_Math_0176(0x81C1U, gfx_word_plus_50(gWorkMem_0460));
            }
        }
    }

    state->horiz_speed = sqrt_fn(state->vel.x * state->vel.x + state->vel.z * state->vel.z);
    if ((f64)gStaticData_0658 < (f64)state->vel.x && (f64)state->vel.x < (f64)gStaticData_0659) {
        state->vel.x = 0.0f;
    }
    if ((f64)gStaticData_0658 < (f64)state->vel.y && (f64)state->vel.y < (f64)gStaticData_0660) {
        state->vel.y = 0.0f;
    }
    if ((f64)gStaticData_0658 < (f64)state->vel.z && (f64)state->vel.z < (f64)gStaticData_0660) {
        state->vel.z = 0.0f;
    }

    state->step_offset.x += step_disp.x;
    state->step_offset.y += step_disp.y;
    state->step_offset.z += step_disp.z;
}

void GfxModel_Math_0033(void *actor_ptr) {
    CvlBetaActor *actor = actor_ptr;
    CvlModelDisplayState *model = actor->model;
    CvlPhysicsObj *phys = actor->phys;
    CvlPhysicsState *state = &phys->state;
    void *scale_table_raw = &gStaticData_0086;
    f32 *scale_table = scale_table_raw;
    f32 scale;

    GfxModel_Math_0032(actor);

    if ((f64)state->step_offset.x > -1.0 && (f64)state->step_offset.x < 1.0) {
        state->step_offset.x = 0.0f;
    }
    if ((f64)state->step_offset.y > -1.0 && (f64)state->step_offset.y < 1.0) {
        state->step_offset.y = 0.0f;
    }
    if ((f64)state->step_offset.z > -1.0 && (f64)state->step_offset.z < 1.0) {
        state->step_offset.z = 0.0f;
    }

    if ((phys->flags & 0x700U) != 0U) {
        scale = scale_table[gWorkMem_0436];
    } else {
        scale = gStaticData_0661;
    }

    state->step_offset.x *= scale;
    state->step_offset.y *= scale;
    state->step_offset.z *= scale;
    model->pos.x = state->step_offset.x + state->pos.x;
    model->pos.y = state->step_offset.y + state->pos.y;
    model->pos.z = state->step_offset.z + state->pos.z;
}

void GfxModel_Math_0034(void *actor_ptr, s32 action_arg) {
    CvlBetaActor *actor = actor_ptr;
    CvlPhysicsObj *phys = actor->phys;
    CvlPhysicsState *state = &phys->state;
    u32 flags_00 = state->flags_00 & 0xDFFFFFFFU;
    void *state_tbl_a_slot_raw = &gWorkMem_0118;
    CvlActorStepFn **state_tbl_a_slot = state_tbl_a_slot_raw;
    CvlActorStepFn *state_tbl_a = *state_tbl_a_slot;
    void *state_tbl_b_raw = &gStaticData_0093;
    CvlActorActionFn *state_tbl_b = state_tbl_b_raw;
    void *hook_slot_raw = &gWorkMem_0158;
    CvlActorHookFn *hook_slot = hook_slot_raw;
    CvlActorHookFn hook_fn = *hook_slot;
    s32 action_kind = action_arg;

    state->flags_00 = flags_00;
    state->flags_04 &= 0x3FFFFFFFU;

    if ((flags_00 & 0x80000000U) == 0U) {
        if ((phys->flags & 0x3C000U) != 0U) {
            enter_actor_substate(actor, state_tbl_a, 3);
            return;
        }
        if ((state->flags_00 & 0x10000000U) != 0U) {
            enter_actor_substate(actor, state_tbl_a, 5);
            return;
        }
        if ((state->flags_00 & 0x04000000U) != 0U) {
            enter_actor_substate(actor, state_tbl_a, 6);
            return;
        }
        action_kind = 5;
        if ((state->flags_00 & 0x40000000U) == 0U && state->action_lock == 0 &&
            gWorkMem_0111 != 0 && (gWorkMem_0112 & 0x8000U) != 0U) {
            action_kind = 7;
            if ((state->flags_00 & 0x02000000U) == 0U) {
                enter_actor_substate(actor, state_tbl_a, 7);
                return;
            }
        }
        GfxRender_Math_0006(actor);
        if (hook_fn(actor, phys) != 0) {
            enter_actor_substate(actor, state_tbl_a, 9);
            return;
        }
        if (GfxRender_Math_0042(actor) != 0) {
            enter_actor_substate(actor, state_tbl_a, 0xB);
            return;
        }
        action_kind = 0xA;
        if ((f64)gStaticData_0662 < (f64)gWorkMem_0114) {
            enter_actor_substate(actor, state_tbl_a, 0xA);
            return;
        }
    }

    if ((state->action_flags_0C & 0x4440U) != 0U) {
        state->air_action_counter = 0;
    }

    actor->state_depth++;
    {
        CvlActorStateSlot *slot = &actor->state_stack[actor->state_depth];
        slot->step++;
        state_tbl_b[slot->mode](actor, phys, action_kind);
    }
    actor->state_depth--;
}

void GfxModel_Leaf_0035(void *actor_ptr) {
    CvlBetaActor *actor = actor_ptr;
    void *state_tbl_b_raw = &gStaticData_0093;
    CvlActorStepFn *state_tbl_b = state_tbl_b_raw;

    actor->phys->state.air_action_counter = 0;
    enter_actor_substate(actor, state_tbl_b, 1);
}
