/* Core door and gate zone lookups, model setup, state dispatch, and rotation helpers. */

#include <string.h>
#include "game_api.h"
#include "world/doors_and_gates_core.h"

static void *door_word_to_ptr(u32 word) {
    void *ptr = NULL;

    memcpy(&ptr, &word, sizeof(word));
    return ptr;
}

static void door_copy_game_colors(DoorCoreFigure *figure) {
    memcpy(&figure->color_18, &gGameState.state_field_2B0C, sizeof(figure->color_18));
    memcpy(&figure->color_24, &gGameState.state_field_007C, sizeof(figure->color_24));
}

static void door_dispatch_current(DoorCoreObj *node, void *raw_table) {
    const DoorCoreActionFn *actions = raw_table;
    DoorCoreStateEntry *entry = &node->state_stack[node->state_depth];

    entry->step++;
    actions[entry->mode](node);
}

static void door_dispatch_step(DoorCoreObj *node, void *raw_table) {
    node->state_depth = (s16)(node->state_depth + 1);
    door_dispatch_current(node, raw_table);
    node->state_depth--;
}

static void *door_update_rot_y(DoorCoreObj *node, void *raw_table, s16 dir_override) {
    DoorCoreWork *work = node->work;
    DoorCoreInitPos *init_pos = node->init_pos;
    DoorCoreFigure *figure = node->figure;

    door_dispatch_step(node, raw_table);
    if (dir_override != 0) {
        work->sub.direction = dir_override;
    }
    figure->rot_y = (s16)(init_pos->base_yaw + (work->sub.direction * work->sub.angle));
    return &work->sub;
}

s32 WorldDoor_Leaf_0001(void *zone_ptr, void *figure_ptr) {
    const DoorZoneEntry *zone = zone_ptr;
    const DoorCoreFigure *figure = figure_ptr;
    const DoorZoneBounds *bounds = zone->bounds;
    f32 half_x = bounds->half_x;
    f32 half_z = bounds->half_z;
    f64 dx = (f64)(zone->center.x - figure->pos.x);
    f64 dz = (f64)(zone->center.z - figure->pos.z);
    s32 flags = 0;

    if (dx < ((f64)(-half_x) * 1.5)) {
        flags = 2;
    }
    if (((f64)half_x * 1.5) < dx) {
        flags |= 1;
    }
    if (dz < ((f64)(-half_z) * 1.5)) {
        flags |= 0x20;
    }
    if (((f64)half_z * 1.5) < dz) {
        flags |= 0x10;
    }
    return flags;
}

s32 WorldDoor_Math_0002(void *pos_ptr) {
    const Vec3f *pos = pos_ptr;
    void *zones_raw = gWorkMem_0332;
    const DoorZoneEntry *zones = zones_raw;
    const DoorZoneEntry *zone;
    s32 zone_idx;
    s32 dx_step;
    s32 dz_step;
    s32 col_base;
    s32 wrapped_z;
    s32 dz_offset;
    s32 dz_wrapped;
    s32 col;
    s32 z_row_base;
    s32 vert;
    s32 diag;

    if (WorldGen_Leaf_0211(pos_ptr, 1.0f) == 0) {
        return -1;
    }

    zone_idx = WorldGen_Leaf_0212(pos_ptr);
    zone = &zones[zone_idx];

    dx_step = (pos->x < zone->center.x) ? -1 : 1;
    col_base = zone_idx + dx_step;
    dz_step = (pos->z < zone->center.z) ? 3 : -3;

    wrapped_z = zone_idx + dz_step;
    if (wrapped_z >= 9) {
        dz_offset = -9;
    } else if (wrapped_z < 0) {
        dz_offset = 9;
    } else {
        dz_offset = 0;
    }
    dz_wrapped = dz_step + dz_offset;

    col = WorldGen_Leaf_0142(col_base, 3) + ((zone_idx / 3) * 3);
    z_row_base = ((zone_idx + dz_wrapped) / 3) * 3;
    diag = WorldGen_Leaf_0142(col_base, 3) + z_row_base;
    vert = (zone_idx % 3) + z_row_base;

    return (diag << 24) | (vert << 16) | (col << 8) | zone_idx;
}

