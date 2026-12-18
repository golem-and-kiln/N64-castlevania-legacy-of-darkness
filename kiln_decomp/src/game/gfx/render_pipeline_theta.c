/* Collision plane builders, ground/ray query adapters, and surface sound/friction lookups. */

#include <math.h>
#include "game_api.h"
#include "gfx/render_pipeline_theta.h"

static f32 GfxRender_AbsF32(f32 value) {
    return (value < 0.0f) ? -value : value;
}

static void GfxRender_ResolveBetterHalfFlags(GfxCollisionQuery *query, s32 check_secondary, s32 use_abs) {
    u32 primary_flags = query->halves[0].flags;
    u32 secondary_flags = query->halves[1].flags;

    if ((primary_flags & GFX_COL_FLAG_WALL_HIT) && (secondary_flags & GFX_COL_FLAG_WALL_HIT)) {
        f32 dist_a = query->halves[0].slots[0].distance;
        f32 dist_b = query->halves[1].slots[0].distance;

        if (use_abs) {
            dist_a = GfxRender_AbsF32(dist_a);
            dist_b = GfxRender_AbsF32(dist_b);
        }
        if (dist_a < dist_b) {
            query->halves[1].flags = secondary_flags & ~GFX_COL_FLAG_WALL_HIT;
        }
        primary_flags = query->halves[0].flags;
    }

    if (check_secondary && (primary_flags & GFX_COL_FLAG_FLOOR_HIT)) {
        secondary_flags = query->halves[1].flags;
        if (secondary_flags & GFX_COL_FLAG_FLOOR_HIT) {
            f32 dist_a = query->halves[0].slots[1].distance;
            f32 dist_b = query->halves[1].slots[1].distance;

            if (use_abs) {
                dist_a = GfxRender_AbsF32(dist_a);
                dist_b = GfxRender_AbsF32(dist_b);
            }
            if (dist_a < dist_b) {
                query->halves[1].flags = secondary_flags & ~GFX_COL_FLAG_FLOOR_HIT;
            }
        }
    }
}

static void GfxRender_AssignSlotSurface(GfxCollisionSlot *slot, const GfxCollisionHitEntry *entry, u16 surface_base) {
    slot->surface_id_ptr = &slot->surface_id;
    slot->surface_id = (u16)(entry->surface->surface_type + surface_base);
    slot->surface = entry->surface;
    slot->hit_obj = entry->hit_obj;
}

static void GfxRender_BuildVerticalHitPlane(GfxCollisionSlot *slot, GfxCollisionHitEntry *entry, const Vec3f *origin) {
    Vec3f delta;

    delta.x = entry->pos.x - origin->x;
    delta.y = entry->pos.y - origin->y;
    delta.z = entry->pos.z - origin->z;
    slot->distance = sqrtf((delta.z * delta.z) + ((delta.x * delta.x) + (delta.y * delta.y)));
    slot->hit_pos = entry->pos;

    if (entry->transform_id == 0) {
        slot->plane_a.y = 0.0f;
        slot->plane_a.x = entry->normal.x;
        slot->plane_a.z = entry->normal.z;
    } else {
        GfxRender_Step_0097(&slot->plane_a, &entry->normal, entry->transform_id);
    }

    slot->plane_a.w = -((slot->plane_a.x * slot->hit_pos.x) + (slot->plane_a.z * slot->hit_pos.z));
}

