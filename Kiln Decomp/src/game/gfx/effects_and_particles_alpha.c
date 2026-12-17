/* Pairwise hitbox/hurtbox collision detection, push resolution, and geometric overlap checks. */

#include "game_api.h"
#include "gfx/effects_and_particles_alpha.h"

#define VFX_COLLIDER_POOL_COUNT 128

#define VFX_FLAG_ACTIVE         0x2000
#define VFX_FLAG_INLINE         0x1000
#define VFX_FLAG_PUSH_SOLID     0x0800
#define VFX_FLAG_TEAM_MASK      0x0600
#define VFX_FLAG_TEAM_A         0x0200
#define VFX_FLAG_TEAM_B         0x0400
#define VFX_FLAG_HIT_ENABLE     0x0100
#define VFX_FLAG_SHAPE_ACTIVE   0x0060
#define VFX_FLAG_CAPSULE_SPHERE 0x0008
#define VFX_FLAG_SHAPE_MASK     0x0007

#define VFX_CAT_TEAM_MASK       0x0E00
#define VFX_CAT_SUBTEAM_MASK    0x0600
#define VFX_CAT_DIR_Z           0x0008
#define VFX_CAT_NO_PUSH         0x0004
#define VFX_CAT_PRIO_MASK       0x0003

static s32 map_hit_mask_bits(u16 cat_flags) {
    s32 mode = (cat_flags >> 9) & 7;

    switch (mode) {
    case VFX_HIT_MODE_LOW_BITS:
        return (1 << ((cat_flags >> 12) & 7)) & 0xFFFF;
    case VFX_HIT_MODE_HIGH_BITS:
        return (1 << ((((cat_flags >> 12) & 7) + 5) & 0xFFFF)) & 0xFFFF;
    case VFX_HIT_MODE_BIT_11:
        return 0x0800;
    case VFX_HIT_MODE_BIT_12:
        return 0x1000;
    case VFX_HIT_MODE_BIT_13:
        return 0x2000;
    case VFX_HIT_MODE_BIT_14:
        return 0x4000;
    default:
        return 0;
    }
}

static void get_shape_geom(void *node, s16 flags, Vec3f **out_pos, Vec3f **out_extent, f32 *out_radius) {
    if (flags & VFX_FLAG_ACTIVE) {
        VfxColliderEntry *entry = node;
        *out_pos = &entry->shape_pos_a;
        if (out_extent != NULL) {
            *out_extent = &entry->shape_extent;
        }
        *out_radius = entry->radius;
    } else {
        VfxColliderSubNode *sub = node;
        *out_pos = &sub->shape_pos_a;
        if (out_extent != NULL) {
            *out_extent = &sub->shape_extent;
        }
        *out_radius = sub->radius;
    }
}

static f32 finalize_pair_distance(VfxPairHitContext *ctx, f32 sum_radii) {
    f32 dx = ctx->target.x - ctx->origin.x;
    f32 dy = ctx->target.y - ctx->origin.y;
    f32 dz = ctx->target.z - ctx->origin.z;
    f32 dist;

    ctx->delta.x = dx;
    ctx->delta.y = dy;
    ctx->delta.z = dz;
    dist = __builtin_sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    ctx->distance = dist;
    ctx->sum_radii = sum_radii;
    if (dist < sum_radii) {
        return sum_radii - dist;
    }
    return 0.0f;
}

static void compute_contact_point(
    VfxPairHitContext *ctx,
    const Vec3f *atk_pos,
    f32 def_radius,
    Vec3f *out_point,
    Vec3f *out_delta,
    f32 *out_dist
) {
    f32 ox = ctx->origin.x;
    f32 oy = ctx->origin.y;
    f32 oz = ctx->origin.z;
    f32 px;
    f32 py;
    f32 pz;

    if (ctx->distance != 0.0f) {
        f32 dx;
        f32 dy;
        f32 dz;

        px = ox + ((ctx->delta.x * def_radius) / ctx->distance);
        py = oy + ((ctx->delta.y * def_radius) / ctx->distance);
        pz = oz + ((ctx->delta.z * def_radius) / ctx->distance);
        dx = atk_pos->x - px;
        dy = atk_pos->y - py;
        dz = atk_pos->z - pz;
        *out_dist = __builtin_sqrtf((dx * dx) + (dy * dy) + (dz * dz));
    } else {
        f32 dx = atk_pos->x - ox;
        f32 dy = atk_pos->y - oy;
        f32 dz = atk_pos->z - oz;
        f32 len = __builtin_sqrtf((dx * dx) + (dy * dy) + (dz * dz));
        f32 scale = len;

        if (len != 0.0f) {
            scale = def_radius / len;
        }
        *out_dist = len - def_radius;
        px = ox + (dx * scale);
        py = oy + (dy * scale);
        pz = oz + (dz * scale);
    }

    out_point->x = px;
    out_point->y = py;
    out_point->z = pz;
    out_delta->x = px - ctx->origin.x;
    out_delta->y = py - ctx->origin.y;
    out_delta->z = pz - ctx->origin.z;
}

s16 GfxVfx_Leaf_0026(s32 unused_a, s16 value) {
    (void)unused_a;
    return value;
}

