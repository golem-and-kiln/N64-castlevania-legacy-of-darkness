/* Scene-graph flag traversal, hitbox damage evaluation, and angle/distance helpers. */
#include "game_api.h"
#include "gfx/effects_and_particles_theta.h"

#define VFX_DEG_TO_ANGLE_SCALE 182.044449f
#define VFX_HEIGHT_UPPER_SCALE 1.79999995f
#define VFX_POWER_DECAY_FACTOR 0.600000024f

static s32 Vfx_SdkSqrt(f32 val) {
    return (s32)__osSdkHelper_118(val);
}

static u16 Vfx_LookupU16Entry(const u16 *table, s32 key) {
    u16 target = (u16)(key & 0xFFFF);
    s32 idx = 0;

    if (table[0] != 0 && target != table[0]) {
        do {
            idx = (idx + 1) & 0xFFFF;
        } while (table[idx] != 0 && target != table[idx]);
    }
    return table[idx];
}

s32 GfxVfx_Math_0165(void *node_a, void *node_b, void *actor_ptr) {
    VfxFigureNode *fig_a = node_a;
    VfxFigureNode *fig_b = node_b;
    VfxActorNode *actor = actor_ptr;
    VfxFigureNode *root = GfxVfx_Leaf_0167(node_a);
    f32 ref_span = fig_b->ref_pos.y - root->ref_pos.y;
    f32 cur_span = fig_a->ref_pos.y - actor->figure->ref_pos.y;

    if (cur_span <= (ref_span * 0.5f)) {
        return 2;
    }
    if ((ref_span * VFX_HEIGHT_UPPER_SCALE) < cur_span) {
        return 1;
    }
    return 0;
}

