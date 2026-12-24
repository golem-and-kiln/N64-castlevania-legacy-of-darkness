/* Moving doors, gates, portal VFX, audio proximity, and brazier controllers. */
#include "game_api.h"
#include "world/doors_and_gates_kappa.h"

s32 WorldDoor_Leaf_0251(void *node, f32 step) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorModel *model = door->model;
    WorldDoorSegment *seg = track->segment;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 ratio;

    if (track->flags & 0x2000) {
        dx = seg->pos_a.x - seg->pos_b.x;
        dy = seg->pos_a.y - seg->pos_b.y;
        dz = seg->pos_a.z - seg->pos_b.z;
    } else {
        dx = seg->pos_b.x - seg->pos_a.x;
        dy = seg->pos_b.y - seg->pos_a.y;
        dz = seg->pos_b.z - seg->pos_a.z;
    }

    if (track->total_length == 0.0f) {
        ratio = 0.0f;
    } else {
        ratio = step / track->total_length;
    }

    model->pos.x += dx * ratio;
    model->pos.y += dy * ratio;
    model->pos.z += dz * ratio;
    return 0;
}

s32 WorldDoor_Step_0252(void *node, void *context) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;

    track->flags |= 0x1000;
    return WorldGen_Leaf_0157(door->model, context, &track->anchor_pos);
}

s32 WorldDoor_Leaf_0253(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorVfx *vfx;
    void *presets_raw = gStaticData_1492;
    const WorldDoorVfxPreset *presets = presets_raw;
    const WorldDoorVfxPreset *preset;
    u16 flags;

    vfx = GfxVfx_Step_0012(door->model, 1, 0x900);
    if (vfx == NULL) {
        return 0;
    }

    track->vfx = vfx;
    vfx->mode = 2;
    vfx->duration = 0x3E8;
    flags = vfx->render_flags & 0xFFFCU;
    vfx->render_flags = flags;
    flags |= 3;
    vfx->render_flags = flags;
    flags &= 0xF9FFU;
    vfx->render_flags = flags;
    vfx->render_flags = flags | 0x400;

    preset = &presets[track->flags & 0xF];
    vfx->size_x = (f32)preset->size_x;
    vfx->size_y = (f32)preset->size_y;
    vfx->param_a = preset->param_a;
    vfx->param_b = preset->param_b;
    vfx->param_c = preset->param_c;
    vfx->offset_x = (f32)preset->offset_x;
    vfx->offset_y = (f32)preset->offset_y;
    vfx->offset_z = (f32)preset->offset_z;
    return 1;
}

s32 WorldDoor_Leaf_0254(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorModel *model = door->model;
    WorldDoorModel *player_model = NULL;
    WorldDoorTrackObject *endpoint;
    void *dists_raw = gStaticData_1494;
    const u16 *dists = dists_raw;
    u16 flags;
    s32 dir;
    s32 variant;
    f32 endpoint_dist;

    memcpy(&player_model, &gWorkMem_0460, sizeof(player_model));
    if (WorldGen_Math_0148(&model->pos, &player_model->pos) > 100.0f) {
        return 0;
    }

    flags = track->flags;
    dir = (flags & 0x2000) ? 1 : 0;

    if (track->segment->endpoint_state[dir] == 0xFE) {
        if ((track->total_length - track->cur_progress) < 8.0f) {
            track->flags = flags | 0x100;
        }
        return 0;
    }

    if (flags & 0x1000) {
        return 0;
    }

    endpoint = track->endpoints[dir];
    if (endpoint == NULL) {
        return 0;
    }

    if (endpoint->model != NULL) {
        endpoint_dist = WorldGen_Math_0148(&model->pos, &endpoint->model->pos);
        flags = track->flags;
    } else {
        endpoint_dist = kFloatConst_0054;
    }

    variant = flags & 0xF;
    if (variant <= 0) {
        u16 limit = dists[variant * 9];
        if (endpoint_dist < (f32)limit) {
            track->flags = flags | 0x100;
        }
    }
    return 0;
}

