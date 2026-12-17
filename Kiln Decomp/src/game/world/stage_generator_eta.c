/* Stage sky lighting, time-of-day color interpolation, and pivot transform helpers. */

#include <string.h>
#include "game_api.h"
#include "world/stage_generator_eta.h"

#define STAGE_LIGHTING_SPECIAL_STAGE 0x1C
#define STAGE_LIGHTING_TIME_SLOTS    4
#define STAGE_MODEL_HIDDEN_FLAG      0x8000U
#define STAGE_MODEL_VISIBLE_MASK     0x7FFFU
#define STAGE_MODEL_SKY_FLAGS        0x800U
#define STAGE_DEFAULT_SKY_HEIGHT     450.0f
#define STAGE_ANGLE_SCALE            32768.0f
#define STAGE_TIME_STEP_RATE         0.00666666666667

static void *WorldGen_ReadPtrGlobal(const void *src) {
    u32 bits = 0;
    void *ptr = NULL;
    size_t copy_size = sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr);

    memcpy(&bits, src, sizeof(bits));
    memcpy(&ptr, &bits, copy_size);
    return ptr;
}

static void WorldGen_WritePtrGlobal(void *dst, const void *ptr) {
    u32 bits = 0;
    size_t copy_size = sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr);
    memcpy(&bits, &ptr, copy_size);
    memcpy(dst, &bits, sizeof(bits));
}

static u8 WorldGen_LerpChannel(u8 a, u8 b, f32 t, f64 inv_t) {
    f64 blended = ((f64)a * inv_t) + (f64)((f32)b * t) + 0.5;
    return (u8)(s32)blended;
}

static u16 WorldGen_LerpU16(u16 a, u16 b, f32 t, f64 inv_t) {
    f64 blended = ((f64)a * inv_t) + (f64)((f32)b * t) + 0.5;
    return (u16)(s32)blended;
}

static void WorldGen_RotatePair(f32 *coord_a, f32 *coord_b, f32 target_a, f32 target_b, u16 delta_angle) {
    f32 da = target_a - *coord_a;
    f32 db = target_b - *coord_b;
    f32 dist = __osSdkHelper_118((db * db) + (da * da));
    u16 base_angle = (u16)CoreObj_Leaf_0110((s32)da, (s32)db);
    u16 rot_angle = (u16)(base_angle - delta_angle);
    f32 rx = ((f32)sins(rot_angle) / STAGE_ANGLE_SCALE) * dist;
    f32 ry = ((f32)coss(rot_angle) / STAGE_ANGLE_SCALE) * dist;
    f32 bx = ((f32)sins(base_angle) / STAGE_ANGLE_SCALE) * dist;
    f32 by = ((f32)coss(base_angle) / STAGE_ANGLE_SCALE) * dist;

    *coord_a += (bx - rx);
    *coord_b += (by - ry);
}

void WorldGen_Leaf_0159(void *src, void *dst) {
    const StageTransformNode *node = src;
    StageTransform *out = dst;

    out->pos.x = node->pos.x;
    out->pos.y = node->pos.y;
    out->pos.z = node->pos.z;
}

void WorldGen_Leaf_0160(void *src, void *dst) {
    const StageTransformNode *node = src;
    StageTransform *out = dst;

    out->pos.x = node->pos.x;
    out->pos.y = node->pos.y;
    out->pos.z = node->pos.z;
    out->rot.x = node->rot.x;
    out->rot.y = node->rot.y;
    out->rot.z = node->rot.z;
}

s32 WorldGen_Math_0161(void *target_ptr, void *mover_ptr, void *ref_ptr) {
    const StageTransformNode *target = target_ptr;
    StageTransformNode *mover = mover_ptr;
    const StageTransform *ref = ref_ptr;
    u16 delta_angle = (u16)(target->rot.x - ref->rot.x);

    WorldGen_RotatePair(&mover->pos.y, &mover->pos.z, target->pos.y, target->pos.z, delta_angle);
    return 0;
}