static void GfxRender_PopulateRayHalf(
    GfxCollisionQuery *query,
    s32 half_index,
    GfxCollisionHitEntry *entry,
    const Vec3f *origin,
    u32 base_flags
) {
    u32 flags = base_flags;

    if (entry->active == 0) {
        return;
    }

    GfxCollisionSlot *slot = &query->halves[half_index].slots[0];
    GfxCollisionSlot *secondary_slot = &query->halves[half_index].slots[1];

    GfxRender_BuildVerticalHitPlane(slot, entry, origin);
    CoreObj_Leaf_0011(&slot->plane_a, &slot->plane_b, sizeof(Vec4f));
    CoreObj_Leaf_0011(&slot->plane_a, &secondary_slot->plane_a, sizeof(Vec4f));

    if (((origin->z * slot->plane_a.z) + (slot->plane_a.x * origin->x) + slot->plane_a.w) < 0.0f) {
        slot->plane_a.x = -slot->plane_a.x;
        slot->plane_a.z = -slot->plane_a.z;
    }

    GfxRender_AssignSlotSurface(slot, entry, 0x200U);
    if (entry->hit_obj != NULL) {
        flags |= GFX_COL_FLAG_HAS_OBJ;
    }
    query->halves[half_index].flags = flags;
}

static void GfxRender_PopulateSingleHit(
    GfxCollisionQuery *query,
    void *origin_ptr,
    void *target_ptr,
    s32 entry_index,
    u32 base_flags,
    u16 surface_base,
    s32 set_floor_mode
) {
    GfxCollisionQueryResult *result;
    s32 half_index;

    CoreObj_Leaf_0010(query, 0x188U);
    if (set_floor_mode) {
        query->halves[0].flags |= GFX_COL_FLAG_FLOOR_MODE;
    }
    if (gWorkMem_0337 == NULL) {
        return;
    }

    /* MIPS callers pass mode (1 or 4) in $a2; shared header declares 2 parameters. */
    result = WorldMech_Math_0181(origin_ptr, target_ptr, 1);
    if (result == NULL) {
        return;
    }

    for (half_index = 0; half_index < 2; half_index++) {
        GfxCollisionHitEntry *entry = &result->sides[half_index].entries[entry_index];
        u32 flags = base_flags;

        if (entry->active != 0) {
            GfxCollisionSlot *slot = &query->halves[half_index].slots[0];

            slot->distance = entry->distance;
            slot->hit_pos = entry->pos;

            if (entry->transform_id == 0) {
                slot->plane_a.x = entry->normal.x;
                slot->plane_a.y = entry->normal.y;
                slot->plane_a.z = entry->normal.z;
            } else {
                GfxRender_Step_0097(&slot->plane_a, &entry->normal, entry->transform_id);
            }

            slot->plane_a.w = -(
                (slot->plane_a.x * slot->hit_pos.x) +
                (slot->plane_a.y * slot->hit_pos.y) +
                (slot->plane_a.z * slot->hit_pos.z)
            );
            CoreObj_Leaf_0011(&slot->plane_a, &slot->plane_b, sizeof(Vec4f));
            GfxRender_AssignSlotSurface(slot, entry, surface_base);

            if (entry->hit_obj != NULL) {
                flags |= GFX_COL_FLAG_HAS_OBJ;
            }
            query->halves[half_index].flags = flags;
        }
    }

    GfxRender_ResolveBetterHalfFlags(query, FALSE, FALSE);
}

static s16 GfxRender_LookupSurfaceSoundId(
    const void *table_raw,
    s16 surface_code,
    s16 mode,
    s32 check_stage_override
) {
    const GfxSurfaceSoundRow *rows = table_raw;
    const void *stage_raw = &gWorkMem_0445;
    const s16 *stage_ptr = stage_raw;
    s16 stage_id = *stage_ptr;
    s16 col = GfxRender_Leaf_0105(surface_code);

    if (check_stage_override && ((stage_id == 0x10) || (stage_id == 0x11)) && (col == 0xA)) {
        col = 0x12;
    }
    return rows[mode].primary[col];
}

