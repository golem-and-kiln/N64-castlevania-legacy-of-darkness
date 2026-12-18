/*
 * Stage water surface, ambient stage audio, secret door, and torch/brazier
 * effect mechanism state machines and update callbacks.
 */
#include "game_api.h"
#include "world/stage_mechanisms_epsilon.h"

#define MECH_RGBA_HALF ((0x80U << 24) | (0x80U << 16) | (0x80U << 8) | 0x80U)

static void mech_dispatch_state(MechObject *obj, void *table_raw) {
    MechStateSlot *slot = &obj->state_stack[obj->state_depth];
    MechCallback const *table = table_raw;

    slot->step += 1;
    table[slot->mode](obj);
}

static void mech_push_and_dispatch(MechObject *obj, void *table_raw) {
    obj->state_depth += 1;
    mech_dispatch_state(obj, table_raw);
    obj->state_depth -= 1;
}

void *WorldMech_Leaf_0119(void *node) {
    MechObject *obj = node;

    mech_push_and_dispatch(obj, &gStaticData_1564);
    return NULL;
}

void *WorldMech_Math_0120(void *node) {
    MechObject *obj = node;
    MechSpawnData *spawn = obj->spawn_data;
    void *work_mem_raw = &gWorkMem_0319;
    void *const *work_mem_ref = work_mem_raw;
    MechFigure *fig;
    MechMaterial *mat;

    fig = CoreObj_Math_0131(0x201, *work_mem_ref);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->flags |= 0x400;
    fig->asset_ctx = gGameState.state_field_2B14;

    switch (gGameState.stage_overlay_index) {
    case MECH_STAGE_IDX_04: {
        void *table_raw = &gStaticData_1561;
        MechScrollEntry *entries = table_raw;

        obj->work.water.entry = &entries[spawn->entry_index];
        break;
    }
    case MECH_STAGE_IDX_05: {
        void *entry_raw = &gStaticData_1562;
        MechScrollEntry *entry = entry_raw;

        obj->work.water.entry = entry;
        break;
    }
    default:
        obj->callback(obj);
        return NULL;
    }

    fig->asset_ref = obj->work.water.entry->asset_ref;
    WorldGen_Leaf_0036(obj, fig);

    fig->color_rgba = MECH_RGBA_HALF;
    fig->attr_1C.word = -0x80;
    fig->pos.z += 0.5;
    fig->draw_handle = WorldGen_Step_0104(fig->asset_ref, fig->asset_ctx, 8);

    mat = WorldGen_Step_0128(obj, obj->work.water.entry, 0xA);
    obj->work.water.mat = mat;
    if (mat == NULL) {
        obj->callback(obj);
        return NULL;
    }

    mat->b = 0x80;
    mat->g = 0x80;
    mat->r = 0x80;
    mat->alpha1 = 0x80;
    mat->alpha2 = 0x80;

    fig->material_id = WorldGen_Math_0127(mat);
    if (gWorkMem_0480 != 2) {
        mat->alpha2 = 0;
        fig->type_flags |= (s16)CVL_FLAG_HIGH_BIT16;
    }

    if (obj->spawn_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    mech_dispatch_state(obj, &gStaticData_1564);
    return NULL;
}

void WorldMech_Math_0121(void *node) {
    MechObject *obj = node;
    MechFigure *fig = obj->fig;
    MechMaterial *mat = obj->work.water.mat;
    u16 prev_state;
    s32 cur_state;
    s32 index;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        obj->callback(obj);
        return;
    }

    prev_state = obj->work.water.prev_state;
    cur_state = gGameState.state_field_2B34;
    if (cur_state != (s32)prev_state) {
        if (prev_state == 2) {
            obj->work.water.flags |= 0x2000;
        } else if (cur_state == 2) {
            fig->type_flags &= 0x7FFF;
            obj->work.water.flags |= 0x1000;
        }
    }

    if (obj->work.water.flags & 0x1000) {
        if (mat->alpha2 >= 0x80) {
            mat->alpha2 = 0x80;
            obj->work.water.flags &= 0xEFFF;
        } else {
            mat->alpha2 += 1;
        }
    }

    if (obj->work.water.flags & 0x2000) {
        if (mat->alpha2 < 2) {
            mat->alpha2 = 0;
            fig->type_flags |= (s16)CVL_FLAG_HIGH_BIT16;
            obj->work.water.flags &= 0xDFFF;
        } else {
            mat->alpha2 -= 1;
        }
    }

    obj->work.water.prev_state = (u16)gGameState.state_field_2B34;
    if (fig->type_flags >= 0) {
        for (index = 0; index < 2; index++) {
            f32 scale_u = (f32)(1 << mat->shift_u);
            f32 scale_v = (f32)(1 << mat->shift_v);
            f32 time = (f32)(u16)gGameState.state_field_052C;

            mat->uv_u[index] = WorldGen_Leaf_0143(obj->work.water.entry->rate_u[index] * time, scale_u);
            mat->uv_v[index] = WorldGen_Leaf_0143(obj->work.water.entry->rate_v[index] * time, scale_v);
        }

        obj->work.water.angle = (s16)((u16)gGameState.state_field_052C * 0x444);
        mat->alpha1 = (s16)((sins((u16)obj->work.water.angle) / 1024) + 0x80);
        fig->material_id = WorldGen_Math_0127(mat);
    }
}