void *WorldDoor_Leaf_0003(s32 index) {
    void *zones_raw = gWorkMem_0332;
    DoorZoneEntry *zones = zones_raw;

    return &zones[index];
}

void WorldDoor_Leaf_0004(s32 unused) {
    (void)unused;
}

void WorldDoor_Leaf_0005(void *node_ptr) {
    DoorCoreObj *node = node_ptr;

    CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 0);
}

void WorldDoor_Leaf_0006(void *node_ptr) {
    DoorCoreObj *node = node_ptr;

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void WorldDoor_Leaf_0007(void *node_ptr) {
    DoorCoreObj *node = node_ptr;

    node->callback(node);
}

void WorldDoor_Leaf_0008(void *node_ptr) {
    DoorCoreObj *node = node_ptr;

    node->state_stack[node->state_depth - 1].step = 0;
    CoreObj_Leaf_0037(node->state_stack, &node->state_depth);
}

void *WorldDoor_Leaf_0009(void *node_ptr) {
    door_dispatch_step(node_ptr, gStaticData_1422);
    return NULL;
}

void WorldDoor_Leaf_0010(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreInitPos *init_pos = node->init_pos;
    DoorCoreWork *work = CoreObj_Step_0067(node, 0, 0x58U, 0);
    void *tables_raw = gStaticData_1421;
    DoorCoreDesc *const *stage_tables = tables_raw;
    DoorCoreDesc *stage_descs;
    s16 stage_id = 0;

    if (work == NULL) {
        node->callback(node);
        return;
    }

    memcpy(&stage_id, &gWorkMem_0445, sizeof(stage_id));
    stage_descs = stage_tables[stage_id];
    if (stage_descs == NULL) {
        node->callback(node);
        return;
    }

    work->sub.desc = &stage_descs[init_pos->entry_index];
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    door_dispatch_current(node, gStaticData_1422);
}

void *WorldDoor_Math_0011(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    DoorCoreDesc *desc = work->sub.desc;
    s32 init_ok = 0;

    switch (desc->door_type) {
    case DOOR_CORE_TYPE_01:
    case DOOR_CORE_TYPE_02:
    case DOOR_CORE_TYPE_03:
    case DOOR_CORE_TYPE_04:
    case DOOR_CORE_TYPE_05:
    case DOOR_CORE_TYPE_06:
        init_ok = WorldDoor_Step_0013(node);
        break;
    case DOOR_CORE_TYPE_07: {
        void *res_ptr = WorldDoor_Step_0059(node);
        memcpy(&init_ok, &res_ptr, sizeof(init_ok));
        break;
    }
    case DOOR_CORE_TYPE_08:
    case DOOR_CORE_TYPE_09:
        init_ok = StageBridgeSpan_Step_0006(node);
        break;
    case DOOR_CORE_TYPE_14:
        init_ok = StageGondola_Step_0041(node);
        break;
    default:
        break;
    }

    if (init_ok == 0) {
        return NULL;
    }

    work->sub.active_flag = 1;
    work->sub.status = 2;
    work->sub.direction = 0;
    work->sub.angle = 0;
    work->sub.door_slot_id = 0x80U;
    work->sub.offset = 0.0f;

    if (work->sub.desc->side_a_room != 0x80U) {
        work->sub.room_a = WorldGen_Step_0030(work->sub.desc->side_a_room);
    }
    if (work->sub.desc->side_b_room != 0x80U) {
        work->sub.room_b = WorldGen_Step_0030(work->sub.desc->side_b_room);
    }

    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    door_dispatch_current(node, gStaticData_1422);
    return NULL;
}

void WorldDoor_Step_0012(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    DoorCoreInitPos *init_pos = node->init_pos;
    DoorCoreFigure *figure = node->figure;
    DoorCoreSubState *sub = &work->sub;

    if (WorldGen_Step_0034(node, &init_pos->pos) != 0) {
        node->callback(node);
        return;
    }

    door_copy_game_colors(figure);
    if (sub->desc->door_type == DOOR_CORE_TYPE_07) {
        DoorCoreFigure *left = figure->first_child;
        DoorCoreFigure *right = left->next_sibling;

        door_copy_game_colors(figure);
        door_copy_game_colors(left);
        door_copy_game_colors(right);
    }

    WorldDoor_Leaf_0014(node);

    switch (sub->desc->door_type) {
    case DOOR_CORE_TYPE_01:
        WorldDoor_Step_0016(node);
        break;
    case DOOR_CORE_TYPE_02:
        WorldDoor_Step_0032(node);
        break;
    case DOOR_CORE_TYPE_03:
    case DOOR_CORE_TYPE_04:
        WorldDoor_Step_0045(node);
        break;
    case DOOR_CORE_TYPE_05:
    case DOOR_CORE_TYPE_06:
        StageFinalStairway_Step_0024(node);
        break;
    case DOOR_CORE_TYPE_07:
        WorldDoor_Step_0060(node);
        break;
    case DOOR_CORE_TYPE_08:
    case DOOR_CORE_TYPE_09:
        StageBridgeSpan_Step_0008(node);
        break;
    case DOOR_CORE_TYPE_14:
        StageGondola_Step_0042(node);
        break;
    default:
        break;
    }

    WorldGen_Step_0024();
    if ((sub->room_a != NULL) && (sub->room_b != NULL)) {
        if ((WorldGen_Leaf_0028(sub->room_a) == 0) && (WorldGen_Leaf_0028(sub->room_b) == 0)) {
            figure->flags_00 |= 0x8000U;
            if (sub->coll_active == 1U) {
                WorldGen_Leaf_0125(node);
                sub->coll_active = 0U;
            }
        } else {
            figure->flags_00 &= 0x7FFFU;
            if (sub->coll_active == 0U) {
                WorldGen_Step_0123(node);
                sub->coll_active = 1U;
            }
        }
    }
}

s32 WorldDoor_Step_0013(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    DoorCoreSubState *sub = &work->sub;
    DoorCoreDesc *desc;
    DoorCoreFigure *figure;
    void *model_seg_ptr;

    figure = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    node->figure = figure;
    if (figure == NULL) {
        return 0;
    }

    WorldGen_Leaf_0036(node, figure);
    figure->level_id = (s32)gWorkMem_0473;
    desc = sub->desc;

    if ((desc->seg_index != 0xFFU) && (desc->model_seg_word != 0U)) {
        u32 seg_word = desc->model_seg_word | 0x40000000U;
        void *seg_ptr = door_word_to_ptr(seg_word);
        const u32 *resolved_word;

        figure->model_id = seg_ptr;
        figure->seg_index = (s16)desc->seg_index;
        figure->sub_variant = (s16)desc->sub_variant;
        resolved_word = WorldGen_Leaf_0139(seg_ptr, figure->level_id);
        model_seg_ptr = door_word_to_ptr(*resolved_word);
    } else {
        model_seg_ptr = door_word_to_ptr(desc->model_seg_word);
        figure->model_id = model_seg_ptr;
    }

    figure->flags |= 0x800U;
    figure->flags |= 0x100U;
    figure->draw_data = WorldGen_Step_0104(model_seg_ptr, figure->level_id, 1);
    figure->color_18 = gWorkMem_0471;
    figure->color_24 = gWorkMem_0410;

    node->flags |= 0x1000U;
    node->coll_handle = WorldGen_Step_0103(model_seg_ptr, figure->level_id);
    if (WorldGen_Step_0123(node) == 0) {
        sub->coll_active = 1U;
        sub->saved_callback = node->callback;
        node->callback = WorldDoor_Step_0015;
    }
    return 1;
}

s32 WorldDoor_Leaf_0014(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    s32 handled = 0;

    switch (node->pending_cmd) {
    case DOOR_CORE_CMD_NONE:
        handled = 1;
        break;
    case DOOR_CORE_CMD_CLOSE:
        work->sub.cur_state = DOOR_CORE_STATE_02;
        handled = 1;
        break;
    case DOOR_CORE_CMD_OPEN:
        work->sub.cur_state = DOOR_CORE_STATE_01;
        handled = 1;
        break;
    case DOOR_CORE_CMD_3:
        work->sub.cur_state = DOOR_CORE_STATE_03;
        handled = 1;
        break;
    case DOOR_CORE_CMD_4:
        work->sub.cur_state = DOOR_CORE_STATE_04;
        handled = 1;
        break;
    default:
        break;
    }

    if (handled == 1) {
        node->pending_cmd = 0U;
    }
    return handled;
}

void WorldDoor_Step_0015(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    DoorCoreSubState *sub = &work->sub;

    if (sub->coll_active == 1U) {
        WorldGen_Leaf_0125(node);
    }
    if (Archive_Step_0220(sub->archive_handle) != 0) {
        Archive_Step_0211(sub->archive_handle);
        sub->archive_handle = 0;
    }
    sub->saved_callback(node);
}

s32 WorldDoor_Step_0016(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreSubState *sub = &node->work->sub;

    if ((sub->cur_state != 0U) && (sub->cur_state != sub->prev_state)) {
        CoreObj_Leaf_0047(node->state_stack, &node->state_depth, 0);
    }

    switch (sub->cur_state) {
    case DOOR_CORE_STATE_01:
    case DOOR_CORE_STATE_10:
        WorldDoor_Leaf_0017(node);
        break;
    case DOOR_CORE_STATE_02:
        WorldDoor_Leaf_0018(node);
        break;
    case DOOR_CORE_STATE_03:
        WorldDoor_Leaf_0019(node);
        break;
    case DOOR_CORE_STATE_04:
        WorldDoor_Leaf_0020(node);
        break;
    case DOOR_CORE_STATE_08:
        WorldDoor_Leaf_0021(node);
        break;
    case DOOR_CORE_STATE_09:
        WorldDoor_Leaf_0022(node);
        break;
    case DOOR_CORE_STATE_11:
        WorldDoor_Leaf_0023(node);
        break;
    case DOOR_CORE_STATE_12:
        WorldDoor_Leaf_0074(node);
        break;
    case DOOR_CORE_STATE_13:
        WorldDoor_Leaf_0075(node);
        break;
    default:
        break;
    }

    sub->prev_state = sub->cur_state;
    return sub->cur_state;
}

void *WorldDoor_Leaf_0017(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1423, 0);
}