void GfxRender_Math_0091(void *pos_ptr, void *out_ptr) {
    Vec3f *pos = pos_ptr;
    GfxCollisionQuery *query = out_ptr;
    void *wall_mask_raw = gStaticData_0245;
    void *obj_mask_raw = gStaticData_0246;
    void *count_mask_raw = gStaticData_0248;
    const u32 *wall_masks = wall_mask_raw;
    const u32 *obj_masks = obj_mask_raw;
    const u32 *count_masks = count_mask_raw;
    GfxCollisionQueryResult *result;
    s32 half_index;

    CoreObj_Leaf_0010(query, 0x188U);
    if (gWorkMem_0337 == NULL) {
        return;
    }

    result = EnemyCore_Math_0012(pos_ptr, 4);
    if (result == NULL) {
        return;
    }

    for (half_index = 0; half_index < 2; half_index++) {
        s32 hit_count = 0;
        u32 flags = GFX_COL_FLAG_FLOOR_MODE;
        s32 slot_index;

        for (slot_index = 0; slot_index < 2; slot_index++) {
            GfxCollisionHitEntry *entry = &result->sides[half_index].entries[2 + slot_index];

            if (entry->active != 0) {
                GfxCollisionSlot *slot = &query->halves[half_index].slots[slot_index];

                hit_count += 1;
                flags |= GFX_COL_FLAG_VALID | wall_masks[slot_index];

                slot->distance = entry->pos.y - pos->y;
                slot->hit_pos.x = pos->x;
                slot->hit_pos.y = entry->pos.y;
                slot->hit_pos.z = pos->z;

                if (entry->transform_id == 0) {
                    slot->plane_a.x = entry->normal.x;
                    slot->plane_a.y = entry->normal.y;
                    slot->plane_a.z = entry->normal.z;
                } else {
                    GfxRender_Step_0097(&slot->plane_a, &entry->normal, entry->transform_id);
                }

                slot->plane_a.w = -(
                    (slot->plane_a.x * slot->hit_pos.x) +
                    (slot->plane_a.z * slot->hit_pos.z) +
                    (slot->plane_a.y * slot->hit_pos.y)
                );
                CoreObj_Leaf_0011(&slot->plane_a, &slot->plane_b, sizeof(Vec4f));
                GfxRender_AssignSlotSurface(slot, entry, 0x400U);

                if (entry->hit_obj != NULL) {
                    flags |= obj_masks[slot_index];
                }
            }
        }

        query->halves[half_index].flags = flags | count_masks[hit_count];
    }

    GfxRender_ResolveBetterHalfFlags(query, TRUE, TRUE);
}

void GfxRender_Math_0092(void *pos_ptr, void *dir_ptr, s32 radius_bits, s32 mask_bits, void *out_ptr) {
    Vec3f *pos = pos_ptr;
    Vec3f *dir = dir_ptr;
    GfxCollisionQuery *query = out_ptr;
    Vec3f scaled_dir;
    f32 length;
    f32 radius;
    f32 mask;
    GfxCollisionQueryResult *result;
    s32 half_index;

    scaled_dir = *dir;
    length = sqrtf((scaled_dir.x * scaled_dir.x) + (scaled_dir.y * scaled_dir.y) + (scaled_dir.z * scaled_dir.z));
    if (length != 0.0f) {
        f32 scale = 500.0f / length;

        scaled_dir.x *= scale;
        scaled_dir.y *= scale;
        scaled_dir.z *= scale;
    } else {
        scaled_dir.x = 0.0f;
        scaled_dir.y = 0.0f;
        scaled_dir.z = 0.0f;
    }

    CoreObj_Leaf_0010(query, 0x188U);
    query->halves[0].flags |= GFX_COL_FLAG_RAY_MODE;
    if (gWorkMem_0337 == NULL) {
        return;
    }

    memcpy(&radius, &radius_bits, sizeof(f32));
    memcpy(&mask, &mask_bits, sizeof(f32));
    result = EnemyCore_Math_0028(pos_ptr, &scaled_dir, radius, mask);
    if (result == NULL) {
        return;
    }

    for (half_index = 0; half_index < 2; half_index++) {
        GfxRender_PopulateRayHalf(
            query,
            half_index,
            &result->sides[half_index].entries[0],
            pos,
            0x24808000U
        );
    }

    GfxRender_ResolveBetterHalfFlags(query, FALSE, FALSE);
}