void *WorldMech_Leaf_0122(void *node) {
    MechObject *obj = node;

    mech_push_and_dispatch(obj, &gStaticData_1565);
    return NULL;
}

void *WorldMech_Step_0123(void *node) {
    MechObject *obj = node;
    MechSpawnData *spawn = obj->spawn_data;
    void *table_raw = NULL;

    switch ((u16)gWorkMem_0445) {
    case MECH_STAGE_IDX_00:
        table_raw = &gStageOvlData_066;
        break;
    case MECH_STAGE_IDX_03:
        table_raw = &gStageOvlData_037;
        break;
    case MECH_STAGE_IDX_04:
        table_raw = &gStageOvlData_042;
        break;
    case MECH_STAGE_IDX_06:
        table_raw = &gStageOvlData_058;
        break;
    case MECH_STAGE_IDX_07:
        table_raw = &gStageOvlData_057;
        break;
    case MECH_STAGE_IDX_11:
        table_raw = &gStageOvlData_040;
        break;
    case MECH_STAGE_IDX_17:
        table_raw = &gStageOvlData_049;
        break;
    case MECH_STAGE_IDX_27:
        table_raw = &gStageOvlData_009;
        break;
    default:
        break;
    }

    if (table_raw != NULL) {
        MechStageSoundEntry *entries = table_raw;
        MechStageSoundEntry *entry = &entries[spawn->entry_index];

        obj->work.sound.entry = entry;
        obj->work.sound.entry_flags = entry->flags;
    }

    if (obj->spawn_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    mech_dispatch_state(obj, &gStaticData_1565);
    return NULL;
}

void *WorldMech_Step_0124(void *node) {
    MechObject *obj = node;

    if ((gWorkMem_0445 != 0x11) || (WorldGen_Leaf_0134(1) != 0)) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        mech_dispatch_state(obj, &gStaticData_1565);
    }
    return NULL;
}

void *WorldMech_Math_0125(void *node) {
    MechObject *obj = node;
    MechStageSoundEntry *entry = obj->work.sound.entry;
    s32 mode = obj->work.sound.entry_flags & 0xF;

    if (mode == 0) {
        obj->work.sound.audio_handle = Archive_Step_0210(entry->sound_id, &entry->pos1, &entry->pos2);
        obj->work.sound.center.x = (entry->pos2.x + entry->pos1.x) * 0.5;
        obj->work.sound.center.y = (entry->pos2.y + entry->pos1.y) * 0.5;
        obj->work.sound.center.z = (entry->pos2.z + entry->pos1.z) * 0.5;
    } else if (mode == 1) {
        obj->work.sound.audio_handle = Archive_Step_0209(entry->sound_id, &entry->pos1);
        obj->work.sound.center.x = entry->pos1.x;
        obj->work.sound.center.y = entry->pos1.y;
        obj->work.sound.center.z = entry->pos1.z;
    }

    if (Archive_Step_0220(obj->work.sound.audio_handle) == 0) {
        obj->callback(obj);
        return NULL;
    }

    Archive_Math_0214(obj->work.sound.audio_handle, entry->param_1C, entry->param_20);
    Archive_Math_0215(obj->work.sound.audio_handle, entry->param_24, 0.0f);

    obj->work.sound.prev_callback = obj->callback;
    obj->callback = WorldMech_Step_0127;

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
    mech_dispatch_state(obj, &gStaticData_1565);
    return NULL;
}

