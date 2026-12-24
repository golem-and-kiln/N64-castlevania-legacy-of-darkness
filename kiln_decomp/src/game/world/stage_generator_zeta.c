/* World stage generator utility functions for flags, spatial queries, visibility, and segmented addressing. */

#include "game_api.h"
#include "world/stage_generator_zeta.h"
#include <string.h>

static WorldGenEntity *read_entity_slot(const void *slot) {
    WorldGenEntity *const *ptr = slot;

    return *ptr;
}

s32 WorldGen_Leaf_0133(s32 flags) {
    void *raw_state = &gWorkMem_0309;
    WorldGenFlagState *state = raw_state;

    state->active_flags |= flags;
    return 0;
}

s32 WorldGen_Leaf_0134(s32 mask) {
    s32 current_flags = 0;

    memcpy(&current_flags, &gWorkMem_0311, sizeof(current_flags));
    return current_flags & mask;
}

s32 WorldGen_Leaf_0135(s32 flags) {
    void *raw_state = &gWorkMem_0309;
    WorldGenFlagState *state = raw_state;

    state->active_flags &= ~flags;
    return 0;
}

void WorldGen_Math_0136(void *entity_ptr) {
    WorldGenEntity *entity = entity_ptr;
    WorldGenEntity *ref_entity = read_entity_slot(&gStaticData_1622);
    f32 max_dist = (f32)((f64)kFloatConst_0270 * 1.2);
    f32 dx = ref_entity->pos.x - entity->pos.x;
    f32 dy = ref_entity->pos.y - entity->pos.y;
    f32 dz = ref_entity->pos.z - entity->pos.z;
    f32 dist = __osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz));
    f64 max_dist_d = (f64)max_dist;
    f32 fade_start = (f32)(max_dist_d * 0.75);

    if (fade_start < dist) {
        if ((f32)(max_dist_d * 0.9) < dist) {
            entity->alpha = 0;
            return;
        }
        {
            f64 alpha_d = (1.0 - ((f64)(dist - fade_start) / (f64)(f32)(max_dist_d * 0.15))) * 192.0;
            s32 alpha_i = (s32)alpha_d;

            if (alpha_i < 0) {
                alpha_i = -1;
            }
            entity->alpha = (u8)alpha_i;
        }
        return;
    }
    entity->alpha = 0xC0;
}

void *WorldGen_Step_0137(s32 obj_kind, s32 target_id) {
    s32 masked_kind = obj_kind & 0x7FF;
    WorldGenEntity *entity = CoreObj_Step_0056(masked_kind);

    while (entity != NULL) {
        if ((entity->metadata != NULL) && (target_id == (s32)entity->metadata->sub_id)) {
            return entity;
        }
        entity = CoreObj_Leaf_0055(masked_kind, entity);
    }
    return NULL;
}

void WorldGen_Step_0138(void *entity_ptr, void *parent_ptr) {
    WorldGenEntity *entity = entity_ptr;
    void *child = WorldGen_Step_0104(parent_ptr, entity->asset_id, 8);

    if (child != NULL) {
        entity->child_node = child;
        entity->flags = (s16)(entity->flags & ~0x10);
        entity->flags = (s16)(entity->flags | 0x1);
    }
}

void *WorldGen_Leaf_0139(void *seg_addr, s32 seg_index) {
    void *raw_table = &gWorkMem_0426;
    u8 *const *seg_table = raw_table;
    u8 *seg_base = seg_table[seg_index];
    u32 offset = 0;

    memcpy(&offset, &seg_addr, sizeof(offset));
    return &seg_base[offset & 0x00FFFFFFU];
}

void WorldGen_Step_0140(void *node) {
    CoreObj_Leaf_0022(node);
}

s32 WorldGen_Leaf_0141(s32 value) {
    return ((value + 7) / 8) * 8;
}

s32 WorldGen_Leaf_0142(s32 value, s32 divisor) {
    s32 rem = value % divisor;

    if (rem < 0) {
        rem += divisor;
    }
    return rem;
}

f32 WorldGen_Leaf_0143(f32 value, f32 step) {
    return value - ((f32)((s32)value / (s32)step) * step);
}

void WorldGen_Leaf_0144(void *dl_head_ptr) {
    StageGeneratorZetaWorldGenGfxCmd **dl_head = dl_head_ptr;
    StageGeneratorZetaWorldGenGfxCmd *cmd;
    s32 range;
    s32 hi_word;
    s32 lo_word;

    cmd = (*dl_head)++;
    cmd->hi = 0xE7000000U;
    cmd->lo = 0U;

    cmd = (*dl_head)++;
    cmd->hi = 0xE3000C00U;
    cmd->lo = 0x00080000U;

    cmd = (*dl_head)++;
    cmd->hi = 0xE3001201U;
    cmd->lo = 0x00002000U;

    cmd = (*dl_head)++;
    cmd->hi = 0xE2001E01U;
    cmd->lo = 0U;

    cmd = (*dl_head)++;
    cmd->hi = 0xDB080000U;

    range = (s32)(u16)gGameState.state_field_009A - (s32)(u16)gGameState.state_field_0098;
    hi_word = (0x1F400 / range) & 0xFFFF;
    lo_word = (((-(s32)(u16)gGameState.state_field_0098) * 256) + 0x1F400) / range;
    cmd->lo = ((u32)(hi_word & 0xFFFF) << 16) | (u32)(lo_word & 0xFFFF);
}

