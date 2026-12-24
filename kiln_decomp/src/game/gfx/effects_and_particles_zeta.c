/* VFX motion, gravity, animation-track dispatch, and terrain-probe helpers. */

#include "game_api.h"
#include "gfx/effects_and_particles_zeta.h"

typedef s32 (*GfxVfxAnimStepFn)(void *state, void *fig);
typedef f32 (*GfxVfxDistFn)(void *a, void *b);
typedef s16 (*GfxVfxAtanFn)(f32 z, f32 x);
typedef s16 (*GfxVfxYawFn)(void *owner);
typedef f32 (*GfxVfxSqrtFn)(f32 val);

typedef union GfxVfxFloatBits {
    f32 f;
    s32 i;
} GfxVfxFloatBits;

typedef void *(*GfxVfxTrackDispatchFn)(void *, void *, s32, s32);
typedef void (*GfxVfxBlendFn)(void *, s32, f32);

static void *GfxVfx_CallGfxModelStep0002(void *target, void *key_ptr, s32 param, s32 unused) {
    s32 key = 0;

    (void)unused;
    memcpy(&key, &key_ptr, sizeof(key));
    return GfxModel_Step_0002(target, NULL, key, param);
}

static const GfxVfxTrackDispatchFn sTrackDispatchers[8] = {
    InputSave_Step_0067,
    InputSave_Step_0074,
    InputSave_Step_0068,
    InputSave_Step_0075,
    InputSave_Step_0070,
    InputSave_Step_0077,
    InputSave_Step_0072,
    GfxVfx_CallGfxModelStep0002,
};

static s32 GfxVfx_DispatchTrack(void *target, void *owner_ref, s32 key, s32 param, u16 mode) {
    GfxVfxTrackResult *result = NULL;
    void *key_ptr = NULL;

    memcpy(&key_ptr, &key, sizeof(key));
    if (mode < 8U) {
        result = sTrackDispatchers[mode](target, key_ptr, param, 0);
    }

    if (result != NULL && owner_ref != NULL) {
        result->owner_ref = owner_ref;
    }
    return result != NULL;
}

static void GfxVfx_StepGravityAndBlend(GfxVfxMotionState *state, void *owner_ptr) {
    f32 gravity = state->gravity;

    state->flags_a8 &= ~(0x00200000U | 0x00100000U);
    if (gravity != 0.0f) {
        u32 flags_a8 = state->flags_a8;

        if (!(flags_a8 & 0x00040000U) && !(flags_a8 & 0x80000000U) && !(state->flags_a4 & 0x00080000U)) {
            state->vel.y += gravity;
            if (state->vel.y < gravity) {
                state->flags_a8 |= 0x00200000U;
            }
            if (state->vel.y < -8.0f) {
                state->flags_a8 |= 0x00100000U;
            }
        }
    }

    state->flags_a4 &= ~0x00080000U;
    if (!(state->flags_90 & 0x80000000U)) {
        GfxVfx_Math_0150(state, owner_ptr);
    }
    state->flags_90 &= ~0x80000000U;
}

s32 GfxVfx_Step_0149(void) {
    return 0;
}

void GfxVfx_Math_0150(void *state_ptr, void *owner_ptr) {
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    GfxVfxFigureNode *fig;
    GfxVfxFigureNode *sub_fig;
    void *fn_raw = CoreMath_Math_0092;
    GfxVfxAnimStepFn anim_step = fn_raw;
    void *blend_raw = CoreMath_Leaf_0119;
    GfxVfxBlendFn apply_blend = blend_raw;
    u32 blend_active;
    f32 blend_ratio = 0.0f;

    if (owner == NULL) {
        return;
    }

    fig = owner->figure;
    sub_fig = fig->sub_node;
    if (sub_fig->flags & 0x1000) {
        fig = sub_fig;
    }

    blend_active = (state->flags_90 >> 29) & 1U;
    state->primary_result = anim_step(&state->primary_anim, fig);
    state->secondary_result = 0;

    if (blend_active != 0 || state->blend_step != 0) {
        u8 step = state->blend_step;
        u8 max_steps = state->blend_max;
        Vec3f saved_pos;

        if (blend_active != 0) {
            u8 next_step = step;

            if (step < max_steps) {
                next_step = (u8)(step + 1U);
                state->blend_step = next_step;
            }
            blend_ratio = (f32)(max_steps - next_step) / (f32)max_steps;
            state->flags_90 &= ~0x20000000U;
        } else if (step != 0) {
            blend_ratio = (f32)(max_steps - step) / (f32)max_steps;
            state->blend_step = (u8)(step - 1U);
        }

        saved_pos = sub_fig->pos;
        CoreMath_Leaf_0117(fig->sub_node);
        state->secondary_result = anim_step(&state->secondary_anim, fig);
        if (state->secondary_result == -1) {
            state->flags_90 |= 0x40000000U;
        }
        sub_fig->pos = saved_pos;
        apply_blend(fig->sub_node, 0, blend_ratio);

        if (state->blend_step == 0) {
            GfxVfxAnimSlot *slot = &state->secondary_anim.slot_a;

            if (state->secondary_anim.flags & 1U) {
                slot = &state->secondary_anim.slot_b;
            }
            CoreMath_Step_0043(slot, slot->slot_param_a, slot->slot_param_b);
            state->flags_90 &= ~0x40000000U;
        }
    } else {
        state->blend_step = 0;
        state->flags_90 &= ~0x40000000U;
    }

    state->flags_90 &= ~0x20000000U;
}

