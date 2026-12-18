/* Rotating gear shaft stage objects, model/collision setup, and updates. */

#include "game_api.h"
#include "stages/stage_gear_shaft.h"
#include <string.h>

static const GearShaftConfig sGearShaftConfigs[8] = {
    { 0x06014F28U, GEAR_AXIS_Z, 0,  72, 1, { 0, 0, 0 } },
    { 0x06014F28U, GEAR_AXIS_Z, 0, -72, 1, { 0, 0, 0 } },
    { 0x06015548U, GEAR_AXIS_Z, 0,  36, 1, { 0, 0, 0 } },
    { 0x06015548U, GEAR_AXIS_Z, 0, -36, 1, { 0, 0, 0 } },
    { 0x06015798U, GEAR_AXIS_Y, 0, -91, 1, { 0, 0, 0 } },
    { 0x060161D8U, GEAR_AXIS_Y, 0, -91, 1, { 0, 0, 0 } },
    { 0x06015178U, GEAR_AXIS_Z, 0,  72, 1, { 0, 0, 0 } },
    { 0x06016948U, GEAR_AXIS_Y, 0, -91, 1, { 0, 0, 0 } },
};

static void StageGearShaft_SyncFigureColors(GearShaftFigure *fig) {
    fig->color_18[0] = gGameState.state_field_2B0C;
    fig->color_18[1] = gGameState.state_field_2B0D;
    fig->color_18[2] = gGameState.state_field_2B0E;
    fig->color_18[3] = gGameState.pad_gs_2B0F[0];

    fig->color_24[0] = gGameState.state_field_007C;
    fig->color_24[1] = gGameState.state_field_007D;
    fig->color_24[2] = gGameState.state_field_007E;
    fig->color_24[3] = gGameState.state_field_007F;
}

static void StageGearShaft_DispatchState(GearShaftObj *obj) {
    GearShaftStateSlot *slot = &obj->state_stack[obj->state_depth];

    slot->step++;
    switch (slot->handler_id) {
    case GEAR_STATE_INIT:
        StageGearShaft_Math_0002(obj);
        break;
    case GEAR_STATE_UPDATE:
        StageGearShaft_Math_0003(obj);
        break;
    }
}

void * StageGearShaft_Leaf_0001(void *node) {
    GearShaftObj *obj = node;

    obj->state_depth++;
    StageGearShaft_DispatchState(obj);
    obj->state_depth--;
    return NULL;
}

void * StageGearShaft_Math_0002(void *node) {
    GearShaftObj *obj = node;
    const GearShaftConfig *config;
    GearShaftFigure *fig;
    void *dlist_ptr = NULL;
    s32 asset_bank = 0;
    u32 diff_flags = 0;

    config = &sGearShaftConfigs[obj->spawn_info->variant_id];
    obj->config = config;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&asset_bank, &gWorkMem_0473,
           sizeof(gWorkMem_0473) < sizeof(asset_bank) ? sizeof(gWorkMem_0473) : sizeof(asset_bank));
    fig->asset_bank = asset_bank;
    fig->flags |= GEAR_FIG_FLAG_B;
    fig->flags |= GEAR_FIG_FLAG_A;

    memcpy(&dlist_ptr, &config->dlist_offset,
           sizeof(config->dlist_offset) < sizeof(dlist_ptr) ? sizeof(config->dlist_offset) : sizeof(dlist_ptr));
    fig->dlist = dlist_ptr;

    if (config->has_collision == 1) {
        fig->model_data = WorldGen_Step_0104(fig->dlist, fig->asset_bank, 1);
    } else {
        fig->model_data = WorldGen_Step_0104(fig->dlist, fig->asset_bank, 8);
    }

    StageGearShaft_SyncFigureColors(fig);

    WorldGen_Leaf_0036(obj, fig);

    if (obj->config->has_collision == 1) {
        obj->flags |= GEAR_FLAG_HAS_COL;
        obj->collision_data = WorldGen_Step_0103(fig->dlist, fig->asset_bank);
        WorldGen_Step_0123(obj);
        obj->flags |= GEAR_FLAG_HAS_MODEL;
        switch (obj->config->axis_mode) {
        case GEAR_AXIS_Y:
            obj->collision_cb = StageGearShaft_Step_0004;
            break;
        case GEAR_AXIS_Z:
            obj->collision_cb = StageGearShaft_Step_0005;
            break;
        }
    }

    obj->saved_callback = obj->callback;
    obj->callback = StageGearShaft_Step_0006;

    memcpy(&diff_flags, &gWorkMem_0432,
           sizeof(gWorkMem_0432) < sizeof(diff_flags) ? sizeof(gWorkMem_0432) : sizeof(diff_flags));
    if (diff_flags & GEAR_DIFF_EASY_BIT) {
        obj->speed_scale = 0.8f;
    } else if (diff_flags & GEAR_DIFF_NORM_BIT) {
        obj->speed_scale = 1.0f;
    } else if (diff_flags & GEAR_DIFF_HARD_BIT) {
        obj->speed_scale = 1.4f;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    StageGearShaft_DispatchState(obj);
    return NULL;
}

s32 StageGearShaft_Math_0003(void *node) {
    GearShaftObj *obj = node;
    GearShaftSpawnInfo *spawn_info = obj->spawn_info;
    GearShaftFigure *fig = obj->figure;
    const GearShaftConfig *config;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return 0;
    }

    StageGearShaft_SyncFigureColors(fig);

    WorldGen_Leaf_0160(fig, obj->col_transform);

    config = obj->config;
    switch (config->axis_mode) {
    case GEAR_AXIS_Y:
        fig->rot.y = (s16)(s32)((f32)spawn_info->base_angle +
                                ((f32)config->rot_speed * obj->speed_scale *
                                 (f32)gGameState.state_field_2918));
        break;
    case GEAR_AXIS_Z:
        fig->rot.z = (s16)(s32)((f32)config->rot_speed * obj->speed_scale *
                                (f32)gGameState.state_field_2918);
        break;
    }

    obj->hit_flag = 0;
    return 0;
}

s32 StageGearShaft_Step_0004(void *node, void *col_arg) {
    GearShaftObj *obj = node;

    obj->hit_flag = 1;
    WorldGen_Math_0158(obj->figure, col_arg, obj->col_transform);
    return 0;
}

s32 StageGearShaft_Step_0005(void *node, void *col_arg) {
    GearShaftObj *obj = node;

    obj->hit_flag = 1;
    WorldGen_Math_0162(obj->figure, col_arg, obj->col_transform);
    return 0;
}

void StageGearShaft_Step_0006(void *node) {
    GearShaftObj *obj = node;

    if (obj->config->has_collision == 1) {
        WorldGen_Leaf_0125(obj);
    }
    obj->flags &= (u16)(~GEAR_FLAG_HAS_MODEL);
    obj->saved_callback(obj);
}