void WorldMech_Step_0126(void *node) {
    MechObject *obj = node;
    MechStageSoundEntry *entry = obj->work.sound.entry;
    s32 in_range = 0;

    if (!(obj->work.sound.entry_flags & 0x8000)) {
        switch (obj->work.sound.entry_flags & 0xF) {
        case MECH_SOUND_RANGE_DUAL: {
            s32 check_a = WorldGen_Step_0034(obj, &entry->pos1);
            s32 check_b = WorldGen_Step_0034(obj, &obj->work.sound.center);
            s32 check_c = WorldGen_Step_0034(obj, &entry->pos2);

            in_range = check_c * check_b * check_a;
            break;
        }
        case MECH_SOUND_RANGE_CENTER:
            in_range = WorldGen_Step_0034(obj, &obj->work.sound.center);
            break;
        default:
            break;
        }

        if (in_range != 0) {
            obj->callback(obj);
        }
    }
}

void WorldMech_Step_0127(void *node) {
    MechObject *obj = node;

    if (Archive_Step_0220(obj->work.sound.audio_handle) != 0) {
        Archive_Step_0211(obj->work.sound.audio_handle);
    }
    obj->work.sound.prev_callback(obj);
}

void *WorldMech_Leaf_0128(void *node) {
    MechObject *obj = node;

    mech_push_and_dispatch(obj, &gStaticData_1566);
    return NULL;
}

void *WorldMech_Step_0129(void *node) {
    MechObject *obj = node;
    void *work_mem_raw = &gWorkMem_0319;
    void *const *work_mem_ref = work_mem_raw;
    void *table_raw = &gStaticData_1563;
    void *const *asset_table = table_raw;
    MechFigure *fig;
    MechIntCallback next_cb = WorldMech_Step_0135;
    s32 initial_val;

    fig = CoreObj_Math_0131(1, *work_mem_ref);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->asset_ctx = gGameState.state_field_2B14;
    fig->asset_ref = asset_table[gGameState.stage_overlay_index];
    memcpy(&fig->color_rgba, &gGameState.state_field_2B0C, sizeof(fig->color_rgba));
    memcpy(&fig->env_word, &gGameState.state_field_007C, sizeof(fig->env_word));

    WorldGen_Leaf_0036(obj, fig);

    obj->kind_id |= 0x1000;
    obj->model_handle = WorldGen_Step_0103(fig->asset_ref, fig->asset_ctx);
    fig->draw_handle = WorldGen_Step_0104(fig->asset_ref, fig->asset_ctx, 1);
    WorldGen_Step_0123(obj);

    obj->work.door.prev_callback = obj->callback;
    memcpy(&obj->callback, &next_cb, sizeof(obj->callback));

    initial_val = obj->work.door.value;
    obj->work.door.velocity = 0;
    obj->work.door.value = 0;
    obj->work.door.base_value = initial_val << 8;
    obj->door_state = 1;

    if (obj->spawn_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    mech_dispatch_state(obj, &gStaticData_1566);
    return NULL;
}

void *WorldMech_Leaf_0130(void *node) {
    MechObject *obj = node;
    MechFigure *fig = obj->fig;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&fig->color_rgba, &gGameState.state_field_2B0C, sizeof(fig->color_rgba));
    memcpy(&fig->env_word, &gGameState.state_field_007C, sizeof(fig->env_word));

    mech_push_and_dispatch(obj, &gStaticData_1567);
    return NULL;
}

