/* Clock Tower stage core object handlers: gears, pendulums, texture scrollers, steam vents, and fog setup. */

#include "game_api.h"
#include "stages/stage_clock_tower_core.h"

static const ClockTowerGearDesc sClockTowerGearDescs[8] = {
    { 0x06022DB0U, 0, 0 },
    { 0x06022DB0U, 1, 0 },
    { 0x06022DB0U, 2, 0 },
    { 0x06022DB0U, 3, 0 },
    { 0x06022DB0U, 0, 0 },
    { 0x06022E98U, 0, 0 },
    { 0x06022E98U, 1, 0 },
    { 0x06022E98U, 2, 0 },
};

static const f32 sClockTowerScrollSpeeds[6] = {
    1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
};

static u32 sClockTowerTexScrollDesc[20] = {
    0x060228C0U, 0x060228F8U, 0x06018000U, 0x06018980U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00010405U, 0x00000000U,
    0x06024E48U, 0x06024E78U, 0x06016600U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00010506U, 0x00000000U,
};

static void StageClockTower_SyncModelFrame(StageClockTowerClockTowerModelNodeV2 *model) {
    memcpy(&model->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&model->fog_color, &gGameState.state_field_007C, sizeof(u32));
}

static StageClockTowerClockTowerModelNodeV2 *StageClockTower_InitModelNode(
    ClockTowerObject *obj,
    u32 seg_addr,
    u16 model_flags
) {
    StageClockTowerClockTowerModelNodeV2 *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);

    obj->model = model;
    if (model == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, model);
    model->asset_ptr = NULL;
    memcpy(&model->asset_ptr, &seg_addr, sizeof(seg_addr));
    model->flags |= model_flags;
    model->scene_ctx = gGameState.state_field_2B14;
    StageClockTower_SyncModelFrame(model);
    return model;
}

static void StageClockTower_SpawnSteamParticle(const Vec3f *pos, const Vec3f *scale) {
    Vec3f local_pos = *pos;
    Vec3f local_scale = *scale;
    void *sprite = UiSprite_Step_0113(0x1A, 0x1A, &local_pos, 0x20000000);

    if (sprite != NULL) {
        UiSprite_Math_0138(sprite, &local_scale, 0x2000);
    }
}

static void StageClockTower_RunStep0009(void *node) {
    (void)StageClockTower_Step_0009(node);
}

static void StageClockTower_RunStep0024(void *node) {
    (void)StageClockTower_Step_0024(node);
}

static void *StageClockTower_DispatchGear(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];
    void *result = NULL;

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STATE_INIT:
            result = StageClockTower_Step_0002(obj);
            break;
        case CLOCK_TOWER_STATE_UPDATE:
            result = StageClockTower_Leaf_0003(obj);
            break;
        case CLOCK_TOWER_STATE_CLEANUP:
            StageClockTower_Leaf_0004(obj);
            break;
        default:
            break;
    }
    return result;
}

static void *StageClockTower_DispatchPendulum(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];
    void *result = NULL;

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STATE_INIT:
            result = StageClockTower_Step_0006(obj);
            break;
        case CLOCK_TOWER_STATE_UPDATE:
            result = StageClockTower_Leaf_0007(obj);
            break;
        case CLOCK_TOWER_STATE_CLEANUP:
            StageClockTower_Leaf_0008(obj);
            break;
        default:
            break;
    }
    return result;
}

static void *StageClockTower_DispatchTexScroll(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];
    void *result = NULL;

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STATE_INIT:
            result = StageClockTower_Step_0011(obj);
            break;
        case CLOCK_TOWER_STATE_UPDATE:
            result = StageClockTower_Leaf_0012(obj);
            break;
        case CLOCK_TOWER_STATE_CLEANUP:
            StageClockTower_Leaf_0013(obj);
            break;
        default:
            break;
    }
    return result;
}

static void *StageClockTower_DispatchSteamMain(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];
    void *result = NULL;

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STATE_INIT:
            result = StageClockTower_Step_0015(obj);
            break;
        case CLOCK_TOWER_STATE_UPDATE:
            result = StageClockTower_Leaf_0016(obj);
            break;
        case CLOCK_TOWER_STATE_CLEANUP:
            StageClockTower_Leaf_0021(obj);
            break;
        default:
            break;
    }
    return result;
}

