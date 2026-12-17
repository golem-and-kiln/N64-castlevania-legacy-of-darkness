/* Stage swinging floor, gate, and oscillating platform actor state machines. */
#include "game_api.h"
#include "stages/stage_swing_floor_core.h"

static const SwingFloorGateConfig sGateConfigs[7] = {
    { 0x0602F0B8U, SWING_GATE_AXIS_Z, 0,  0x0048, 1, 0, 0 },
    { 0x0602F0B8U, SWING_GATE_AXIS_Z, 0, -0x0048, 1, 0, 0 },
    { 0x0602F0B8U, SWING_GATE_AXIS_X, 0, -0x0048, 1, 0, 0 },
    { 0x0602F6D8U, SWING_GATE_AXIS_Z, 0, -0x0024, 1, 0, 0 },
    { 0x0602F6D8U, SWING_GATE_AXIS_X, 0,  0x0024, 1, 0, 0 },
    { 0x0602FA70U, SWING_GATE_AXIS_Y, 0,  0x005B, 1, 0, 0 },
    { 0x0602F308U, SWING_GATE_AXIS_Z, 0, -0x0048, 1, 0, 0 },
};

static const SwingFloorDoubleConfig sDoubleConfigs[4] = {
    { 0x0602E590U, 0x0602EF78U, SWING_DOUBLE_AXIS_X, 0, 0x0000 },
    { 0x0602E590U, 0x0602EF78U, SWING_DOUBLE_AXIS_Z, 0, 0x4000 },
    { 0x0602E590U, 0x0602EF78U, SWING_DOUBLE_AXIS_Z, 0, 0x0000 },
    { 0x0602E590U, 0x0602EF78U, SWING_DOUBLE_AXIS_X, 0, 0x4000 },
};

static const SwingFloorBusConfig sBusConfigs[3] = {
    { 0x0602DE20U, 0x02D8,  1 },
    { 0x0602DF50U, 0x016C, -1 },
    { 0x0602E300U, 0x016C,  1 },
};

static const Vec3f sPlatformAltPos = { -512.0f, 360.0f, 930.0f };

static u32 StageSwingFloor_ReadU32Field(const void *src) {
    u32 val = 0;

    memcpy(&val, src, sizeof(val));
    return val;
}

static s32 StageSwingFloor_ReadS32Field(const void *src) {
    s32 val = 0;

    memcpy(&val, src, sizeof(val));
    return val;
}

static void *StageSwingFloor_ReadHandleField(const void *src) {
    void *ptr = NULL;

    memcpy(&ptr, src, sizeof(ptr) < sizeof(u32) ? sizeof(ptr) : sizeof(u32));
    return ptr;
}

static void StageSwingFloor_SetupFigureModel(SwingFloorFigure *fig, u32 dlist_addr, s32 mode) {
    void *dlist_ptr = NULL;
    u32 seg_base = StageSwingFloor_ReadU32Field(&gWorkMem_0473);
    s32 seg_base_s32 = StageSwingFloor_ReadS32Field(&seg_base);

    fig->seg_base = seg_base;
    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->dlist_addr = dlist_addr;
    memcpy(&dlist_ptr, &dlist_addr, sizeof(dlist_ptr) < sizeof(dlist_addr) ? sizeof(dlist_ptr) : sizeof(dlist_addr));
    fig->model_handle = WorldGen_Step_0104(dlist_ptr, seg_base_s32, mode);
}

static void *StageSwingFloor_BuildCollision(const SwingFloorFigure *fig) {
    void *dlist_ptr = NULL;
    s32 seg_base_s32 = StageSwingFloor_ReadS32Field(&fig->seg_base);

    memcpy(&dlist_ptr, &fig->dlist_addr, sizeof(dlist_ptr) < sizeof(fig->dlist_addr) ? sizeof(dlist_ptr) : sizeof(fig->dlist_addr));
    return WorldGen_Step_0103(dlist_ptr, seg_base_s32);
}

static void StageSwingFloor_CallWorldDoor(void *node) {
    s32 bits = 0;

    memcpy(&bits, &node, sizeof(bits) < sizeof(node) ? sizeof(bits) : sizeof(node));
    WorldDoor_Leaf_0004(bits);
}