s32 GfxVfx_Math_0151(void *state_ptr, void *owner_ptr) {
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    GfxVfxFigureNode *fig = owner->figure;
    size_t owner_addr = (size_t)owner;
    EffectsAndParticlesGfxVfxLookupEntry *entry = LookupTable_FindByKey((s32)owner_addr);
    s32 result = 0;
    u16 mode = 0;
    u32 flags;

    if (entry == NULL) {
        GfxVfx_Step_0068(owner, 0);
        return 0;
    }

    flags = entry->flags;
    if (!(flags & 0x1000U)) {
        flags |= 0x1000U;
        entry->flags = flags;
        entry->slot_id = state->primary_anim.slot_id;
    }

    if (flags & 0x38000U) {
        GfxVfxTrackEntry *track = state->tracks;
        s32 track_key = track->key;

        while (track_key != 0 && entry->track_key >= track_key) {
            track++;
            track_key = track->key;
        }

        if (track_key == 0) {
            GfxVfx_Step_0070((s32)owner_addr);
            return 0;
        }

        if (flags & 0x80000U) {
            CoreMath_Leaf_0056(&state->primary_anim, entry->param_a);
        }

        flags = entry->flags;
        if (flags & 0x40000U) {
            mode = 1;
        }
        if (flags & 0x200000U) {
            mode = (u16)(mode + 2U);
        }

        if (flags & 0x8000U) {
            GfxVfx_DispatchTrack(&state->primary_anim, NULL, entry->track_key, entry->track_param, mode);
            entry->track_key = 0;
            flags = entry->flags;
        }

        if (flags & 0x10000U) {
            GfxVfx_Math_0150(state, owner);
            flags = entry->flags;
        }

        if (flags & 0x20000U) {
            result = 1;
            state->flags_90 |= 0x80000000U;
            flags = entry->flags;
        }

        if (flags & 0x100000U) {
            fig->sub_node->pos.x *= entry->scale_factor;
            fig->sub_node->pos.y *= entry->scale_factor;
            fig->sub_node->pos.z *= entry->scale_factor;
        }
    }

    entry->flags &= 0xFFC07FFFU;
    return result;
}

s32 GfxVfx_Leaf_0152(void *owner_ptr) {
    GfxVfxOwner *owner = owner_ptr;
    size_t addr = (size_t)owner->work_data->slot_a;
    return (s32)addr;
}

s32 GfxVfx_Leaf_0153(void *owner_ptr) {
    GfxVfxOwner *owner = owner_ptr;
    size_t addr = (size_t)owner->work_data->slot_b;
    return (s32)addr;
}

void GfxVfx_Math_0154(void *state_ptr) {
    GfxVfxMotionState *state = state_ptr;
    GfxVfx_StepGravityAndBlend(state, NULL);
}

