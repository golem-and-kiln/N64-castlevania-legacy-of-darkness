/* Ground projection shadow / collision epsilon sprite update and spawn helpers. */

#include "game_api.h"
#include "world/scene_and_collision_epsilon.h"
#include <string.h>

void WorldCol_Math_0051(void *sprite_ptr) {
    ColSpriteNode *sprite = sprite_ptr;
    ColShadowWork *work = UiSprite_Step_0162(sprite);
    ColRenderInfo *render_info = work->render_info;
    ColSpriteModelNode *model_node;
    ColSceneActor *attached;
    ColSceneActor *pos_actor;
    ColHitInfo local_hit;
    ColHitInfo *hit = &local_hit;
    f32 scaled_extents[3];
    Vec3f ray_origin;
    Vec3f target_pos;
    f32 extent_sum;
    f32 avg_radius;
    f32 height_diff;
    f32 dist_ratio;
    f32 alpha_scale;
    s32 sprite_color;
    s32 axis;
    u16 surface_id = 0;
    s16 slope_x = 0;
    s16 slope_z = 0;
    u8 alpha;

    if (render_info->flags & 0x1000U) {
        u32 work_flags = work->flags;
        if (((work_flags & 0x6000U) == 0x2000U) && ((*render_info->state_flags & 0x80000000U) != 0U)) {
            work->flags = work_flags | 0x4000U;
        }
    }

    model_node = sprite->model_node;
    attached = work->attached;
    sprite_color = UiSprite_Step_0143(sprite, 0x400U);

    if (work->flags & 0x20000000U) {
        void *raw_hit = &gWorkMem_0204;
        hit = raw_hit;
        hit->primary.state_04 = 0;
        hit->primary.state_0C = 0;
        hit->primary.surface_ptr = NULL;
        hit->secondary.state_04 = 0;
        hit->secondary.state_0C = 0;
        hit->secondary.surface_ptr = NULL;
        hit->flags = 0U;
    }

    {
        void *raw_sys_flags = gWorkMem_0447;
        const u32 *sys_flags = raw_sys_flags;
        if (!(*sys_flags & 0x10000000U) || (work->flags & 0x80000000U)) {
            work->flags &= 0x7FFFFFFFU;
            UiSprite_Step_0139(sprite, -0x8000, 0x80U);
            return;
        }
    }

    UiSprite_Step_0139(sprite, -0x8000, 0x40U);

    if (work->attached->flags < 0) {
        work->flags |= 0x40000000U;
    } else {
        work->flags &= 0xBFFFFFFFU;
    }

    extent_sum = 0.0f;
    for (axis = 0; axis < 3; axis++) {
        f32 scaled = attached->extents[axis] * work->scale * 10.0f;
        scaled_extents[axis] = scaled;
        extent_sum += scaled;
    }
    avg_radius = extent_sum / 3.0f;
    if (avg_radius == 0.0f) {
        avg_radius = gStaticData_1031;
    }

    if ((work->flags & 8U) || (work->owner->active_scale == 0.0f)) {
        pos_actor = work->attached;
        if (pos_actor == NULL) {
            return;
        }
    } else {
        pos_actor = work->owner;
    }

    ray_origin.x = pos_actor->pos.x;
    target_pos.x = pos_actor->pos.x;
    ray_origin.z = pos_actor->pos.z;
    target_pos.z = pos_actor->pos.z;

    if (work->flags & 0x1000U) {
        ray_origin.y = work->attached->pos.y;
    } else {
        ray_origin.y = work->owner->pos.y;
    }
    target_pos.y = ray_origin.y;

    height_diff = work->ground_y - ray_origin.y;
    work->flags |= 4U;
    if ((work->pos.x != target_pos.x) || (work->pos.y != target_pos.y) || (work->pos.z != target_pos.z)) {
        work->flags &= ~4U;
    }

    if (work->flags & 0x20000U) {
        work->flags &= ~0x124U;
    }

    if (!(work->flags & 0x124U)) {
        work->flags |= 0x40000000U;
        GfxRender_Math_0090(&ray_origin, hit);
        if ((hit->flags & 0xA0000000U) == 0x20000000U) {
            ColHitSlot *slot;
            work->flags &= 0xBFFFFFFFU;
            work->pos = target_pos;
            if (hit->flags & 0x800U) {
                slot = &hit->secondary;
            } else {
                slot = &hit->primary;
            }
            surface_id = *slot->surface_ptr & 0xFFU;
            height_diff = slot->hit_dist;
            work->ground_y = slot->ground_y;
            work->normal = slot->normal;
            if (work->flags & 0x20000000U) {
                memcpy(&gWorkMem_0203, &work->ground_y, sizeof(gWorkMem_0203));
            }
        }
    }

    if (!(work->flags & 0x40000040U)) {
        if ((work->normal.z != 0.0f) || (work->normal.y != 0.0f)) {
            slope_x = CoreObj_Math_0112(work->normal.z, work->normal.y);
        } else {
            slope_x = 0;
        }
        if ((work->normal.x != 0.0f) || (work->normal.y != 0.0f)) {
            slope_z = (s16)-CoreObj_Math_0112(work->normal.x, work->normal.y);
        } else {
            slope_z = 0;
        }
    }

    if ((GfxVfx_Leaf_0180((s32)surface_id) != 0U) || (work->flags & 0x10000U)) {
        UiSprite_Leaf_0125(sprite->model_node, 0x10000200);
        work->ground_y += 0.5f;
    } else {
        UiSprite_Leaf_0125(sprite->model_node, 0x10000100);
    }

    if ((work->flags & 0x400U) && !(work->flags & 0x4000U)) {
        f32 cos_val = (f32)coss((u16)(work->attached->part->angle & 0x7FFF)) / 32768.0f;
        if (cos_val < 0.0f) {
            cos_val = -cos_val;
        }
        scaled_extents[0] += scaled_extents[0] * gStaticData_1032 * cos_val;
        scaled_extents[2] -= scaled_extents[2] * gStaticData_1032 * cos_val;
        work->flags |= 0x10U;
    }

    if (work->flags & 0x800U) {
        dist_ratio = 0.0f;
    } else {
        f32 abs_diff = (height_diff < 0.0f) ? -height_diff : height_diff;
        dist_ratio = abs_diff / (60.0f * avg_radius);
    }

    alpha_scale = 150.0f * dist_ratio;
    alpha = (u8)((u32)sprite_color & 0xFFU);

    if (((u32)work->max_alpha_ratio >= (u32)alpha_scale) && !(work->flags & 0x4000U)) {
        if (!(work->flags & 0x800U)) {
            if (height_diff < 0.0f) {
                u32 target_alpha = (u32)(150.0f - alpha_scale) & 0xFFU;
                s32 delta = (s32)target_alpha - (s32)alpha;
                s32 abs_delta = (delta < 0) ? -delta : delta;
                f32 rate = (abs_delta < 10) ? 1.0f : gStaticData_1033;
                alpha = (u8)((u32)((f32)alpha + ((f32)delta * rate)) & 0xFFU);
            } else {
                f32 cur_alpha = (f32)alpha;
                alpha = (u8)((u32)(cur_alpha - (cur_alpha * gStaticData_1034)) & 0xFFU);
            }
        }

        if (dist_ratio <= work->scale) {
            Vec3f shadow_offset;
            shadow_offset.x = (scaled_extents[0] - (scaled_extents[0] * dist_ratio)) * gStaticData_1035 * work->scale_x;
            shadow_offset.y = (scaled_extents[1] - (scaled_extents[1] * dist_ratio)) * gStaticData_1035;
            shadow_offset.z = (scaled_extents[2] - (scaled_extents[2] * dist_ratio)) * gStaticData_1035 * work->scale_z;
            UiSprite_Math_0138(sprite, &shadow_offset, 0x8000U);
        }

        if ((work->flags & 0x8000U) || (work->fixed_alpha != 0U)) {
            alpha = work->fixed_alpha;
        }
        sprite_color = (s32)(((u32)sprite_color & ~0xFFU) | (u32)alpha);
        UiSprite_Step_0144(sprite, sprite_color, 0x400U);

        if (((height_diff > 0.0f) && (alpha == 0U)) || (work->flags & 0x40000000U)) {
            UiSprite_Step_0139(sprite, -0x8000, 0x80U);
        }
    } else {
        s16 clamped_alpha = (s16)((s32)alpha - (s32)work->alpha_step);
        if (clamped_alpha <= 0) {
            clamped_alpha = 0;
        }
        alpha = (u8)clamped_alpha;
        if ((work->flags & 0x8000U) || (work->fixed_alpha != 0U)) {
            alpha = work->fixed_alpha;
        }
        sprite_color = (s32)(((u32)sprite_color & ~0xFFU) | (u32)alpha);
        UiSprite_Step_0144(sprite, sprite_color, 0x400U);
    }

    if (work->flags & 0x1000U) {
        ray_origin.x = work->owner->pos.x;
        ray_origin.z = work->owner->pos.z;
    }
    ray_origin.y = work->ground_y;
    UiSprite_Math_0136(sprite, &ray_origin, 0x8000U);

    {
        Vec3s rot;
        rot.x = slope_x;
        rot.y = 0;
        rot.z = slope_z;
        UiSprite_Step_0137(sprite, &rot, 0x8000U);

        if (work->flags & 0x10U) {
            f32 yaw_mtx[4][4];
            Vec3f unit_scale;
            void *model_mtx = model_node->matrix;

            unit_scale.x = 1.0f;
            unit_scale.y = 1.0f;
            unit_scale.z = 1.0f;
            CoreObj_Math_0086(model_mtx, &rot, &model_node->pos, &unit_scale);

            rot.x = 0;
            rot.y = work->attached->yaw;
            rot.z = 0;
            CoreObj_Math_0085(yaw_mtx, &rot, &model_node->center);
            CoreMath_Leaf_0099(yaw_mtx, model_mtx, model_mtx);
            CoreMath_Step_0095(model_node, model_mtx);
        }
    }

    if (work->flags & 0x20000U) {
        UiSprite_Step_0140(sprite, 0x80U, 0x80U);
    } else {
        UiSprite_Step_0140(sprite, 0x80U, 0x40U);
    }
    work->flags &= 0xBFFFFEBBU;
}