void GfxRender_Math_0093(void *origin_ptr, void *target_ptr, void *out_ptr) {
    GfxCollisionQuery *query = out_ptr;

    GfxRender_PopulateSingleHit(query, origin_ptr, target_ptr, 0, 0x38808000U, 0x100U, FALSE);
}

void GfxRender_Math_0094(void *origin_ptr, void *target_ptr, void *out_ptr) {
    GfxCollisionQuery *query = out_ptr;

    GfxRender_PopulateSingleHit(query, origin_ptr, target_ptr, 4, 0x32808000U, 0x400U, TRUE);
}

void GfxRender_Math_0095(void *pos_ptr, void *dir_ptr, s32 radius_bits, s32 mask_bits, void *out_ptr) {
    Vec3f *pos = pos_ptr;
    GfxCollisionQuery *query = out_ptr;
    f32 radius;
    f32 mask;
    GfxCollisionQueryResult *result;
    s32 half_index;

    CoreObj_Leaf_0010(query, 0x188U);
    query->halves[0].flags |= GFX_COL_FLAG_RAY_MODE;
    if (gWorkMem_0337 == NULL) {
        return;
    }

    memcpy(&radius, &radius_bits, sizeof(f32));
    memcpy(&mask, &mask_bits, sizeof(f32));
    result = EnemyCore_Math_0028(pos_ptr, dir_ptr, radius, mask);
    if (result == NULL) {
        return;
    }

    for (half_index = 0; half_index < 2; half_index++) {
        GfxRender_PopulateRayHalf(
            query,
            half_index,
            &result->sides[half_index].entries[0],
            pos,
            0x24808000U | GFX_COL_FLAG_EXTRA_MODE
        );
    }

    GfxRender_ResolveBetterHalfFlags(query, FALSE, FALSE);
}

void GfxRender_Math_0096(void *target, s32 param_z_bits, s32 param_x_bits, s32 param_y_bits, void *out_ptr) {
    GfxCollisionQuery *query = out_ptr;
    void *wall_mask_raw = gStaticData_0245;
    void *obj_mask_raw = gStaticData_0246;
    void *extra_mask_raw = gStaticData_0247;
    const u32 *wall_masks = wall_mask_raw;
    const u32 *obj_masks = obj_mask_raw;
    const u32 *extra_masks = extra_mask_raw;
    f32 param_x;
    f32 param_y;
    f32 param_z;
    GfxCollisionQueryResult *result;
    s32 half_index;

    CoreObj_Leaf_0010(query, 0x188U);
    if (gWorkMem_0337 == NULL) {
        return;
    }

    memcpy(&param_x, &param_x_bits, sizeof(f32));
    memcpy(&param_y, &param_y_bits, sizeof(f32));
    memcpy(&param_z, &param_z_bits, sizeof(f32));

    result = EnemyCore_Math_0045(target, param_x, param_y, param_z);
    if (result == NULL) {
        return;
    }

    for (half_index = 0; half_index < 2; half_index++) {
        u32 flags = 0;
        s32 slot_index;

        for (slot_index = 0; slot_index < 2; slot_index++) {
            GfxCollisionHitEntry *entry = &result->sides[half_index].entries[slot_index];

            if (entry->active != 0) {
                GfxCollisionSlot *slot = &query->halves[half_index].slots[slot_index];

                flags |= GFX_COL_FLAG_VALID | wall_masks[slot_index];
                if (entry->extra_flag != 0) {
                    flags |= extra_masks[slot_index];
                }

                slot->distance = entry->distance;
                slot->hit_pos = entry->pos;
                slot->plane_a.y = 0.0f;
                slot->plane_a.x = entry->tangent_dir.x;
                slot->plane_a.z = entry->tangent_dir.z;
                slot->plane_a.w = -((slot->plane_a.x * slot->hit_pos.x) + (slot->plane_a.z * slot->hit_pos.z));

                GfxRender_AssignSlotSurface(slot, entry, 0x200U);

                if (entry->transform_id == 0) {
                    slot->plane_b.y = 0.0f;
                    slot->plane_b.x = entry->normal.x;
                    slot->plane_b.z = entry->normal.z;
                } else {
                    GfxRender_Step_0097(&slot->plane_b, &entry->normal, entry->transform_id);
                }

                slot->plane_b.w = -((slot->plane_b.z * slot->hit_pos.z) + (slot->plane_b.x * slot->hit_pos.x));
                if (slot->hit_obj != NULL) {
                    flags |= obj_masks[slot_index];
                }
            }
        }

        query->halves[half_index].flags = flags;
    }

    GfxRender_ResolveBetterHalfFlags(query, TRUE, FALSE);
}