static u8 StageSwingFloor_EnterSubState(SwingFloorObject *obj) {
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_slots[depth].step++;
    return obj->state_slots[depth].state;
}

static void StageSwingFloor_SyncFigureContext(SwingFloorFigure *fig) {
    fig->render_ctx = StageSwingFloor_ReadU32Field(&gGameState.state_field_2B0C);
    fig->frame_ctx = StageSwingFloor_ReadU32Field(&gGameState.state_field_007C);
}

static void StageSwingFloor_ReleaseFigure(SwingFloorObject *obj) {
    if (obj->fig != NULL) {
        CoreObj_Step_0117(obj->fig, 0);
        obj->fig = NULL;
    }
}

void *StageSwingFloor_Leaf_0001(void *node) {
    SwingFloorObject *obj = node;
    u8 state = StageSwingFloor_EnterSubState(obj);

    switch (state) {
    case SWING_GATE_STATE_INIT:
        StageSwingFloor_Math_0002(obj);
        break;
    case SWING_GATE_STATE_UPDATE:
        StageSwingFloor_Math_0003(obj);
        break;
    default:
        break;
    }
    obj->state_depth--;
    return NULL;
}

void *StageSwingFloor_Math_0002(void *node) {
    SwingFloorObject *obj = node;
    const SwingFloorGateConfig *cfg;
    SwingFloorFigure *fig;
    s16 depth;
    cfg = &sGateConfigs[obj->spawn_info->variant_index];
    obj->data.gate.cfg = cfg;
    fig = CoreObj_Math_0131(1, StageSwingFloor_ReadHandleField(&gWorkMem_0319));
    obj->fig = fig;
    if (fig == NULL) {
        return NULL;
    }

    StageSwingFloor_SetupFigureModel(fig, cfg->dlist_addr, (cfg->mode == 1) ? 1 : 8);

    StageSwingFloor_SyncFigureContext(fig);
    WorldGen_Leaf_0036(obj, fig);

    if (obj->data.gate.cfg->mode == 1) {
        obj->flags |= 0x1000U;
        obj->col_handle = StageSwingFloor_BuildCollision(fig);
        WorldGen_Step_0123(obj);
        obj->flags |= 0x800U;
        switch (obj->data.gate.cfg->axis) {
        case SWING_GATE_AXIS_X:
            obj->hit_callback = StageSwingFloor_Step_0004;
            break;
        case SWING_GATE_AXIS_Y:
            obj->hit_callback = StageSwingFloor_Step_0005;
            break;
        case SWING_GATE_AXIS_Z:
            obj->hit_callback = StageSwingFloor_Step_0006;
            break;
        default:
            break;
        }
    }

    obj->data.gate.prev_callback = obj->callback.as_void;
    obj->callback.as_void = StageSwingFloor_Step_0007;

    if (gWorkMem_0432 & 0x10) {
        obj->data.gate.speed_scale = 0.8f;
    } else if (gWorkMem_0432 & 0x20) {
        obj->data.gate.speed_scale = 1.0f;
    } else if (gWorkMem_0432 & 0x40) {
        obj->data.gate.speed_scale = 1.4f;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);

    depth = obj->state_depth;
    obj->state_slots[depth].step++;
    switch (obj->state_slots[depth].state) {
    case SWING_GATE_STATE_INIT:
        StageSwingFloor_Math_0002(obj);
        break;
    case SWING_GATE_STATE_UPDATE:
        StageSwingFloor_Math_0003(obj);
        break;
    default:
        break;
    }
    return NULL;
}

