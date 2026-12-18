/* Stage spawner state machines, zone visual setup, actor creation, and spatial collision probes. */

#include <string.h>
#include "game_api.h"
#include "world/stage_generator_beta.h"

static void StageGen_DispatchState(void *node, void *raw_table) {
    CvlObjectNode *obj = node;
    StageGenNodeHandler const *handlers = raw_table;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1);
    handlers[obj->state_stack[(depth * 2) + 1]](obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
}

static s32 StageGen_CheckEntryFlags(u32 cond_flags) {
    u32 bit_index = cond_flags & 0x3FFFFFFFU;

    if (cond_flags & 0x80000000U) {
        if ((bit_index == 0U) || (CoreObj_Leaf_0106(&gWorkMem_0431, bit_index) == 0)) {
            return 0;
        }
    }
    if (cond_flags & 0x40000000U) {
        if ((bit_index != 0U) && (CoreObj_Leaf_0106(&gWorkMem_0431, bit_index) != 0)) {
            return 0;
        }
    }
    return 1;
}

static StageGenActorWork *StageGen_InitActorWork(StageGenSpawnedActor *actor, u16 actor_kind,
                                                 u16 param_a, u16 param_b, u16 param_c, s16 x,
                                                 s16 y, s16 z) {
    StageGenActorWork *work = CoreObj_Step_0067(actor, 0, 0x20, 0xF);

    if (work == NULL) {
        actor->callback(actor);
        return NULL;
    }

    work->actor_kind = actor_kind;
    work->param_a = param_a;
    work->param_b = param_b;
    work->param_c = param_c;
    work->pos_x = (f32)x;
    work->pos_y = (f32)y;
    work->pos_z = (f32)z;
    return work;
}

void *WorldGen_Leaf_0053(void *node) {
    StageGen_DispatchState(node, &gStaticData_1381);
    return NULL;
}

s32 WorldGen_Step_0054(void *node) {
    StageGenSpawner *spawner = node;
    StageGenNodeInfo *info = spawner->info;
    void *raw_stage_idx = &gWorkMem_0445;
    const s16 *stage_idx = raw_stage_idx;
    void *raw_groups = &gStaticData_1387;
    const StageGenSpawnGroup *const *stage_groups = raw_groups;
    const StageGenSpawnGroup *group = &stage_groups[*stage_idx][info->entry_id & 0xFFFU];

    spawner->spawn_state.group = group;
    spawner->spawn_state.timer = 0;
    spawner->spawn_state.max_records = group->max_records;
    spawner->spawn_state.reserved_10 = 0;
    spawner->spawn_state.max_active = group->max_active;
    if (!(info->flags & 4U)) {
        info->flags |= 4U;
    }
    WorldGen_Leaf_0039(spawner);
    CoreObj_Leaf_0039(&spawner->state_stack[0], &spawner->state_depth);
    return 0;
}

void *WorldGen_Step_0055(void *node) {
    StageGenSpawner *spawner = node;
    StageGenNodeInfo *info = spawner->info;

    if (!(info->entry_id & 0x8000U) &&
        (WorldGen_Math_0076(spawner, info->pos.x, info->pos.y, info->pos.z) != 0)) {
        spawner->callback(spawner);
        return NULL;
    }

    StageGen_DispatchState(spawner, &gStaticData_1382);
    return NULL;
}

s32 WorldGen_Math_0056(void *node) {
    StageGenSpawner *spawner = node;
    const StageGenSpawnGroup *group = spawner->spawn_state.group;
    StageGenNodeInfo *info = spawner->info;

    if (gWorkMem_0496 & 1U) {
        return 0;
    }
    if (!(info->type_flags & 4U) && (WorldGen_Leaf_0086(info) == 0)) {
        return 0;
    }
    if (WorldGen_Leaf_0079(info->pos.x * 1.0f, info->pos.y * 1.0f, info->pos.z * 1.0f,
                           (f32)group->range) == 0) {
        return 0;
    }
    if ((group->condition_fn != NULL) && (group->condition_fn(group->condition_arg) == 0)) {
        return 0;
    }

    spawner->spawn_state.timer = 0;
    spawner->spawn_state.lifetime = group->initial_lifetime;
    spawner->spawn_state.max_delay = group->initial_delay;
    if (group->entry_count == 1) {
        spawner->spawn_state.entry_index = 0;
    } else {
        spawner->spawn_state.entry_index =
            (u16)(CoreObj_Leaf_0102((u16)(group->entry_count * 10)) % group->entry_count);
    }
    CoreObj_Leaf_0039(&spawner->state_stack[0], &spawner->state_depth);
    return 0;
}

