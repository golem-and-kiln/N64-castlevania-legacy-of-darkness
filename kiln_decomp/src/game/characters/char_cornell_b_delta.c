/* Cornell homing projectile targeting, obstacle-avoidance steering, and energy-gauge updates. */

#include "game_api.h"
#include "characters/char_cornell_b_delta.h"

static const Vec3f sCornellZeroVec = { 0.0f, 0.0f, 0.0f };
static const u16 sCornellHitSfxIds[4] = { 0x0232U, 0x02FEU, 0x02FFU, 0x0000U };

static CornellDeltaFigNode *GetEffectTailNode(CornellDeltaFigure *fig) {
    return fig->first_child->first_child
        ->next_sibling->next_sibling->next_sibling
        ->next_sibling->next_sibling->next_sibling;
}

static void UpdateNodeMaskBit(CornellDeltaFigNode *node, s32 set_high_bit) {
    if (set_high_bit) {
        node->flags |= (s16)CVL_FLAG_HIGH_BIT16;
    } else {
        node->flags &= 0x7FFF;
    }
}

static void AccelerateTrackingSpeed(CornellDeltaState *state) {
    if ((f64)state->speed < 7.5) {
        state->speed = (f32)((f64)state->speed + 0.5);
    } else {
        state->speed = 8.0f;
    }
}

static void StepTrackingAngle(s16 *angle, s16 *offset_angle, s16 target, s16 step_limit, u32 flags) {
    s16 delta = (s16)(target - *angle);
    s32 abs_delta = (delta < 0) ? -delta : delta;

    if (step_limit < abs_delta) {
        delta = (delta > 0) ? step_limit : (s16)(-step_limit);
    }
    *angle = (s16)(*angle + delta);
    if (flags & 0x80000U) {
        s16 cur_off = *offset_angle;
        s32 abs_off = (cur_off < 0) ? -cur_off : cur_off;

        if (abs_off != 0x4000) {
            *offset_angle = (s16)(cur_off - delta);
        }
    }
}