s32 StageSwingFloor_Math_0003(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;
    const SwingFloorGateConfig *cfg;

    if (WorldGen_Step_0034(obj, obj->spawn_info->params) != 0) {
        obj->callback.as_void(obj);
        return 0;
    }

    StageSwingFloor_SyncFigureContext(fig);
    WorldGen_Leaf_0160(fig, obj->data.gate.work_buf);

    cfg = obj->data.gate.cfg;
    switch (cfg->axis) {
    case SWING_GATE_AXIS_X:
        fig->rot.x = (s16)((f32)fig->rot.x + ((f32)cfg->delta * obj->data.gate.speed_scale));
        break;
    case SWING_GATE_AXIS_Y:
        fig->rot.y = (s16)((f32)fig->rot.y + ((f32)cfg->delta * obj->data.gate.speed_scale));
        break;
    case SWING_GATE_AXIS_Z:
        fig->rot.z = (s16)((f32)fig->rot.z + ((f32)cfg->delta * obj->data.gate.speed_scale));
        break;
    default:
        break;
    }
    return 0;
}

s32 StageSwingFloor_Step_0004(void *node, void *hit_ctx) {
    SwingFloorObject *obj = node;

    WorldGen_Math_0161(obj->fig, hit_ctx, obj->data.gate.work_buf);
    return 0;
}

s32 StageSwingFloor_Step_0005(void *node, void *hit_ctx) {
    SwingFloorObject *obj = node;

    WorldGen_Math_0158(obj->fig, hit_ctx, obj->data.gate.work_buf);
    return 0;
}

s32 StageSwingFloor_Step_0006(void *node, void *hit_ctx) {
    SwingFloorObject *obj = node;

    WorldGen_Math_0162(obj->fig, hit_ctx, obj->data.gate.work_buf);
    return 0;
}

void StageSwingFloor_Step_0007(void *node) {
    SwingFloorObject *obj = node;

    if (obj->data.gate.cfg->mode == 1) {
        WorldGen_Leaf_0125(obj);
    }
    obj->flags &= 0xF7FFU;
    obj->data.gate.prev_callback(obj);
}