s32 WorldGen_Step_0057(void *node) {
    StageGenSpawner *spawner = node;
    const StageGenSpawnGroup *group = spawner->spawn_state.group;
    StageGenNodeInfo *info = spawner->info;
    const StageGenSpawnEntry *entry;
    void *raw_record_count = &gLookupRecordCount;
    const s32 *record_count_ptr = raw_record_count;
    s32 active_count;

    if (gWorkMem_0496 & 1U) {
        CoreObj_Leaf_0044(&spawner->state_stack[0], &spawner->state_depth, 0);
        return 0;
    }

    spawner->spawn_state.lifetime--;
    if (spawner->spawn_state.lifetime < 0) {
        CoreObj_Leaf_0044(&spawner->state_stack[0], &spawner->state_depth, 0);
        return 0;
    }

    spawner->spawn_state.timer++;
    if (spawner->spawn_state.timer <= spawner->spawn_state.max_delay) {
        return 0;
    }
    spawner->spawn_state.timer = 0;

    if (*record_count_ptr >= spawner->spawn_state.max_records) {
        return 0;
    }

    active_count = WorldGen_Leaf_0083(spawner);
    if (active_count >= spawner->spawn_state.max_active) {
        return 0;
    }

    if (info->type_flags & 4U) {
        if (WorldGen_Leaf_0087(info, active_count) == 0) {
            return 0;
        }
    } else if (WorldGen_Leaf_0086(info) == 0) {
        return 0;
    }

    entry = &group->entries[spawner->spawn_state.entry_index];
    if (StageGen_CheckEntryFlags(entry->condition_flags) == 0) {
        return 0;
    }

    if ((entry->variant_count == 0U) || (entry->variants == NULL)) {
        WorldGen_Math_0072(spawner, entry->actor_kind, entry->param_a, entry->param_b,
                           entry->param_c, entry->x, entry->y, entry->z);
    } else {
        const StageGenSpawnVariant *variant =
            &entry->variants[CoreObj_Leaf_0102(entry->variant_count)];
        WorldGen_Math_0072(spawner, variant->actor_kind, variant->param_a, variant->param_b,
                           variant->param_c, entry->x, entry->y, entry->z);
    }

    if (group->entry_count != 1) {
        u16 prev_idx;
        s32 next_idx;
        do {
            prev_idx = spawner->spawn_state.entry_index;
            next_idx =
                (CoreObj_Leaf_0102((u16)((group->entry_count * 10) - 10)) + prev_idx) %
                group->entry_count;
        } while (next_idx == prev_idx);
        spawner->spawn_state.entry_index = (u16)next_idx;
    }

    return 0;
}

void *WorldGen_Leaf_0058(void *node) {
    StageGen_DispatchState(node, &gStaticData_1383);
    return NULL;
}

void WorldGen_Leaf_0059(void *node) {
    StageGenZone *zone = node;

    if (CoreObj_Step_0067(zone, 0, 0x34, 0) == NULL) {
        zone->callback(zone);
        return;
    }
    CoreObj_Leaf_0039(&zone->state_stack[0], &zone->state_depth);
}

