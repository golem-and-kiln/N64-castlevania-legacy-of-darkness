/* Stage generator spawner nodes, group proximity checks, and ambient entity placement. */

#include "game_api.h"
#include "world/stage_generator_alpha.h"

s32 WorldGen_Leaf_0027(void *entity_ptr) {
    StageEntityState *entity = entity_ptr;

    entity->status_flags &= 0xFE;
    return 0;
}

s32 WorldGen_Leaf_0028(void *entity_ptr) {
    StageEntityState *entity = entity_ptr;

    if (entity->status_flags & 1) {
        return 1;
    }
    return 0;
}

s32 WorldGen_Step_0029(void *entity_ptr) {
    return WorldGen_Leaf_0028(entity_ptr);
}

void *WorldGen_Step_0030(s32 target_id) {
    StageGenNode *node = CoreObj_Step_0056(0x1B3);

    if (node == NULL) {
        return NULL;
    }
    if (node->placement == NULL) {
        return NULL;
    }
    if (target_id == node->placement->id) {
        return node;
    }

    node = CoreObj_Leaf_0055(0x1B3, node);
    while (node != NULL) {
        if ((node->placement != NULL) && (target_id == node->placement->id)) {
            return node;
        }
        node = CoreObj_Leaf_0055(0x1B3, node);
    }
    return NULL;
}

void WorldGen_Leaf_0031(f32 value) {
    kFloatConst_0270 = value;
}

f32 WorldGen_Leaf_0032(void) {
    return kFloatConst_0270;
}

void *WorldGen_Step_0033(void *parent_ptr, s16 kind_id, void *placement_ptr, void *owner_ptr) {
    void *parent = parent_ptr;
    StagePlacement *placement = placement_ptr;
    StageGenNode *node;

    if (parent == NULL) {
        s16 masked_id = kind_id & 0x7FF;
        u32 parent_addr = 0;

        if ((masked_id >= 0x16) && (masked_id < 0x88)) {
            parent_addr = gWorkMem_0448;
        } else if ((masked_id >= 0x8D) && (masked_id < 0xA3)) {
            parent_addr = gWorkMem_0451;
        } else if ((masked_id >= 0xA9) && (masked_id < 0xFD)) {
            parent_addr = gWorkMem_0455;
        } else if ((masked_id >= 0x102) && (masked_id < 0x106)) {
            parent_addr = gWorkMem_0454;
        } else if ((masked_id >= 0x15E) && (masked_id < 0x184)) {
            parent_addr = gWorkMem_0456;
        } else if ((masked_id >= 0x185) && (masked_id < 0x1AB)) {
            parent_addr = gWorkMem_0457;
        } else if ((masked_id >= 0x1AB) && (masked_id < 0x1B3)) {
            parent_addr = gWorkMem_0452;
        } else if ((masked_id >= 0x1B3) && (masked_id < 0x285)) {
            parent_addr = gWorkMem_0449;
        }
        if (parent_addr != 0) {
            memcpy(&parent, &parent_addr, sizeof(parent_addr));
        }
    }

    node = ObjectNode_CreateChild(parent, (u16)kind_id);
    if (node == NULL) {
        return NULL;
    }

    node->placement = placement;
    if (owner_ptr != NULL) {
        placement->flags |= 0x2000;
        node->owner = owner_ptr;
    }
    placement->flags |= 0x8000;
    placement->flags |= 0x0001;

    if (owner_ptr == NULL) {
        node->callback = WorldGen_Step_0009;
    } else {
        node->callback = WorldGen_Step_0022;
    }
    return node;
}

s32 WorldGen_Step_0034(void *node_ptr, void *ctx_ptr) {
    StageGenNode *node = node_ptr;

    if (node->placement->flags & 0x2000) {
        if (WorldGen_Leaf_0028(node->owner) == 0) {
            return 1;
        }
        return 0;
    }
    if (WorldGen_Leaf_0011(ctx_ptr) != 0) {
        return 1;
    }
    return 0;
}

