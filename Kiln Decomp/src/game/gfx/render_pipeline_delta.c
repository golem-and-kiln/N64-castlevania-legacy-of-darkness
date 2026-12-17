/* Lock-on target selection, reticle interpolation, and camera delta tracking. */

#include "game_api.h"
#include "gfx/render_pipeline_delta.h"

typedef s16 (*RenderAtan2Fn)(f32, f32);
typedef f32 (*RenderSqrtFn)(f32);

void GfxRender_Math_0063(void *node) {
    RenderCallbackNode *cb_node = node;
    RenderFigure *marker = cb_node->figure;
    void *gs_raw = &gGameState;
    RenderGameStateView *gs = gs_raw;
    RenderPlayerState *player = gs->player_state;
    RenderFigure *focus = gs->focus_figure;
    RenderTargetTable *target_table = gWorkMem_0166;
    void *cam_state_var_raw = &gWorkMem_0460;
    RenderCameraState **cam_state_ptr = cam_state_var_raw;
    RenderCameraState *cam_state = *cam_state_ptr;
    void *cam_fig_raw = gStaticData_1622;
    RenderFigure **cam_fig_ptr = cam_fig_raw;
    RenderFigure *cam_fig = *cam_fig_ptr;
    void *active_slot_raw = gWorkMem_0168;
    RenderLockSlot *active_slot = active_slot_raw;
    void *prev_scale_raw = &gStaticData_0215;
    f32 *prev_scale_ptr = prev_scale_raw;
    void *color_table_raw = gStaticData_0217;
    u32 *color_table = color_table_raw;
    void *atan2_raw = CoreObj_Math_0111;
    RenderAtan2Fn atan2_fn = atan2_raw;
    void *sqrt_raw = __osSdkHelper_118;
    RenderSqrtFn sqrt_fn = sqrt_raw;

    RenderTargetLock candidates[4];
    Vec3f hit_pos;
    Vec3f ref_pos;
    Vec3f cam_delta;
    Vec3f *resolved;
    RenderLockEntry *entry;
    RenderTargetLock *selected_lock;
    RenderBoneHitInfo *hit_info;
    RenderFigure *bone;
    f32 dir_x;
    f32 dir_y;
    f32 dir_z;
    f32 base_x;
    f32 base_y;
    f32 base_z;
    f32 far_x;
    f32 far_y;
    f32 far_z;
    f32 back_x;
    f32 back_y;
    f32 back_z;
    f32 dist;
    f32 scaled_dist;
    f32 target_scale;
    f32 smoothed_scale;
    f32 hit_radius;
    f32 final_scale;
    f32 dx;
    f32 dy;
    f32 dz;
    u32 sub_id;
    u32 color_idx;
    u32 color_step;
    u32 rgb_word;
    s32 use_alt_hit;
    s32 i;

    if (gGameState.state_field_287E != 0) {
        player->channels[0].range = &target_table->ranges[gGameState.state_field_287E];
    }
    if (gGameState.state_field_2B38 == 0x20DB) {
        player->channels[0].range = &target_table->ranges[4];
    }

    dir_x = 0.0f;
    dir_y = 0.0f;
    dir_z = 0.0f;
    base_x = focus->pos.x;
    base_y = (f32)(focus->pos.y + (player->height_offset * 0.5));
    base_z = focus->pos.z;
    far_x = dir_x * 100.0f;
    far_y = dir_y * 100.0f;
    far_z = dir_z * 100.0f;
    back_x = base_x - (dir_x * player->back_offset);
    back_y = base_y - (dir_y * player->back_offset);
    back_z = base_z - (dir_z * player->back_offset);

    CoreObj_Leaf_0010(candidates, 0x90U);
    for (i = 0; i < 4; i++) {
        RenderTargetChannel *channel = &player->channels[i];
        RenderTargetLock *cand = &candidates[i];

        cand->pos.x = far_x + base_x;
        cand->pos.y = far_y + base_y;
        cand->pos.z = far_z + base_z;
        if (channel->flags & 0x01000000U) {
            cand->yaw = 0x7FFF;
        }
        cand->distance = channel->range->max_dist;
        if (channel->flags & 0x02000000U) {
            channel->dir.x = dir_x;
            channel->dir.y = dir_y;
            channel->dir.z = dir_z;
        }
        if (channel->flags & 0x08000000U) {
            if (channel->flags & 0x04000000U) {
                channel->origin.x = back_x;
                channel->origin.y = back_y;
                channel->origin.z = back_z;
            } else {
                channel->origin.x = base_x;
                channel->origin.y = base_y;
                channel->origin.z = base_z;
            }
        }
    }

    GfxRender_Leaf_0067();
    dist = 0.0f;
    while ((entry = GfxRender_Step_0068(&hit_pos, &sub_id)) != NULL) {
        for (i = 0; i < 4; i++) {
            RenderTargetChannel *channel = &player->channels[i];
            RenderTargetRange *range;
            s16 yaw;
            s16 pitch;

            if ((channel->flags & 0x20000000U) &&
                ((entry->target != channel->lock.base.secondary_target) ||
                 (sub_id != channel->lock.base.sub_id))) {
                continue;
            }

            dx = hit_pos.x - channel->origin.x;
            dy = hit_pos.y - channel->origin.y;
            dz = hit_pos.z - channel->origin.z;
            range = channel->range;
            yaw = (s16)(atan2_fn(-dz, dx) - cam_state->yaw_offset);
            if ((yaw < range->min_yaw) || (yaw > range->max_yaw)) {
                continue;
            }

            pitch = atan2_fn(dy, sqrt_fn((dz * dz) + (dx * dx)));
            if ((pitch < range->min_pitch) || (pitch > range->max_pitch)) {
                continue;
            }

            {
                RenderTargetLock *cand = &candidates[i];
                s32 accept = FALSE;

                if (channel->flags & 0x01000000U) {
                    s32 abs_yaw = cand->yaw;

                    if (abs_yaw < 0) {
                        abs_yaw = -abs_yaw;
                    }
                    if ((yaw >= -abs_yaw) && (yaw <= abs_yaw)) {
                        accept = TRUE;
                    }
                } else {
                    dist = sqrt_fn((dz * dz) + ((dx * dx) + (dy * dy)));
                    if (dist <= cand->distance) {
                        accept = TRUE;
                    }
                }

                if (accept) {
                    cand->flags |= 0x40000000U;
                    cand->secondary_target = entry->target;
                    cand->sub_id = sub_id;
                    cand->pos.x = hit_pos.x;
                    cand->pos.y = hit_pos.y;
                    cand->pos.z = hit_pos.z;
                    cand->distance = dist;
                    cand->yaw = yaw;
                    cand->pitch = pitch;
                }
            }
        }
    }

    for (i = 0; i < 4; i++) {
        RenderTargetChannel *channel = &player->channels[i];
        RenderTargetLock *cand = &candidates[i];

        if (cand->flags & CVL_FLAG_HIGH_BIT32) {
            cand->pos = cand->primary_target->pos;
        }

        if (channel->flags & 0x40000000U) {
            if (channel->lock.base.flags & CVL_FLAG_HIGH_BIT32) {
                channel->lock.base.pos = channel->lock.base.primary_target->pos;
            }
            if ((channel->lock.base.flags & 0x40000000U) &&
                (GfxRender_Step_0069(&channel->lock.base.pos,
                                     channel->lock.base.secondary_target,
                                     channel->lock.base.sub_id) == NULL)) {
                channel->lock.base.flags &= ~0x40000000U;
            }
            dx = channel->lock.base.pos.x - channel->origin.x;
            dy = channel->lock.base.pos.y - channel->origin.y;
            dz = channel->lock.base.pos.z - channel->origin.z;
            channel->lock.base.yaw = (s16)(atan2_fn(-dz, dx) - cam_state->yaw_offset);
            channel->lock.base.pitch = atan2_fn(dy, sqrt_fn((dz * dz) + (dx * dx)));
        } else {
            if (GfxRender_Leaf_0066(&channel->lock.base, cand) != 0) {
                channel->lock.blend_timer = channel->lock.blend_duration;
            }
            CoreObj_Leaf_0011(cand, &channel->lock.base, 0x24U);
        }
    }

    if ((player->channels[0].lock.base.flags >> 29) != 0) {
        selected_lock = &player->channels[0].lock.base;
    } else {
        selected_lock = NULL;
        if (player->channels[1].lock.base.flags & 0xE0000000U) {
            selected_lock = &player->channels[1].lock.base;
        }
    }

    if (GfxRender_Leaf_0066(&active_slot->base, selected_lock) != 0) {
        active_slot->blend_timer = active_slot->blend_duration;
    }

    if (selected_lock != NULL) {
        CoreObj_Leaf_0011(selected_lock, &active_slot->base, 0x24U);
        resolved = TransformNode_ResolveBuffer(&active_slot->base);
        ref_pos = *resolved;
    } else {
        CoreObj_Leaf_0010(&active_slot->base, 0x24U);
        ref_pos.x = base_x;
        ref_pos.y = base_y;
        ref_pos.z = base_z;
    }

    dx = ref_pos.x - cam_fig->pos.x;
    dy = ref_pos.y - cam_fig->pos.y;
    dz = ref_pos.z - cam_fig->pos.z;
    scaled_dist = (f32)(sqrt_fn((dz * dz) + ((dx * dx) + (dy * dy))) * (1.0 / 230.0));
    if ((f64)scaled_dist < 0.4) {
        scaled_dist = 0.4f;
    }
    target_scale = (f32)(scaled_dist * 0.1);
    smoothed_scale = (f32)(*prev_scale_ptr + ((target_scale - *prev_scale_ptr) * (1.0 / 6.0)));
    marker->scale.z = smoothed_scale;
    marker->scale.y = smoothed_scale;
    marker->scale.x = smoothed_scale;
    *prev_scale_ptr = smoothed_scale;

    if ((active_slot->base.flags & 0xE0000000U) && (gWorkMem_0494 == 0)) {
        active_slot->alpha = (f32)(active_slot->alpha + 0.2);
        if ((f64)active_slot->alpha > 1.0) {
            active_slot->alpha = 1.0f;
        }
        hit_pos = active_slot->base.pos;
        if (active_slot->base.flags & 0x40000000U) {
            hit_info = GfxVfx_Step_0049(active_slot->base.secondary_target,
                                        (s32)active_slot->base.sub_id, &use_alt_hit);
            if (hit_info != NULL) {
                if (use_alt_hit != 0) {
                    hit_radius = hit_info->alt_radius;
                    bone = hit_info->alt_node;
                } else {
                    hit_radius = hit_info->radius;
                    bone = hit_info->node;
                }
                while (bone != NULL) {
                    hit_radius *= bone->scale.x;
                    if (!(bone->flags & CVL_FLAG_HIGH_BIT16) ||
                        (bone == active_slot->base.secondary_target->root_owner)) {
                        break;
                    }
                    bone = bone->parent;
                }
                cam_delta.x = hit_pos.x - cam_fig->pos.x;
                cam_delta.y = hit_pos.y - cam_fig->pos.y;
                cam_delta.z = hit_pos.z - cam_fig->pos.z;
                if (sqrt_fn((cam_delta.z * cam_delta.z) +
                            ((cam_delta.x * cam_delta.x) + (cam_delta.y * cam_delta.y))) != 0.0f) {
                    CoreObj_Math_0100(&cam_delta, (f32)(hit_radius * 1.25));
                }
                hit_pos.x -= cam_delta.x;
                hit_pos.y -= cam_delta.y;
                hit_pos.z -= cam_delta.z;
            }
        }
    } else {
        active_slot->alpha = (f32)(active_slot->alpha - 0.1);
        if ((f64)active_slot->alpha < 0.0) {
            active_slot->alpha = 0.0f;
        }
        hit_pos.x = base_x;
        hit_pos.y = base_y;
        hit_pos.z = base_z;
    }

    marker->color_a = (u8)(active_slot->alpha * 255.0f);
    if (active_slot->blend_timer != 0) {
        active_slot->blend_timer -= 1;
        marker->pos.x = (f32)(marker->pos.x + ((hit_pos.x - marker->pos.x) * (1.0 / 3.0)));
        marker->pos.y = (f32)(marker->pos.y + ((hit_pos.y - marker->pos.y) * (1.0 / 3.0)));
        marker->color_r = 0xFF;
        marker->color_g = 0xFF;
        marker->color_b = 0;
        marker->pos.z = (f32)(marker->pos.z + ((hit_pos.z - marker->pos.z) * (1.0 / 3.0)));
        gStaticData_0216 = 3;
        return;
    }

    marker->pos = hit_pos;
    final_scale = (f32)(marker->scale.x * 0.9);
    marker->scale.z = final_scale;
    marker->scale.y = final_scale;
    marker->scale.x = final_scale;
    resolved = TransformNode_ResolveBuffer(&active_slot->base);
    dx = resolved->x - base_x;
    dy = resolved->y - base_y;
    dz = resolved->z - base_z;
    if ((f64)sqrt_fn((dz * dz) + ((dx * dx) + (dy * dy))) < 40.0) {
        color_step = gStaticData_0216 + 1;
        color_idx = color_step & 3U;
        gStaticData_0216 = color_step;
    } else {
        color_idx = gStaticData_0216 & 3U;
        if (color_idx != 3U) {
            color_step = gStaticData_0216 + 1;
            gStaticData_0216 = color_step;
            color_idx = color_step & 3U;
        }
    }
    rgb_word = color_table[color_idx];
    marker->color_r = (u8)((rgb_word >> 24) & 0xFFU);
    marker->color_g = (u8)((rgb_word >> 16) & 0xFFU);
    marker->color_b = (u8)((rgb_word >> 8) & 0xFFU);
    marker->color_a |= (u8)(rgb_word & 0xFFU);
}