s32 WorldDoor_Math_0255(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorSpawnInfo *spawn_info = door->spawn_info;
    WorldDoorModel *model = door->model;
    WorldDoorVfx *vfx = track->vfx;
    void *offsets_raw = gStaticData_1493;
    const s16 *offsets = offsets_raw;
    Vec3f delta;
    Vec3f dir_vec;
    Vec3f facing_vec;
    s16 angle_offset = 0;
    s32 variant;
    u16 yaw;

    variant = (track->flags & 0xF) & 0xFF;
    if (variant <= 0) {
        angle_offset = offsets[variant * 9];
    }

    Archive_Leaf_0096(&delta, &model->pos, &track->anchor_pos);
    Archive_Math_0102(&dir_vec, &delta);

    yaw = (u16)(spawn_info->yaw - 0x4000);
    facing_vec.x = (f32)sins(yaw) / 32768.0f;
    facing_vec.y = 0.0f;
    facing_vec.z = (f32)coss(yaw) / 32768.0f;

    if (Archive_Leaf_0103(&dir_vec, &facing_vec) < 0.0f) {
        angle_offset = (s16)(-angle_offset);
    }

    vfx->offset_x = (f32)angle_offset;
    vfx->active_flags |= 0xF00;
    return 0;
}

s32 WorldDoor_Leaf_0256(void *node) {
    (void)node;
    if ((gGameState.stage_overlay_index == 0x20) && !(gGameState.state_field_2858 & 0x40)) {
        return 1;
    }
    return 0;
}

void WorldDoor_Leaf_0257(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorSpawnInfo *spawn_info = door->spawn_info;
    Vec3f pos;
    Vec3f scale;
    s32 color;
    s16 mode = 0;
    void *sprite;
    void *cb_ptr = NULL;
    WorldDoorStateFn cb = WorldDoor_Leaf_0258;

    memcpy(&mode, &gWorkMem_0445, sizeof(mode));

    switch (mode) {
    case DOOR_WORK_MODE_32: {
        u32 r1 = (u32)CoreObj_Leaf_0102(2);
        u32 r2 = (u32)CoreObj_Leaf_0102(0x32);
        pos.x = kFloatConst_0055;
        pos.y = (f32)(((f64)r1 * 20.0) + 17.0);
        pos.z = (f32)((f64)(f32)r2 + 185.0);
        color = (s32)0xA0A0A0FFU;
        break;
    }
    case DOOR_WORK_MODE_36:
        if (spawn_info->variant == 3) {
            u32 r1 = (u32)CoreObj_Leaf_0102(2);
            u32 r2 = (u32)CoreObj_Leaf_0102(0x1E);
            pos.x = (f32)((f64)track->segment->pos_a.x + 5.0);
            pos.y = (f32)(((f64)r1 * 7.0) + (f64)track->segment->pos_a.y);
            pos.z = (f32)((f64)(track->segment->pos_a.z - (f32)r2) + 15.0);
        } else {
            u32 r1 = (u32)CoreObj_Leaf_0102(0x1E);
            u32 r2 = (u32)CoreObj_Leaf_0102(2);
            pos.x = track->segment->pos_a.x - (f32)r1;
            pos.y = (f32)(((f64)r2 * 7.0) + (f64)track->segment->pos_a.y);
            pos.z = (f32)((f64)track->segment->pos_a.z + 5.0);
        }
        color = 0x574630FF;
        break;
    case DOOR_WORK_MODE_42: {
        u32 r1 = (u32)CoreObj_Leaf_0102(0x28);
        u32 r2 = (u32)CoreObj_Leaf_0102(2);
        pos.x = (f32)((f64)(track->segment->pos_a.x - (f32)r1) + 15.0);
        pos.y = (f32)(((f64)r2 * 18.0) + (f64)track->segment->pos_a.y);
        pos.z = (f32)((f64)track->segment->pos_a.z - 5.0);
        color = 0x603030FF;
        break;
    }
    default:
        return;
    }

    sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20000000);
    if (sprite != NULL) {
        scale.x = 3.0f;
        scale.y = 3.0f;
        scale.z = 3.0f;
        UiSprite_Math_0138(sprite, &scale, 0x2000);
        UiSprite_Step_0144(sprite, color, 0x800);
        UiSprite_Step_0147(sprite, 0xF);
        memcpy(&cb_ptr, &cb, sizeof(cb_ptr));
        UiSprite_Step_0152(sprite, cb_ptr);
    }
}

