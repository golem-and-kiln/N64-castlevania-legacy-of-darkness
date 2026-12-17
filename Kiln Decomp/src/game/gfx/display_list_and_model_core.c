/* Core model animation channel dispatch, bone IK/transform helpers, and input/trail utilities. */

#include <string.h>
#include "game_api.h"
#include "gfx/display_list_and_model_core.h"

static GfxModelAnimChannel *GfxModel_PrepareAnimChannel(void *channel_base, void *anim_source,
                                                       s32 anim_id, s32 *out_param_a,
                                                       void **out_param_b,
                                                       GfxModelAnimSlot **out_active) {
    GfxModelAnimChannel *channels = channel_base;
    GfxModelAnimSlot *active = &channels->slots[channels->flags & 1U];
    s32 slot_index;

    CoreMath_Math_0089(active->anim_source, active->anim_id, &active->param_a, &active->param_b);
    slot_index = CoreMath_Math_0089(anim_source, anim_id, out_param_a, out_param_b);
    *out_active = active;
    return &channels[slot_index];
}

static s32 GfxModel_ShouldUsePrimaryInterp(const GfxModelAnimSlot *active,
                                           const GfxModelBoneNode *bone) {
    const GfxModelBoneNode *target = bone->parent->parent->child;

    if ((active->slot_flags & 0x10U) != 0U) {
        return (target->child->rot_z - target->rot_z) < 0;
    }
    return (target->rot_z - target->child->rot_z) > 0;
}

static void *GfxModel_DispatchInterpWithCallbacks(void *channel_base, void *bone_ptr,
                                                  void *anim_source, s32 anim_id, s32 param_bits,
                                                  void *primary_cb, void *secondary_cb) {
    GfxModelAnimSlot *active = NULL;
    s32 param_a = 0;
    void *param_b = NULL;
    GfxModelAnimChannel *target_channel =
        GfxModel_PrepareAnimChannel(channel_base, anim_source, anim_id, &param_a, &param_b, &active);
    const GfxModelBoneNode *bone = bone_ptr;
    f32 blend = 0.0f;
    GfxModelAnimSlot *result;

    memcpy(&blend, &param_bits, sizeof(blend));
    if (GfxModel_ShouldUsePrimaryInterp(active, bone)) {
        result = CoreMath_Step_0082(target_channel, param_a, param_b, blend, primary_cb);
    } else {
        void *param_a_ptr = NULL;

        memcpy(&param_a_ptr, &param_a, sizeof(param_a));
        result = CoreMath_Step_0081(target_channel, param_a_ptr, param_b, blend, secondary_cb);
    }
    if (result != NULL) {
        result->anim_source = anim_source;
        result->anim_id = anim_id;
    }
    return result;
}

static u16 GfxModel_SwapDirectionBits(u16 source_mask, u16 base_mask) {
    u16 remapped = 0U;

    if ((source_mask & 0x0008U) != 0U) {
        remapped |= 0x2000U;
    }
    if ((source_mask & 0x2000U) != 0U) {
        remapped |= 0x0008U;
    }
    return (u16)((base_mask & 0xDFF7U) | remapped);
}

static u16 GfxModel_RemapButtonMaskMode2(u16 source_mask) {
    u16 remapped = 0U;

    if ((source_mask & 0x2000U) != 0U) {
        remapped |= 0x4000U;
    }
    if ((source_mask & 0x4000U) != 0U) {
        remapped |= 0x0002U;
    }
    if ((source_mask & 0x0002U) != 0U) {
        remapped |= 0x0004U;
    }
    if ((source_mask & 0x8000U) != 0U) {
        remapped |= 0x8000U;
    }
    if ((source_mask & 0x0004U) != 0U) {
        remapped |= 0x0010U;
    }
    if ((source_mask & 0x0010U) != 0U) {
        remapped |= 0x2000U;
    }
    if ((source_mask & 0x0001U) != 0U) {
        remapped |= 0x0001U;
    }
    if ((source_mask & 0x0008U) != 0U) {
        remapped |= 0x0008U;
    }
    if ((source_mask & 0x0020U) != 0U) {
        remapped |= 0x0020U;
    }
    return remapped;
}

