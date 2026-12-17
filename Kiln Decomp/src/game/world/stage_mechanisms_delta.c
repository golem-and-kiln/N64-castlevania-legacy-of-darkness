/* Breakable stage mechanisms, item drop spawning, and time-of-day sky/flash controllers. */

#include <string.h>
#include "game_api.h"
#include "world/stage_mechanisms_delta.h"

static s16 WorldMech_ReadStageIndex(void) {
    void *raw_stage = &gWorkMem_0445;
    const s16 *stage_ptr = raw_stage;

    return *stage_ptr;
}

static const WorldMechBreakTableEntry *WorldMech_GetBreakEntry(s16 stage_id, u16 entry_id) {
    void *raw_tables = gStaticData_1547;
    const WorldMechPtrSlot *stage_tables = raw_tables;
    const WorldMechBreakTableEntry *entries = stage_tables[stage_id].ptr;

    return &entries[entry_id];
}

static s32 WorldMech_ComputeDayTicks(void) {
    s32 half_day_flag = ((gGameState.state_field_285C * 7) + gGameState.state_field_285E + 1) & 1;

    return ((half_day_flag * 0x278D00) +
            (gGameState.state_field_2860 * 0x1A5E0) +
            (gGameState.state_field_2862 * 0x708) +
            (gGameState.state_field_2864 * 0x1E)) / 100;
}

static void WorldMech_DispatchStateTable(WorldMechObject *mech, const void *table_raw) {
    const WorldMechVoidFn *handlers = table_raw;
    s16 depth = (s16)(mech->state_depth + 1);

    mech->state_depth = depth;
    mech->state_stack[depth].substate += 1;
    handlers[mech->state_stack[depth].handler_id](mech);
    mech->state_depth -= 1;
}

static s32 WorldMech_CheckStageFlag(u32 mask_bits) {
    return WorldGen_Leaf_0134((s32)mask_bits);
}

static s32 WorldMech_CheckSkyFadeReset(WorldMechObject *mech) {
    if (WorldMech_CheckStageFlag(0x20000U) != 0) {
        WorldGen_Leaf_0135(0x20000);
        mech->fade_value = 0xBFFF;
        return 1;
    }
    return 0;
}

void WorldMech_Math_0093(void *node) {
    WorldMechObject *mech = node;
    WorldMechBreakWork *work = mech->work.brk;
    WorldMechDropData *spawn = mech->spawn;
    WorldMechFigure *fig = mech->fig;
    WorldMechBounds *bounds = mech->aux_68.bounds;
    WorldMechTarget *target = work->target;
    const WorldMechBreakTableEntry *entry;
    const WorldMechBreakPreset *presets;
    const WorldMechBreakPreset *preset;
    void *raw_presets = gStaticData_1546;
    f32 spread_x;
    f32 scale_y;
    s32 drop_count;
    s32 is_type3;
    s32 idx;

    if (WorldMech_Math_0098(mech) != 0) {
        work->saved_flags = target->flags;
        target->flags &= 0xF5FFU;
        CoreObj_Leaf_0044(mech->state_stack, &mech->state_depth, 4);
        return;
    }

    if (target->active == 0) {
        return;
    }

    GfxVfx_Step_0051(target);
    work->delay_timer -= 1;
    if (work->delay_timer > 0) {
        return;
    }

    entry = WorldMech_GetBreakEntry(WorldMech_ReadStageIndex(), spawn->entry_id);
    presets = raw_presets;
    preset = &presets[entry->kind - 1];

    Bitset_SetBit(gWorkMem_0431, entry->bit_index);
    Archive_Math_0176(preset->archive_id, &fig->pos);
    work->fade_alpha = 0xFFFF;
    target->flags &= 0xF5FFU;

    spread_x = (f32)(bounds->max_x - bounds->min_x);
    scale_y = (f32)(2.0 * (f64)bounds->half_depth);
    drop_count = (s32)((f64)(scale_y * spread_x) * 0.03125);
    WorldMech_Leaf_0100(fig, scale_y, spread_x, preset->effect_param, drop_count);

    fig->dlist_phys = osVirtualToPhysical(preset->dlist);

    if (entry->count != 0) {
        is_type3 = (entry->kind == 3) ? 1 : 0;
        for (idx = 0; idx < (s32)entry->count; idx++) {
            Vec3f spawn_pos;
            s32 rand_x = CoreObj_Leaf_0102(0x4E20) & 0xFFFF;
            s32 rand_z;
            s32 dir_offset = (is_type3 * (s32)preset->spread) / 2;
            f32 cos_y = (f32)coss(fig->rot_y) / 32768.0f;
            f32 sin_y;

            spawn_pos.x = (cos_y * (f32)dir_offset) +
                          (f32)((f64)fig->pos.x + ((((f64)(rand_x - 0x2710) * 0.0001) * (f64)preset->spread) / 2.0));
            spawn_pos.y = fig->pos.y;

            rand_z = CoreObj_Leaf_0102(0x4E20) & 0xFFFF;
            sin_y = (f32)sins(fig->rot_y) / 32768.0f;
            spawn_pos.z = (f32)((f64)fig->pos.z + ((((f64)(rand_z - 0x2710) * 0.0001) * (f64)preset->spread) / 2.0)) -
                          (sin_y * (f32)dir_offset);

            work->drop_slots[idx].obj_handle = WorldMech_Math_0103(mech, &spawn_pos, entry->item_ids[idx], 0x4001U, 0);
            work->drop_slots[idx].pos_y_a = fig->pos.y;
            work->drop_slots[idx].pos_y_b = fig->pos.y;
        }
    }

    CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
}