s32 WorldMech_Leaf_0131(void *node) {
    MechObject *obj = node;

    if (obj->door_state == 2) {
        Archive_Math_0176(0x18D, &obj->fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    return 0;
}

s32 WorldMech_Leaf_0132(void *node) {
    MechObject *obj = node;
    MechFigure *fig = obj->fig;
    s32 val;
    s32 limit;

    if (obj->work.door.velocity < 0x11111) {
        obj->work.door.velocity += 0x1234;
    }

    val = obj->work.door.value + obj->work.door.velocity;
    limit = obj->work.door.base_value + 0x200000;
    obj->work.door.value = val;
    if (limit < val) {
        obj->work.door.velocity = 0;
        obj->work.door.value = limit;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        val = obj->work.door.value;
    }

    fig->rot.x = (s16)(val >> 8);
    return 0;
}

s32 WorldMech_Leaf_0133(void *node) {
    MechObject *obj = node;

    if (obj->door_state == 1) {
        Archive_Math_0176(0x18D, &obj->fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    return 0;
}

s32 WorldMech_Leaf_0134(void *node) {
    MechObject *obj = node;
    MechFigure *fig = obj->fig;
    s32 min_val;
    s32 val;

    if (obj->work.door.velocity < 0x11111) {
        obj->work.door.velocity += 0x1234;
    }

    min_val = obj->work.door.base_value;
    val = obj->work.door.value - obj->work.door.velocity;
    obj->work.door.value = val;
    if (val < min_val) {
        obj->work.door.velocity = 0;
        obj->work.door.value = min_val;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
        val = obj->work.door.value;
    }

    fig->rot.x = (s16)(val >> 8);
    return 0;
}

s32 WorldMech_Step_0135(void *node) {
    MechObject *obj = node;
    MechCallback prev;

    if (obj->work.door.flag_ref != NULL) {
        Flags_SetHighBit16(obj->work.door.flag_ref);
    }

    prev = obj->work.door.prev_callback;
    WorldGen_Leaf_0125(obj);
    prev(obj);
    return 0;
}

void *WorldMech_Leaf_0136(void *node) {
    MechObject *obj = node;

    mech_push_and_dispatch(obj, &gStaticData_1574);
    return NULL;
}

void *WorldMech_Math_0137(void *node) {
    MechObject *obj = node;
    MechScrollEntry *entry = WorldMech_Leaf_0140(obj);
    void *work_mem_raw = &gWorkMem_0319;
    void *const *work_mem_ref = work_mem_raw;
    MechFigure *fig;
    MechMaterial *mat;
    s32 index;

    if (entry == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(0x201, *work_mem_ref);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);

    fig->asset_ctx = gGameState.state_field_2B14;
    fig->flags |= 0xD00;
    fig->asset_ref = entry->asset_ref;
    memcpy(&fig->color_rgba, &gGameState.state_field_2B0C, sizeof(fig->color_rgba));
    fig->attr_1C.bytes.b3 = 0x80;
    memcpy(&fig->env_word, &gGameState.state_field_007C, sizeof(fig->env_word));
    fig->draw_handle = WorldGen_Step_0104(entry->asset_ref, gGameState.state_field_2B14, 8);

    mat = WorldGen_Step_0128(obj, entry, 0);
    if (mat == NULL) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.scroll.mat = mat;
    mat->b = 0x99;
    mat->g = 0x99;
    mat->r = 0x99;
    mat->alpha2 = 0x80;

    for (index = 0; index < 2; index++) {
        obj->work.scroll.rate_u[index] = entry->rate_u[index];
        obj->work.scroll.rate_v[index] = entry->rate_v[index];
    }
    obj->work.scroll.angle_accum = 0;

    fig->material_id = WorldGen_Math_0127(mat);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    mech_dispatch_state(obj, &gStaticData_1574);
    return NULL;
}

void *WorldMech_Math_0138(void *node) {
    MechObject *obj = node;
    MechMaterial *mat = obj->work.scroll.mat;
    MechFigure *fig = obj->fig;
    f32 max_u;
    f32 max_v;
    s32 index;

    mat->r = gGameState.state_field_2B0C;
    mat->g = gGameState.state_field_2B0D;
    mat->b = gGameState.state_field_2B0E;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        mech_dispatch_state(obj, &gStaticData_1574);
        return NULL;
    }

    max_u = (f32)(1 << mat->shift_u);
    max_v = (f32)(1 << mat->shift_v);
    for (index = 0; index < 2; index++) {
        mat->uv_u[index] += obj->work.scroll.rate_u[index];
        mat->uv_v[index] += obj->work.scroll.rate_v[index];

        if ((f64)mat->uv_u[index] < 0.0) {
            mat->uv_u[index] += max_u;
        } else if (max_u < mat->uv_u[index]) {
            mat->uv_u[index] -= max_u;
        }

        if ((f64)mat->uv_v[index] < 0.0) {
            mat->uv_v[index] += max_v;
        } else if (max_v < mat->uv_v[index]) {
            mat->uv_v[index] -= max_v;
        }
    }

    obj->work.scroll.angle_accum = (obj->work.scroll.angle_accum + 0x444) & 0xFFFF;
    mat->alpha1 = (s16)(((f64)(f32)((f64)sins((u16)obj->work.scroll.angle_accum) / 32768.0) * 64.0) + 0x80);
    fig->material_id = WorldGen_Math_0127(mat);
    memcpy(&fig->env_word, &gWorkMem_0410, sizeof(fig->env_word));
    return NULL;
}

void WorldMech_Leaf_0139(void *node) {
    MechObject *obj = node;

    obj->callback(obj);
}

void *WorldMech_Leaf_0140(void *node) {
    MechObject *obj = node;
    MechSpawnData *spawn = obj->spawn_data;
    void *table_raw = NULL;

    switch (gWorkMem_0445) {
    case MECH_STAGE_IDX_04:
        table_raw = &gStaticData_1568;
        break;
    case MECH_STAGE_IDX_05:
        table_raw = &gStaticData_1569;
        break;
    case MECH_STAGE_IDX_11:
        table_raw = &gStaticData_1570;
        break;
    case MECH_STAGE_IDX_15:
        table_raw = &gStaticData_1571;
        break;
    default:
        return NULL;
    }

    MechScrollEntry *entries = table_raw;
    return &entries[spawn->entry_index];
}

void *WorldMech_Leaf_0141(void *node) {
    MechObject *obj = node;

    mech_push_and_dispatch(obj, &gStaticData_1575);
    return NULL;
}

void *WorldMech_Math_0142(void *node) {
    MechObject *obj = node;
    void *src_fig_raw = &gStaticData_1622;
    MechFigure *const *src_fig_ref = src_fig_raw;
    MechFigure *src_fig = *src_fig_ref;
    void *entry_raw = &gStaticData_1572;
    const MechScrollEntry *entry = entry_raw;
    void *arg_raw = &gStaticData_1621;
    void *const *arg_ref = arg_raw;
    MechMaterial *mat;
    MechFigure *fig;
    u32 seg_addr = CVL_SEG06_OFF_003EC8;
    s32 index;

    mat = WorldGen_Step_0128(obj, entry_raw, 0);
    if (mat == NULL) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.scroll.mat = mat;
    mat->alpha1 = 0x80;
    mat->b = 0x99;
    mat->g = 0x99;
    mat->r = 0x99;
    mat->blend_mode = 2;
    if (gWorkMem_0445 == 0x2E) {
        mat->blend_mode = 4;
        mat->b = 0;
        mat->g = 0;
        mat->r = 0;
    }

    fig = CoreObj_Math_0131(0x204, *arg_ref);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->attr_1C.word = 0;
    fig->attr_1C.bytes.b3 = 0x80;
    fig->flags |= 0x480;
    fig->pos.x = src_fig->pos.x;
    fig->pos.y = WorldMech_Math_0146(src_fig->pos.y);
    fig->scale.x = kFloatConst_0078;
    fig->scale.y = kFloatConst_0078;
    fig->scale.z = kFloatConst_0078;
    fig->pos.z = src_fig->pos.z;
    fig->asset_ref = NULL;
    memcpy(&fig->asset_ref, &seg_addr, sizeof(seg_addr));
    memcpy(&fig->asset_ctx, &gWorkMem_0475, sizeof(fig->asset_ctx));
    fig->material_id = WorldGen_Math_0127(mat);

    for (index = 0; index < 2; index++) {
        obj->work.scroll.rate_u[index] = entry->rate_u[index];
        obj->work.scroll.rate_v[index] = entry->rate_v[index];
    }
    obj->work.scroll.angle_accum = 0;
    obj->work.scroll.step_flags = 0;

    if (gWorkMem_0445 != 0x2E) {
        MechObject *child = ObjectNode_CreateChild(obj, 0x1C1);

        child->work.scroll.mat = NULL;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    mech_dispatch_state(obj, &gStaticData_1575);
    return NULL;
}

void *WorldMech_Step_0143(void *node) {
    MechObject *obj = node;

    if ((gWorkMem_0445 == 0x29) && (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        mech_dispatch_state(obj, &gStaticData_1575);
        return NULL;
    }

    mech_push_and_dispatch(obj, &gStaticData_1576);
    WorldMech_Math_0148(obj);
    WorldMech_Leaf_0149(obj);
    return NULL;
}

f32 WorldMech_Math_0144(void *node) {
    MechObject *obj = node;
    void *src_fig_raw = &gStaticData_1622;
    MechFigure *const *src_fig_ref = src_fig_raw;
    MechFigure *src_fig = *src_fig_ref;
    MechFigure *fig = obj->fig;

    fig->pos.x = src_fig->pos.x;
    fig->pos.z = src_fig->pos.z;
    fig->pos.y = WorldMech_Math_0146(src_fig->pos.y);
    return WorldMech_Leaf_0147();
}