s32 CharCornellB_Math_0074(void *node) {
    CornellDeltaActor *actor = node;
    CornellDeltaState *state = actor->state;
    CornellDeltaParams *params = actor->params;
    CornellDeltaFigure *fig = actor->figure;
    CornellTargetObj *target = state->target;
    CornellRayProbeResult ray_probe;
    Vec3f target_pos;
    Vec3f aim_pos;
    Vec3f hit_normal;
    Vec3f hit_pos;
    Vec3f probe_vec;
    Vec3f delta_vec;
    f32 probe_dist;
    s32 hit_flag;
    s16 target_pitch;
    s16 target_yaw;
    s16 step_limit;

    if (target == NULL) {
        actor->flags &= ~4U;
        return 0;
    }
    if (target->status->flags < 0) {
        if (CharCornellB_Leaf_0076(actor) == 0) {
            actor->flags &= ~4U;
            return 0;
        }
    }

    target = state->target;
    if (target->flags & (s16)CVL_FLAG_HIGH_BIT16) {
        actor->flags &= ~4U;
        return 0;
    }
    if (GfxVfx_Math_0050(target, &target_pos, state->target_part) == NULL) {
        actor->flags &= ~4U;
        return 0;
    }

    state->target_dist = Archive_Step_0092(&fig->world_pos, &target_pos);
    actor->flags &= ~0x40000U;
    if ((f64)state->target_dist < 60.0) {
        actor->flags |= 0x40000U;
        actor->flags &= ~0x20000U;
        state->evade_offset.x = 0.0f;
        state->evade_offset.y = 0.0f;
        state->evade_offset.z = 0.0f;
    }

    aim_pos.x = target_pos.x + state->evade_offset.x;
    aim_pos.y = target_pos.y + state->evade_offset.y;
    aim_pos.z = target_pos.z + state->evade_offset.z;
    WorldCol_Leaf_0096(&aim_pos, &fig->world_pos, &target_pitch, &target_yaw);

    probe_vec.x = 0.0f;
    probe_vec.y = 0.0f;
    probe_vec.z = 0.0f;
    probe_dist = (actor->flags & 8U) ? state->target_dist : 40.0f;
    WorldCol_Math_0095(
        &probe_vec,
        probe_dist,
        (s16)~(state->angle_x + state->offset_angle_x),
        (u16)(state->angle_y + state->offset_angle_y)
    );

    hit_flag = CharCornellB_Math_0068(
        actor,
        &fig->world_pos,
        &probe_vec,
        &hit_pos,
        (u8)(state->tick_84 & 3U),
        &hit_normal
    ) & 0xFF;

    switch (state->tick_84 & 3U) {
    case CORNELL_PROBE_SLOT_0:
    case CORNELL_PROBE_SLOT_2:
        if (hit_flag != 0) {
            actor->flags |= 0x80U;
        } else {
            actor->flags &= ~0x80U;
        }
        break;
    case CORNELL_PROBE_SLOT_1:
        if (hit_flag != 0) {
            actor->flags |= 0x40U;
        } else {
            actor->flags &= ~0x40U;
        }
        break;
    case CORNELL_PROBE_SLOT_3:
        if (hit_flag != 0) {
            actor->flags |= 0x20U;
        } else {
            actor->flags &= ~0x20U;
        }
        break;
    default:
        break;
    }

    if (hit_flag != 0) {
        s16 reflect_pitch;
        s16 reflect_yaw;

        probe_vec.x = 0.0f;
        probe_vec.y = 0.0f;
        probe_vec.z = 0.0f;
        WorldCol_Leaf_0096(&hit_normal, &probe_vec, &reflect_pitch, &reflect_yaw);
        state->target_angle_x = reflect_pitch;
        state->target_angle_y = reflect_yaw;
        actor->flags |= 0x10000U;
        if (!(actor->flags & 0x80000U) && !(actor->flags & 8U)) {
            actor->flags |= 0x80000U;
            state->offset_angle_y = 0;
            state->offset_angle_x = 0;
        }
    } else if (!(actor->flags & 0xE0U)) {
        actor->flags &= ~0x10000U;
        actor->flags &= ~0x80000U;
        state->offset_angle_y = 0;
        state->offset_angle_x = 0;
    }

    delta_vec.x = 0.0f;
    delta_vec.y = 0.0f;
    delta_vec.z = 0.0f;
    switch (state->tick_84 % 3U) {
    case CORNELL_SENSOR_IDLE:
        break;
    case CORNELL_SENSOR_CLEARANCE:
        GfxRender_Math_0090(&fig->world_pos, &ray_probe);
        if (ray_probe.flags & 0x8000U) {
            state->right_clear_dist = ray_probe.dist_pos;
            if (ray_probe.dist_pos < 300.0f) {
                state->sensor_flags |= 2U;
            } else {
                state->sensor_flags &= (u16)~2U;
            }
        }
        if (ray_probe.flags & 0x800U) {
            state->left_clear_dist = -ray_probe.dist_neg;
            if (-ray_probe.dist_neg < 300.0f) {
                state->sensor_flags |= 0x10U;
            } else {
                state->sensor_flags &= (u16)~0x10U;
            }
        }
        break;
    case CORNELL_SENSOR_TARGET_RAY: {
        u8 probe_slot = (u8)(state->probe_idx & 3U);

        delta_vec.x = (target_pos.x + state->evade_offset.x) - fig->world_pos.x;
        delta_vec.y = (target_pos.y + state->evade_offset.y) - fig->world_pos.y;
        delta_vec.z = (target_pos.z + state->evade_offset.z) - fig->world_pos.z;
        if (CharCornellB_Math_0068(actor, &fig->world_pos, &delta_vec, &hit_pos, probe_slot, NULL) != 0) {
            state->sensor_flags |= (u16)(1U << (probe_slot + 6));
        } else {
            state->sensor_flags &= (u16)~(1U << (probe_slot + 6));
        }
        state->probe_idx++;
        break;
    }
    }

    if (!(state->sensor_flags & 0x1C0U)) {
        actor->flags |= 8U;
        actor->flags &= ~0x10000U;
        if (actor->flags & 0x80000U) {
            actor->flags &= ~0x80000U;
            state->offset_angle_y = 0;
            state->offset_angle_x = 0;
        }
    } else if (actor->flags & 8U) {
        state->evade_offset.x = 0.0f;
        state->evade_offset.y = 0.0f;
        state->evade_offset.z = 0.0f;
        state->evade_timer = (u16)CVL_ID_NONE;
    }

    if (actor->flags & 0x20000U) {
        CharCornellB_Leaf_0075(actor, &target_pos, 0, 0);
    }

    if (actor->flags & 8U) {
        actor->flags &= ~0x10000U;
        aim_pos.x = target_pos.x + state->evade_offset.x;
        aim_pos.y = target_pos.y + state->evade_offset.y;
        aim_pos.z = target_pos.z + state->evade_offset.z;
        WorldCol_Leaf_0096(&aim_pos, &fig->world_pos, &target_pitch, &target_yaw);
        if (state->evade_timer == 0) {
            actor->flags |= 0x20000U;
        } else {
            state->evade_timer--;
        }
    } else if (actor->flags & 0x10000U) {
        if ((state->right_clear_dist < 10.0f) || (state->max_y < fig->world_pos.y)) {
            state->target_angle_x = (s16)(state->target_angle_x + 0x800);
            if (state->target_angle_x < 0x3000) {
                state->target_angle_x = 0x3000;
            }
        } else if (state->left_clear_dist < 10.0f) {
            state->target_angle_x = (s16)(state->target_angle_x - 0x800);
            if (state->target_angle_x >= -0x2FFF) {
                state->target_angle_x = -0x3000;
            }
        }
        target_pitch = state->target_angle_x;
        target_yaw = state->target_angle_y;
    } else {
        s32 rand_val = CoreObj_Leaf_0102(0x1000);
        s32 mod_val = (u16)(s16)(rand_val % 32);

        if ((state->right_clear_dist < 10.0f) || ((mod_val == 0) && (state->left_clear_dist > 40.0f))) {
            actor->flags |= 0x10000U;
            state->target_angle_x = (s16)(state->target_angle_x + 0x800);
            if (state->target_angle_x < 0x3000) {
                state->target_angle_x = 0x3000;
            }
            target_pitch = state->target_angle_x;
        } else if (((state->left_clear_dist < 10.0f) || ((mod_val == 0) && (state->right_clear_dist > 40.0f))) &&
                   (fig->world_pos.y < state->max_y)) {
            actor->flags |= 0x10000U;
            state->target_angle_x = (s16)(state->target_angle_x - 0x800);
            if (state->target_angle_x >= -0x2FFF) {
                state->target_angle_x = -0x3000;
            }
            target_pitch = state->target_angle_x;
        }
    }

    if ((actor->flags & 8U) && ((s16)(params->val_1C / 2) < state->turn_rate)) {
        s32 diff_x = state->angle_x - target_pitch;
        s32 diff_y = state->angle_y - target_yaw;

        if (diff_y < 0) {
            diff_y = -diff_y;
        }
        if (diff_x < 0) {
            diff_x = -diff_x;
        }
        if ((diff_y >= 0x401) || (diff_x >= 0x401)) {
            if (0.1 < (f64)state->speed) {
                state->speed = state->speed / (1.0f + state->decel_factor);
            }
        } else {
            AccelerateTrackingSpeed(state);
        }
    } else {
        AccelerateTrackingSpeed(state);
    }

    step_limit = state->turn_rate;
    if ((actor->flags & 8U) && (actor->flags & 0x40000U)) {
        step_limit = (s16)(step_limit * 2);
    }
    StepTrackingAngle(&state->angle_x, &state->offset_angle_x, target_pitch, step_limit, actor->flags);
    StepTrackingAngle(&state->angle_y, &state->offset_angle_y, target_yaw, step_limit, actor->flags);

    if (!(state->sensor_flags & 0x38U)) {
        state->counter_45++;
    } else {
        state->counter_45 = 0;
    }
    return 0;
}

