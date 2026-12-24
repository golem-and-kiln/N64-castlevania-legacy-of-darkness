/*
 * World doors, gates, scrolling surface props, and linked moving platform
 * state machines for stage-specific geometry and barrier behavior.
 */

#include "game_api.h"
#include "world/doors_and_gates_iota.h"

u8 WorldDoor_Math_0234(void *node) {
    DoorScrollNode *obj = node;
    DoorCheckParams *data = obj->emb.data_ptr;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    void *raw_target = gGameState.state_field_2960;
    DoorTargetState *target = raw_target;
    u8 result = 0;

    if (data->mode == 0) {
        return 0;
    }

    if (data->mode != 1) {
        if (data->mode != 0 && CoreObj_Leaf_0106(&gWorkMem_0431, data->mode) != 0) {
            result = 1;
        }
        return result;
    }

    switch (gGameState.stage_overlay_index) {
    case DOOR_STAGE_OVL_3:
        switch (gGameState.char_overlay_index) {
        case DOOR_CHAR_SLOT_0:
        case DOOR_CHAR_SLOT_1:
            if (gGameState.state_field_2860 == 0) {
                result = 1;
            }
            break;
        case DOOR_CHAR_SLOT_2:
            if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x69) != 0) {
                obj->emb.flags_1A |= 0x200;
                result = 1;
            }
            break;
        case DOOR_CHAR_SLOT_3:
            obj->emb.flags_1A |= 0x200;
            result = 1;
            break;
        default:
            break;
        }
        break;
    case DOOR_STAGE_OVL_7:
        if (params->index >= 3) {
            if (CoreObj_Leaf_0106(&gWorkMem_0431, 0xAD) != 0) {
                obj->emb.flags_1A |= 0x200;
                result = 1;
            }
        } else {
            result = (u8)(WorldDoor_Leaf_0235(target->target_pos, data->pos_a, data->pos_b) & 0xFF);
        }
        break;
    case DOOR_STAGE_OVL_17:
        if (WorldDoor_Leaf_0235(target->target_pos, data->pos_a, data->pos_b) != 0) {
            result = 1;
        } else {
            result = 2;
        }
        break;
    case DOOR_STAGE_OVL_20:
        break;
    default:
        result = (u8)(WorldDoor_Leaf_0235(target->target_pos, data->pos_a, data->pos_b) & 0xFF);
        break;
    }

    return result;
}

s32 WorldDoor_Leaf_0235(f32 target, f32 first, f32 second) {
    f32 diff_first;
    f32 diff_second;
    s32 is_closer = 0;

    if (first < target) {
        diff_first = target - first;
    } else {
        diff_first = -(target - first);
    }

    if (second < target) {
        diff_second = target - second;
    } else {
        diff_second = -(target - second);
    }

    if (diff_second < diff_first) {
        is_closer = 1;
    }

    return is_closer;
}

