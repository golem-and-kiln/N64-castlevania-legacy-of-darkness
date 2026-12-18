/* Visual effects, camera visibility checks, particle emitters, and scene node helpers. */

#include <math.h>
#include "game_api.h"
#include "gfx/effects_and_particles_kappa.h"

static s16 kappa_atan2_s16(f32 y_val, f32 x_val) {
    return (s16)(atan2f(y_val, x_val) * (32768.0f / 3.14159265f));
}

static u32 kappa_float_to_u16_range(f32 val) {
    if ((val < 0.0f) || (val >= 4294967296.0f)) {
        return 0xFFFFU;
    }
    return (u32)val & 0xFFFFU;
}

void GfxVfx_Step_0196(void *origin) {
    GfxVfx_Leaf_0197(0.0f, 0, origin, 18.0f);
}

void GfxVfx_Leaf_0197(f32 chance_max, s32 effect_param, void *origin_raw, f32 spread) {
    Vec3f *origin = origin_raw;
    Vec3f spawn_pos;
    Vec3f vel;
    Vec3f scale;
    u32 chance_limit = kappa_float_to_u16_range(chance_max);
    u32 half_range;
    u32 full_range;
    f32 quarter_spread;
    f32 scale_val;
    Vec3f *pos_ptr = &spawn_pos;
    void *param_arg = NULL;

    if (CoreObj_Leaf_0102((s32)chance_limit) != 0) {
        return;
    }

    half_range = kappa_float_to_u16_range(spread * 0.5f);
    quarter_spread = spread * 0.25f;
    spawn_pos.x = ((f32)(u32)CoreObj_Leaf_0102((s32)half_range) - quarter_spread) + 1.0f + origin->x;

    full_range = kappa_float_to_u16_range(spread);
    spawn_pos.y = ((f32)(u32)CoreObj_Leaf_0102((s32)full_range) - quarter_spread) + 1.0f + origin->y;
    spawn_pos.z = ((f32)(u32)CoreObj_Leaf_0102((s32)half_range) - quarter_spread) + 1.0f + origin->z;

    scale_val = ((f32)(u32)CoreObj_Leaf_0102((s32)full_range) + quarter_spread) * 0.1f;
    vel.x = 0.0f;
    vel.y = 0.25f;
    vel.z = 0.0f;
    scale.x = scale_val;
    scale.y = scale_val;
    scale.z = scale_val;

    memcpy(&param_arg, &effect_param, sizeof(effect_param));
    WorldCol_Leaf_0048(pos_ptr, &vel, &scale, param_arg, 0x1E);
}

s32 GfxVfx_Leaf_0198(void) {
    s32 night_offset = 0;
    s32 mode_bits;

    if ((gGameState.state_field_2860 >= 18) || (gGameState.state_field_2860 < 6)) {
        night_offset = 1;
    }

    mode_bits = gGameState.state_field_2858 & 0x70;
    if (mode_bits == 0x10) {
        return night_offset;
    }
    if (mode_bits == 0x40) {
        return night_offset + 4;
    }
    return night_offset + 2;
}

s32 GfxVfx_Leaf_0199(s32 addr_offset, s32 segment_index) {
    void *raw = gWorkMem_0426;
    s32 *segment_bases = raw;

    return segment_bases[segment_index] + (addr_offset & 0xFFFFFF);
}

void GfxVfx_Step_0200(void *actor_raw, s16 yaw_fov, s16 pitch_fov) {
    KappaActor *actor = actor_raw;

    GfxVfx_Math_0201(&actor->work_data->base_pos, yaw_fov, pitch_fov);
}

