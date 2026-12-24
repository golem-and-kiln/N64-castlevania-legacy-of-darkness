/* Target tracking, distance checks, and directional positioning helpers for effects */

#include "game_api.h"
#include "gfx/effects_and_particles_delta.h"
#include <math.h>
#include <string.h>

#define VFX_PLAYER_LOCK_MASK 0x3C000U
#define VFX_PLAYER_ALT_MASK  0x2000U
#define VFX_SLOT_BYTE_SIZE   0x40

static f32 GfxVfx_CalcDistance3D(const Vec3f *a, const Vec3f *b) {
    f32 dx = a->x - b->x;
    f32 dy = a->y - b->y;
    f32 dz = a->z - b->z;

    return sqrtf((dx * dx) + (dy * dy) + (dz * dz));
}

s32 GfxVfx_Math_0097(void *pos_raw, f32 max_xz_dist, f32 max_y_dist) {
    void *table_raw = &gLookupRecordTable;
    EffectsAndParticlesVfxLookupEntry *entries = table_raw;
    void *count_raw = &gLookupRecordCount;
    s32 *record_count = count_raw;
    Vec3f delta;
    f32 abs_dy;
    s32 i;

    for (i = 0; i < *record_count; i++) {
        if ((entries[i].flags & 3U) != 0U) {
            VfxTargetModel *model = entries[i].actor->model;

            if (model != NULL) {
                GfxVfx_Leaf_0136(&delta, &model->pos, pos_raw);
                abs_dy = (delta.y < 0.0f) ? -delta.y : delta.y;
                if ((abs_dy <= max_y_dist) &&
                    (((delta.z * delta.z) + (delta.x * delta.x)) <= (max_xz_dist * max_xz_dist))) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

s32 GfxVfx_Leaf_0098(void) {
    void *raw_val = &gWorkMem_0433;
    s16 *state_val = raw_val;
    s16 val = *state_val;

    if (val >= 18) {
        if (val < 6) {
            return 2;
        }
    }
    if (val >= 11) {
        if (val < 2) {
            return 0;
        }
    }
    return 1;
}

void *GfxVfx_Step_0099(s32 actor_ref) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    void *actor_raw = NULL;
    VfxTargetActor *actor;
    VfxTrackSlot *slot;
    s32 i;

    memcpy(&actor_raw, &actor_ref, sizeof(actor_ref));
    actor = actor_raw;
    for (i = 0; i < *slot_count; i++) {
        if (actor == slots[i].actor) {
            return &slots[i];
        }
    }

    slot = GfxVfx_Leaf_0100();
    if (slot == NULL) {
        return NULL;
    }

    slot->actor = actor;
    slot->slot_type = GfxVfx_Leaf_0102();
    GfxVfx_Math_0103(slot);
    return slot;
}

void *GfxVfx_Leaf_0100(void) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    s32 i;

    for (i = 0; i < *slot_count; i++) {
        if (slots[i].actor == NULL) {
            return &slots[i];
        }
    }
    return NULL;
}

s32 GfxVfx_Step_0101(s32 actor_ref) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    void *actor_raw = NULL;
    VfxTargetActor *actor;
    s32 i;

    memcpy(&actor_raw, &actor_ref, sizeof(actor_ref));
    actor = actor_raw;
    for (i = 0; i < *slot_count; i++) {
        VfxTrackSlot *slot = &slots[i];

        if (actor == slot->actor) {
            if (slot->handle != NULL) {
                CoreObj_Step_0117(slot->handle, 0);
            }
            CoreObj_Leaf_0010(slot, VFX_SLOT_BYTE_SIZE);
            return 1;
        }
    }
    return 0;
}

s32 GfxVfx_Leaf_0102(void) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    s32 candidate;

    for (candidate = 1; candidate != 4; candidate++) {
        s32 i;

        for (i = 0; i < *slot_count; i++) {
            VfxTrackSlot *slot = &slots[i];

            if ((slot->actor != NULL) && (candidate == slot->slot_type)) {
                break;
            }
        }
        if (i == *slot_count) {
            return candidate;
        }
    }
    return 1;
}

s32 GfxVfx_Math_0103(void *slot_ptr) {
    void *target_raw = &gWorkMem_0190;
    VfxTargetTransform *target = target_raw;
    VfxTrackSlot *slot = slot_ptr;
    VfxTrackSlot *primary_slot;
    s16 yaw;
    u16 offset_angle = 0;
    Vec3f pos_offset;

    GfxVfx_Step_0114();
    GfxVfx_Leaf_0104();
    primary_slot = GfxVfx_Leaf_0113();
    if (primary_slot != NULL) {
        yaw = GfxVfx_Math_0128(&primary_slot->pos, &target->pos);
    } else {
        yaw = GfxVfx_Math_0128(&slot->pos, &target->pos);
    }

    switch (slot->slot_type) {
    case VFX_SLOT_KIND_1:
        offset_angle = (u16)(yaw - 0x1000);
        break;
    case VFX_SLOT_KIND_2:
        offset_angle = (u16)(yaw - 0x4000);
        break;
    case VFX_SLOT_KIND_3:
        offset_angle = (u16)(yaw + 0x3000);
        break;
    }

    pos_offset.x = (((f32)coss(offset_angle) / 32768.0f) * 50.0f) + target->pos.x;
    pos_offset.y = target->pos.y;
    pos_offset.z = (((f32)sins(offset_angle) / 32768.0f) * 50.0f) + target->pos.z;
    slot->offset_pos = pos_offset;
    return 1;
}