void GfxRender_Step_0097(void *dst_vec, void *src_vec, s16 angle) {
    f32 rot_mtx[3][3];

    EnemyCore_Math_0094(rot_mtx, angle);
    EnemyCore_Leaf_0090(rot_mtx, src_vec, dst_vec);
}

void GfxRender_Leaf_0098(s32 unused_a, s32 unused_b) {
    (void)unused_a;
    (void)unused_b;
}

void GfxRender_Leaf_0099(s32 unused_a, s32 unused_b) {
    (void)unused_a;
    (void)unused_b;
}

void GfxRender_Leaf_0100(s32 unused_a, s32 unused_b, s32 unused_c) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
}

void GfxRender_Leaf_0101(s32 unused_a, s32 unused_b, s32 unused_c) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
}

void GfxRender_Leaf_0102(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *table_raw = gStaticData_0251;
    const GfxNodeStateHandler *handlers = table_raw;
    s16 depth = node->state_depth + 1;
    u8 handler_index;

    node->state_depth = depth;
    node->state_stack[depth * 2] += 1;
    handler_index = node->state_stack[(depth * 2) + 1];
    handlers[handler_index](node);
    node->state_depth -= 1;
}

void GfxRender_Leaf_0103(s32 unused_a) {
    (void)unused_a;
}

void GfxRender_Leaf_0104(s32 unused_a) {
    (void)unused_a;
}

s16 GfxRender_Leaf_0105(s16 surface_code) {
    s16 code = (s16)(surface_code & 0xFF);

    if ((code < GFX_SURFACE_CODE_MIN) || (code >= GFX_SURFACE_CODE_MAX)) {
        const void *table_raw = gStaticData_0252;
        const GfxSurfaceFallbackEntry *fallbacks = table_raw;
        const void *stage_raw = &gWorkMem_0445;
        const s16 *stage_ptr = stage_raw;

        code = fallbacks[*stage_ptr].surface_code;
    }
    return (s16)(code - GFX_SURFACE_CODE_MIN);
}

void GfxRender_Step_0106(s16 surface_code, s16 mode, void *emitter) {
    const void *alt_mode_raw = &gWorkMem_0437;
    const s16 *alt_mode_ptr = alt_mode_raw;
    s16 resolved_mode = mode;
    s16 sound_id;

    if ((resolved_mode == 2) && (*alt_mode_ptr != 0)) {
        resolved_mode = 4;
    }

    sound_id = GfxRender_LookupSurfaceSoundId(gStaticData_0253, surface_code, resolved_mode, TRUE);
    if (sound_id == GFX_SURFACE_FOOTSTEP_ALT_A) {
        gStaticData_0257 += 1U;
        if (gStaticData_0257 & 1U) {
            sound_id = GFX_SURFACE_FOOTSTEP_ALT_B;
        }
    }

    Archive_Math_0176((u16)sound_id, emitter);
}

void GfxRender_Step_0107(s16 surface_code, s16 mode, void *emitter) {
    const void *alt_mode_raw = &gWorkMem_0437;
    const s16 *alt_mode_ptr = alt_mode_raw;
    s16 resolved_mode = mode;
    s16 sound_id;

    if ((resolved_mode == 2) && (*alt_mode_ptr != 0)) {
        resolved_mode = 4;
    }

    sound_id = GfxRender_LookupSurfaceSoundId(gStaticData_0254, surface_code, resolved_mode, TRUE);
    Archive_Math_0176((u16)sound_id, emitter);
}

