/* Stage mechanism objects: water surface scrolling, rotating/keyframed switches, and dynamic collision registration. */

#include "game_api.h"
#include "world/stage_mechanisms_zeta.h"

static s16 WorldMech_ReadS16Global(void *raw) {
    const s16 *ptr = raw;

    return *ptr;
}

static f32 WorldMech_WrapUvCoord(f32 val) {
    if ((f64)val < 0.0) {
        return val + 64.0f;
    }
    if (val > 64.0f) {
        return val - 64.0f;
    }
    return val;
}

static void WorldMech_DispatchState1581(StageMechanismsZetaMechObject *obj) {
    void *raw = gStaticData_1581;
    MechStateFunc *table = raw;
    StageMechanismsZetaMechStateSlot *slot = &obj->state_slots[obj->state_depth];

    slot->step += 1;
    table[slot->state_id](obj);
}

static void WorldMech_ResetKeyframeMotion(StageMechanismsZetaMechObject *obj, MechFigureNode *fig) {
    MechKeyframe *kf = obj->mech_entry->keyframes;

    obj->keyframe_cursor = kf;
    obj->anim_timer = 0;
    obj->anim_duration = 0;
    obj->angle_accum = kf->angle_fp;
    obj->base_angle = fig->rot.x;
    fig->rot.x = (s16)(obj->base_angle + (kf->angle_fp / 256));
}

static s32 WorldMech_TrySpawnAttachment(StageMechanismsZetaMechObject *obj, MechFigureNode *fig) {
    MechSpawnConfig *cfg = obj->mech_entry->spawn_cfg;
    StageMechanismsZetaMechSpawnData *spawn;

    if (cfg == NULL) {
        return 1;
    }
    spawn = obj->spawn_data;
    spawn->pos.x = fig->pos.x;
    spawn->pos.y = (f32)((f64)fig->pos.y - 10.0);
    spawn->pos.z = fig->pos.z;
    spawn->object_id = cfg->object_id;
    spawn->trigger_id = cfg->trigger_id;
    spawn->spawn_param_a = cfg->spawn_param_a;
    spawn->spawn_param_b = cfg->spawn_param_b;
    return UiHud_Step_0010(obj, spawn) != 0;
}

static void WorldMech_TraverseFigureTree(MechFigureNode *node, s32 use_world_mtx) {
    MechFigureNode *cur = node;

    while (cur != NULL) {
        WorldMech_Math_0168(cur, use_world_mtx);
        if (cur->first_child != NULL) {
            WorldMech_TraverseFigureTree(cur->first_child, use_world_mtx);
        }
        if ((cur->flags & 0x800U) != 0U) {
            break;
        }
        cur = cur->next_sibling;
    }
}

void WorldMech_Leaf_0145(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    obj->callback(obj);
}

f32 WorldMech_Math_0146(f32 offset) {
    return WorldMech_Leaf_0147() + offset;
}

f32 WorldMech_Leaf_0147(void) {
    if (WorldMech_ReadS16Global(&gWorkMem_0445) == 2) {
        return 820.0f;
    }
    return 190.0f;
}

s32 WorldMech_Math_0148(void *node) {
    MechWaterObject *obj = node;
    MechWaterScrollData *scroll = obj->scroll_data;
    MechFigureNode *fig = obj->fig;
    s32 i;
    s32 phase;

    if (gGameState.stage_overlay_index == 0x2E) {
        scroll->color_r = gGameState.state_field_2B0C;
        scroll->color_g = gGameState.state_field_2B0D;
        scroll->color_b = gGameState.state_field_2B0E;
    } else {
        scroll->color_r = gGameState.state_field_007C;
        scroll->color_g = gGameState.state_field_007D;
        scroll->color_b = gGameState.state_field_007E;
    }

    for (i = 0; i < 2; i++) {
        scroll->u[i] = WorldMech_WrapUvCoord(scroll->u[i] + obj->scroll_u_vel[i]);
        scroll->v[i] = WorldMech_WrapUvCoord(scroll->v[i] + obj->scroll_v_vel[i]);
    }

    phase = (obj->wave_phase + 0x10) & 0xFFFF;
    obj->wave_phase = phase;
    scroll->alpha = (s16)((sins((u16)phase) / 512) + 0x80);
    fig->disp_result = WorldGen_Math_0127(scroll);
    return fig->disp_result;
}