s32 WorldGen_Math_0162(void *target_ptr, void *mover_ptr, void *ref_ptr) {
    const StageTransformNode *target = target_ptr;
    StageTransformNode *mover = mover_ptr;
    const StageTransform *ref = ref_ptr;
    u16 delta_angle = (u16)(target->rot.z - ref->rot.z);

    WorldGen_RotatePair(&mover->pos.x, &mover->pos.y, target->pos.x, target->pos.y, delta_angle);
    return 0;
}

void *WorldGen_Leaf_0163(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    void *raw_table = &gStaticData_1400;
    StageSkyCallbackFn *callbacks = raw_table;
    s16 depth = (s16)(obj->state_depth + 1);
    s32 stack_idx = depth * 2;

    obj->state_depth = depth;
    obj->state_stack[stack_idx] = (u8)(obj->state_stack[stack_idx] + 1);
    callbacks[obj->state_stack[stack_idx + 1]](obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void WorldGen_Math_0164(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    void *raw_pairs = &gStaticData_1392;
    const StageAnglePair *pairs = raw_pairs;
    void *raw_sky_handles = &gWorkMem_0319;
    void **sky_handles = raw_sky_handles;
    void *raw_light_colors = &gWorkMem_0322;
    s32 *light_colors = raw_light_colors;
    void *raw_init = &gStaticData_1402;
    const StageLightingEntry *init_entry = raw_init;
    void *fog_handle;
    StageSkyModel *model;
    s32 i;

    for (i = 0; i < 2; i++) {
        sky_handles[i] = CoreObj_Step_0125();
        light_colors[i] = WorldGen_Math_0182(pairs[i].yaw, pairs[i].pitch);
    }

    fog_handle = CoreObj_Step_0125();
    WorldGen_WritePtrGlobal(&gWorkMem_0321, fog_handle);

    CoreObj_Leaf_0127(sky_handles[0], WorldGen_ReadPtrGlobal(&gStaticData_1622));
    CoreObj_Leaf_0127(sky_handles[1], WorldGen_ReadPtrGlobal(&gStaticData_1623));
    CoreObj_Leaf_0127(fog_handle, WorldGen_ReadPtrGlobal(&gStaticData_1623));

    model = CoreObj_Math_0131(4, WorldGen_ReadPtrGlobal(&gStaticData_1620));
    obj->model = model;
    WorldGen_WritePtrGlobal(&gWorkMem_0328, model);

    model->draw_list = NULL;
    model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
    if (gWorkMem_0404 == 0x140) {
        model->dlist_phys = (u32)osVirtualToPhysical(&gStaticData_1394);
    } else {
        model->dlist_phys = (u32)osVirtualToPhysical(&gStaticData_1395);
    }
    model->flags |= STAGE_MODEL_SKY_FLAGS;
    model->height = STAGE_DEFAULT_SKY_HEIGHT;
    model->matrix_ptr = WorldGen_ReadPtrGlobal(&gWorkMem_0410);

    Archive_Leaf_0073(fog_handle, WorldGen_Leaf_0181(init_entry->colors[0], 1.0f), (u8)light_colors[0]);
    Archive_Leaf_0071(fog_handle, (s32)init_entry->colors[2]);

    gWorkMem_0479 = 0;
    kFloatConst_0003 = 0.0f;
    WorldGen_WritePtrGlobal(&gStaticData_1399, NULL);
    obj->light_state.fixed_mode = 0;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    if ((gWorkMem_0445 == 0) || (gWorkMem_0445 == 3) || (gWorkMem_0445 == 6)) {
        obj->light_state.fixed_mode = 1;
        ObjectNode_CreateChild(obj, 0x1B4);
    }
}

s32 WorldGen_Step_0165(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    void *raw_groups = &gStaticData_1403;
    StageLightingGroup *groups = raw_groups;
    void *raw_sky_handles = &gWorkMem_0319;
    void **sky_handles = raw_sky_handles;
    void *raw_light_colors = &gWorkMem_0322;
    s32 *light_colors = raw_light_colors;
    void *raw_scales = &gStaticData_1396;
    const f32 *scales = raw_scales;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *raw_saved = &gWorkMem_0325;
    StageLightingEntry *saved_entry = raw_saved;
    StageLightingEntry *selected;
    StageLightingEntry copy_buf;
    s32 i;
    s32 j;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    if (gGameState.stage_overlay_index != STAGE_LIGHTING_SPECIAL_STAGE) {
        u16 is_static = groups[gGameState.stage_overlay_index].is_static;
        obj->light_state.is_static = is_static;
        if (is_static == 0) {
            s32 slot = WorldGen_Leaf_0184();
            obj->light_state.prev_slot = slot;
            obj->light_state.cur_slot = slot;
            if (obj->light_state.fixed_mode == 0) {
                gGameState.state_field_2B34 = (slot == 2) ? 0 : 1;
            }
            selected = &groups[gGameState.stage_overlay_index].entries[obj->light_state.cur_slot];
        } else {
            selected = groups[gGameState.stage_overlay_index].entries;
            gGameState.state_field_2B34 = 0;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        }
    } else {
        selected = &groups[STAGE_LIGHTING_SPECIAL_STAGE].entries[gGameState.state_field_28D2];
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
    }

    obj->light_state.cur_entry = selected;
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            Archive_Leaf_0073(sky_handles[i], WorldGen_Leaf_0181(selected->colors[0], scales[j + 1]),
                              (u8)light_colors[j]);
        }
    }

    WorldGen_Step_0177(selected);
    copy_buf = *selected;
    *cur_entry = copy_buf;
    *blended_entry = copy_buf;
    *saved_entry = *selected;
    return 0;
}