void WorldMech_Leaf_0094(void *node) {
    WorldMechObject *mech = node;
    WorldMechBreakWork *work = mech->work.brk;
    WorldMechFigure *fig = mech->fig;

    if (work->fade_alpha == 0) {
        fig->type_id |= CVL_FLAG_HIGH_BIT16;
        mech->callback(mech);
        return;
    }

    work->fall_speed = (f32)((f64)work->fall_speed + 0.0111111111111);
    fig->pos.y -= work->fall_speed;
    fig->color.chan.a = (u8)(work->fade_alpha >> 8);
    work->fade_alpha -= 0x888;
    if (work->fade_alpha < 0) {
        work->fade_alpha = 0;
    }
}

void WorldMech_Leaf_0095(s32 unused) {
    (void)unused;
}

void WorldMech_Step_0096(void *node) {
    WorldMechObject *mech = node;
    WorldMechBreakWork *work = mech->work.brk;
    WorldMechTarget *target = work->target;

    if (WorldMech_Math_0098(mech) == 0) {
        target->flags = work->saved_flags;
        CoreObj_Leaf_0044(mech->state_stack, &mech->state_depth, 1);
    }
}

void WorldMech_Step_0097(void *node) {
    WorldMechObject *mech = node;
    WorldMechBreakWork *work = mech->work.brk;
    WorldMechDropData *spawn = mech->spawn;
    WorldMechTarget *target = work->target;

    if (target != NULL) {
        Flags_SetHighBit16(target);
    }

    if (work->sprite != NULL) {
        UiSprite_Step_0154(work->sprite);
        work->sprite = NULL;
    }

    if ((mech->kind_id & 0x7FFU) == 0x1DAU) {
        const WorldMechBreakTableEntry *entry = WorldMech_GetBreakEntry(WorldMech_ReadStageIndex(), spawn->entry_id);

        if (entry->kind != 0) {
            WorldGen_Leaf_0125(mech);
        }
    }

    work->on_destroy(mech);
}

s32 WorldMech_Math_0098(void *node) {
    static const s32 kStageRangeTable[7] = { 50, 30, 40, 50, 100, 200, 300 };
    WorldMechObject *mech = node;
    u8 range_idx = gStaticData_1419[gGameState.stage_overlay_index];
    s32 base_range = (range_idx <= 6U) ? kStageRangeTable[range_idx] : 50;
    f32 max_dist = (f32)(((f64)(f32)base_range * 10.0) * 0.75);

    return WorldMech_Leaf_0099(gGameState.state_field_2960, mech->fig, max_dist) == 0;
}

s32 WorldMech_Leaf_0099(void *player_fig_ptr, void *target_fig_ptr, f32 max_dist) {
    const WorldMechFigure *player_fig = player_fig_ptr;
    const WorldMechFigure *target_fig = target_fig_ptr;
    f32 delta;

    delta = target_fig->pos.x - player_fig->pos.x;
    if (delta < 0.0f) {
        delta = -delta;
    }
    if (max_dist < delta) {
        return 0;
    }

    delta = target_fig->pos.y - player_fig->pos.y;
    if (delta < 0.0f) {
        delta = -delta;
    }
    if (max_dist < delta) {
        return 0;
    }

    delta = target_fig->pos.z - player_fig->pos.z;
    if (delta < 0.0f) {
        delta = -delta;
    }
    if (max_dist < delta) {
        return 0;
    }

    return 1;
}