void WorldGen_Math_0060(void *node) {
    StageGenZone *zone = node;
    StageGenZoneState *state = zone->zone_state;
    StageGenNodeInfo *info = zone->info;
    void *raw_descs = &gStaticData_1388;
    const StageGenZoneDesc *const *stage_descs = raw_descs;
    const StageGenZoneDesc *desc = &stage_descs[gGameState.stage_overlay_index][info->entry_id];
    void *raw_fig_parent = &gWorkMem_0319;
    void *const *fig_parent_slot = raw_fig_parent;
    void *raw_visuals = &gStaticData_1378;
    const StageGenZoneVisual *visuals = raw_visuals;
    const StageGenZoneVisual *visual;
    StageGenFigure *fig;
    StageGenVfxGroup *vfx;
    u16 fig_flags;
    u16 vfx_flags;
    s32 idx;

    state->zone_desc = desc;
    info->flags |= 4U;

    fig = CoreObj_Math_0131(1, *fig_parent_slot);
    zone->figure = fig;
    if (fig == NULL) {
        zone->callback(zone);
        return;
    }

    WorldGen_Leaf_0036(zone, fig);
    visual = &visuals[desc->visual_index];
    fig->model_param = visual->model_param;
    fig->phys_addr = osVirtualToPhysical(&gStaticData_1414);
    fig_flags = (u16)(fig->flags | 0x900U);
    fig->flags = fig_flags;
    fig->model_asset = visual->model_asset;
    if (visual->flags & 1U) {
        fig->flags = (u16)(fig_flags | 0x40U);
    } else {
        fig->palette_index = (s16)desc->palette_index;
    }

    memcpy(fig->primary_rgba, &gGameState.state_field_2B0C, sizeof(fig->primary_rgba));
    fig->primary_rgba[3] = 0xFF;
    memcpy(fig->secondary_rgba, &gGameState.state_field_007C, sizeof(fig->secondary_rgba));

    zone->kind_id |= 0x1000U;
    fig->bounds = WorldGen_Step_0104(fig->model_asset, fig->model_param, 1);
    zone->bounds = fig->bounds;
    WorldGen_Step_0123(zone);

    vfx = GfxVfx_Step_0008(fig);
    if ((vfx == NULL) && (state == NULL)) {
        zone->callback(zone);
        return;
    }

    state->saved_callback = zone->callback;
    zone->callback = WorldGen_Step_0067;
    state->vfx = vfx;

    vfx_flags = (u16)(vfx->mode_flags & 0xF9FFU);
    vfx->mode_flags = vfx_flags;
    vfx_flags |= 0x200U;
    vfx->mode_flags = vfx_flags;
    vfx_flags &= 0xFFFCU;
    vfx->mode_flags = vfx_flags;
    vfx->mode_0D = 1;
    vfx->mode_flags = (u16)(vfx_flags | 3U);
    vfx->active_04 = 1;
    vfx->duration_08 = 0x3E8;

    for (idx = 0; idx < visual->sub_count; idx++) {
        const StageGenZoneSubVisual *sub = &visual->subs[idx];
        StageGenVfxPart *part = GfxVfx_Step_0010(fig, 1);
        if (part == NULL) {
            zone->callback(zone);
            return;
        }
        GfxVfx_Leaf_0014(vfx, part, 2);
        part->rot_x = sub->rot_x;
        part->rot_y = sub->rot_y;
        part->rot_z = sub->rot_z;
        part->offset_x = sub->offset_x;
        part->offset_y = sub->offset_y;
        part->offset_z = sub->offset_z;
        part->half_width = sub->half_width;
        part->half_length = sub->half_length;
    }

    state->vfx_timer = 3;
    WorldGen_Leaf_0039(zone);
    CoreObj_Leaf_0039(&zone->state_stack[0], &zone->state_depth);
}

void *WorldGen_Step_0061(void *node) {
    StageGenZone *zone = node;
    StageGenFigure *fig = zone->figure;
    void *raw_table = &gStaticData_1384;
    StageGenAttachHandler const *handlers = raw_table;
    s16 depth;

    if (WorldGen_Step_0034(&fig->transform_x, fig) != 0) {
        zone->callback(zone);
        return NULL;
    }

    memcpy(fig->primary_rgba, &gGameState.state_field_2B0C, sizeof(fig->primary_rgba));
    memcpy(fig->secondary_rgba, &gGameState.state_field_007C, sizeof(fig->secondary_rgba));

    depth = (s16)(zone->state_depth + 1);
    zone->state_depth = depth;
    zone->state_stack[depth * 2] = (u8)(zone->state_stack[depth * 2] + 1);
    handlers[zone->state_stack[(depth * 2) + 1]](zone, &gGameState, fig);
    zone->state_depth = (s16)(zone->state_depth - 1);
    return NULL;
}

void WorldGen_Step_0062(void *node) {
    StageGenZone *zone = node;
    StageGenZoneState *state = zone->zone_state;
    StageGenVfxGroup *vfx = state->vfx;

    if (WorldGen_Math_0088(vfx) != 0) {
        state->saved_vfx_flags = vfx->flags;
        vfx->flags = (s16)(vfx->flags & 0xF5FF);
        CoreObj_Leaf_0044(&zone->state_stack[0], &zone->state_depth, 4);
        return;
    }

    if (vfx->active_flag != 0) {
        GfxVfx_Step_0051(vfx);
        state->vfx_timer = (s16)(state->vfx_timer - 1);
        if (state->vfx_timer <= 0) {
            CoreObj_Leaf_0039(&zone->state_stack[0], &zone->state_depth);
        }
    }
}