void *GfxModel_Step_0001(void *channel_base, void *anim_source, s32 anim_id, s32 param_bits) {
    GfxModelAnimChannel *channels = channel_base;
    GfxModelAnimSlot *active = NULL;
    s32 param_a = 0;
    void *param_b = NULL;
    GfxModelAnimChannel *target_channel =
        GfxModel_PrepareAnimChannel(channel_base, anim_source, anim_id, &param_a, &param_b, &active);
    GfxModelAnimSlot *result = NULL;

    if ((channels->flags & 2U) == 0U) {
        f32 blend = 0.0f;
        GfxModelStepCallbackFn callback_fn = CoreMath_Step_0078;
        void *callback_ptr = NULL;

        memcpy(&blend, &param_bits, sizeof(blend));
        memcpy(&callback_ptr, &callback_fn, sizeof(callback_fn));
        result = CoreMath_Step_0082(target_channel, param_a, param_b, blend, callback_ptr);
    }
    if (result != NULL) {
        result->anim_source = anim_source;
        result->anim_id = anim_id;
    }
    return result;
}

void *GfxModel_Step_0002(void *channel_base, void *anim_source, s32 anim_id, s32 param_bits) {
    GfxModelAnimChannel *channels = channel_base;
    GfxModelAnimSlot *active = NULL;
    s32 param_a = 0;
    void *param_b = NULL;
    GfxModelAnimChannel *target_channel =
        GfxModel_PrepareAnimChannel(channel_base, anim_source, anim_id, &param_a, &param_b, &active);
    GfxModelAnimSlot *result = NULL;

    if ((channels->flags & 2U) == 0U) {
        f32 blend = 0.0f;

        memcpy(&blend, &param_bits, sizeof(blend));
        result = CoreMath_Step_0080(target_channel, param_a, param_b, blend);
    }
    if (result != NULL) {
        result->anim_source = anim_source;
        result->anim_id = anim_id;
    }
    return result;
}

void *GfxModel_Step_0003(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         s32 param_bits) {
    GfxModelAnimSlot *active = NULL;
    s32 param_a = 0;
    void *param_b = NULL;
    GfxModelAnimChannel *target_channel =
        GfxModel_PrepareAnimChannel(channel_base, anim_source, anim_id, &param_a, &param_b, &active);
    const GfxModelBoneNode *bone = bone_ptr;
    f32 blend = 0.0f;
    GfxModelAnimSlot *result;

    memcpy(&blend, &param_bits, sizeof(blend));
    if (GfxModel_ShouldUsePrimaryInterp(active, bone)) {
        result = CoreMath_Step_0080(target_channel, param_a, param_b, blend);
    } else {
        void *param_a_ptr = NULL;

        memcpy(&param_a_ptr, &param_a, sizeof(param_a));
        result = CoreMath_Step_0079(target_channel, param_a_ptr, param_b, blend);
    }
    if (result != NULL) {
        result->anim_source = anim_source;
        result->anim_id = anim_id;
    }
    return result;
}

void *GfxModel_Step_0004(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         s32 param_bits) {
    GfxModelLeafCallbackFn callback_fn = CoreMath_Leaf_0066;
    void *callback_ptr = NULL;

    memcpy(&callback_ptr, &callback_fn, sizeof(callback_fn));
    return GfxModel_DispatchInterpWithCallbacks(channel_base, bone_ptr, anim_source, anim_id,
                                                param_bits, callback_ptr, callback_ptr);
}

void *GfxModel_Step_0005(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         s32 param_bits) {
    GfxModelStepCallbackFn primary_fn = CoreMath_Step_0077;
    GfxModelStepCallbackFn secondary_fn = CoreMath_Step_0076;
    void *primary_ptr = NULL;
    void *secondary_ptr = NULL;

    memcpy(&primary_ptr, &primary_fn, sizeof(primary_fn));
    memcpy(&secondary_ptr, &secondary_fn, sizeof(secondary_fn));
    return GfxModel_DispatchInterpWithCallbacks(channel_base, bone_ptr, anim_source, anim_id,
                                                param_bits, primary_ptr, secondary_ptr);
}