s32 GfxVfx_Math_0201(void *target_raw, s16 yaw_fov, s16 pitch_fov) {
    Vec3f *target_pos = target_raw;
    void *raw_mgr = &gWorkMem_0490;
    KappaCameraMgr **mgr_slot = raw_mgr;
    KappaCameraMgr *cam_mgr = *mgr_slot;
    KappaCameraData *cam = cam_mgr->camera;
    f32 cam_dx;
    f32 cam_dz;
    f32 cam_dist_xz;
    f32 tgt_dx;
    f32 tgt_dz;
    f32 tgt_dist_xz;
    s16 cam_yaw = 0;
    s16 cam_pitch = 0;
    s16 tgt_yaw = 0;
    s16 tgt_pitch = 0;
    s16 dyaw;
    s16 dpitch;

    if ((cam->eye.x != cam->look.x) || (cam->eye.z != cam->look.z)) {
        cam_yaw = kappa_atan2_s16(cam->look.x - cam->eye.x, cam->look.z - cam->eye.z);
    }

    cam_dx = cam->look.x - cam->eye.x;
    cam_dz = cam->look.z - cam->eye.z;
    cam_dist_xz = sqrtf((cam_dx * cam_dx) + (cam_dz * cam_dz));

    if ((cam->eye.y != cam->look.y) || (cam_dist_xz != 0.0f)) {
        cam_pitch = kappa_atan2_s16(cam->look.y - cam->eye.y, cam_dist_xz);
    }

    if ((cam->eye.x != target_pos->x) || (cam->eye.z != target_pos->z)) {
        tgt_yaw = kappa_atan2_s16(target_pos->x - cam->eye.x, target_pos->z - cam->eye.z);
    }

    tgt_dx = target_pos->x - cam->eye.x;
    tgt_dz = target_pos->z - cam->eye.z;
    tgt_dist_xz = sqrtf((tgt_dx * tgt_dx) + (tgt_dz * tgt_dz));

    if ((cam->eye.y != target_pos->y) || (tgt_dist_xz != 0.0f)) {
        tgt_pitch = kappa_atan2_s16(target_pos->y - cam->eye.y, tgt_dist_xz);
    }

    dyaw = (s16)(cam_yaw - tgt_yaw);
    if (dyaw < 0) {
        dyaw = (s16)(-dyaw);
    }

    dpitch = (s16)(cam_pitch - tgt_pitch);
    if (dpitch < 0) {
        dpitch = (s16)(-dpitch);
    }

    if (((yaw_fov / 2) >= dyaw) && ((pitch_fov / 2) >= dpitch)) {
        return 1;
    }
    return 0;
}

s32 GfxVfx_Leaf_0202(void *actor_raw, void *out_pos_raw, void *out_angle_raw) {
    KappaActor *actor = actor_raw;
    Vec3f *out_pos = out_pos_raw;
    u16 *out_angle = out_angle_raw;
    KappaTargetInfo *info = actor->target_info;

    if (info == NULL) {
        return 0;
    }

    *out_pos = info->pos;
    *out_angle = info->angle;
    return 1;
}

void GfxVfx_Step_0203(void *actor_raw) {
    KappaActor *actor = actor_raw;

    if (actor->target_info != NULL) {
        WorldGen_Step_0042(actor_raw);
    }
}

void * GfxVfx_Leaf_0204(void *actor_raw) {
    KappaActor *actor = actor_raw;
    KappaEffectCtrl *ctrl = actor->ctrl;
    void *node_raw = GfxVfx_Step_0008(actor->work_data);
    KappaEffectNode *node = node_raw;

    if (node != NULL) {
        u16 masked_flags;

        ctrl->effect_node = node;
        masked_flags = node->draw_flags & 0xF9FFU;
        node->draw_flags = masked_flags;
        node->draw_flags = masked_flags | 0x0200U;
    }
    return node_raw;
}

void * GfxVfx_Leaf_0205(void *actor_raw, void *model_ptr, f32 scale_x, f32 scale_y, s16 flags) {
    KappaActor *actor = actor_raw;
    KappaEffectCtrl *ctrl = actor->ctrl;
    void *sub_raw = GfxVfx_Step_0010(model_ptr, 1);
    KappaSubEffectNode *sub = sub_raw;

    if (sub != NULL) {
        GfxVfx_Leaf_0014(ctrl->effect_node, sub, (flags | 0xA) & 0xFFFF);
        sub->angle_z = -0x4000;
        sub->scale_x = scale_x;
        sub->scale_y = scale_y;
        sub->offset_x = -1.0f * scale_x;
    }
    return sub_raw;
}

void GfxVfx_Step_0206(void *node_raw, void *addr_ptr) {
    KappaTreeNode *node = node_raw;

    while (node != NULL) {
        if ((node->flags & 0x1008) == 0) {
            node->phys_addr = osVirtualToPhysical(addr_ptr);
        }
        if (node->first_child != NULL) {
            GfxVfx_Step_0206(node->first_child, addr_ptr);
        }
        node = node->next_sibling;
    }
}

s32 GfxVfx_Leaf_0207(void *flags_raw, s32 param) {
    u8 *flags = flags_raw;

    if ((*flags & 2) != 0) {
        return 0;
    }

    return (CoreMath_Step_0081(flags_raw, NULL, NULL, (f32)param, CoreMath_Leaf_0066) != NULL);
}