void WorldGen_Math_0166(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    StageSkyModel *model = obj->model;
    void *raw_groups = &gStaticData_1403;
    StageLightingGroup *groups = raw_groups;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *raw_phase = &gWorkMem_0329;
    s16 *phase = raw_phase;
    void *override_entry;
    s32 new_slot;
    s32 prev_slot;
    u32 ambient_bits = 0;

    switch (gGameState.state_field_2B30) {
        case STAGE_LIGHT_MODE_HIDE:
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_A:
            *phase = 2;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_B:
            *phase = 2;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        default:
            break;
    }

    obj->light_state.prev_slot = obj->light_state.cur_slot;
    new_slot = WorldGen_Leaf_0184();
    obj->light_state.cur_slot = new_slot;
    prev_slot = obj->light_state.prev_slot;
    obj->light_state.cur_entry = &groups[gGameState.stage_overlay_index].entries[prev_slot];

    if (new_slot != prev_slot) {
        void *mat_ptr = NULL;
        size_t mat_copy = sizeof(ambient_bits) < sizeof(mat_ptr) ? sizeof(ambient_bits) : sizeof(mat_ptr);

        model->type_id &= STAGE_MODEL_VISIBLE_MASK;
        memcpy(&ambient_bits, &gGameState.state_field_007C, sizeof(ambient_bits));
        memcpy(&mat_ptr, &ambient_bits, mat_copy);
        model->matrix_ptr = mat_ptr;
        obj->light_state.blend = 0.0f;
        if (obj->light_state.fixed_mode == 0) {
            gGameState.state_field_2B34 = (obj->light_state.cur_slot == 2) ? 0 : 1;
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    override_entry = WorldGen_ReadPtrGlobal(&gStaticData_1399);
    if (override_entry != NULL) {
        WorldGen_Leaf_0176(cur_entry, override_entry, kFloatConst_0003, blended_entry);
    } else {
        *blended_entry = *cur_entry;
    }
    WorldGen_Step_0177(blended_entry);
    memcpy(&ambient_bits, &gGameState.state_field_007C, sizeof(ambient_bits));
    {
        void *mat_ptr = NULL;
        size_t mat_copy = sizeof(ambient_bits) < sizeof(mat_ptr) ? sizeof(ambient_bits) : sizeof(mat_ptr);

        memcpy(&mat_ptr, &ambient_bits, mat_copy);
        model->matrix_ptr = mat_ptr;
    }
}

void WorldGen_Math_0167(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    StageSkyModel *model = obj->model;
    void *raw_groups = &gStaticData_1403;
    StageLightingGroup *groups = raw_groups;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *raw_phase = &gWorkMem_0329;
    s16 *phase = raw_phase;
    StageLightingEntry *entries;
    StageLightingEntry *target_entry;
    void *override_entry;
    f32 blend;

    switch (gGameState.state_field_2B30) {
        case STAGE_LIGHT_MODE_HIDE:
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_A:
            *phase = 3;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_B:
            *phase = 3;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        default:
            break;
    }

    entries = groups[gGameState.stage_overlay_index].entries;
    target_entry = &entries[obj->light_state.cur_slot];
    model->type_id &= STAGE_MODEL_VISIBLE_MASK;
    obj->light_state.blend = (f32)((f64)obj->light_state.blend + STAGE_TIME_STEP_RATE);
    blend = obj->light_state.blend;
    if ((f64)blend >= 1.0) {
        model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
        *cur_entry = *target_entry;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
    } else {
        WorldGen_Leaf_0176(&entries[obj->light_state.prev_slot], target_entry, blend, cur_entry);
    }

    override_entry = WorldGen_ReadPtrGlobal(&gStaticData_1399);
    if (override_entry != NULL) {
        WorldGen_Leaf_0176(cur_entry, override_entry, kFloatConst_0003, blended_entry);
    } else {
        *blended_entry = *cur_entry;
    }
    WorldGen_Step_0177(blended_entry);
    model->matrix_ptr = WorldGen_ReadPtrGlobal(&gWorkMem_0410);
}

void WorldGen_Step_0168(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    StageSkyModel *model = obj->model;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *raw_phase = &gWorkMem_0329;
    s16 *phase = raw_phase;
    void *override_entry;

    switch (gWorkMem_0479) {
        case STAGE_LIGHT_MODE_HIDE:
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_A:
            *phase = 4;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        case STAGE_LIGHT_MODE_NEXT_B:
            *phase = 4;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
            model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
            return;
        default:
            break;
    }

    override_entry = WorldGen_ReadPtrGlobal(&gStaticData_1399);
    if (override_entry != NULL) {
        WorldGen_Leaf_0176(obj->light_state.cur_entry, override_entry, kFloatConst_0003, blended_entry);
    } else {
        *blended_entry = *cur_entry;
    }
    WorldGen_Step_0177(blended_entry);
    model->matrix_ptr = WorldGen_ReadPtrGlobal(&gWorkMem_0410);
}

void WorldGen_Leaf_0169(s32 unused) {
    (void)unused;
}

void WorldGen_Leaf_0170(s32 unused) {
    (void)unused;
}

void WorldGen_Step_0171(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    StageSkyModel *model = obj->model;
    void *raw_groups = &gStaticData_1403;
    const StageLightingGroup *groups = raw_groups;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *override_entry;

    if (gWorkMem_0479 != 2) {
        StageLightingEntry *selected;
        if (obj->light_state.is_static == 0) {
            s32 slot = WorldGen_Leaf_0184();
            obj->light_state.prev_slot = slot;
            obj->light_state.cur_slot = slot;
            selected = &groups[gWorkMem_0445].entries[slot];
            obj->light_state.cur_entry = selected;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        } else {
            selected = groups[gWorkMem_0445].entries;
            obj->light_state.cur_entry = selected;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        }
        model->type_id &= STAGE_MODEL_VISIBLE_MASK;
        *cur_entry = *selected;
        gWorkMem_0479 = obj->light_state.is_static;
    }

    if (obj->light_state.is_static == 0) {
        obj->light_state.prev_slot = obj->light_state.cur_slot;
        obj->light_state.cur_slot = WorldGen_Leaf_0184();
        *cur_entry = groups[gWorkMem_0445].entries[obj->light_state.prev_slot];
    }

    override_entry = WorldGen_ReadPtrGlobal(&gStaticData_1399);
    if (override_entry != NULL) {
        WorldGen_Leaf_0176(cur_entry, override_entry, kFloatConst_0003, blended_entry);
    } else {
        *blended_entry = *cur_entry;
    }
    WorldGen_Step_0179(blended_entry, obj->attributes);
    model->matrix_ptr = WorldGen_ReadPtrGlobal(&gWorkMem_0410);
    obj->attributes += 1;
}

void WorldGen_Step_0172(void *obj_ptr) {
    StageSkyObject *obj = obj_ptr;
    StageSkyModel *model = obj->model;
    void *raw_groups = &gStaticData_1403;
    const StageLightingGroup *groups = raw_groups;
    void *raw_cur = &gWorkMem_0323;
    StageLightingEntry *cur_entry = raw_cur;
    void *raw_blended = &gWorkMem_0324;
    StageLightingEntry *blended_entry = raw_blended;
    void *raw_saved = &gWorkMem_0325;
    StageLightingEntry *saved_entry = raw_saved;
    void *override_entry;

    if (gWorkMem_0479 != 3) {
        StageLightingEntry *selected;
        if (obj->light_state.is_static == 0) {
            s32 slot = WorldGen_Leaf_0184();
            obj->light_state.cur_slot = slot;
            obj->light_state.prev_slot = slot;
            selected = &groups[gWorkMem_0445].entries[slot];
            obj->light_state.cur_entry = selected;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        } else {
            selected = groups[gWorkMem_0445].entries;
            obj->light_state.cur_entry = selected;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        }
        model->type_id &= STAGE_MODEL_VISIBLE_MASK;
        *cur_entry = *selected;
        gWorkMem_0479 = obj->light_state.is_static;
    }

    override_entry = WorldGen_ReadPtrGlobal(&gStaticData_1399);
    if (override_entry != NULL) {
        WorldGen_Leaf_0176(cur_entry, override_entry, kFloatConst_0003, blended_entry);
    } else {
        *blended_entry = *cur_entry;
    }

    if (gWorkMem_0479 == 3) {
        WorldGen_Step_0177(saved_entry);
    } else {
        WorldGen_Step_0177(blended_entry);
    }
    model->matrix_ptr = WorldGen_ReadPtrGlobal(&gWorkMem_0410);
}

s32 WorldGen_Leaf_0173(void *entry_ptr, f32 blend) {
    StageSkyModel *model = WorldGen_ReadPtrGlobal(&gWorkMem_0328);

    WorldGen_WritePtrGlobal(&gStaticData_1399, entry_ptr);
    kFloatConst_0003 = blend;
    model->type_id &= STAGE_MODEL_VISIBLE_MASK;
    return 0;
}

void WorldGen_Leaf_0174(f32 blend) {
    kFloatConst_0003 = blend;
}

s32 WorldGen_Leaf_0175(void) {
    StageSkyModel *model = WorldGen_ReadPtrGlobal(&gWorkMem_0328);

    WorldGen_WritePtrGlobal(&gStaticData_1399, NULL);
    kFloatConst_0003 = 0.0f;
    model->type_id |= STAGE_MODEL_HIDDEN_FLAG;
    return 0;
}

void WorldGen_Leaf_0176(void *from_ptr, void *to_ptr, f32 blend, void *out_ptr) {
    const StageLightingEntry *from = from_ptr;
    const StageLightingEntry *to = to_ptr;
    StageLightingEntry *out = out_ptr;
    StageLightingEntry result;
    f64 inv_t = 1.0 - (f64)blend;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        u32 a = from->colors[i];
        u32 b = to->colors[i];
        u32 r = WorldGen_LerpChannel((u8)((a >> 24) & 0xFFU), (u8)((b >> 24) & 0xFFU), blend, inv_t);
        u32 g = WorldGen_LerpChannel((u8)((a >> 16) & 0xFFU), (u8)((b >> 16) & 0xFFU), blend, inv_t);
        u32 bl = WorldGen_LerpChannel((u8)((a >> 8) & 0xFFU), (u8)((b >> 8) & 0xFFU), blend, inv_t);
        result.colors[i] = (r << 24) | (g << 16) | (bl << 8) | 0xFFU;
    }

    for (i = 0; i < 2; i++) {
        u32 a = (u32)from->light_colors[i];
        u32 b = (u32)to->light_colors[i];
        u32 r = WorldGen_LerpChannel((u8)((a >> 24) & 0xFFU), (u8)((b >> 24) & 0xFFU), blend, inv_t);
        u32 g = WorldGen_LerpChannel((u8)((a >> 16) & 0xFFU), (u8)((b >> 16) & 0xFFU), blend, inv_t);
        u32 bl = WorldGen_LerpChannel((u8)((a >> 8) & 0xFFU), (u8)((b >> 8) & 0xFFU), blend, inv_t);
        u32 al = WorldGen_LerpChannel((u8)(a & 0xFFU), (u8)(b & 0xFFU), blend, inv_t);
        result.light_colors[i] = (s32)((r << 24) | (g << 16) | (bl << 8) | al);
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            result.light_angles[i][j] =
                WorldGen_LerpU16(from->light_angles[i][j], to->light_angles[i][j], blend, inv_t);
        }
    }

    if (out != NULL) {
        *out = result;
    }
}