void *GfxModel_Step_0006(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         s32 param_bits) {
    GfxModelStepCallbackFn callback_fn = CoreMath_Step_0078;
    void *callback_ptr = NULL;

    memcpy(&callback_ptr, &callback_fn, sizeof(callback_fn));
    return GfxModel_DispatchInterpWithCallbacks(channel_base, bone_ptr, anim_source, anim_id,
                                                param_bits, callback_ptr, callback_ptr);
}

void *GfxModel_Math_0007(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         f32 blend) {
    const GfxModelAnimChannel *channels = channel_base;
    s32 blend_bits = 0;

    if ((channels->flags & 2U) != 0U) {
        return NULL;
    }
    memcpy(&blend_bits, &blend, sizeof(blend_bits));
    return GfxModel_Step_0003(channel_base, bone_ptr, anim_source, anim_id, blend_bits);
}

void *GfxModel_Math_0008(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         f32 blend) {
    const GfxModelAnimChannel *channels = channel_base;
    s32 blend_bits = 0;

    if ((channels->flags & 2U) != 0U) {
        return NULL;
    }
    memcpy(&blend_bits, &blend, sizeof(blend_bits));
    return GfxModel_Step_0004(channel_base, bone_ptr, anim_source, anim_id, blend_bits);
}

void *GfxModel_Math_0009(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         f32 blend) {
    const GfxModelAnimChannel *channels = channel_base;
    s32 blend_bits = 0;

    if ((channels->flags & 2U) != 0U) {
        return NULL;
    }
    memcpy(&blend_bits, &blend, sizeof(blend_bits));
    return GfxModel_Step_0005(channel_base, bone_ptr, anim_source, anim_id, blend_bits);
}

void *GfxModel_Math_0010(void *channel_base, void *bone_ptr, void *anim_source, s32 anim_id,
                         f32 blend) {
    const GfxModelAnimChannel *channels = channel_base;
    s32 blend_bits = 0;

    if ((channels->flags & 2U) != 0U) {
        return NULL;
    }
    memcpy(&blend_bits, &blend, sizeof(blend_bits));
    return GfxModel_Step_0006(channel_base, bone_ptr, anim_source, anim_id, blend_bits);
}

s32 GfxModel_Step_0011(void) {
    void *gs_raw = &gGameState;
    GfxModelGameState *gs = gs_raw;
    void *table_raw = gStaticData_0078;
    GfxModelAssetLoadEntry * const *char_tables = table_raw;
    GfxModelAssetLoadEntry *first_entry = char_tables[gs->char_overlay_index];
    GfxModelAssetLoadEntry *entry = first_entry;
    void *dma_queue = NULL;

    for (;;) {
        s32 asset_id = (s32)(entry->descriptor & 0x0FFFFFFFU);

        gs->asset_handles[asset_id] = 0;
        Archive_Step_0035(asset_id);
        if ((entry->descriptor & 0x40000000U) != 0U) {
            break;
        }
        entry++;
    }

    memcpy(&dma_queue, &gPiDmaQueue, sizeof(gPiDmaQueue));
    return Archive_Step_0046(dma_queue, first_entry, 8, gWorkMem_0465);
}