s16 GfxVfx_Math_0155(f32 speed, s16 angle, s16 turn_rate, void *target_ptr, void *state_ptr, void *owner_ptr) {
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    GfxVfxFigureNode *fig = owner->figure;
    void *cam_raw = &gWorkMem_0460;
    GfxVfxFigureNode **cam_slot = cam_raw;
    GfxVfxFigureNode *cam_node = *cam_slot;
    void *dist_raw = Archive_Step_0092;
    GfxVfxDistFn calc_dist = dist_raw;
    s16 out_angle = angle;
    s16 target_angle;

    if (WorldGen_Step_0034(owner, &fig->pos) != 0 || calc_dist(&cam_node->pos, &fig->pos) >= 10000.0f) {
        state->flags_a8 |= 0x80000000U;
        return 0;
    }

    if (speed != 0.0f) {
        state->flags_a8 &= ~0x00000010U;
    } else {
        state->flags_a8 |= 0x00000010U;
    }

    if (state->step_height == 0.0f) {
        state->step_height = 18.8999996f;
    }

    if (target_ptr != NULL && !(state->flags_a4 & 0x08000000U)) {
        target_angle = GfxVfx_Math_0163(target_ptr, owner);
    } else {
        target_angle = angle;
        state->flags_a4 &= ~0x08000000U;
    }

    if (!(state->flags_a8 & 0x00000040U)) {
        f32 cos_val = (f32)(s16)coss((u16)angle) / 32768.0f;
        f32 sin_val = (f32)(s16)sins((u16)angle) / 32768.0f;
        state->vel.x = cos_val * speed;
        state->vel.z = -sin_val * speed;
    } else {
        state->vel.z = 0.0f;
        state->vel.x = 0.0f;
    }

    state->dist_remaining -= speed;
    GfxVfx_Math_0160(angle, target_angle, state, owner);

    if (!(state->flags_a4 & 0x20000000U)) {
        s16 angle_diff;
        s16 abs_diff;
        s16 step;

        if ((state->flags_a8 & 0x10000000U) && !(state->flags_a4 & 0x10000000U)) {
            s16 yaw_delta = (s16)(angle - state->yaw_b0);
            s32 turn_offset = ((u16)yaw_delta >= 0x8001U) ? 0xC000 : 0x4000;
            target_angle = (s16)(turn_offset + state->yaw_b0);
        }

        state->flags_a4 &= ~0x10000000U;
        state->flags_a8 &= ~0x00000200U;
        angle_diff = (s16)(target_angle - angle);
        if (Angle_QuantizeQuadrant(angle_diff) == 2) {
            state->flags_a8 |= 0x00000200U;
        }

        abs_diff = (angle_diff < 0) ? (s16)(-angle_diff) : angle_diff;
        state->flags_a8 &= ~(0x00000800U | 0x00000400U);
        if ((f32)abs_diff < 1820.44446f) {
            state->flags_a8 |= 0x00000800U;
        }

        step = GfxVfx_Leaf_0177(angle, target_angle, turn_rate);
        if (step < 0) {
            state->flags_a8 |= 0x00000400U;
        }
        out_angle = (s16)(angle + step);
    }

    state->flags_a4 &= ~0x20000000U;
    GfxVfx_Math_0159(state, owner);
    GfxVfx_Math_0157(angle, state, owner);
    GfxVfx_StepGravityAndBlend(state, owner);

    if (state->flags_90 & 0x08000000U) {
        state->flags_90 &= ~0x08000000U;
    }
    return out_angle;
}