void CharCornellB_Leaf_0075(void *node, void *target_pos_ptr, s32 unused_a2, s32 unused_a3) {
    CornellDeltaActor *actor = node;
    const Vec3f *target_pos = target_pos_ptr;
    CornellDeltaState *state = actor->state;
    CornellDeltaFigure *fig = actor->figure;
    Vec3f base_vec = sCornellZeroVec;
    Vec3f offset_vec;
    f32 horiz_dist;
    s16 evade_angle;
    s16 horiz_angle;
    u16 angle_u16;

    (void)unused_a2;
    (void)unused_a3;

    actor->flags &= ~0x20000U;
    switch (state->evade_mode) {
    case CORNELL_EVADE_STEP_POS:
        state->evade_timer = 5;
        evade_angle = (s16)(state->evade_angle + 0x2000);
        break;
    case CORNELL_EVADE_STEP_NEG:
        state->evade_timer = 5;
        evade_angle = (s16)(state->evade_angle - 0x2000);
        break;
    case CORNELL_EVADE_RANDOM:
    default:
        do {
            evade_angle = (s16)((CoreObj_Leaf_0102(1000) % 8) << 13);
        } while (state->evade_angle == evade_angle);
        state->evade_timer = (u16)((CoreObj_Leaf_0102(0x1000) % 5) + 2);
        break;
    }

    state->evade_angle = evade_angle;
    angle_u16 = (u16)evade_angle;
    offset_vec.x = 0.0f;
    offset_vec.y = ((f32)sins(angle_u16) / 32768.0f) * 90.0f;
    offset_vec.z = ((f32)coss(angle_u16) / 32768.0f) * 90.0f;

    horiz_angle = (s16)(CoreObj_Math_0112(
        target_pos->x - fig->world_pos.x,
        target_pos->z - fig->world_pos.z
    ) - 0x4000);
    base_vec.y = offset_vec.y;
    horiz_dist = CoreObj_Math_0099(&base_vec, &offset_vec);

    if ((f64)offset_vec.z >= 0.0) {
        horiz_angle = (s16)(horiz_angle + 0x8000);
    }
    angle_u16 = (u16)horiz_angle;
    offset_vec.x = ((f32)sins(angle_u16) / 32768.0f) * horiz_dist;
    offset_vec.z = ((f32)coss(angle_u16) / 32768.0f) * horiz_dist;

    state->evade_offset.x = offset_vec.x;
    state->evade_offset.y = offset_vec.y;
    state->evade_offset.z = offset_vec.z;
    if (state->evade_offset.y < state->min_evade_y) {
        state->evade_offset.y = state->min_evade_y;
    }
}

