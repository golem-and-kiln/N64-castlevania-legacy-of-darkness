/* Door and portcullis gate initialization, state dispatch, and proximity logic. */

#include <string.h>
#include "game_api.h"
#include "world/doors_and_gates_lambda.h"

void *WorldDoor_Leaf_0276(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw = &gStaticData_1507;
    const WorldDoorStateFn *handlers = raw;

    obj->state_depth++;
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers[slot->state_id](obj);
    obj->state_depth--;
    return NULL;
}

void *WorldDoor_Math_0277(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorConfigV2 *cfg;
    DoorsAndGatesWorldDoorFigure *fig;
    DoorsAndGatesWorldDoorFigure *part1;
    DoorsAndGatesWorldDoorFigure *part2;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw_handlers = &gStaticData_1507;
    const WorldDoorStateFn *handlers = raw_handlers;
    s32 flags_check;

    if ((gGameState.state_field_2858 & 0x10) && (gGameState.stage_overlay_index == 0x27)) {
        u16 kind = obj->spawn_data->kind;
        if (((kind % 2) == 1) || (kind == 2)) {
            obj->callback(obj);
            return NULL;
        }
    }

    cfg = WorldDoor_Leaf_0281(obj);
    obj->work.config = cfg;
    if (cfg == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->model_id = NULL;
    fig->frame_id = gGameState.state_field_2B14;
    fig->asset_handle = WorldGen_Step_0104(cfg->primary_model, gGameState.state_field_2B14, 8);

    part1 = CoreObj_Math_0132(1, fig);
    if (part1 == NULL) {
        obj->callback(obj);
        return NULL;
    }

    part1->frame_id = gGameState.state_field_2B14;
    part1->flags |= 0x900;
    part1->model_id = cfg->primary_model;
    memcpy(&part1->color_18, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&part1->color_24, &gGameState.state_field_007C, sizeof(u32));
    part1->asset_handle = WorldGen_Step_0104(cfg->primary_model, gGameState.state_field_2B14, 8);

    if (cfg->secondary_model != NULL) {
        part2 = CoreObj_Math_0132(0x210, part1);
        if (part2 == NULL) {
            obj->callback(obj);
            return NULL;
        }
        part2->frame_id = gGameState.state_field_2B14;
        part2->flags |= 0x900;
        part2->model_id = cfg->secondary_model;
        memcpy(&part2->color_18, &gGameState.state_field_2B0C, sizeof(u32));
        memcpy(&part2->color_24, &gGameState.state_field_007C, sizeof(u32));
        part2->pos.y = (f32)((f64)cfg->secondary_y_offset * 10.0);
    }

    obj->work.angle_step = cfg->step_value;
    obj->work.frame_counter = gGameState.state_field_2918;
    flags_check = gGameState.state_field_2858;
    if (flags_check & 0x10) {
        obj->work.angle_step /= 2;
        flags_check = gWorkMem_0432;
    }
    if (flags_check & 0x40) {
        obj->work.angle_step *= 2;
    }

    if (WorldDoor_Leaf_0282(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.archive_handle = Archive_Step_0209(0x187, &fig->pos);
    if (Archive_Step_0220(obj->work.archive_handle) != 0) {
        Archive_Math_0214(obj->work.archive_handle, 40.0f, 150.0f);
        Archive_Math_0215(obj->work.archive_handle, 4.0f, 0.0f);
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers[slot->state_id](obj);
    return NULL;
}

void *WorldDoor_Leaf_0278(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorFigure *fig = obj->figure;
    void *player_raw = NULL;
    DoorsAndGatesWorldDoorFigure *player;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw_1507 = &gStaticData_1507;
    void *raw_1508 = &gStaticData_1508;
    const WorldDoorStateFn *handlers_1507 = raw_1507;
    const WorldDoorStateFn *handlers_1508 = raw_1508;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 abs_dx;
    f32 abs_dy;
    f32 abs_dz;

    memcpy(&player_raw, &gWorkMem_0460, sizeof(gWorkMem_0460));
    player = player_raw;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->counter++;
        handlers_1507[slot->state_id](obj);
        return NULL;
    }

    memcpy(&fig->draw_data->color_18, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->draw_data->color_24, &gGameState.state_field_007C, sizeof(u32));
    obj->state_depth++;
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers_1508[slot->state_id](obj);
    obj->state_depth--;
    obj->work.frame_counter++;

    dx = player->pos.x - fig->pos.x;
    abs_dx = (dx < 0.0f) ? -dx : dx;
    if ((f64)abs_dx < 200.0) {
        dy = player->pos.y - fig->pos.y;
        abs_dy = (dy < 0.0f) ? -dy : dy;
        if ((f64)abs_dy < 200.0) {
            dz = player->pos.z - fig->pos.z;
            abs_dz = (dz < 0.0f) ? -dz : dz;
            if ((f64)abs_dz < 200.0) {
                if ((f64)__osSdkHelper_118((dx * dx) + (dz * dz)) > 30.0) {
                    obj->work.vfx->flags |= 0x100;
                } else {
                    obj->work.vfx->flags &= ~0x100;
                }
                obj->work.vfx->flags |= 0x800;
                return NULL;
            }
        }
    }

    obj->work.vfx->flags &= ~0x100;
    obj->work.vfx->flags &= ~0x800;
    return NULL;
}

s32 WorldDoor_Leaf_0279(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;

    obj->figure->draw_data->angle_y = (s16)(obj->work.angle_step * obj->work.frame_counter);
    return 0;
}

void WorldDoor_Leaf_0280(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;

    obj->callback(obj);
}

void *WorldDoor_Leaf_0281(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    WorldDoorSpawnData *spawn = obj->spawn_data;
    void *raw;
    DoorsAndGatesWorldDoorConfigV2 *table;

    switch (gWorkMem_0445) {
    case WORLD_DOOR_STAGE_39:
        raw = &gStaticData_1505;
        table = raw;
        return &table[spawn->kind];
    case WORLD_DOOR_STAGE_41:
        raw = &gStaticData_1506;
        table = raw;
        return &table[spawn->kind];
    default:
        return NULL;
    }
}

s32 WorldDoor_Leaf_0282(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorConfigV2 *cfg = obj->work.config;
    DoorsAndGatesWorldDoorVfx *vfx;
    s16 size_param = 0x3E8;
    u16 render_flags;

    if (gWorkMem_0432 & 0x10) {
        size_param = 0x1F4;
    }
    if (gWorkMem_0432 & 0x40) {
        size_param = 0x5DC;
    }

    vfx = GfxVfx_Step_0012(obj->figure->draw_data, 1, 0x900);
    if (vfx == NULL) {
        return 0;
    }

    obj->work.vfx = vfx;
    render_flags = (vfx->render_flags & 0xF9FFU) | 0x400U;
    vfx->render_flags = (render_flags & 0xFFFCU) | 3U;
    vfx->kind_flags = 0x4001;
    vfx->size_param = size_param;
    vfx->param_4E = 0x4000;
    if (cfg->flags & 0x100) {
        vfx->param_50 = 0x4000;
    } else {
        vfx->param_50 = 0;
    }
    vfx->param_52 = 0;
    vfx->offset_x = 0.0f;
    vfx->offset_y = 40.0f;
    vfx->offset_z = 0.0f;
    vfx->scale = 35.0f;
    vfx->radius = cfg->vfx_param;
    obj->work.saved_callback = obj->callback;
    obj->callback = WorldDoor_Leaf_0283;
    return 1;
}

s32 WorldDoor_Leaf_0283(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;

    if (Archive_Step_0220(obj->work.archive_handle) != 0) {
        Archive_Step_0211(obj->work.archive_handle);
    }
    if (obj->work.vfx != NULL) {
        Flags_SetHighBit16(obj->work.vfx);
    }
    obj->work.saved_callback(obj);
    return 0;
}

void *WorldDoor_Leaf_0284(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw = &gStaticData_1514;
    const WorldDoorStateFn *handlers = raw;

    obj->state_depth++;
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers[slot->state_id](obj);
    obj->state_depth--;
    return NULL;
}

void *WorldDoor_Math_0285(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    WorldDoorSpawnData *spawn = obj->spawn_data;
    WorldGateConfig *cfg;
    DoorsAndGatesWorldDoorFigure *fig;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw_1514 = &gStaticData_1514;
    const WorldDoorStateFn *handlers_1514 = raw_1514;

    cfg = WorldMech_Leaf_0004(obj);
    obj->work.config = cfg;
    if (cfg == NULL) {
        obj->callback(obj);
        return NULL;
    }

    if ((gGameState.state_field_2858 & 0x10) && (gGameState.stage_overlay_index == 0xE) && (cfg->kind == 2)) {
        obj->callback(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->frame_id = gGameState.state_field_2B14;
    fig->flags |= 0x900;
    fig->model_id = cfg->model_id;
    memcpy(&fig->color_18, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->color_24, &gGameState.state_field_007C, sizeof(u32));

    obj->flags |= 0x1000;
    obj->collision_handle = WorldGen_Step_0103(fig->model_id, fig->frame_id);
    obj->collision_callback = WorldMech_Step_0007;
    fig->asset_handle = WorldGen_Step_0104(fig->model_id, fig->frame_id, 1);
    obj->collision_callback = WorldMech_Step_0007;
    obj->flags |= 0x800;
    obj->work.wait_timer = 0;
    obj->work.vfx = NULL;
    obj->work.speed_y = kFloatConst_0061;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.saved_callback = obj->callback;
    obj->callback = WorldMech_Step_0006;
    if (WorldMech_Leaf_0005(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0039(obj);
    if (cfg->kind != 0) {
        fig->pos.y = spawn->pos.y + cfg->y_offset;
        obj->work.speed_y = 0.0f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_slots, &obj->state_depth, 1);
        slot = &obj->state_slots[obj->state_depth];
        slot->counter++;
        handlers_1514[slot->state_id](obj);
        return NULL;
    }

    Archive_Math_0176(0x2CD, &fig->pos);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers_1514[slot->state_id](obj);
    return NULL;
}

void *WorldDoor_Math_0286(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    DoorsAndGatesWorldDoorFigure *fig = obj->figure;
    void *player_raw = gGameState.state_field_2960;
    DoorsAndGatesWorldDoorFigure *player = player_raw;
    const s32 *player_flags = NULL;
    DoorsAndGatesWorldDoorStateSlot *slot;
    void *raw_1514 = &gStaticData_1514;
    void *raw_1515 = &gStaticData_1515;
    const WorldDoorStateFn *handlers_1514 = raw_1514;
    const WorldDoorStateFn *handlers_1515 = raw_1515;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 abs_dx;
    f32 abs_dy;
    f32 abs_dz;

    memcpy(&player_flags, &gGameState.state_field_2964, sizeof(gGameState.state_field_2964));

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        Archive_Step_0184(0x82CD);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->counter++;
        handlers_1514[slot->state_id](obj);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &obj->work.angle_step);
    memcpy(&fig->color_18, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->color_24, &gGameState.state_field_007C, sizeof(u32));
    fig->pos.y += obj->work.speed_y;

    obj->state_depth++;
    slot = &obj->state_slots[obj->state_depth];
    slot->counter++;
    handlers_1515[slot->state_id](obj);
    obj->state_depth--;

    int in_range = 0;

    dx = player->pos.x - fig->pos.x;
    abs_dx = (dx < 0.0f) ? -dx : dx;
    if ((f64)abs_dx < 50.0) {
        dy = player->pos.y - fig->pos.y;
        abs_dy = (dy < 0.0f) ? -dy : dy;
        if ((f64)abs_dy < 50.0) {
            dz = player->pos.z - fig->pos.z;
            abs_dz = (dz < 0.0f) ? -dz : dz;
            if ((f64)abs_dz < 50.0) {
                in_range = 1;
            }
        }
    }

    if (in_range) {
        obj->work.vfx->flags |= 0x100;
        obj->work.vfx->flags |= 0x800;
        WorldMech_Leaf_0008(obj);
    } else {
        obj->work.vfx->flags &= ~0x100;
        obj->work.vfx->flags &= ~0x800;
    }

    if (*player_flags & 0x3C000) {
        fig->asset_handle = WorldGen_Step_0104(fig->model_id, fig->frame_id, 8);
    } else {
        fig->asset_handle = WorldGen_Step_0104(fig->model_id, fig->frame_id, 1);
    }
    return NULL;
}

s32 WorldDoor_Leaf_0287(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    WorldDoorSpawnData *spawn = obj->spawn_data;
    WorldGateConfig *cfg = obj->work.config;
    DoorsAndGatesWorldDoorFigure *fig = obj->figure;
    f32 target_y = spawn->pos.y + cfg->y_offset;

    if (target_y < fig->pos.y) {
        fig->pos.y = target_y;
        obj->work.speed_y = 0.0f;
        Archive_Step_0184(0x82CD);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
    return 0;
}

s32 WorldDoor_Leaf_0288(void *node, f32 unused_param) {
    DoorsAndGatesWorldDoorObject *obj = node;
    WorldGateConfig *cfg = obj->work.config;
    DoorsAndGatesWorldDoorFigure *fig = obj->figure;
    void *player_raw = gGameState.state_field_2960;
    DoorsAndGatesWorldDoorFigure *player = player_raw;
    f32 scale;
    f32 dx;
    f32 dz;
    f32 abs_dx;
    f32 abs_dz;
    f32 threshold;

    (void)unused_param;

    switch (cfg->kind) {
    case WORLD_GATE_KIND_0:
    case WORLD_GATE_KIND_1:
        if (obj->work.wait_timer < 0x3C) {
            obj->work.wait_timer++;
            return 0;
        }
        obj->work.wait_timer = 0;
        obj->work.speed_y = 0.0f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return 0;
    case WORLD_GATE_KIND_2:
        if (gGameState.state_field_2858 & 0x10) {
            scale = 2.04f;
        } else {
            scale = 1.7f;
        }
        dx = player->pos.x - fig->pos.x;
        abs_dx = (dx < 0.0f) ? -dx : dx;
        threshold = cfg->range * scale;
        if (threshold < abs_dx) {
            return 0;
        }
        dz = player->pos.z - fig->pos.z;
        abs_dz = (dz < 0.0f) ? -dz : dz;
        if (threshold < abs_dz) {
            return 0;
        }
        obj->work.wait_timer = 0;
        obj->work.speed_y = 0.0f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return 0;
    default:
        obj->callback(obj);
        return 0;
    }
}

void WorldDoor_Leaf_0289(void *node) {
    DoorsAndGatesWorldDoorObject *obj = node;
    WorldDoorSpawnData *spawn = obj->spawn_data;
    WorldGateConfig *cfg = obj->work.config;
    DoorsAndGatesWorldDoorFigure *fig = obj->figure;
    s32 rand_x;
    s32 rand_z;

    if (obj->work.wait_timer < 0x12) {
        obj->work.wait_timer++;
        rand_x = CoreObj_Leaf_0102(0x4E20);
        fig->pos.x = (f32)(((f64)(rand_x - 0x2710) * 0.0001) + (f64)spawn->pos.x);
        fig->pos.y = spawn->pos.y + cfg->y_offset;
        rand_z = CoreObj_Leaf_0102(0x4E20);
        fig->pos.z = (f32)(((f64)(rand_z - 0x2710) * 0.0001) + (f64)spawn->pos.z);
    } else {
        fig->pos.x = spawn->pos.x;
        fig->pos.y = spawn->pos.y + cfg->y_offset;
        fig->pos.z = spawn->pos.z;
        obj->work.wait_timer = 0;
        obj->work.speed_y = -4.5f;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}