void GfxVfx_Step_0027(void) {
    void *raw_begin = &gWorkMem_0179;
    void *raw_end = &gWorkMem_0181;
    void *raw_rbegin = &gWorkMem_0180;
    void *raw_rend = &gWorkMem_0174;
    void *raw_order = &gWorkMem_0421;
    u16 *order_flags = raw_order;
    VfxColliderEntry *pool_begin = raw_begin;
    VfxColliderEntry *pool_end = raw_end;
    VfxColliderEntry *start;
    VfxColliderEntry *stop;
    VfxColliderEntry *primary;
    VfxColliderEntry *outer;
    VfxColliderEntry *inner;
    s32 step;
    s16 primary_flags = 0;
    u16 primary_cat = 0;

    if (*order_flags & 1) {
        start = raw_begin;
        stop = raw_end;
        step = 1;
    } else {
        start = raw_rbegin;
        stop = raw_rend;
        step = -1;
    }

    primary = pool_begin;
    while (primary < pool_end) {
        primary_flags = primary->flags;
        if ((primary_flags & VFX_FLAG_ACTIVE) != 0) {
            primary_cat = primary->category_flags;
            if ((primary_cat & VFX_CAT_TEAM_MASK) == 0) {
                break;
            }
        }
        primary++;
    }
    if (primary >= pool_end) {
        primary = NULL;
    }

    if ((primary != NULL) && (primary_flags & VFX_FLAG_HIT_ENABLE)) {
        inner = start;
        do {
            s16 inner_flags = inner->flags;
            if ((inner_flags & VFX_FLAG_ACTIVE) && (inner_flags & VFX_FLAG_TEAM_MASK)) {
                u16 inner_cat = inner->category_flags;
                u16 inner_team = inner_cat & VFX_CAT_SUBTEAM_MASK;
                if ((inner_team != 0) && (inner_team != VFX_CAT_SUBTEAM_MASK)) {
                    GfxVfx_Math_0028(primary, inner, primary_flags, inner_flags, primary_cat, inner_cat);
                }
            }
            inner += step;
        } while (inner != stop);
    }

    outer = start;
    do {
        s16 outer_flags = outer->flags;
        if ((outer_flags & VFX_FLAG_ACTIVE) && (outer_flags & VFX_FLAG_HIT_ENABLE)) {
            u16 outer_cat = outer->category_flags;
            if (!(outer_cat & VFX_CAT_SUBTEAM_MASK) && (outer != primary)) {
                inner = start;
                do {
                    s16 inner_flags = inner->flags;
                    if ((inner_flags & VFX_FLAG_ACTIVE) && (inner_flags & VFX_FLAG_TEAM_MASK)) {
                        u16 inner_cat = inner->category_flags;
                        u16 inner_team = inner_cat & VFX_CAT_SUBTEAM_MASK;
                        if ((inner_team != 0) && (inner_team != VFX_CAT_SUBTEAM_MASK)) {
                            GfxVfx_Math_0028(outer, inner, outer_flags, inner_flags, outer_cat, inner_cat);
                        }
                    }
                    inner += step;
                } while (inner != stop);
            }
        }
        outer += step;
    } while (outer != stop);

    if ((primary != NULL) && (primary_flags & VFX_FLAG_TEAM_MASK)) {
        outer = start;
        do {
            s16 outer_flags = outer->flags;
            if ((outer_flags & VFX_FLAG_ACTIVE) && (outer_flags & VFX_FLAG_HIT_ENABLE)) {
                u16 outer_cat = outer->category_flags;
                u16 outer_team = outer_cat & VFX_CAT_SUBTEAM_MASK;
                if ((outer_team != 0) && (outer_team != VFX_CAT_SUBTEAM_MASK)) {
                    GfxVfx_Math_0028(outer, primary, outer_flags, primary_flags, outer_cat, primary_cat);
                }
            }
            outer += step;
        } while (outer != stop);
    }

    outer = start;
    do {
        s16 outer_flags = outer->flags;
        if ((outer_flags & VFX_FLAG_ACTIVE) && (outer_flags & VFX_FLAG_HIT_ENABLE)) {
            u16 outer_cat = outer->category_flags;
            u16 outer_team = outer_cat & VFX_CAT_SUBTEAM_MASK;
            if ((outer_team == VFX_FLAG_TEAM_A) || (outer_team == VFX_FLAG_TEAM_B)) {
                inner = start;
                do {
                    s16 inner_flags = inner->flags;
                    if ((inner_flags & VFX_FLAG_ACTIVE) && (inner_flags & VFX_FLAG_TEAM_MASK)) {
                        u16 inner_cat = inner->category_flags;
                        if ((inner_cat & VFX_CAT_SUBTEAM_MASK) != outer_team) {
                            GfxVfx_Math_0028(outer, inner, outer_flags, inner_flags, outer_cat, inner_cat);
                        }
                    }
                    inner += step;
                } while (inner != stop);
            }
        }
        outer += step;
    } while (outer != stop);
}

