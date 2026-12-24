/* Stage loading, spawn setup, proximity checks, and state dispatch helpers. */

#include "game_api.h"
#include "world/stage_generator_gamma.h"

static void WorldGen_DispatchCurrentState(CvlObjectNode *node) {
    void *table_raw = &gStaticData_1389;
    WorldGenStateFn *state_table = table_raw;
    s32 step_idx = node->state_depth * 2;

    node->state_stack[step_idx]++;
    state_table[node->state_stack[step_idx + 1]](node);
}

s32 WorldGen_Leaf_0079(f32 x, f32 y, f32 z, f32 radius) {
    void *actor_raw = &gWorkMem_0460;
    WorldGenActor *const *actor_slot = actor_raw;
    WorldGenActor *actor = *actor_slot;
    f32 dx = x - actor->pos.x;
    f32 dy = y - actor->pos.y;
    f32 dz = z - actor->pos.z;

    if (((dx * dx) + (dy * dy) + (dz * dz)) < (radius * radius)) {
        return 1;
    }
    return 0;
}

void WorldGen_Leaf_0080(void) {
}

void * WorldGen_Leaf_0081(void *pool_base, s32 count) {
    WorldGenSlot32 *slot = pool_base;
    WorldGenSlot32 *end = slot + count;

    while (slot < end) {
        if ((slot->flags & 0x8000U) == 0) {
            slot->flags |= 0x8000U;
            return slot;
        }
        slot++;
    }
    return NULL;
}

void WorldGen_Leaf_0082(void *ctx) {
    (void)ctx;
}

s32 WorldGen_Leaf_0083(void *dst) {
    return InputSave_Leaf_0051(0, dst, 8);
}

s32 WorldGen_Leaf_0084(s32 step) {
    if (step == 0) {
        return 0;
    }
    if ((step & 1) != 0) {
        return (((step + 1) / 2) << 16) / 256;
    }
    return (-(((step + 1) / 2) << 16) / 256) & 0xFFFF;
}

f32 WorldGen_Leaf_0085(void) {
    return 1.0f;
}

s32 WorldGen_Leaf_0086(void *range_ptr) {
    WorldGenTimeRange *range = range_ptr;
    u16 start = range->start;
    u16 end = range->end;
    s16 current;
    s32 in_range = 0;

    if ((start == 0) && (end == 0)) {
        return 1;
    }

    current = gWorkMem_0433;
    if (end >= start) {
        if ((current >= start) && (current < end)) {
            return 1;
        }
        return in_range;
    }

    if (current >= start) {
        return 1;
    }
    if (end >= current) {
        in_range = 1;
    }
    return in_range;
}

s32 WorldGen_Leaf_0087(void *range_ptr, s32 delta) {
    WorldGenTimeRange *range = range_ptr;

    if ((s32)(range->end + delta) >= (s32)(range->start + 1)) {
        return 0;
    }
    return 1;
}

static const s32 kStageDistanceScale[7] = {
    50, 30, 40, 50, 100, 200, 300
};

s32 WorldGen_Math_0088(void *obj_ptr) {
    WorldGenTriggerObj *obj = obj_ptr;
    u32 flag_id = obj->desc->sub->flag_id;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    void *kinds_raw = &gStaticData_1419;
    const u8 *stage_kinds = kinds_raw;
    u8 stage_kind;
    s32 radius;
    f32 dist;

    if (flag_id != 0) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, flag_id) != 0) {
            return 1;
        }
    }

    stage_kind = stage_kinds[gs->stage_overlay_index];
    radius = (stage_kind <= 6U) ? kStageDistanceScale[stage_kind] : 50;

    dist = (f32)(((f64)(f32)radius * 10.0) * 0.75);
    if (WorldGen_Leaf_0091(gs->player_target, obj->actor, dist) == 0) {
        return 1;
    }
    return 0;
}

