/* Rose Garden stage background models, ambient roses, petal particles, room watch, and sky time-of-day controller. */

#include "game_api.h"
#include "stages/stage_rose_garden_core.h"

static const Vec3s sRosePositions[5] = {
    { -585, 67, 69 },
    { -586, 67, 68 },
    { -586, 67, 70 },
    { -584, 67, 70 },
    { -584, 68, 68 },
};

static const u16 sWatchRoomIds[5] = {
    0,
    1,
    2,
    4,
    5,
};

static void dispatch_main_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_MAIN_STATE_INIT:
            StageRoseGarden_Step_0002(obj);
            break;
        case ROSE_MAIN_STATE_UPDATE:
            StageRoseGarden_Leaf_0003(obj);
            break;
    }
}

static void dispatch_rose_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_OBJ_STATE_INIT:
            StageRoseGarden_Math_0005(obj);
            break;
        case ROSE_OBJ_STATE_BLOOM:
            StageRoseGarden_Step_0006(obj);
            break;
        case ROSE_OBJ_STATE_WITHER:
            StageRoseGarden_Step_0007(obj);
            break;
        case ROSE_OBJ_STATE_CLEANUP:
            StageRoseGarden_Leaf_0008(obj);
            break;
    }
}

static void dispatch_cover_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_COVER_STATE_INIT:
            StageRoseGarden_Step_0014(obj);
            break;
        case ROSE_COVER_STATE_UPDATE:
            StageRoseGarden_Leaf_0015(obj);
            break;
    }
}

static void dispatch_watch_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_WATCH_STATE_INIT:
            StageRoseGarden_Step_0017(obj);
            break;
        case ROSE_WATCH_STATE_UPDATE:
            StageRoseGarden_Step_0018(obj);
            break;
    }
}

static void dispatch_sky_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_SKY_STATE_SELECT:
            StageRoseGarden_Step_0020(obj);
            break;
        case ROSE_SKY_STATE_PHASE:
            StageRoseGarden_Leaf_0021(obj);
            break;
    }
}

static void dispatch_sky_phase(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_SKY_PHASE_DAY:
            StageRoseGarden_Leaf_0022(obj);
            break;
        case ROSE_SKY_PHASE_EVENING:
            StageRoseGarden_Leaf_0023(obj);
            break;
        case ROSE_SKY_PHASE_NIGHT:
            StageRoseGarden_Leaf_0024(obj);
            break;
        case ROSE_SKY_PHASE_DAWN:
            StageRoseGarden_Leaf_0025(obj);
            break;
    }
}

static void dispatch_watcher_state(RoseGardenObj *obj, u8 state_id) {
    switch (state_id) {
        case ROSE_WATCHER_SUB_0:
            StageRoseGarden_Math_0027(obj);
            break;
        case ROSE_WATCHER_SUB_1:
            StageRoseGarden_Leaf_0028(obj);
            break;
        case ROSE_WATCHER_SUB_2:
            StageRoseGarden_Leaf_0033(obj);
            break;
        case ROSE_WATCHER_SUB_3:
            StageRoseGarden_Leaf_0029(obj);
            break;
        case ROSE_WATCHER_SUB_4:
            StageRoseGarden_Leaf_0030(obj);
            break;
        case ROSE_WATCHER_SUB_5:
            StageRoseGarden_Leaf_0031(obj);
            break;
        case ROSE_WATCHER_SUB_6:
            StageRoseGarden_Leaf_0032(obj);
            break;
    }
}

