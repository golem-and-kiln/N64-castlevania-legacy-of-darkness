/* Falling platform, stage gate, lift, and prop mechanism state handlers. */

#include "game_api.h"
#include "world/stage_mechanisms_beta.h"

/* Stage-overlay prop descriptor tables populated per loaded stage. */
static const StageMechDEntry * const sStagePropTables[32] = { NULL };

static void WorldMech_SetModelStateSlots(StageMechModel *model) {
    u32 mat_word;
    u32 draw_word;

    memcpy(&mat_word, &gGameState.state_field_2B0C, sizeof(mat_word));
    memcpy(model->matrix_bytes, &mat_word, sizeof(mat_word));
    memcpy(&draw_word, &gGameState.state_field_007C, sizeof(draw_word));
    model->draw_slot = draw_word;
}

static void WorldMech_DispatchTable(void *node, void *table_sym, s32 depth_delta) {
    StageMechPropNode *obj = node;
    StageMechVoidFn const *table = table_sym;
    s16 depth = obj->state_depth + depth_delta;

    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    table[obj->state_stack[depth * 2 + 1]](node);
    if (depth_delta != 0) {
        obj->state_depth -= depth_delta;
    }
}

static void *WorldMech_SpawnDustParticle(StageMechModel *model, const void *sign_sym, f32 spread, f64 scale_factor) {
    s16 signs[2];
    Vec3f pos;
    Vec3f scale;
    void *sprite;
    u16 rand_x;
    u16 rand_z;
    u32 rand_scale;
    s32 sign_x;
    s32 sign_z;
    f32 s;

    memcpy(signs, sign_sym, sizeof(signs));
    rand_x = (u16)CoreObj_Leaf_0102(10000);
    sign_x = CoreObj_Leaf_0102(2);
    pos.x = (f32)(((f64)signs[sign_x] * (((f64)(f32)rand_x * 0.0001) * (f64)spread)) + (f64)model->pos.x);
    pos.y = model->pos.y;
    rand_z = (u16)CoreObj_Leaf_0102(10000);
    sign_z = CoreObj_Leaf_0102(2);
    pos.z = (f32)(((f64)signs[sign_z] * (((f64)(f32)rand_z * 0.0001) * (f64)spread)) + (f64)model->pos.z);

    sprite = UiSprite_Step_0114(0, 30, 30, &pos, 0, 0x20800000);
    if (sprite != NULL) {
        rand_scale = (u32)CoreObj_Leaf_0102(10000);
        s = (f32)((f64)(f32)((f64)(f32)rand_scale * 0.0001 * scale_factor) + 0.1);
        scale.x = s;
        scale.y = s;
        scale.z = s;
        UiSprite_Math_0138(sprite, &scale, 0x8000);
        UiSprite_Step_0144(sprite, 0xC08040FFU, 0x800);
    }
    return sprite;
}

