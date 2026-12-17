/*
 * Stage mechanism controllers: VFX attachments, moon-phase/orb markers,
 * destructible/switchable doors, and breakable props.
 */
#include "game_api.h"
#include "world/stage_mechanisms_alpha.h"

/* Advance the active state's step counter and invoke its handler from raw_table. */
static void WorldMech_DispatchState(void *node, void *raw_table) {
    WorldMechBaseObject *obj = node;
    const WorldMechStateFn *table = raw_table;
    s16 depth = obj->state_depth;
    u8 state_idx;

    obj->state_stack[depth].step++;
    state_idx = obj->state_stack[depth].state;
    table[state_idx](node);
}

/* Push onto the hierarchical state stack, run the sub-state, and pop. */
static void WorldMech_StepSubState(void *node, void *raw_table) {
    WorldMechBaseObject *obj = node;

    obj->state_depth = (s16)(obj->state_depth + 1);
    WorldMech_DispatchState(node, raw_table);
    obj->state_depth = (s16)(obj->state_depth - 1);
}

/* Sample a signed angular velocity scaled by the breakable timer denominator. */
static s16 WorldMech_CalcRandomAngVel(const s16 *signs, s32 denom) {
    u16 sign_idx = (u16)CoreObj_Leaf_0102(2);
    u16 mag = (u16)CoreObj_Leaf_0102(0x400);

    return (s16)(((s32)mag * (s32)signs[sign_idx]) / denom);
}

void WorldMech_Leaf_0027(void *node) {
    WorldMechBaseObject *obj = node;

    obj->callback(node);
}

s32 WorldMech_Leaf_0028(void *node) {
    WorldMechVfxObject *obj = node;
    WorldMechSpawnData *spawn = obj->spawn_data;
    void *target = obj->work_target;
    WorldMechVfx *vfx;
    s32 vfx_flags;

    switch (spawn->type) {
    case WORLD_MECH_VFX_KIND_0:
        vfx_flags = 0x100;
        break;
    case WORLD_MECH_VFX_KIND_1:
        vfx_flags = 0x800;
        break;
    case WORLD_MECH_VFX_KIND_2:
        vfx_flags = 0x900;
        break;
    default:
        return 0;
    }

    vfx = GfxVfx_Step_0012(target, 1, vfx_flags);
    if (vfx == NULL) {
        return 0;
    }

    obj->vfx = vfx;
    vfx->flags_0A = (u16)((vfx->flags_0A & 0xF9FFU) | 0x0400U);
    vfx->flags_0A = (u16)((vfx->flags_0A & 0xFFFCU) | 0x0003U);

    switch (spawn->type) {
    case WORLD_MECH_VFX_KIND_0:
        vfx->kind = 0x800U;
        break;
    case WORLD_MECH_VFX_KIND_1:
        break;
    case WORLD_MECH_VFX_KIND_2:
        vfx->kind = 0x4001U;
        vfx->aux_handle = (u16)GfxVfx_Leaf_0060(10.0f);
        break;
    default:
        return 0;
    }

    vfx->angle_x = spawn->angle_x;
    vfx->state_52 = 0U;
    vfx->velocity.x = 0.0f;
    vfx->velocity.y = 0.0f;
    vfx->velocity.z = 0.0f;
    vfx->angle_y = spawn->angle_y;
    vfx->half_width = (f32)((spawn->packed_fields & 0xFF00U) >> 8);
    vfx->half_length = (f32)(spawn->packed_fields & 0x00FFU);
    obj->prev_callback = obj->callback;
    obj->callback = WorldMech_Leaf_0029;
    return 1;
}

void WorldMech_Leaf_0029(void *node) {
    WorldMechVfxObject *obj = node;

    if (obj->vfx != NULL) {
        Flags_SetHighBit16(obj->vfx);
    }
    obj->prev_callback(node);
}

void *WorldMech_Leaf_0030(void *node) {
    WorldMech_StepSubState(node, &gStaticData_1526);
    return NULL;
}