void WorldDoor_Leaf_0258(void *sprite) {
    Vec3f scale;
    s32 color;

    if (sprite != NULL) {
        color = UiSprite_Step_0143(sprite, 0x800);
        if (color & 0xFF) {
            color -= 2;
        }
        UiSprite_Step_0144(sprite, color, 0x800);
        scale.x = kFloatConst_0056;
        scale.y = kFloatConst_0056;
        scale.z = kFloatConst_0056;
        UiSprite_Math_0138(sprite, &scale, 0x2000);
    }
}

void WorldDoor_Leaf_0259(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;
    WorldDoorModel *model = door->model;

    if (Archive_Step_0220(track->sfx_handle) != 0) {
        WorldDoorModel *player_model = NULL;
        f32 dy;
        f32 abs_dy;

        Archive_Step_0218(track->sfx_handle, &model->pos);
        memcpy(&player_model, &gWorkMem_0460, sizeof(player_model));
        dy = player_model->pos.y - model->pos.y;
        abs_dy = (player_model->pos.y < model->pos.y) ? -dy : dy;
        if ((f64)abs_dy < 100.0) {
            Archive_Math_0214(track->sfx_handle, 10.0f, 300.0f - (abs_dy * 2.0f));
        } else {
            Archive_Math_0214(track->sfx_handle, 10.0f, 0.0f);
        }
    }

    if (track->cur_state != track->prev_state) {
        if (Archive_Step_0220(track->sfx_handle) != 0) {
            Archive_Step_0211(track->sfx_handle);
        }
        track->sfx_handle = 0;
        return;
    }

    if (Archive_Step_0220(track->sfx_handle) == 0) {
        switch (track->cur_state) {
        case DOOR_SFX_STATE_0:
            track->sfx_id = 0x29E;
            break;
        case DOOR_SFX_STATE_1:
            track->sfx_id = 0x29F;
            break;
        case DOOR_SFX_STATE_2:
            track->sfx_id = 0x2A0;
            break;
        case DOOR_SFX_STATE_3:
            track->sfx_id = 0x2A1;
            break;
        default:
            track->sfx_id = 0;
            return;
        }
        track->sfx_handle = Archive_Step_0209(track->sfx_id, &model->pos);
        if (Archive_Step_0220(track->sfx_handle) != 0) {
            Archive_Math_0214(track->sfx_handle, 10.0f, 300.0f);
            Archive_Math_0215(track->sfx_handle, 4.0f, 0.0f);
        }
    } else {
        track->prev_state = track->cur_state;
    }
}

void WorldDoor_Leaf_0260(void *node) {
    WorldDoorTrackObject *door = node;
    WorldDoorTrackState *track = door->track;

    if (Archive_Step_0220(track->sfx_handle) != 0) {
        Archive_Step_0211(track->sfx_handle);
    }
    track->sfx_handle = 0;
}

void * WorldDoor_Leaf_0261(void *node) {
    WorldDoorGateObject *gate_obj = node;
    void *handlers_raw = gStaticData_1502;
    const WorldDoorStateFn *handlers = handlers_raw;
    s16 depth;

    depth = (s16)(gate_obj->state_depth + 1);
    gate_obj->state_depth = depth;
    gate_obj->state_stack[depth].sub_state++;
    handlers[gate_obj->state_stack[depth].phase](gate_obj);
    gate_obj->state_depth--;
    return NULL;
}