void WorldGen_Math_0063(void *node) {
    StageGenZone *zone = node;
    StageGenFigure *fig = zone->figure;
    StageGenZoneState *state = zone->zone_state;
    StageGenAreaBounds *bounds = zone->bounds;
    const StageGenZoneDesc *desc = state->zone_desc;
    StageGenVfxGroup *vfx = state->vfx;
    void *raw_visuals = &gStaticData_1378;
    const StageGenZoneVisual *visuals = raw_visuals;
    const StageGenZoneVisual *visual = &visuals[desc->visual_index];
    f32 span_x;
    f32 span_z;
    s32 span_x_bits = 0;
    s32 area_count;
    s32 idx;

    if (desc->completion_flag != 0U) {
        Bitset_SetBit(&gWorkMem_0431, desc->completion_flag);
    }

    Archive_Math_0176(visual->archive_id, &fig->transform_x);
    state->fade_level = 0xFFFF;
    vfx->flags = (s16)(vfx->flags & 0xFDFF);

    span_x = (f32)(bounds->max_x - bounds->min_x);
    span_z = (f32)(2.0 * (f64)bounds->half_z);
    memcpy(&span_x_bits, &span_x, sizeof(span_x_bits));
    area_count = (s32)((f64)(span_z * span_x) * 0.03125);
    WorldGen_Leaf_0089(fig, span_z, span_x_bits, visual->effect_param, area_count);

    state->spawn_count = desc->entry_count;
    WorldGen_Leaf_0125(zone);

    for (idx = 0; idx < desc->entry_count; idx++) {
        const StageGenSpawnEntry *entry = &desc->entries[idx];

        if (StageGen_CheckEntryFlags(entry->condition_flags) == 0) {
            return;
        }

        WorldGen_Math_0073(zone, entry->actor_kind, entry->param_a, entry->param_b, entry->param_c,
                           entry->x, entry->y, entry->z);
    }

    fig->phys_addr = osVirtualToPhysical(&gStaticData_1415);
    CoreObj_Leaf_0039(&zone->state_stack[0], &zone->state_depth);
}

void WorldGen_Leaf_0064(void *node) {
    StageGenZone *zone = node;
    StageGenZoneState *state = zone->zone_state;
    StageGenFigure *fig = zone->figure;
    s32 next_fade;

    if (state->fade_level == 0) {
        fig->type_id |= 0x8000U;
        CoreObj_Leaf_0039(&zone->state_stack[0], &zone->state_depth);
        return;
    }

    fig->fade_height = (f32)((f64)fig->fade_height - 0.0111111111111);
    fig->primary_rgba[3] = (u8)(state->fade_level >> 8);
    next_fade = state->fade_level - 0x888;
    state->fade_level = next_fade;
    if (next_fade < 0) {
        state->fade_level = 0;
    }
}

void WorldGen_Leaf_0065(s32 unused) {
    (void)unused;
}

void WorldGen_Step_0066(void *node) {
    StageGenZone *zone = node;
    StageGenZoneState *state = zone->zone_state;
    StageGenVfxGroup *vfx = state->vfx;

    if (WorldGen_Math_0088(zone) == 0) {
        vfx->flags = (s16)state->saved_vfx_flags;
        CoreObj_Leaf_0044(&zone->state_stack[0], &zone->state_depth, 0);
    }
}

void WorldGen_Step_0067(void *node) {
    StageGenZone *zone = node;
    StageGenZoneState *state = zone->zone_state;

    WorldGen_Leaf_0125(zone);
    if (state->vfx != NULL) {
        Flags_SetHighBit16(state->vfx);
    }
    state->saved_callback(zone);
}

s32 WorldGen_Math_0068(void *node, void *bounds_ptr) {
    StageGenSpawner *spawner = node;
    StageGenBoxBounds *box = bounds_ptr;
    StageGenNodeInfo *info = spawner->info;
    void *raw_player = &gWorkMem_0460;
    const StageGenPlayer *const *player_slot = raw_player;
    const StageGenPlayer *player = *player_slot;
    f32 scale = WorldGen_Leaf_0085();
    f32 dx = player->pos_x - (info->pos.x * scale);
    f32 dy = player->pos_y - (info->pos.y * scale);
    f32 dz = player->pos_z - (info->pos.z * scale);
    s32 angle = (0xFFFF - box->yaw) & 0xFFFF;
    f32 sin_val = (f32)((f64)sins(angle) / 32768.0);
    f32 cos_val = (f32)((f64)coss(angle) / 32768.0);
    f32 local_x;
    f32 local_z;

    if ((dy < -box->half_y) || (box->half_y < dy)) {
        return -1;
    }

    local_x = (dx * cos_val) + (dz * sin_val);
    if ((local_x < -box->half_x) || (box->half_x < local_x)) {
        return -1;
    }

    local_z = (-dx * sin_val) + (dz * cos_val);
    if ((local_z < -box->half_z) || (box->half_z < local_z)) {
        return -1;
    }

    return ((f64)local_x < 0.0) ? 1 : 0;
}