void *WorldMech_Leaf_0031(void *node) {
    WorldMechOrbObject *obj = node;
    void *model_arg = NULL;
    WorldMechModel *model;
    WorldMechModel *parent_model;
    u32 dl_addr;

    memcpy(&model_arg, gStaticData_1621, sizeof(u32));
    model = CoreObj_Math_0131(4, model_arg);
    obj->model = model;
    if (model == NULL) {
        obj->callback(node);
        return NULL;
    }

    if (obj->mode == 1) {
        model->flags_02 |= 0x08E0U;
        model->pos.x = obj->pos.x;
        model->pos.y = obj->pos.y;
        model->pos.z = obj->pos.z;
        model->scale.x = obj->scale_val;
        model->scale.y = obj->scale_val;
        model->scale.z = obj->scale_val;
        model->color_18.rgba = 0xFFFFFFFFU;
        dl_addr = CVL_SEG06_OFF_003AC8 | 0x40000000U;
        memcpy(&model->draw_list, &dl_addr, sizeof(dl_addr));
        model->asset_bank = gWorkMem_0475;
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 3);
        WorldMech_DispatchState(node, &gStaticData_1526);
        return NULL;
    }

    if (obj->parent == NULL || obj->parent->model == NULL) {
        obj->callback(node);
        return NULL;
    }

    parent_model = obj->parent->model;
    model->flags_02 |= 0x08E0U;
    model->pos.x = parent_model->pos.x;
    model->pos.y = (f32)((f64)parent_model->pos.y + 10.0);
    model->pos.z = (f32)((f64)parent_model->pos.z + ((f64)kFloatConst_0270 * 0.6));
    model->scale.x = 1.0f;
    model->scale.y = 1.0f;
    model->scale.z = 1.0f;
    model->color_18.rgba = 0xFFFFFFFFU;
    dl_addr = CVL_SEG06_OFF_003AC8 | 0x40000000U;
    memcpy(&model->draw_list, &dl_addr, sizeof(dl_addr));
    model->asset_bank = gWorkMem_0475;
    obj->parent_model = parent_model;
    obj->active = 1;
    obj->alpha = 255.0f;
    model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldMech_DispatchState(node, &gStaticData_1526);
    return NULL;
}

void *WorldMech_Math_0032(void *node) {
    WorldMechOrbObject *obj = node;
    WorldMechModel *model = obj->model;
    s16 slot;

    WorldMech_StepSubState(node, &gStaticData_1527);

    model->pos.x = obj->parent_model->pos.x;
    model->pos.y = (f32)((f64)obj->parent_model->pos.y + 10.0);
    model->pos.z = (f32)((f64)obj->parent_model->pos.z + ((f64)kFloatConst_0270 * 0.6));

    if (obj->alpha < 0.0f) {
        model->color_18.ch.a = 0xFFU;
    } else {
        model->color_18.ch.a = (u8)(u32)obj->alpha;
    }

    if (obj->active == 0) {
        model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
        return NULL;
    }

    if (gWorkMem_0480 == 1) {
        slot = WorldMech_Leaf_0039();
        if (slot >= 0) {
            model->flags_00 = (s16)((u16)model->flags_00 & 0x7FFFU);
            model->slot_id = slot;
        } else {
            model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
            model->slot_id = 0;
        }
    }
    return NULL;
}