void WorldGen_Leaf_0089(void *actor_ptr, f32 spread, s32 unused_arg, s32 tex_id, s32 count) {
    WorldGenActor *actor = actor_ptr;
    s32 clamped_extra = 0;
    s32 i;
    f64 spread_d;
    Vec3f spawn_pos;
    Vec3f scale_vec;

    (void)unused_arg;

    if (count >= 0xF) {
        count = 0xF;
        clamped_extra = 1;
    }

    if (count <= 0) {
        return;
    }

    spread_d = spread;
    for (i = 0; i != count; i++) {
        void *sprite;

        spawn_pos.x = (f32)((((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * spread_d) / 2.0) + actor->pos.x);
        spawn_pos.y = (f32)(actor->pos.y + (2.0 * i));
        spawn_pos.z = (f32)((((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * spread_d) / 2.0) + actor->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20800000);
        if (sprite != NULL) {
            u32 rand_bits = (u32)CoreObj_Leaf_0102(0x7FFF);
            f64 rand_d = (f64)rand_bits;
            f32 scale_val = (f32)((((f64)(f32)(rand_d / 65536.0)) * 0.2) + 0.1 + (0.2 * clamped_extra));
            WorldGenSpriteExtra *extra;

            scale_vec.x = scale_val;
            scale_vec.y = scale_val;
            scale_vec.z = scale_val;
            UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
            UiSprite_Step_0144(sprite, tex_id, 0x800);

            extra = UiSprite_Step_0162(sprite);
            if (extra != NULL) {
                extra->timer = kFloatConst_0011;
                UiSprite_Step_0152(sprite, WorldGen_Leaf_0090);
            } else {
                UiSprite_Step_0154(sprite);
            }
        }
    }
}

void WorldGen_Leaf_0090(s32 sprite_id) {
    void *sprite = NULL;
    WorldGenSpriteExtra *extra;
    Vec3f offset;
    Vec3f scale_vec;

    memcpy(&sprite, &sprite_id, sizeof(sprite_id));
    extra = UiSprite_Step_0162(sprite);

    offset.x = 0.0f;
    offset.y = extra->timer;
    offset.z = 0.0f;

    scale_vec.x = kFloatConst_0012;
    scale_vec.y = kFloatConst_0012;
    scale_vec.z = kFloatConst_0012;

    UiSprite_Math_0136(sprite, &offset, 0x4000);
    UiSprite_Math_0138(sprite, &scale_vec, 0x2000);
    extra->timer = (f32)(extra->timer + (-0.0333333333333));
}

s32 WorldGen_Leaf_0091(void *actor_a_ptr, void *actor_b_ptr, f32 max_dist) {
    WorldGenActor *actor_a = actor_a_ptr;
    WorldGenActor *actor_b = actor_b_ptr;
    f32 dx = actor_b->pos.x - actor_a->pos.x;
    f32 dy;
    f32 dz;

    if (dx < 0.0) {
        dx = -dx;
    }
    if (max_dist < dx) {
        return 0;
    }

    dy = actor_b->pos.y - actor_a->pos.y;
    if (dy < 0.0) {
        dy = -dy;
    }
    if (max_dist < dy) {
        return 0;
    }

    dz = actor_b->pos.z - actor_a->pos.z;
    if (dz < 0.0) {
        dz = -dz;
    }
    if (max_dist < dz) {
        return 0;
    }

    return 1;
}

void * WorldGen_Leaf_0092(void *node_ptr) {
    CvlObjectNode *node = node_ptr;

    node->state_depth++;
    WorldGen_DispatchCurrentState(node);
    node->state_depth--;
    return NULL;
}

void * WorldGen_Leaf_0093(void *node_ptr) {
    CvlObjectNode *node = node_ptr;

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    WorldGen_DispatchCurrentState(node);
    return NULL;
}

void * WorldGen_Math_0094(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    void *assets_raw = &gStaticData_1417;
    const WorldGenStageAssetDesc *stage_descs = assets_raw;
    void *extras_raw = &gStaticData_1583;
    const WorldGenStageExtraDesc *extra_descs = extras_raw;
    void *work_raw = &gWorkMem_0309;
    WorldGenWorkState *work = work_raw;
    const WorldGenStageAssetDesc *main_desc = &stage_descs[gs->stage_overlay_index];
    const WorldGenStageExtraDesc *extra_desc;
    s16 alt_stage;
    s32 i;
    s32 raw_size;

    gs->status_flags &= 0xEFFFFFFFU;
    gs->load_complete = 0;
    gs->player_actor = NULL;

    CoreObj_Leaf_0010(work, 0x24);
    gWorkMem_0313 = 0;
    kFloatConst_0001 = 0.0f;

    raw_size = (s32)(main_desc->rom_end - main_desc->rom_start);
    work->total_size = WorldGen_Leaf_0141(raw_size + 0x18);

    alt_stage = gWorkMem_0445;
    for (i = 0; i < 2; i++) {
        u8 dep_idx = stage_descs[alt_stage].extra_indices[i];

        if (dep_idx != 0) {
            s32 dep_size = (s32)(stage_descs[dep_idx].rom_end - stage_descs[dep_idx].rom_start);
            work->total_size += WorldGen_Leaf_0141(dep_size + 0x18);
        }
    }

    extra_desc = &extra_descs[alt_stage];
    if (extra_desc->offset_info != 0) {
        s32 extra_size = (s32)(extra_desc->rom_end - extra_desc->rom_start);
        work->total_size += WorldGen_Leaf_0141(extra_size + 0x18);
    }

    work->heap_ptr = CoreObj_Step_0067(node, 0, work->total_size, 8);
    CoreObj_Leaf_0012(7, work->heap_ptr, work->total_size, 0);

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    WorldGen_DispatchCurrentState(node);
    return NULL;
}

void WorldGen_Step_0095(s32 node_addr) {
    CvlObjectNode *node = NULL;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    void *assets_raw = &gStaticData_1417;
    const WorldGenStageAssetDesc *stage_descs = assets_raw;
    void *extras_raw = &gStaticData_1583;
    const WorldGenStageExtraDesc *extra_descs = extras_raw;
    void *work_raw = &gWorkMem_0309;
    WorldGenWorkState *work = work_raw;
    void *dma_raw = &gWorkMem_0314;
    WorldGenDmaReq *dma_reqs = dma_raw;
    const WorldGenStageAssetDesc *cur_desc = &stage_descs[gs->stage_overlay_index];
    const WorldGenStageExtraDesc *extra_desc;
    void *pi_queue = NULL;
    s32 stage_ids[3];
    s32 dma_count = 0;
    s32 i;

    memcpy(&node, &node_addr, sizeof(node_addr));

    stage_ids[0] = gs->stage_overlay_index;
    stage_ids[1] = cur_desc->extra_indices[0];
    stage_ids[2] = cur_desc->extra_indices[1];

    for (i = 0; i < 3; i++) {
        if ((i == 0) || (stage_ids[i] != 0)) {
            const WorldGenStageAssetDesc *sub_desc = &stage_descs[stage_ids[i]];
            u32 buf;

            gs->active_archive_ids[i] = sub_desc->archive_id;
            buf = CoreObj_Step_0018(7, (s32)(sub_desc->rom_end - sub_desc->rom_start));
            work->stage_bufs[i] = buf;
            dma_reqs[dma_count].archive_id = sub_desc->archive_id;
            dma_reqs[dma_count].dest = buf;
            dma_count++;
            Archive_Step_0035(sub_desc->archive_id);
            gs->archive_ptrs[sub_desc->archive_id] = 0;
        }
    }

    extra_desc = &extra_descs[gs->stage_overlay_index];
    if (extra_desc->offset_info != 0) {
        u32 extra_buf = CoreObj_Step_0018(7, (s32)(extra_desc->rom_end - extra_desc->rom_start));

        gWorkMem_0313 = extra_buf;
        dma_reqs[dma_count].archive_id = extra_desc->archive_id;
        dma_reqs[dma_count].dest = extra_buf;
        dma_count++;
        Archive_Step_0035(extra_desc->archive_id);
        gs->archive_ptrs[extra_desc->archive_id] = 0;
    }

    dma_reqs[dma_count - 1].archive_id |= 0x40000000U;
    memcpy(&pi_queue, &gPiDmaQueue, sizeof(gPiDmaQueue));
    Archive_Step_0046(pi_queue, dma_reqs, 0, &gWorkMem_0477);
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void * WorldGen_Step_0096(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    void *extras_raw = &gStaticData_1583;
    const WorldGenStageExtraDesc *extra_descs = extras_raw;

    if (gs->stage_ready != 0) {
        const WorldGenStageExtraDesc *extra_desc;
        u32 offset_info;

        WorldGen_Step_0122();
        extra_desc = &extra_descs[gs->stage_overlay_index];
        gWorkMem_0337 = 0;
        offset_info = extra_desc->offset_info;
        if (offset_info != 0) {
            u32 base_addr = gs->archive_ptrs[extra_desc->archive_id];
            u32 target_addr = base_addr + (offset_info & 0xFFFFFFU);
            void *target_ptr = NULL;

            memcpy(&target_ptr, &target_addr, sizeof(target_addr));
            gWorkMem_0337 = target_ptr;
            EnemyCore_Step_0064((s32)base_addr, target_ptr);
        }

        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        WorldGen_DispatchCurrentState(node);
    }
    return NULL;
}

void * WorldGen_Leaf_0097(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;

    if ((gs->player_ready != 0) && (gs->player_target != NULL)) {
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        WorldGen_DispatchCurrentState(node);
    }
    return NULL;
}

void * WorldGen_Step_0098(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    s32 target_arg = 0;

    gs->fog_color = 0x999999FFU;
    memcpy(&target_arg, &gs->player_target, sizeof(target_arg));
    WorldGen_Leaf_0131(target_arg);
    WorldGen_Math_0101();

    ObjectNode_CreateChild(gs->root_object, 0x1AC);
    ObjectNode_CreateChild(gs->root_object, 0x1AD);
    ObjectNode_CreateChild(gs->root_object, 0x1B2);
    ObjectNode_CreateChild(gs->root_object, 0x1B1);
    ObjectNode_CreateChild(gs->root_object, 0x1D0);
    ObjectNode_CreateChild(gs->root_object, 0x1AE);

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    WorldGen_DispatchCurrentState(node);
    return NULL;
}

void WorldGen_Leaf_0099(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    void *work_raw = &gWorkMem_0309;
    WorldGenWorkState *work = work_raw;
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;

    if ((work->ready_flag_a != 0) && (work->ready_flag_b != 0)) {
        gs->load_complete = 1;
        gs->status_flags |= 0x10000000U;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void WorldGen_Leaf_0100(s32 unused) {
    (void)unused;
}

s32 WorldGen_Math_0101(void) {
    void *gs_raw = &gGameState;
    WorldGenGameStateView *gs = gs_raw;
    void *spawns_raw = &gStaticData_1420;
    const StageGeneratorGammaWorldGenSpawnEntry *const *spawn_tables = spawns_raw;
    void *cam_raw = &gStaticData_1652;
    u32 *cam_configs = cam_raw;
    const StageGeneratorGammaWorldGenSpawnEntry *spawn = &spawn_tables[gs->stage_overlay_index][gs->spawn_index];
    Vec3f vec;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;

    pos_x = (f32)spawn->pos_x;
    gs->player_actor->pos.x = pos_x;
    gs->spawn_pos_view->pos.x = pos_x;

    pos_y = (f32)spawn->pos_y;
    gs->player_actor->pos.y = pos_y;
    gs->spawn_pos_view->pos.y = pos_y;

    pos_z = (f32)spawn->pos_z;
    gs->player_actor->pos.z = pos_z;
    gs->spawn_pos_view->pos.z = pos_z;

    gs->player_actor->yaw = spawn->yaw;

    vec.x = (f32)spawn->cam_x;
    vec.y = (f32)spawn->cam_y;
    vec.z = (f32)spawn->cam_z;
    PlayerCore_Step_0094(gs->camera_ctx, &vec);

    vec.x = (f32)spawn->look_x;
    vec.y = (f32)spawn->look_y;
    vec.z = (f32)spawn->look_z;
    PlayerCore_Step_0191(gs->player_ctrl, &vec);

    WorldGen_Math_0155();
    PlayerCore_Step_0105(gs->camera_ctx);
    Camera_Math_0007(gs->camera_ctx);
    return Camera_Math_0049(gs->camera_ctx, &cam_configs[gs->stage_overlay_index]);
}

void * WorldGen_Step_0102(void *slots_ptr) {
    WorldGenSlot84 *slots = slots_ptr;
    s32 i;

    for (i = 0; i < 9; i++) {
        slots[i].init_val_28 = 0;
        slots[i].init_val_50 = 0;
        slots[i].init_val_40 = 0;
        slots[i].init_val_4c = 0;
        slots[i].init_val_3c = 0;
        slots[i].init_val_48 = 0;
        slots[i].init_val_38 = 0;
        slots[i].init_val_34 = 0;
        slots[i].init_val_44 = 0;
    }

    void *count_raw = &gWorkMem_0316;
    s16 *entry_count = count_raw;

    CoreObj_Leaf_0010(&gWorkMem_0315, 0x1200);
    *entry_count = 0;
    return NULL;
}

void * WorldGen_Step_0103(void *ctx, s32 slot_kind) {
    void *pool_raw = &gWorkMem_0315;
    WorldGenEntry36 *pool = pool_raw;
    s32 idx;

    if (ctx == NULL) {
        return NULL;
    }
    idx = WorldGen_Leaf_0106(ctx, slot_kind, 1);
    if (idx < 0) {
        return NULL;
    }
    return &pool[idx];
}

void * WorldGen_Step_0104(void *ctx, s32 slot_kind, s32 mode) {
    void *pool_raw = &gWorkMem_0315;
    WorldGenEntry36 *pool = pool_raw;
    s32 idx;

    if (ctx == NULL) {
        return NULL;
    }
    idx = WorldGen_Leaf_0106(ctx, slot_kind, mode);
    if (idx < 0) {
        return NULL;
    }
    return &pool[idx];
}
