/* Visual effects helpers for hierarchical joint aiming, angle clamping, state dispatch, and ribbon display-list setup. */

#include "game_api.h"
#include "gfx/effects_and_particles_lambda.h"

#define GFX_DEG_TO_BINANGLE 182.044449f
#define GFX_RATE_PERCENT    0.00999999978f

static s16 GfxVfx_ComputePitchToTarget(const Vec3f *target, const Vec3f *origin, s16 yaw_diff, s16 bias) {
    void *raw_sqrt = __osSdkHelper_118;
    f32 (*calc_sqrt)(f32) = raw_sqrt;
    Vec3f delta;
    f32 dx = target->x - origin->x;
    f32 dz = target->z - origin->z;
    s16 pitch = 0;
    s32 sign;

    delta.x = calc_sqrt((dz * dz) + (dx * dx));
    delta.y = 0.0f;
    delta.z = target->y - origin->y;
    Archive_Math_0102(&delta, &delta);
    Archive_Leaf_0099(&delta, &delta, 100.0f);
    if ((delta.x != 0.0f) || (delta.z != 0.0f)) {
        pitch = (s16)CoreObj_Leaf_0110((s32)delta.z, (s32)delta.x);
    }
    sign = ((s16)(yaw_diff + 0x4000) > 0) ? -1 : 1;
    return (s16)((sign * pitch) - bias);
}

static void GfxVfx_ApplyAuxPitchComp(GfxVfxAimWork *aim, s16 delta) {
    GfxVfxJointNode *joint_b = (aim->aux_joint_b != NULL) ? aim->aux_joint_b : aim->secondary_joint->next;
    GfxVfxJointNode *joint_a = (aim->aux_joint_a != NULL) ? aim->aux_joint_a : aim->secondary_joint->next->next;

    joint_b->rot[2] += delta;
    joint_a->rot[2] += delta;
}

static s16 GfxVfx_UpdateAimAxis(
    s16 *offset_ptr,
    GfxVfxJointNode *joint,
    u8 axis,
    s16 current_angle,
    s16 target_angle,
    s16 turn_rate,
    f32 scale_factor,
    s16 base_rate,
    s16 speed_mult,
    u8 limit_deg,
    u32 invert_flag)
{
    s32 sign = (invert_flag != 0U) ? -1 : 1;
    s16 max_step = (s16)(((s16)((f32)turn_rate * GFX_RATE_PERCENT * scale_factor) + base_rate) * speed_mult);
    s32 half_limit = limit_deg / 2;
    s16 min_angle = (s16)((s32)((0x168 - half_limit) * GFX_DEG_TO_BINANGLE));
    s16 max_angle = (s16)((s32)(half_limit * GFX_DEG_TO_BINANGLE));
    s16 step = GfxVfx_Leaf_0215(current_angle, target_angle, max_step);
    s16 clamped = GfxVfx_Leaf_0216(offset_ptr, step, min_angle, max_angle);

    joint->rot[axis] += (s16)(clamped * sign);
    return clamped;
}