void WorldGen_Step_0177(void *entry_ptr) {
    const StageLightingEntry *entry = entry_ptr;
    void *raw_light_colors = &gWorkMem_0322;
    s32 *light_colors = raw_light_colors;
    void *raw_sky_handles = &gWorkMem_0319;
    void **sky_handles = raw_sky_handles;
    void *raw_scales = &gStaticData_1396;
    const f32 *scales = raw_scales;
    void *fog_handle = WorldGen_ReadPtrGlobal(&gWorkMem_0042);
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        s32 light_dir;
        light_colors[i] = WorldGen_Math_0182(entry->light_angles[i][0], entry->light_angles[i][1]);
        light_dir = WorldGen_Math_0182(entry->light_angles[i][0], entry->light_angles[i][1]);
        Archive_Leaf_0072(fog_handle, i + 1, entry->light_colors[i], (u8)light_dir);
    }

    memcpy(&gGameState.state_field_007C, &entry->colors[1], sizeof(u32));
    memcpy(&gGameState.state_field_2B0C, &entry->colors[0], sizeof(u32));
    Archive_Leaf_0071(fog_handle, (s32)entry->colors[2]);

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            Archive_Leaf_0072(sky_handles[i], j + 1, WorldGen_Leaf_0181(entry->colors[0], scales[j + 1]),
                              (u8)light_colors[j]);
        }
        Archive_Leaf_0071(sky_handles[i], WorldGen_Leaf_0181(entry->colors[0], scales[0]));
    }
}