s16 GfxVfx_Math_0156(void *vel_ptr, void *state_ptr, void *owner_ptr) {
    Vec3f *vel = vel_ptr;
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    GfxVfxFigureNode *fig = owner->figure;
    void *cam_raw = &gWorkMem_0460;
    GfxVfxFigureNode **cam_slot = cam_raw;
    GfxVfxFigureNode *cam_node = *cam_slot;
    void *dist_raw = Archive_Step_0092;
    GfxVfxDistFn calc_dist = dist_raw;
    void *atan_raw = CoreObj_Math_0112;
    GfxVfxAtanFn atan_yaw = atan_raw;
    void *yaw_raw = GfxVfx_Step_0162;
    GfxVfxYawFn get_yaw = yaw_raw;
    void *sqrt_raw = __osSdkHelper_118;
    GfxVfxSqrtFn calc_sqrt = sqrt_raw;
    f32 horiz_speed;
    f32 gravity;
    s16 target_yaw;
    s16 yaw;
    s16 out_yaw;
    s16 angle_diff;
    s16 abs_diff;

    if (WorldGen_Step_0034(owner, &fig->pos) != 0 || calc_dist(&cam_node->pos, &fig->pos) >= 10000.0f) {
        state->flags_a8 |= 0x80000000U;
        return 0;
    }

    if (calc_sqrt((vel->z * vel->z) + (vel->x * vel->x)) != 0.0f) {
        state->flags_a8 &= ~0x00000010U;
    } else {
        state->flags_a8 |= 0x00000010U;
    }

    state->vel = *vel;
    target_yaw = get_yaw(owner);

    if (!(state->flags_a8 & 0x00000010U)) {
        if (vel->x != 0.0f || vel->z != 0.0f) {
            yaw = atan_yaw(-vel->z, vel->x);
        } else {
            yaw = 0;
        }
        out_yaw = yaw;
    } else {
        yaw = fig->rot.y;
        out_yaw = yaw;
    }

    horiz_speed = calc_sqrt((vel->z * vel->z) + (vel->x * vel->x));
    state->dist_remaining -= horiz_speed;
    GfxVfx_Math_0160(yaw, target_yaw, state, owner);

    if (!(state->flags_a4 & 0x20000000U) && !(state->flags_a8 & 0x00000010U)) {
        if ((state->flags_a8 & 0x10000000U) && !(state->flags_a4 & 0x10000000U)) {
            s16 yaw_delta = (s16)(yaw - state->yaw_b0);
            s32 turn_offset = ((u16)yaw_delta >= 0x8001U) ? 0xC000 : 0x4000;
            s16 step = GfxVfx_Leaf_0177(yaw, (s16)(turn_offset + state->yaw_b0), 8);

            target_yaw = step;
            out_yaw = (s16)(yaw + step);
        }
        state->flags_a4 &= ~0x10000000U;
    }

    state->flags_a4 &= ~0x20000000U;
    state->flags_a8 &= ~0x00000200U;
    angle_diff = (s16)(target_yaw - yaw);
    if (Angle_QuantizeQuadrant(angle_diff) == 2) {
        state->flags_a8 |= 0x00000200U;
    }

    abs_diff = (angle_diff < 0) ? (s16)(-angle_diff) : angle_diff;
    state->flags_a8 &= ~0x00000800U;
    if ((f32)abs_diff < 1820.44446f) {
        state->flags_a8 |= 0x00000800U;
    }

    GfxVfx_Math_0159(state, owner);
    GfxVfx_Math_0157(yaw, state, owner);

    gravity = state->gravity;
    state->flags_a8 &= ~(0x00200000U | 0x00100000U);
    state->flags_a4 &= ~0x00080000U;
    if (gravity != 0.0f) {
        u32 flags_a8 = state->flags_a8;

        if (!(flags_a8 & 0x00040000U) && !(flags_a8 & 0x80000000U) && !(state->flags_a4 & 0x00080000U)) {
            state->vel.y += gravity;
            if (state->vel.y < gravity) {
                state->flags_a8 |= 0x00200000U;
            }
            if (state->vel.y < -8.0f) {
                state->flags_a8 |= 0x00100000U;
            }
        }
    }

    state->flags_a4 &= ~0x00080000U;
    *vel = state->vel;
    if (state->flags_90 & 0x08000000U) {
        state->flags_90 &= ~0x08000000U;
    }
    return out_yaw;
}