void GfxVfx_Math_0213(void *ctx) {
    GfxVfxAimObject *obj = ctx;
    GfxVfxAimWork *aim = &obj->aim;
    GfxVfxJointNode *base_joint = aim->base_joint;
    s16 base_yaw;
    s16 base_pitch;
    s16 speed_mult;
    Vec3f *target_pos;
    Vec3f delta;
    s16 target_yaw;
    s16 target_primary_yaw;
    s16 target_secondary_pitch;
    s16 target_primary_pitch;
    s16 yaw_diff;
    s16 delta_sec_yaw = 0;
    s16 delta_sec_pitch = 0;
    s32 i;

    base_yaw = base_joint->rot[1];
    base_pitch = base_joint->rot[2];
    speed_mult = (aim->aim_flags & 1U) ? 2 : 1;

    target_pos = aim->target_pos;
    if (base_joint == NULL) {
        obj->callback(ctx);
        return;
    }

    delta.x = target_pos->x - base_joint->world_pos.x;
    delta.y = 0.0f;
    delta.z = target_pos->z - base_joint->world_pos.z;
    Archive_Math_0102(&delta, &delta);
    Archive_Leaf_0099(&delta, &delta, 100.0f);
    if ((delta.x != 0.0f) || (delta.z != 0.0f)) {
        target_yaw = (s16)CoreObj_Leaf_0110((s32)(-delta.z), (s32)delta.x);
    } else {
        target_yaw = 0;
    }

    target_primary_yaw = (s16)(target_yaw - aim->angle_state[GFX_AIM_PRI_YAW_BIAS]);
    target_yaw = (s16)(target_yaw - aim->angle_state[GFX_AIM_SEC_YAW_BIAS]);
    yaw_diff = (s16)(target_yaw - base_yaw);

    target_secondary_pitch = GfxVfx_ComputePitchToTarget(
        target_pos, &aim->secondary_joint->world_pos, yaw_diff, aim->angle_state[GFX_AIM_SEC_PITCH_BIAS]);
    target_primary_pitch = GfxVfx_ComputePitchToTarget(
        target_pos, &aim->primary_joint->world_pos, yaw_diff, aim->angle_state[GFX_AIM_PRI_PITCH_BIAS]);

    aim->aim_flags &= ~0x180U;
    if ((s16)(yaw_diff + 0x4000) < 0) {
        aim->aim_flags |= 0x100U;
    }
    if (target_pos->y < base_joint->world_pos.y) {
        aim->aim_flags |= 0x80U;
    }
    if (!(aim->aim_flags & 0x1000U) && (GfxVfx_Leaf_0214(ctx) == aim->last_joint_checksum)) {
        aim->aim_flags |= 0x20U;
    }

    if (aim->aim_flags & 0x20U) {
        aim->secondary_joint->rot[1] += aim->angle_state[GFX_AIM_SEC_YAW_OFF];
        aim->secondary_joint->rot[2] -= aim->angle_state[GFX_AIM_SEC_PITCH_OFF];
        aim->primary_joint->rot[0] -= aim->angle_state[GFX_AIM_PRI_YAW_OFF];
        aim->primary_joint->rot[2] -= aim->angle_state[GFX_AIM_PRI_PITCH_OFF];
        if (aim->angle_state[GFX_AIM_AUX_PITCH_COMP] != 0) {
            GfxVfx_ApplyAuxPitchComp(aim, (s16)(-aim->angle_state[GFX_AIM_AUX_PITCH_COMP]));
            aim->angle_state[GFX_AIM_AUX_PITCH_COMP] = 0;
        }
        aim->aim_flags &= ~0x20U;
    }

    if (!(aim->aim_flags & 8U)) {
        if (!(aim->aim_flags & 0x80000000U)) {
            s32 half_sec_yaw = aim->secondary_yaw_limit_deg / 2;
            u32 combined_yaw = (u16)(aim->angle_state[GFX_AIM_SEC_YAW_OFF] + aim->angle_state[GFX_AIM_PRI_YAW_OFF]);
            u32 upper_limit = (u32)((0x168 - half_sec_yaw) * GFX_DEG_TO_BINANGLE) & 0xFFFFU;
            u32 lower_limit = (u32)(half_sec_yaw * GFX_DEG_TO_BINANGLE) & 0xFFFFU;
            s16 cur_pri_yaw = (s16)(aim->angle_state[GFX_AIM_PRI_YAW_OFF] + base_yaw);

            aim->aim_flags &= ~0x4000U;
            if ((upper_limit >= combined_yaw) && (combined_yaw >= lower_limit)) {
                GfxVfx_UpdateAimAxis(
                    &aim->angle_state[GFX_AIM_PRI_YAW_OFF], aim->primary_joint, aim->primary_yaw_axis,
                    cur_pri_yaw, target_primary_yaw, aim->turn_rate, 364.0f, 0x16C, speed_mult,
                    aim->primary_yaw_limit_deg, aim->aim_flags & 0x08000000U);
            } else {
                GfxVfx_UpdateAimAxis(
                    &aim->angle_state[GFX_AIM_PRI_YAW_OFF], aim->primary_joint, aim->primary_yaw_axis,
                    cur_pri_yaw, base_yaw, aim->turn_rate, 182.0f, 0xB6, speed_mult,
                    aim->primary_yaw_limit_deg, aim->aim_flags & 0x08000000U);
            }
        }

        if (!(aim->aim_flags & 0x20000000U)) {
            s32 active = ((s16)(yaw_diff + 0x4000) < 0) ? 0 : 1;
            s16 cur_sec_yaw = (s16)((active * (aim->angle_state[GFX_AIM_SEC_YAW_OFF] + aim->angle_state[GFX_AIM_PRI_YAW_OFF])) + base_yaw);

            aim->aim_flags &= ~0x10000U;
            delta_sec_yaw = cur_sec_yaw;
            GfxVfx_UpdateAimAxis(
                &aim->angle_state[GFX_AIM_SEC_YAW_OFF], aim->secondary_joint, aim->secondary_yaw_axis,
                cur_sec_yaw, target_yaw, aim->turn_rate, 910.0f, 0x38E, speed_mult,
                aim->secondary_yaw_limit_deg, aim->aim_flags & 0x02000000U);
            delta_sec_yaw -= target_yaw;
        }

        if ((aim->aim_flags & 0x20100U) != 0x20100U) {
            if (!(aim->aim_flags & 0x40000000U)) {
                aim->aim_flags &= ~0x2000U;
                GfxVfx_UpdateAimAxis(
                    &aim->angle_state[GFX_AIM_PRI_PITCH_OFF], aim->primary_joint, aim->primary_pitch_axis,
                    (s16)(aim->angle_state[GFX_AIM_PRI_PITCH_OFF] + base_pitch), target_primary_pitch,
                    aim->turn_rate, 182.0f, 0xB6, speed_mult,
                    aim->primary_pitch_limit_deg, aim->aim_flags & 0x04000000U);
            }
            if (!(aim->aim_flags & 0x10000000U)) {
                s16 cur_sec_pitch = (s16)(aim->angle_state[GFX_AIM_SEC_PITCH_OFF] + aim->angle_state[GFX_AIM_PRI_PITCH_OFF] + base_pitch);

                aim->aim_flags &= ~0x8000U;
                delta_sec_pitch = cur_sec_pitch;
                GfxVfx_UpdateAimAxis(
                    &aim->angle_state[GFX_AIM_SEC_PITCH_OFF], aim->secondary_joint, aim->secondary_pitch_axis,
                    cur_sec_pitch, target_secondary_pitch, aim->turn_rate, 364.0f, 0x16C, speed_mult,
                    aim->secondary_pitch_limit_deg, aim->aim_flags & 0x01000000U);
                delta_sec_pitch -= target_secondary_pitch;
            }
        } else {
            aim->aim_flags |= 0xA000U;
        }
    } else if (aim->aim_flags & 4U) {
        aim->aim_flags |= 0x1E000U;
    } else {
        aim->aim_flags &= ~0x1E000U;
        for (i = 0; i < 10; i++) {
            aim->angle_state[i] = 0;
        }
    }

    if ((aim->aim_flags & (CVL_FLAG_HIGH_BIT32 | 0x4000U)) == 0x4000U) {
        GfxVfx_UpdateAimAxis(
            &aim->angle_state[GFX_AIM_PRI_YAW_OFF], aim->primary_joint, aim->primary_yaw_axis,
            (s16)(aim->angle_state[GFX_AIM_PRI_YAW_OFF] + base_yaw), base_yaw,
            aim->turn_rate, 364.0f, 0x16C, speed_mult,
            aim->primary_yaw_limit_deg, aim->aim_flags & 0x08000000U);
    }

    if ((aim->aim_flags & 0x20010000U) == 0x10000U) {
        s16 cur_sec_yaw = (s16)(aim->angle_state[GFX_AIM_SEC_YAW_OFF] + aim->angle_state[GFX_AIM_PRI_YAW_OFF] + base_yaw);

        delta_sec_yaw = cur_sec_yaw;
        GfxVfx_UpdateAimAxis(
            &aim->angle_state[GFX_AIM_SEC_YAW_OFF], aim->secondary_joint, aim->secondary_yaw_axis,
            cur_sec_yaw, base_yaw, aim->turn_rate, 910.0f, 0x38E, speed_mult,
            aim->secondary_yaw_limit_deg, aim->aim_flags & 0x02000000U);
        delta_sec_yaw -= base_yaw;
    }

    if ((aim->aim_flags & 0x40002000U) == 0x2000U) {
        GfxVfx_UpdateAimAxis(
            &aim->angle_state[GFX_AIM_PRI_PITCH_OFF], aim->primary_joint, aim->primary_pitch_axis,
            (s16)(aim->angle_state[GFX_AIM_PRI_PITCH_OFF] + base_pitch), base_pitch,
            aim->turn_rate, 182.0f, 0xB6, speed_mult,
            aim->primary_pitch_limit_deg, aim->aim_flags & 0x04000000U);
    }

    if ((aim->aim_flags & 0x10008000U) == 0x8000U) {
        s16 cur_sec_pitch = (s16)(aim->angle_state[GFX_AIM_SEC_PITCH_OFF] + aim->angle_state[GFX_AIM_PRI_PITCH_OFF] + base_pitch);

        delta_sec_pitch = cur_sec_pitch;
        GfxVfx_UpdateAimAxis(
            &aim->angle_state[GFX_AIM_SEC_PITCH_OFF], aim->secondary_joint, aim->secondary_pitch_axis,
            cur_sec_pitch, base_pitch, aim->turn_rate, 364.0f, 0x16C, speed_mult,
            aim->secondary_pitch_limit_deg, aim->aim_flags & 0x01000000U);
        delta_sec_pitch -= base_pitch;
    }

    aim->aim_flags &= ~0x40U;
    if ((delta_sec_yaw + delta_sec_pitch) != 0) {
        aim->aim_flags |= 0x40U;
    }

    if (!(aim->aim_flags & 0x40000200U)) {
        aim->angle_state[GFX_AIM_AUX_PITCH_COMP] = -aim->angle_state[GFX_AIM_PRI_PITCH_OFF];
        GfxVfx_ApplyAuxPitchComp(aim, aim->angle_state[GFX_AIM_AUX_PITCH_COMP]);
    }

    if (!(aim->aim_flags & 0x1000U)) {
        aim->last_joint_checksum = GfxVfx_Leaf_0214(ctx);
    }
}