void *StageSwingFloor_Leaf_0008(void *node) {
    SwingFloorObject *obj = node;
    u8 state = StageSwingFloor_EnterSubState(obj);

    switch (state) {
    case SWING_DOUBLE_STATE_INIT:
        StageSwingFloor_Math_0009(obj);
        break;
    case SWING_DOUBLE_STATE_UPDATE:
        StageSwingFloor_Math_0010(obj);
        break;
    default:
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwingFloor_Math_0009(void *node) {
    SwingFloorObject *obj = node;
    const SwingFloorDoubleConfig *cfg;
    SwingFloorFigure *fig;
    SwingFloorFigure *child;

    cfg = &sDoubleConfigs[obj->spawn_info->variant_index];
    obj->data.dbl.cfg = cfg;
    fig = CoreObj_Math_0131(0x10, StageSwingFloor_ReadHandleField(&gWorkMem_0319));
    obj->fig = fig;
    if (fig == NULL) {
        return;
    }

    StageSwingFloor_SetupFigureModel(fig, cfg->primary_dlist, 8);
    fig->flags |= 0x80U;
    StageSwingFloor_SyncFigureContext(fig);
    WorldGen_Leaf_0036(obj, fig);

    child = CoreObj_Math_0132(1, fig);
    if (child == NULL) {
        StageSwingFloor_ReleaseFigure(obj);
        return;
    }

    StageSwingFloor_SetupFigureModel(child, obj->data.dbl.cfg->secondary_dlist, 1);
    child->render_ctx = StageSwingFloor_ReadU32Field(&gWorkMem_0471);
    child->frame_ctx = StageSwingFloor_ReadU32Field(&gWorkMem_0410);
    child->pos.y = (f32)((f64)child->pos.y - 630.0);

    WorldGen_Step_0123(obj);
    obj->flags |= 0x800U;
    obj->hit_callback = StageSwingFloor_Math_0012;

    if (StageSwingFloor_Leaf_0011(obj, obj->fig) == 0) {
        StageSwingFloor_ReleaseFigure(obj);
        return;
    }

    obj->data.dbl.prev_callback = obj->callback;
    obj->callback.as_s32 = StageSwingFloor_Step_0013;
    obj->data.dbl.phase_angle = (u16)obj->data.dbl.cfg->phase_offset;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

s32 StageSwingFloor_Math_0010(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;
    SwingFloorFigure *child = fig->first_child;
    SwingFloorColWork col_work;
    f32 sin_val;
    u32 *player_flags_ptr;
    SwingFloorPlayerPos *player_pos;
    u8 prev_hit;

    if (WorldGen_Step_0034(obj, obj->spawn_info->params) != 0) {
        obj->callback.as_s32(obj);
        return 0;
    }

    StageSwingFloor_SyncFigureContext(fig);
    StageSwingFloor_SyncFigureContext(child);

    col_work.world_pos = child->world_pos;
    WorldGen_Leaf_0159(&col_work, &obj->data.dbl.prev_pos);

    sin_val = (f32)sins(obj->data.dbl.phase_angle) / 32768.0f;
    obj->data.dbl.phase_angle += 0x100U;
    obj->data.dbl.swing_delta = (s16)((sin_val * sin_val * 12288.0f) - 6144.0f);

    switch (obj->data.dbl.cfg->axis) {
    case SWING_DOUBLE_AXIS_X:
        fig->rot.x = obj->data.dbl.swing_delta;
        child->rot.x = (s16)(-obj->data.dbl.swing_delta);
        break;
    case SWING_DOUBLE_AXIS_Z:
        fig->rot.z = obj->data.dbl.swing_delta;
        child->rot.x = (s16)(-obj->data.dbl.swing_delta);
        break;
    default:
        break;
    }

    CoreMath_Step_0098(fig);
    fig->flags |= 0x2000U;
    CoreMath_Step_0098(child);
    child->flags |= 0x2000U;

    player_flags_ptr = StageSwingFloor_ReadHandleField(&gGameState.state_field_2964);
    if ((obj->data.dbl.special_hit == 1) && !(obj->data.dbl.player_flags & 0x2800U) &&
        (*player_flags_ptr & 0x2800U)) {
        player_pos = StageSwingFloor_ReadHandleField(&gGameState.state_field_2968);
        player_pos->pos.x += child->world_pos.x - obj->data.dbl.prev_pos.x;
        player_pos->pos.y += child->world_pos.y - obj->data.dbl.prev_pos.y;
        player_pos->pos.z += child->world_pos.z - obj->data.dbl.prev_pos.z;
    }

    prev_hit = obj->data.dbl.hit_flag;
    obj->data.dbl.hit_flag = 0;
    obj->data.dbl.prev_special_hit = obj->data.dbl.special_hit;
    obj->data.dbl.special_hit = 0;
    obj->data.dbl.prev_hit_flag = prev_hit;
    obj->data.dbl.player_flags = (u16)(*player_flags_ptr);
    return 0;
}

s32 StageSwingFloor_Leaf_0011(void *node, void *fig_ptr) {
    SwingFloorObject *obj = node;
    SwingFloorVfx *vfx = GfxVfx_Step_0012(fig_ptr, 1, 0x800);

    if (vfx == NULL) {
        return 0;
    }

    obj->data.dbl.vfx = vfx;
    vfx->flags = (u16)((vfx->flags & 0xF9FFU) | 0x400U);
    vfx->flags = (u16)((vfx->flags & 0xFFFCU) | 0x3U);
    vfx->rot_x = -0x8000;
    vfx->rot_y = 0;
    vfx->rot_z = 0;
    vfx->scale_x = 100.0f;
    vfx->radius = 700.0f;
    vfx->offset_x = 0.0f;
    vfx->offset_y = 0.0f;
    vfx->offset_z = 50.0f;
    return 1;
}

s32 StageSwingFloor_Math_0012(void *node, void *hit_source) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *child = obj->fig->first_child;
    SwingFloorColWork col_work;

    obj->data.dbl.hit_flag = 1;
    if (hit_source == &gWorkMem_0115) {
        obj->data.dbl.special_hit = 1;
    }

    col_work.world_pos = child->world_pos;
    WorldGen_Leaf_0157(&col_work, &obj->data.dbl.prev_pos, obj);
    return 0;
}

s32 StageSwingFloor_Step_0013(void *node) {
    SwingFloorObject *obj = node;

    if (obj->data.dbl.vfx != NULL) {
        Flags_SetHighBit16(obj->data.dbl.vfx);
        obj->data.dbl.vfx = NULL;
    }
    WorldGen_Leaf_0125(obj);
    obj->data.dbl.prev_callback.as_void(obj);
    return 0;
}

void *StageSwingFloor_Leaf_0014(void *node) {
    SwingFloorObject *obj = node;
    u8 state = StageSwingFloor_EnterSubState(obj);

    switch (state) {
    case SWING_BUS_STATE_INIT:
        StageSwingFloor_Step_0015(obj);
        break;
    case SWING_BUS_STATE_UPDATE:
        StageSwingFloor_Step_0016(obj);
        break;
    default:
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwingFloor_Step_0015(void *node) {
    SwingFloorObject *obj = node;
    const SwingFloorBusConfig *cfg;
    SwingFloorFigure *fig;

    cfg = &sBusConfigs[obj->spawn_info->variant_index];
    obj->data.bus.cfg = cfg;
    fig = CoreObj_Math_0131(1, StageSwingFloor_ReadHandleField(&gWorkMem_0319));
    obj->fig = fig;
    if (fig == NULL) {
        return;
    }

    StageSwingFloor_SetupFigureModel(fig, cfg->dlist_addr, 8);
    StageSwingFloor_SyncFigureContext(fig);
    WorldGen_Leaf_0036(obj, fig);

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x259) != 0) {
        obj->data.bus.bus_active = 1;
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageSwingFloor_Step_0016(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;
    u8 state;

    if (WorldGen_Step_0034(obj, obj->spawn_info->params) != 0) {
        obj->callback.as_void(obj);
        return NULL;
    }

    StageSwingFloor_SyncFigureContext(fig);
    state = StageSwingFloor_EnterSubState(obj);

    if (obj->data.bus.bus_active == 0) {
        switch (state) {
        case SWING_BUS_SUB_WAIT:
            StageSwingFloor_Leaf_0017(obj);
            break;
        case SWING_BUS_SUB_SWING:
            StageSwingFloor_Math_0018(obj);
            break;
        case SWING_BUS_SUB_FINISH:
            StageSwingFloor_Leaf_0019(obj);
            break;
        case SWING_BUS_SUB_DONE:
            StageSwingFloor_CallWorldDoor(obj);
            break;
        default:
            break;
        }
    } else {
        switch (state) {
        case SWING_BUS_FAST_FINISH:
            StageSwingFloor_Leaf_0019(obj);
            break;
        case SWING_BUS_FAST_DONE:
            StageSwingFloor_CallWorldDoor(obj);
            break;
        default:
            break;
        }
    }

    obj->state_depth--;
    fig->rot.x = (s16)(obj->data.bus.angle_accum * obj->data.bus.cfg->step_dir);
    return NULL;
}

void StageSwingFloor_Leaf_0017(void *node) {
    SwingFloorObject *obj = node;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x259) != 0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageSwingFloor_Math_0018(void *node) {
    SwingFloorObject *obj = node;
    u32 angle_input = ((obj->data.bus.phase_counter << 15) / 180U) & 0xFFFFU;
    f32 sin_val = (f32)sins(angle_input) / 32768.0f;
    f32 limit_f = (f32)(u16)obj->data.bus.cfg->limit;
    f64 accum = (f64)obj->data.bus.angle_accum + ((f64)(sin_val * limit_f) * 1.57);
    u32 next_counter;

    if (accum < 0.0 || accum >= 4294967296.0) {
        obj->data.bus.angle_accum = 0xFFFFU;
    } else {
        obj->data.bus.angle_accum = (u16)(u32)accum;
    }

    next_counter = (obj->data.bus.phase_counter + 1U) % 180U;
    obj->data.bus.phase_counter = next_counter;
    if (next_counter == 0U) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageSwingFloor_Leaf_0019(void *node) {
    SwingFloorObject *obj = node;

    obj->data.bus.angle_accum = (u16)((u16)obj->data.bus.cfg->limit * 0xB4U);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageSwingFloor_Leaf_0020(void *node) {
    SwingFloorObject *obj = node;
    u8 state = StageSwingFloor_EnterSubState(obj);

    switch (state) {
    case SWING_PLAT_STATE_INIT:
        StageSwingFloor_Math_0021(obj);
        break;
    case SWING_PLAT_STATE_UPDATE:
        StageSwingFloor_Step_0022(obj);
        break;
    case SWING_PLAT_STATE_WAIT:
        StageSwingFloor_Leaf_0023(obj);
        break;
    case SWING_PLAT_STATE_MOVE:
        StageSwingFloor_Leaf_0024(obj);
        break;
    case SWING_PLAT_STATE_DONE:
        StageSwingFloor_CallWorldDoor(obj);
        break;
    default:
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageSwingFloor_Math_0021(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig;

    fig = CoreObj_Math_0131(1, StageSwingFloor_ReadHandleField(&gWorkMem_0319));
    obj->fig = fig;
    if (fig == NULL) {
        return;
    }

    StageSwingFloor_SetupFigureModel(fig, CVL_SEG06_OFF_036C20, 1);
    StageSwingFloor_SyncFigureContext(fig);

    obj->flags |= 0x1000U;
    obj->col_handle = StageSwingFloor_BuildCollision(fig);
    WorldGen_Step_0123(obj);

    obj->data.plat.prev_callback = obj->callback;
    obj->callback.as_s32 = StageSwingFloor_Step_0025;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x25A) != 0) {
        fig->pos = sPlatformAltPos;
        obj->data.plat.locked_flag = 1;
    } else {
        WorldGen_Leaf_0036(obj, fig);
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

void *StageSwingFloor_Step_0022(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;
    u8 state;

    if (WorldGen_Step_0034(obj, obj->spawn_info->params) != 0) {
        obj->callback.as_s32(obj);
        return NULL;
    }

    StageSwingFloor_SyncFigureContext(fig);
    if (obj->data.plat.locked_flag == 0) {
        state = StageSwingFloor_EnterSubState(obj);
        switch (state) {
        case SWING_PLAT_SUB_WAIT:
            StageSwingFloor_Leaf_0023(obj);
            break;
        case SWING_PLAT_SUB_MOVE:
            StageSwingFloor_Leaf_0024(obj);
            break;
        case SWING_PLAT_SUB_DONE:
            StageSwingFloor_CallWorldDoor(obj);
            break;
        default:
            break;
        }
        obj->state_depth--;
    }
    return NULL;
}

void StageSwingFloor_Leaf_0023(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x25A) != 0) {
        Archive_Math_0176(0x187, &fig->pos);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageSwingFloor_Leaf_0024(void *node) {
    SwingFloorObject *obj = node;
    SwingFloorFigure *fig = obj->fig;
    f32 pos_z = fig->pos.z;

    if (pos_z < 930.0f) {
        fig->pos.z = 930.0f;
        Archive_Step_0184(0x8187);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        return;
    }
    fig->pos.z = pos_z - 0.2f;
}

s32 StageSwingFloor_Step_0025(void *node) {
    SwingFloorObject *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->data.plat.prev_callback.as_void(obj);
    return 0;
}

void *StageSwingFloor_Leaf_0026(void *node) {
    SwingFloorObject *obj = node;
    u8 state = StageSwingFloor_EnterSubState(obj);

    switch (state) {
    case SWING_EXTRA_STATE_INIT:
        StageSwingFloor_Math_0027(obj);
        break;
    case SWING_EXTRA_STATE_STEP:
        StageSwingFloor_Step_0028(obj);
        break;
    case SWING_EXTRA_STATE_STAGE_2:
        StageSwingFloor_Leaf_0029(obj);
        break;
    case SWING_EXTRA_STATE_STAGE_3:
        StageSwingFloor_Leaf_0030(obj);
        break;
    case SWING_EXTRA_STATE_STAGE_4:
    case SWING_EXTRA_STATE_STAGE_6:
        StageSwingFloor_Leaf_0031(obj);
        break;
    case SWING_EXTRA_STATE_DONE_5:
    case SWING_EXTRA_STATE_DONE_7:
        StageSwingFloor_CallWorldDoor(obj);
        break;
    default:
        break;
    }
    obj->state_depth--;
    return NULL;
}