void WorldGen_Step_0178(void *entry_ptr) {
    const StageLightingEntry *entry = entry_ptr;
    void *fog_handle = WorldGen_ReadPtrGlobal(&gWorkMem_0042);
    s32 i;

    for (i = 0; i < 2; i++) {
        s32 light_dir = WorldGen_Math_0182(entry->light_angles[i][0], entry->light_angles[i][1]);
        Archive_Leaf_0072(fog_handle, i + 1, entry->light_colors[i], (u8)light_dir);
    }

    memcpy(&gGameState.state_field_007C, &entry->colors[1], sizeof(u32));
    memcpy(&gGameState.state_field_2B0C, &entry->colors[0], sizeof(u32));
    Archive_Leaf_0071(fog_handle, (s32)entry->colors[2]);
}

void WorldGen_Step_0179(void *entry_ptr, u32 frame_count) {
    const StageLightingEntry *entry = entry_ptr;
    void *raw_light_colors = &gWorkMem_0322;
    s32 *light_colors = raw_light_colors;
    void *raw_sky_handles = &gWorkMem_0319;
    void **sky_handles = raw_sky_handles;
    void *raw_scales = &gStaticData_1396;
    const f32 *scales = raw_scales;
    void *raw_divisor = &gStaticData_1397;
    const u16 *divisor_ptr = raw_divisor;
    void *raw_tint = &gStaticData_1398;
    const u32 *tint_ptr = raw_tint;
    void *fog_handle = WorldGen_ReadPtrGlobal(&gWorkMem_0042);
    u32 sky_color;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        s32 light_dir = WorldGen_Math_0182(entry->light_angles[i][0], entry->light_angles[i][1]);
        Archive_Leaf_0072(fog_handle, i + 1, entry->light_colors[i], (u8)light_dir);
    }

    if ((frame_count % *divisor_ptr) != 0U) {
        sky_color = WorldGen_Leaf_0180(entry->colors[0], *tint_ptr);
    } else {
        sky_color = entry->colors[0];
    }

    memcpy(&gGameState.state_field_2B0C, &sky_color, sizeof(u32));
    memcpy(&gGameState.state_field_007C, &entry->colors[1], sizeof(u32));
    Archive_Leaf_0071(fog_handle, (s32)entry->colors[2]);

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            Archive_Leaf_0072(sky_handles[i], j + 1, WorldGen_Leaf_0181(sky_color, scales[j + 1]),
                              (u8)light_colors[j]);
        }
        Archive_Leaf_0071(sky_handles[i], WorldGen_Leaf_0181(sky_color, scales[0]));
    }
}