void GfxRender_Leaf_0064(void *node) {
    RenderCallbackNode *cb_node = node;

    cb_node->callback(cb_node);
}

void GfxRender_Leaf_0065(void *node, void *value) {
    RenderCallbackNode *cb_node = node;

    cb_node->param_1C = value;
}

s32 GfxRender_Leaf_0066(void *lhs, void *rhs) {
    RenderTargetLock *lock_a = lhs;
    RenderTargetLock *lock_b = rhs;
    u32 flags_a;
    u32 flags_b;

    if (lock_b != NULL) {
        flags_a = lock_a->flags;
        if (flags_a & CVL_FLAG_HIGH_BIT32) {
            if ((lock_b->flags & CVL_FLAG_HIGH_BIT32) &&
                (lock_b->primary_target == lock_a->primary_target)) {
                return 0;
            }
            return 1;
        }
        if (flags_a & 0x40000000U) {
            if ((lock_b->flags & 0x40000000U) &&
                (lock_b->secondary_target == lock_a->secondary_target)) {
                return 0;
            }
            return 2;
        }
        flags_b = lock_b->flags;
        if (flags_b & CVL_FLAG_HIGH_BIT32) {
            return -1;
        }
        if (flags_b & 0x40000000U) {
            return -2;
        }
        return 0;
    }

    flags_a = lock_a->flags;
    if (flags_a & CVL_FLAG_HIGH_BIT32) {
        return 1;
    }
    if (flags_a & 0x40000000U) {
        return 2;
    }
    return 0;
}