s16 GfxVfx_Math_0157(s16 angle, void *state_ptr, void *owner_ptr) {
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    GfxVfxFigureNode *fig = owner->figure;
    GfxVfxCollisionResult col;
    Vec3f probe_pos;
    Vec3f probe_dir;
    f32 probe_heights[2];
    f32 probe_range;
    f32 probe_dist;
    f32 best_height = 0.0f;
    u16 probe_yaw;
    u16 *surface;
    s32 i;
    s16 out_angle = angle;

    state->flags_a8 &= ~0x00000001U;
    if (gWorkMem_0421 & 1U) {
        return out_angle;
    }
    if (!(state->flags_a8 & 0x10000000U)) {
        return out_angle;
    }
    if ((state->flags_a8 & 0x00008000U) || (state->flags_a4 & 0x01000000U) || (state->flags_a8 & 0x80000000U)) {
        return out_angle;
    }
    if (!(state->flags_a8 & 0x04000000U)) {
        return out_angle;
    }
    if (state->flags_a4 & 0x00100000U) {
        state->flags_a4 &= ~0x00100000U;
        return out_angle;
    }

    if (state->flags_a8 & 0x40000000U) {
        probe_range = state->move_speed;
    } else {
        probe_range = state->move_speed * 2.0f;
    }

    probe_yaw = (u16)(state->yaw_b2 + 0x8000);
    probe_dist = probe_range + 0.949999988f;

    probe_dir.x = ((f32)(s16)coss(probe_yaw) / 32768.0f) * probe_dist;
    probe_dir.y = 0.0f;
    probe_dir.z = -((f32)(s16)sins(probe_yaw) / 32768.0f) * probe_dist;

    probe_pos.x = fig->pos.x + probe_dir.x;
    probe_pos.y = fig->pos.y;
    probe_pos.z = fig->pos.z + probe_dir.z;

    GfxRender_Math_0090(&probe_pos, &col);
    state->flags_a8 |= 0x00000001U;

    if (!(state->flags_a8 & 0x80000000U)) {
        state->flags_a8 |= 0x02000000U;
        if (col.hit_flags & 0x20000000U) {
            state->flags_a8 &= ~(0x02000000U | 0x01000000U);
            state->flags_a8 &= ~0x00800000U;

            probe_heights[0] = 9999.90039f;
            probe_heights[1] = 9999.90039f;

            if (col.hit_flags & 0x800U) {
                probe_heights[0] = state->ground_offset + col.height_b;
                state->surface_val = col.slope_b;
            }
            if (col.hit_flags & 0x8000U) {
                probe_heights[1] = state->ground_offset + col.height_a;
                state->surface_val = col.slope_a;
            }

            surface = (col.hit_flags & 0x800U) ? col.surface_b : col.surface_a;
            if (surface != NULL && GfxVfx_Leaf_0181((u8)(*surface)) != 0) {
                probe_heights[0] *= 3.0f;
                state->flags_a8 |= 0x01000000U;
            }

            state->flags_a8 &= ~0x00002000U;
            for (i = 0; i < 2; i++) {
                f32 h = probe_heights[i];

                if (h < -0.00999999978f && h > -70.0f) {
                    best_height = h;
                    if (h > -0.100000001f) {
                        if (col.surface_a == NULL || col.surface_b == NULL) {
                            state->flags_a8 |= 0x00002000U;
                        } else {
                            best_height = 0.0f;
                        }
                    }
                }

                if (h > 0.239999995f && h < 50.0f) {
                    state->flags_a8 |= 0x00800000U;
                    if (h < 25.0f) {
                        state->flags_a8 |= 0x00400000U;
                    }
                    best_height = h;
                }
            }

            if (best_height != 0.0f) {
                out_angle = (s16)(state->yaw_b2 + 0x8000);
                if (best_height >= 6.0f && best_height <= 12.5999994f) {
                    if (Angle_QuantizeQuadrant((s16)(state->yaw_b2 - angle)) == 2) {
                        state->flags_a8 |= 0x00008000U;
                    }
                }
                if (best_height > -70.0f) {
                    state->flags_a8 |= 0x00004000U;
                }
            }

            if ((state->flags_a8 & 0x00002000U) && best_height > -0.100000001f) {
                GfxVfxFloatBits step_bits;

                step_bits.f = state->step_height;
                probe_pos.x = fig->pos.x;
                probe_pos.y = fig->pos.y + 0.200000003f;
                probe_pos.z = fig->pos.z;
                GfxRender_Math_0095(&probe_pos, &probe_dir, step_bits.i, 0, &col);
                if (col.hit_flags & 0x8000U) {
                    state->flags_a8 &= ~(0x00002000U | 0x00004000U);
                }
            }
        }
    }

    return out_angle;
}

f32 GfxVfx_Math_0158(void *out_vec_ptr, void *state_ptr, void *owner_ptr) {
    Vec3f *out_vec = out_vec_ptr;
    GfxVfxMotionState *state = state_ptr;
    GfxVfxOwner *owner = owner_ptr;
    void *sqrt_raw = __osSdkHelper_118;
    GfxVfxSqrtFn calc_sqrt = sqrt_raw;
    GfxVfxOwnerWork *work = owner->work_data;
    GfxVfxWorkOffsetVec *work_vec = work->offset_vec;
    Vec3f offset;
    f32 horiz_speed;
    f32 max_speed;

    state->flags_a8 &= ~0x00000100U;
    if (work_vec != NULL && !(state->flags_a4 & 0x80000000U)) {
        offset.x = work_vec->offset.x;
        offset.y = 0.0f;
        offset.z = work->offset_vec->offset.z;
        if (offset.x != 0.0f || offset.y != 0.0f || offset.z != 0.0f) {
            state->flags_a8 |= 0x00000100U;
        }
    } else {
        state->flags_a4 &= ~0x80000000U;
        offset.z = 0.0f;
        offset.y = 0.0f;
        offset.x = 0.0f;
    }

    Archive_Leaf_0095(out_vec, &state->vel, &offset);
    horiz_speed = calc_sqrt((out_vec->z * out_vec->z) + (out_vec->x * out_vec->x));
    max_speed = state->move_speed * 0.499000013f;

    if (horiz_speed >= max_speed) {
        f32 saved_y = out_vec->y;

        horiz_speed = max_speed;
        Archive_Math_0102(out_vec, out_vec);
        Archive_Leaf_0099(out_vec, out_vec, horiz_speed);
        out_vec->y = saved_y;
    }

    return horiz_speed;
}