void GfxRender_Step_0108(s16 surface_code, s16 mode, void *emitter) {
    const void *alt_mode_raw = &gWorkMem_0437;
    const s16 *alt_mode_ptr = alt_mode_raw;
    s16 resolved_mode = mode;
    s16 sound_id;

    if ((resolved_mode == 2) && (*alt_mode_ptr != 0)) {
        resolved_mode = 4;
    }

    sound_id = GfxRender_LookupSurfaceSoundId(gStaticData_0255, surface_code, resolved_mode, TRUE);
    Archive_Math_0176((u16)sound_id, emitter);
}

f32 GfxRender_Math_0109(s16 surface_code) {
    const void *table_raw = gStaticData_0256;
    const f32 *friction_table = table_raw;

    return friction_table[GfxRender_Leaf_0105(surface_code)];
}

void GfxRender_Math_0110(void *half_ptr, void *vel_ptr, f32 blend_scale) {
    GfxCollisionHalf *half = half_ptr;
    Vec3f *vel = vel_ptr;
    u32 flags = half->flags;
    f32 friction;
    f32 damping;

    if (!(flags & 0x10U)) {
        return;
    }

    friction = 1.0f;
    if (flags & 4U) {
        friction = GfxRender_Math_0109((s16)*half->slots[1].surface_id_ptr);
        flags = half->flags;
    }
    if (flags & 8U) {
        friction = GfxRender_Math_0109((s16)*half->slots[0].surface_id_ptr);
    }

    damping = (f32)(1.0 - ((1.0 - friction) * blend_scale));
    vel->x *= damping;
    vel->y *= damping;
    vel->z *= damping;
}

void GfxRender_Step_0111(s16 surface_code, s32 emitter_id) {
    const void *mode_raw = &gWorkMem_0436;
    const s16 *mode_ptr = mode_raw;
    s16 sound_id = GfxRender_LookupSurfaceSoundId(gStaticData_0253, surface_code, *mode_ptr, FALSE);

    Archive_Math_0179((u16)sound_id, emitter_id, 0.8f);
}

void GfxRender_Leaf_0112(s32 unused_a, s32 unused_b, s32 unused_c) {
    (void)unused_a;
    (void)unused_b;
    (void)unused_c;
}

u16 GfxRender_Math_0113(void *pos_ptr, void *summary_ptr) {
    GfxCollisionSummary *summary = summary_ptr;
    GfxCollisionQuery query;
    u32 flags;

    CoreObj_Leaf_0010(summary, sizeof(GfxCollisionSummary));
    GfxRender_Math_0090(pos_ptr, &query);

    flags = query.halves[0].flags;
    summary->flags = flags;
    if (flags & GFX_COL_FLAG_BLOCKED) {
        return CVL_ID_NONE;
    }

    summary->primary_surface_id_ptr = query.halves[0].slots[0].surface_id_ptr;
    summary->primary_hit_obj = query.halves[0].slots[0].hit_obj;
    summary->primary_distance = query.halves[0].slots[0].distance;
    summary->secondary_surface_id_ptr = query.halves[0].slots[1].surface_id_ptr;
    summary->secondary_hit_obj = query.halves[0].slots[1].hit_obj;
    summary->secondary_distance = query.halves[0].slots[1].distance;

    if (!(flags & GFX_COL_FLAG_VALID)) {
        return 0;
    }

    if ((flags & (GFX_COL_FLAG_WALL_HIT | GFX_COL_FLAG_FLOOR_HIT)) ==
        (GFX_COL_FLAG_WALL_HIT | GFX_COL_FLAG_FLOOR_HIT)) {
        if (-summary->secondary_distance < summary->primary_distance) {
            return *summary->secondary_surface_id_ptr;
        }
        return *summary->primary_surface_id_ptr;
    }

    if (flags & GFX_COL_FLAG_WALL_HIT) {
        return *summary->primary_surface_id_ptr;
    }

    return (u16)flags;
}