f32 WorldMech_Leaf_0149(void *node) {
    MechWaterObject *obj = node;
    MechFigureNode *fig = obj->fig;
    f32 scale = (WorldMech_ReadS16Global(&gWorkMem_0445) == 2) ? 1.5f : 0.800000012f;

    fig->scale_z = scale;
    fig->scale_x = scale;
    return scale;
}

void * WorldMech_Leaf_0150(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    obj->state_depth += 1;
    WorldMech_DispatchState1581(obj);
    obj->state_depth -= 1;
    return NULL;
}

void * WorldMech_Math_0151(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechEntry *entry;
    MechFigureNode *fig;
    MechKeyframe *kf;
    u32 color_word;

    entry = WorldMech_Leaf_0161(obj);
    obj->mech_entry = entry;
    if (entry == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->sub_flags |= 0x900U;
    fig->param_40 = gGameState.state_field_2B14;
    fig->model_def = entry->model_def;
    memcpy(&color_word, &gGameState.state_field_2B0C, sizeof(color_word));
    fig->color_primary = color_word;
    memcpy(&color_word, &gGameState.state_field_007C, sizeof(color_word));
    fig->color_secondary = color_word;
    WorldGen_Leaf_0036(obj, fig);
    fig->model_data = WorldGen_Step_0104(fig->model_def, fig->param_40, 8);
    obj->state_64 = 0;

    if (entry->spawn_cfg != NULL) {
        if (CoreObj_Step_0067(obj, 0, 0x20U, 0) == 0) {
            obj->callback(obj);
            return NULL;
        }
    }

    kf = obj->mech_entry->keyframes;
    obj->keyframe_cursor = kf;
    obj->anim_timer = 0;
    obj->anim_duration = 0;
    obj->angle_accum = kf->angle_fp;
    obj->triggered = 0;
    obj->interact_ready = 0;
    obj->base_angle = fig->rot.x;
    WorldGen_Leaf_0039(obj);

    if ((gGameState.char_overlay_index == 2) && (gGameState.stage_overlay_index == 2)) {
        fig->rot.x = (s16)(obj->base_angle + (obj->keyframe_cursor->angle_fp / 256));
        CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
        WorldMech_DispatchState1581(obj);
        return NULL;
    }

    if ((obj->mech_entry->flag_id != 0U) && (CoreObj_Leaf_0106(gWorkMem_0431, obj->mech_entry->flag_id) != 0)) {
        fig->rot.x = (s16)(obj->base_angle + 0x1555);
        CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 2);
        CoreObj_Leaf_0047(&obj->state_slots, &obj->state_depth, 2);
        WorldMech_DispatchState1581(obj);
        return NULL;
    }

    if ((obj->mech_entry->world_flag != 0) && (WorldGen_Leaf_0134(obj->mech_entry->world_flag) != 0)) {
        fig->rot.x = (s16)(obj->base_angle + 0x1555);
        CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 2);
        CoreObj_Leaf_0047(&obj->state_slots, &obj->state_depth, 3);
        WorldMech_DispatchState1581(obj);
        return NULL;
    }

    fig->rot.x = (s16)(obj->base_angle + (obj->keyframe_cursor->angle_fp / 256));
    if (WorldMech_TrySpawnAttachment(obj, fig) == 0) {
        obj->callback(obj);
        return NULL;
    }

    CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
    WorldMech_DispatchState1581(obj);
    return NULL;
}

void * WorldMech_Leaf_0152(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechFigureNode *fig = obj->fig;

    if ((gGameState.char_overlay_index == 2) && (gGameState.stage_overlay_index == 2) && (obj->stage_params->slot_index == 0U)) {
        if (CoreObj_Leaf_0106(gWorkMem_0431, 0x43) == 0) {
            obj->interact_ready = 0;
            fig->flags |= CVL_FLAG_HIGH_BIT16;
            return NULL;
        }
    }

    fig->flags &= 0x7FFFU;
    CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
    WorldMech_DispatchState1581(obj);
    return NULL;
}

