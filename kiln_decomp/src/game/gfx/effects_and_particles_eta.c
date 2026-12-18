/* Particle and entity physics collision probing, water splash spawning, and target angle helpers. */

#include <string.h>
#include "game_api.h"
#include "gfx/effects_and_particles_eta.h"

static void Vfx_SpawnWaterSplash(VfxMotionState *motion, VfxTransformState *transform,
                                 Vec3f *splash_pos, f32 scale_factor, s32 sound_id,
                                 Vec3f *sound_pos) {
    VfxSplashDescriptor splash_desc;
    Vec3f splash_vel;
    void *raw_desc = &gStaticData_0317;
    const VfxSplashDescriptor *default_desc = raw_desc;
    void *sprite;
    f32 vel_scale;

    if (!(motion->flags_a4 & VFX_FLAG_A4_SKIP_SPLASH_FX)) {
        memcpy(&splash_desc, default_desc, sizeof(splash_desc));
        splash_desc.flags |= 0x00100000U;
        splash_desc.flags &= ~0x08000000U;
        sprite = UiSprite_Step_0115(0, 0xE, splash_pos, NULL, &splash_desc, 0x20800000);
        if (sprite != NULL) {
            vel_scale = motion->radius * scale_factor;
            splash_vel.x = transform->scale.x * vel_scale;
            splash_vel.y = transform->scale.y * vel_scale * 4.0f;
            splash_vel.z = transform->scale.z * vel_scale;
            UiSprite_Math_0138(sprite, &splash_vel, 0x8000);
            if (sound_pos == NULL) {
                Archive_Math_0176((u16)sound_id, splash_pos);
            }
        }
    }
    if (sound_pos != NULL) {
        Archive_Math_0176((u16)sound_id, sound_pos);
    }
}