s32 GfxVfx_Leaf_0214(void *ctx) {
    GfxVfxAimObject *obj = ctx;
    GfxVfxAimWork *aim = &obj->aim;
    GfxVfxJointNode *primary = aim->primary_joint;
    GfxVfxJointNode *secondary = aim->secondary_joint;
    s32 checksum = 0;
    s32 axis;

    for (axis = 0; axis < 3; axis++) {
        if (primary != NULL) {
            checksum += primary->rot[axis] + (s16)((s32)primary->pos[axis]);
        }
        if (secondary != NULL) {
            GfxVfxJointNode *child = secondary->next;

            checksum += secondary->rot[axis] + (s16)((s32)secondary->pos[axis]);
            if (child != NULL) {
                GfxVfxJointNode *grandchild = child->next;

                checksum += child->rot[axis] + (s16)((s32)child->pos[axis]);
                if (grandchild != NULL) {
                    checksum += grandchild->rot[axis] + (s16)((s32)grandchild->pos[axis]);
                }
            }
        }
    }

    return checksum;
}

s16 GfxVfx_Leaf_0215(s16 current, s16 target, s16 max_step) {
    s16 diff;
    s16 step;

    if ((target != current) && (max_step != 0)) {
        diff = target - current;
        if (((u16)diff) < 0x8000U) {
            if ((s16)((current + max_step) - target) < 0) {
                return (s16)(((f32)max_step * 0.0f) + (f32)max_step);
            }
            return diff;
        }
        step = current - target;
        if ((s16)((current - max_step) - target) > 0) {
            step = (s16)(((f32)max_step * 0.0f) + (f32)max_step);
        }
        return (s16)(-step);
    }

    return 0;
}