void WorldMech_Leaf_0033(void *node) {
    WorldMechOrbObject *obj = node;

    obj->alpha += kFloatConst_0072;
    if ((f64)obj->alpha > 255.0) {
        obj->alpha = 255.0f;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void WorldMech_Leaf_0034(void *node) {
    WorldMechOrbObject *obj = node;

    if (gWorkMem_0480 != 1) {
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

s32 WorldMech_Leaf_0035(void *node) {
    WorldMechOrbObject *obj = node;
    WorldMechModel *model = obj->model;

    obj->alpha -= kFloatConst_0073;
    if ((f64)obj->alpha < 0.0) {
        model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
        obj->alpha = 0.0f;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
    return 0;
}

s32 WorldMech_Leaf_0036(void *node) {
    WorldMechOrbObject *obj = node;
    WorldMechModel *model = obj->model;

    if (gWorkMem_0480 == 1) {
        model->flags_00 = (s16)((u16)model->flags_00 & 0x7FFFU);
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 0);
    }
    return 0;
}

void WorldMech_Leaf_0037(void *node) {
    WorldMechBaseObject *obj = node;

    obj->callback(node);
}

void WorldMech_Math_0038(void *node) {
    WorldMechOrbObject *obj = node;
    WorldMechModel *model = obj->model;
    s16 slot;

    model->pos.x = obj->pos.x;
    model->pos.y = obj->pos.y;
    model->pos.z = obj->pos.z;
    model->scale.x = obj->scale_val;
    model->scale.y = obj->scale_val;
    model->scale.z = obj->scale_val;

    if (obj->slot_id == 4) {
        slot = WorldMech_Leaf_0039();
    } else {
        slot = obj->slot_id;
    }

    if (slot == -1) {
        model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
        model->slot_id = 0;
    } else {
        model->flags_00 = (s16)((u16)model->flags_00 & 0x7FFFU);
        model->slot_id = slot;
    }
}

s16 WorldMech_Leaf_0039(void) {
    void *raw_table = &gStaticData_1525;
    const s16 *table = raw_table;
    s32 total_units;
    s32 phase;

    total_units = (gGameState.state_field_285C * 7) + gGameState.state_field_285E;
    phase = (((s16)(total_units % 28)) * 8) / 28;
    return table[phase];
}

void *WorldMech_Leaf_0040(f32 pos_x, f32 pos_y, f32 pos_z, f32 scale_val, s16 slot_id) {
    WorldMechOrbObject *obj;
    void *parent_node = NULL;

    memcpy(&parent_node, &gWorkMem_0448, sizeof(gWorkMem_0448));
    obj = ObjectNode_CreateChild(parent_node, 0x1C1);
    if (obj == NULL) {
        return NULL;
    }

    obj->mode = 1;
    obj->pos.x = pos_x;
    obj->pos.y = pos_y;
    obj->pos.z = pos_z;
    obj->scale_val = scale_val;
    obj->slot_id = slot_id;
    return obj;
}

void *WorldMech_Leaf_0041(void *node) {
    WorldMech_StepSubState(node, &gStaticData_1528);
    return NULL;
}

void *WorldMech_Leaf_0042(void *node) {
    WorldMechDoorObject *obj = node;
    void *raw_entries = NULL;
    WorldMechDoorEntry *entries;

    switch (gWorkMem_0445) {
    case WORLD_MECH_STAGE_0:
        raw_entries = gWorkMem_0535;
        break;
    case WORLD_MECH_STAGE_1:
        raw_entries = gWorkMem_0529;
        break;
    case WORLD_MECH_STAGE_8:
        raw_entries = gWorkMem_0528;
        break;
    case WORLD_MECH_STAGE_35:
        raw_entries = gWorkMem_0527;
        break;
    case WORLD_MECH_STAGE_39:
        raw_entries = gWorkMem_0534;
        break;
    default:
        break;
    }

    entries = raw_entries;
    obj->entry = &entries[obj->spawn_data->type];
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldMech_DispatchState(node, &gStaticData_1528);
    return NULL;
}

void *WorldMech_Step_0043(void *node) {
    WorldMechDoorObject *obj = node;
    void *model_arg = NULL;
    WorldMechModel *model;
    u16 flag_bit;

    flag_bit = obj->entry->flag_bit;
    if (flag_bit != 0U) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, flag_bit) != 0) {
            obj->callback(node);
            return NULL;
        }
    }

    memcpy(&model_arg, gWorkMem_0319, sizeof(u32));
    model = CoreObj_Math_0131(1, model_arg);
    obj->model = model;
    if (model == NULL) {
        obj->callback(node);
        return NULL;
    }

    model->asset_bank = gWorkMem_0473;
    model->flags_02 |= 0x0800U;
    model->flags_02 |= 0x0100U;
    model->draw_list = obj->entry->model_id;
    model->anim_data = WorldGen_Step_0104(model->draw_list, gWorkMem_0473, 1);
    memcpy(&model->color_18.rgba, &gGameState.state_field_2B0C, sizeof(model->color_18.rgba));
    memcpy(&model->fog_or_tint, &gGameState.state_field_007C, sizeof(model->fog_or_tint));
    WorldGen_Leaf_0036(node, model);
    WorldGen_Step_0123(node);
    obj->saved_callback = obj->callback;
    obj->flags_00 = (s16)((u16)obj->flags_00 | 0x0800U);
    obj->callback = WorldMech_Step_0049;
    obj->collision_cb = WorldMech_Step_0048;
    obj->flags_00 = (s16)((u16)obj->flags_00 | 0x1000U);
    obj->anim_bbox = WorldGen_Step_0103(model->draw_list, model->asset_bank);
    obj->timer = -(s32)obj->entry->duration;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldMech_DispatchState(node, &gStaticData_1528);
    return NULL;
}

void *WorldMech_Step_0044(void *node) {
    WorldMechDoorObject *obj = node;
    WorldMechModel *model = obj->model;
    u16 flag_bit;

    if (WorldGen_Step_0034(&model->pos, model) != 0) {
        obj->callback(node);
        return NULL;
    }

    memcpy(&model->color_18.rgba, &gGameState.state_field_2B0C, sizeof(model->color_18.rgba));
    memcpy(&model->fog_or_tint, &gGameState.state_field_007C, sizeof(model->fog_or_tint));
    WorldGen_Leaf_0159(model, &obj->bounds_vec);

    flag_bit = obj->entry->flag_bit;
    if (flag_bit != 0U) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, flag_bit) != 0) {
            obj->triggered = 1;
        }
    }

    WorldMech_StepSubState(node, &gStaticData_1529);
    obj->triggered = 0;
    return NULL;
}

