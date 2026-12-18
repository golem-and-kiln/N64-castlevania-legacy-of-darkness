/* Ledge-grab detection and lateral ledge-traversal collision math. */
#include "game_api.h"
#include "gfx/display_list_and_model_iota.h"

typedef s16 (*CvlAngleAtan2Fn)(f32, f32);

static s32 cvl_f32_to_s32_bits(f32 value) {
    s32 bits = 0;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static u32 cvl_ptr_to_u32_addr(void *ptr) {
    u32 addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return addr;
}

static s16 cvl_compute_ledge_angle(f32 dz, f32 dx) {
    void *fn_raw = CoreObj_Math_0111;
    CvlAngleAtan2Fn atan2_fn = fn_raw;

    return atan2_fn(dz, dx);
}

static s32 cvl_is_climbable_surface(CvlSweepHitEntry *hit, u32 *out_addr) {
    u32 addr = cvl_ptr_to_u32_addr(hit->surface_obj);

    if (Memory_IsInArenaBounds(hit->surface_obj) != 0 && (*hit->surface_obj & 0x800) != 0) {
        *out_addr = addr;
        return 1;
    }
    return 0;
}

static s32 cvl_validate_ledge_floor(
    CvlSweepHitEntry *hit,
    Vec3f *probe,
    f32 base_y,
    f32 min_dy,
    f32 max_dy,
    f32 water_height,
    CvlLedgeWaterState *water,
    f32 water_limit
) {
    f32 cand_y;
    f32 dy;

    if ((f64)hit->normal.y < (f64)1.81651103f) {
        return 0;
    }
    cand_y = probe->y + hit->offset_or_frac;
    if ((water->flags & 0x800) != 0 &&
        (((f64)(cand_y - water_height) - (f64)1.44999993f) <= (f64)water_limit)) {
        return 0;
    }
    dy = cand_y - base_y;
    if (dy < min_dy || max_dy < dy) {
        return 0;
    }
    probe->y = cand_y;
    return 1;
}

static s32 cvl_count_ledge_hits(CvlSweepResult *ray_res, f32 max_dy, CvlSweepHitEntry **out_hit) {
    s32 count = 0;

    if ((ray_res->flags & 0x8000) != 0 &&
        -max_dy < ray_res->hits[0].offset_or_frac &&
        ray_res->hits[0].offset_or_frac < max_dy) {
        count = 1;
        *out_hit = &ray_res->hits[0];
    }
    if ((ray_res->flags & 0x800) != 0 &&
        -max_dy < ray_res->hits[1].offset_or_frac &&
        ray_res->hits[1].offset_or_frac < max_dy) {
        count += 1;
        *out_hit = &ray_res->hits[1];
    }
    return count;
}

s32 GfxModel_Math_0126(void *node) {
    void *raw_input = gWorkMem_0110;
    CvlLedgeInputState *input = raw_input;
    void *raw_ceiling = gWorkMem_0135;
    CvlLedgeCeilingState *ceiling = raw_ceiling;
    void *raw_water = gWorkMem_0124;
    CvlLedgeWaterState *water = raw_water;
    void *raw_water_lim = &gWorkMem_0132;
    f32 *water_limit_ptr = raw_water_lim;
    void *raw_slot_idx = &gWorkMem_0436;
    s16 *slot_idx_ptr = raw_slot_idx;
    void *raw_heights = gStaticData_0147;
    f32 *heights = raw_heights;
    void *raw_hit_pos = gStaticData_0150;
    Vec3f *hit_pos = raw_hit_pos;
    void *raw_ledge_angle = gStaticData_0153;
    s16 *ledge_angle_ptr = raw_ledge_angle;
    CvlClimbActor *actor = node;
    CvlClimbBody *body;
    f32 scale_h;
    f32 max_dy;
    f32 min_dy;
    f32 half_h;
    CvlSweepResult sweep_res;
    CvlSweepResult ray_res;
    Vec3f probe;
    Vec3f delta;
    s32 wall_flags = 0;
    s32 use_secondary;
    CvlSweepHitEntry *hit;
    f32 frac;
    f32 dy;
    f32 check_h;

    if (input->active == 0 || (input->flags & 0x8000U) == 0) {
        return 0;
    }

    body = &actor->holder->body;
    scale_h = body->height_scale;
    max_dy = (f32)((f64)scale_h * (f64)1.89999998f);
    min_dy = (f32)((f64)scale_h * (f64)1.82499993f);
    half_h = (f32)((f64)scale_h * 0.5);

    if ((ceiling->flags & 0x8000U) != 0 && ceiling->max_height < max_dy) {
        return 0;
    }

    GfxRender_Math_0096(
        &body->pos,
        cvl_f32_to_s32_bits((f32)(2.0 * (f64)body->radius)),
        cvl_f32_to_s32_bits(max_dy),
        cvl_f32_to_s32_bits(min_dy),
        &sweep_res
    );

    if ((sweep_res.flags & 0x20000000) == 0) {
        return 0;
    }

    if ((sweep_res.flags & 0x1000) != 0) {
        if ((sweep_res.flags & 0x800) != 0 && (sweep_res.flags & 0x100) == 0) {
            return 0;
        }
        probe.x = sweep_res.hits[1].normal.x + sweep_res.hits[0].normal.x;
        probe.y = sweep_res.hits[1].normal.y + sweep_res.hits[0].normal.y;
        probe.z = sweep_res.hits[1].normal.z + sweep_res.hits[0].normal.z;
        CoreObj_Math_0100(&probe, (f32)((f64)sweep_res.hits[0].offset_or_frac + 0.5));
        probe.x = body->pos.x - probe.x;
        probe.y = (body->pos.y - probe.y) + half_h;
        probe.z = body->pos.z - probe.z;
        GfxRender_Math_0090(&probe, &ray_res);
        if ((ray_res.flags & 0x20000000) == 0) {
            return 0;
        }
        use_secondary = 0;
    } else {
        frac = (f32)((f64)sweep_res.hits[0].offset_or_frac + 0.5);
        probe.x = body->pos.x - (sweep_res.hits[0].normal.x * frac);
        probe.y = (body->pos.y - (sweep_res.hits[0].normal.y * frac)) + half_h;
        probe.z = body->pos.z - (sweep_res.hits[0].normal.z * frac);
        GfxRender_Math_0090(&probe, &ray_res);

        use_secondary = 0;
        if ((ray_res.flags & 0x20000000) != 0) {
            hit = ((ray_res.flags & 0x8000) != 0) ? &ray_res.hits[0] : &ray_res.hits[1];
            use_secondary = cvl_validate_ledge_floor(
                hit,
                &probe,
                body->pos.y,
                min_dy,
                max_dy,
                heights[*slot_idx_ptr],
                water,
                *water_limit_ptr
            );
        }

        if (use_secondary == 0) {
            if ((sweep_res.flags & 0x800) == 0 || (sweep_res.flags & 0x100) != 0) {
                return 0;
            }
            frac = (f32)((f64)sweep_res.hits[1].offset_or_frac + 0.5);
            probe.x = body->pos.x - (sweep_res.hits[1].normal.x * frac);
            probe.y = (body->pos.y - (sweep_res.hits[1].normal.y * frac)) + half_h;
            probe.z = body->pos.z - (sweep_res.hits[1].normal.z * frac);
            GfxRender_Math_0090(&probe, &ray_res);
            if ((ray_res.flags & 0x20000000) == 0) {
                return 0;
            }
        }
    }

    if (use_secondary == 0) {
        hit = ((ray_res.flags & 0x8000) != 0) ? &ray_res.hits[0] : &ray_res.hits[1];
        if (cvl_validate_ledge_floor(
                hit,
                &probe,
                body->pos.y,
                min_dy,
                max_dy,
                heights[*slot_idx_ptr],
                water,
                water->surface_limit
            ) == 0) {
            return 0;
        }
    }

    gStaticData_0149 = 0;
    if ((ray_res.flags & 0x8000) != 0) {
        if ((ray_res.flags & 0x2000) != 0) {
            cvl_is_climbable_surface(&ray_res.hits[0], &gStaticData_0149);
        }
    } else if ((ray_res.flags & 0x200) != 0) {
        cvl_is_climbable_surface(&ray_res.hits[1], &gStaticData_0149);
    }

    delta.x = probe.x - body->pos.x;
    dy = probe.y - body->pos.y;
    delta.z = probe.z - body->pos.z;
    delta.y = 0.0f;
    check_h = (f32)((f64)dy + (f64)1.64999998f);
    GfxRender_Math_0095(
        &body->pos,
        &delta,
        cvl_f32_to_s32_bits((f32)((f64)check_h + 1.0)),
        cvl_f32_to_s32_bits(check_h),
        &wall_flags
    );

    if ((wall_flags & 0x10000000) != 0) {
        return 0;
    }

    hit_pos->x = probe.x;
    hit_pos->y = probe.y;
    hit_pos->z = probe.z;
    *ledge_angle_ptr = cvl_compute_ledge_angle(-delta.z, delta.x);
    return 1;
}

s32 GfxModel_Math_0127(f32 actor_arg, s32 mode) {
    void *raw_input = gWorkMem_0110;
    CvlLedgeInputState *input = raw_input;
    void *raw_ceiling = gWorkMem_0135;
    CvlLedgeCeilingState *ceiling = raw_ceiling;
    void *raw_water = gWorkMem_0124;
    CvlLedgeWaterState *water = raw_water;
    void *raw_slot_idx = &gWorkMem_0436;
    s16 *slot_idx_ptr = raw_slot_idx;
    void *raw_heights = gStaticData_0147;
    f32 *heights = raw_heights;
    void *raw_radii = gStaticData_0148;
    f32 *radii = raw_radii;
    void *raw_hit_pos = gStaticData_0150;
    Vec3f *hit_pos = raw_hit_pos;
    void *raw_hit_y = &gStaticData_0151;
    f32 *hit_y_ptr = raw_hit_y;
    void *raw_ledge_angle = gStaticData_0153;
    s16 *ledge_angle_ptr = raw_ledge_angle;
    void *raw_turn_dir = &gStaticData_0154;
    s16 *turn_dir_ptr = raw_turn_dir;
    CvlClimbActor *actor = NULL;
    CvlClimbState *actor_state;
    CvlClimbBody *body;
    f32 max_dy;
    f64 angle_diff;
    Vec3f probe;
    Vec3f probe2;
    Vec3f wall_dir;
    f32 move_x = 0.0f;
    f32 move_z = 0.0f;
    f64 turn_step;
    s16 turn_angle;
    f64 step_scale;
    CvlSweepResult ray_res;
    CvlSweepResult sweep_res;
    s32 hit_count;
    CvlSweepHitEntry *chosen_hit = NULL;
    CvlSweepHitEntry *norm_a;
    CvlSweepHitEntry *norm_b;
    s32 has_floor;
    f32 upper_dy;
    f32 lower_dy;
    f32 frac;
    f32 neg_radius;
    s32 wall_flags = 0;

    memcpy(&actor, &actor_arg, sizeof(actor_arg));
    actor_state = actor->state;

    if (input->active == 0 || (input->flags & 0x8000U) == 0) {
        return -1;
    }

    body = &actor->holder->body;
    max_dy = (f32)((f64)body->height_scale * (f64)1.52499998f);
    if ((ceiling->flags & 0x8000U) != 0 && ceiling->max_height < max_dy) {
        return -2;
    }

    if (mode == 0 && (f64)input->stick_mag > 0.5) {
        angle_diff = (f64)(s16)(input->stick_angle - actor_state->yaw);
        if (!(angle_diff < (f64)(-6.75f))) {
            if (angle_diff < (f64)(-5.88888884f)) {
                if (*turn_dir_ptr == 0) {
                    *turn_dir_ptr = 1;
                }
            } else if (angle_diff < (f64)5.88888884f) {
                return 1;
            } else if (angle_diff < (f64)6.75f) {
                if (*turn_dir_ptr == 0) {
                    *turn_dir_ptr = -1;
                }
            }
        }
    }

    probe.x = hit_pos->x;
    probe.y = hit_pos->y;
    probe.z = hit_pos->z;

    if (*turn_dir_ptr != 0) {
        turn_step = (*turn_dir_ptr == -1) ? (f64)6.5f : (f64)(-6.5f);
        turn_angle = (s16)(s32)(turn_step + (f64)(*ledge_angle_ptr));
        move_x = (f32)coss((u16)turn_angle) / 32767.0f;
        move_z = -((f32)sins((u16)turn_angle) / 32767.0f);
        step_scale = 4.5 / (f64)kFloatConst_0276;
        probe.x = (f32)((f64)probe.x + ((f64)move_x * step_scale));
        probe.z = (f32)((f64)probe.z + ((f64)move_z * step_scale));
    }

    GfxRender_Math_0090(&probe, &ray_res);
    hit_count = cvl_count_ledge_hits(&ray_res, max_dy, &chosen_hit);

    if (hit_count == 0) {
        GfxRender_Math_0090(hit_pos, &ray_res);
        hit_count = cvl_count_ledge_hits(&ray_res, max_dy, &chosen_hit);
        if (hit_count == 0) {
            return -3;
        }
        *turn_dir_ptr = 0;
        step_scale = 4.5 / (f64)kFloatConst_0276;
        probe.x = (f32)((f64)probe.x - ((f64)move_x * step_scale));
        probe.z = (f32)((f64)probe.z - ((f64)move_z * step_scale));
    }

    if (hit_count == 2) {
        if (ray_res.hits[0].offset_or_frac < -ray_res.hits[1].offset_or_frac) {
            chosen_hit = &ray_res.hits[0];
        } else {
            chosen_hit = &ray_res.hits[1];
        }
    }

    if ((f64)chosen_hit->normal.y < (f64)1.81651103f) {
        return -4;
    }

    if ((water->flags & 0x800) != 0 &&
        (((f64)((*hit_y_ptr + chosen_hit->offset_or_frac) - heights[*slot_idx_ptr]) - (f64)1.44999993f) <=
         (f64)water->surface_limit)) {
        return -5;
    }

    body->step_y += chosen_hit->offset_or_frac;
    GfxRender_Math_0003(&probe, &probe);
    probe.y = *hit_y_ptr;
    GfxRender_Math_0096(
        &probe,
        cvl_f32_to_s32_bits((f32)((f64)radii[*slot_idx_ptr] + 0.5)),
        0,
        cvl_f32_to_s32_bits(-max_dy),
        &sweep_res
    );

    if ((sweep_res.flags & 0x20000000) == 0) {
        return -6;
    }

    if ((sweep_res.flags & 0x1000) != 0) {
        if ((sweep_res.flags & 0x800) != 0 && (sweep_res.flags & 0x100) == 0) {
            return -7;
        }
        *ledge_angle_ptr = cvl_compute_ledge_angle(
            sweep_res.hits[1].normal.z + sweep_res.hits[0].normal.z,
            -(sweep_res.hits[1].normal.x + sweep_res.hits[0].normal.x)
        );
        return 0;
    }

    if ((sweep_res.flags & 0x800) != 0) {
        upper_dy = (f32)((f64)body->height_scale * (f64)1.89999998f);
        lower_dy = (f32)((f64)body->height_scale * (f64)1.82499993f);
        frac = (f32)((f64)sweep_res.hits[0].offset_or_frac + 0.5);
        probe2.x = body->pos.x - (sweep_res.hits[0].normal.x * frac);
        probe2.y = *hit_y_ptr;
        probe2.z = body->pos.z - (sweep_res.hits[0].normal.z * frac);
        GfxRender_Math_0090(&probe2, &ray_res);

        has_floor = 0;
        if ((ray_res.flags & 0x20000000) != 0) {
            if ((ray_res.flags & 0x8000) != 0) {
                if ((ray_res.flags & 0x800) != 0 &&
                    -ray_res.hits[1].offset_or_frac < ray_res.hits[0].offset_or_frac) {
                    chosen_hit = &ray_res.hits[1];
                } else {
                    chosen_hit = &ray_res.hits[0];
                }
            } else {
                chosen_hit = &ray_res.hits[1];
            }

            has_floor = cvl_validate_ledge_floor(
                chosen_hit,
                &probe2,
                body->pos.y,
                lower_dy,
                upper_dy,
                heights[*slot_idx_ptr],
                water,
                water->surface_limit
            );
        }

        if (has_floor != 0) {
            norm_a = &sweep_res.hits[0];
            norm_b = &sweep_res.hits[1];
        } else {
            norm_a = &sweep_res.hits[1];
            norm_b = &sweep_res.hits[0];
        }

        *ledge_angle_ptr = cvl_compute_ledge_angle(norm_a->normal.z, -norm_a->normal.x);
        if (*turn_dir_ptr != 0) {
            if ((f64)((move_z * norm_b->normal.z) + (move_x * norm_b->normal.x)) < 0.0) {
                neg_radius = -radii[*slot_idx_ptr];
                wall_dir.x = neg_radius * norm_b->normal.x;
                wall_dir.y = neg_radius * norm_b->normal.y;
                wall_dir.z = neg_radius * norm_b->normal.z;
                GfxRender_Math_0095(
                    &probe,
                    &wall_dir,
                    cvl_f32_to_s32_bits(upper_dy),
                    cvl_f32_to_s32_bits(0.5f),
                    &wall_flags
                );
                if ((wall_flags & 0x10000000) != 0) {
                    *turn_dir_ptr = 0;
                }
            }
        }
    } else {
        *ledge_angle_ptr = cvl_compute_ledge_angle(
            sweep_res.hits[0].normal.z,
            -sweep_res.hits[0].normal.x
        );
    }

    return 0;
}
