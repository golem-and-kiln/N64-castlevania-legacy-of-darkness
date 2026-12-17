/* Crate warehouse stage interactive switches, barriers, doors, and smoke emitters. */

#include "game_api.h"
#include "stages/stage_crate_warehouse_core.h"
#include <string.h>

static Vec3f sSmokeSpawnPositions[4] = {
    { -706.0f, 0.0f, 306.0f },
    { -787.0f, 0.0f, 112.0f },
    { -765.0f, 0.0f, 185.0f },
    { -766.0f, 0.0f, 387.0f },
};

static WarehouseFigureNode *init_warehouse_figure(void *owner, u32 seg_offset, s32 alloc_flags) {
    WarehouseFigureNode *fig;
    void *seg_ptr = NULL;
    s32 data_arg = 0;
    u32 stage_tag = 0;
    u32 room_tag = 0;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    if (fig == NULL) {
        return NULL;
    }

    memcpy(&seg_ptr, &seg_offset, sizeof(seg_offset));
    memcpy(&data_arg, &gWorkMem_0473, sizeof(data_arg) < sizeof(gWorkMem_0473) ? sizeof(data_arg) : sizeof(gWorkMem_0473));
    memcpy(&stage_tag, &gGameState.state_field_2B0C, sizeof(stage_tag));
    memcpy(&room_tag, &gGameState.state_field_007C, sizeof(room_tag));

    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->seg_data = seg_ptr;
    fig->data_arg = data_arg;
    fig->model_handle = WorldGen_Step_0104(seg_ptr, data_arg, alloc_flags);
    fig->stage_tag = stage_tag;
    fig->room_tag = room_tag;
    WorldGen_Leaf_0036(owner, fig);
    return fig;
}

static void sync_figure_tags(WarehouseFigureNode *fig) {
    u32 stage_tag = 0;
    u32 room_tag = 0;

    memcpy(&stage_tag, &gGameState.state_field_2B0C, sizeof(stage_tag));
    memcpy(&room_tag, &gGameState.state_field_007C, sizeof(room_tag));
    fig->stage_tag = stage_tag;
    fig->room_tag = room_tag;
}

static void spawn_smoke_sprite(Vec3f *pos, f32 scale_val, void *update_cb) {
    void *sprite;
    Vec3f scale;

    sprite = UiSprite_Step_0114(0, 0x1F, 0x1F, pos, 0, 0x20000000);
    if (sprite != NULL) {
        scale.x = scale_val;
        scale.y = scale_val;
        scale.z = scale_val;
        UiSprite_Math_0138(sprite, &scale, 0x8000);
        UiSprite_Step_0144(sprite, (s32)0x8080C080U, 0x800);
        UiSprite_Step_0152(sprite, update_cb);
    }
}