static void spawn_rose_petal_sprite(f32 y_offset, RoseCallbackFn update_cb) {
    u16 tick;
    Vec3f pos;
    Vec3f scale;
    void *sprite;
    RoseSpriteWork *work;
    void *cb_ptr;

    memcpy(&tick, &gWorkMem_0421, sizeof(tick));
    if ((tick % 4) != 0) {
        return;
    }

    pos.x = (f32)sRosePositions[0].x;
    pos.y = (f32)sRosePositions[0].y + y_offset;
    pos.z = (f32)sRosePositions[0].z;

    sprite = UiSprite_Step_0113(0x12, 0x12, &pos, 0x20800000);
    if (sprite == NULL) {
        return;
    }

    scale.x = 0.5f;
    scale.y = 0.5f;
    scale.z = 0.5f;
    UiSprite_Math_0138(sprite, &scale, 0x2000);
    UiSprite_Step_0144(sprite, -1, 0x800);

    work = UiSprite_Step_0162(sprite);
    if (work == NULL) {
        return;
    }

    work->yaw = (u16)(CoreObj_Leaf_0102(0x2000) + 0x2000);
    work->pitch = (u16)(CoreObj_Leaf_0102(0) & 0x2FFF);
    work->timer = 0;

    cb_ptr = NULL;
    memcpy(&cb_ptr, &update_cb, sizeof(cb_ptr) < sizeof(update_cb) ? sizeof(cb_ptr) : sizeof(update_cb));
    UiSprite_Step_0152(sprite, cb_ptr);
}