static s32 Vfx_F32ToS32Bits(f32 value) {
    s32 bits = 0;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

f32 GfxVfx_Math_0159(void *motion_ptr, void *actor_ptr) {
    VfxMotionState *motion = motion_ptr;
    VfxActorContext *actor = actor_ptr;
    s32 *actor_flags = actor->actor_flags;
    VfxTransformState *transform = actor->transform;
    VfxRaycastResult ray_results[2];
    Vec3f probe_pos;
    Vec3f probe_dir;
    Vec3f splash_pos;
    VfxHitContact *contact;
    VfxHitContact *fallback_contact;
    VfxHitContact *chosen_contact;
    s16 *collider = NULL;
    s16 floor_dist_int = 0;
    f32 dx = motion->vel.x;
    f32 dy = motion->vel.y;
    f32 dz = motion->vel.z;
    u32 active_flags;
    u32 has_floor;
    u16 *surface_ptr;
    void *raw_env = &gWorkMem_0430;
    const s16 *env_flags = raw_env;

    motion->floor_normal_y = 0.0f;
    motion->flags_a8 &= ~VFX_FLAG_A8_RESET_PROBE_MASK;

    if (gStaticData_0931 < dy) {
        motion->flags_a8 &= ~VFX_FLAG_A8_CLEAR_RISE_MASK;
        probe_pos.x = dx + transform->pos.x;
        probe_pos.y = transform->pos.y;
        probe_pos.z = dz + transform->pos.z;
        probe_dir.x = 0.0f;
        probe_dir.y = (motion->height - dy) + dy;
        probe_dir.z = 0.0f;

        if (!(motion->flags_a8 & VFX_FLAG_A8_COLLISION_DISABLED)) {
            if (!(motion->flags_a4 & VFX_FLAG_A4_SKIP_CEILING)) {
                GfxRender_Math_0094(&probe_pos, &probe_dir, &ray_results[0]);
                motion->flags_a8 |= VFX_FLAG_A8_CEILING_PROBE_DONE;
                if (ray_results[0].flags & VFX_RAY_HIT_CEILING_MASK) {
                    dy = 0.0f;
                    motion->flags_a4 |= VFX_FLAG_A4_CEILING_HIT | VFX_FLAG_A4_DISABLE_COLLISION;
                    motion->flags_a8 |= VFX_FLAG_A8_CEILING_STOP;
                    motion->vel.y = 0.0f;
                }
            }
            if (!(motion->flags_a4 & VFX_FLAG_A4_DISABLE_COLLISION)) {
                GfxRender_Math_0093(&probe_pos, &probe_dir, &ray_results[0]);
                motion->flags_a8 |= VFX_FLAG_A8_FLOOR_PROBE_DONE;
                if (!(motion->flags_a8 & VFX_FLAG_A8_COLLISION_DISABLED) &&
                    (ray_results[0].flags & VFX_RAY_HIT_CEILING_MASK)) {
                    transform->pos.x = ray_results[0].contacts[0].contact_pos.x;
                    transform->pos.y = ray_results[0].contacts[0].contact_pos.y + gStaticData_0932;
                    transform->pos.z = ray_results[0].contacts[0].contact_pos.z;
                    motion->flags_a8 |= VFX_FLAG_A8_ON_GROUND;
                    dx = 0.0f;
                    dy = 0.0f;
                    dz = 0.0f;
                }
            }
            motion->flags_a4 &= ~VFX_FLAG_A4_DISABLE_COLLISION;

            if ((motion->flags_a8 & VFX_FLAG_A8_IN_WATER) &&
                !(motion->flags_a4 & VFX_FLAG_A4_SKIP_SPLASH_FX) &&
                (motion->water_height < probe_pos.y)) {
                splash_pos.x = transform->pos.x;
                splash_pos.y = motion->water_height;
                splash_pos.z = transform->pos.z;
                Vfx_SpawnWaterSplash(motion, transform, &splash_pos, gStaticData_0933, 0x203, NULL);
                motion->flags_a8 &= ~VFX_FLAG_A8_IN_WATER;
            }
        }
        transform->pos.x += dx;
        transform->pos.y += dy;
        transform->pos.z += dz;
        if (!(motion->flags_a8 & VFX_FLAG_A8_IN_WATER)) {
            motion->water_height = 0.0f;
        }
        return (f32)floor_dist_int;
    }

    if (((dx != 0.0f) || (dy != 0.0f) || (dz != 0.0f) ||
         !(motion->flags_a8 & VFX_FLAG_A8_ON_GROUND) ||
         (motion->flags_a4 & VFX_FLAG_A4_ALLOW_IDLE_STEP) ||
         (motion->flags_a8 & VFX_FLAG_A8_NO_SNAP_XZ)) &&
        !(motion->flags_a4 & VFX_FLAG_A4_DISABLE_COLLISION)) {
        motion->flags_a4 &= ~VFX_FLAG_A4_ALLOW_IDLE_STEP;
        probe_pos.x = dx + transform->pos.x;
        probe_pos.y = dy + transform->pos.y;
        probe_pos.z = dz + transform->pos.z;
        GfxRender_Math_0090(&probe_pos, &ray_results[0]);
        if (*env_flags & 0x1000) {
            ray_results[1].flags = VFX_RAY_VALID_MASK;
        }
        motion->flags_a8 |= VFX_FLAG_A8_FLOOR_PROBE_DONE;
        if ((ray_results[0].flags & VFX_RAY_VALID_MASK) &&
            (ray_results[1].flags & VFX_RAY_VALID_MASK)) {
            transform->pos.x += dx;
            transform->pos.y += dy;
            transform->pos.z += dz;
            return 0.0f;
        }

        if (ray_results[0].flags & VFX_RAY_HIT_FLOOR) {
            active_flags = ray_results[0].flags;
            contact = &ray_results[0].contacts[0];
            fallback_contact = &ray_results[0].contacts[1];
        } else {
            active_flags = ray_results[1].flags & ~VFX_RAY_HIT_FLOOR;
            contact = &ray_results[1].contacts[0];
            fallback_contact = &ray_results[1].contacts[1];
        }

        if (!(motion->flags_a8 & VFX_FLAG_A8_COLLISION_DISABLED)) {
            chosen_contact = contact;
            surface_ptr = contact->surface_ptr;
            if ((surface_ptr != NULL) && (contact->dist <= (motion->height * gStaticData_0934))) {
                if (active_flags & VFX_RAY_COLLIDER_PRIMARY) {
                    collider = contact->collider_ptr;
                }
            } else {
                if (ray_results[1].flags & VFX_RAY_HIT_FLOOR) {
                    if (ray_results[1].flags & VFX_RAY_WALL_HIT) {
                        motion->water_height = ray_results[1].contacts[0].contact_pos.y;
                    } else {
                        motion->water_height = ray_results[1].contacts[1].contact_pos.y;
                    }
                    if (!(motion->flags_a8 & VFX_FLAG_A8_IN_WATER) &&
                        (probe_pos.y <= motion->water_height)) {
                        splash_pos.x = transform->pos.x;
                        splash_pos.y = motion->water_height;
                        splash_pos.z = transform->pos.z;
                        Vfx_SpawnWaterSplash(motion, transform, &splash_pos, gStaticData_0935, 0x20B,
                                             &probe_pos);
                        motion->flags_a8 |= VFX_FLAG_A8_IN_WATER;
                    }
                    if (motion->water_height < probe_pos.y) {
                        motion->flags_a8 &= ~VFX_FLAG_A8_IN_WATER;
                    }
                } else {
                    motion->flags_a8 &= ~VFX_FLAG_A8_IN_WATER;
                    motion->water_height = 0.0f;
                }
                chosen_contact = fallback_contact;
                surface_ptr = fallback_contact->surface_ptr;
                if (active_flags & VFX_RAY_COLLIDER_SECONDARY) {
                    collider = fallback_contact->collider_ptr;
                }
            }

            if (surface_ptr == NULL) {
                active_flags &= ~VFX_RAY_HIT_FLOOR;
            } else {
                motion->floor_attr = *surface_ptr & 0xFFU;
            }

            if ((motion->surface_ctrl != NULL) &&
                (active_flags & VFX_RAY_HIT_FLOOR) &&
                (*actor_flags >= 0)) {
                VfxSurfaceEffect *effect = UiSprite_Step_0162(motion->surface_ctrl);
                if (effect != NULL) {
                    effect->flags |= 0x100U;
                    effect->contact_y = chosen_contact->contact_pos.y;
                    effect->normal = chosen_contact->normal;
                }
            }

            if (collider != NULL) {
                if ((Memory_IsInArenaBounds(collider) != 0) &&
                    (*collider & 0x800) &&
                    (chosen_contact->dist >= -3.5f)) {
                    if (!(motion->flags_a8 & VFX_FLAG_A8_NO_SNAP_XZ)) {
                        probe_pos.y = chosen_contact->contact_pos.y + gStaticData_0936;
                    }
                    transform->pos = probe_pos;
                    WorldGen_Leaf_0156(collider, transform);
                    motion->vel.x = 0.0f;
                    motion->vel.y = 0.0f;
                    motion->vel.z = 0.0f;
                    if (motion->flags_a8 & VFX_FLAG_A8_FORCE_AIRBORNE) {
                        motion->flags_a8 |= VFX_FLAG_A8_SNAP_GROUND_FLAG;
                    }
                    motion->flags_a8 |= VFX_FLAG_A8_NO_SNAP_XZ | VFX_FLAG_A8_ON_GROUND;
                    if (motion->flags_a8 & VFX_FLAG_A8_STEP_CLIMB) {
                        motion->flags_a8 &= ~VFX_FLAG_A8_STEP_CLIMB_MASK;
                    }
                    if (!(motion->flags_a8 & VFX_FLAG_A8_IN_WATER)) {
                        motion->water_height = 0.0f;
                    }
                    return 0.0f;
                }
            }

            has_floor = active_flags & VFX_RAY_HIT_FLOOR;
            motion->flags_a8 &= ~VFX_FLAG_A8_NO_SNAP_XZ;
            if ((has_floor != 0U) && (surface_ptr != NULL)) {
                if (gStaticData_0937 <= chosen_contact->dist) {
                    if (!(motion->flags_a8 & VFX_FLAG_A8_NO_SNAP_XZ)) {
                        probe_pos.x = chosen_contact->contact_pos.x;
                        probe_pos.z = chosen_contact->contact_pos.z;
                    }
                    probe_pos.y = chosen_contact->contact_pos.y + gStaticData_0938;
                    if (((motion->flags_a4 >> VFX_BOUNCE_SHIFT) & VFX_BOUNCE_MASK) == 0U) {
                        motion->vel.y = 0.0f;
                    }
                    if (motion->flags_a8 & VFX_FLAG_A8_FORCE_AIRBORNE) {
                        motion->flags_a8 |= VFX_FLAG_A8_SNAP_GROUND_FLAG;
                    }
                    (void)GfxVfx_Leaf_0182((s32)motion->floor_attr);
                } else {
                    has_floor = 0U;
                }
            }

            if (chosen_contact != NULL) {
                floor_dist_int = (s16)(s32)chosen_contact->dist;
            }

            if (has_floor == 0U) {
                motion->floor_normal_y = 0.0f;
                transform->pos.y = probe_pos.y;
            } else {
                u32 bounce = (motion->flags_a4 >> VFX_BOUNCE_SHIFT) & VFX_BOUNCE_MASK;
                motion->floor_normal_y = chosen_contact->normal.y;
                if ((bounce != 0U) && ((f64)motion->vel.y < -1.0)) {
                    f32 denom = (f32)(bounce + 1U);
                    motion->flags_a8 |= VFX_FLAG_A8_SNAP_GROUND_FLAG;
                    motion->vel.y = (motion->vel.y * -1.0f) * (1.0f / denom);
                    if (motion->vel.y < gStaticData_0939) {
                        transform->pos.y = probe_pos.y;
                        motion->vel.y = 0.0f;
                    }
                } else {
                    motion->flags_a8 |= VFX_FLAG_A8_ON_GROUND;
                    if (((probe_pos.y - transform->pos.y) >= 1.0f) &&
                        !(motion->flags_a8 & VFX_FLAG_A8_NO_STEP_UP)) {
                        motion->flags_a8 |= VFX_FLAG_A8_STEP_CLIMB;
                        transform->pos.y += 1.0f;
                        if ((probe_pos.y - transform->pos.y) >= 6.0f) {
                            probe_pos.x = transform->pos.x;
                            probe_pos.z = transform->pos.z;
                        }
                    } else {
                        transform->pos.y = probe_pos.y;
                        motion->vel.y = 0.0f;
                        if (motion->flags_a8 & VFX_FLAG_A8_STEP_CLIMB) {
                            motion->flags_a8 &= ~VFX_FLAG_A8_STEP_CLIMB_MASK;
                        }
                    }
                }
            }

            if (motion->flags_a8 & VFX_FLAG_A8_ON_GROUND) {
                f32 horiz_sq = (motion->vel.x * motion->vel.x) + (motion->vel.z * motion->vel.z);
                if (gStaticData_0940 <= __osSdkHelper_118(horiz_sq)) {
                    f32 slide = chosen_contact->normal.y * motion->slope_slide_scale;
                    probe_pos.x -= chosen_contact->normal.x * slide;
                    probe_pos.z -= chosen_contact->normal.z * slide;
                }
            }
            transform->pos.x = probe_pos.x;
            transform->pos.z = probe_pos.z;
        }
    } else {
        motion->flags_a4 &= ~VFX_FLAG_A4_DISABLE_COLLISION;
        motion->flags_a4 |= VFX_FLAG_A4_IDLE_FALLBACK;
        transform->pos.x += dx;
        transform->pos.y += dy;
        transform->pos.z += dz;
    }

    if (!(motion->flags_a8 & VFX_FLAG_A8_IN_WATER)) {
        motion->water_height = 0.0f;
    }
    return (f32)floor_dist_int;
}

f32 GfxVfx_Math_0160(s16 yaw, s16 target_yaw, void *motion_ptr, void *actor_ptr) {
    VfxMotionState *motion = motion_ptr;
    VfxActorContext *actor = actor_ptr;
    VfxTransformState *transform = actor->transform;
    VfxRaycastResult ray_result;
    Vec3f probe_pos;
    f32 hit_dist = 0.0f;
    f32 probe_bias;
    f32 sec_nx;
    f32 sec_nz;

    GfxVfx_Math_0158(&motion->vel, motion, actor);
    motion->flags_a8 &= ~(VFX_FLAG_A8_WALL_PROBE_DONE | VFX_FLAG_A8_WALL_QUAD_2);

    if ((!(motion->flags_a8 & VFX_FLAG_A8_WATER_ENABLE) &&
         !(motion->flags_a8 & VFX_FLAG_A8_WALL_OUT_OF_ARC) &&
         !(motion->flags_a8 & VFX_FLAG_A8_WALL_PROBE_B) &&
         !(motion->flags_a8 & VFX_FLAG_A8_WALL_PROBE_A) &&
         !(motion->flags_a8 & VFX_FLAG_A8_WALL_PUSHED) &&
         !(motion->flags_a8 & VFX_FLAG_A8_WALL_HIT) &&
         (motion->vel.y == 0.0f) &&
         !(motion->flags_a8 & VFX_FLAG_A8_FREE_MOTION) &&
         (motion->probe_dist > 0.0f)) ||
        (motion->flags_a4 & VFX_FLAG_A4_SKIP_FLOOR)) {
        motion->flags_a4 &= ~VFX_FLAG_A4_SKIP_FLOOR;
        if (!(motion->flags_a4 & VFX_FLAG_A4_CEILING_HIT)) {
            return 0.0f;
        }
    }

    motion->flags_a8 &= ~VFX_FLAG_A8_WALL_RESET_MASK;
    motion->flags_a4 &= ~VFX_FLAG_A4_CEILING_HIT;
    motion->probe_dist = motion->radius;

    probe_pos.x = transform->pos.x + motion->vel.x;
    probe_pos.y = transform->pos.y + motion->vel.y;
    probe_pos.z = transform->pos.z + motion->vel.z;

    probe_bias = -1.0f;
    if ((motion->flags_a4 & VFX_FLAG_A4_CORNER_PUSH) ||
        (motion->flags_a8 & VFX_FLAG_A8_WALL_PROBE_A)) {
        probe_bias = 0.0f;
    }
    if ((motion->flags_a4 & VFX_FLAG_A4_PROBE_BIAS_MASK) ||
        (motion->flags_a8 & VFX_FLAG_A8_WALL_PROBE_B)) {
        probe_bias = 6.0f;
        if (motion->flags_a4 & VFX_FLAG_A4_PROBE_BIAS_MASK) {
            motion->flags_a4 |= VFX_FLAG_A4_PROBE_HIGH;
        }
    }
    motion->flags_a4 &= ~VFX_FLAG_A4_CORNER_PUSH;

    GfxRender_Math_0096(&probe_pos,
                        Vfx_F32ToS32Bits(2.0f * motion->radius),
                        Vfx_F32ToS32Bits(motion->height),
                        Vfx_F32ToS32Bits(probe_bias),
                        &ray_result);
    motion->flags_a8 |= VFX_FLAG_A8_WALL_PROBE_DONE;

    if (!(motion->flags_a8 & VFX_FLAG_A8_COLLISION_DISABLED)) {
        sec_nx = 0.0f;
        sec_nz = 0.0f;
        if (ray_result.flags & VFX_RAY_WALL_HIT) {
            f32 nx0 = ray_result.contacts[0].normal.x;
            f32 nz0 = ray_result.contacts[0].normal.z;
            s16 wall_ang;

            motion->flags_a8 |= VFX_FLAG_A8_WALL_HIT;
            hit_dist = ray_result.contacts[0].dist;
            motion->wall_angle_secondary = 0;
            motion->wall_angle = 0;

            if ((nx0 != 0.0f) || (nz0 != 0.0f)) {
                motion->wall_angle = CoreObj_Math_0112(-nz0, nx0);
                motion->wall_angle_secondary = motion->wall_angle;
            }

            if ((ray_result.flags & VFX_RAY_WALL_SECONDARY) &&
                (ray_result.contacts[1].dist < motion->radius)) {
                f32 sum_x = nx0 + ray_result.contacts[1].normal.x;
                f32 sum_z = nz0 + ray_result.contacts[1].normal.z;

                sec_nx = ray_result.contacts[1].normal.x;
                sec_nz = ray_result.contacts[1].normal.z;
                motion->flags_a8 |= VFX_FLAG_A8_WALL_CORNER;
                if ((sum_x != 0.0f) || (sum_z != 0.0f)) {
                    motion->wall_angle = CoreObj_Math_0112(-sum_z, sum_x);
                } else {
                    motion->wall_angle = 0;
                }
            }

            wall_ang = motion->wall_angle;
            if ((((yaw - wall_ang) + 0x4000) & 0xFFFF) >= 0x8001) {
                motion->flags_a8 |= VFX_FLAG_A8_WALL_OUT_OF_ARC;
            } else if ((((target_yaw - wall_ang) + 0x4000) & 0xFFFF) >= 0x8001) {
                motion->flags_a8 |= VFX_FLAG_A8_WALL_OUT_OF_ARC;
            }

            motion->flags_a8 &= ~VFX_FLAG_A8_WALL_QUAD_2;
            if (Angle_QuantizeQuadrant((s16)(motion->wall_angle - yaw)) == 2) {
                motion->flags_a8 |= VFX_FLAG_A8_WALL_QUAD_2;
            } else {
                motion->flags_a8 &= ~VFX_FLAG_A8_NO_STEP_UP;
            }

            if (ray_result.contacts[0].dist < motion->radius) {
                f32 push0 = motion->radius - ray_result.contacts[0].dist;
                f32 push1 = motion->radius - ray_result.contacts[1].dist;

                motion->vel.x += nx0 * push0;
                motion->vel.z += nz0 * push0;
                motion->vel.x += sec_nx * push1;
                motion->flags_a8 |= VFX_FLAG_A8_WALL_PUSHED;
                motion->probe_dist = 0.0f;
                motion->vel.z += sec_nz * push1;

                if (motion->flags_a8 & VFX_FLAG_A8_WALL_CORNER) {
                    motion->flags_a4 |= VFX_FLAG_A4_CORNER_PUSH;
                    if (motion->wall_contact_frames < 0x10) {
                        motion->wall_contact_frames++;
                    } else {
                        motion->flags_a8 |= VFX_FLAG_A8_WALL_STUCK;
                    }
                } else {
                    motion->flags_a8 &= ~VFX_FLAG_A8_WALL_STUCK;
                }
            } else {
                motion->wall_contact_frames = 0;
                motion->flags_a8 &= ~VFX_FLAG_A8_WALL_STUCK;
            }
        }
    }

    return hit_dist;
}

s32 GfxVfx_Step_0161(s32 mode, void *pos, void *dir, void *out_flags) {
    s32 *flags_ptr = out_flags;

    switch (mode % 3) {
    case VFX_RAY_PROBE_MODE_STANDARD:
        GfxRender_Math_0093(pos, dir, out_flags);
        break;
    case VFX_RAY_PROBE_MODE_BIASED:
        GfxRender_Math_0095(pos, dir, Vfx_F32ToS32Bits(0.01f), Vfx_F32ToS32Bits(-0.01f), out_flags);
        break;
    case VFX_RAY_PROBE_MODE_CEILING:
        GfxRender_Math_0094(pos, dir, out_flags);
        break;
    }

    return *flags_ptr;
}

s16 GfxVfx_Step_0162(void *actor_ptr) {
    void *raw_target = &gWorkMem_0460;
    VfxTransformState *const *target_ptr = raw_target;
    VfxTransformState *target = *target_ptr;

    return GfxVfx_Math_0163(&target->pos, actor_ptr);
}

s16 GfxVfx_Math_0163(void *target_pos_ptr, void *actor_ptr) {
    Vec3f *target_pos = target_pos_ptr;
    VfxActorContext *actor = actor_ptr;
    VfxTransformState *transform = actor->transform;
    f32 dx = target_pos->x - transform->pos.x;
    f32 dz = target_pos->z - transform->pos.z;
    f32 dist = __osSdkHelper_118((dx * dx) + (dz * dz));
    f32 nx = 0.0f;
    f32 nz = 0.0f;
    s16 angle = 0;

    if (dist != 0.0f) {
        f32 inv_dist = 1.0f / dist;
        nx = dx * inv_dist;
        nz = dz * inv_dist;
    }

    if ((nx != 0.0f) || (nz != 0.0f)) {
        angle = CoreObj_Math_0112(-nz * 10.0f, nx * 10.0f);
    }

    return angle;
}

f32 GfxVfx_Leaf_0164(void *param0, void *out_pos_ptr, void *node_ptr, s32 unused) {
    Vec3f *out_pos = out_pos_ptr;
    VfxTreeNode *node = node_ptr;
    void *raw_ctx = &gWorkMem_0459;
    VfxTreeActorContext *const *ctx_ptr = raw_ctx;
    VfxTreeActorContext *ctx = *ctx_ptr;
    Vec3f *default_target = &ctx->root_node->first_child->first_child->first_child->target_pos;
    Vec3f *src_pos = default_target;

    (void)unused;

    if ((node != NULL) && ((node->kind & 0x7FF) == 0x100) &&
        (node->flags < 0) && (node->override_pos != NULL)) {
        src_pos = node->override_pos;
    }

    *out_pos = *src_pos;
    return Archive_Step_0092(default_target, param0);
}