void * WorldMech_Leaf_0153(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechStageParams *stage_params = obj->stage_params;
    MechFigureNode *fig = obj->fig;
    void *raw = gStaticData_1582;
    MechStateFunc *table = raw;
    StageMechanismsZetaMechStateSlot *slot;

    if (WorldGen_Step_0034(obj, &stage_params->pos) != 0) {
        CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
        WorldMech_DispatchState1581(obj);
        return NULL;
    }

    if (obj->state_64 == -1) {
        obj->state_64 = 0;
        if ((gGameState.char_overlay_index == 2) && (gGameState.stage_overlay_index == 2)) {
            fig->rot.x = (s16)stage_params->init_angle;
            WorldMech_ResetKeyframeMotion(obj, fig);
            CoreObj_Leaf_0047(&obj->state_slots, &obj->state_depth, 0);
        } else {
            fig->rot.x = (s16)(obj->base_angle + 0x1555);
            CoreObj_Leaf_0047(&obj->state_slots, &obj->state_depth, 2);
        }
    }

    fig->color_primary = gWorkMem_0471;
    fig->color_secondary = gWorkMem_0410;
    obj->interact_ready = 0;
    obj->state_depth += 1;
    slot = &obj->state_slots[obj->state_depth];
    slot->step += 1;
    table[slot->state_id](obj);
    obj->state_depth -= 1;
    obj->triggered = 0;
    return NULL;
}

void WorldMech_Leaf_0154(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    obj->interact_ready = 1;
    if ((obj->state_64 == 6) || (obj->triggered == 1)) {
        obj->state_64 = 0;
        CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
    }
}

void WorldMech_Step_0155(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechFigureNode *fig = obj->fig;
    MechEntry *entry;

    if (obj->anim_timer < obj->anim_duration) {
        s32 next_angle = obj->angle_accum + obj->angle_step;

        obj->anim_timer += 1;
        obj->angle_accum = next_angle;
        fig->rot.x = (s16)(obj->base_angle + (next_angle / 256));
        return;
    }

    if ((obj->keyframe_cursor->sfx_flag == 1) && (gWorkMem_0494 != 7U) && (gWorkMem_0494 != 0x19U) && (gWorkMem_0494 != 0x36U) && (gWorkMem_0494 != 0x37U)) {
        Archive_Math_0176(0x118U, &fig->pos);
    }

    if (WorldMech_Leaf_0162(obj) != 0) {
        if ((WorldMech_ReadS16Global(&gWorkMem_0435) == 2) && (WorldMech_ReadS16Global(&gWorkMem_0445) == 2)) {
            obj->wait_timer = 0x96;
            CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 5);
            return;
        }

        entry = obj->mech_entry;
        if (entry->flag_id != 0U) {
            Bitset_SetBit(gWorkMem_0431, entry->flag_id);
            CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 2);
        } else {
            WorldGen_Leaf_0133(entry->world_flag);
            CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 3);
        }

        if (obj->mech_entry->spawn_cfg != NULL) {
            obj->next_sibling->callback(obj->next_sibling);
        }
    }
}

void WorldMech_Leaf_0156(s32 unused) {
    (void)unused;
}

void WorldMech_Step_0157(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    if (WorldGen_Leaf_0134(obj->mech_entry->world_flag) == 0) {
        CoreObj_Leaf_0039(&obj->state_slots, &obj->state_depth);
    }
}

void WorldMech_Math_0158(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechFigureNode *fig = obj->fig;
    MechStageParams *stage_params = obj->stage_params;

    fig->rot.x -= 0x111;
    if ((obj->base_angle - 0x1555) >= fig->rot.x) {
        fig->rot.x = (s16)stage_params->init_angle;
        WorldMech_ResetKeyframeMotion(obj, fig);
        if (WorldMech_TrySpawnAttachment(obj, fig) == 0) {
            obj->callback(obj);
            return;
        }
        CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 0);
    }
}

void WorldMech_Leaf_0159(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    obj->wait_timer -= 1;
    if (obj->wait_timer <= 0) {
        CoreObj_Leaf_0044(&obj->state_slots, &obj->state_depth, 4);
    }
}

void WorldMech_Leaf_0160(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    obj->callback(obj);
}

void * WorldMech_Leaf_0161(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechStageParams *stage_params = obj->stage_params;
    void *raw = NULL;
    MechEntry *table;

    switch (WorldMech_ReadS16Global(&gWorkMem_0445)) {
    case MECH_TABLE_SELECTOR_00:
        raw = gStaticData_1577;
        break;
    case MECH_TABLE_SELECTOR_02:
        raw = gStaticData_1578;
        break;
    case MECH_TABLE_SELECTOR_16:
        raw = gStaticData_1579;
        break;
    case MECH_TABLE_SELECTOR_41:
        raw = gStaticData_1580;
        break;
    default:
        return NULL;
    }

    table = raw;
    return &table[stage_params->slot_index];
}