static void StageClockTower_DispatchSteamBurst(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STEAM_CHARGE:
            StageClockTower_Step_0017(obj);
            break;
        case CLOCK_TOWER_STEAM_EMIT:
            StageClockTower_Leaf_0018(obj);
            break;
        case CLOCK_TOWER_STEAM_BURST:
            StageClockTower_Leaf_0019(obj);
            break;
        case CLOCK_TOWER_STEAM_COOLDOWN:
            StageClockTower_Leaf_0020(obj);
            break;
        default:
            break;
    }
}

static void *StageClockTower_DispatchFog(ClockTowerObject *obj) {
    StageClockTowerClockTowerStateSlotV2 *slot = &obj->state_slots[obj->state_depth];
    void *result = NULL;

    slot->counter += 1;
    switch (slot->handler_idx) {
        case CLOCK_TOWER_STATE_INIT:
            result = StageClockTower_Step_0026(obj);
            break;
        case CLOCK_TOWER_STATE_UPDATE:
            result = StageClockTower_Leaf_0027(obj);
            break;
        case CLOCK_TOWER_STATE_CLEANUP:
            StageClockTower_Leaf_0031(obj);
            break;
        default:
            break;
    }
    return result;
}

void * StageClockTower_Leaf_0001(void *node) {
    ClockTowerObject *obj = node;
    void *result;

    obj->state_depth += 1;
    result = StageClockTower_DispatchGear(obj);
    obj->state_depth -= 1;
    return result;
}

void * StageClockTower_Step_0002(void *node) {
    ClockTowerObject *obj = node;
    const ClockTowerGearDesc *gear_desc;
    StageClockTowerClockTowerModelNodeV2 *model;
    u32 seg_addr;
    void *seg_ptr = NULL;
    void **entry_ptr;

    gear_desc = &sClockTowerGearDescs[obj->spawn_info->subtype_id];
    obj->work.gear.desc = gear_desc;
    seg_addr = gear_desc->asset_id | 0x40000000U;
    model = StageClockTower_InitModelNode(obj, seg_addr, 0x840U);
    if (model == NULL) {
        return NULL;
    }

    model->param_28 = gear_desc->param;
    memcpy(&seg_ptr, &seg_addr, sizeof(seg_addr));
    entry_ptr = WorldGen_Leaf_0139(seg_ptr, gGameState.state_field_2B14);
    model->render_handle = WorldGen_Step_0104(*entry_ptr, model->scene_ctx, 8);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return StageClockTower_DispatchGear(obj);
}

void * StageClockTower_Leaf_0003(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return StageClockTower_DispatchGear(obj);
    }

    StageClockTower_SyncModelFrame(model);
    return NULL;
}

void StageClockTower_Leaf_0004(void *node) {
    ClockTowerObject *obj = node;

    obj->callback(obj);
}

void * StageClockTower_Leaf_0005(void *node) {
    ClockTowerObject *obj = node;
    void *result;

    obj->state_depth += 1;
    result = StageClockTower_DispatchPendulum(obj);
    obj->state_depth -= 1;
    return result;
}

void * StageClockTower_Step_0006(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model;

    model = StageClockTower_InitModelNode(obj, CVL_SEG06_OFF_024AA0, 0x900U);
    if (model == NULL) {
        return NULL;
    }

    obj->flags_00 |= 0x1000U;
    obj->model_header = WorldGen_Step_0103(model->asset_ptr, model->scene_ctx);
    model->render_handle = WorldGen_Step_0104(model->asset_ptr, model->scene_ctx, 1);
    obj->work.pendulum.phase_angle = (u16)(CoreObj_Leaf_0102(0) * 2);

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.pendulum.saved_callback = obj->callback;
    obj->callback = StageClockTower_RunStep0009;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return StageClockTower_DispatchPendulum(obj);
}