void * WorldDoor_Math_0262(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorSpawnInfo *spawn_info = gate_obj->spawn_info;
    WorldDoorGateState *gate = &gate_obj->gate;
    void *table_raw;
    const DoorsAndGatesWorldDoorConfig *table;
    WorldDoorModel *model;
    WorldDoorModel *child;
    void *handlers_raw = gStaticData_1502;
    const WorldDoorStateFn *handlers = handlers_raw;
    s32 init_flag;

    switch (gGameState.stage_overlay_index) {
    case DOOR_STAGE_OVL_1E:
        if (gGameState.state_field_28D2 >= 5) {
            if (spawn_info != NULL) {
                WorldGen_Leaf_0039(gate_obj);
            }
            gate_obj->callback(gate_obj);
            return NULL;
        }
        table_raw = gStaticData_1498;
        break;
    case DOOR_STAGE_OVL_1F:
        table_raw = gStaticData_1499;
        break;
    case DOOR_STAGE_OVL_20:
        table_raw = gStaticData_1500;
        break;
    default:
        gate_obj->callback(gate_obj);
        return NULL;
    }

    table = table_raw;
    gate->config = &table[spawn_info->variant];
    gate->flags = gate->config->flags;

    if ((gGameState.state_field_2858 & 0x10) && (gate->flags & 0x40)) {
        gate_obj->callback(gate_obj);
        return NULL;
    }

    model = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    gate_obj->model = model;
    if (model == NULL) {
        gate_obj->callback(gate_obj);
        return NULL;
    }

    model->flags |= 0x980;
    model->palette_param = gGameState.state_field_2B14;
    model->asset_id = gate->config->primary_dlist;
    model->pos.x = spawn_info->pos.x;
    model->pos.y = spawn_info->pos.y;
    model->pos.z = spawn_info->pos.z;
    model->rot.z = 0;
    model->rot.y = spawn_info->yaw;
    model->rot.x = model->rot.z;
    memcpy(&model->render_layer, &gGameState.state_field_2B0C, sizeof(model->render_layer));
    memcpy(&model->state_tag, &gGameState.state_field_007C, sizeof(model->state_tag));

    child = CoreObj_Math_0132(0x10, model);
    if (child == NULL) {
        gate_obj->callback(gate_obj);
        return NULL;
    }

    child->flags |= 0x980;
    child->palette_param = gGameState.state_field_2B14;
    child->pos.x = 0.0f;
    child->pos.z = 0.0f;
    child->asset_id = gate->config->secondary_dlist;
    child->rot.z = 0;
    child->pos.y = kFloatConst_0057;
    child->rot.y = child->rot.z;
    child->rot.x = child->rot.z;
    if ((gGameState.state_field_2858 & 0x40) && (gate->flags & 0x20)) {
        child->scale.z = (f32)(child->scale.z * 1.5);
        child->scale.y = child->scale.z;
        child->scale.x = child->scale.z;
    }
    memcpy(&child->render_layer, &gGameState.state_field_2B0C, sizeof(child->render_layer));
    memcpy(&child->state_tag, &gGameState.state_field_007C, sizeof(child->state_tag));

    if (gate->config->timer != 0) {
        gate->timer = gate->config->timer;
    } else {
        gate->timer = (u16)CoreObj_Leaf_0102(0xFFFF);
    }

    if (!(gGameState.state_field_2858 & 0x10)) {
        if (gGameState.state_field_2858 & 0x40) {
            gate->flags |= 0x2;
        } else {
            gate->flags |= 0x1;
        }
    }

    gate->prev_callback = gate_obj->callback;
    gate_obj->callback = WorldDoor_Step_0265;

    if (gate->flags & 0x10) {
        WorldDoor_Math_0269(gate_obj);
    }

    if (WorldDoor_Leaf_0266(gate_obj) == 0) {
        gate_obj->callback(gate_obj);
        return NULL;
    }

    init_flag = WorldDoor_Leaf_0273(gate_obj);
    if (init_flag != 0) {
        gate->flags |= (u16)init_flag;
    }

    if (gate_obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(gate_obj);
    }

    CoreObj_Leaf_0044(gate_obj->state_stack, &gate_obj->state_depth, 1);
    gate_obj->state_stack[gate_obj->state_depth].sub_state++;
    handlers[gate_obj->state_stack[gate_obj->state_depth].phase](gate_obj);
    return NULL;
}