s32 WorldGen_Step_0145(void) {
    return WorldGen_Leaf_0146() == 0;
}

s32 WorldGen_Leaf_0146(void) {
    void *raw_hour = &gWorkMem_0433;
    const s16 *hour_ptr = raw_hour;
    s16 hour = *hour_ptr;

    if ((hour < 6) || (hour >= 18)) {
        return 1;
    }
    return 0;
}

s32 WorldGen_Math_0147(void *origin_ptr, void *target_ptr) {
    WorldGenEntity *origin = origin_ptr;
    WorldGenEntity *target = target_ptr;
    f32 dx = target->pos.x - origin->pos.x;
    f32 dz = target->pos.z - origin->pos.z;
    u16 angle = (u16)((0xFFFF - origin->rot_y) & 0xFFFF);
    f32 sin_val = (f32)((f64)sins(angle) / 32768.0);
    f32 cos_val = (f32)((f64)coss(angle) / 32768.0);

    if ((f64)((-dx * sin_val) + (dz * cos_val)) < 0.0) {
        return 0;
    }
    return 1;
}

f32 WorldGen_Math_0148(void *pos_a_ptr, void *pos_b_ptr) {
    const Vec3f *pos_a = pos_a_ptr;
    const Vec3f *pos_b = pos_b_ptr;
    f32 dx = pos_a->x - pos_b->x;
    f32 dy = pos_a->y - pos_b->y;
    f32 dz = pos_a->z - pos_b->z;

    return __osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz));
}

s32 WorldGen_Math_0149(void *target_pos_ptr, s32 unused1, s32 unused2, s32 unused3) {
    const Vec3f *target_pos = target_pos_ptr;
    WorldGenEntity *ref_entity = read_entity_slot(&gStaticData_1622);
    WorldGenEntity *other_entity = read_entity_slot(&gWorkMem_0460);
    u16 ref_angle = WorldGen_Math_0151(&ref_entity->pos, &other_entity->pos, 0, 0);
    s16 target_angle = (s16)WorldGen_Math_0151(&ref_entity->pos, target_pos_ptr, 0, 0);
    Vec3f ref_xz;
    Vec3f other_xz;
    Vec3f target_xz;
    f32 dist_other;
    f32 dist_target;
    s32 result_flags;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    if ((f64)WorldGen_Leaf_0152(ref_angle, target_angle) < 0.0) {
        return 0x20000000;
    }

    ref_xz.x = ref_entity->pos.x;
    ref_xz.y = 0.0f;
    ref_xz.z = ref_entity->pos.z;

    other_xz.x = other_entity->pos.x;
    other_xz.y = 0.0f;
    other_xz.z = other_entity->pos.z;

    target_xz.x = target_pos->x;
    target_xz.y = 0.0f;
    target_xz.z = target_pos->z;

    result_flags = 0x10000000;
    dist_other = WorldGen_Math_0148(&ref_xz, &other_xz);
    dist_target = WorldGen_Math_0148(&ref_xz, &target_xz);
    if (dist_target < dist_other) {
        result_flags |= 0x02000000;
    } else {
        result_flags |= 0x01000000;
    }
    return result_flags;
}

s32 WorldGen_Math_0150(void *target_pos_ptr, s32 unused1, s32 unused2, s32 unused3) {
    WorldGenEntity *ref_entity = read_entity_slot(&gStaticData_1622);
    u16 facing = (u16)ref_entity->facing_yaw;
    s16 target_angle = (s16)WorldGen_Math_0151(&ref_entity->pos, target_pos_ptr, 0, 0);

    (void)unused1;
    (void)unused2;
    (void)unused3;

    if ((f64)WorldGen_Leaf_0152(facing, target_angle) < 0.0) {
        return 0x20000000;
    }
    return 0x10000000;
}

u16 WorldGen_Math_0151(void *pos_a_ptr, void *pos_b_ptr, s32 unused1, s32 unused2) {
    const Vec3f *pos_a = pos_a_ptr;
    const Vec3f *pos_b = pos_b_ptr;

    (void)unused1;
    (void)unused2;

    return (u16)(CoreObj_Math_0112(pos_b->x - pos_a->x, pos_b->z - pos_a->z) & 0xFFFF);
}

f32 WorldGen_Leaf_0152(u16 base_angle, s16 target_angle) {
    u16 diff = (u16)(((s32)target_angle - (s32)base_angle) & 0xFFFF);

    return (f32)coss(diff) / 32768.0f;
}