s32 WorldGen_Leaf_0035(void *node_ptr, void *target_ptr) {
    StageGenNode *node = node_ptr;
    StageActorState *target = target_ptr;
    StagePlacement *placement = node->placement;

    target->pos.x = placement->pos.x;
    target->pos.y = placement->pos.y;
    target->pos.z = placement->pos.z;
    return 0;
}

void *WorldGen_Leaf_0036(void *node_ptr, void *target_ptr) {
    StageGenNode *node = node_ptr;
    StageActorState *target = target_ptr;
    StagePlacement *placement = node->placement;

    target->pos.x = placement->pos.x;
    target->pos.y = placement->pos.y;
    target->pos.z = placement->pos.z;
    target->angle_x = placement->id;
    target->yaw = placement->yaw;
    return NULL;
}

s32 WorldGen_Leaf_0037(void *node_ptr, void *placement_ptr, s32 owner_handle) {
    StageGenNode *node = node_ptr;
    StagePlacement *placement = placement_ptr;

    node->placement = placement;
    node->owner = NULL;
    memcpy(&node->owner, &owner_handle, sizeof(owner_handle));
    placement->flags |= 0x2000;
    return 0;
}

s32 WorldGen_Leaf_0038(void *node_ptr) {
    StageGenNode *node = node_ptr;
    StagePlacement *placement = node->placement;

    node->owner = NULL;
    placement->flags &= 0xDFFF;
    return 0;
}

s32 WorldGen_Leaf_0039(void *node_ptr) {
    StageGenNode *node = node_ptr;
    StagePlacement *placement = node->placement;

    if (placement != NULL) {
        placement->flags |= 0x4000;
    }
    return 0;
}

s32 WorldGen_Leaf_0040(void *node_ptr) {
    StageGenNode *node = node_ptr;
    StagePlacement *placement = node->placement;

    if (placement != NULL) {
        placement->flags |= 0x0800;
    }
    return 0;
}

s32 WorldGen_Step_0041(void *node_ptr) {
    return WorldGen_Leaf_0040(node_ptr);
}

s32 WorldGen_Step_0042(void *node_ptr) {
    return WorldGen_Leaf_0040(node_ptr);
}

void WorldGen_Leaf_0043(s32 unused) {
    (void)unused;
}

void WorldGen_Leaf_0044(s32 unused) {
    (void)unused;
}

void *WorldGen_Leaf_0045(void *node_ptr) {
    StageGenNode *node = node_ptr;
    void *raw_table = &gStaticData_1379;
    const StageStateHandler *handlers = raw_table;
    s16 depth = node->state_depth + 1;
    StageGeneratorAlphaStageStateSlot *slot;

    node->state_depth = depth;
    slot = &node->state_slots[depth];
    slot->counter++;
    handlers[slot->state_id](node);
    node->state_depth--;
    return NULL;
}

s32 WorldGen_Step_0046(void *node_ptr) {
    StageGenNode *node = node_ptr;
    void *raw_tables = &gStaticData_1385;
    StageGroupConfig *const *group_tables = raw_tables;
    u16 config_index = node->placement->config_index & 0xFFF;
    StageGroupConfig *group = &group_tables[gWorkMem_0445][config_index];
    StageStateHandler prev_callback;

    node->active_config = group;
    node->spawn_timer = 0;
    prev_callback = node->callback;
    node->callback = WorldGen_Leaf_0048;
    node->max_active = group->max_active;
    node->saved_callback = prev_callback;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    return 0;
}