s32 WorldGen_Leaf_0069(s32 unused) {
    void *raw_flags = &gWorkMem_0461;
    const u32 *const *flags_ptr = raw_flags;

    (void)unused;
    return (s32)(**flags_ptr & 8U);
}

s32 WorldGen_Leaf_0070(s32 unused) {
    void *raw_flags = &gWorkMem_0461;
    const u32 *const *flags_ptr = raw_flags;

    (void)unused;
    return (s32)(**flags_ptr & 0x200000U);
}

void WorldGen_Leaf_0071(void) {
}

void WorldGen_Math_0072(void *node, u16 actor_kind, u16 param_a, u16 param_b, u16 param_c,
                        s16 x, s16 y, s16 z) {
    StageGenSpawner *spawner = node;
    StageGenNodeInfo *info = spawner->info;
    void *raw_parent = &gWorkMem_0455;
    void *const *parent_slot = raw_parent;
    StageGenSpawnedActor *actor = ObjectNode_CreateChild(*parent_slot, actor_kind);
    StageGenActorWork *work;

    if (actor == NULL) {
        return;
    }

    work = StageGen_InitActorWork(actor, actor_kind, param_a, param_b, param_c, x, y, z);
    if (work == NULL) {
        return;
    }

    if (spawner->extra_param != 0) {
        work->flags |= 0x2000U;
        actor->extra_param = spawner->extra_param;
    }

    if (info->type_flags & 4U) {
        InputSave_Leaf_0051(actor, spawner, 0);
        return;
    }
    InputSave_Leaf_0051(actor, spawner, 4);
}

void WorldGen_Math_0073(void *node, u16 actor_kind, u16 param_a, u16 param_b, u16 param_c,
                        s16 x, s16 y, s16 z) {
    u16 masked_id = actor_kind & 0x7FFU;
    StageGenSpawnedActor *actor = NULL;

    (void)node;
    if ((masked_id >= 0xA9U) && (masked_id < 0xFDU)) {
        void *raw_parent_a = &gWorkMem_0455;
        void *const *parent_a_slot = raw_parent_a;
        actor = ObjectNode_CreateChild(*parent_a_slot, actor_kind);
    }
    if ((actor_kind == 0x1D9U) || (actor_kind == 0x1DAU)) {
        void *raw_parent_b = &gWorkMem_0448;
        void *const *parent_b_slot = raw_parent_b;
        actor = ObjectNode_CreateChild(*parent_b_slot, actor_kind);
    }

    if (actor != NULL) {
        (void)StageGen_InitActorWork(actor, actor_kind, param_a, param_b, param_c, x, y, z);
    }
}

void WorldGen_Leaf_0074(void) {
}

void WorldGen_Step_0075(void *node) {
    StageGenSpawnedActor *actor = node;

    actor->parent->spawn_state.timer = 0;
    WorldGen_Leaf_0082(actor->info);
    CoreObj_Step_0075(actor);
}

s32 WorldGen_Math_0076(void *node, f32 x, f32 y, f32 z) {
    Vec3f pos;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    if ((WorldGen_Step_0034(node, &pos) != 0) && (WorldGen_Leaf_0083(node) == 0)) {
        return 1;
    }
    return 0;
}

s32 WorldGen_Math_0077(f32 x, f32 y, f32 z, void *out_ptr) {
    Vec3f pos;
    StageGenFloorProbeResult probe;
    void *raw_player = &gWorkMem_0460;
    const StageGenPlayer *const *player_slot = raw_player;
    const StageGenPlayer *player = *player_slot;
    f32 hit_y;
    f64 player_y;
    s16 *out_y = out_ptr;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    GfxRender_Math_0090(&pos, &probe);
    if ((probe.flags >> 30) != 0U) {
        return 0;
    }
    if ((probe.flags & 0xC00000U) == 0U) {
        return 0;
    }

    hit_y = (probe.flags & 0x8000U) ? probe.primary_y : probe.secondary_y;
    player_y = (f64)player->pos_y;
    if (((player_y + 15.0) < (f64)hit_y) || ((f64)hit_y < (player_y - 15.0))) {
        return 0;
    }

    *out_y = (s16)(s32)hit_y;
    return 1;
}

f32 WorldGen_Math_0078(f32 x, f32 y, f32 z) {
    Vec3f pos;
    StageGenWaterProbeResult probe;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    if ((s16)GfxVfx_Math_0001(&pos, &probe) < 0) {
        return 0.0f;
    }
    if ((probe.hit_b == 0) && (probe.hit_a == 0)) {
        return 0.0f;
    }
    return 1.0f;
}