s32 CharCornellB_Leaf_0076(void *node) {
    CornellDeltaActor *actor = node;
    CornellDeltaState *state = actor->state;
    CornellDeltaFigure *fig = actor->figure;
    void *raw_table = gLookupRecordTable;
    const CornellLookupEntry *entries = raw_table;
    Vec3f candidate_pos;
    CornellTargetObj *best_target = NULL;
    f32 best_dist = 10000.0f;
    s32 count = 0;
    s16 best_part = 0;
    s16 idx = 0;
    s32 ret = 0;

    memcpy(&count, gLookupRecordCount, sizeof(count));
    while (idx < count) {
        if (entries[idx].flags & 1U) {
            CornellTargetObj *target = entries[idx].target;

            if ((target != NULL) && (target->status->active != 0)) {
                u32 mask = entries[idx].part_mask;

                if (mask == 0U) {
                    if (GfxVfx_Math_0050(target, &candidate_pos, 0) != NULL) {
                        f32 dist = Archive_Step_0092(&fig->world_pos, &candidate_pos);

                        if (dist < best_dist) {
                            best_dist = dist;
                            best_target = target;
                            best_part = 0;
                        }
                    }
                } else {
                    s32 part;

                    for (part = 0; part < 32; part++) {
                        if ((mask & (1U << part)) &&
                            (GfxVfx_Math_0050(target, &candidate_pos, part) != NULL)) {
                            f32 dist = Archive_Step_0092(&fig->world_pos, &candidate_pos);

                            if (dist < best_dist) {
                                best_dist = dist;
                                best_target = target;
                                best_part = (s16)part;
                            }
                        }
                    }
                }
                memcpy(&count, gLookupRecordCount, sizeof(count));
            }
        }
        idx++;
    }

    if (best_target != NULL) {
        state->target = best_target;
        state->target_part = best_part;
        memcpy(&ret, &best_target, sizeof(ret));
        if (ret == 0) {
            ret = 1;
        }
    }
    return ret;
}

