/* Projectile/particle physics step, raycast collision, bounce, and impact VFX helpers. */
#include "game_api.h"
#include "gfx/effects_and_particles_iota.h"

static f32 iota_sqrtf(f32 value) {
    f32 guess;
    s32 i;

    if (value <= 0.0f) {
        return 0.0f;
    }
    guess = value * 0.5f;
    if (guess < 1.0f) {
        guess = 1.0f;
    }
    for (i = 0; i < 8; i++) {
        guess = 0.5f * (guess + (value / guess));
    }
    return guess;
}

void GfxVfx_Leaf_0190(void *src_pos_ptr, f32 scale, void *hit_ptr, void *dst_pos_ptr) {
    Vec3f *src_pos = src_pos_ptr;
    CvlIotaCollisionHit *hit = hit_ptr;
    Vec3f *dst_pos = dst_pos_ptr;
    f32 vertical_scale;

    if (hit->surface_ptr != NULL) {
        vertical_scale = hit->normal.y * scale;
        dst_pos->x = src_pos->x - (hit->normal.x * vertical_scale);
        dst_pos->y = src_pos->y + (hit->normal.y * vertical_scale);
        dst_pos->z = src_pos->z - (hit->normal.z * vertical_scale);
    }
}

s32 GfxVfx_Math_0191(void *effect_ptr, void *owner_ptr) {
    CvlIotaEffectState *effect = effect_ptr;
    CvlIotaOwnerActor *owner = owner_ptr;
    CvlIotaRayResult ray_results[2];
    CvlIotaVisualBlock local_visual;
    CvlIotaSplashDesc splash_desc;
    Vec3f scale_vec;
    Vec3f ray_diff;
    Vec3f offset_vec;
    Vec3f dir_vec;
    Vec3s rot;
    Vec3s align_rot;
    u8 align_buf[12];
    CvlIotaCollisionHit *hit;
    Vec3f *vel;
    Vec3f *owner_pos;
    Vec3f *active_probe;
    Vec3f *normal;
    Vec3f *impact_pos;
    CvlIotaVisualBlock *vis;
    CvlIotaSpriteNode *impact_sprite;
    CvlIotaSpriteNode *splash_sprite;
    void *raw_ptr;
    u32 contact_flags;
    u32 hit_flags;
    u32 mode_bits;
    u32 draw_mode;
    u32 sprite_mode;
    s16 base_angle;
    f32 drag;
    f32 volume;
    f32 bounce_speed;
    u8 step;
    u8 probe_idx;
    u16 surface_id;
    u16 *tick_ptr;

    contact_flags = 0;
    impact_pos = NULL;
    active_probe = NULL;
    normal = NULL;
    base_angle = 0x4000;
    vel = &effect->velocity;
    if (effect->flags & 8U) {
        base_angle = -0x4000;
    }

    ray_results[0].flags = 0;
    ray_results[1].flags = 0;
    rot.y = 0;
    rot.x = (effect->flags & 2U) ? base_angle : 0;
    rot.z = (effect->flags & 4U) ? base_angle : 0;

    vel->y += effect->gravity;

    if (effect->visual_block == NULL && (effect->flags & 0x04000000U) == 0) {
        sprite_mode = (effect->flags & 0x02000000U) ? 3U : 1U;
        if ((effect->flags & 0x80000000U) == 0) {
            CoreObj_Leaf_0010(&local_visual, sizeof(local_visual));
            vis = &local_visual;
        } else {
            vis = GfxVfx_Step_0012(owner_ptr, 2, (s32)((sprite_mode << 8) & 0xFFFFU));
            if (vis == NULL) {
                return 0;
            }
        }

        mode_bits = effect->flags & 0x101U;
        if (mode_bits == 1U) {
            draw_mode = 4U;
            vis->draw_flags &= 0x8FFFU;
            vis->draw_flags |= (u16)((effect->color_idx & 7U) << 12);
        } else if (mode_bits == 0x100U) {
            draw_mode = 2U;
        } else {
            draw_mode = 5U;
        }

        vis->draw_flags &= 0xF9FFU;
        vis->draw_flags |= (u16)((draw_mode & 7U) << 9);
        vis->model_id = effect->model_id;
        vis->scale_param = effect->scale_param;
        vis->scale = effect->scale;
        if (effect->override_id != 0) {
            vis->override_id = effect->override_id;
        }

        if ((effect->flags & 0x80000000U) == 0) {
            if (UiSprite_Math_0120(effect->sprite_obj, vis, 0x2000U, (s16)sprite_mode) == NULL) {
                return 0;
            }
            effect->visual_block = effect->sprite_obj->child->data_link->visual_ptr;
        } else {
            effect->visual_block = vis;
        }
    }

    if (effect->gravity == 0.0f) {
        drag = 1.0f;
    } else {
        drag = gStaticData_0945;
    }
    vel->x *= drag;
    vel->z *= drag;

    owner_pos = &owner->pos;
    Archive_Leaf_0095(owner_pos, owner_pos, vel);
    if (WorldGen_Leaf_0011(owner_pos) != 0) {
        if ((effect->flags & 0x400U) == 0) {
            effect->flags |= 0x4000U;
            return 0;
        }
    }

    switch (effect->move_mode) {
        case CVL_IOTA_MOVE_MODE_1:
            CoreMath_Math_0001(owner_ptr, 0, vel->x, vel->y, vel->z);
            break;
        case CVL_IOTA_MOVE_MODE_2:
        case CVL_IOTA_MOVE_MODE_3:
            CoreMath_Math_0003(owner_ptr, 0, -vel->x, -vel->y, -vel->z);
            break;
        default:
            break;
    }

    step = effect->step_counter;
    effect->step_counter = (u8)(step + 1U);
    if ((step & effect->step_mask) == 0) {
        probe_idx = (u8)(effect->probe_phase % 3U);
        effect->probe_phase++;
        if (probe_idx == 0U) {
            active_probe = &effect->probe_0;
            if ((effect->flags & 0x00400000U) == 0) {
                Archive_Leaf_0096(&ray_diff, owner_pos, active_probe);
                GfxRender_Math_0093(active_probe, &ray_diff, &ray_results[0]);
            }
            Archive_Leaf_0097(active_probe, owner_pos);
        } else if (probe_idx == 1U) {
            active_probe = &effect->probe_1;
            if ((effect->flags & 0x00200000U) == 0) {
                Archive_Leaf_0096(&ray_diff, owner_pos, active_probe);
                GfxRender_Math_0095(active_probe, &ray_diff, 0x3C23D70A, (s32)0xBC23D70AU, &ray_results[0]);
            }
            Archive_Leaf_0097(active_probe, owner_pos);
        } else if (probe_idx == 2U) {
            active_probe = &effect->probe_2;
            if ((effect->flags & 0x00800000U) == 0) {
                Archive_Leaf_0096(&ray_diff, owner_pos, active_probe);
                GfxRender_Math_0094(active_probe, &ray_diff, &ray_results[0]);
            }
            Archive_Leaf_0097(active_probe, owner_pos);
        }
    }

    if (ray_results[0].flags & 0x20000000U) {
        hit_flags = ray_results[0].flags;
        hit = &ray_results[0].hit;
    } else {
        hit_flags = ray_results[1].flags & 0xDFFFFFFFU;
        hit = &ray_results[1].hit;
    }

    effect->hit_flags = hit_flags;
    effect->flags &= ~0x200U;
    if (hit_flags & 0x10000000U) {
        normal = &hit->normal;
        impact_pos = &hit->hit_pos;
        Archive_Leaf_0097(owner_pos, impact_pos);
        Archive_Leaf_0095(owner_pos, owner_pos, normal);
        Archive_Leaf_0097(active_probe, owner_pos);

        if (hit_flags & 0x0A000000U) {
            effect->flags |= 0x200U;
            contact_flags = 2U;
            if (effect->flags & 0x10000000U) {
                if (normal != NULL && (normal->z + (normal->x + normal->y)) != 0.0f) {
                    Archive_Math_0109(vel, vel, normal);
                }
                if (effect->flags & 0x10000000U) {
                    contact_flags |= 1U;
                }
            }
        }

        if (hit_flags & 0x04000000U) {
            contact_flags |= 4U;
            if (effect->flags & 0x08000000U) {
                contact_flags |= 1U;
                if (normal != NULL && (normal->z + (normal->x + normal->y)) != 0.0f) {
                    Archive_Math_0109(vel, vel, normal);
                }
            }
        }
    }

    if ((effect->flags & 0x02000000U) && impact_pos == NULL) {
        vis = effect->visual_block;
        if (vis != NULL && (vis->anim_done_a != 0 || vis->anim_done_b != 0)) {
            if (effect->flags & 0x40U) {
                vel->z = 0.0f;
                vel->x = 0.0f;
            } else {
                impact_pos = owner_pos;
            }
            if (effect->end_sfx_id != 0) {
                Archive_Math_0176((u16)effect->end_sfx_id, owner_pos);
            }
        }
    }

    if (effect->flags & 0x40000U) {
        raw_ptr = &gWorkMem_0421;
        tick_ptr = raw_ptr;
        if ((*tick_ptr & 3U) == 0U) {
            offset_vec.y = 0.25f;
            scale_vec.y = 1.0f;
            scale_vec.x = 1.0f;
            scale_vec.z = 1.0f;
            offset_vec.x = 0.0f;
            offset_vec.z = 0.0f;
            WorldCol_Leaf_0048(owner_pos, &offset_vec, &scale_vec, NULL, 0x1E);
        }
        if (contact_flags & 2U) {
            effect->flags &= 0xFFFBFFFFU;
        }
    }

    if (impact_pos != NULL) {
        if (contact_flags & 2U) {
            surface_id = *hit->surface_ptr & 0xFFU;
            if (GfxVfx_Leaf_0181((s32)surface_id) != 0) {
                CvlIotaSplashDesc *src_splash;
                raw_ptr = &gStaticData_0317;
                src_splash = raw_ptr;
                splash_desc = *src_splash;
                splash_desc.words[0] = (splash_desc.words[0] | 0x00100000U) & 0xF7FFFFFFU;
                splash_sprite = UiSprite_Step_0115(0, 0xE, owner_pos, NULL, &splash_desc, 0x20800000);
                if (splash_sprite != NULL) {
                    scale_vec.x = gStaticData_0946;
                    scale_vec.z = gStaticData_0946;
                    scale_vec.y = owner->splash_scale_y;
                    UiSprite_Math_0138(splash_sprite, &scale_vec, 0x8000U);
                    if (effect->flags & 0x20U) {
                        UiSprite_Step_0137(splash_sprite, &rot, 0x8000U);
                    }
                    contact_flags &= ~1U;
                    effect->flags |= 0x8000U;
                }
            } else if (surface_id == 0x17U) {
                contact_flags &= ~1U;
                effect->flags |= 0x8000U;
            }
        }

        if (effect->hit_sfx_id != 0) {
            volume = (effect->flags & 0x2000U) ? 0.5f : 1.0f;
            Archive_Math_0179(effect->hit_sfx_id, (s32)(size_t)impact_pos, volume);
        }

        if (effect->impact_vfx_id != 0) {
            if ((effect->flags & 0x1000U) == 0 && ((contact_flags & 1U) == 0 || (effect->flags & 0x100000U) == 0)) {
                impact_sprite = UiSprite_Step_0113((s32)effect->impact_vfx_id, (s16)effect->impact_vfx_id, impact_pos, 0x20000000);
                if (impact_sprite != NULL) {
                    if (effect->flags & 0x20000000U) {
                        CvlIotaVisualBlock *child_vis = NULL;
                        child_vis = UiSprite_Step_0160(impact_sprite);
                        impact_sprite->flags &= 0xFF3FFFFFU;
                        if (child_vis != NULL) {
                            child_vis->model_id &= 0xFF9FU;
                            if (normal->x != 0.0f || normal->z != 0.0f) {
                                CoreMath_Math_0003(child_vis, 0, normal->x, normal->y, normal->z);
                                CoreObj_Math_0089(&child_vis->matrix_buf, align_buf, &align_rot);
                                child_vis->model_id &= 0xDFFFU;
                                rot.x += align_rot.x;
                                rot.y += align_rot.y;
                                rot.z += align_rot.z;
                            } else {
                                s16 pitch_adj = -0x4000;
                                if (normal->y < 0.0) {
                                    pitch_adj = 0x4000;
                                }
                                rot.x += pitch_adj;
                            }
                        } else if (normal->x == 0.0f && normal->z == 0.0f) {
                            s16 pitch_adj = -0x4000;
                            if (normal->y < 0.0) {
                                pitch_adj = 0x4000;
                            }
                            rot.x += pitch_adj;
                        }
                    }

                    if (effect->flags & 0x20U) {
                        if (effect->flags & 0x80000U) {
                            /* CoreObj_Math_0112 returns void in game_api.h; yaw comes from atan2(vx, vz) */
                            CoreObj_Math_0112(vel->x, vel->z);
                            rot.y = 0;
                            if (vel->x == vel->z) {
                                rot.y = 0;
                            }
                        }
                        UiSprite_Step_0137(impact_sprite, &rot, 0x8000U);
                    }

                    if ((effect->flags & 0x80000000U) == 0 && (effect->flags & 0x800U)) {
                        UiSprite_Step_0144(impact_sprite, owner->anim_param_a, 0x800U);
                        UiSprite_Step_0144(impact_sprite, owner->anim_param_b, 0x400U);
                    }
                    if ((effect->flags & 0x80000000U) == 0 && effect->attach_mode == 1U) {
                        UiSprite_Leaf_0125(impact_sprite->attach_target, (s16)effect->attach_param);
                    }
                }
            }
        }

        if (effect->flags & 0x01000000U) {
            if (effect->flags & 0x80000000U) {
                if (effect->visual_block != NULL) {
                    Flags_SetHighBit16(effect->visual_block);
                    effect->visual_block = NULL;
                }
            } else {
                UiSprite_Step_0163(effect->sprite_obj);
            }
            effect->flags |= 0x04000000U;
        }

        if (contact_flags & 1U) {
            bounce_speed = iota_sqrtf((vel->z * vel->z) + (vel->x * vel->x + vel->y * vel->y)) * 0.5f;
            Archive_Math_0102(&dir_vec, vel);
            Archive_Leaf_0099(vel, &dir_vec, bounce_speed);
            if (contact_flags & 2U) {
                effect->bounce_count--;
            }
            if (effect->bounce_count == 0U) {
                vel->z = 0.0f;
                vel->y = 0.0f;
                vel->x = 0.0f;
                return 0;
            }
            effect->flags |= 0x1000U;
        } else {
            vel->z = 0.0f;
            vel->y = 0.0f;
            vel->x = 0.0f;
            return 0;
        }
    }

    if ((effect->flags & 0x80000000U) == 0 && effect->scale_step != 0.0f) {
        /* UiSprite_Step_0163 returns s32 in game_api.h */
        (void)UiSprite_Step_0163(effect->sprite_obj);
        if (effect->sprite_obj != NULL) {
            scale_vec.z = effect->scale_step;
            scale_vec.y = effect->scale_step;
            scale_vec.x = effect->scale_step;
            UiSprite_Math_0138(effect->sprite_obj, &scale_vec, 0x2000U);
        }
    }

    return 1;
}