s32 WorldDoor_Leaf_0236(void *node) {
    DoorScrollNode *obj = node;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    DoorCheckParams *data = obj->emb.data_ptr;
    s32 result = 0;

    if (data->mode == 0) {
        return 0;
    }

    if (data->mode != 1) {
        s32 flag_set = 0;
        if (data->mode != 0) {
            flag_set = CoreObj_Leaf_0106(&gWorkMem_0431, data->mode);
        }
        if (flag_set != 0) {
            return 1;
        }
        return 2;
    }

    switch (gGameState.stage_overlay_index) {
    case DOOR_STAGE_OVL_3:
        switch (gGameState.char_overlay_index) {
        case DOOR_CHAR_SLOT_0:
        case DOOR_CHAR_SLOT_1:
            if (obj->emb.flags_1A & 1) {
                result = (gGameState.state_field_2860 != 0) ? 1 : 2;
            } else {
                result = (gGameState.state_field_2860 == 0) ? 1 : 2;
            }
            break;
        case DOOR_CHAR_SLOT_2:
            if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x69) != 0) {
                obj->emb.flags_1A |= 0x20;
                result = 1;
            } else {
                result = 2;
            }
            break;
        case DOOR_CHAR_SLOT_3:
            obj->emb.flags_1A |= 0x20;
            result = 1;
            break;
        default:
            break;
        }
        break;
    case DOOR_STAGE_OVL_7:
        if (params->index >= 3) {
            if (CoreObj_Leaf_0106(&gWorkMem_0431, 0xAD) != 0 && gGameState.state_field_2B38 == 0) {
                result = 2;
                obj->emb.counter_18 += 1;
                if (((s32)params->index * -15 + 75) < (s32)obj->emb.counter_18) {
                    result = 1;
                    obj->emb.flags_1A |= 0x200;
                }
                if (params->index == 3) {
                    if (obj->emb.counter_18 == 1) {
                        Archive_Step_0184(8);
                    }
                    if (obj->emb.counter_18 == 0x1D) {
                        Archive_Step_0228(0x1D);
                    }
                }
            } else {
                result = 2;
            }
        }
        break;
    case DOOR_STAGE_OVL_20:
        if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x17D) != 0) {
            obj->emb.flags_1A &= 0xFFEF;
        } else {
            obj->emb.flags_1A |= 0x10;
        }
        break;
    default:
        break;
    }

    return result;
}

void *WorldDoor_Leaf_0237(void *node) {
    DoorScrollNode *obj = node;
    void *raw_tbl = &gStaticData_1491;
    const DoorStateFn *state_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlotV2 *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->step += 1;
    state_tbl[slot->state_id](obj);
    obj->state_depth -= 1;
    return NULL;
}