s32 GfxVfx_Leaf_0104(void) {
    void *target_raw = &gWorkMem_0190;
    VfxTargetTransform *target = target_raw;
    void *target_flags_raw = &gWorkMem_0189;
    u32 **target_flags_ptr = target_flags_raw;
    void *gs_raw = &gGameState;
    CvlGameState *gs = gs_raw;
    void *model_raw = NULL;
    VfxTargetModel *model;
    void *flags_raw = NULL;

    if (gs->state_field_2968 == 0) {
        return 0;
    }

    memcpy(&model_raw, &gs->state_field_2960, sizeof(gs->state_field_2960));
    model = model_raw;
    target->pos = model->pos;
    target->rot = model->rot;
    memcpy(&flags_raw, &gs->state_field_2964, sizeof(gs->state_field_2964));
    *target_flags_ptr = flags_raw;
    return 1;
}

s32 GfxVfx_Leaf_0105(void) {
    void *gs_raw = &gGameState;
    CvlGameState *gs = gs_raw;
    void *flags_raw = NULL;
    u32 *flags_ptr;
    u32 flags;

    if (gs->state_field_2968 == 0) {
        return 0;
    }

    memcpy(&flags_raw, &gs->state_field_2964, sizeof(gs->state_field_2964));
    flags_ptr = flags_raw;
    flags = *flags_ptr;
    if ((flags & VFX_PLAYER_LOCK_MASK) != 0U) {
        return 1;
    }
    if ((flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        return 1;
    }
    return 0;
}

s32 GfxVfx_Leaf_0106(void) {
    void *gs_raw = &gGameState;
    CvlGameState *gs = gs_raw;
    void *flags_raw = NULL;
    u32 *flags_ptr;

    if (gs->state_field_2968 == 0) {
        return 0;
    }

    memcpy(&flags_raw, &gs->state_field_2964, sizeof(gs->state_field_2964));
    flags_ptr = flags_raw;
    if ((*flags_ptr & VFX_PLAYER_ALT_MASK) != 0U) {
        return 1;
    }
    return 0;
}

s16 GfxVfx_Leaf_0107(void) {
    void *raw_val = &gWorkMem_0435;
    s16 *val = raw_val;

    return *val;
}

s32 GfxVfx_Leaf_0108(void *slot_ptr, void *actor_ptr) {
    VfxTrackSlot *slot = slot_ptr;
    VfxTargetActor *actor = actor_ptr;
    VfxTargetModel *model = actor->model;

    slot->pos = model->pos;
    slot->rot = model->rot;
    return 1;
}

s32 GfxVfx_Leaf_0109(s32 actor_ref, s32 category, s32 subtype) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    void *actor_raw = NULL;
    VfxTargetActor *target_actor;
    u32 cat_byte = (u32)(category & 0xFF);
    u32 sub_byte = (u32)(subtype & 0xFF);
    s32 i;

    memcpy(&actor_raw, &actor_ref, sizeof(actor_ref));
    target_actor = actor_raw;
    for (i = 0; i < *slot_count; i++) {
        VfxTargetActor *slot_actor = slots[i].actor;

        if ((slot_actor != NULL) &&
            (target_actor != slot_actor) &&
            (cat_byte == slot_actor->category) &&
            (sub_byte == slot_actor->subtype)) {
            return 1;
        }
    }
    return 0;
}

s32 GfxVfx_Leaf_0110(void) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    s32 active_count = 0;
    s32 i;

    for (i = 0; i < *slot_count; i++) {
        if (slots[i].actor != NULL) {
            active_count++;
        }
    }
    return active_count;
}

s32 GfxVfx_Leaf_0111(void) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    s32 visible_count = 0;
    s32 i;

    for (i = 0; i < *slot_count; i++) {
        VfxTargetActor *actor = slots[i].actor;

        if ((actor != NULL) && ((*actor->status_flags & CVL_FLAG_HIGH_BIT32) == 0U)) {
            visible_count++;
        }
    }
    return visible_count;
}

void GfxVfx_Math_0112(void *snapshot_ptr) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    void *target_raw = &gWorkMem_0190;
    VfxTargetTransform *target = target_raw;
    VfxSnapshot *snapshot = snapshot_ptr;
    s32 out_idx = 0;
    s32 i;

    for (i = 0; i < *slot_count; i++) {
        VfxTrackSlot *slot = &slots[i];

        if (slot->actor != NULL) {
            GfxVfx_Leaf_0108(slot, slot->actor);
            snapshot->slots[out_idx] = slot;
            snapshot->angles[out_idx] = GfxVfx_Math_0128(&slot->pos, &target->pos);
            /* GfxVfx_Step_0132 returns Euclidean distance in $f0, though prototyped void in game_api.h */
            GfxVfx_Step_0132(&slot->pos, &target->pos);
            snapshot->distances[out_idx] = GfxVfx_CalcDistance3D(&slot->pos, &target->pos);
            out_idx++;
        }
    }
    snapshot->count = out_idx;
}