void * StageClockTower_Leaf_0007(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerSpawnInfo *spawn_info = obj->spawn_info;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;
    u16 angle;

    if (WorldGen_Step_0034(obj, &spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return StageClockTower_DispatchPendulum(obj);
    }

    StageClockTower_SyncModelFrame(model);
    obj->work.pendulum.phase_angle = (u16)(obj->work.pendulum.phase_angle + 0x444U);
    angle = obj->work.pendulum.phase_angle;
    model->pos.y = (f32)((((f64)sins(angle) / 32768.0f) * 15.0) + (f64)spawn_info->pos.y);
    return NULL;
}

void StageClockTower_Leaf_0008(void *node) {
    ClockTowerObject *obj = node;

    obj->callback(obj);
}

s32 StageClockTower_Step_0009(void *node) {
    ClockTowerObject *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->work.pendulum.saved_callback(obj);
    return 0;
}

void * StageClockTower_Leaf_0010(void *node) {
    ClockTowerObject *obj = node;
    void *result;

    obj->state_depth += 1;
    result = StageClockTower_DispatchTexScroll(obj);
    obj->state_depth -= 1;
    return result;
}

void * StageClockTower_Step_0011(void *node) {
    ClockTowerObject *obj = node;
    ClockTowerTexScroll *scroll_state;
    StageClockTowerClockTowerModelNodeV2 *model;

    obj->work.tex.scroll_speed = &sClockTowerScrollSpeeds[obj->spawn_info->subtype_id];
    scroll_state = WorldGen_Step_0128(obj, sClockTowerTexScrollDesc, 0);
    if (scroll_state == NULL) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.tex.scroll_state = scroll_state;
    scroll_state->alpha = 0x80;
    scroll_state->color[2] = 0x99U;
    scroll_state->color[1] = 0x99U;
    scroll_state->color[0] = 0x99U;
    scroll_state->color[3] = 0U;

    model = StageClockTower_InitModelNode(obj, CVL_SEG06_OFF_0228F8, 0x900U);
    if (model == NULL) {
        return NULL;
    }

    model->render_handle = WorldGen_Step_0104(model->asset_ptr, model->scene_ctx, 8);
    model->scroll_id = WorldGen_Math_0127(scroll_state);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return StageClockTower_DispatchTexScroll(obj);
}

void * StageClockTower_Leaf_0012(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return StageClockTower_DispatchTexScroll(obj);
    }

    StageClockTower_SyncModelFrame(model);
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x1DE) == 0) {
        ClockTowerTexScroll *scroll_state = obj->work.tex.scroll_state;
        f32 step = (f32)((f64)(*obj->work.tex.scroll_speed) * 1.0);
        f32 limit = (f32)(1 << scroll_state->wrap_shift);
        s32 idx;

        for (idx = 0; idx < 2; idx++) {
            scroll_state->uv_offset[idx] += step;
            if (limit < scroll_state->uv_offset[idx]) {
                scroll_state->uv_offset[idx] -= limit;
            }
        }
        model->scroll_id = WorldGen_Math_0127(scroll_state);
    }

    return NULL;
}

void StageClockTower_Leaf_0013(void *node) {
    ClockTowerObject *obj = node;

    obj->callback(obj);
}

void * StageClockTower_Leaf_0014(void *node) {
    ClockTowerObject *obj = node;
    void *result;

    obj->state_depth += 1;
    result = StageClockTower_DispatchSteamMain(obj);
    obj->state_depth -= 1;
    return result;
}