void GfxRender_Leaf_0067(void) {
    gStaticData_0218 = 0;
    gStaticData_0219 = 0;
}

void * GfxRender_Step_0068(void *out_pos, void *out_sub_id) {
    void *registry_raw = gLookupRecordCount;
    RenderTargetRegistry *registry = registry_raw;
    u32 *sub_id_out = out_sub_id;
    s32 entry_idx = (s32)gStaticData_0218;

    while (entry_idx < registry->count) {
        RenderLockEntry *entry = &registry->entries[entry_idx];

        if (entry->flags & 1U) {
            RenderFigure *target = entry->target;

            if (Memory_IsInArenaBounds(target) != 0) {
                if (target->flags & 0x1000U) {
                    RenderModelInfo *model = target->model_info;
                    size_t model_addr = (size_t)model;

                    if ((model_addr >> 28) == 8) {
                        size_t geom_addr = (size_t)model->geom_ptr;

                        if ((geom_addr >> 28) == 8) {
                            u32 part_mask = entry->part_mask;

                            if (part_mask == 0U) {
                                if (GfxVfx_Math_0050(target, out_pos, 0) != NULL) {
                                    *sub_id_out = 0U;
                                    gStaticData_0218 = (u32)(entry_idx + 1);
                                    return entry;
                                }
                            } else {
                                u32 bit_idx = gStaticData_0219;

                                while (bit_idx < 0x20U) {
                                    if (((1U << bit_idx) & part_mask) &&
                                        (GfxVfx_Math_0050(target, out_pos, (s32)bit_idx) != NULL)) {
                                        *sub_id_out = bit_idx;
                                        gStaticData_0219 = bit_idx + 1U;
                                        return entry;
                                    }
                                    bit_idx++;
                                }
                                gStaticData_0219 = 0U;
                            }
                        }
                    }
                }
            }
        }

        entry_idx++;
        gStaticData_0218 = (u32)entry_idx;
    }

    return NULL;
}