void GfxVfx_Step_0166(void *node_ptr) {
    VfxFigureNode *node = node_ptr;

    while (node != NULL) {
        node->flags ^= 0x4000;
        if (node->first_child != NULL) {
            GfxVfx_Step_0166(node->first_child);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void *GfxVfx_Leaf_0167(void *node_ptr) {
    VfxFigureNode *cur = node_ptr;
    VfxFigureNode *parent = cur->parent;

    while (parent != NULL && !(parent->type_flags & 0x1000)) {
        cur = parent;
        parent = parent->parent;
    }
    if (parent != NULL && (parent->type_flags & 0x1000)) {
        return parent;
    }
    return NULL;
}

void GfxVfx_Math_0168(void *pos_ptr, void *actor_ptr) {
    Vec3f *pos = pos_ptr;
    VfxActorNode *actor = actor_ptr;
    VfxFigureNode *fig = actor->figure;
    f32 dx = pos->x - fig->world_pos.x;
    f32 dz = pos->z - fig->world_pos.z;

    Vfx_SdkSqrt((dz * dz) + (dx * dx));
}

void GfxVfx_Step_0169(void *actor_ptr) {
    void *raw_work = &gWorkMem_0460;
    VfxFigurePtrSlot *slot = raw_work;
    VfxFigureNode *work = slot->node;

    GfxVfx_Math_0168(&work->world_pos, actor_ptr);
}

s32 GfxVfx_Math_0170(void *pos_ptr) {
    Vec3f *pos = pos_ptr;
    void *raw_work = &gWorkMem_0460;
    VfxFigurePtrSlot *slot = raw_work;
    VfxFigureNode *work = slot->node;
    f32 dx = work->world_pos.x - pos->x;
    f32 dz = work->world_pos.z - pos->z;

    if (kFloatConst_0270 < Vfx_SdkSqrt((dx * dx) + (dz * dz))) {
        return 1;
    }
    return 0;
}

s32 GfxVfx_Leaf_0171(void *actor_ptr) {
    VfxActorNode *actor = actor_ptr;
    VfxHitboxHolder *holder = actor->hitbox_holder;
    VfxHitboxData *hitbox = holder->target;
    s16 *hp_ptr;
    s16 *dmg_ptr;
    s32 effect_id;
    u16 cur_flags;
    u16 prev_flags;
    VfxPartSubInfo *part_info;

    if (hitbox == NULL) {
        return 0;
    }
    hp_ptr = &hitbox->remaining_hp;
    if ((hitbox->type_flags & 0x3000) == 0x3000) {
        effect_id = hitbox->mode.compact.effect_id;
        cur_flags = hitbox->mode.compact.cur_flags;
        prev_flags = hitbox->mode.compact.prev_flags;
        dmg_ptr = &hitbox->mode.compact.damage;
    } else {
        effect_id = hitbox->mode.full.effect_id;
        cur_flags = hitbox->mode.full.cur_flags;
        prev_flags = hitbox->mode.full.prev_flags;
        dmg_ptr = &hitbox->mode.full.damage;
    }
    part_info = hitbox->part_info;

    if (effect_id != 0 && (prev_flags == cur_flags || *dmg_ptr == 0)) {
        effect_id = 0;
    }
    if (effect_id == 0 && part_info != NULL && !(gWorkMem_0421 & 1) && (cur_flags & 0x500)) {
        effect_id = 0xFF;
        if (cur_flags & 0x100) {
            /* TODO: ASM passes (hitbox, actor, hitbox, 0xFF); game_api.h declares 1 arg. */
            GfxVfx_Step_0051(hitbox);
            part_info->power = (s16)(part_info->power * VFX_POWER_DECAY_FACTOR);
            if ((f64)part_info->power < 100.0) {
                part_info->power = 100;
                if (!(holder->flags & 0x20000000U)) {
                    /* TODO: ASM passes (holder->target, actor); game_api.h declares 1 arg. */
                    GfxVfx_Step_0051(holder->target);
                    *dmg_ptr = part_info->power;
                }
            }
        }
        if ((cur_flags & 0x400) && !(holder->flags & 0x20000000U)) {
            *dmg_ptr = 100;
            if (!(gWorkMem_0421 & 3)) {
                /* TODO: ASM passes (holder->target, actor); game_api.h declares 1 arg. */
                GfxVfx_Step_0051(holder->target);
            }
        }
    }
    if (effect_id != 0) {
        if (effect_id != 0xFF) {
            /* TODO: ASM passes (holder->target, actor); game_api.h declares 1 arg. */
            GfxVfx_Step_0051(holder->target);
        }
        if (*hp_ptr != 0) {
            *hp_ptr -= *dmg_ptr;
            if (*hp_ptr <= 0) {
                *dmg_ptr += *hp_ptr;
                *hp_ptr = 0;
                holder->flags |= 0x80000000U;
            }
        }
    }
    return effect_id;
}

s32 GfxVfx_Math_0172(void *pos_ptr, s16 base_angle, void *actor_ptr) {
    Vec3f *pos = pos_ptr;
    VfxActorNode *actor = actor_ptr;
    VfxHitboxHolder *holder = actor->hitbox_holder;
    VfxHitboxData *hitbox;
    VfxPartSubInfo *part_info;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 yaw_angle;
    s16 rel_angle;
    s32 result;

    if (GfxVfx_Leaf_0171(actor_ptr) == 0) {
        return 0;
    }
    hitbox = holder->target;
    part_info = hitbox->part_info;
    if (part_info == NULL) {
        return 0;
    }

    dx = hitbox->center.x - pos->x;
    dy = hitbox->center.y - pos->y;
    dz = hitbox->center.z - pos->z;
    if (dx != 0.0f || dz != 0.0f) {
        /* TODO: game_api.h types CoreObj_Math_0112 as void instead of s16. */
        CoreObj_Math_0112(-dz, dx);
        yaw_angle = 0;
    } else {
        yaw_angle = 0;
    }
    rel_angle = (s16)(yaw_angle - base_angle);

    result = (dy >= 0.0f) ? 2 : 0;
    result |= 0x80;
    result |= (GfxVfx_Leaf_0179(rel_angle) & 1);
    return result;
}

void GfxVfx_Step_0173(s16 base_angle, void *actor_out_ptr, void *actor_in_ptr) {
    VfxActorNode *actor_out = actor_out_ptr;
    VfxActorNode *actor_in = actor_in_ptr;
    VfxHitboxHolder *holder = actor_in->hitbox_holder;

    actor_out->hit_flags &= 0xBF;
    /* TODO: ASM passes implicit $a0 pos to GfxVfx_Math_0172; omitted in game_api.h prototype. */
    if (GfxVfx_Math_0172(NULL, base_angle, actor_in_ptr) != 0 &&
        holder->target->mode.full.cur_flags == 0x400) {
        actor_out->hit_flags |= 0x40;
    }
}

void GfxVfx_Leaf_0174(s32 normal_val, s32 killed_val, void *actor_ptr) {
    VfxActorNode *actor = actor_ptr;
    VfxHitboxHolder *holder = actor->hitbox_holder;
    s32 chosen = normal_val;

    if (holder->flags & 0x80000000U) {
        chosen = killed_val;
    }
    CoreObj_Leaf_0044(actor->state_a, actor->state_b, (s16)chosen);
}

s32 GfxVfx_Math_0175(void *out_pos_ptr, void *in_pos_ptr, s16 base_angle, f32 step_dist, void *ctx_ptr) {
    Vec3f *out_pos = out_pos_ptr;
    Vec3f *in_pos = in_pos_ptr;
    s16 diff_angle;
    s16 src_quadrant;
    s16 dst_quadrant;
    u16 rot_angle;

    *out_pos = *in_pos;
    diff_angle = (s16)(GfxVfx_Math_0163(in_pos_ptr, ctx_ptr) - base_angle - 0x8000);
    src_quadrant = Angle_QuantizeQuadrant(diff_angle);
    /* TODO: ASM passes src_quadrant in $a0; game_api.h types first param as void *. */
    dst_quadrant = (s16)GfxVfx_Step_0088(NULL, ctx_ptr);
    if (src_quadrant != dst_quadrant) {
        rot_angle = (u16)((base_angle + (dst_quadrant << 14)) & 0xFFFF);
        out_pos->x += (coss(rot_angle) / 32768.0f) * step_dist;
        out_pos->z += -(sins(rot_angle) / 32768.0f) * step_dist;
        return 1;
    }
    return 0;
}

void GfxVfx_Step_0176(void *out_pos_ptr, void *node_ptr, f32 step_dist, void *ctx_ptr) {
    VfxFigureNode *node = node_ptr;
    VfxFigureNode *root = GfxVfx_Leaf_0167(node_ptr);

    GfxVfx_Math_0175(out_pos_ptr, &node->ref_pos, root->yaw, step_dist, ctx_ptr);
}

s16 GfxVfx_Leaf_0177(s16 cur_angle, s16 target_angle, s16 deg_step) {
    s32 diff;
    f32 step_angle;

    if (target_angle == cur_angle) {
        return 0;
    }
    diff = target_angle - cur_angle;
    step_angle = deg_step * VFX_DEG_TO_ANGLE_SCALE;
    if ((diff & 0xFFFF) < 0x8000) {
        if ((s16)(cur_angle + step_angle - target_angle) < 0) {
            return (s16)(f64)step_angle;
        }
        return (s16)diff;
    }
    if ((s16)(cur_angle - step_angle - target_angle) > 0) {
        return (s16)(-(f64)step_angle);
    }
    return (s16)(-(cur_angle - target_angle));
}

s16 GfxVfx_Leaf_0178(void *angle_ptr, s16 delta, s16 min_angle, s16 max_angle) {
    s16 *angle = angle_ptr;
    s16 cur = *angle;
    s16 next = (s16)(cur + delta);
    s32 offset = (next - min_angle) & 0xFFFF;
    s32 span = (max_angle - min_angle) & 0xFFFF;

    if (offset >= 0 && offset <= span) {
        *angle = next;
    } else if ((s16)(cur - 0x8000) >= 0) {
        *angle = min_angle;
    } else {
        *angle = max_angle;
    }
    return *angle;
}

s16 Angle_QuantizeQuadrant(s16 angle) {
    return (s16)(((angle + 0x2000) & 0xFFFF) >> 14);
}

s16 GfxVfx_Leaf_0179(s16 angle) {
    return (s16)(((angle + 0x4000) & 0xFFFF) >> 15);
}

u16 GfxVfx_Leaf_0180(s32 key) {
    void *raw = gStaticData_0262;
    const u16 *table = raw;

    return Vfx_LookupU16Entry(table, key);
}

u16 GfxVfx_Leaf_0181(s32 key) {
    void *raw = gStaticData_0263;
    const u16 *table = raw;

    return Vfx_LookupU16Entry(table, key);
}

u16 GfxVfx_Leaf_0182(s32 key) {
    void *raw = gStaticData_0264;
    const u16 *table = raw;

    return Vfx_LookupU16Entry(table, key);
}

static void Vfx_UpdateSubtreeFlags(VfxFigureNode *node, u16 mask, s32 clear) {
    while (node != NULL && node->type_flags >= 0) {
        if (clear) {
            node->flags &= (u16)(~mask);
        } else {
            node->flags |= mask;
        }
        if (node->first_child != NULL) {
            Vfx_UpdateSubtreeFlags(node->first_child, mask, clear);
        }
        if (node->type_flags & 0x800) {
            break;
        }
        node = node->next_sibling;
    }
}

void GfxVfx_Step_0183(void *node_ptr, s32 mask) {
    Vfx_UpdateSubtreeFlags(node_ptr, (u16)mask, 0);
}

void GfxVfx_Step_0184(void *node_ptr, s32 mask) {
    Vfx_UpdateSubtreeFlags(node_ptr, (u16)mask, 1);
}

void GfxVfx_Leaf_0185(void *node_ptr, s32 phys_addr) {
    VfxFigureNode *node = node_ptr;

    if (node->type_flags & 0x1000) {
        node->phys_addr_hi = (u32)phys_addr;
    } else {
        node->phys_addr_lo = (u32)phys_addr;
    }
    node->type_flags |= 0x200;
    node->flags |= 0x1800;
}

void GfxVfx_Step_0186(void *node_ptr) {
    GfxVfx_Leaf_0185(node_ptr, (s32)osVirtualToPhysical(gStaticData_0265));
}

void GfxVfx_Step_0187(void *node_ptr) {
    GfxVfx_Leaf_0185(node_ptr, (s32)osVirtualToPhysical(gStaticData_0266));
}

void GfxVfx_Leaf_0188(void *node_ptr) {
    VfxFigureNode *node = node_ptr;

    node->type_flags &= 0xFDFF;
    if (!(node->type_flags & 0x1000)) {
        node->flags &= 0xEFFF;
    }
    if (node->type_flags & 0x1000) {
        node->phys_addr_hi = osVirtualToPhysical(gStaticData_0267);
    } else {
        node->phys_addr_lo = osVirtualToPhysical(gStaticData_0267);
    }
    node->alpha = 0xFF;
}

void GfxVfx_Leaf_0189(void *node_ptr) {
    VfxFigureNode *node = node_ptr;

    node->phys_addr_lo = 0;
    node->type_flags &= 0xFDFF;
    node->flags &= 0xEFFF;
}