s16 GfxVfx_Leaf_0216(void *value_ptr, s16 delta, s16 min_val, s16 max_val) {
    s16 *value = value_ptr;
    s16 cur = *value;
    s16 next = (s16)(cur + delta);
    u16 offset = (u16)(next - min_val);
    u16 range = (u16)(max_val - min_val);

    if (offset <= range) {
        *value = next;
    } else if (cur >= 0) {
        *value = max_val;
    } else {
        *value = min_val;
    }

    return *value;
}

void GfxVfx_Leaf_0217(void *ctx) {
    CvlObjectNode *obj = ctx;
    void *raw_table = &gStaticData_0272;
    GfxVfxStateHandler *handlers = raw_table;
    s16 depth = obj->state_depth + 1;
    s32 slot_base = depth * 2;
    u8 handler_id;

    obj->state_depth = depth;
    obj->state_stack[slot_base] += 1;
    handler_id = obj->state_stack[slot_base + 1];
    handlers[handler_id](ctx);
    obj->state_depth -= 1;
}

void GfxVfx_Step_0218(void *ctx) {
    GfxVfxRibbonObject *obj = ctx;
    GfxVfxRibbonWork *work = &obj->work;
    GfxVfxRibbonFigure *fig = obj->figure;
    void *raw_dlist_alloc = CoreObj_Step_0068;
    void *(*alloc_dlist_buf)(void *, u32, s32, s32) = raw_dlist_alloc;
    void *raw_gfx_alloc = CoreObj_Step_0066;
    s32 (*alloc_gfx_buf)(void *, s32, u32, s32) = raw_gfx_alloc;
    GfxVfxDlistTable *dlist_table;
    GfxVfxCmd *dl_ptrs[3];
    s32 buf_idx;
    s32 buf_count;
    u8 clamped_seg;

    if (work->trail_length == 0U) {
        work->trail_length += 1U;
    }
    clamped_seg = (work->segment_count >= 0x10U) ? 0x0FU : work->segment_count;
    if (clamped_seg == 0U) {
        work->segment_count = 1U;
    }

    work->vtx_alloc_size = ((work->segment_count * 0x24U) + 0x24U) * work->trail_length;
    fig->flags_00 |= 0x8200U;
    fig->flags_02 |= 0x1880U;
    fig->data_phys_addr = osVirtualToPhysical(&gStaticData_0271);

    dlist_table = alloc_dlist_buf(ctx, 0U, (work->segment_count * 0x28) + 0x40, 0);
    if (dlist_table == NULL) {
        obj->callback(ctx);
        return;
    }

    fig->dlist_table = dlist_table;
    if (alloc_gfx_buf(ctx, 0, (work->segment_count * 2U * 0x10U) + 0x20U, 1) == 0) {
        obj->callback(ctx);
        return;
    }
    if (alloc_gfx_buf(ctx, 0, work->vtx_alloc_size, 2) == 0) {
        obj->callback(ctx);
        return;
    }

    dl_ptrs[0] = dlist_table->ptrs[gGameState.state_field_002C];
    dl_ptrs[1] = dlist_table->ptrs[gGameState.state_field_002E];
    buf_count = gGameState.state_field_0024;
    if (buf_count == 3) {
        dl_ptrs[2] = dlist_table->ptrs[gGameState.state_field_0030];
    }

    for (buf_idx = 0; buf_idx < buf_count; buf_idx++) {
        GfxVfxCmd *cmd = dl_ptrs[buf_idx];
        s32 vtx_count = (work->segment_count * 2) + 2;
        s32 tri_limit = work->segment_count * 2;
        s32 tri_idx;

        cmd->w0 = 0xE7000000U;
        cmd->w1.addr = NULL;
        cmd++;

        cmd->w0 = (((u32)vtx_count & 0xFFU) << 12) | 0x01000000U | (((u32)vtx_count & 0x7FU) * 2U);
        cmd->w1.addr = cmd + work->segment_count + 3;
        cmd++;

        for (tri_idx = 0; tri_idx < tri_limit; tri_idx = (tri_idx + 2) & 0xFFFF) {
            s32 v_base = tri_idx * 2;
            u32 v0 = (u32)v_base & 0xFFU;
            u32 v1 = (u32)(v_base + 2) & 0xFFU;
            u32 v2 = (u32)(v_base + 4) & 0xFFU;
            u32 v3 = (u32)(v_base + 6) & 0xFFU;

            cmd->w0 = (v0 << 16) | (v2 << 8) | v1 | 0x06000000U;
            cmd->w1.word = (v1 << 16) | (v2 << 8) | v3;
            cmd++;
        }

        cmd->w0 = 0xD9FFFFFFU;
        cmd->w1.word = 0x00010000U;
        cmd++;

        cmd->w0 = 0xDF000000U;
        cmd->w1.addr = NULL;
        cmd++;
    }

    void *raw_init_stack = CoreObj_Leaf_0039;
    void (*init_state_stack)(void *, void *) = raw_init_stack;

    work->state_flag_33 = 0;
    work->render_flags &= 0xF0E7U;
    work->state_flag_31 = work->state_flag_33;
    init_state_stack(&obj->state_stack[0], &obj->state_depth);
    GfxVfx_Math_0219(ctx);
}