void * WorldCol_Leaf_0052(void *owner_ptr, f32 scale, s32 render_info_addr) {
    ColSceneActor *owner = owner_ptr;
    u32 spawn_cfg[10];
    void *raw_cfg = &gStaticData_0321;
    void *sprite;

    memcpy(spawn_cfg, raw_cfg, sizeof(spawn_cfg));
    spawn_cfg[0] |= 0x100000U;

    sprite = UiSprite_Step_0115(0, 0x20, &owner->pos, NULL, spawn_cfg, 0x20800000);
    if (sprite != NULL) {
        ColShadowWork *work = UiSprite_Step_0162(sprite);
        if (work != NULL) {
            UiSprite_Step_0152(sprite, WorldCol_Leaf_0049);
            work->render_info = NULL;
            memcpy(&work->render_info, &render_info_addr, sizeof(render_info_addr));
            work->owner = owner;
            work->scale_x = 1.0f;
            work->scale_z = 1.0f;
            work->scale = scale;
        } else {
            UiSprite_Step_0154(sprite);
            sprite = NULL;
        }
    }
    return sprite;
}

void * WorldCol_Step_0053(void *owner_ptr, f32 scale, s32 render_info_addr) {
    void *sprite = WorldCol_Leaf_0052(owner_ptr, scale, render_info_addr);
    if (sprite != NULL) {
        ColShadowWork *work = UiSprite_Step_0162(sprite);
        work->flags |= 0x2000U;
        work->alpha_step = 6U;
    }
    return sprite;
}