s32 GfxModel_Math_0012(s32 controller_idx) {
    void *gs_raw = &gGameState;
    GfxModelGameState *gs = gs_raw;
    void *input_raw = gWorkMem_0110;
    GfxModelInputState *input = input_raw;
    GfxModelPadRecord pad_copy;

    CoreObj_Leaf_0011(&gs->pad_records[controller_idx], &pad_copy, (u32)sizeof(pad_copy));
    if (gs->invert_stick_timer != 0) {
        gs->invert_stick_timer--;
        pad_copy.stick_x = (s16)(-pad_copy.stick_x);
    }

    switch (gs->button_remap_mode) {
    case GFX_MODEL_REMAP_MODE_0:
        break;
    case GFX_MODEL_REMAP_MODE_1:
        pad_copy.buttons_pressed = GfxModel_SwapDirectionBits(gGameState.state_field_0538, pad_copy.buttons_pressed);
        pad_copy.buttons_held = GfxModel_SwapDirectionBits(gGameState.state_field_0536, pad_copy.buttons_held);
        break;
    case GFX_MODEL_REMAP_MODE_2:
        pad_copy.buttons_pressed = GfxModel_RemapButtonMaskMode2(gGameState.state_field_0538);
        pad_copy.buttons_held = GfxModel_RemapButtonMaskMode2(gGameState.state_field_0536);
        break;
    }

    InputSave_Math_0053(gWorkMem_0110, &pad_copy);

    if ((gs->player_flags_node != NULL) && ((gs->player_flags_node->flags & 0x1000U) != 0U)) {
        const GfxModelPlayerAction *action = gs->player_actor->action;
        s32 action_id = action->action_id;

        if ((gs->lock_input_flag != 0) || ((action_id == 0x18) && (action->sub_id == 9))) {
            input->buttons_pressed = 0U;
            input->buttons_held = 0U;
            input->stick_mag = 0.0f;
            action = gs->player_actor->action;
            action_id = action->action_id;
        }
        if ((action_id == 0x31) && (action->sub_id == 0)) {
            input->buttons_held &= 0xFFEFU;
            input->buttons_pressed &= 0xFFEFU;
        }
        if ((*gs->player_state_flags & 0x04000000U) != 0U) {
            input->buttons_held &= 0xBFFFU;
            input->buttons_pressed &= 0xBFFFU;
        }
    }
    return 0;
}

void GfxModel_Leaf_0013(void *counter_ptr) {
    void *input_raw = gWorkMem_0110;
    const GfxModelInputState *input = input_raw;
    s16 *counter = counter_ptr;
    f64 stick_len = (f64)__osSdkHelper_118((input->raw_stick_x * input->raw_stick_x) +
                                           (input->raw_stick_z * input->raw_stick_z));

    if (stick_len > 1.2) {
        *counter -= 3;
    } else if (stick_len > 0.6) {
        *counter -= 2;
    } else {
        *counter -= 1;
    }
}

s32 GfxModel_Leaf_0014(void) {
    void *gs_raw = &gGameState;
    GfxModelGameState *gs = gs_raw;
    s16 write_idx;
    Vec3f *entry;

    if ((u16)gs->trail_count < 0x1EU) {
        gs->trail_count++;
    }
    write_idx = gs->trail_write_idx;
    gs->trail_write_idx = (s16)(write_idx + 1);
    entry = &gs->trail_positions[write_idx];
    if ((u16)gs->trail_write_idx >= 0x1EU) {
        gs->trail_write_idx = 0;
    }
    entry->x = gs->player_body->pos.x;
    entry->y = gs->player_body->pos.y;
    entry->z = gs->player_body->pos.z;
    return 0;
}

void *GfxModel_Leaf_0015(s32 age_index) {
    void *gs_raw = &gGameState;
    GfxModelGameState *gs = gs_raw;
    s16 write_idx;
    s32 offset_idx;

    if ((age_index >= gs->trail_count) || ((u32)age_index >= 0x1EU)) {
        return NULL;
    }
    write_idx = gs->trail_write_idx;
    if (age_index < write_idx) {
        offset_idx = age_index + 1;
    } else {
        offset_idx = age_index - 0x1D;
    }
    return &gs->trail_positions[write_idx - offset_idx];
}

f32 GfxModel_Leaf_0016(void *actor_ptr) {
    const GfxModelActor *actor = actor_ptr;
    const GfxModelActorExtra *extra = actor->extra;
    f32 input_val = 0.0f;
    f64 t;

    memcpy(&input_val, &gWorkMem_0114, sizeof(input_val));
    t = (f64)input_val;

    if (t < 0.35) {
        return 0.0f;
    }
    if (t < 0.5) {
        f32 base = extra->speed_tier0;
        f32 slope = (f32)((f64)(extra->speed_tier1 - base) * (1.0 / 0.15));

        return (f32)((f64)slope * (t - 0.35)) + base;
    }
    if (t < 0.7) {
        f32 base = extra->speed_tier1;
        f32 slope = (f32)((f64)(extra->speed_tier2 - base) * 5.0);

        return (f32)((f64)slope * (t - 0.5)) + base;
    }
    if (t < 0.9) {
        f32 base = extra->speed_tier2;
        f32 slope = (f32)((f64)(extra->speed_tier3 - base) * (1.0 / 0.3));

        return (f32)((f64)slope * (t - 0.7)) + base;
    }
    return extra->speed_tier3;
}