s32 WorldMech_Leaf_0162(void *node) {
    StageMechanismsZetaMechObject *obj = node;
    MechKeyframe *next = obj->keyframe_cursor + 1;

    obj->keyframe_cursor = next;
    obj->angle_step = (next->angle_fp - obj->angle_accum) / (next->duration - obj->anim_timer);
    obj->anim_duration = next->duration;
    if ((next->angle_fp == 0) && (obj->keyframe_cursor->duration == 0)) {
        return 1;
    }
    return 0;
}

s32 WorldMech_Leaf_0163(void *node) {
    StageMechanismsZetaMechObject *obj = node;

    if (obj->interact_ready == 0) {
        return 0;
    }
    obj->triggered = 1;
    return 1;
}

s32 WorldMech_Leaf_0164(u8 id) {
    void *raw = gStaticData_1587;
    const u16 *table = raw;
    u16 target = id;

    while (*table != CVL_ID_NONE) {
        if (target == *table) {
            return 1;
        }
        table++;
    }
    return 0;
}

s32 WorldMech_Step_0165(void) {
    MechListNode *cur = gWorkMem_0318[0];
    s32 index = 0;

    gWorkMem_0338 = 0;
    gWorkMem_0339 = 0;
    while (cur != NULL) {
        StageMechanismsZetaMechObject *obj = cur->obj;

        if (obj != NULL) {
            u16 kind = obj->kind_id & 0x7FFU;

            if ((kind < 0x282U) || (kind >= 0x285U)) {
                MechFigureNode *fig = obj->fig;

                if (fig != NULL) {
                    gWorkMem_0352 = (u32)index;
                    WorldMech_Math_0168(fig, 0);
                    if (fig->first_child != NULL) {
                        if ((fig->sub_flags & 0x8000U) != 0U) {
                            WorldMech_Step_0166(fig->first_child);
                        } else {
                            WorldMech_Step_0167(fig->first_child);
                        }
                    }
                }
            }
        }
        cur = cur->next;
        index += 1;
    }
    return 0;
}

s32 WorldMech_Step_0166(void *node) {
    MechFigureNode *fig = node;

    WorldMech_TraverseFigureTree(fig, 1);
    return 0;
}

s32 WorldMech_Step_0167(void *node) {
    MechFigureNode *fig = node;

    WorldMech_TraverseFigureTree(fig, 0);
    return 0;
}

s32 WorldMech_Math_0168(void *node, s32 use_world_mtx) {
    MechFigureNode *fig = node;
    MechModelData *model_data = fig->model_data;
    MechCollisionManager *coll_mgr;
    u16 mesh_id;
    u16 entry_index;
    MechCollisionEntry *coll_entry;
    Vec3f pos;
    Vec3f scale_out;
    MechColliderInstance inst;
    void *raw_slots = &gWorkMem_0341;
    MechActiveSlot *const *slots_ptr = raw_slots;
    MechActiveSlot *slots = *slots_ptr;
    void *raw_refs = &gWorkMem_0340;
    MechActiveRef *const *refs_ptr = raw_refs;
    MechActiveRef *refs = *refs_ptr;

    if ((model_data == NULL) || ((fig->flags & 1U) == 0U)) {
        return 0;
    }

    mesh_id = model_data->mesh_id;
    if (mesh_id == 0U) {
        return 0;
    }

    coll_mgr = gWorkMem_0337;
    entry_index = coll_mgr->id_map[mesh_id - 1].entry_index;
    if (entry_index == CVL_ID_NONE) {
        return 0;
    }

    coll_entry = &coll_mgr->entries[entry_index];
    if (use_world_mtx == 0) {
        pos = fig->pos;
        inst.rot = fig->rot;
    } else {
        WorldMech_Math_0179(&fig->matrix, &pos, &inst.rot, &scale_out);
    }

    if ((inst.rot.x != 0) || (inst.rot.z != 0)) {
        inst.pos_scaled.x = (s16)(s32)(pos.x * 10.0f);
        inst.pos_scaled.y = (s16)(s32)(pos.y * 10.0f);
        inst.pos_scaled.z = (s16)(s32)(pos.z * 10.0f);
        inst.entry_index = entry_index;
        inst.active_flag = 1;
        WorldMech_Math_0169(&slots[gWorkMem_0338], coll_entry, &inst);
        refs[gWorkMem_0338].object_index = gWorkMem_0352;
        refs[gWorkMem_0338].slot = &slots[gWorkMem_0338];
        gWorkMem_0338 += 1;
    }
    return 0;
}