void WorldMech_Leaf_0100(void *fig_ptr, f32 spread, f32 height, s32 color, s32 count) {
    const WorldMechFigure *fig = fig_ptr;
    s32 i;

    (void)height;

    for (i = 0; i < count; i++) {
        Vec3f pos;
        Vec3f scale;
        void *sprite;
        s32 rand_x = CoreObj_Leaf_0102(0x4E20);
        s32 rand_z;

        pos.x = (f32)(((((f64)(rand_x - 0x2710) * 0.0001) * (f64)spread) / 2.0) + (f64)fig->pos.x);
        pos.y = (f32)((f64)fig->pos.y + (2.0 * (f64)i));

        rand_z = CoreObj_Leaf_0102(0x4E20);
        pos.z = (f32)(((((f64)(rand_z - 0x2710) * 0.0001) * (f64)spread) / 2.0) + (f64)fig->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20800000);
        if (sprite != NULL) {
            s32 rand_scale = CoreObj_Leaf_0102(0x7FFF);
            f64 rand_norm = (f64)rand_scale;
            f32 scale_val;
            WorldMechSpriteAux *aux;

            if (rand_scale < 0) {
                rand_norm += 4294967296.0;
            }
            scale_val = (f32)(((f64)(f32)(rand_norm / 65536.0) * 0.2) + 0.1);
            scale.x = scale_val;
            scale.y = scale_val;
            scale.z = scale_val;

            UiSprite_Math_0138(sprite, &scale, 0x8000U);
            UiSprite_Step_0144(sprite, color, 0x800U);
            aux = UiSprite_Step_0162(sprite);
            if (aux != NULL) {
                void *cb_ptr = NULL;
                WorldMechVoidFn cb_fn = WorldMech_Leaf_0101;

                memcpy(&cb_ptr, &cb_fn, sizeof(cb_fn));
                aux->alpha_step = kFloatConst_0075;
                UiSprite_Step_0140(sprite, 0x20U, 0x40U);
                UiSprite_Step_0152(sprite, cb_ptr);
            } else {
                UiSprite_Step_0154(sprite);
            }
        }
    }
}

void WorldMech_Leaf_0101(void *sprite) {
    WorldMechSpriteAux *aux = UiSprite_Step_0162(sprite);
    Vec3f offset;
    Vec3f scale;

    offset.x = 0.0f;
    offset.y = aux->alpha_step;
    offset.z = 0.0f;

    scale.x = kFloatConst_0076;
    scale.y = kFloatConst_0076;
    scale.z = kFloatConst_0076;

    UiSprite_Math_0136(sprite, &offset, 0x4000U);
    UiSprite_Math_0138(sprite, &scale, 0x2000U);
    aux->alpha_step = (f32)((f64)aux->alpha_step + (-0.0333333333333));
}

void WorldMech_Leaf_0102(void) {
    Vec3f scale;

    scale.x = kFloatConst_0077;
    scale.y = kFloatConst_0077;
    scale.z = kFloatConst_0077;
    UiSprite_Math_0138(NULL, &scale, 0x2000U);
}

s32 WorldMech_Math_0103(void *parent_ptr, void *pos_ptr, u16 item_id, u16 drop_flags, s32 drop_mode) {
    WorldMechObject *parent = parent_ptr;
    const Vec3f *pos = pos_ptr;
    void *pool_root = NULL;
    WorldMechObject *child;
    WorldMechDropData *drop_data;
    WorldMechRayResult hit;
    f32 ground_y;
    s32 ret = 0;

    memcpy(&pool_root, &gWorkMem_0448, sizeof(gWorkMem_0448));
    child = ObjectNode_CreateChild(pool_root, 0x27);
    if (child == NULL) {
        return 0;
    }

    drop_data = CoreObj_Step_0067(child, 0, 0x20U, 0xF);
    if (drop_data == NULL) {
        child->callback(child);
        return 0;
    }

    drop_data->entry_id = item_id;
    drop_data->pos.x = pos->x;
    drop_data->pos.y = pos->y;
    drop_data->pos.z = pos->z;
    drop_data->drop_mode = (s16)drop_mode;
    drop_data->flags = 0;
    drop_data->flags = CVL_FLAG_HIGH_BIT16;
    drop_data->drop_flags = drop_flags;

    child->spawn = drop_data;
    child->aux_68.ground_y = pos->y;

    ground_y = pos->y;
    if ((s16)GfxVfx_Math_0001(pos_ptr, &hit) >= 0) {
        if ((hit.has_floor != 0) && (hit.floor_y < ground_y)) {
            ground_y = hit.floor_y;
        }
        if ((hit.has_ceil != 0) && (hit.ceil_y < pos->y) && (ground_y < hit.ceil_y)) {
            ground_y = hit.ceil_y;
        }
    }

    child->work.floor_y = (f32)((f64)ground_y + 0.25);
    if ((parent->spawn->flags & 0x2000U) != 0) {
        child->owner_tag = parent->owner_tag;
        drop_data->flags |= 0x2000U;
    }

    memcpy(&ret, &child, sizeof(ret));
    return ret;
}