f32 GfxModel_Leaf_0017(void *actor_ptr, f32 target_speed, f32 blend) {
    void *input_raw = gWorkMem_0110;
    const GfxModelInputState *input = input_raw;
    GfxModelActor *actor = actor_ptr;
    GfxModelActorExtra *extra = actor->extra;
    f32 vx = extra->vel_x;
    f32 vz = extra->vel_z;

    vx = vx + (((input->move_x * target_speed) - vx) * blend);
    extra->vel_x = vx;
    vz = vz + (((input->move_z * target_speed) - vz) * blend);
    extra->vel_z = vz;
    return __osSdkHelper_118((vx * vx) + (vz * vz));
}

void *TransformNode_ResolveBuffer(void *node_ptr) {
    GfxModelTransformNode *node = node_ptr;
    u32 flags = node->flags;

    if ((flags & 0x80000000U) != 0U) {
        GfxModelTargetNode *owner = node->owner;

        if ((owner->flags & 0x8000U) != 0U) {
            return owner->secondary_buf;
        }
        return owner->primary_buf;
    }
    if ((flags & 0x40000000U) != 0U) {
        GfxModelTargetNode *secondary = node->secondary;
        u32 cleared_flags = flags & 0xBFFFFFFFU;

        if ((secondary->flags & 0x8000U) != 0U) {
            node->flags = cleared_flags;
            node->flags = cleared_flags | 0x20000000U;
            return node->matrix_buf;
        }
        GfxVfx_Math_0050(secondary, node->matrix_buf, node->cached_data);
        return node->matrix_buf;
    }
    return node->matrix_buf;
}

s32 GfxModel_Leaf_0018(void *node_ptr) {
    GfxModelTransformNode *node = node_ptr;
    u32 flags = node->flags;

    if ((flags & 0x80000000U) != 0U) {
        u32 cleared_flags = flags & 0x7FFFFFFFU;

        node->flags = cleared_flags;
        node->flags = cleared_flags | 0x20000000U;
        node->owner = NULL;
    } else if ((flags & 0x40000000U) != 0U) {
        u32 cleared_flags = flags & 0xBFFFFFFFU;

        node->flags = cleared_flags;
        node->flags = cleared_flags | 0x20000000U;
        node->secondary = NULL;
    }
    return 0;
}

s16 GfxModel_Math_0019(void *out_vec_ptr, void *in_vec_ptr, s16 dir_hint, s16 max_yaw, s16 min_yaw,
                       void *yaw_state_ptr, s16 snap_flag) {
    Vec3f *out_vec = out_vec_ptr;
    const Vec3f *in_vec = in_vec_ptr;
    s16 *yaw_state = yaw_state_ptr;
    GfxModelCameraState *cam = NULL;
    s16 overflow = 0;
    s16 rel_yaw;
    s16 cur_yaw;
    s16 delta;
    s16 final_yaw;
    u16 world_angle;
    f32 horiz_len;

    memcpy(&cam, &gWorkMem_0460, sizeof(gWorkMem_0460));
    rel_yaw = (s16)(CoreObj_Math_0111(-in_vec->z, in_vec->x) - cam->yaw);

    if (rel_yaw < min_yaw) {
        overflow = (s16)(rel_yaw - min_yaw);
        rel_yaw = (dir_hint <= 0) ? min_yaw : max_yaw;
    }
    if (rel_yaw > max_yaw) {
        overflow = (s16)(rel_yaw - max_yaw);
        rel_yaw = (dir_hint >= 0) ? max_yaw : min_yaw;
    }
    if (snap_flag == 0) {
        *yaw_state = rel_yaw;
    }

    cur_yaw = *yaw_state;
    delta = (s16)(rel_yaw - cur_yaw);
    if (cur_yaw < 0) {
        if ((rel_yaw > 0) && (delta < 0)) {
            delta = (s16)(-delta);
        }
    } else if ((rel_yaw < 0) && (delta > 0)) {
        delta = (s16)(-delta);
    }

    final_yaw = (s16)(cur_yaw + delta);
    *yaw_state = final_yaw;

    horiz_len = __osSdkHelper_118((in_vec->z * in_vec->z) + (in_vec->x * in_vec->x));
    world_angle = (u16)(s16)(final_yaw + cam->yaw);
    out_vec->x = ((f32)coss(world_angle) / 32767.0f) * horiz_len;
    out_vec->y = in_vec->y;
    out_vec->z = -((f32)sins(world_angle) / 32767.0f) * horiz_len;
    return overflow;
}