void * WorldDoor_Math_0263(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorModel *model = gate_obj->model;
    void *target_raw = gGameState.state_field_2960;
    WorldDoorModel *target_model = target_raw;
    void *handlers_raw = gStaticData_1503;
    const WorldDoorStateFn *handlers = handlers_raw;
    Vec3f probe_pos;
    WorldDoorGateState *gate;
    s16 depth;
    f32 dist;

    if (WorldGen_Step_0034(gate_obj, &model->pos) != 0) {
        gate_obj->callback(gate_obj);
        return NULL;
    }

    memcpy(&model->render_layer, &gGameState.state_field_2B0C, sizeof(model->render_layer));
    memcpy(&model->state_tag, &gGameState.state_field_007C, sizeof(model->state_tag));
    memcpy(&model->first_child->render_layer, &gGameState.state_field_2B0C,
           sizeof(model->first_child->render_layer));
    memcpy(&model->first_child->state_tag, &gGameState.state_field_007C,
           sizeof(model->first_child->state_tag));

    depth = (s16)(gate_obj->state_depth + 1);
    gate_obj->state_depth = depth;
    gate_obj->state_stack[depth].sub_state++;
    handlers[gate_obj->state_stack[depth].phase](gate_obj);
    gate_obj->state_depth--;

    probe_pos.x = model->pos.x;
    probe_pos.y = (f32)((f64)model->pos.y - 67.5);
    probe_pos.z = model->pos.z;
    dist = WorldGen_Math_0148(&probe_pos, &target_model->pos);

    gate = &gate_obj->gate;
    gate->dist = dist;
    if (dist > 40.0f) {
        WorldDoor_Leaf_0268(gate_obj);
    } else {
        WorldDoor_Leaf_0267(gate_obj);
    }

    if (gate->flags & 0x10) {
        if ((f64)gate->dist > 200.0) {
            if (gate->particle_vfx != NULL) {
                WorldDoor_Leaf_0271(gate_obj);
                gate->particle_vfx = NULL;
            }
        } else if (gate->particle_vfx == NULL) {
            WorldDoor_Math_0269(gate_obj);
        }
    }
    return NULL;
}

void WorldDoor_Math_0264(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorGateState *gate = &gate_obj->gate;
    WorldDoorModel *model = gate_obj->model;
    WorldDoorModel *child = model->first_child;
    u16 rates[4] = {0};
    u16 scale_u16 = gate->config->speed_or_scale;
    s16 prev_rot_x = model->rot.x;
    u16 rate;
    f32 swing;

    memcpy(rates, gStaticData_1504, 6);
    rate = rates[gate->flags & 0xF];

    swing = ((f32)sins((u16)(rate * gate->timer)) / 32768.0f) * 8.0f;
    model->rot.x = (s16)((f32)scale_u16 * swing);

    child->rot.x = (s16)(((f32)sins((u16)(rate * (u16)(gate->timer - 9))) / 32768.0f) * 2.0f * 976.0f);
    gate->timer++;

    if (((prev_rot_x < 0) && (model->rot.x > 0)) || ((prev_rot_x > 0) && (model->rot.x < 0))) {
        WorldDoor_Leaf_0275(gate_obj);
    }
}

s32 WorldDoor_Step_0265(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorGateState *gate = &gate_obj->gate;

    WorldDoor_Leaf_0271(gate_obj);
    if (gate->vfx != NULL) {
        Flags_SetHighBit16(gate->vfx);
    }
    WorldDoor_Leaf_0274(gate_obj);
    gate->prev_callback(gate_obj);
    return 0;
}