void WorldMech_Leaf_0104(void *node) {
    WorldMech_DispatchStateTable(node, gStaticData_1557);
}

void WorldMech_Leaf_0105(void *node) {
    WorldMechObject *mech = node;

    if (CoreObj_Step_0067(mech, 0, 0x1CU, 0) == NULL) {
        mech->callback(mech);
        return;
    }
    CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
}

s32 WorldMech_Step_0106(void *node) {
    WorldMechObject *mech = node;
    WorldMechTimeWork *work = mech->work.time;
    void *raw_319 = gWorkMem_0319;
    const WorldMechPtrSlot *slot_319 = raw_319;
    void *raw_1554 = gStaticData_1554;
    const u32 *table_1554 = raw_1554;
    WorldMechFigure *fig = CoreObj_Math_0131(0x10, slot_319->ptr);
    s32 day_ticks;

    mech->fig = fig;
    fig->palette_param = gGameState.state_field_2B14;
    fig->flags |= 0x900U;
    fig->type_id |= CVL_FLAG_HIGH_BIT16;
    fig->color.rgba = 0xF8F8FFFFU;
    fig->model_data = table_1554[gGameState.stage_overlay_index];

    work->flash_counter = 0;
    work->enabled = 1;

    day_ticks = WorldMech_ComputeDayTicks();
    if (day_ticks < 0x14BE) {
        gGameState.state_field_2B34 = 2;
    } else if (day_ticks < 0x4B96) {
        gGameState.state_field_2B34 = 0;
    } else if (day_ticks < 0x79FE) {
        gGameState.state_field_2B34 = 1;
    } else if (day_ticks < 0xB0D6) {
        gGameState.state_field_2B34 = 0;
    } else {
        gGameState.state_field_2B34 = 2;
    }

    WorldGen_Leaf_0185(3U, 0x20202000U);
    WorldGen_Leaf_0036(mech, fig);
    CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
    return WorldGen_Leaf_0039(mech);
}

void WorldMech_Leaf_0107(void *node) {
    WorldMechObject *mech = node;
    WorldMechTimeWork *work = mech->work.time;

    work->day_ticks = WorldMech_ComputeDayTicks();
    WorldMech_DispatchStateTable(mech, gStaticData_1558);
}

void WorldMech_Leaf_0108(void *node) {
    WorldMechObject *mech = node;
    WorldMechTimeWork *work = mech->work.time;

    if ((gWorkMem_0480 == 2U) &&
        ((work->day_ticks < 0x14BE) || (work->day_ticks >= 0xB0D7)) &&
        (work->enabled == 1)) {
        CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
    }
}

void WorldMech_Step_0109(void *node) {
    WorldMechObject *mech = node;
    WorldMechFigure *fig = mech->fig;
    WorldMechTimeWork *work = mech->work.time;

    work->flash_counter += 1;
    if (work->flash_counter >= 0x141) {
        if ((work->flash_counter % (s32)work->flash_interval) == 0) {
            s16 stage_id = WorldMech_ReadStageIndex();

            fig->type_id ^= CVL_FLAG_HIGH_BIT16;
            gWorkMem_0479 = 2U;
            WorldGen_Leaf_0185(work->flash_interval, 0x20203000U);
            if ((stage_id == 0) || (stage_id == 3) || (stage_id == 6)) {
                if (WorldMech_CheckStageFlag(0x10000U) == 0) {
                    CoreObj_Step_0054(mech, 0x1CF);
                }
                WorldGen_Leaf_0133(0x20000);
            }
        }

        if ((s32)(work->flash_interval + 0x154) < work->flash_counter) {
            Archive_Step_0184(0x23E);
        }
        if (work->flash_counter >= 0x15E) {
            work->flash_counter = 0;
            gWorkMem_0479 = 4U;
            fig->type_id |= CVL_FLAG_HIGH_BIT16;
        }
    } else {
        work->flash_interval = (u16)(CoreObj_Leaf_0102(0x14) + 0x14);
    }

    if ((gWorkMem_0480 != 2U) || (work->enabled == 0)) {
        gWorkMem_0479 = 4U;
        CoreObj_Leaf_0044(mech->state_stack, &mech->state_depth, 0);
    }
}