void GfxModel_Leaf_0020(void *out_rot_ptr, s16 yaw, s16 raw_pitch) {
    Vec3s *out_rot = out_rot_ptr;
    f64 yaw_d = (f64)yaw;
    s16 clamped_yaw = yaw;
    f64 yaw_limit;
    s16 pitch;
    f32 yaw_ratio;
    f32 abs_ratio;
    s16 min_pitch;
    s16 max_pitch;
    f32 pitch_norm;

    if (yaw_d < -8192.0) {
        yaw_limit = 8192.0;
        clamped_yaw = -0x2000;
    } else {
        yaw_limit = 8192.0;
        if (yaw_d > yaw_limit) {
            clamped_yaw = 0x2000;
        }
    }

    pitch = (s16)(-raw_pitch);
    yaw_ratio = (f32)((f64)clamped_yaw / yaw_limit);
    abs_ratio = (yaw_ratio < 0.0f) ? -yaw_ratio : yaw_ratio;
    min_pitch = (s16)(s32)(((f64)abs_ratio * 4096.0) + (-8192.0));

    if (pitch < min_pitch) {
        pitch = min_pitch;
    } else {
        max_pitch = (s16)(s32)(((f64)abs_ratio * (-4096.0)) + yaw_limit);
        if (pitch > max_pitch) {
            pitch = max_pitch;
        }
    }

    if (pitch < 0) {
        pitch_norm = -((f32)pitch / (f32)min_pitch);
    } else {
        s16 denom = (s16)(s32)(((f64)abs_ratio * (-4096.0)) + yaw_limit);

        pitch_norm = (f32)pitch / (f32)denom;
    }

    out_rot->x = clamped_yaw;
    out_rot->z = pitch;
    out_rot->y = (s16)(s32)(((f64)clamped_yaw * -0.5) * (1.0 + (0.5 * (f64)pitch_norm)));
}

s32 GfxModel_Math_0021(void *actor_ptr, void *target_pos_ptr, f32 blend, void *unused_ctx) {
    GfxModelActor *actor = actor_ptr;
    const Vec3f *target_pos = target_pos_ptr;
    const GfxModelActorExtra *extra = actor->extra;
    GfxModelBoneNode *bone_ref = actor->bone_ref;
    f32 center_y = (f32)((f64)extra->height * 0.5) + extra->pos.y;
    f32 dx = target_pos->x - extra->pos.x;
    f32 dy = target_pos->y - center_y;
    f32 dz = target_pos->z - extra->pos.z;
    s16 yaw = (s16)(CoreObj_Math_0111(-dz, dx) - bone_ref->rot_y);
    s16 pitch = CoreObj_Math_0111(dy, __osSdkHelper_118((dz * dz) + (dx * dx)));
    Vec3s aim_rot;
    GfxModelBoneNode *head_bone;

    (void)unused_ctx;
    GfxModel_Leaf_0020(&aim_rot, yaw, pitch);

    head_bone = bone_ref->parent->parent;
    head_bone->rot_x = (s16)(s32)((f32)head_bone->rot_x + ((f32)aim_rot.x * blend));
    head_bone->rot_y = (s16)(s32)((f32)head_bone->rot_y + ((f32)aim_rot.y * blend));
    head_bone->rot_z = (s16)(s32)((f32)head_bone->rot_z + ((f32)aim_rot.z * blend));
    return 0;
}