void GfxVfx_Math_0028(void *atk_node, void *def_node, s16 atk_flags, s16 def_flags, u16 atk_cat, u16 def_cat) {
    VfxColliderEntry *atk_entry = atk_node;
    VfxColliderEntry *def_entry = def_node;
    void *raw_table = &gStaticData_0259;
    void *raw_ctx = &gWorkMem_0170;
    VfxShapeOverlapFn *overlap_table = raw_table;
    VfxPairHitContext *ctx = raw_ctx;
    s32 is_atk_inline = atk_flags & VFX_FLAG_INLINE;
    s32 is_def_inline = def_flags & VFX_FLAG_INLINE;
    void *atk_head;
    void *cur_atk;
    void *def0_head;
    void *def1_head;
    void *best_def = NULL;
    s32 atk_group;
    s32 def0_mask;
    s32 def1_mask;
    s32 hit_mask_acc = 0;
    s32 atk_bit = 1;
    s32 best_def0_bit = 0;
    s32 best_def1_bit = 0;
    u16 tag_kind;
    s16 tag_sub;
    u16 tag_extra;
    Vec3f atk_pos;
    Vec3f best_pos = { 0.0f, 0.0f, 0.0f };
    Vec3f best_delta = { 0.0f, 0.0f, 0.0f };
    f32 best_dist = 0.0f;
    f32 best_overlap = 0.0f;

    if (is_atk_inline) {
        atk_head = atk_entry;
        cur_atk = atk_entry;
        atk_group = atk_entry->def_or_group.group_id;
        tag_kind = atk_entry->kind_id;
        tag_sub = atk_entry->sub_id;
        tag_extra = atk_entry->hit_state.inline_hit.inline_tag;
        atk_pos = atk_entry->shape_pos_b;
    } else {
        VfxColliderSubNode *first_sub = atk_entry->atk_list_head;
        if (first_sub == NULL) {
            return;
        }
        atk_head = first_sub;
        cur_atk = first_sub;
        atk_group = first_sub->group_id;
        tag_kind = first_sub->kind_id;
        tag_sub = first_sub->sub_id;
        tag_extra = first_sub->tag_id;
        atk_pos = first_sub->shape_pos_b;
    }

    if (is_def_inline) {
        def0_head = def_entry;
        def1_head = def_entry;
        def0_mask = def_entry->hit_state.inline_hit.hurt_bits;
        def1_mask = def0_mask;
    } else {
        def0_head = def_entry->def_list_0;
        def1_head = def_entry->def_or_group.def_list_1;
        def0_mask = def_entry->hit_state.comp_hit.hurt_mask_0;
        def1_mask = def_entry->hit_state.comp_hit.hurt_mask_1;
    }

    do {
        s32 prev_bit = atk_bit;
        VfxColliderSubNode *cur_atk_sub = cur_atk;
        s16 cur_atk_flags;

        if ((atk_bit - 1) & hit_mask_acc) {
            VfxColliderSubNode *prev_sub = atk_head;
            prev_bit = 1;
            while (!(prev_bit & atk_bit)) {
                if ((hit_mask_acc & prev_bit) && (atk_group == prev_sub->group_id)) {
                    break;
                }
                prev_bit *= 2;
                prev_sub = prev_sub->next_atk;
            }
        }

        if (prev_bit & atk_bit) {
            cur_atk_flags = cur_atk_sub->flags;
            if ((cur_atk_flags & VFX_FLAG_HIT_ENABLE) && (cur_atk_flags & VFX_FLAG_SHAPE_ACTIVE)) {
                best_def1_bit = 0;
                if (!is_atk_inline) {
                    atk_pos = cur_atk_sub->shape_pos_b;
                }

                if ((best_def0_bit == 0) && (def_flags & VFX_FLAG_TEAM_A) && (def0_head != NULL)) {
                    void *cur_def = def0_head;
                    s32 cur_bit = 1;
                    do {
                        VfxColliderEntry *cur_def_entry = cur_def;
                        VfxColliderSubNode *cur_def_sub = cur_def;
                        s16 cur_def_flags = cur_def_entry->flags;

                        if ((cur_def_flags & VFX_FLAG_TEAM_A) && (cur_def_flags & VFX_FLAG_SHAPE_ACTIVE)) {
                            s32 fn_idx = ((cur_def_flags & VFX_FLAG_SHAPE_MASK) * 6) + (cur_atk_flags & VFX_FLAG_SHAPE_MASK);
                            f32 overlap = overlap_table[fn_idx](cur_def, cur_atk, cur_def_flags, cur_atk_flags);

                            if (overlap != 0.0f) {
                                f32 def_radius = is_def_inline ? cur_def_entry->radius : cur_def_sub->radius;
                                Vec3f hit_pt;
                                Vec3f hit_del;
                                f32 hit_dist;

                                hit_mask_acc |= atk_bit;
                                compute_contact_point(ctx, &atk_pos, def_radius, &hit_pt, &hit_del, &hit_dist);
                                if ((best_def0_bit == 0) || (hit_dist < best_dist)) {
                                    best_dist = hit_dist;
                                    best_overlap = overlap;
                                    best_pos = hit_pt;
                                    best_delta = hit_del;
                                    best_def = cur_def;
                                    best_def0_bit = cur_bit;
                                }
                            }
                        }
                        if (!is_def_inline) {
                            cur_def = cur_def_sub->next_def_0;
                            cur_bit *= 2;
                        }
                    } while (cur_def != def_node);
                }

                if ((def_flags & VFX_FLAG_TEAM_B) && (def1_head != NULL)) {
                    void *cur_def = def1_head;
                    s32 cur_bit = 1;
                    do {
                        VfxColliderEntry *cur_def_entry = cur_def;
                        VfxColliderSubNode *cur_def_sub = cur_def;
                        s16 cur_def_flags = cur_def_entry->flags;

                        if ((cur_def_flags & VFX_FLAG_TEAM_B) && (cur_def_flags & VFX_FLAG_SHAPE_ACTIVE)) {
                            s32 fn_idx = ((cur_def_flags & VFX_FLAG_SHAPE_MASK) * 6) + (cur_atk_flags & VFX_FLAG_SHAPE_MASK);
                            f32 overlap = overlap_table[fn_idx](cur_def, cur_atk, cur_def_flags, cur_atk_flags);

                            if (overlap != 0.0f) {
                                f32 def_radius = is_def_inline ? cur_def_entry->radius : cur_def_sub->radius;
                                Vec3f hit_pt;
                                Vec3f hit_del;
                                f32 hit_dist;

                                hit_mask_acc |= atk_bit;
                                compute_contact_point(ctx, &atk_pos, def_radius, &hit_pt, &hit_del, &hit_dist);
                                if (((best_def0_bit | best_def1_bit) == 0) || (hit_dist <= best_dist)) {
                                    best_dist = hit_dist;
                                    best_overlap = overlap;
                                    best_pos = hit_pt;
                                    best_delta = hit_del;
                                    best_def = cur_def;
                                    best_def1_bit = cur_bit;
                                    best_def0_bit = 0;
                                }
                            }
                        }
                        if (!is_def_inline) {
                            cur_def = cur_def_sub->next_def_1;
                            cur_bit *= 2;
                        }
                    } while (cur_def != def_node);
                }
            }
        }

        if (hit_mask_acc & atk_bit) {
            void *dist_arg = NULL;
            void *overlap_arg = NULL;

            __builtin_memcpy(&dist_arg, &best_dist, sizeof(best_dist));
            __builtin_memcpy(&overlap_arg, &best_overlap, sizeof(best_overlap));

            switch ((def_cat >> 9) & 3) {
            case VFX_RESOLVE_DISPATCH_0:
                GfxVfx_Math_0029(
                    &def0_mask, best_def0_bit, &def1_mask, best_def1_bit,
                    def_node, best_def, def_flags, cur_atk, atk_cat,
                    &best_pos, &best_delta, dist_arg, overlap_arg,
                    tag_kind, tag_sub, (s16)tag_extra
                );
                break;
            case VFX_RESOLVE_DISPATCH_1:
                GfxVfx_Math_0030(
                    &def0_mask, best_def0_bit, &def1_mask, best_def1_bit,
                    def_node, best_def, def_flags, atk_node, cur_atk, atk_flags, atk_cat,
                    &best_pos, &best_delta, dist_arg, overlap_arg,
                    tag_kind, tag_sub, (s16)tag_extra
                );
                break;
            case VFX_RESOLVE_DISPATCH_2:
                GfxVfx_Leaf_0031(0, best_def0_bit, 0, best_def1_bit);
                break;
            case VFX_RESOLVE_DISPATCH_3:
                GfxVfx_Leaf_0032(0, best_def0_bit, 0, best_def1_bit);
                break;
            }
        }

        if (!is_atk_inline) {
            cur_atk_sub = cur_atk_sub->next_atk;
            cur_atk = cur_atk_sub;
            atk_bit *= 2;
            atk_group = cur_atk_sub->group_id;
            tag_kind = cur_atk_sub->kind_id;
            tag_sub = cur_atk_sub->sub_id;
            tag_extra = cur_atk_sub->tag_id;
            atk_pos = cur_atk_sub->shape_pos_b;
        }
    } while (cur_atk != atk_node);

    if (is_atk_inline) {
        atk_entry->hit_state.inline_hit.hit_bits |= (u8)hit_mask_acc;
    } else {
        atk_entry->hit_state.comp_hit.hit_mask |= hit_mask_acc;
    }

    if (is_def_inline) {
        def0_mask |= def1_mask;
        def_entry->hit_state.inline_hit.hurt_bits = (u8)def0_mask;
    } else {
        def_entry->hit_state.comp_hit.hurt_mask_0 = def0_mask;
        def_entry->hit_state.comp_hit.hurt_mask_1 = def1_mask;
    }
}