void * GfxVfx_Leaf_0192(void *out_pos_ptr, void *node_ptr) {
    Vec3f *out_pos = out_pos_ptr;
    CvlIotaUpdateNode *node = node_ptr;
    CvlIotaSpriteDataLink *anchor = node->sub;
    CvlIotaSpriteDataLink *target;
    void *result = anchor;

    out_pos->x = 0.0f;
    out_pos->y = 0.0f;
    out_pos->z = 0.0f;
    target = anchor->visual_ptr;
    if (target != NULL) {
        result = target;
        out_pos->x = target->offset_pos.x;
        out_pos->y = target->offset_pos.y;
        out_pos->z = target->offset_pos.z;
    }
    return result;
}

void * GfxVfx_Leaf_0193(void *handle_ptr, s32 index) {
    CvlIotaPartHandle *handle = handle_ptr;
    CvlIotaPartNode *cur;
    s32 remaining;

    if (index == 0) {
        return handle->owner->primary_part->parent_part;
    }
    if (index == 1) {
        return handle->owner->primary_part;
    }

    remaining = index - 2;
    cur = handle->owner->chain_head;
    while (remaining != 0) {
        remaining--;
        cur = cur->next;
    }
    return cur;
}

s32 GfxVfx_Math_0194(f32 param_f, void *node_ptr) {
    CvlIotaUpdateNode *node = node_ptr;
    CvlIotaSubState *sub = node->sub;
    CvlIotaSubInner *inner = &sub->inner;
    CvlIotaOwnerActor *owner = node->owner;

    inner->state_byte |= 8U;
    if (inner->mode == 1) {
        inner->param_98 = param_f;
    } else if (inner->flags & 0x00040000U) {
        inner->timer_9C = 0.0f;
        inner->timer_94 = 0.0f;
        if (inner->mode == -2) {
            CoreMath_Step_0087(&inner->status_flags);
        }
        if ((inner->flags & 0x00080000U) && (inner->flags & 0x00010000U) == 0) {
            UiSprite_Step_0113(0x1E, 0x1E, &owner->effect_pos, 0x20000000);
            GfxRender_Step_0108(inner->render_id, 0, &owner->pos);
        }
    }
    return inner->status_flags & 0x82U;
}

void GfxVfx_Step_0195(void *node_ptr) {
    CvlIotaStepNode *node = node_ptr;
    CvlIotaOwnerActor *target = node->link->mid->target;

    GfxVfx_Step_0196(&target->effect_pos);
}