s32 GfxModel_Math_0022(void *actor_ptr, void *target_pos_ptr, f32 blend, s32 depth_flag) {
    GfxModelActor *actor = actor_ptr;
    const Vec3f *target_pos = target_pos_ptr;
    GfxModelBoneNode *bone = actor->bone_ref->parent->parent->parent->child;
    GfxModelCameraState *cam = NULL;
    u32 scratch_scale[9];
    u32 scratch_pos[3];
    u32 quat_before[2];
    u32 quat_after[2];
    u32 quat_blended[2];

    if (depth_flag < 0) {
        bone = bone->child;
    }
    CoreMath_Step_0098(bone);

    memcpy(&cam, &gWorkMem_0460, sizeof(gWorkMem_0460));
    CoreObj_Math_0088(bone->matrix_primary, scratch_scale, quat_before, scratch_pos);
    CoreObj_Math_0093(bone->matrix_primary, 0x8000U, target_pos->x, target_pos->y, target_pos->z,
                      bone->matrix_secondary, &cam->reference_pos);
    CoreObj_Math_0088(bone->matrix_primary, scratch_scale, quat_after, scratch_pos);
    CoreMath_Math_0104(quat_blended, blend, quat_before, quat_after);
    CoreObj_Math_0086(bone->matrix_primary, quat_blended, bone->matrix_secondary,
                      &cam->reference_pos);
    CoreMath_Step_0095(bone, bone->matrix_primary);
    return 0;
}

s16 GfxModel_Step_0023(void *actor_ptr) {
    GfxModelActor *actor = actor_ptr;
    GfxModelActorExtra *extra = actor->extra;
    s16 result = (s16)CoreMath_Math_0092(extra->track_state, actor->bone_ref);

    extra->track_result = result;
    return result;
}

void GfxModel_Leaf_0024(void *actor_ptr) {
    void *gs_raw = &gGameState;
    GfxModelGameState *gs = gs_raw;
    GfxModelActor *actor = actor_ptr;
    GfxModelActorExtra *extra = actor->extra;
    GfxModelBoneNode *bone = actor->bone_ref;
    u32 flags = (extra->flags & 0xE3FFFFFFU) | (gs->env_flags & 0x9C000000U);

    extra->flags = flags;
    if ((flags & 0x80000000U) == 0U) {
        if ((flags & 0x04000000U) != 0U) {
            bone->state_mode = 1;
        } else if ((flags & 0x08000000U) != 0U) {
            bone->state_mode = 2;
        } else {
            bone->state_mode = 0;
        }
        flags = extra->flags;
    }

    if ((flags & 0x08000000U) != 0U) {
        extra->env_timer--;
        if (extra->env_timer <= 0) {
            void *tier_raw = gStaticData_0079;
            const f32 *tier_scales = tier_raw;
            u32 rand_val;
            f64 jitter;
            s32 dec;
            u32 min_timer;

            UiMenu_Step_0064(0x32, 0);
            rand_val = (u32)CoreObj_Leaf_0102(0x2710);
            jitter = 0.05 + (((f64)(f32)rand_val * 0.0001) * 0.05);
            dec = (s32)(u32)((f64)gs->frame_scale * jitter);
            gs->env_timer = (s16)(gs->env_timer - dec);

            min_timer = (u32)(tier_scales[gs->env_tier_index] * gs->frame_scale);
            if ((u32)(s32)gs->env_timer < min_timer) {
                gs->env_timer = (s16)min_timer;
            }
            extra->env_timer = gs->env_timer;
        }
    }
}

void *GfxModel_Leaf_0025(void *node_ptr, s32 mask) {
    GfxModelSlotPair *pair = node_ptr;

    if ((mask & 0xE000) != 0) {
        GfxModelBoneNode *slot = pair->secondary_slot;

        if ((mask & 0x8000) != 0) {
            return slot;
        }
        return slot->extra_ptr;
    }
    if ((mask & 0xF00) != 0) {
        GfxModelBoneNode *slot = pair->primary_slot;

        if ((mask & 0x800) != 0) {
            return slot;
        }
        return slot->matrix_ptr;
    }
    return NULL;
}