void *StageRoseGarden_Leaf_0001(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_main_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void *StageRoseGarden_Step_0002(void *arg) {
    RoseGardenObj *obj = arg;
    RoseInstanceData *inst_data = obj->inst_data;
    RoseFigure *fig = CoreObj_Math_0131(0x2001, gWorkMem_0319[0]);
    RoseStateSlot *slot;
    void *model_ptr;
    void **resolved;
    s32 load_ctx;
    s16 mode;

    obj->fig = fig;
    if (fig == NULL) {
        obj->destroy(obj);
        return NULL;
    }

    fig->flags |= 0x800;
    fig->flags |= 0x100;
    fig->env_param = gGameState.state_field_2B14;
    if (inst_data->variant != 0) {
        fig->model_addr = CVL_SEG06_OFF_020738 | 0x40000000U;
    } else {
        fig->model_addr = CVL_SEG06_OFF_020598 | 0x40000000U;
    }
    memcpy(&fig->lighting, &gGameState.state_field_2B0C, sizeof(fig->lighting));
    memcpy(&fig->fog, &gGameState.state_field_007C, sizeof(fig->fog));
    WorldGen_Leaf_0036(obj, fig);

    model_ptr = NULL;
    memcpy(&model_ptr, &fig->model_addr, sizeof(fig->model_addr) < sizeof(model_ptr) ? sizeof(fig->model_addr) : sizeof(model_ptr));
    load_ctx = 0;
    memcpy(&load_ctx, &gWorkMem_0473, sizeof(load_ctx));
    resolved = WorldGen_Leaf_0139(model_ptr, load_ctx);
    fig->col_handle = WorldGen_Step_0104(*resolved, fig->env_param, 8);

    memcpy(&mode, &gWorkMem_0435, sizeof(mode));
    if (mode == 2) {
        fig->anim_mode = 0;
        fig->anim_variant = 0;
    } else {
        fig->anim_mode = 0;
        fig->anim_variant = 1;
    }

    if (obj->inst_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->sub_step++;
    dispatch_main_state(obj, slot->state_id);
    return NULL;
}

void StageRoseGarden_Leaf_0003(void *arg) {
    RoseGardenObj *obj = arg;
    RoseFigure *fig = obj->fig;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy(obj);
        return;
    }
    memcpy(&fig->lighting, &gGameState.state_field_2B0C, sizeof(fig->lighting));
    memcpy(&fig->fog, &gGameState.state_field_007C, sizeof(fig->fog));
}

void *StageRoseGarden_Leaf_0004(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_rose_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void *StageRoseGarden_Math_0005(void *arg) {
    RoseGardenObj *obj = arg;
    RoseFigure *fig = NULL;
    RoseTrigger *trig;
    RoseStateSlot *slot;
    s32 idx;
    u8 alpha;

    if (gGameState.char_overlay_index != 2) {
        if (obj->inst_data != NULL) {
            WorldGen_Leaf_0039(obj);
        }
        obj->destroy(obj);
        return NULL;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x78) != 0) {
        if (obj->inst_data != NULL) {
            WorldGen_Leaf_0039(obj);
        }
        obj->destroy(obj);
        return NULL;
    }

    obj->state.rose.flags = 0;
    if (gGameState.state_field_2860 >= 6 && gGameState.state_field_2860 < 9) {
        alpha = 0xFF;
        obj->state.rose.flags = 0x1000;
    } else {
        alpha = 0;
    }

    for (idx = 0; idx < 5; idx++) {
        fig = CoreObj_Math_0131(0x210, gWorkMem_0319[0]);
        obj->state.rose.figs[idx] = fig;
        if (fig == NULL) {
            obj->destroy(obj);
            return NULL;
        }

        fig->flags |= 0x800;
        fig->flags |= 0x100;
        fig->flags |= 0x40;
        fig->model_addr = CVL_SEG06_OFF_0211B8;
        fig->env_param = gGameState.state_field_2B14;
        memcpy(&fig->lighting, &gGameState.state_field_2B0C, sizeof(fig->lighting));
        fig->lighting.a = alpha;
        memcpy(&fig->fog, &gGameState.state_field_007C, sizeof(fig->fog));
        fig->pos.x = (f32)sRosePositions[idx].x;
        fig->pos.y = (f32)sRosePositions[idx].y;
        fig->pos.z = (f32)sRosePositions[idx].z;
        fig->rot.z = 0;
        fig->rot.y = fig->rot.z;
        fig->rot.x = fig->rot.z;
    }

    trig = CoreObj_Step_0067(obj, 0, 0x20, 0xA);
    if (trig == NULL) {
        obj->destroy(obj);
        return NULL;
    }
    trig->pos.x = fig->pos.x;
    trig->pos.y = 60.0f;
    trig->kind = 0x2018;
    trig->flags = 0;
    trig->radius_x = 0xA;
    trig->radius_z = 0xA;
    trig->pos.z = fig->pos.z;

    if (obj->inst_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->sub_step++;
    dispatch_rose_state(obj, slot->state_id);
    return NULL;
}

void StageRoseGarden_Step_0006(void *arg) {
    RoseGardenObj *obj = arg;
    s32 time_minutes;
    s32 idx;
    RoseFigure *fig;
    RoseGardenObj *child;

    /* Original binary leaves the second pointer uninitialized on stack; WorldGen_Step_0034 does not dereference it. */
    if (WorldGen_Step_0034(obj, NULL) != 0) {
        obj->destroy(obj);
        return;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x78) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }

    time_minutes = ((gGameState.state_field_2860 * 0x3C) + gGameState.state_field_2862) & 0xFFFF;
    if (time_minutes >= 0x168 && time_minutes < 0x217) {
        for (idx = 0; idx < 5; idx++) {
            fig = obj->state.rose.figs[idx];
            if (fig == NULL) {
                break;
            }
            if (fig->lighting.a < 0xFE) {
                fig->lighting.a += 2;
                fig->vis_flags &= 0x7FFF;
                obj->state.rose.flags = (u16)(((obj->state.rose.flags | 1) & ~4) | 0x1000);
            } else {
                fig->lighting.a = 0xFF;
                fig->vis_flags &= 0x7FFF;
                obj->state.rose.flags = (u16)(obj->state.rose.flags & ~1 & ~4);
            }
        }
    } else {
        for (idx = 0; idx < 5; idx++) {
            fig = obj->state.rose.figs[idx];
            if (fig == NULL) {
                break;
            }
            if (fig->lighting.a >= 2) {
                fig->lighting.a -= 2;
                fig->vis_flags &= 0x7FFF;
                obj->state.rose.flags = (u16)(((obj->state.rose.flags & ~1) | 4) & ~0x1000);
            } else {
                fig->lighting.a = 0;
                fig->vis_flags |= 0x8000;
                obj->state.rose.flags = (u16)(obj->state.rose.flags & ~1 & ~4);
            }
        }
    }

    if (obj->state.rose.flags & 1) {
        StageRoseGarden_Leaf_0009(obj);
    } else if (obj->state.rose.flags & 4) {
        StageRoseGarden_Leaf_0011(obj);
    }

    if (!(obj->state.rose.flags & 0x2000) && (obj->state.rose.flags & 0x1000)) {
        child = ObjectNode_CreateChild(obj, 0x2018);
        if (child == NULL) {
            obj->destroy(obj);
            return;
        }
        child->inst_data = obj->spawn_data;
        obj->state.rose.flags |= 0x2000;
    }

    if ((obj->state.rose.flags & 0x2000) && !(obj->state.rose.flags & 0x1000)) {
        child = obj->child_obj;
        if (child != NULL) {
            child->destroy(child);
            obj->state.rose.flags &= 0xEFFF;
            obj->state.rose.flags &= 0xDFFF;
        }
    }
}

void StageRoseGarden_Step_0007(void *arg) {
    RoseGardenObj *obj = arg;
    s32 idx;
    RoseFigure *fig;

    if (WorldGen_Step_0034(obj, NULL) != 0) {
        obj->destroy(obj);
        return;
    }

    for (idx = 0; idx < 5; idx++) {
        fig = obj->state.rose.figs[idx];
        if (fig == NULL) {
            break;
        }
        if (fig->lighting.a >= 4) {
            fig->lighting.a -= 4;
        } else {
            obj->state.rose.flags |= 8;
        }
    }

    if (!(obj->state.rose.flags & 8)) {
        StageRoseGarden_Leaf_0011(obj);
        return;
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageRoseGarden_Leaf_0008(void *arg) {
    RoseGardenObj *obj = arg;
    s32 idx;

    if (WorldGen_Step_0034(obj, NULL) != 0) {
        obj->destroy(obj);
        return;
    }

    if (obj->child_obj == NULL) {
        for (idx = 0; idx < 5; idx++) {
            if (obj->state.rose.figs[idx] != NULL) {
                CoreObj_Step_0117(obj->state.rose.figs[idx], 0);
            }
        }
        obj->destroy(obj);
    }
}

void StageRoseGarden_Leaf_0009(void *arg) {
    if (arg == NULL) {
        /* owner object unused */
    }
    spawn_rose_petal_sprite(30.0f, StageRoseGarden_Leaf_0010);
}

void StageRoseGarden_Leaf_0010(void *arg) {
    RoseSpriteWork *work;
    Vec3f vel;

    if (arg == NULL) {
        return;
    }
    work = UiSprite_Step_0162(arg);
    if (work == NULL) {
        return;
    }

    vel.x = 0.0f;
    vel.y = -0.25f;
    vel.z = 0.0f;
    UiSprite_Math_0136(arg, &vel, 0x4000);
    work->timer++;
    if ((f64)work->timer > 60.0) {
        UiSprite_Step_0153(arg);
    }
}

void StageRoseGarden_Leaf_0011(void *arg) {
    if (arg == NULL) {
        /* owner object unused */
    }
    spawn_rose_petal_sprite(0.0f, StageRoseGarden_Leaf_0012);
}

void StageRoseGarden_Leaf_0012(void *arg) {
    RoseSpriteWork *work;
    Vec3f vel;
    s16 sin_yaw;

    if (arg == NULL) {
        return;
    }
    work = UiSprite_Step_0162(arg);
    if (work == NULL) {
        return;
    }

    sin_yaw = sins(work->yaw);
    vel.x = (f32)(((f64)((f32)sins(work->pitch) / 32768.0f)) * (0.4 * (f64)((f32)sin_yaw / 32768.0f)));
    vel.y = (f32)((f64)((f32)coss(work->yaw) / 32768.0f) * 0.4);
    sin_yaw = sins(work->yaw);
    vel.z = (f32)(((f64)((f32)coss(work->pitch) / 32768.0f)) * (0.4 * (f64)((f32)sin_yaw / 32768.0f)));

    UiSprite_Math_0136(arg, &vel, 0x4000);
    work->timer++;
    if ((f64)work->timer > 30.0) {
        UiSprite_Step_0153(arg);
    }
}

void *StageRoseGarden_Leaf_0013(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_cover_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void StageRoseGarden_Step_0014(void *arg) {
    RoseGardenObj *obj = arg;
    RoseFigure *fig = CoreObj_Math_0131(0x2001, gWorkMem_0319[0]);
    void *model_ptr;

    obj->fig = fig;
    if (fig == NULL) {
        obj->destroy(obj);
        return;
    }

    fig->flags |= 0x800;
    fig->model_addr = CVL_SEG06_OFF_01FF00;
    fig->env_param = (s32)gWorkMem_0473;
    WorldGen_Leaf_0036(obj, fig);
    memcpy(&fig->lighting, &gWorkMem_0410, sizeof(fig->lighting));

    model_ptr = NULL;
    memcpy(&model_ptr, &fig->model_addr, sizeof(fig->model_addr) < sizeof(model_ptr) ? sizeof(fig->model_addr) : sizeof(model_ptr));
    fig->col_handle = WorldGen_Step_0104(model_ptr, fig->env_param, 8);

    if (obj->inst_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageRoseGarden_Leaf_0015(void *arg) {
    RoseGardenObj *obj = arg;
    RoseFigure *fig = obj->fig;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy(obj);
        return;
    }
    memcpy(&fig->lighting, &gWorkMem_0410, sizeof(fig->lighting));
}

void *StageRoseGarden_Leaf_0016(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_watch_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void *StageRoseGarden_Step_0017(void *arg) {
    RoseGardenObj *obj = arg;
    RoseStateSlot *slot;
    s32 idx;

    for (idx = 0; idx < 5; idx++) {
        obj->state.watch.rooms[idx] = WorldGen_Step_0030(sWatchRoomIds[idx]);
        if (obj->state.watch.rooms[idx] == NULL) {
            obj->destroy(obj);
            return NULL;
        }
    }

    obj->state.watch.handle = WorldGen_Step_0137(0x1CE, 0);
    if (obj->state.watch.handle == NULL) {
        obj->destroy(obj);
        return NULL;
    }

    if (obj->inst_data != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    slot = &obj->state_stack[obj->state_depth];
    slot->sub_step++;
    dispatch_watch_state(obj, slot->state_id);
    return NULL;
}

void StageRoseGarden_Step_0018(void *arg) {
    RoseGardenObj *obj = arg;
    s32 idx;

    for (idx = 0; idx < 5; idx++) {
        if (WorldGen_Leaf_0028(obj->state.watch.rooms[idx]) != 0) {
            WorldMech_Leaf_0110(obj->state.watch.handle);
            return;
        }
        WorldMech_Leaf_0111(obj->state.watch.handle);
    }
}

void *StageRoseGarden_Leaf_0019(void *arg) {
    RoseGardenObj *obj = arg;
    s32 day_bit = ((gGameState.state_field_285C * 7) + gGameState.state_field_285E + 1) & 1;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot;

    obj->state.time_score = ((day_bit * 0x278D00) +
                             (gGameState.state_field_2860 * 0x1A5E0) +
                             (gGameState.state_field_2862 * 0x708) +
                             (gGameState.state_field_2864 * 0x1E)) / 100;
    slot = &obj->state_stack[depth];
    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_sky_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

s32 StageRoseGarden_Step_0020(void *arg) {
    RoseGardenObj *obj = arg;
    s32 time_score;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    time_score = obj->state.time_score;
    if (time_score < 0x14BE) {
        gWorkMem_0480 = 2;
    } else if (time_score < 0x4B96) {
        gWorkMem_0480 = 0;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
    } else if (time_score < 0x79FE) {
        gWorkMem_0480 = 1;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
    } else if (time_score < 0xB0D6) {
        gWorkMem_0480 = 0;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 3);
    } else {
        gWorkMem_0480 = 2;
    }
    return WorldGen_Leaf_0039(obj);
}

void *StageRoseGarden_Leaf_0021(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_sky_phase(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}

void StageRoseGarden_Leaf_0022(void *arg) {
    RoseGardenObj *obj = arg;

    if (obj->state.time_score < 0xB0D6 && obj->state.time_score >= 0x14BF) {
        gWorkMem_0480 = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0023(void *arg) {
    RoseGardenObj *obj = arg;

    if (obj->state.time_score >= 0x4B97) {
        gWorkMem_0480 = 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0024(void *arg) {
    RoseGardenObj *obj = arg;

    if (obj->state.time_score >= 0x79FF) {
        gWorkMem_0480 = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRoseGarden_Leaf_0025(void *arg) {
    RoseGardenObj *obj = arg;

    if (obj->state.time_score >= 0xB0D7) {
        gWorkMem_0480 = 2;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    }
}

void *StageRoseGarden_Leaf_0026(void *arg) {
    RoseGardenObj *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    RoseStateSlot *slot = &obj->state_stack[depth];

    obj->state_depth = depth;
    slot->sub_step++;
    dispatch_watcher_state(obj, slot->state_id);
    obj->state_depth--;
    return NULL;
}