void * WorldCol_Step_0054(void *owner_ptr, f32 scale, s32 extra_flags, s32 render_info_addr) {
    void *sprite = WorldCol_Step_0053(owner_ptr, scale, render_info_addr);
    if (sprite != NULL) {
        ColShadowWork *work = UiSprite_Step_0162(sprite);
        work->flags |= (u32)extra_flags;
    }
    return sprite;
}

void * WorldCol_Step_0055(void *owner_ptr, f32 scale, s32 extra_flags, s32 render_info_addr) {
    void *sprite = WorldCol_Leaf_0052(owner_ptr, scale, render_info_addr);
    if (sprite != NULL) {
        ColShadowWork *work = UiSprite_Step_0162(sprite);
        work->flags |= (u32)extra_flags;
    }
    return sprite;
}

void * WorldCol_Step_0056(void *owner_ptr, s32 attached_addr, f32 scale, s32 extra_flags, s32 render_info_addr) {
    void *sprite = WorldCol_Leaf_0052(owner_ptr, scale, render_info_addr);
    if (sprite != NULL) {
        ColShadowWork *work = UiSprite_Step_0162(sprite);
        work->flags |= (u32)extra_flags;
        work->attached = NULL;
        memcpy(&work->attached, &attached_addr, sizeof(attached_addr));
    }
    return sprite;
}