void GfxVfx_Math_0029(
    void *def0_mask_ptr, s32 def0_bit, void *def1_mask_ptr, s32 def1_bit,
    void *def_node, void *def_sub_node, s16 def_flags, void *atk_sub_node,
    u16 atk_cat, void *hit_pos, void *hit_delta, void *dist_val, void *overlap_val,
    u16 tag_kind, s16 tag_sub, s16 tag_extra
) {
    s32 *def0_mask = def0_mask_ptr;
    s32 *def1_mask = def1_mask_ptr;
    VfxColliderEntry *def_entry = def_node;
    VfxColliderSubNode *def_sub = def_sub_node;
    u16 hit_bits = (u16)map_hit_mask_bits(atk_cat);
    s32 is_def_inline = def_flags & VFX_FLAG_INLINE;

    if (!is_def_inline) {
        def_sub->hit_mask |= hit_bits;
    }

    if (def1_bit != 0) {
        if (!(*def1_mask & def1_bit)) {
            if (!is_def_inline) {
                GfxVfx_Leaf_0033(def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            } else {
                GfxVfx_Leaf_0035(def_node, def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            }
            *def1_mask |= def1_bit;
        }
    } else {
        if (!is_def_inline) {
            if (!(*def0_mask & def0_bit)) {
                GfxVfx_Leaf_0033(def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            } else {
                GfxVfx_Leaf_0034(def_sub_node, def_flags, atk_sub_node, hit_pos, tag_sub);
            }
        }
        if (*def0_mask == 0) {
            GfxVfx_Leaf_0035(def_node, def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            if (is_def_inline) {
                def_entry->hit_state.inline_hit.hit_mask_a |= hit_bits;
            } else {
                def_entry->hit_state.comp_hit.hit_mask_b |= hit_bits;
            }
        }
        *def0_mask |= def0_bit;
    }
}

void GfxVfx_Math_0030(
    void *def0_mask_ptr, s32 def0_bit, void *def1_mask_ptr, s32 def1_bit,
    void *def_node, void *def_sub_node, s16 def_flags, void *atk_node,
    void *atk_sub_node, s16 atk_flags, u16 atk_cat, void *hit_pos, void *hit_delta,
    void *dist_val, void *overlap_val, u16 tag_kind, s16 tag_sub, s16 tag_extra
) {
    s32 *def0_mask = def0_mask_ptr;
    s32 *def1_mask = def1_mask_ptr;
    u16 new_bits = GfxVfx_Step_0037(def_node, def_sub_node, def_flags, atk_sub_node, atk_flags, atk_cat);

    GfxVfx_Leaf_0039(def_node, def_sub_node, def_flags, atk_node, atk_flags, def1_bit, new_bits);

    if (new_bits == 0) {
        return;
    }

    if (def1_bit != 0) {
        if (!(*def1_mask & def1_bit)) {
            if (!(def_flags & VFX_FLAG_INLINE)) {
                GfxVfx_Leaf_0033(def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            } else {
                GfxVfx_Leaf_0035(def_node, def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            }
            *def1_mask |= def1_bit;
        }
    } else {
        if (!(def_flags & VFX_FLAG_INLINE)) {
            if (!(*def0_mask & def0_bit)) {
                GfxVfx_Leaf_0033(def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
            } else {
                GfxVfx_Leaf_0034(def_sub_node, def_flags, atk_sub_node, hit_pos, tag_sub);
            }
        }
        if (*def0_mask == 0) {
            GfxVfx_Leaf_0035(def_node, def_sub_node, def_flags, atk_sub_node, hit_pos, hit_delta, dist_val, overlap_val, tag_kind, tag_sub, tag_extra);
        } else {
            GfxVfx_Leaf_0036(def_node, def_sub_node, def_flags, atk_sub_node, tag_sub);
        }
        *def0_mask |= def0_bit;
    }
}

void GfxVfx_Leaf_0031(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    (void)unused_0;
    (void)unused_1;
    (void)unused_2;
    (void)unused_3;
}

void GfxVfx_Leaf_0032(s32 unused_0, s32 unused_1, s32 unused_2, s32 unused_3) {
    (void)unused_0;
    (void)unused_1;
    (void)unused_2;
    (void)unused_3;
}

void GfxVfx_Leaf_0033(
    void *def_sub_node, s16 def_flags, void *atk_sub_node,
    void *hit_pos, void *hit_delta, void *dist_val, void *overlap_val,
    u16 tag_kind, s16 tag_sub, s16 tag_extra
) {
    if (!(def_flags & VFX_FLAG_INLINE)) {
        VfxColliderSubNode *def_sub = def_sub_node;
        VfxColliderSubNode *atk_sub = atk_sub_node;
        Vec3f *pos = hit_pos;
        Vec3f *delta = hit_delta;

        def_sub->hit_sub_a = atk_sub_node;
        if ((atk_sub->flags & (VFX_FLAG_ACTIVE | VFX_FLAG_INLINE)) == (VFX_FLAG_ACTIVE | VFX_FLAG_INLINE)) {
            atk_sub->hit_target = def_sub_node;
        }
        def_sub->hit_pos = *pos;
        def_sub->hit_delta = *delta;
        __builtin_memcpy(&def_sub->hit_dist, &dist_val, sizeof(def_sub->hit_dist));
        __builtin_memcpy(&def_sub->hit_overlap, &overlap_val, sizeof(def_sub->hit_overlap));
        def_sub->hit_tag = tag_kind;
        def_sub->hit_val_a = tag_sub;
        def_sub->hit_val_b = tag_extra;
    }
}

void GfxVfx_Leaf_0034(void *def_sub_node, s16 def_flags, void *unused_atk, void *unused_pos, s16 delta_val) {
    (void)unused_atk;
    (void)unused_pos;
    if (!(def_flags & VFX_FLAG_INLINE)) {
        VfxColliderSubNode *def_sub = def_sub_node;
        def_sub->hit_val_a += delta_val;
    }
}

void GfxVfx_Leaf_0035(
    void *def_node, void *def_sub_node, s16 def_flags, void *atk_sub_node,
    void *hit_pos, void *hit_delta, void *dist_val, void *overlap_val,
    u16 tag_kind, s16 tag_sub, s16 tag_extra
) {
    VfxColliderEntry *def_entry = def_node;
    VfxColliderSubNode *atk_sub = atk_sub_node;
    Vec3f *pos = hit_pos;
    Vec3f *delta = hit_delta;

    if (def_flags & VFX_FLAG_INLINE) {
        def_entry->hit_target = atk_sub_node;
        if ((atk_sub->flags & (VFX_FLAG_ACTIVE | VFX_FLAG_INLINE)) == (VFX_FLAG_ACTIVE | VFX_FLAG_INLINE)) {
            atk_sub->hit_target = def_sub_node;
        }
        def_entry->hit_state.inline_hit.hit_pos = *pos;
        def_entry->hit_state.inline_hit.hit_delta = *delta;
        __builtin_memcpy(&def_entry->hit_state.inline_hit.hit_dist, &dist_val, sizeof(def_entry->hit_state.inline_hit.hit_dist));
        __builtin_memcpy(&def_entry->hit_state.inline_hit.hit_overlap, &overlap_val, sizeof(def_entry->hit_state.inline_hit.hit_overlap));
        def_entry->hit_state.inline_hit.hit_tag = tag_kind;
        def_entry->hit_state.inline_hit.hit_val_a = tag_sub;
        if (!(def_flags & VFX_FLAG_TEAM_B)) {
            def_entry->hit_state.inline_hit.hit_val_b = tag_extra;
        }
    } else {
        def_entry->hit_target = atk_sub_node;
        def_entry->hit_state.comp_hit.hit_sub_node = def_sub_node;
        def_entry->hit_state.comp_hit.hit_pos = *pos;
        def_entry->hit_state.comp_hit.hit_delta = *delta;
        __builtin_memcpy(&def_entry->hit_state.comp_hit.hit_dist, &dist_val, sizeof(def_entry->hit_state.comp_hit.hit_dist));
        __builtin_memcpy(&def_entry->hit_state.comp_hit.hit_overlap, &overlap_val, sizeof(def_entry->hit_state.comp_hit.hit_overlap));
        def_entry->hit_state.comp_hit.hit_tag = tag_kind;
        def_entry->hit_state.comp_hit.hit_val = tag_sub;
    }
}

void GfxVfx_Leaf_0036(void *def_node, void *unused_sub, s16 def_flags, void *unused_atk, s16 delta_val) {
    VfxColliderEntry *def_entry = def_node;

    (void)unused_sub;
    (void)unused_atk;
    if (def_flags & VFX_FLAG_INLINE) {
        def_entry->hit_state.inline_hit.hit_val_a += delta_val;
    } else {
        def_entry->hit_state.comp_hit.hit_val += delta_val;
    }
}

u16 GfxVfx_Step_0037(void *def_node, void *def_sub_node, s16 def_flags, void *atk_sub_node, s16 atk_flags, u16 atk_cat) {
    VfxColliderEntry *def_entry = def_node;
    VfxColliderSubNode *def_sub = def_sub_node;
    VfxColliderSubNode *atk_sub = atk_sub_node;
    s32 is_def_inline = def_flags & VFX_FLAG_INLINE;
    u16 prev_mask;
    u16 cat_bits = atk_cat;
    u16 new_mask;

    if (is_def_inline) {
        prev_mask = def_entry->hit_state.inline_hit.prev_hit_mask_a;
    } else {
        prev_mask = def_entry->hit_state.comp_hit.prev_hit_mask_b;
    }

    if ((((cat_bits >> 9) & 7) != 2) && !(atk_flags & VFX_FLAG_INLINE)) {
        cat_bits = atk_sub->category_flags;
    }

    new_mask = (u16)map_hit_mask_bits(cat_bits);
    if (is_def_inline) {
        def_entry->hit_state.inline_hit.hit_mask_a |= new_mask;
    } else {
        def_entry->hit_state.comp_hit.hit_mask_b |= new_mask;
        def_sub->hit_mask |= new_mask;
    }

    return (u16)((new_mask ^ prev_mask) & new_mask);
}

s32 GfxVfx_Leaf_0038(void) {
    return map_hit_mask_bits(0);
}

void GfxVfx_Leaf_0039(void *def_node, void *def_sub_node, s16 def_flags, void *atk_node, s16 atk_flags, s32 def1_bit, u16 hit_mask) {
    VfxColliderEntry *def_entry = def_node;
    VfxColliderSubNode *def_sub = def_sub_node;
    VfxColliderEntry *atk_entry = atk_node;
    s16 value;

    if (hit_mask != 0x20) {
        return;
    }

    if (def1_bit != 0) {
        value = 0x7FFF;
    } else if (def_flags & VFX_FLAG_INLINE) {
        value = def_entry->damage_or_priority;
    } else {
        value = def_entry->damage_or_priority;
        if (value == 0) {
            value = def_sub->damage_or_priority;
        }
    }

    if (atk_flags & VFX_FLAG_INLINE) {
        if (atk_entry->hit_state.inline_hit.hit_val_a < value) {
            atk_entry->hit_state.inline_hit.hit_val_a = value;
        }
    } else {
        if (atk_entry->hit_state.comp_hit.hit_val < value) {
            atk_entry->hit_state.comp_hit.hit_val = value;
        }
    }
}

void GfxVfx_Math_0040(void) {
    void *raw_begin = &gWorkMem_0179;
    VfxColliderEntry *entries = raw_begin;
    s32 i;
    s32 j;

    for (i = 0; i < VFX_COLLIDER_POOL_COUNT; i++) {
        s16 flags_a = entries[i].flags;
        if ((flags_a & VFX_FLAG_ACTIVE) && (flags_a & VFX_FLAG_PUSH_SOLID)) {
            for (j = i + 1; j < VFX_COLLIDER_POOL_COUNT; j++) {
                s16 flags_b = entries[j].flags;
                if ((flags_b & VFX_FLAG_ACTIVE) && (flags_b & VFX_FLAG_PUSH_SOLID)) {
                    GfxVfx_Leaf_0041(&entries[i], &entries[j], flags_a, flags_b);
                }
            }
        }
    }

    for (i = 0; i < VFX_COLLIDER_POOL_COUNT; i++) {
        s16 flags = entries[i].flags;
        if ((flags & VFX_FLAG_ACTIVE) && (flags & VFX_FLAG_PUSH_SOLID)) {
            s16 count = entries[i].push_count;
            if (count >= 2) {
                f32 divisor = (f32)count;
                entries[i].push_accum.x /= divisor;
                entries[i].push_accum.y /= divisor;
                entries[i].push_accum.z /= divisor;
            }
        }
    }
}

void GfxVfx_Leaf_0041(void *node_a, void *node_b, s16 flags_a, s16 flags_b) {
    VfxColliderEntry *entry_a = node_a;
    VfxColliderEntry *entry_b = node_b;
    void *raw_table = &gStaticData_0259;
    void *raw_ctx = &gWorkMem_0170;
    VfxShapeOverlapFn *overlap_table = raw_table;
    VfxPairHitContext *ctx = raw_ctx;
    u16 cat_a = entry_a->category_flags;
    u16 cat_b = entry_b->category_flags;
    s16 prio_a;
    s16 prio_b;
    VfxColliderEntry *target;
    u16 target_cat;
    s16 target_flags;
    s32 is_a_inline;
    void *cur_a;
    f32 accum_x = 0.0f;
    f32 accum_y = 0.0f;
    f32 accum_z = 0.0f;
    s32 hit_count = 0;

    if (cat_a & cat_b & VFX_CAT_NO_PUSH) {
        return;
    }

    prio_a = (s16)(cat_a & VFX_CAT_PRIO_MASK);
    prio_b = (s16)(cat_b & VFX_CAT_PRIO_MASK);

    if (!(cat_a & VFX_CAT_NO_PUSH) && (prio_b >= prio_a)) {
        if (prio_a == 3) {
            return;
        }
        target = entry_a;
        target_cat = cat_a;
        target_flags = flags_a;
    } else if ((cat_b & VFX_CAT_NO_PUSH) && (prio_a < 3)) {
        target = entry_a;
        target_cat = cat_a;
        target_flags = flags_a;
    } else {
        target = entry_b;
        target_cat = cat_b;
        target_flags = flags_b;
    }

    is_a_inline = flags_a & VFX_FLAG_INLINE;
    cur_a = is_a_inline ? node_a : entry_a->push_list_head;

    do {
        VfxColliderSubNode *sub_a = cur_a;
        s16 sub_flags_a = sub_a->flags;

        if ((sub_flags_a & VFX_FLAG_PUSH_SOLID) && (sub_flags_a & VFX_FLAG_SHAPE_ACTIVE)) {
            s32 is_b_inline = flags_b & VFX_FLAG_INLINE;
            void *cur_b = is_b_inline ? node_b : entry_b->push_list_head;

            do {
                VfxColliderSubNode *sub_b = cur_b;
                s16 sub_flags_b = sub_b->flags;

                if ((sub_flags_b & VFX_FLAG_PUSH_SOLID) && (sub_flags_b & VFX_FLAG_SHAPE_ACTIVE)) {
                    s32 fn_idx = ((sub_flags_a & VFX_FLAG_SHAPE_MASK) * 6) + (sub_flags_b & VFX_FLAG_SHAPE_MASK);
                    f32 overlap = overlap_table[fn_idx](cur_a, cur_b, sub_flags_a, sub_flags_b);

                    if (overlap != 0.0f) {
                        if (ctx->distance != 0.0f) {
                            accum_x += (ctx->delta.x * overlap) / ctx->distance;
                            accum_y += (ctx->delta.y * overlap) / ctx->distance;
                            accum_z += (ctx->delta.z * overlap) / ctx->distance;
                        } else {
                            VfxTransformRef *rot_ref = (target_flags & VFX_FLAG_INLINE)
                                ? target->def_or_group.def_list_1
                                : target->rot_owner;
                            f32 mag = (target == entry_b) ? -overlap : overlap;
                            f32 dir_x = (target_cat & VFX_CAT_DIR_Z) ? 0.0f : mag;
                            f32 dir_z = (target_cat & VFX_CAT_DIR_Z) ? mag : 0.0f;
                            u16 yaw = (u16)rot_ref->yaw;
                            f32 cos_y = (f32)coss(yaw) / 32768.0f;
                            f32 sin_y = (f32)sins(yaw) / 32768.0f;

                            accum_x += (dir_x * cos_y) + (dir_z * sin_y);
                            accum_z += (-dir_x * sin_y) + (dir_z * cos_y);
                        }
                        hit_count += 1;
                    }
                }
                if (!is_b_inline) {
                    cur_b = sub_b->next_push;
                }
            } while (cur_b != node_b);
        }

        if (!is_a_inline) {
            cur_a = sub_a->next_push;
        }
    } while (cur_a != node_a);

    if (hit_count != 0) {
        if (hit_count >= 2) {
            f32 divisor = (f32)hit_count;
            accum_x /= divisor;
            accum_y /= divisor;
            accum_z /= divisor;
        }
        if (target == entry_a) {
            accum_x = -accum_x;
            accum_y = -accum_y;
            accum_z = -accum_z;
        }
        target->push_accum.x += accum_x;
        target->push_accum.y += accum_y;
        target->push_accum.z += accum_z;
        target->push_count += 1;
    }
}

f32 GfxVfx_Math_0042(void *node_a, void *node_b, s16 flags_a, s16 flags_b) {
    void *raw_ctx = &gWorkMem_0170;
    VfxPairHitContext *ctx = raw_ctx;
    Vec3f *pos_a;
    Vec3f *pos_b;
    f32 rad_a;
    f32 rad_b;

    get_shape_geom(node_a, flags_a, &pos_a, NULL, &rad_a);
    get_shape_geom(node_b, flags_b, &pos_b, NULL, &rad_b);

    ctx->origin = *pos_a;
    ctx->target = *pos_b;
    return finalize_pair_distance(ctx, rad_a + rad_b);
}

f32 GfxVfx_Math_0043(void *node_a, void *node_b, s16 flags_a, s16 flags_b) {
    void *raw_ctx = &gWorkMem_0170;
    VfxPairHitContext *ctx = raw_ctx;
    Vec3f *pos_a;
    Vec3f *pos_b;
    Vec3f *ext_b;
    f32 rad_a;
    f32 rad_b;

    if (flags_b & VFX_FLAG_CAPSULE_SPHERE) {
        return GfxVfx_Math_0042(node_a, node_b, flags_a, flags_b);
    }

    get_shape_geom(node_a, flags_a, &pos_a, NULL, &rad_a);
    get_shape_geom(node_b, flags_b, &pos_b, &ext_b, &rad_b);

    GfxVfx_Leaf_0046(pos_a, pos_b, ext_b);
    return finalize_pair_distance(ctx, rad_a + rad_b);
}

f32 GfxVfx_Math_0044(void *node_a, void *node_b, s16 flags_a, s16 flags_b) {
    void *raw_ctx = &gWorkMem_0170;
    VfxPairHitContext *ctx = raw_ctx;
    Vec3f *pos_a;
    Vec3f *ext_a;
    Vec3f *pos_b;
    f32 rad_a;
    f32 rad_b;

    if (flags_a & VFX_FLAG_CAPSULE_SPHERE) {
        return GfxVfx_Math_0042(node_a, node_b, flags_a, flags_b);
    }

    get_shape_geom(node_a, flags_a, &pos_a, &ext_a, &rad_a);
    get_shape_geom(node_b, flags_b, &pos_b, NULL, &rad_b);

    GfxVfx_Leaf_0046(pos_b, pos_a, ext_a);
    ctx->origin = ctx->target;
    ctx->target = *pos_b;
    return finalize_pair_distance(ctx, rad_a + rad_b);
}

f32 GfxVfx_Math_0045(void *node_a, void *node_b, s16 flags_a, s16 flags_b) {
    void *raw_table = &gStaticData_0259;
    void *raw_ctx = &gWorkMem_0170;
    VfxShapeOverlapFn *overlap_table = raw_table;
    VfxPairHitContext *ctx = raw_ctx;
    Vec3f *pos_a;
    Vec3f *ext_a;
    Vec3f *pos_b;
    Vec3f *ext_b;
    f32 rad_a;
    f32 rad_b;

    if ((flags_a & VFX_FLAG_CAPSULE_SPHERE) || (flags_b & VFX_FLAG_CAPSULE_SPHERE)) {
        s16 idx = 0;
        if (!(flags_a & VFX_FLAG_CAPSULE_SPHERE)) {
            idx = 6;
        }
        if (!(flags_b & VFX_FLAG_CAPSULE_SPHERE)) {
            idx += 1;
        }
        return overlap_table[idx](node_a, node_b, flags_a, flags_b);
    }

    get_shape_geom(node_a, flags_a, &pos_a, &ext_a, &rad_a);
    get_shape_geom(node_b, flags_b, &pos_b, &ext_b, &rad_b);

    GfxVfx_Math_0047(pos_a, ext_a, pos_b, ext_b);
    return finalize_pair_distance(ctx, rad_a + rad_b);
}