void *WorldDoor_Step_0238(void *node) {
    DoorScrollNode *obj = node;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    void *work_handle = NULL;
    DoorFigureNode *fig;
    DoorMeshState *mesh;
    void *raw_tbl = &gStaticData_1491;
    const DoorStateFn *state_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlotV2 *slot;
    u32 rgba;
    u32 color_word;

    memcpy(&work_handle, &gWorkMem_0319, sizeof(work_handle));
    fig = CoreObj_Math_0131(0x2001, work_handle);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->flags |= 0x400;
    fig->flags |= 0x100;
    fig->flags |= 0x4000;
    fig->asset_arg = gGameState.state_field_2B14;

    switch (gGameState.stage_overlay_index) {
    case DOOR_STAGE_OVL_0: {
        void *raw = &gStageOvlData_064;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_3: {
        void *raw = &gStageOvlData_035;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_6: {
        void *raw = &gStageOvlData_055;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_7: {
        void *raw = &gStageOvlData_056;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_8: {
        void *raw = &gStageOvlData_026;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_16: {
        void *raw = &gStageOvlData_044;
        obj->emb.stage_entry = raw;
        break;
    }
    case DOOR_STAGE_OVL_18: {
        void *raw = &gStageOvlData_045;
        obj->emb.stage_entry = raw;
        break;
    }
    case DOOR_STAGE_OVL_28: {
        void *raw = &gStageOvlData_020;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_30: {
        void *raw = &gStageOvlData_002;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    case DOOR_STAGE_OVL_31: {
        u16 idx = params->index;
        if (idx < 6) {
            void *raw = &gStageOvlData_027;
            obj->emb.stage_entry = raw;
        } else if (idx < 10) {
            void *raw = &gStageOvlData_028;
            obj->emb.stage_entry = raw;
        } else if (idx < 14) {
            void *raw = &gStageOvlData_029;
            obj->emb.stage_entry = raw;
        } else if (idx < 16) {
            void *raw = &gStageOvlData_030;
            obj->emb.stage_entry = raw;
        } else if (idx == 16) {
            void *raw = &gStageOvlData_031;
            obj->emb.stage_entry = raw;
        } else if (idx == 17) {
            void *raw = &gStageOvlData_033;
            obj->emb.stage_entry = raw;
        } else if (idx >= 18 && idx < 21) {
            void *raw = &gStageOvlData_034;
            obj->emb.stage_entry = raw;
        }
        break;
    }
    case DOOR_STAGE_OVL_32: {
        u16 idx = params->index;
        if (idx == 0) {
            void *raw = &gStageOvlData_012;
            obj->emb.stage_entry = raw;
        } else if (idx == 1) {
            void *raw = &gStageOvlData_013;
            obj->emb.stage_entry = raw;
        } else if (idx >= 2 && idx < 4) {
            void *raw = &gStageOvlData_014;
            obj->emb.stage_entry = raw;
        } else if (idx == 4) {
            void *raw = &gStageOvlData_015;
            obj->emb.stage_entry = raw;
        } else if (idx >= 5 && idx < 9) {
            void *raw = &gStageOvlData_016;
            obj->emb.stage_entry = raw;
        } else if (idx >= 9 && idx < 11) {
            void *raw = &gStageOvlData_017;
            obj->emb.stage_entry = raw;
        } else if (idx == 11) {
            void *raw = &gStageOvlData_018;
            obj->emb.stage_entry = raw;
        }
        break;
    }
    case DOOR_STAGE_OVL_39: {
        void *raw = &gStageOvlData_063;
        DoorStageEntry *entries = raw;
        obj->emb.stage_entry = &entries[params->index];
        break;
    }
    default:
        obj->callback(obj);
        return NULL;
    }

    memcpy(&fig->matrix_word, &gGameState.state_field_2B0C, sizeof(fig->matrix_word));
    fig->alpha_1F = 0xFF;
    memcpy(&fig->color_word, &gGameState.state_field_007C, sizeof(fig->color_word));

    WorldGen_Leaf_0036(obj, fig);

    fig->asset_ptr = obj->emb.stage_entry->asset_ptr;
    obj->emb.flags_14 = obj->emb.stage_entry->flags;
    obj->emb.saved_callback = obj->callback;
    obj->callback = WorldDoor_Step_0240;

    if (obj->emb.flags_14 & 0x100) {
        fig->anim_ptr = WorldGen_Step_0104(fig->asset_ptr, fig->asset_arg, 8);
    } else {
        void *hit = WorldGen_Step_0103(fig->asset_ptr, fig->asset_arg);
        if (hit != NULL) {
            obj->col_ctx = hit;
            obj->flags_00 |= 0x1000;
        }
        fig->anim_ptr = WorldGen_Step_0104(fig->asset_ptr, fig->asset_arg, 1);
        WorldGen_Step_0123(obj);
    }

    mesh = WorldGen_Step_0128(obj, &obj->emb.stage_entry->mesh_desc, 0xA);
    obj->emb.data_ptr = mesh;
    if (mesh == NULL) {
        obj->callback(obj);
        return NULL;
    }

    rgba = obj->emb.stage_entry->packed_rgba;
    mesh->r = (u8)((rgba >> 24) & 0xFFU);
    mesh->g = (u8)((rgba >> 16) & 0xFFU);
    mesh->alpha = 0x80;
    mesh->b = (u8)((rgba >> 8) & 0xFFU);

    if (obj->emb.flags_14 & 0x200) {
        fig->type_id |= 0x200;
    }

    mesh->attr = (s16)(rgba & 0xFFU);
    fig->model_id = WorldGen_Math_0127(mesh);

    if (obj->emb.flags_14 & 1) {
        obj->emb.state_10 = 2;
        gWorkMem_0479 = 3;
    }

    if (obj->params != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->step += 1;
    state_tbl[slot->state_id](obj);
    (void)color_word;
    return NULL;
}

void WorldDoor_Math_0239(void *node) {
    DoorScrollNode *obj = node;
    DoorFigureNode *fig = obj->fig;
    DoorMeshState *mesh = obj->emb.data_ptr;
    void *raw_scales = &gStaticData_1490;
    const DoorWaveScale *scales = raw_scales;
    f32 scale_x;
    f32 scale_y;
    s32 i;

    memcpy(&fig->color_word, &gGameState.state_field_007C, sizeof(fig->color_word));

    if (!(obj->emb.flags_14 & 0x400) && WorldGen_Step_0034(obj, &obj->params->pos) != 0) {
        obj->callback(obj);
        return;
    }

    scale_x = (f32)(1 << mesh->shift_x);
    scale_y = (f32)(1 << mesh->shift_y);

    for (i = 0; i < 2; i++) {
        if (obj->emb.flags_14 & (0x10 << i)) {
            u16 angle = (u16)(((obj->emb.phase >> 3) + (i << 15)) & 0xFFFF);
            f64 base_x = (f64)scales[i].x;
            f64 base_y = (f64)scales[i].y;

            mesh->u[i] = (f32)(base_x + ((f64)coss(angle) / 32768.0) * base_x);
            mesh->v[i] = (f32)(base_y + ((f64)sins(angle) / 32768.0) * base_y);
        } else {
            const DoorStageEntry *entry = obj->emb.stage_entry;
            f32 time_f = (f32)(u16)gGameState.state_field_052C;

            mesh->u[i] = WorldGen_Leaf_0143(entry->uv_u[i] * time_f, scale_x);
            mesh->v[i] = WorldGen_Leaf_0143(entry->uv_v[i] * time_f, scale_y);
        }
    }

    obj->emb.phase = (s32)(u16)gGameState.state_field_052C * 0x444;
    mesh->alpha = (s16)((sins((u16)(obj->emb.phase & 0xFFFF)) / 1024) + 0x80);

    if (!(obj->emb.flags_14 & 1)) {
        fig->model_id = WorldGen_Math_0127(mesh);
        return;
    }

    {
        f32 alpha_f = 232.0f + (((f32)sins(((u16)gGameState.state_field_052C << 9) & 0xFFFF) / 32768.0f) * 23.0f);
        u32 base_color;
        u32 packed_color;
        void *color_arg = NULL;
        u8 ch;
        void *raw_dst = &gStaticData_1489;
        void *raw_src = &gWorkMem_0323;
        DoorEffectPacket *dst_pkt = raw_dst;
        const DoorEffectPacket *src_pkt = raw_src;
        u16 val_18;
        u16 val_1A;
        f32 glow_f;
        s32 glow_byte;
        s32 glow_sub;
        s32 glow_rgba;

        obj->emb.alpha_12 = (s16)((u32)alpha_f & 0xFFU);
        ch = (u8)(obj->emb.alpha_12 & 0xFF);
        mesh->r = ch;
        mesh->g = ch;
        mesh->b = ch;

        memcpy(&base_color, &gGameState.state_field_2B0C, sizeof(base_color));
        packed_color = ((u32)obj->emb.alpha_12 << 24) | (base_color & 0xFFFFFFU);

        fig->model_id = WorldGen_Math_0127(mesh);
        memcpy(&color_arg, &packed_color, sizeof(packed_color));
        WorldGen_Leaf_0186(color_arg);

        *dst_pkt = *src_pkt;
        val_18 = dst_pkt->val_18;
        val_1A = dst_pkt->val_1A;

        glow_f = (((f32)sins(((u16)gGameState.state_field_052C << 9) & 0xFFFF) / 32768.0f) * 64.0f) + 191.0f;
        glow_byte = (s32)((u32)glow_f & 0xFFU);
        glow_sub = (glow_byte >> 3) + 0x3F;
        glow_rgba = (glow_byte << 24) | (glow_sub << 16) | (glow_sub << 8) | 0xFF;
        WorldGen_Leaf_0190(glow_rgba, (s16)val_18, (s16)val_1A);
    }
}

void WorldDoor_Step_0240(void *node) {
    DoorScrollNode *obj = node;

    if (!(obj->emb.flags_14 & 0x100)) {
        WorldGen_Leaf_0125(obj);
    }
    obj->emb.saved_callback(obj);
}

void *WorldDoor_Leaf_0241(void *node) {
    DoorMoveNode *obj = node;
    void *raw_tbl = &gStaticData_1495;
    const DoorStateFn *state_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlotV2 *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->step += 1;
    state_tbl[slot->state_id](obj);
    obj->state_depth -= 1;
    return NULL;
}

void WorldDoor_Leaf_0242(void *node) {
    DoorMoveNode *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x58, 0) == 0) {
        obj->callback(obj);
        return;
    }

    obj->flags_02 |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *WorldDoor_Math_0243(void *node) {
    DoorMoveNode *obj = node;
    DoorMoveWorkBlock *work_base = obj->work;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    DoorMoveWorkBody *work;
    void *work_handle = NULL;
    DoorFigureNode *fig;
    DoorRouteEntry *route;
    void *raw_tbl = &gStaticData_1495;
    const DoorStateFn *state_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlotV2 *slot;
    s32 i;

    memcpy(&work_handle, &gWorkMem_0319, sizeof(work_handle));
    fig = CoreObj_Math_0131(1, work_handle);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x100;
    fig->flags |= 0x800;
    fig->asset_arg = gGameState.state_field_2B14;

    work = &work_base->body;
    switch (gGameState.stage_overlay_index) {
    case DOOR_STAGE_OVL_1: {
        void *raw = &gWorkMem_0530;
        DoorRouteEntry *routes = raw;
        work->route = &routes[params->index];
        break;
    }
    case DOOR_STAGE_OVL_0X20: {
        void *raw = &gWorkMem_0526;
        DoorRouteEntry *routes = raw;
        work->route = &routes[params->index];
        break;
    }
    case DOOR_STAGE_OVL_0X24: {
        void *raw = &gWorkMem_0533;
        DoorRouteEntry *routes = raw;
        work->route = &routes[params->index];
        break;
    }
    case DOOR_STAGE_OVL_0X2A: {
        void *raw = &gWorkMem_0532;
        DoorRouteEntry *routes = raw;
        work->route = &routes[params->index];
        break;
    }
    default:
        obj->callback(obj);
        return NULL;
    }

    route = work->route;
    fig->asset_ptr = route->model_ref;
    work->flags = route->flags;
    memcpy(&fig->matrix_word, &gGameState.state_field_2B0C, sizeof(fig->matrix_word));
    memcpy(&fig->color_word, &gGameState.state_field_007C, sizeof(fig->color_word));

    Archive_Leaf_0097(&fig->pos, &route->pos_a);
    fig->rot_x = (s16)params->rot_x_init;
    fig->rot_y = (s16)params->rot_y_init;
    obj->flags_00 |= 0x1000;

    obj->col_ctx = WorldGen_Step_0103(fig->asset_ptr, fig->asset_arg);
    fig->anim_ptr = WorldGen_Step_0104(fig->asset_ptr, fig->asset_arg, 1);
    WorldGen_Step_0123(obj);

    obj->flags_00 |= 0x800;
    obj->callback_60 = WorldDoor_Step_0252;

    work->timer = (f32)(route->duration_b * 30);
    if (route->random_delay != 0) {
        s32 frame_mod = (s32)((u16)gWorkMem_0421 & 0xFFU);
        work->timer = (f32)frame_mod + (((f32)route->random_delay / 30.0f) * 30.0f);
    }

    work->duration = WorldGen_Math_0148(&route->pos_a, &route->pos_b);

    for (i = 0; i < 2; i++) {
        u8 link = route->link_ids[i];
        if (link != 0xFE) {
            if (link != 0xFF) {
                work->flags |= 0x800;
                work->flags |= 0x200;
            }
        } else {
            work->flags |= 0x800;
        }
    }

    if (work->flags & 0x800) {
        if (WorldDoor_Leaf_0253(obj) == 0) {
            obj->callback(obj);
            return NULL;
        }
    } else {
        work->flags_ptr = NULL;
    }

    work->sub.state_08 = 0;
    work->sub.type_0C = 0x29E;
    work->sub.fig = fig;
    EnemyCore_Leaf_0111(&work->sub);

    work->saved_callback = obj->callback;
    obj->callback = WorldDoor_Step_0250;

    if (obj->params != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    if (work->flags & 0x200) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return NULL;
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
    slot = &obj->state_stack[obj->state_depth];
    slot->step += 1;
    state_tbl[slot->state_id](obj);
    return NULL;
}

void *WorldDoor_Leaf_0244(void *node) {
    DoorMoveNode *obj = node;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    DoorMoveWorkBody *work = &obj->work->body;
    void *raw_tbl = &gStaticData_1495;
    const DoorStateFn *state_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlotV2 *slot;
    s32 i;

    for (i = 0; i < 2; i++) {
        u8 link_id = work->route->link_ids[i];
        if (link_id != 0xFF && link_id != 0xFE) {
            DoorMoveNode *other = WorldGen_Step_0137(0x1C4, link_id);
            DoorMoveWorkBlock *other_base;
            DoorMoveWorkBody *other_work;
            u8 self_id;

            work->linked[i] = other;
            if (other == NULL) {
                return NULL;
            }
            other_base = other->work;
            if (other_base == NULL) {
                return NULL;
            }
            other_work = &other_base->body;
            if (other_work->route == NULL) {
                return NULL;
            }
            self_id = (u8)(params->index & 0xFF);
            if (self_id == other_work->route->link_ids[0]) {
                other_work->linked[0] = obj;
            }
            if (self_id == other_work->route->link_ids[1]) {
                other_work->linked[1] = obj;
            }
        }
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
    slot = &obj->state_stack[obj->state_depth];
    slot->step += 1;
    state_tbl[slot->state_id](obj);
    return NULL;
}

void *WorldDoor_Step_0245(void *node) {
    DoorMoveNode *obj = node;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    DoorMoveWorkBlock *work_base = obj->work;
    DoorMoveWorkBody *work = &work_base->body;
    DoorFigureNode *fig = obj->fig;
    s32 hit_a = WorldGen_Step_0034(obj, &work->route->pos_a);
    s32 hit_b = WorldGen_Step_0034(obj, &work->route->pos_b);

    if (hit_a != 0 && hit_b != 0) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&fig->matrix_word, &gGameState.state_field_2B0C, sizeof(fig->matrix_word));
    memcpy(&fig->color_word, &gGameState.state_field_007C, sizeof(fig->color_word));

    WorldGen_Leaf_0159(fig, &work->pos);

    if (params->rot_x_init != 0) {
        void *raw_tbl = &gStaticData_1497;
        const DoorStateFn *state_tbl = raw_tbl;
        DoorsAndGatesDoorStateSlotV2 *slot;

        obj->state_depth += 1;
        slot = &obj->state_stack[obj->state_depth];
        slot->step += 1;
        state_tbl[slot->state_id](obj);
        obj->state_depth -= 1;
    } else {
        void *raw_tbl = &gStaticData_1496;
        const DoorStateFn *state_tbl = raw_tbl;
        DoorsAndGatesDoorStateSlotV2 *slot;

        obj->state_depth += 1;
        slot = &obj->state_stack[obj->state_depth];
        slot->step += 1;
        state_tbl[slot->state_id](obj);
        obj->state_depth -= 1;
    }

    if (work->flags & 0x800) {
        if (work->flags & 0x100) {
            WorldDoor_Math_0255(obj);
        } else {
            *work->flags_ptr &= 0xF0FF;
        }
    }

    work->flags &= 0xEFFF;
    return NULL;
}

void WorldDoor_Math_0246(void *node) {
    DoorMoveNode *obj = node;
    DoorMoveWorkBlock *work_base = obj->work;

    if (WorldDoor_Leaf_0256(obj) == 0) {
        DoorMoveWorkBody *work = &work_base->body;
        work->timer = (f32)((f64)work->timer - 1.0);
        work->flags &= 0xFEFF;
        if (!((f64)work->timer > 0.0)) {
            work->timer = 0.0f;
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void WorldDoor_Math_0247(void *node) {
    DoorMoveNode *obj = node;
    DoorsAndGatesDoorSpawnParamsV2 *params = obj->params;
    DoorMoveWorkBlock *work_base = obj->work;
    DoorFigureNode *fig = obj->fig;
    DoorMoveWorkBody *work = &work_base->body;
    f32 step = work->route->speed / 30.0f;

    WorldDoor_Leaf_0251(obj, step);
    work->timer += step;
    WorldDoor_Leaf_0254(obj);

    if (gGameState.stage_overlay_index == 0x2A) {
        void *player = NULL;
        memcpy(&player, &gGameState.state_field_2B6C, sizeof(player));
        if (PlayerCore_Math_0113(player, &params->pos, 40.0f) != 0) {
            WorldDoor_Leaf_0259(obj);
        } else {
            WorldDoor_Leaf_0260(obj);
        }
    } else {
        WorldDoor_Leaf_0259(obj);
    }

    if ((work->flags & 0x10) && CoreObj_Leaf_0102(0x20) == 0) {
        WorldDoor_Leaf_0257(obj);
    }

    if (work->duration < work->timer) {
        s32 i;

        if (work->flags & 0x2000) {
            Archive_Leaf_0097(&fig->pos, &work->route->pos_a);
            work->timer = (f32)(work->route->duration_b * 30);
        } else {
            Archive_Leaf_0097(&fig->pos, &work->route->pos_b);
            work->timer = (f32)(work->route->duration_a * 30);
        }

        if (work->flags & 0x2000) {
            work->flags &= 0xDFFF;
        } else {
            work->flags |= 0x2000;
        }

        work->flags &= 0xFEFF;
        if (work->flags & 0x10) {
            for (i = 0; i < 3; i++) {
                WorldDoor_Leaf_0257(obj);
            }
        }

        WorldDoor_Leaf_0260(obj);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0248(void *node) {
    DoorMoveNode *obj = node;
    DoorMoveWorkBody *work = &obj->work->body;

    work->flags &= 0xFEFF;
    work->timer = (f32)((f64)work->timer - 1.0);

    if (!((f64)work->timer > 0.0) && (((u16)gWorkMem_0421 & 0x1FU) == 0)) {
        work->timer = 0.0f;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
}

s32 WorldDoor_Leaf_0249(void *node) {
    DoorMoveNode *obj = node;
    DoorFigureNode *fig = obj->fig;

    if (gGameState.state_field_0552 & 0x800) {
        fig->pos.z = (f32)((f64)fig->pos.z + 0.5);
    }
    if (gGameState.state_field_0552 & 0x400) {
        fig->pos.z = (f32)((f64)fig->pos.z - 0.5);
    }
    if (gGameState.state_field_0552 & 0x100) {
        fig->pos.x = (f32)((f64)fig->pos.x + 0.5);
    }
    if (gGameState.state_field_0552 & 0x200) {
        fig->pos.x = (f32)((f64)fig->pos.x - 0.5);
    }
    if (gGameState.state_field_0552 & 8) {
        fig->pos.y = (f32)((f64)fig->pos.y + 0.5);
    }
    if (gGameState.state_field_0552 & 4) {
        fig->pos.y = (f32)((f64)fig->pos.y - 0.5);
    }
    if (gGameState.state_field_0552 & 1) {
        fig->rot_y += 1;
    }
    if (gGameState.state_field_0552 & 2) {
        fig->rot_y -= 1;
    }

    return 0;
}

void WorldDoor_Step_0250(void *node) {
    DoorMoveNode *obj = node;
    DoorMoveWorkBody *work = &obj->work->body;
    s32 i;

    if (work->flags & 0x200) {
        for (i = 0; i < 2; i++) {
            DoorMoveNode *other = work->linked[i];
            if (other != NULL) {
                DoorMoveWorkBlock *other_base = other->work;
                if (other_base != NULL) {
                    DoorMoveWorkBody *other_work = &other_base->body;
                    if (obj == other_work->linked[0]) {
                        other_work->linked[0] = NULL;
                    }
                    if (obj == other_work->linked[1]) {
                        other_work->linked[1] = NULL;
                    }
                    work->linked[i] = NULL;
                }
            }
        }
    }

    if (work->flags_ptr != NULL) {
        Flags_SetHighBit16(work->flags_ptr);
    }

    WorldGen_Leaf_0125(obj);
    WorldDoor_Leaf_0260(obj);
    EnemyCore_Leaf_0112(&work->sub);
    work->saved_callback(obj);
}