s32 WorldGen_Math_0047(void *node_ptr) {
    StageGenNode *node = node_ptr;
    StageActorState *player = NULL;
    StageGroupConfig *group = node->active_config;
    s16 indices[78];
    f32 dist_sq[72];
    s16 remaining;
    u32 count;
    u16 i;

    memcpy(&player, &gWorkMem_0460, sizeof(gWorkMem_0460));

    if (WorldGen_Leaf_0086(node->placement) == 0) {
        return 0;
    }

    node->spawn_timer++;
    if (node->spawn_timer <= group->interval) {
        return 0;
    }

    node->spawn_timer = 0;
    remaining = group->max_active - WorldGen_Leaf_0083(node);
    if (remaining <= 0) {
        return 0;
    }

    count = group->entry_count;
    for (i = 0; i < count; i++) {
        StageSpawnPoint *pt = &group->entries[i];
        f32 dx = (f32)pt->x - player->pos.x;
        f32 dy = (f32)pt->y - player->pos.y;
        f32 dz = (f32)pt->z - player->pos.z;

        indices[i] = (s16)i;
        dist_sq[i] = (dx * dx) + (dy * dy) + (dz * dz);
    }

    if (count > 1) {
        u32 outer_limit = count - 1;
        u32 inner_limit = count - 1;
        u16 outer = 0;

        do {
            u32 j = 0;

            if (inner_limit != 0) {
                do {
                    s16 next_idx = indices[j + 1];
                    s16 cur_idx = indices[j];

                    j++;
                    if (dist_sq[next_idx] < dist_sq[cur_idx]) {
                        indices[j - 1] = next_idx;
                        indices[j] = cur_idx;
                        inner_limit = (group->entry_count - outer) - 1;
                    }
                } while (j < inner_limit);
                outer_limit = group->entry_count - 1;
            }
            outer++;
            inner_limit--;
        } while (outer < outer_limit);
    }

    for (s16 k = 0; k < remaining; k++) {
        s16 idx = indices[k];
        StageSpawnPoint *pt = &group->entries[idx];
        f32 dy = (f32)pt->y - player->pos.y;

        if (((f64)(dy * dy) <= 2500.0) &&
            ((f64)dist_sq[idx] <= 50625.0) &&
            (WorldGen_Math_0078((f32)pt->x, (f32)pt->y, (f32)pt->z) != 0.0f)) {
            if (pt->variant_count == 0) {
                WorldGen_Math_0072(node, pt->arg_a, pt->arg_b, pt->arg_c, pt->arg_d, pt->x, pt->y, pt->z);
            } else {
                u32 variant_idx = (u32)CoreObj_Leaf_0102(pt->variant_count);
                const StageSpawnVariant *variant = &pt->variants[variant_idx];

                WorldGen_Math_0072(node, variant->arg_a, variant->arg_b, variant->arg_c, variant->arg_d, pt->x, pt->y, pt->z);
            }
        }
    }
    return 0;
}

void WorldGen_Leaf_0048(void *node_ptr) {
    StageGenNode *node = node_ptr;

    node->saved_callback(node);
}

void WorldGen_Leaf_0049(s32 unused) {
    (void)unused;
}

void *WorldGen_Leaf_0050(void *node_ptr) {
    StageGenNode *node = node_ptr;
    void *raw_table = &gStaticData_1380;
    const StageStateHandler *handlers = raw_table;
    s16 depth = node->state_depth + 1;
    StageGeneratorAlphaStageStateSlot *slot;

    node->state_depth = depth;
    slot = &node->state_slots[depth];
    slot->counter++;
    handlers[slot->state_id](node);
    node->state_depth--;
    return NULL;
}

s32 WorldGen_Step_0051(void *node_ptr) {
    StageGenNode *node = node_ptr;
    u16 config_index = node->placement->config_index & 0xFFF;
    StageAmbientConfig *cfg;

    if (config_index >= 0x64) {
        cfg = node->custom_config;
    } else {
        void *raw_tables = &gStaticData_1386;
        StageAmbientConfig *const *ambient_tables = raw_tables;

        cfg = &ambient_tables[gWorkMem_0445][config_index];
    }

    node->active_config = cfg;
    node->spawn_timer = 0;
    node->interval = (s16)cfg->interval;
    node->max_active = cfg->max_active;
    node->record_limit = cfg->record_limit;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    return 0;
}