void WorldMech_Leaf_0053(void *node) {
    StageMechFallNode *obj = node;
    StageMechModel *model = obj->fig;

    if (obj->fall_timer >= 0) {
        if (CoreObj_Leaf_0102(2) == 0) {
            WorldMech_SpawnDustParticle(model, &gStaticData_1533, 3.0f, 0.3);
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        return;
    }

    obj->fall_timer += 1;
    model->rot.x += obj->rot_vel_x;
    model->rot.z += obj->rot_vel_y;
}

s32 WorldMech_Math_0054(void *node) {
    StageMechFallNode *obj = node;
    StageMechModel *model = obj->fig;
    f32 t;
    f32 dy;
    f32 target_y;
    f64 margin;
    u8 kind;
    void *raw_water;
    StageMechWaterState *water;

    t = (f32)obj->fall_timer / 30.0f;
    dy = (f32)((f64)(t * t) * 6.125);
    model->pos.y -= dy;
    obj->fall_timer += 1;

    target_y = obj->spawn_info->target_y;
    margin = (f64)(target_y - obj->platform_data->base_y) * 0.1;
    if (margin < 0.0) {
        margin = -margin;
    }

    if ((f64)model->pos.y <= ((f64)target_y - margin)) {
        kind = obj->platform_data->kind;
        if ((kind == 1) || (kind == 2)) {
            model->phys_addr = osVirtualToPhysical(&gStaticData_1415);
        }
        obj->on_hit_cb = NULL;
        obj->kind_id &= 0xEFFF;
        obj->kind_id &= 0xF7FF;
        model->collider = NULL;
        if (obj->fall_flag == 1) {
            memcpy(&raw_water, &gWorkMem_0462, sizeof(raw_water));
            water = raw_water;
            water->level_y -= dy;
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }

    return 0;
}

void WorldMech_Leaf_0055(void *node) {
    StageMechFallNode *obj = node;
    StageMechModel *model = obj->fig;
    f32 t;
    f32 dy;
    u32 dist;
    u32 fade_step;
    f32 spread;
    void *sprite;
    StageMechSpriteExtra *extra;
    u16 chance;

    fade_step = 1;
    t = (f32)obj->fall_timer / 30.0f;
    dy = (f32)((f64)(t * t) * 6.125);
    model->pos.y -= dy;
    obj->fall_timer += 1;

    dist = (u32)(model->pos.y - obj->platform_data->base_y);
    if (dist != 0) {
        fade_step = (u32)(255.0f / ((f32)dist / dy));
    }

    if ((u32)obj->fade_alpha >= fade_step) {
        obj->fade_alpha = (u8)(obj->fade_alpha - fade_step);
        chance = (obj->platform_data->kind == 2) ? 1U : 6U;
        if (CoreObj_Leaf_0102((s32)chance) == 0) {
            spread = (obj->platform_data->kind == 2) ? 12.0f : 3.0f;
            sprite = WorldMech_SpawnDustParticle(model, &gStaticData_1534, spread, 1.0);
            if (sprite != NULL) {
                extra = UiSprite_Step_0162(sprite);
                if (extra == NULL) {
                    UiSprite_Step_0154(sprite);
                    return;
                }
                extra->speed = dy;
                UiSprite_Step_0152(sprite, WorldMech_Leaf_0056);
            }
        }
    } else {
        obj->fade_alpha = 0;
        obj->callback(obj);
    }
}

void WorldMech_Leaf_0056(void *sprite) {
    StageMechSpriteExtra *extra = UiSprite_Step_0162(sprite);
    StageMechModel *model;

    if (extra != NULL) {
        model = UiSprite_Step_0160(sprite);
        model->pos.y -= extra->speed;
        extra->speed *= 0.958333313f;
    }
}

s32 WorldMech_Step_0057(void *node, void *sender) {
    StageMechGateNode *obj = node;

    if (sender == &gWorkMem_0115) {
        obj->triggered = 1;
    }
    WorldGen_Leaf_0157(obj->fig, sender, &obj->work_bytes[0]);
    return 0;
}

s32 WorldMech_Step_0058(void *node) {
    StageMechGateNode *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->on_hit_cb = NULL;
    obj->kind_id &= 0xF7FF;
    obj->saved_cb(obj);
    return 0;
}

void *WorldMech_Leaf_0059(void *node) {
    WorldMech_DispatchTable(node, &gStaticData_1539, 1);
    return NULL;
}

void WorldMech_Leaf_0060(void *node) {
    StageMechGateNode *obj = node;

    if (CoreObj_Step_0067(obj, 0, 12, 0) == NULL) {
        obj->callback(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void WorldMech_Step_0061(void *node) {
    StageMechGateNode *obj = node;
    const StageMechSpawnInfo *spawn_info = obj->spawn_info;
    StageMechGateWork *gate_work = obj->gate_work;
    const StageMechBEntry * const *stage_tables;
    const StageMechBEntry *entry;
    StageMechModel *model;
    void *raw_tables;
    void *raw_ctx;
    void *raw_extra;
    void *raw_mat;
    void *raw_draw;
    void *dlist_arg;
    u32 dlist_id;
    u16 kind;
    s32 alloc_flags = 1;
    s32 stage_idx;

    memcpy(&stage_idx, &gWorkMem_0445, sizeof(stage_idx));
    stage_idx = (s16)stage_idx;
    kind = obj->kind_id & 0x7FF;

    switch (kind) {
    case STAGE_MECH_KIND_01D5:
        alloc_flags = 0x2001;
        raw_tables = &gStaticData_1535;
        break;
    case STAGE_MECH_KIND_01D6:
        raw_tables = &gStaticData_1536;
        break;
    case STAGE_MECH_KIND_01D7:
        alloc_flags = 0x2001;
        raw_tables = &gStaticData_1537;
        break;
    case STAGE_MECH_KIND_01D8:
        raw_tables = &gStaticData_1538;
        break;
    default:
        obj->callback(obj);
        return;
    }

    stage_tables = raw_tables;
    entry = &stage_tables[stage_idx][spawn_info->entry_idx];

    memcpy(&raw_ctx, &gWorkMem_0319, sizeof(raw_ctx));
    model = CoreObj_Math_0131(alloc_flags, raw_ctx);
    if (model == NULL) {
        obj->callback(obj);
        return;
    }

    obj->fig = model;
    WorldGen_Leaf_0036(obj, model);
    memcpy(&raw_extra, &gWorkMem_0473, sizeof(raw_extra));
    memcpy(&model->extra_param, &raw_extra, sizeof(model->extra_param));

    if (entry->anim_a != 0xFF) {
        u32 masked_id = entry->dlist_id | 0x40000000U;
        u32 *resolved;

        model->dlist_id = masked_id;
        model->anim_a = entry->anim_a;
        model->anim_b = entry->anim_b;
        memcpy(&dlist_arg, &masked_id, sizeof(dlist_arg));
        resolved = WorldGen_Leaf_0139(dlist_arg, model->extra_param);
        dlist_id = *resolved;
    } else {
        dlist_id = entry->dlist_id;
        model->anim_a = 0;
        model->anim_b = 0;
        model->dlist_id = dlist_id;
    }

    memcpy(&dlist_arg, &dlist_id, sizeof(dlist_arg));
    kind = obj->kind_id & 0x7FF;

    if ((kind == STAGE_MECH_KIND_01D7) || (kind == STAGE_MECH_KIND_01D8)) {
        if ((kind == STAGE_MECH_KIND_01D7) && ((spawn_info->entry_idx == 0) || (spawn_info->entry_idx == 0xC))) {
            obj->kind_id |= 0x1000;
            model->collider = WorldGen_Step_0104(dlist_arg, model->extra_param, 8);
            obj->collider = model->collider;
        } else if ((kind == STAGE_MECH_KIND_01D7) && (spawn_info->entry_idx == 0xD)) {
            obj->kind_id |= 0x1000;
        } else {
            StageMechStepFn step_fn = WorldMech_Step_0064;

            obj->kind_id |= 0x1000;
            model->collider = WorldGen_Step_0104(dlist_arg, model->extra_param, 1);
            obj->collider = model->collider;
            WorldGen_Step_0123(obj);
            gate_work->saved_cb = obj->callback;
            memcpy(&obj->callback, &step_fn, sizeof(obj->callback));
        }
    } else {
        obj->kind_id |= 0x1000;
        model->collider = WorldGen_Step_0104(dlist_arg, model->extra_param, 8);
        obj->collider = model->collider;
    }

    model->phys_addr = osVirtualToPhysical(&gStaticData_1416);
    model->flags2 |= 0x980;
    memcpy(&raw_mat, &gWorkMem_0471, sizeof(raw_mat));
    memcpy(model->matrix_bytes, &raw_mat, sizeof(raw_mat));
    memcpy(&raw_draw, &gWorkMem_0410, sizeof(raw_draw));
    memcpy(&model->draw_slot, &raw_draw, sizeof(model->draw_slot));

    kind = obj->kind_id & 0x7FF;
    if ((kind == STAGE_MECH_KIND_01D5) || (kind == STAGE_MECH_KIND_01D7)) {
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    } else {
        model->flags2 |= 0x40;
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 2);
    }
    WorldGen_Leaf_0039(obj);
}

void WorldMech_Leaf_0062(void *node) {
    StageMechGateNode *obj = node;
    StageMechModel *model = obj->fig;

    model->flags |= 0x2000;
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void WorldMech_Step_0063(void *node) {
    StageMechGateNode *obj = node;
    StageMechModel *model = obj->fig;

    WorldMech_SetModelStateSlots(model);
    if ((obj->spawn_info->entry_idx & 0x1800) == 0x1800) {
        WorldGen_Math_0136(model);
    }
    if (WorldGen_Step_0034(obj, &model->pos) != 0) {
        obj->callback(obj);
    }
}

s32 WorldMech_Step_0064(void *node) {
    StageMechGateNode *obj = node;
    StageMechGateWork *gate_work = obj->gate_work;

    WorldGen_Leaf_0125(obj);
    gate_work->saved_cb(obj);
    return 0;
}

void *WorldMech_Leaf_0065(void *node) {
    WorldMech_DispatchTable(node, &gStaticData_1541, 1);
    return NULL;
}

void WorldMech_Math_0066(void *node) {
    StageMechLiftNode *obj = node;
    const StageMechSpawnInfo *spawn_info = obj->spawn_info;
    const StageMechCEntry * const *stage_tables;
    const StageMechCEntry *table;
    const StageMechCEntry *entry;
    StageMechModel *model;
    StageMechStepFn step_fn = WorldMech_Step_0071;
    void *raw_ctx;
    void *raw_tables = &gStaticData_1540;
    void *dlist_arg;
    s32 flag_id;
    s32 bit_set = 0;

    memcpy(&raw_ctx, &gWorkMem_0319, sizeof(raw_ctx));
    model = CoreObj_Math_0131(1, raw_ctx);
    obj->fig = model;

    stage_tables = raw_tables;
    table = stage_tables[gGameState.stage_overlay_index];
    if (table == NULL) {
        obj->callback(obj);
        return;
    }

    obj->table = table;
    entry = &table[spawn_info->entry_idx];

    model->extra_param = gGameState.state_field_2B14;
    model->flags2 |= 0x900;
    model->dlist_id = entry->dlist_id;
    WorldMech_SetModelStateSlots(model);
    WorldGen_Leaf_0036(obj, model);

    obj->triggered = 0;
    obj->timer = 0.0f;
    obj->target_y = model->pos.y;
    obj->kind_id |= 0x1800;

    memcpy(&dlist_arg, &model->dlist_id, sizeof(dlist_arg));
    model->collider = WorldGen_Step_0104(dlist_arg, model->extra_param, 1);
    obj->collider = model->collider;
    obj->on_hit_cb = WorldMech_Leaf_0072;

    WorldGen_Step_0123(obj);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    obj->saved_cb = obj->callback;
    memcpy(&obj->callback, &step_fn, sizeof(obj->callback));

    flag_id = entry->flag_id;
    if (flag_id != 0) {
        bit_set = CoreObj_Leaf_0106(&gWorkMem_0431, flag_id);
    }
    if (bit_set != 0) {
        obj->timer = entry->offset_y;
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 2);
    }
}

void *WorldMech_Leaf_0067(void *node) {
    StageMechLiftNode *obj = node;
    StageMechModel *model = obj->fig;

    WorldMech_SetModelStateSlots(model);
    if (WorldGen_Step_0034(obj, &model->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0159(model, &obj->hit_vec);
    WorldMech_DispatchTable(node, &gStaticData_1542, 1);
    model->pos.y = obj->target_y - obj->timer;
    obj->triggered = 0;
    return NULL;
}

void WorldMech_Leaf_0068(void *node) {
    StageMechLiftNode *obj = node;
    const StageMechSpawnInfo *spawn_info = obj->spawn_info;
    s16 lock_flag;

    obj->timer = 0.0f;
    memcpy(&lock_flag, &gWorkMem_0481, sizeof(lock_flag));
    if ((obj->triggered != 0) && (lock_flag == 0)) {
        obj->sfx_handle = Archive_Step_0209(0x29E, &obj->fig->pos);
        if (Archive_Step_0220(obj->sfx_handle) != 0) {
            Archive_Math_0214(obj->sfx_handle, 20.0f, 300.0f);
            Archive_Math_0215(obj->sfx_handle, 2.0f, 0.0f);
        }
        Bitset_SetBit(&gWorkMem_0431, obj->table[spawn_info->entry_idx].flag_id);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void WorldMech_Math_0069(void *node) {
    StageMechLiftNode *obj = node;
    const StageMechSpawnInfo *spawn_info = obj->spawn_info;
    StageMechModel *model = obj->fig;
    const StageMechCEntry *entry = &obj->table[spawn_info->entry_idx];

    obj->timer += entry->offset_y / 30.0f;
    if (entry->offset_y < obj->timer) {
        if (Archive_Step_0220(obj->sfx_handle) != 0) {
            Archive_Step_0211(obj->sfx_handle);
            obj->sfx_handle = 0;
            Archive_Math_0175(0x29E, 0.0f, 0.0f);
        }
        Archive_Math_0176(0x27D, &model->pos);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        return;
    }

    if (Archive_Step_0220(obj->sfx_handle) != 0) {
        Archive_Step_0218(obj->sfx_handle, &model->pos);
    }
}

void WorldMech_Leaf_0070(s32 unused_param) {
    (void)unused_param;
}

s32 WorldMech_Step_0071(void *node) {
    StageMechLiftNode *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->saved_cb(obj);
    return 0;
}

s32 WorldMech_Leaf_0072(void *node, void *sender) {
    StageMechLiftNode *obj = node;

    if (sender == &gWorkMem_0115) {
        obj->triggered = 1;
    }
    WorldGen_Leaf_0157(obj->fig, sender, &obj->hit_vec);
    return 0;
}

void *WorldMech_Leaf_0073(void *node) {
    WorldMech_DispatchTable(node, &gStaticData_1548, 1);
    return NULL;
}

void *WorldMech_Leaf_0074(void *node) {
    StageMechPropNode *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x28, 0) == NULL) {
        obj->callback(obj);
        return NULL;
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldMech_DispatchTable(node, &gStaticData_1548, 0);
    return NULL;
}

void *WorldMech_Step_0075(void *node) {
    StageMechPropNode *obj = node;
    StageMechDWork *prop_work = obj->prop_work;
    const StageMechSpawnInfo *spawn_info = obj->spawn_info;
    const StageMechDEntry *entry;
    StageMechDAlloc *alloc_block;
    StageMechModel *model;
    void *raw_ctx;
    s32 stage_idx;

    memcpy(&stage_idx, &gWorkMem_0445, sizeof(stage_idx));
    stage_idx = (s16)stage_idx;
    entry = &sStagePropTables[stage_idx][spawn_info->entry_idx];

    alloc_block = CoreObj_Step_0067(obj, 0, 0x18, 1);
    if (alloc_block == NULL) {
        obj->callback(obj);
        return NULL;
    }

    prop_work->alloc_block = alloc_block;
    prop_work->active = 1;
    prop_work->sprite = NULL;
    prop_work->entry = entry;

    alloc_block->slot_06 = 0;
    alloc_block->slot_00 = 0;
    alloc_block->param_02 = entry->param_02;

    memcpy(&raw_ctx, &gWorkMem_0319, sizeof(raw_ctx));
    model = CoreObj_Math_0131(0x10, raw_ctx);
    obj->fig = model;
    if (model == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, model);
    WorldGen_Leaf_0039(obj);

    if (entry->type_id <= 12) {
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 2);
        WorldMech_DispatchTable(node, &gStaticData_1548, 0);
    } else if (entry->type_id <= 15) {
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 3);
        WorldMech_DispatchTable(node, &gStaticData_1548, 0);
    } else {
        obj->callback(obj);
    }

    return NULL;
}

void *WorldMech_Step_0076(void *node) {
    StageMechPropNode *obj = node;
    StageMechDWork *prop_work = obj->prop_work;
    StageMechModel *model = obj->fig;
    void *raw_table = &gStaticData_1549;
    StageMechStateWithCtxFn const *table = raw_table;
    s16 depth;

    if (prop_work->sprite != NULL) {
        if (UiSprite_Step_0162(prop_work->sprite) == NULL) {
            prop_work->sprite = NULL;
        }
    }

    if (WorldGen_Step_0034(obj, &model->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldMech_SetModelStateSlots(model);
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    table[obj->state_stack[depth * 2 + 1]](obj, &gGameState, model);
    obj->state_depth -= 1;
    return NULL;
}

void WorldMech_Leaf_0077(void *node) {
    StageMechPropNode *obj = node;
    StageMechDWork *prop_work = obj->prop_work;
    StageMechModel *model = obj->fig;
    void *raw_descs = &gStaticData_1543;
    const StageMechDDesc *descs = raw_descs;
    const StageMechDDesc *desc = &descs[prop_work->entry->type_id];
    StageMechVfx *vfx;
    Vec3f pos;
    Vec3f scale;
    s32 vfx_mode;
    f32 scale_val;

    model->extra_param = desc->extra_param;
    model->phys_addr = osVirtualToPhysical(desc->vram_addr);
    model->flags2 |= 0x900;
    model->dlist_id = desc->dlist_id;
    if ((desc->flags & 1) != 0) {
        model->flags2 |= 0x40;
    }
    WorldMech_SetModelStateSlots(model);
    model->alpha_1B = 0xFF;

    vfx_mode = (desc->flags & 4) ? 2 : 10;
    vfx = GfxVfx_Step_0012(model, 1, (u16)(vfx_mode << 8));
    if (vfx != NULL) {
        prop_work->vfx = vfx;
        vfx->active = 1;
        vfx->flags = (vfx->flags & 0xF9FF) | 0x200;
        vfx->flags = (vfx->flags & 0xFFFC) | 3;
        vfx->kind = 1;
        vfx->scale_val = 1000;
        vfx->rot_x = 0;
        vfx->rot_y = 0;
        vfx->rot_z = 0;
        vfx->pos_x = 0.0f;
        vfx->pos_z = 0.0f;
        vfx->offset_x = (f32)desc->vfx_x;
        vfx->offset_y = (f32)desc->vfx_y;
        vfx->offset_z = (f32)desc->vfx_z;
    }

    if ((desc->flags & 2) != 0) {
        pos.x = model->pos.x;
        pos.y = (f32)((f64)model->pos.y + ((f64)(f32)(desc->sprite_pack & 0xFFFF) * 0.00390625));
        pos.z = model->pos.z;
        prop_work->sprite = UiSprite_Step_0113(0x13, 0x13, &pos, 0x20800000);
        if (prop_work->sprite != NULL) {
            scale_val = (f32)((f64)(f32)(desc->sprite_pack >> 16) * 0.00390625);
            scale.x = scale_val;
            scale.y = scale_val;
            scale.z = scale_val;
            UiSprite_Math_0138(prop_work->sprite, &scale, 0x8000);
            UiSprite_Step_0140(prop_work->sprite, 0x20, 0x40);
            UiSprite_Step_0144(prop_work->sprite, 0xFFFFFFFFU, 0x800);
            UiSprite_Step_0144(prop_work->sprite, 0xE6148CFFU, 0x400);
        }
    }

    prop_work->saved_cb = obj->callback;
    obj->callback = WorldMech_Step_0097;
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}