s32 WorldMech_Leaf_0110(void *node) {
    WorldMechObject *mech = node;
    WorldMechTimeWork *work = mech->work.time;
    s32 ret = 0;

    work->enabled = 1;
    memcpy(&ret, &work, sizeof(ret));
    return ret;
}

s32 WorldMech_Leaf_0111(void *node) {
    WorldMechObject *mech = node;
    WorldMechTimeWork *work = mech->work.time;
    s32 ret = 0;

    work->enabled = 0;
    memcpy(&ret, &work, sizeof(ret));
    return ret;
}

void WorldMech_Leaf_0112(void *node) {
    WorldMech_DispatchStateTable(node, gStaticData_1559);
}

void WorldMech_Leaf_0113(void *node) {
    WorldMechObject *mech = node;
    void *raw_1624 = gStaticData_1624;
    const WorldMechPtrSlot *slot_1624 = raw_1624;
    void *raw_404 = &gWorkMem_0404;
    const s16 *screen_w = raw_404;
    WorldMechFigure *fig = CoreObj_Math_0131(-0x7FFC, slot_1624->ptr);
    WorldMechIntFn saved_cb;

    mech->fig = fig;
    if (fig == NULL) {
        mech->callback(mech);
        return;
    }

    if (*screen_w == 0x140) {
        fig->model_data = osVirtualToPhysical(gStaticData_1555);
    } else {
        fig->model_data = osVirtualToPhysical(gStaticData_1556);
    }

    fig->flags |= 0x800U;
    fig->pos.z = 50.0f;
    WorldGen_Leaf_0133(0x10000);

    saved_cb = mech->callback;
    mech->callback = WorldMech_Leaf_0118;
    mech->work.saved_cb = saved_cb;
    CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
}

void WorldMech_Leaf_0114(void *node) {
    WorldMech_DispatchStateTable(node, gStaticData_1560);
}

void WorldMech_Leaf_0115(void *node) {
    WorldMechObject *mech = node;
    WorldMechFigure *fig = mech->fig;

    if (WorldMech_CheckStageFlag(0x20000U) != 0) {
        WorldGen_Leaf_0135(0x20000);
        fig->type_id &= 0x7FFFU;
        fig->color.rgba = 0xFFFFFFFFU;
        mech->fade_value = 0xBFFF;
        CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
    }
}

void WorldMech_Leaf_0116(void *node) {
    WorldMechObject *mech = node;
    WorldMechFigure *fig = mech->fig;

    if (WorldMech_CheckSkyFadeReset(mech) != 0) {
        return;
    }

    mech->fade_value = (s32)((f64)mech->fade_value - 6553.46666667);
    if (mech->fade_value < 0x3FFF) {
        mech->fade_value = 0xBFFF;
        CoreObj_Leaf_0039(mech->state_stack, &mech->state_depth);
        return;
    }

    fig->color.chan.a = (u8)(mech->fade_value >> 8);
}

void WorldMech_Leaf_0117(void *node) {
    WorldMechObject *mech = node;
    WorldMechFigure *fig = mech->fig;

    if (WorldMech_CheckSkyFadeReset(mech) != 0) {
        CoreObj_Leaf_0044(mech->state_stack, &mech->state_depth, 1);
        return;
    }

    mech->fade_value = (s32)((f64)mech->fade_value - 2184.48888889);
    if (mech->fade_value < 0) {
        mech->callback(mech);
        return;
    }

    fig->color.chan.a = (u8)(mech->fade_value >> 8);
}

s32 WorldMech_Leaf_0118(void *node) {
    WorldMechObject *mech = node;

    WorldGen_Leaf_0135(0x30000);
    return mech->work.saved_cb(mech);
}