void *WorldDoor_Leaf_0018(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1424, 0);
}

void *WorldDoor_Leaf_0019(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1425, 0);
}

void *WorldDoor_Leaf_0020(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1426, 0);
}

void *WorldDoor_Leaf_0021(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1427, 1);
}

void *WorldDoor_Leaf_0022(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1428, -1);
}

void *WorldDoor_Leaf_0023(void *node_ptr) {
    return door_update_rot_y(node_ptr, gStaticData_1429, 0);
}

void WorldDoor_Step_0024(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreWork *work = node->work;
    void *player = NULL;

    memcpy(&player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    if (WorldGen_Math_0147(node->figure, player) != 0) {
        work->sub.direction = 1;
    } else {
        work->sub.direction = -1;
    }
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void WorldDoor_Leaf_0025(void) {
}

void WorldDoor_Leaf_0026(void *node_ptr) {
    DoorCoreObj *node = node_ptr;
    DoorCoreSubState *sub = &node->work->sub;

    if (kFloatConst_0015 <= sub->speed) {
        sub->speed = kFloatConst_0015;
    } else {
        sub->speed += kFloatConst_0016;
    }

    sub->angle = (s16)(sub->angle + (s32)sub->speed);
    if (sub->angle >= 0x4000) {
        sub->angle = 0x4000;
        sub->status = 1U;
        sub->speed = 0.0f;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}