void WorldGen_Math_0052(void *node_ptr) {
    StageGenNode *node = node_ptr;
    StagePlacement *placement = node->placement;
    StageAmbientConfig *cfg = node->active_config;
    StageActorState *player = NULL;
    s32 record_count = 0;
    s32 active_count;
    f32 scale;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 max_dist;
    s32 attempt;
    s16 floor_y;
    f32 cand_x;
    f32 cand_y;
    f32 cand_z;

    memcpy(&player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    if (!(placement->config_index & 0x8000) &&
        (WorldGen_Math_0076(node, placement->pos.x, placement->pos.y, placement->pos.z) != 0)) {
        node->callback(node);
        return;
    }

    if (cfg->condition_flags < 0) {
        s32 cond_id = cfg->condition_flags & 0x3FFFFFFF;
        s32 active = (cond_id != 0) ? CoreObj_Leaf_0106(&gWorkMem_0431, cond_id) : 0;

        if (active == 0) {
            return;
        }
    }

    if (cfg->condition_flags & 0x40000000) {
        s32 cond_id = cfg->condition_flags & 0x3FFFFFFF;
        s32 active = (cond_id != 0) ? CoreObj_Leaf_0106(&gWorkMem_0431, cond_id) : 0;

        if (active != 0) {
            return;
        }
    }

    if (gWorkMem_0496 & 1) {
        return;
    }

    active_count = WorldGen_Leaf_0083(node);
    if (active_count >= node->max_active) {
        return;
    }

    if (placement->kind_flags & 4) {
        if (WorldGen_Leaf_0087(placement, active_count) == 0) {
            return;
        }
    } else if (WorldGen_Leaf_0086(placement) == 0) {
        return;
    }

    node->spawn_timer++;
    if (node->spawn_timer < node->interval) {
        return;
    }
    node->spawn_timer = 0;

    memcpy(&record_count, &gLookupRecordCount, sizeof(record_count));
    if (record_count >= node->record_limit) {
        return;
    }

    scale = WorldGen_Leaf_0085();
    dx = (placement->pos.x * scale) - player->pos.x;
    dy = (placement->pos.y * scale) - player->pos.y;
    dz = (placement->pos.z * scale) - player->pos.z;
    max_dist = (f32)(cfg->max_radius * cfg->max_radius);
    if (max_dist < ((dx * dx) + (dy * dy) + (dz * dz))) {
        return;
    }

    for (attempt = 0; attempt < 16; attempt++) {
        u32 rand_u32 = (u32)CoreObj_Leaf_0102(0x2710);
        f32 rand_f = (f32)rand_u32;
        s32 angle_offset = WorldGen_Leaf_0084((s32)((f64)rand_f * 0.0001 * (f64)cfg->angle_range));
        u16 angle = (u16)(player->yaw + angle_offset);
        f32 y_offset = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 20.0) + (f64)cfg->height_offset);
        Vec3f cand_pos;
        Vec3f ray_start;
        Vec3f ray_end;
        Vec3f ray_dir;
        u32 hit_results[32];

        cand_x = (f32)(((f64)coss(angle) / 32768.0) * (f64)y_offset + (f64)player->pos.x);
        cand_y = player->pos.y + y_offset;
        cand_z = (f32)((f64)player->pos.z - (((f64)sins(angle) / 32768.0) * (f64)y_offset));
        cand_pos.x = cand_x;
        cand_pos.y = cand_y;
        cand_pos.z = cand_z;

        if ((GfxVfx_Math_0097(&cand_pos, 10.0f, 10.0f) != 1) &&
            (WorldGen_Math_0077(cand_x, cand_y, cand_z, &floor_y) != 0)) {
            StageActorState *cur_player = NULL;

            memcpy(&cur_player, &gWorkMem_0460, sizeof(gWorkMem_0460));

            ray_start.x = cand_x;
            ray_start.y = (f32)((f64)floor_y + 10.0);
            ray_start.z = cand_z;
            ray_end.x = cur_player->pos.x;
            ray_end.y = (f32)((f64)cur_player->pos.y + 10.0);
            ray_end.z = cur_player->pos.z;

            Archive_Leaf_0096(&ray_dir, &ray_start, &ray_end);
            GfxRender_Math_0089(&ray_end, &ray_dir, hit_results, 2);

            if (((hit_results[0] & 0x20000000U) == 0) &&
                ((hit_results[1] & 0x20000000U) == 0) &&
                ((hit_results[2] & 0x20000000U) == 0)) {
                break;
            }
        }
    }

    if (attempt < 16) {
        WorldGen_Math_0072(node, cfg->arg_a, cfg->arg_b, cfg->arg_c, cfg->arg_d, (s16)cand_x, floor_y, (s16)cand_z);
    }
}