void * StageClockTower_Step_0015(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model;

    model = StageClockTower_InitModelNode(obj, CVL_SEG06_OFF_026B58, 0x900U);
    if (model == NULL) {
        return NULL;
    }

    obj->flags_00 |= 0x1000U;
    obj->model_header = WorldGen_Step_0103(model->asset_ptr, model->scene_ctx);
    model->render_handle = WorldGen_Step_0104(model->asset_ptr, model->scene_ctx, 1);
    obj->work.vfx.delay_timer = 0;
    obj->work.vfx.vfx_group = NULL;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.vfx.saved_callback = obj->callback;
    obj->callback = StageClockTower_RunStep0024;
    if (StageClockTower_Leaf_0022(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return StageClockTower_DispatchSteamMain(obj);
}

void * StageClockTower_Leaf_0016(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return StageClockTower_DispatchSteamMain(obj);
    }

    StageClockTower_SyncModelFrame(model);
    if ((gGameState.state_field_2858 & 0x40) != 0) {
        obj->state_depth += 1;
        StageClockTower_DispatchSteamBurst(obj);
        obj->state_depth -= 1;
    }

    return NULL;
}

void StageClockTower_Step_0017(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;

    StageClockTower_Leaf_0023(obj);
    if (obj->work.vfx.vfx_group->timer <= 0) {
        obj->work.vfx.delay_timer = 0xF;
        Archive_Math_0176(0x196U, &model->pos);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageClockTower_Leaf_0018(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerSpawnInfo *spawn_info = obj->spawn_info;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;
    Vec3f pos;
    Vec3f scale;
    f64 rand_scale = 0.0001;
    f64 rx;
    f64 rz;
    f64 ry;

    obj->work.vfx.delay_timer -= 1;
    if (obj->work.vfx.delay_timer <= 0) {
        model->type_id |= CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return;
    }

    rx = (f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale;
    rz = (f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale;
    if (spawn_info->facing_flag == 0) {
        pos.x = (f32)((rx * -30.0) + (f64)spawn_info->pos.x);
        pos.z = (f32)((rz * -20.0) + 5.0 + (f64)spawn_info->pos.z);
    } else {
        pos.x = (f32)((rx * 30.0) + (f64)spawn_info->pos.x);
        pos.z = (f32)(((rz * 20.0) - 5.0) + (f64)spawn_info->pos.z);
    }

    ry = (f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * rand_scale;
    pos.y = (f32)((ry * 50.0) + 33.3333333333 + (f64)spawn_info->pos.y);
    scale.x = 3.0f;
    scale.y = 3.0f;
    scale.z = 3.0f;
    StageClockTower_SpawnSteamParticle(&pos, &scale);
}

void StageClockTower_Leaf_0019(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerSpawnInfo *spawn_info = obj->spawn_info;
    Vec3f pos;
    Vec3f scale;

    if (spawn_info->facing_flag == 0) {
        pos.x = (f32)((f64)spawn_info->pos.x + -15.0);
        pos.z = (f32)((f64)spawn_info->pos.z + -5.0);
    } else {
        pos.x = (f32)((f64)spawn_info->pos.x + 15.0);
        pos.z = (f32)((f64)spawn_info->pos.z + 5.0);
    }

    pos.y = (f32)((f64)spawn_info->pos.y + 50.0);
    scale.x = 9.0f;
    scale.y = 9.0f;
    scale.z = 9.0f;
    StageClockTower_SpawnSteamParticle(&pos, &scale);
    obj->work.vfx.delay_timer = 0x3C;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void StageClockTower_Leaf_0020(void *node) {
    ClockTowerObject *obj = node;

    obj->work.vfx.delay_timer -= 1;
    if (obj->work.vfx.delay_timer <= 0) {
        obj->callback(obj);
    }
}

void StageClockTower_Leaf_0021(void *node) {
    ClockTowerObject *obj = node;

    obj->callback(obj);
}

s32 StageClockTower_Leaf_0022(void *node) {
    ClockTowerObject *obj = node;
    StageClockTowerClockTowerModelNodeV2 *model = obj->model;
    ClockTowerVfxGroup *vfx_group;
    ClockTowerVfxPart *part;
    s32 idx;

    vfx_group = GfxVfx_Step_0008(model);
    if (vfx_group == NULL) {
        return 0;
    }

    obj->work.vfx.vfx_group = vfx_group;
    vfx_group->flags_0A = (u16)((vfx_group->flags_0A & 0xF9FFU) & 0xFFFCU);
    vfx_group->flags_0A |= 3U;
    vfx_group->state_04 = 1;

    for (idx = 0; idx < 3; idx++) {
        part = GfxVfx_Step_0010(model, 1);
        if (part == NULL) {
            return 0;
        }
        GfxVfx_Leaf_0014(vfx_group, part, 2);
        part->pos.y = 0.0f;
        part->pos.z = -26.0f;
        part->param_24 = 65.0f;
        part->param_28 = 900.0f;
        part->pos.x = (f32)(((f64)(-idx) * 100.0) - 48.0);
    }

    vfx_group->timer = 0x7D0;
    return 1;
}

void StageClockTower_Leaf_0023(void *node) {
    ClockTowerObject *obj = node;
    ClockTowerVfxGroup *vfx_group = obj->work.vfx.vfx_group;

    if (vfx_group->active_4C != 0) {
        GfxVfx_Step_0051(vfx_group);
        vfx_group->timer = (s16)(vfx_group->timer - vfx_group->step_4A);
    }
}

s32 StageClockTower_Step_0024(void *node) {
    ClockTowerObject *obj = node;

    if (obj->work.vfx.vfx_group != NULL) {
        Flags_SetHighBit16(obj->work.vfx.vfx_group);
    }

    WorldGen_Leaf_0125(obj);
    obj->work.vfx.saved_callback(obj);
    return 0;
}

void * StageClockTower_Leaf_0025(void *node) {
    ClockTowerObject *obj = node;
    void *result;

    obj->state_depth += 1;
    result = StageClockTower_DispatchFog(obj);
    obj->state_depth -= 1;
    return result;
}

void * StageClockTower_Step_0026(void *node) {
    ClockTowerObject *obj = node;

    obj->work.fog.fog_active = 0;
    gWorkMem_0479 = 3U;
    WorldGen_Leaf_0187(0x303835FF);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return StageClockTower_DispatchFog(obj);
}