s32 WorldMech_Step_0045(void *node) {
    WorldMechDoorObject *obj = node;
    WorldMechModel *player_model = NULL;
    u16 flag_bit;

    if (obj->entry->mode == 2U) {
        memcpy(&player_model, &gWorkMem_0460, sizeof(gWorkMem_0460));
        if (WorldGen_Math_0148(&player_model->pos, &obj->spawn_data->pos) > 40.0f) {
            return 0;
        }
    }

    if (obj->triggered != 0) {
        flag_bit = obj->entry->flag_bit;
        if (flag_bit != 0U) {
            Bitset_SetBit(&gWorkMem_0431, flag_bit);
        }
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
    return 0;
}

void WorldMech_Leaf_0046(void *node) {
    WorldMechDoorObject *obj = node;

    if (obj->timer >= 0) {
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    } else {
        obj->timer++;
    }
}

void WorldMech_Math_0047(void *node) {
    WorldMechDoorObject *obj = node;
    WorldMechSpawnData *spawn = obj->spawn_data;
    WorldMechModel *model = obj->model;
    void *parent_ptr = NULL;
    WorldMechDoorObject *child;
    WorldMechDebrisVfx *debris_vfx;
    s16 i;

    for (i = 0; i != 7; i++) {
        if (obj->entry->debris[i].active != 0) {
            memcpy(&parent_ptr, &gGameState.state_field_2914, sizeof(gGameState.state_field_2914));
            child = ObjectNode_CreateChild(parent_ptr, 0x1BB);
            if (child != NULL) {
                child->entry = obj->entry;
                debris_vfx = CoreObj_Step_0067(child, 0, 0x20, 0xF);
                debris_vfx->pos.x = obj->entry->debris[i].pos.x;
                debris_vfx->pos.y = obj->entry->debris[i].pos.y;
                debris_vfx->pos.z = obj->entry->debris[i].pos.z;
                debris_vfx->angle_x = spawn->angle_x;
                debris_vfx->angle_y = spawn->angle_y;
                debris_vfx->debris_index = i;
                debris_vfx->flags = spawn->flags;
                child->extra_id = obj->extra_id;
            }
        }
    }

    if (gGameState.stage_overlay_index == 0x23) {
        Archive_Step_0184(0x126);
        Archive_Step_0184(0x127);
    } else {
        Archive_Step_0184(obj->entry->sfx_id);
    }

    if (obj->entry->next_model_id != NULL) {
        model->draw_list = obj->entry->next_model_id;
        model->anim_data = WorldGen_Step_0104(model->draw_list, model->asset_bank, 1);
        obj->anim_bbox = WorldGen_Step_0103(model->draw_list, model->asset_bank);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        return;
    }

    model->flags_00 = (s16)((u16)model->flags_00 | CVL_FLAG_HIGH_BIT16);
    model->anim_data = NULL;
    obj->collision_cb = NULL;
    obj->flags_00 = (s16)((u16)obj->flags_00 & 0xEFFFU);
    obj->flags_00 = (s16)((u16)obj->flags_00 & 0xF7FFU);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

s32 WorldMech_Step_0048(void *node, void *other) {
    WorldMechDoorObject *obj = node;

    obj->triggered = 1;
    WorldGen_Leaf_0157(obj->model, other, &obj->bounds_vec);
    return 0;
}

s32 WorldMech_Step_0049(void *node) {
    WorldMechDoorObject *obj = node;

    WorldGen_Leaf_0125(node);
    obj->collision_cb = NULL;
    obj->flags_00 = (s16)((u16)obj->flags_00 & 0xF7FFU);
    obj->saved_callback(node);
    return 0;
}

void *WorldMech_Leaf_0050(void *node) {
    WorldMech_StepSubState(node, &gStaticData_1530);
    return NULL;
}

void *WorldMech_Step_0051(void *node) {
    WorldMechBreakableObject *obj = node;
    WorldMechSpawnData *spawn = obj->spawn_data;
    void *model_arg = NULL;
    WorldMechModel *model;
    u8 mode;
    u16 max_rand;

    memcpy(&model_arg, gWorkMem_0319, sizeof(u32));
    model = CoreObj_Math_0131(1, model_arg);
    obj->model = model;
    if (model == NULL) {
        obj->callback(node);
        return NULL;
    }

    model->asset_bank = gWorkMem_0473;
    mode = obj->entry->mode;
    if (mode == 1U || mode == 2U) {
        model->phys_addr = osVirtualToPhysical(&gStaticData_1414);
    }

    model->flags_02 |= 0x0800U;
    model->flags_02 |= 0x0100U;
    model->draw_list = obj->entry->variants[spawn->type].model_id;
    model->anim_data = WorldGen_Step_0104(model->draw_list, model->asset_bank, 1);
    model->color_18.rgba = gWorkMem_0471;
    model->fog_or_tint = gWorkMem_0410;
    WorldGen_Leaf_0036(node, model);
    WorldGen_Step_0123(node);
    obj->saved_callback = obj->callback;
    obj->flags_00 = (s16)((u16)obj->flags_00 | 0x0800U);
    obj->callback = WorldMech_Step_0058;
    obj->collision_cb = WorldMech_Step_0057;
    obj->flags_00 = (s16)((u16)obj->flags_00 | 0x1000U);
    obj->anim_bbox = WorldGen_Step_0103(model->draw_list, model->asset_bank);
    obj->alpha_byte = 0xFFU;

    max_rand = obj->entry->max_rand;
    if ((s16)max_rand > 0) {
        obj->counter = -CoreObj_Leaf_0102(max_rand);
    } else {
        obj->counter = -1;
    }

    if (obj->counter != 0) {
        s16 signs[2];
        s32 denom;

        memcpy(signs, &gStaticData_1531, sizeof(signs));
        denom = (obj->counter < 0) ? -obj->counter : obj->counter;
        obj->rot_vel_x = WorldMech_CalcRandomAngVel(signs, denom);
        obj->rot_vel_z = WorldMech_CalcRandomAngVel(signs, denom);
    }

    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    WorldMech_DispatchState(node, &gStaticData_1530);
    return NULL;
}

void *WorldMech_Step_0052(void *node) {
    WorldMechBreakableObject *obj = node;
    WorldMechModel *model = obj->model;

    if (WorldGen_Step_0034(&model->pos, model) != 0) {
        obj->callback(node);
        return NULL;
    }

    memcpy(&model->color_18.rgba, &gGameState.state_field_2B0C, sizeof(model->color_18.rgba));
    memcpy(&model->fog_or_tint, &gGameState.state_field_007C, sizeof(model->fog_or_tint));
    WorldGen_Leaf_0159(model, &obj->bounds_vec);

    WorldMech_StepSubState(node, &gStaticData_1532);

    model->color_18.ch.a = obj->alpha_byte;
    obj->active_flag = 0U;
    return NULL;
}