s32 WorldGen_Step_0153(void) {
    void *raw_flag = &gWorkMem_0445;
    const s16 *flag_ptr = raw_flag;

    if (*flag_ptr == 0) {
        if (WorldGen_Leaf_0134(0x80) != 0) {
            return 1;
        }
    }
    return 0;
}

s32 WorldGen_Math_0154(void *entity_ptr, void *bounds_ptr) {
    WorldGenEntity *entity = entity_ptr;
    const WorldGenCollisionBounds *bounds = bounds_ptr;
    void *raw_ctx = &gWorkMem_0490;
    void *const *ctx_slot = raw_ctx;
    void *ctx;
    Vec3f probe;

    if ((bounds == NULL) || (entity == NULL)) {
        return 0;
    }

    ctx = *ctx_slot;
    probe.x = entity->pos.x;
    probe.y = entity->pos.y + (f32)bounds->top_y;
    probe.z = entity->pos.z;
    if (PlayerCore_Math_0113(ctx, &probe, (f32)bounds->radius) == 1) {
        return 1;
    }

    ctx = *ctx_slot;
    probe.x = entity->pos.x;
    probe.y = entity->pos.y + (f32)bounds->bottom_y;
    probe.z = entity->pos.z;
    if (PlayerCore_Math_0113(ctx, &probe, (f32)bounds->radius) == 1) {
        return 1;
    }
    return 0;
}

void WorldGen_Math_0155(void) {
    void *raw_idx = &gWorkMem_0445;
    const s16 *idx_ptr = raw_idx;
    void *raw_modes = &gStaticData_1419;
    const u8 *mode_table = raw_modes;
    void *raw_vals = &gStaticData_1371;
    const s16 *value_table = raw_vals;
    u8 mode = mode_table[*idx_ptr];

    CoreObj_Leaf_0123(read_entity_slot(&gStaticData_1622), (s32)mode);
    mode = mode_table[*idx_ptr];
    CoreObj_Leaf_0123(read_entity_slot(&gStaticData_1623), (s32)mode);
    CoreObj_Leaf_0123(read_entity_slot(&gStaticData_1621), 5);
    mode = mode_table[*idx_ptr];
    WorldGen_Leaf_0031((f32)value_table[mode]);
}

s32 WorldGen_Leaf_0156(void *entity_ptr, void *context) {
    WorldGenEntity *entity = entity_ptr;

    if ((entity->flags & 0x800) != 0) {
        if (entity->action_fn != NULL) {
            return entity->action_fn(entity, context);
        }
    }
    return 0;
}

s32 WorldGen_Leaf_0157(void *src_ptr, void *dst_ptr, void *origin_ptr) {
    const WorldGenEntity *src = src_ptr;
    WorldGenEntity *dst = dst_ptr;
    const Vec3f *origin = origin_ptr;

    dst->pos.x += src->pos.x - origin->x;
    dst->pos.y += src->pos.y - origin->y;
    dst->pos.z += src->pos.z - origin->z;
    return 0;
}

s32 WorldGen_Math_0158(void *anchor_ptr, void *target_ptr, void *prev_ptr) {
    const WorldGenEntity *anchor = anchor_ptr;
    WorldGenEntity *target = target_ptr;
    const WorldGenTransformRef *prev = prev_ptr;
    f64 dx_anchor = (f64)anchor->pos.x - (f64)prev->pos.x;
    f64 dy_anchor = (f64)anchor->pos.y - (f64)prev->pos.y;
    f64 dz_anchor = (f64)anchor->pos.z - (f64)prev->pos.z;
    s32 delta_yaw = (s32)anchor->rot_y - (s32)prev->yaw;
    f32 angle_rad = (f32)((2.0 * (f64)(-delta_yaw) * 3.14159265359) / 65536.0);
    f64 sin_val = (f64)__osSdkHelper_008(angle_rad);
    f64 cos_val = (f64)guRotateF(angle_rad);
    f32 base_x;
    f32 base_z;
    f64 rel_x;
    f64 rel_z;

    target->pos.x = (f32)((f64)target->pos.x + dx_anchor);
    target->pos.y = (f32)((f64)target->pos.y + dy_anchor);
    target->pos.z = (f32)((f64)target->pos.z + dz_anchor);

    base_x = target->pos.x;
    rel_x = (f64)base_x - (f64)anchor->pos.x;
    base_z = target->pos.z;
    rel_z = (f64)base_z - (f64)anchor->pos.z;

    target->pos.x = base_x + (f32)(((rel_x * cos_val) - (rel_z * sin_val)) - rel_x);
    target->pos.z = base_z + (f32)(((rel_x * sin_val) + (rel_z * cos_val)) - rel_z);
    target->rot_y = (s16)(target->rot_y + (anchor->rot_y - (s32)prev->yaw));
    return 0;
}