s32 WorldDoor_Leaf_0266(void *node) {
    static const WorldDoorChildBoxSpec s_child_boxes[3] = {
        {   0.0f, -220.0f, 440.0f },
        { -40.0f, -180.0f, 360.0f },
        { -80.0f, -120.0f, 240.0f },
    };

    WorldDoorGateObject *gate_obj = node;
    WorldDoorModel *model = gate_obj->model;
    WorldDoorModel *child_model;
    WorldDoorVfx *vfx;
    WorldDoorVfxPart *part;
    u16 flags;
    s32 i;

    vfx = GfxVfx_Step_0008(model);
    if (vfx == NULL) {
        return 0;
    }

    gate_obj->gate.vfx = vfx;
    flags = vfx->render_flags & 0xFFFCU;
    vfx->render_flags = flags;
    flags |= 3;
    vfx->render_flags = flags;
    flags &= 0xF9FFU;
    vfx->render_flags = flags;
    vfx->render_flags = flags | 0x400;

    part = GfxVfx_Step_0010(model, 1);
    if (part == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(vfx, part, 8);
    part->width = 20.0f;
    part->offset.x = 0.0f;
    part->height = kFloatConst_0058;
    part->rot.x = 0;
    part->rot.y = 0;
    part->rot.z = 0;
    part->offset.z = 0.0f;
    part->offset.y = kFloatConst_0059;

    child_model = model->first_child;
    for (i = 0; i < 3; i++) {
        part = GfxVfx_Step_0010(child_model, 1);
        if (part == NULL) {
            return 0;
        }
        GfxVfx_Leaf_0014(vfx, part, 9);
        part->kind = 1;
        part->flags = 0x640;
        part->rot.x = 0x4000;
        part->rot.y = 0;
        part->rot.z = 0;
        part->width = 20.0f;
        part->height = s_child_boxes[i].height;
        part->offset.x = 0.0f;
        part->offset.y = s_child_boxes[i].offset_y;
        part->offset.z = s_child_boxes[i].offset_z;
    }
    return 1;
}

s32 WorldDoor_Leaf_0267(void *node) {
    WorldDoorGateObject *gate_obj = node;

    gate_obj->gate.vfx->active_flags |= 0x900;
    return 0;
}

s32 WorldDoor_Leaf_0268(void *node) {
    WorldDoorGateObject *gate_obj = node;

    gate_obj->gate.vfx->active_flags &= (s16)0xF6FF;
    return 0;
}

void WorldDoor_Math_0269(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorModel *model = gate_obj->model;
    WorldDoorModel *child = model->first_child;
    WorldDoorSprite *sprite;
    WorldDoorParticleData *pdata;
    Vec3f pos;
    void *cb_ptr = NULL;
    WorldDoorStateFn cb = WorldDoor_Math_0270;

    pos = child->world_pos;
    sprite = UiSprite_Step_0113(0xF, 0xF, &pos, 0x20800000);
    gate_obj->gate.particle_vfx = sprite;
    if (sprite != NULL) {
        UiSprite_Step_0140(sprite, 0x60, 0x40);
        UiSprite_Step_0144(sprite, 0x10101040, 0x800);
        UiSprite_Step_0144(sprite, 0x80, 0x400);
        UiSprite_Step_0139(sprite, -0x8000, 0x80);
        UiSprite_Leaf_0125(sprite->anim_data, 0x10000100);
        pdata = UiSprite_Step_0162(sprite);
        if (pdata != NULL) {
            pdata->primary_model = model;
            pdata->child_model = child;
            pdata->state_flags = 0;
            pdata->anchor_y = 0.0f;
            memcpy(&cb_ptr, &cb, sizeof(cb_ptr));
            UiSprite_Step_0152(sprite, cb_ptr);
        }
    }
}

void WorldDoor_Math_0270(void *sprite) {
    WorldDoorParticleData *pdata;
    WorldDoorModel *child;
    Vec3f pos;
    Vec3f scale;
    Vec3s rot;
    WorldDoorRayHit ray_hit;
    u32 work_flags = 0;

    if (sprite == NULL) {
        return;
    }

    pdata = UiSprite_Step_0162(sprite);
    if ((pdata == NULL) || (pdata->primary_model == NULL) || (pdata->child_model == NULL)) {
        return;
    }

    child = pdata->child_model;
    pos = child->world_pos;

    if (pdata->state_flags != 0) {
        pos.y = pdata->anchor_y;
        UiSprite_Math_0136(sprite, &pos, 0x8000);
        return;
    }

    memcpy(&work_flags, gWorkMem_0447, sizeof(work_flags));
    if (!(work_flags & 0x10000000)) {
        UiSprite_Step_0139(sprite, -0x8000, 0x80);
        return;
    }

    GfxRender_Math_0090(&pos, &ray_hit);
    if (ray_hit.hit_flags & 0x800) {
        if (!(ray_hit.hit_flags & 0x200)) {
            pos.y = (f32)((f64)(pos.y + ray_hit.hit_offset_y) + 0.125);
            pdata->anchor_y = pos.y;
            if ((f64)ray_hit.normal_y == 1.0) {
                scale.x = (f32)(child->scale.z * 1.5);
                scale.y = (f32)(child->scale.x * 10.0);
                scale.z = child->scale.y;
                UiSprite_Math_0138(sprite, &scale, 0x2000);
                rot.x = -0x4000;
                rot.y = 0;
                rot.z = 0;
                UiSprite_Step_0137(sprite, &rot, 0x8000);
            } else {
                scale.x = (f32)(child->scale.x * 10.0);
                scale.y = (f32)(child->scale.z * 1.5);
                scale.z = child->scale.y;
                UiSprite_Math_0138(sprite, &scale, 0x2000);
                rot.x = (s16)(CoreObj_Math_0112(ray_hit.normal_x, ray_hit.normal_y) + 0xC000);
                rot.y = 0;
                rot.z = 0;
                UiSprite_Step_0137(sprite, &rot, 0x8000);
            }
            pdata->state_flags |= 1;
        } else {
            pos.y = pdata->anchor_y;
        }
        UiSprite_Step_0139(sprite, -0x8000, 0x40);
    } else {
        UiSprite_Step_0139(sprite, -0x8000, 0x80);
    }

    UiSprite_Math_0136(sprite, &pos, 0x8000);
}

void WorldDoor_Leaf_0271(void *node) {
    WorldDoorGateObject *gate_obj = node;

    if (gate_obj->gate.particle_vfx != NULL) {
        UiSprite_Step_0154(gate_obj->gate.particle_vfx);
    }
}

s32 WorldDoor_Math_0272(void *node) {
    WorldDoorManagerObject *mgr = node;
    WorldDoorModel *target_model = NULL;
    void *sfx_raw = gStaticData_1501;
    const u16 *sfx_table = sfx_raw;
    f32 dists[4];
    u16 frame_count = 0;
    s32 valid_count = 0;
    s32 i;
    s32 pass;

    memcpy(&target_model, gStaticData_1622, sizeof(target_model));

    if (mgr->init_done == 0) {
        mgr->init_done++;
        if (mgr->spawn_info != NULL) {
            WorldGen_Leaf_0039(mgr);
        }
    }

    memcpy(&frame_count, &gWorkMem_0421, sizeof(frame_count));
    if ((frame_count % 4) == 0) {
        return 0;
    }

    for (i = 0; i < 4; i++) {
        WorldDoorGateObject *slot = mgr->slots[i];
        if (slot != NULL) {
            dists[i] = WorldGen_Math_0148(&slot->model->pos, &target_model->pos);
            valid_count++;
        } else {
            dists[i] = kFloatConst_0060;
        }
    }

    if (valid_count == 0) {
        return 0;
    }

    for (pass = 0; pass < 3; pass++) {
        for (i = 0; i < 3; i++) {
            if (dists[i + 1] < dists[i]) {
                f32 tmp_dist = dists[i + 1];
                WorldDoorGateObject *tmp_slot = mgr->slots[i + 1];

                dists[i + 1] = dists[i];
                dists[i] = tmp_dist;
                mgr->slots[i + 1] = mgr->slots[i];
                mgr->slots[i] = tmp_slot;
            }
        }
    }

    for (i = 0; i < 4; i++) {
        WorldDoorGateObject *slot = mgr->slots[i];
        if (slot == NULL) {
            break;
        }
        if (i < 2) {
            slot->gate.flags |= 0x2000;
            slot->gate.sfx_id = sfx_table[i];
        } else {
            slot->gate.sfx_id = 0;
            slot->gate.flags |= 0x2000;
        }
    }
    return 0;
}

s32 WorldDoor_Leaf_0273(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorManagerObject *mgr = CoreObj_Step_0056(0x1C6);
    s32 i;

    if (mgr == NULL) {
        return 0x1000;
    }

    for (i = 0; i < 4; i++) {
        if (mgr->slots[i] == NULL) {
            mgr->slots[i] = gate_obj;
            return 0;
        }
    }
    return 0x1000;
}

void WorldDoor_Leaf_0274(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorManagerObject *mgr = CoreObj_Step_0056(0x1C6);
    s32 i;

    if (mgr == NULL) {
        return;
    }

    for (i = 0; i < 4; i++) {
        if (mgr->slots[i] == gate_obj) {
            mgr->slots[i] = NULL;
            return;
        }
    }
}

void WorldDoor_Leaf_0275(void *node) {
    WorldDoorGateObject *gate_obj = node;
    WorldDoorModel *child = gate_obj->model->first_child;
    Vec3f pos;

    if (gate_obj->gate.sfx_id != 0) {
        pos = child->world_pos;
        Archive_Math_0176(gate_obj->gate.sfx_id, &pos);
    }
}