u32 WorldGen_Leaf_0180(u32 color_a, u32 color_b) {
    u32 r = (color_a >> 24) & 0xFFU;
    u32 g = (color_a >> 16) & 0xFFU;
    u32 b = (color_a >> 8) & 0xFFU;
    u32 sum_r = r + ((color_b >> 24) & 0xFFU);
    u32 sum_g = g + ((color_b >> 16) & 0xFFU);
    u32 sum_b = b + ((color_b >> 8) & 0xFFU);

    if ((s32)sum_r < 0xFF) {
        r = sum_r;
    }
    if ((s32)sum_g < 0xFF) {
        g = sum_g;
    }
    if ((s32)sum_b < 0xFF) {
        b = sum_b;
    }
    return (r << 24) | (g << 16) | (b << 8) | (color_a & 0xFFU);
}

s32 WorldGen_Leaf_0181(u32 color, f32 scale) {
    s32 r = (s32)((f32)((color >> 24) & 0xFFU) * scale);
    s32 g = (s32)((f32)((color >> 16) & 0xFFU) * scale);
    s32 b = (s32)((f32)((color >> 8) & 0xFFU) * scale);

    return (s32)(((u32)r << 24) | ((u32)g << 16) | ((u32)b << 8) | 0xFFU);
}

s32 WorldGen_Math_0182(u16 angle_x, u16 angle_y) {
    f32 mtx[4][4];
    void *raw_dir = &gStaticData_1401;
    const f32 *dir = raw_dir;
    s32 r;
    s32 g;
    s32 b;

    __osSdkHelper_190(mtx, 0, (f32)angle_x, (f32)angle_y);

    r = (s32)((mtx[0][0] * dir[0]) + (mtx[0][1] * dir[1]) + (mtx[0][2] * dir[2]));
    g = (s32)((mtx[1][0] * dir[0]) + (mtx[1][1] * dir[1]) + (mtx[1][2] * dir[2]));
    b = (s32)((mtx[2][0] * dir[0]) + (mtx[2][1] * dir[1]) + (mtx[2][2] * dir[2]));

    return (s32)(((u32)r << 24) | (((u32)g & 0xFFU) << 16) | (((u32)b & 0xFFU) << 8));
}

s32 WorldGen_Step_0183(void) {
    void *raw_groups = &gStaticData_1403;
    const StageLightingGroup *groups = raw_groups;
    s32 slot = WorldGen_Leaf_0184();
    const StageLightingEntry *entry = &groups[gWorkMem_0445].entries[slot];
    s32 ret = 0;
    size_t copy_size = sizeof(ret) < sizeof(entry) ? sizeof(ret) : sizeof(entry);

    memcpy(&ret, &entry, copy_size);
    return ret;
}

s32 WorldGen_Leaf_0184(void) {
    void *raw_thresholds = &gStaticData_1393;
    const s32 *thresholds = raw_thresholds;
    s32 time_total = (gWorkMem_0433 * 60) + gWorkMem_0434;
    s32 i;

    for (i = 0; i < STAGE_LIGHTING_TIME_SLOTS; i++) {
        if (time_total < thresholds[i]) {
            return i;
        }
    }
    return 0;
}
