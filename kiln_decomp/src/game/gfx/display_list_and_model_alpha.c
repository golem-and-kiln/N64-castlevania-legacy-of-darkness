/* Model display-node flag propagation, indexed audio triggers, and collision response. */

#include "game_api.h"
static void *gfx_word_plus_50(u32 word_addr) {
    u8 *base = NULL;

    memcpy(&base, &word_addr, sizeof(base));
    return base + 0x50;
}

#include "gfx/display_list_and_model_alpha.h"
#include <math.h>

static s32 GfxModel_PackFloatBits(f32 value) {
    s32 bits;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void GfxModel_SetDisplayFlag(CvlDisplayNode *target, u32 enabled, s16 mask) {
    if (enabled != 0U) {
        target->flags |= mask;
    } else {
        target->flags &= ~mask;
    }
}

static void GfxModel_SnapToFloorHit(
    CvlCollisionHalf *half,
    const CvlCollisionReport *report,
    const DisplayListAndCvlCollisionHit *hit,
    u32 hit_bit,
    Vec3f *pos,
    Vec3f *out_adj,
    DisplayListAndCvlCollisionHit *saved_hit,
    s16 *saved_surf_type
) {
    half->flags |= hit_bit;
    out_adj->y = -hit->dist;
    pos->y += hit->dist;
    pos->y = (f32)((f64)pos->y + 0.813999951);
    half->flags |= 0x10U;
    if (report->half[0].primary.surface == hit->surface) {
        half->flags |= (report->half[0].flags & 0x10000000U);
    }
    *saved_hit = *hit;
    kFloatConst_0002 = pos->y;
    *saved_surf_type = (s16)(*hit->surface);
}

static void GfxModel_TrySelectHitObj(CvlCollisionHalf *half, s16 *obj, s16 **hit_obj_slot) {
    if ((Memory_IsInArenaBounds(obj) != 0) && (*obj & 0x0800)) {
        half->flags |= 1U;
        *hit_obj_slot = obj;
    }
}

static void GfxModel_StepCooldownSfx(CvlModelNode *node, s16 *cooldown) {
    if (*cooldown == 0) {
        *cooldown = (s16)(u32)(kFloatConst_0276 * 2.0f);
        /* game_api.h declares 2 void* parameters; non-NULL triggers indexed audio. */
        GfxModel_Math_0027(node, node);
        Archive_Math_0176(0x2CB, gfx_word_plus_50(gWorkMem_0460));
    } else {
        *cooldown -= 1;
        GfxModel_Math_0027(node, NULL);
    }
}

static f32 GfxModel_Vec3Length(const Vec3f *vec) {
    return sqrtf((vec->z * vec->z) + ((vec->x * vec->x) + (vec->y * vec->y)));
}

static void GfxModel_ProjectSweepHit(Vec3f *pos, const DisplayListAndCvlCollisionHit *hit, f32 height) {
    pos->x = (hit->normal.x * height) + hit->hit_pos.x;
    pos->y = (hit->normal.y * height) + hit->hit_pos.y;
    pos->z = (hit->normal.z * height) + hit->hit_pos.z;
}

static void GfxModel_ApplyWallPush(
    const DisplayListAndCvlCollisionHit *hit,
    f32 height,
    f32 max_push,
    Vec3f *pos,
    Vec3f *out_adj
) {
    f32 pen = height - hit->dist;
    f32 push_x = hit->normal.x * pen;
    f32 push_z = hit->normal.z * pen;

    if ((f64)((hit->dir.z * push_z) + (push_x * hit->dir.x)) >= 0.0) {
        pos->x += push_x;
        pos->z += push_z;
        if (max_push < sqrtf((push_x * push_x) + (push_z * push_z))) {
            out_adj->x -= push_x;
            out_adj->z -= push_z;
        }
    }
}

void GfxModel_Leaf_0026(void *node_ptr) {
    static const u16 kChainBMasks[3] = { 0x8000U, 0x4000U, 0x2000U };
    static const u16 kChainAMasks[4] = { 0x0800U, 0x0400U, 0x0200U, 0x0100U };
    CvlModelNode *node = node_ptr;
    CvlModelState *state = node->state;
    CvlDisplayNode *root = state->root_node;
    CvlModelPhysics *phys = &state->phys;
    CvlDisplayNode *cursor = root->child_b;
    s32 i;

    for (i = 0; i < 3; i++) {
        GfxModel_SetDisplayFlag(cursor, phys->anim_flags & kChainBMasks[i], 0x200);
        GfxModel_SetDisplayFlag(cursor, state->flags & 0x20000000U, 0x400);
        cursor = cursor->next_b;
    }

    cursor = root->child_a;
    GfxModel_SetDisplayFlag(cursor, phys->anim_flags & kChainAMasks[0], 0x100);
    for (i = 1; i < 4; i++) {
        cursor = cursor->next_a;
        if ((cursor == NULL) || (cursor == root)) {
            break;
        }
        GfxModel_SetDisplayFlag(cursor, phys->anim_flags & kChainAMasks[i], 0x100);
    }
}

void Audio_TriggerIndexedEntry(void *entries_ptr, s32 flags_mask) {
    u16 *entries = entries_ptr;
    u16 entry = entries[gGameState.state_field_2876];
    u16 low_flags = (u16)(flags_mask & 0xFFFF);

    if (entry != CVL_ID_NONE) {
        if (entry == 0U) {
            entry = entries[0];
        }
        Archive_Math_0176((u16)(entry | low_flags), gGameState.state_field_2960 + 0x50);
    }
}

void GfxModel_Math_0027(void *node_ptr, void *trigger_sfx) {
    void *raw_char = &gWorkMem_0436;
    s16 *char_id = raw_char;
    CvlModelNode *node = node_ptr;
    CvlModelState *state = node->state;
    f64 scale = (*char_id == 4) ? 0.5 : 1.0;
    s16 scaled_value = (s16)(s32)(scale * (f64)state->phys.timer_or_val);

    UiMenu_Step_0064(scaled_value, 0);
    if (trigger_sfx != NULL) {
        Audio_TriggerIndexedEntry(gStaticData_0080, 0);
    }
}

void GfxModel_Math_0028(s32 unused_arg, void *origin_ptr, void *delta_ptr, void *pos_ptr, void *out_diff_ptr) {
    Vec3f *origin = origin_ptr;
    Vec3f *pos = pos_ptr;
    Vec3f *out_diff = out_diff_ptr;
    void *raw_report = gWorkMem_0119;
    CvlCollisionReport *report = raw_report;

    (void)unused_arg;
    GfxRender_Math_0093(origin_ptr, delta_ptr, gWorkMem_0119);
    if (report->half[0].flags & 0x10000000U) {
        f32 dist = (pos->z * report->half[0].primary.normal.z) +
                   ((report->half[0].primary.normal.x * pos->x) +
                    (report->half[0].primary.normal.y * pos->y)) +
                   report->half[0].primary.plane_d;
        if ((f64)dist < 0.0) {
            f32 push = (f32)((f64)(-dist) + 0.813999951);

            pos->x += report->half[0].primary.normal.x * push;
            pos->y += report->half[0].primary.normal.y * push;
            pos->z += report->half[0].primary.normal.z * push;
        } else {
            report->half[0].flags &= ~0x10000000U;
        }
    }

    out_diff->x = pos->x - origin->x;
    out_diff->y = pos->y - origin->y;
    out_diff->z = pos->z - origin->z;
}

void GfxModel_Math_0029(void *node_ptr, void *origin_ptr, void *vel_ptr, void *pos_ptr, void *out_diff_ptr, void *out_adj_ptr) {
    CvlModelNode *node = node_ptr;
    Vec3f *origin = origin_ptr;
    Vec3f *pos = pos_ptr;
    Vec3f *out_diff = out_diff_ptr;
    Vec3f *out_adj = out_adj_ptr;
    CvlModelState *state = node->state;
    CvlSceneActor *actor = node->actor;
    CvlModelPhysics *phys = &state->phys;
    void *raw_report = gWorkMem_0119;
    CvlCollisionReport *report = raw_report;
    void *raw_col = gWorkMem_0124;
    CvlCollisionReport *col = raw_col;
    void *raw_saved_hit = gWorkMem_0141;
    DisplayListAndCvlCollisionHit *saved_hit = raw_saved_hit;
    void *raw_hit_obj = &gWorkMem_0140;
    s16 **hit_obj_slot = raw_hit_obj;
    void *raw_surf_type = &gWorkMem_0142;
    s16 *saved_surf_type = raw_surf_type;
    void *raw_timer_a = &gStaticData_0081;
    s16 *sfx_timer_a = raw_timer_a;
    void *raw_timer_b = &gStaticData_0082;
    s16 *sfx_timer_b = raw_timer_b;

    (void)vel_ptr;
    GfxRender_Math_0090(pos, col);

    if ((col->half[0].flags & 0x0800U) &&
        ((*col->half[0].secondary.surface & 0xFFU) == 7U) &&
        ((f64)col->half[0].secondary.dist > -100.0)) {
        phys->action_state = 9;
        state->flags |= 0x80000000U;
    }

    if ((col->half[0].flags & 0x8000U) && ((f64)col->half[0].primary.dist < 10.0)) {
        GfxModel_SnapToFloorHit(
            &col->half[0], report, &col->half[0].primary, 8U, pos, out_adj, saved_hit, saved_surf_type
        );
    } else if ((col->half[0].flags & 0x0800U) && ((f64)col->half[0].secondary.dist > -1.0)) {
        GfxModel_SnapToFloorHit(
            &col->half[0], report, &col->half[0].secondary, 4U, pos, out_adj, saved_hit, saved_surf_type
        );
    }

    phys->flags &= ~0x10000000U;
    if ((col->half[0].flags & 0x10U) == 0U) {
        if (!(col->half[0].flags & 0x0800U) || ((f64)col->half[0].secondary.dist < -10.0)) {
            phys->flags |= 0x10000000U;
        }
    }

    *hit_obj_slot = NULL;
    if (col->half[0].flags & 0x10U) {
        if (col->half[0].flags & 8U) {
            if (col->half[0].flags & 0x2000U) {
                GfxModel_TrySelectHitObj(&col->half[0], col->half[0].primary.obj, hit_obj_slot);
            }
        } else if (col->half[0].flags & 0x0200U) {
            GfxModel_TrySelectHitObj(&col->half[0], col->half[0].secondary.obj, hit_obj_slot);
        }
    }

    out_diff->x = pos->x - origin->x;
    out_diff->y = pos->y - origin->y;
    out_diff->z = pos->z - origin->z;

    if (col->half[0].flags & 0x10U) {
        u16 floor_type = (u16)(*saved_surf_type & 0xFF);

        if (floor_type == 0x0AU) {
            state->flags |= 0x80000000U;
            phys->hit_y = pos->y;
        } else if (floor_type == 0x0DU) {
            phys->timer_or_val = 0x0A;
            GfxModel_StepCooldownSfx(node, sfx_timer_a);
            GfxRender_Leaf_0047(node, 0xFF, (s32)0xA07070FFU, &actor->pos_y);
        } else {
            *sfx_timer_a = 0;
        }
    }

    if (col->half[1].flags & 0x8000U) {
        u16 zone_type = (u16)(*col->half[1].primary.surface & 0xFFU);

        switch (zone_type) {
        case CVL_ZONE_SURFACE_15:
            *saved_surf_type = CVL_ZONE_SURFACE_15;
            /* game_api.h types arg4 as void *; binary passes 1.0f bit-pattern. */
            ActorCore_Leaf_0082(
                0x70000, actor, col->half[1].primary.hit_pos.y, 0.0f, GfxModel_Vec3Length(out_diff), gWorkMem_0143
            );
            if ((report->half[1].flags & 0x10000000U) &&
                (!(col->half[0].flags & 0x0800U) ||
                 (((f64)col->half[0].secondary.hit_pos.y + 3.0) < (f64)col->half[1].primary.hit_pos.y))) {
                f32 step = (f32)(u32)(kFloatConst_0276 * 0.075000003f);
                Vec3f splash_pos;

                splash_pos.x = phys->pos.x + (step * phys->vel_x);
                splash_pos.y = col->half[1].primary.hit_pos.y;
                splash_pos.z = phys->pos.z + (step * phys->vel_z);
                GfxRender_Leaf_0045(node, &splash_pos);
                Archive_Math_0176(0x202, gfx_word_plus_50(gWorkMem_0460));
            }
            break;

        case CVL_ZONE_SURFACE_16:
            *saved_surf_type = CVL_ZONE_SURFACE_16;
            if (((f64)phys->radius1 * 1.77499998) < (f64)col->half[1].primary.dist) {
                state->flags |= 0x80000000U;
                phys->action_state = 6;
                phys->flags_0A &= ~0x10U;
                phys->hit_y = col->half[1].primary.hit_pos.y;
            } else {
                ActorCore_Leaf_0082(
                    0x70000, actor, col->half[1].primary.hit_pos.y, 0.0f, GfxModel_Vec3Length(out_diff), gWorkMem_0144
                );
            }
            break;

        case CVL_ZONE_SURFACE_17:
            *saved_surf_type = CVL_ZONE_SURFACE_17;
            {
                f64 depth = (f64)col->half[1].primary.dist;
                f64 max_depth = (f64)phys->radius1 * 1.44999993;

                if (max_depth < depth) {
                    state->flags |= 0x80000000U;
                    phys->action_state = 7;
                    phys->flags_0A &= ~0x10U;
                    phys->hit_y = col->half[1].primary.hit_pos.y;
                } else if (1.44999993 < depth) {
                    f32 ratio = (f32)(depth / max_depth);
                    f64 clamped = (f64)ratio;

                    if (clamped > 1.0) {
                        clamped = 1.0;
                    }
                    phys->timer_or_val = (s32)((clamped * 200.0) + 100.0);
                    GfxModel_StepCooldownSfx(node, sfx_timer_b);
                    if (gWorkMem_0443 & 0x80000000U) {
                        state->flags |= 0x80000000U;
                        phys->action_state = 7;
                        phys->hit_y = col->half[1].primary.hit_pos.y;
                    }
                    GfxRender_Leaf_0047(node, 0xFF, (s32)0xA07070FFU, NULL);
                }
            }
            break;

        default:
            *sfx_timer_b = 0;
            break;
        }
    }

    if ((col->half[1].flags & 0x0800U) &&
        ((*col->half[1].secondary.surface & 0xFFU) == 7U) &&
        ((f64)col->half[1].secondary.dist > -100.0)) {
        state->flags |= 0x80000000U;
        phys->action_state = 9;
    }
}

void GfxModel_Math_0030(void *node_ptr, void *origin_ptr, void *vel_ptr, void *pos_ptr, void *out_diff_ptr, void *out_adj_ptr) {
    CvlModelNode *node = node_ptr;
    Vec3f *origin = origin_ptr;
    Vec3f *vel = vel_ptr;
    Vec3f *pos = pos_ptr;
    Vec3f *out_diff = out_diff_ptr;
    Vec3f *out_adj = out_adj_ptr;
    CvlSceneActor *actor = node->actor;
    CvlModelState *state = node->state;
    CvlModelPhysics *phys = &state->phys;
    void *raw_col = gWorkMem_0124;
    CvlCollisionReport *col = raw_col;
    void *raw_sweep = gWorkMem_0133;
    CvlCollisionReport *sweep_col = raw_sweep;
    void *raw_push = gWorkMem_0134;
    CvlCollisionReport *push_col = raw_push;
    void *raw_surf_type = &gWorkMem_0142;
    s16 *saved_surf_type = raw_surf_type;
    u32 state_flags = state->flags;
    f32 radius = (state_flags & 8U) ? phys->radius2 : phys->radius1;
    f32 y_offset;
    s32 radius_bits;
    s32 y_offset_bits;
    s32 height2_bits;

    if ((col->half[0].flags & 0x10U) || (state_flags & 0x10U)) {
        if ((state_flags & 9U) == 9U) {
            y_offset = (f32)((f64)phys->height1 * 0.5);
        } else {
            y_offset = phys->height1;
        }
    } else if (col->half[0].flags & 1U) {
        y_offset = 1.0f;
    } else {
        y_offset = 0.00100000005f;
    }

    radius_bits = GfxModel_PackFloatBits(radius);
    y_offset_bits = GfxModel_PackFloatBits(y_offset);
    GfxRender_Math_0095(origin, vel, radius_bits, y_offset_bits, sweep_col);

    if ((sweep_col->half[0].flags & 0x20000000U) &&
        ((f64)((sweep_col->half[0].primary.dir.z * vel->z) +
               (vel->x * sweep_col->half[0].primary.dir.x)) <= 0.0)) {
        if (((state->flags & 9U) == 9U) || ((*sweep_col->half[0].primary.surface & 0xFFU) != 0x27U)) {
            GfxModel_ProjectSweepHit(pos, &sweep_col->half[0].primary, phys->height2);
        } else {
            Vec3f adj_origin;
            Vec3f target;
            Vec3f adj_vel;

            adj_origin.x = sweep_col->half[0].primary.hit_pos.x - (sweep_col->half[0].primary.normal.x * 0.00100000005f);
            adj_origin.y = sweep_col->half[0].primary.hit_pos.y - (sweep_col->half[0].primary.normal.y * 0.00100000005f);
            adj_origin.z = sweep_col->half[0].primary.hit_pos.z - (sweep_col->half[0].primary.normal.z * 0.00100000005f);
            target.x = vel->x + origin->x;
            target.y = vel->y + origin->y;
            target.z = vel->z + origin->z;
            adj_vel.x = target.x - adj_origin.x;
            adj_vel.y = target.y - adj_origin.y;
            adj_vel.z = target.z - adj_origin.z;
            GfxRender_Math_0095(&adj_origin, &adj_vel, radius_bits, y_offset_bits, sweep_col);

            if ((sweep_col->half[0].flags & 0x20000000U) &&
                ((f64)((sweep_col->half[0].primary.dir.z * vel->z) +
                       (vel->x * sweep_col->half[0].primary.dir.x)) < 0.0)) {
                GfxModel_ProjectSweepHit(pos, &sweep_col->half[0].primary, phys->height2);
            }
        }
    }

    height2_bits = GfxModel_PackFloatBits(phys->height2);
    GfxRender_Math_0096(pos, height2_bits, radius_bits, y_offset_bits, push_col);

    if ((push_col->half[0].flags & 0x20000000U) &&
        (((state->flags & 9U) == 9U) || ((*push_col->half[0].primary.surface & 0xFFU) != 0x27U))) {
        f32 max_push = (f32)((f64)sqrtf((vel->z * vel->z) + (vel->x * vel->x)) + 0.813999951);

        if (push_col->half[0].flags & 0x8000U) {
            push_col->half[0].flags |= 0x10U;
            GfxModel_ApplyWallPush(&push_col->half[0].primary, phys->height2, max_push, pos, out_adj);
            if (push_col->half[0].flags & 0x0800U) {
                GfxModel_ApplyWallPush(&push_col->half[0].secondary, phys->height2, max_push, pos, out_adj);
            }
        }
    }

    out_diff->x = pos->x - origin->x;
    out_diff->y = pos->y - origin->y;
    out_diff->z = pos->z - origin->z;

    if (((*saved_surf_type & 0xFF) == 0x0E) &&
        (push_col->half[0].flags & 0x8000U) &&
        (push_col->half[0].flags & 0x0800U) &&
        ((f64)((push_col->half[0].primary.normal.x * push_col->half[0].secondary.normal.x) +
               (push_col->half[0].primary.normal.z * push_col->half[0].secondary.normal.z)) < -1.81651103)) {
        if (GfxRender_Step_0055() == 0) {
            state->flags |= 0x80000000U;
            phys->action_state = 3;
        }
    }

    if (state->flags & 0x0700U) {
        CvlSceneActor *ancestor = actor->parent->parent->parent;
        f32 facing_x = (f32)coss(actor->yaw) / 32767.0f;
        f32 facing_z = -((f32)sins(actor->yaw) / 32767.0f);
        f32 probe_radius = (state->flags & 8U) ? phys->radius2 : phys->radius1;
        void *raw_scale = gStaticData_0083;
        f32 *scale_table = raw_scale;
        void *raw_char = &gWorkMem_0436;
        s16 *char_id = raw_char;
        f32 probe_height = scale_table[*char_id] * phys->height2;
        f32 probe_half_radius = (f32)((f64)probe_radius * 0.5);
        Vec3f probe_pos;
        CvlCollisionReport probe_col;

        probe_pos.x = ancestor->world_pos.x;
        probe_pos.y = phys->pos.y;
        probe_pos.z = ancestor->world_pos.z;
        GfxRender_Math_0096(
            &probe_pos,
            GfxModel_PackFloatBits(probe_height),
            GfxModel_PackFloatBits(probe_radius),
            GfxModel_PackFloatBits(probe_half_radius),
            &probe_col
        );

        if (probe_col.half[0].flags & 0x8000U) {
            f32 pen1 = probe_height - probe_col.half[0].primary.dist;
            f32 nx1 = probe_col.half[0].primary.normal.x;
            f32 nz1 = probe_col.half[0].primary.normal.z;
            f32 dx1 = nx1 * pen1;
            f32 dz1 = nz1 * pen1;

            if (((f64)((probe_col.half[0].primary.dir.z * nz1) +
                       (nx1 * probe_col.half[0].primary.dir.x)) >= 0.0) &&
                ((f64)((facing_x * nx1) + (facing_z * nz1)) < -0.5)) {
                out_adj->x += dx1;
                out_adj->z += dz1;
            }
            if (probe_col.half[0].flags & 0x0800U) {
                f32 pen2 = probe_height - probe_col.half[0].secondary.dist;
                f32 dx2 = probe_col.half[0].secondary.normal.x * pen2;
                f32 dz2 = probe_col.half[0].secondary.normal.z * pen2;

                /* Binary reuses primary normal (nx1, nz1) in both dot-product checks. */
                if (((f64)((probe_col.half[0].secondary.dir.z * nz1) +
                           (nx1 * probe_col.half[0].secondary.dir.x)) >= 0.0) &&
                    ((f64)((facing_x * nx1) + (facing_z * nz1)) < -0.5)) {
                    out_adj->x += dx2;
                    out_adj->z += dz2;
                }
            }
        }
    }
}