void *GfxVfx_Leaf_0113(void) {
    void *count_raw = &gWorkMem_0186;
    s32 *slot_count = count_raw;
    void *slots_ptr_raw = &gWorkMem_0188;
    VfxTrackSlot **slots_ptr = slots_ptr_raw;
    VfxTrackSlot *slots = *slots_ptr;
    s32 i;

    for (i = 0; i < *slot_count; i++) {
        VfxTrackSlot *slot = &slots[i];

        if ((slot->actor != NULL) && (slot->slot_type == VFX_SLOT_KIND_1)) {
            return slot;
        }
    }
    return NULL;
}

void GfxVfx_Step_0114(void) {
    void *snapshot_raw = &gWorkMem_0193;
    VfxSnapshot *snapshot = snapshot_raw;
    void *order_raw = &gWorkMem_0195;
    s32 *order = order_raw;
    void *third_raw = &gWorkMem_0196;
    s32 *third = third_raw;

    GfxVfx_Math_0112(snapshot);
    switch (snapshot->count) {
    case VFX_SNAPSHOT_ONE:
        snapshot->slots[0]->slot_type = VFX_SLOT_KIND_1;
        return;
    case VFX_SNAPSHOT_THREE:
        order[0] = 1;
        order[1] = 2;
        *third = 3;
        return;
    case VFX_SNAPSHOT_EMPTY:
    case VFX_SNAPSHOT_TWO:
    default:
        return;
    }
}

void GfxVfx_Step_0115(void *actor_ptr, void *target_pos, s16 step) {
    VfxTargetActor *actor = actor_ptr;
    VfxTargetModel *model = actor->model;
    s16 target_angle = GfxVfx_Math_0128(target_pos, &model->pos);

    model->rot.y = GfxVfx_Leaf_0125(target_angle, model->rot.y, step);
}

void GfxVfx_Step_0116(void *actor_ptr, s16 step) {
    VfxTargetActor *actor = actor_ptr;
    VfxTargetModel *model = actor->model;
    void *player_ptr_raw = &gWorkMem_0460;
    VfxTargetModel **player_model_ptr = player_ptr_raw;
    VfxTargetModel *player_model = *player_model_ptr;
    s16 target_angle = GfxVfx_Math_0128(&player_model->pos, &model->pos);

    model->rot.y = GfxVfx_Leaf_0125(target_angle, model->rot.y, step);
}

void GfxVfx_Math_0117(void *actor_ptr) {
    void *target_raw = &gWorkMem_0190;
    VfxTargetTransform *target = target_raw;
    VfxTargetActor *actor = actor_ptr;
    VfxTargetModel *model = actor->model;
    Vec3f planar_target;

    planar_target.x = model->pos.x;
    planar_target.y = target->pos.y;
    planar_target.z = model->pos.z;
    GfxVfx_Step_0132(&target->pos, &planar_target);
}

void GfxVfx_Math_0118(void *actor_ptr, void *pos_ptr) {
    VfxTargetActor *actor = actor_ptr;
    Vec3f *pos = pos_ptr;
    VfxTargetModel *model = actor->model;
    Vec3f planar_target;

    planar_target.x = model->pos.x;
    planar_target.y = pos->y;
    planar_target.z = model->pos.z;
    GfxVfx_Step_0132(pos, &planar_target);
}

void GfxVfx_Math_0119(void *actor_ptr) {
    void *target_raw = &gWorkMem_0190;
    VfxTargetTransform *target = target_raw;
    VfxTargetActor *actor = actor_ptr;
    VfxTargetModel *model = actor->model;
    f32 dist;

    /* GfxVfx_Step_0132 returns Euclidean distance in $f0, though prototyped void in game_api.h */
    GfxVfx_Step_0132(&target->pos, &model->pos);
    dist = GfxVfx_CalcDistance3D(&target->pos, &model->pos);

    if (dist < 20.0f) {
        f32 push_dist = (dist > 10.0f) ? (20.0f - dist) : 10.0f;
        s16 angle = GfxVfx_Math_0128(&model->pos, &target->pos);
        Vec3f delta;

        GfxVfx_Math_0131(&delta, angle, push_dist);
        model->pos.x += delta.x;
        model->pos.z += delta.z;
    }
}

s32 GfxVfx_Leaf_0120(void) {
    return 0;
}

void GfxVfx_Leaf_0121(void *model_ptr, void *pos_ptr) {
    VfxTargetModel *model = model_ptr;
    Vec3f *pos = pos_ptr;

    model->pos = *pos;
}

void GfxVfx_Leaf_0122(f32 val_a, f32 val_b, f32 max_diff) {
    f32 diff = (val_a < val_b) ? -(val_a - val_b) : (val_a - val_b);

    if (diff <= max_diff) {
        return;
    }
}