void CharCornellB_Math_0077(void *node) {
    CornellDeltaActor *actor = node;
    CornellDeltaFigure *fig = actor->figure;
    CornellDeltaState *state = actor->state;
    CornellDeltaParams *params = actor->params;
    CornellDeltaGauge *gauge = actor->gauge;
    CornellDeltaFigNode *first_child;
    CornellDeltaFigNode *chain;
    u32 *player_flags_ptr = NULL;
    u32 player_flags;
    f32 total_val;
    f32 scaled_f32;
    s16 scaled_s16;
    s16 sub_state = 0;

    memcpy(&sub_state, gGameState.state_field_2960, sizeof(sub_state));
    first_child = fig->first_child;
    chain = GetEffectTailNode(fig);
    UpdateNodeMaskBit(first_child, sub_state < 0);
    if (chain->dlist_ptr_3C != 0U) {
        UpdateNodeMaskBit(chain, sub_state < 0);
        if (chain->next_sibling->dlist_ptr_3C != 0U) {
            UpdateNodeMaskBit(chain->next_sibling, sub_state < 0);
        }
    }

    if (state->cooldown_47 != 0) {
        state->cooldown_47--;
    }

    memcpy(&player_flags_ptr, &gGameState.state_field_2964, sizeof(gGameState.state_field_2964));
    player_flags = *player_flags_ptr;
    if ((player_flags & 0x100U) || ((player_flags & 9U) == 9U)) {
        if (gauge != NULL) {
            gauge->flags |= 0x900;
        }
    } else if (gauge != NULL) {
        gauge->flags &= ~0x900;
    }

    total_val = (f32)(s16)(params->val_00 + params->val_02);
    scaled_s16 = (s16)((f32)params->val_1E * ((f32)state->val_1C / total_val));
    scaled_f32 = (f32)scaled_s16;

    if ((scaled_f32 < 300.0f) && (gauge != NULL)) {
        gauge->flags &= ~0x900;
    }

    if (gauge != NULL) {
        gauge->value_06 = scaled_s16;
        if (gauge->active_4B != 0) {
            s16 step_46 = gauge->step_46;

            if (state->cooldown_47 == 0) {
                Archive_Step_0184((s32)sCornellHitSfxIds[state->index_26]);
                state->cooldown_47 = 0x1E;
            }
            if (step_46 >= scaled_s16) {
                if (actor->gauge != NULL) {
                    actor->gauge->flags &= ~0x900;
                }
                state->val_1C = 0;
                state->val_18 = 0;
                CharCornellB_Leaf_0078(actor);
                CoreObj_Leaf_0044(actor->slot_08, actor->slot_0E, 2);
            } else {
                s16 new_val_1C;
                s16 rem;

                gauge->value_06 = (s16)(gauge->value_06 - step_46);
                new_val_1C = (s16)(total_val * (f32)((s32)gauge->value_06 / (s32)params->val_1E));
                state->val_1C = (u16)new_val_1C;
                rem = (s16)(new_val_1C - (s16)params->val_00);
                if ((s32)new_val_1C < (s32)params->val_00) {
                    state->val_18 = new_val_1C;
                    CharCornellB_Leaf_0078(actor);
                    CoreObj_Leaf_0044(actor->slot_08, actor->slot_0E, 2);
                } else {
                    state->val_18 = rem;
                    state->val_44 = (u8)(0xFF / ((s32)(u16)rem / (s32)params->val_02));
                    CoreObj_Leaf_0044(actor->slot_08, actor->slot_0E, 3);
                }
            }
        }
    }

    state->ratio_14 = (f32)(((f64)(scaled_f32 / (f32)params->val_1E)) * 0.08);
}

s32 CharCornellB_Leaf_0078(void *node) {
    CornellDeltaActor *actor = node;
    CornellDeltaFigNode *chain = GetEffectTailNode(actor->figure);
    u32 count = 0;

    actor->state->val_44 = 0;
    while (chain != NULL) {
        count++;
        chain->trail_alpha_1F = 0;
        chain->flags |= (s16)CVL_FLAG_HIGH_BIT16;
        if (count >= 2U) {
            break;
        }
        chain = chain->next_sibling;
    }
    return 0;
}

s32 CharCornellB_Leaf_0079(void *node) {
    CornellDeltaActor *actor = node;
    CornellDeltaFigure *fig = actor->figure;
    CornellDeltaTrailNode *trail = actor->sub_obj;

    trail->pos.x = fig->world_pos.x;
    trail->pos.y = fig->world_pos.y;
    trail->pos.z = fig->world_pos.z;
    return 0;
}