s32 GfxVfx_Leaf_0208(void *flags_raw, f32 scale) {
    u8 *flags = flags_raw;
    s32 flags_arg = 0;
    void *cb_ptr = NULL;
    s32 (*cb_fn)(void *, s32) = CoreMath_Leaf_0066;

    if ((*flags & 2) != 0) {
        return 0;
    }

    memcpy(&flags_arg, &flags_raw, sizeof(flags_arg));
    memcpy(&cb_ptr, &cb_fn, sizeof(cb_fn));
    return CoreMath_Math_0085(flags_arg, NULL, 0, NULL, scale, cb_ptr);
}

s32 GfxVfx_Math_0209(void *out_pos_raw, void *out_yaw_raw, s32 unused_param, void *actor_raw) {
    Vec3f *out_pos = out_pos_raw;
    s16 *out_yaw = out_yaw_raw;
    KappaActor *actor = actor_raw;
    KappaEffectCtrl *ctrl = actor->ctrl;
    KappaEffectNode *effect_node = ctrl->effect_node;
    s32 active = 0;

    (void)unused_param;
    if ((effect_node != NULL) && (effect_node->active != 0)) {
        KappaActorWork *work = actor->work_data;
        f32 dx;
        f32 dz;

        active = effect_node->active;
        out_pos->x = effect_node->pos.x;
        out_pos->y = effect_node->pos.y;
        out_pos->z = effect_node->pos.z;

        dx = out_pos->x - work->origin.x;
        dz = out_pos->z - work->origin.z;
        if ((dx != 0.0f) || (dz != 0.0f)) {
            *out_yaw = kappa_atan2_s16(-dz, dx);
        } else {
            *out_yaw = 0;
        }

        GfxVfx_Step_0051(effect_node);
        effect_node = ctrl->effect_node;
        effect_node->life = (s16)(effect_node->life - effect_node->decay_step);
        if (effect_node->life <= 0) {
            effect_node->life = 0;
            return -1;
        }
    }
    return active;
}