void * StageCrateWarehouse_Leaf_0001(void *node) {
    WarehouseSwitchObj *obj = node;
    WarehouseStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_PHASE_INIT:
            StageCrateWarehouse_Step_0002(obj);
            break;
        case WAREHOUSE_PHASE_ACTIVE:
            StageCrateWarehouse_Math_0003(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageCrateWarehouse_Step_0002(void *node) {
    WarehouseSwitchObj *obj = node;
    WarehouseFigureNode *fig;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15C) != 0) {
        obj->callback(obj);
        return;
    }

    fig = init_warehouse_figure(obj, CVL_SEG06_OFF_01BED0, 1);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Step_0123(obj);
    obj->saved_callback = obj->callback;
    obj->callback = StageCrateWarehouse_Step_0008;
    obj->flags |= 0x1000;
    obj->extra_node = WorldGen_Step_0103(fig->seg_data, fig->data_arg);
    obj->flags |= 0x0800;
    obj->interact_cb = StageCrateWarehouse_Step_0007;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageCrateWarehouse_Math_0003(void *node) {
    WarehouseSwitchObj *obj = node;
    WarehousePosInfo *pos_info = obj->pos_info;
    WarehouseFigureNode *fig = obj->figure;
    WarehouseStateSlot *slot;
    u16 angle;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    sync_figure_tags(fig);
    WorldGen_Leaf_0159(fig, &obj->extra_pos);

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_SWITCH_IDLE_OR_PRESS:
            StageCrateWarehouse_Leaf_0004(obj, 0.0f);
            break;
        case WAREHOUSE_SWITCH_SINK:
            StageCrateWarehouse_Leaf_0005(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;

    obj->bob_phase += 0x222U;
    angle = (u16)(obj->bob_phase & 0xFFFFU);
    fig->pos.y = (((f32)sins(angle) / 32768.0f) * 2.0f) + (pos_info->y + obj->y_offset);

    if (obj->hit_flag != obj->prev_hit_flag) {
        StageCrateWarehouse_Leaf_0006(obj);
        Archive_Math_0176(0x410, &fig->pos);
    }

    obj->prev_hit_flag = obj->hit_flag;
    obj->hit_flag = 0;
    return NULL;
}

void StageCrateWarehouse_Leaf_0004(void *node, f32 unused) {
    WarehouseSwitchObj *obj = node;
    f32 current;
    f32 delta;

    (void)unused;
    obj->step_speed = 0.800000012f;

    if (obj->hit_flag == 1) {
        current = obj->y_offset;
        if ((f64)current < -2.0) {
            if (current > -4.0f) {
                delta = current + 4.0f;
            } else {
                delta = -4.0f - current;
            }
            obj->y_offset = (f32)((f64)current - ((f64)obj->step_speed * 0.5 * (f64)delta));
        } else {
            obj->y_offset = current - obj->step_speed;
        }
        if (obj->y_offset <= -4.0f) {
            obj->y_offset = -4.0f;
        }
    } else {
        obj->y_offset += obj->step_speed;
        if ((f64)obj->y_offset >= 0.0) {
            obj->y_offset = 0.0f;
        }
    }

    if (gWorkMem_0481 != 0) {
        Bitset_SetBit(&gWorkMem_0431, 0x15C);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCrateWarehouse_Leaf_0005(void *node) {
    WarehouseSwitchObj *obj = node;

    if ((f64)obj->y_offset > -30.0) {
        obj->y_offset = (f32)((f64)obj->y_offset + -0.1);
        return;
    }

    obj->callback(obj);
}

void StageCrateWarehouse_Leaf_0006(void *node) {
    WarehouseSwitchObj *obj = node;
    WarehousePosInfo *pos_info = obj->pos_info;
    Vec3f pos;
    void *sprite;

    pos.x = pos_info->x;
    pos.y = 1.0f;
    pos.z = pos_info->z;

    sprite = UiSprite_Step_0114(0, 0x27, 0x27, &pos, 0, 0x20800000);
    if (sprite != NULL) {
        Vec3f scale;
        scale.x = 0.400000006f;
        scale.y = 0.400000006f;
        scale.z = 0.400000006f;
        UiSprite_Math_0138(sprite, &scale, 0x8000);
    }
}

s32 StageCrateWarehouse_Step_0007(void *node, void *param) {
    WarehouseSwitchObj *obj = node;

    obj->hit_flag = 1;
    WorldGen_Leaf_0157(obj->figure, param, &obj->extra_pos);
    return 0;
}

s32 StageCrateWarehouse_Step_0008(void *node) {
    WarehouseSwitchObj *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->interact_cb = NULL;
    obj->flags &= ~0x0800;
    obj->saved_callback(obj);
    return 0;
}

void * StageCrateWarehouse_Leaf_0009(void *node) {
    WarehouseGateObj *obj = node;
    WarehouseStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_PHASE_INIT:
            StageCrateWarehouse_Step_0010(obj);
            break;
        case WAREHOUSE_PHASE_ACTIVE:
            StageCrateWarehouse_Math_0011(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageCrateWarehouse_Step_0010(void *node) {
    WarehouseGateObj *obj = node;
    WarehouseFigureNode *fig;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15C) != 0) {
        obj->callback(obj);
        return;
    }

    fig = init_warehouse_figure(obj, CVL_SEG06_OFF_01C600, 1);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Step_0123(obj);
    obj->saved_callback = obj->callback;
    obj->callback = StageCrateWarehouse_Step_0014;
    obj->flags |= 0x1000;
    obj->extra_node = WorldGen_Step_0103(fig->seg_data, fig->data_arg);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageCrateWarehouse_Math_0011(void *node) {
    WarehouseGateObj *obj = node;
    WarehousePosInfo *pos_info = obj->pos_info;
    WarehouseFigureNode *fig = obj->figure;
    WarehouseStateSlot *slot;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    sync_figure_tags(fig);

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_GATE_WAIT:
            StageCrateWarehouse_Leaf_0012(obj);
            break;
        case WAREHOUSE_GATE_LOWER:
            StageCrateWarehouse_Leaf_0013(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    fig->pos.y = pos_info->y + obj->y_offset;
    return NULL;
}

void StageCrateWarehouse_Leaf_0012(void *node) {
    WarehouseGateObj *obj = node;

    if (gWorkMem_0481 != 0) {
        Bitset_SetBit(&gWorkMem_0431, 0x15C);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCrateWarehouse_Leaf_0013(void *node) {
    WarehouseGateObj *obj = node;

    if ((f64)obj->y_offset > -30.0) {
        obj->y_offset = (f32)((f64)obj->y_offset + -0.1);
        return;
    }

    obj->callback(obj);
}

s32 StageCrateWarehouse_Step_0014(void *node) {
    WarehouseGateObj *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

void * StageCrateWarehouse_Leaf_0015(void *node) {
    WarehouseDoorObj *obj = node;
    WarehouseStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_PHASE_INIT:
            StageCrateWarehouse_Math_0016(obj);
            break;
        case WAREHOUSE_PHASE_ACTIVE:
            StageCrateWarehouse_Math_0017(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageCrateWarehouse_Math_0016(void *node) {
    WarehouseDoorObj *obj = node;
    WarehouseFigureNode *fig;

    fig = init_warehouse_figure(obj, CVL_SEG06_OFF_018678, 8);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15E) != 0) {
        obj->is_open = 1;
        obj->y_offset = -170.0f;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageCrateWarehouse_Math_0017(void *node) {
    WarehouseDoorObj *obj = node;
    WarehousePosInfo *pos_info = obj->pos_info;
    WarehouseFigureNode *fig = obj->figure;
    WarehouseStateSlot *slot;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    sync_figure_tags(fig);

    if (obj->is_open != 1) {
        obj->state_depth += 1;
        slot = &obj->state_stack[obj->state_depth];
        slot->substate += 1;

        switch (slot->phase) {
            case WAREHOUSE_DOOR_WAIT:
                StageCrateWarehouse_Leaf_0018(obj);
                break;
            case WAREHOUSE_DOOR_LOWER:
                StageCrateWarehouse_Math_0019(obj);
                break;
            default:
                break;
        }

        obj->state_depth -= 1;
    }

    fig->pos.y = pos_info->y + obj->y_offset;
    return NULL;
}

void StageCrateWarehouse_Leaf_0018(void *node) {
    WarehouseDoorObj *obj = node;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15E) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCrateWarehouse_Math_0019(void *node) {
    WarehouseDoorObj *obj = node;

    obj->y_offset -= 0.0700000003f;

    if (((u16)gWorkMem_0421 % 24U) == 0U) {
        s32 idx = CoreObj_Leaf_0102(4);
        StageCrateWarehouse_Math_0029(obj, &sSmokeSpawnPositions[idx]);
    }

    if ((f64)obj->y_offset <= -170.0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCrateWarehouse_Leaf_0020(void) {
}

void * StageCrateWarehouse_Leaf_0021(void *node) {
    WarehouseEmitterObj *obj = node;
    WarehouseStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_PHASE_INIT:
            StageCrateWarehouse_Leaf_0022(obj);
            break;
        case WAREHOUSE_PHASE_ACTIVE:
            StageCrateWarehouse_Leaf_0023(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageCrateWarehouse_Leaf_0022(void *node) {
    WarehouseEmitterObj *obj = node;

    if (obj->active == 1) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void * StageCrateWarehouse_Leaf_0023(void *node) {
    WarehouseEmitterObj *obj = node;
    WarehouseStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_stack[obj->state_depth];
    slot->substate += 1;

    switch (slot->phase) {
        case WAREHOUSE_EMITTER_BURST:
            StageCrateWarehouse_Leaf_0024(obj);
            break;
        case WAREHOUSE_EMITTER_STREAM:
            StageCrateWarehouse_Math_0025(obj);
            break;
        case WAREHOUSE_EMITTER_DONE:
            StageCrateWarehouse_Leaf_0026(obj);
            break;
        default:
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageCrateWarehouse_Leaf_0024(void *node) {
    WarehouseEmitterObj *obj = node;
    CvlSpriteConfig config = { 1, -1 };
    Vec3f pos;

    (void)config;
    pos.x = (f32)obj->origin.x;
    pos.y = (f32)obj->origin.y;
    pos.z = (f32)obj->origin.z;

    spawn_smoke_sprite(&pos, 1.0f, StageCrateWarehouse_Leaf_0027);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageCrateWarehouse_Math_0025(void *node) {
    WarehouseEmitterObj *obj = node;

    if ((obj->timer % 3U) == 0U) {
        CvlSpriteConfig config = { 1, -1 };
        Vec3f pos;
        u16 sin_angle = (u16)(CoreObj_Leaf_0102(0) & 0xFFFF);
        u16 cos_angle;

        (void)config;
        pos.x = (((f32)sins(sin_angle) / 32768.0f) * 30.0f) + (f32)obj->origin.x;
        pos.y = (f32)obj->origin.y;
        cos_angle = (u16)(CoreObj_Leaf_0102(0) & 0xFFFF);
        pos.z = (((f32)coss(cos_angle) / 32768.0f) * 30.0f) + (f32)obj->origin.z;

        spawn_smoke_sprite(&pos, 0.5f, StageCrateWarehouse_Leaf_0028);
    }

    obj->timer = (obj->timer + 1U) % 30U;
    if (obj->timer == 0U) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCrateWarehouse_Leaf_0026(void *node) {
    WarehouseEmitterObj *obj = node;

    obj->callback(obj);
}