void GfxVfx_Math_0210(f32 params_val, void *actor_raw) {
    KappaEffectParams *params = NULL;
    KappaActor *actor = actor_raw;
    KappaEffectCtrl *ctrl = actor->ctrl;
    KappaEffectSubState *state = &ctrl->state;
    KappaEffectAnimData *anim = &ctrl->anim;
    KappaActorWork *work = actor->work_data;
    f32 anim_speed = ctrl->anim_speed;
    Vec4f transform_vec = { 0.0f, 0.0f, 0.0f, 0.0f };
    f32 dir_mode;

    memcpy(&params, &params_val, sizeof(params_val));
    ctrl->anim_damp *= 0.1f;

    dir_mode = params->dir_mode;
    if (dir_mode == 0.0f) {
        anim->flags_a4 |= 0x40000000U;
        anim->flags_a8 &= ~0x00004000U;
        dir_mode = params->dir_mode;
    }
    if (dir_mode > 0.0f) {
        anim->flags_a4 &= ~0x40000000U;
        anim->flags_a8 |= 0x00004000U;
        dir_mode = params->dir_mode;
    }
    if (dir_mode < 0.0f) {
        anim->flags_a4 &= ~0x40000000U;
        anim->flags_a8 &= ~0x00004000U;
    }

    if ((state->flags & 0x08000000U) != 0U) {
        state->blend_val = 0.0f;
    }
    if ((state->flags & 0x20000000U) != 0U) {
        anim->flags_a4 |= 0x10000000U;
    }
    if ((state->flags & 0x10000000U) != 0U) {
        anim->flags_a4 |= 0x08000000U;
    }
    if ((state->flags & 0x40000000U) != 0U) {
        anim_speed *= -1.0f;
    }
    if ((state->flags & 0x00200000U) != 0U) {
        anim->flags_a4 |= 0x02000000U;
    }
    if ((state->flags & 0x00020000U) != 0U) {
        anim->flags_a4 |= 0x80000000U;
    }

    if ((anim->flags_a8 & 0x80000000U) != 0U) {
        state->flags |= 0x80000000U;
    }
    if ((anim->flags_a8 & 0x40000000U) != 0U) {
        state->flags |= 0x02000000U;
    }
    if ((anim->flags_a8 & 0x04000000U) != 0U) {
        state->flags |= 0x01400000U;
    }
    if ((anim->flags_a8 & 0x20000000U) != 0U) {
        state->flags |= 0x00800000U;
    }
    if ((anim->flags_a8 & 0x00200000U) != 0U) {
        state->flags |= 0x00100000U;
    }
    if ((anim->flags_a8 & 0x00040000U) != 0U) {
        state->flags |= 0x00080000U;
    }
    if ((anim->flags_a8 & 0x00080000U) != 0U) {
        state->flags |= 0x00040000U;
    }

    state->attr_28 = anim->scale_val;
    state->attr_2C = (f32)anim->rot_z;
    state->attr_30 = anim->rot_x;
    state->attr_32 = anim->rot_y;
    anim->param_c8 = params->val_04;
    anim->param_cc = params->val_08;
    anim->param_c4 = params->val_1C;
    anim->target_ref = params->target_ref;

    if (params->mode_id == 0) {
        params->mode_id = 3;
    }

    if (params->blend_thresh != 0.0f) {
        f64 blend = (f64)state->blend_val;

        anim->flags_a4 &= ~0x00038000U;
        if (blend <= 0.125) {
            anim->flags_a4 |= (3U << 15);
        } else if (blend <= 0.25) {
            anim->flags_a4 |= (2U << 15);
        } else {
            anim->flags_a4 |= (1U << 15);
        }
    }

    if (state->blend_val != 0.0f) {
        f32 cur_speed = state->speed_val;

        state->speed_val = cur_speed + (((params->target_gain * state->blend_val) - cur_speed) * params->lerp_rate);
    } else {
        f32 abs_speed;

        state->speed_val = (f32)((f64)state->speed_val * 0.96);
        if (state->speed_val < 0.0f) {
            state->speed_val = (f32)((f64)state->speed_val * 0.96);
            abs_speed = -state->speed_val;
        } else {
            state->speed_val = (f32)((f64)state->speed_val * 0.96);
            abs_speed = state->speed_val;
        }
        if (abs_speed < 0.1f) {
            state->speed_val = 0.0f;
        }
    }

    if ((state->offset_vec.x + state->offset_vec.y + state->offset_vec.z) == 0.0f) {
        if (params->extra != NULL) {
            if (params->extra->target_pos != NULL) {
                Archive_Leaf_0097(&transform_vec, params->extra->target_pos);
            }
        } else {
            void *raw_target = &gWorkMem_0460;
            KappaGlobalTarget **target_slot = raw_target;
            KappaGlobalTarget *global_target = *target_slot;

            Archive_Leaf_0097(&transform_vec, &global_target->pos);
        }
    } else {
        Archive_Leaf_0097(&transform_vec, &state->offset_vec);
    }

    work->state_id = GfxVfx_Math_0155(anim_speed, state->attr_34, params->mode_id, &transform_vec, anim, actor);
    if ((params->extra != NULL) && ((anim->flags_a8 & 1U) != 0U)) {
        u32 updated = params->extra->flags_2C | 0x10000000U;

        params->extra->flags_2C = updated;
        params->extra->flags_2C = updated & 0xFDFFFFFFU;
    }

    state->blend_val = 6.0f;
    params->mode_id = 0;
    state->attr_34 = work->state_id;
}

void GfxVfx_Leaf_0211(void *obj_raw) {
    CvlObjectNode *obj = obj_raw;
    void *raw_table = gStaticData_0268;
    KappaStateCallback *handlers = raw_table;
    s16 depth = (s16)(obj->state_depth + 1);
    s32 slot_idx = depth * 2;
    u8 handler_id;

    obj->state_depth = depth;
    obj->state_stack[slot_idx]++;
    handler_id = obj->state_stack[slot_idx + 1];
    handlers[handler_id]();
    obj->state_depth = (s16)(obj->state_depth - 1);
}

void GfxVfx_Leaf_0212(void *actor_raw) {
    KappaChainActor *actor = actor_raw;
    KappaChainLink *cur = (actor->ctrl.override_node != NULL)
        ? actor->ctrl.override_node
        : actor->ctrl.fallback_node;

    if (actor->ctrl.target == NULL) {
        if (cur != NULL) {
            KappaChainLink *next = cur->next;

            while ((next != NULL) && ((next->flags & 0x1000) == 0)) {
                cur = next;
                next = next->next;
            }
            if ((cur->next != NULL) && ((cur->next->flags & 0x1000) != 0)) {
                actor->ctrl.target = cur->next;
            }
        }
    }

    if (((actor->ctrl.flags & 0x800U) == 0U) && (actor->ctrl.target != NULL)) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}
