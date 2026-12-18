/* Bridge span statue placement and sliding hatch door actors for Stage 13. */

#include "game_api.h"
#include "stages/stage_bridge_span.h"

#define BRIDGE_HATCH_KIND_ID      0x212
#define BRIDGE_HATCH_DOOR_COUNT   3
#define BRIDGE_MINIZO_TIMER_LIMIT 0x12C
#define BRIDGE_DOOR_MSG_NONE      0x80U
#define BRIDGE_TEX_BANK_NONE      0xFFU
#define BRIDGE_TEX_DYNAMIC_FLAG   0x40000000U
#define BRIDGE_HATCH_LIFT_STEP    0.0666666701f
#define BRIDGE_HATCH_LIFT_MAX     2.0f
#define BRIDGE_HATCH_SLIDE_STEP   0.400000006f
#define BRIDGE_HATCH_SLIDE_MAX    13.0f

static const Vec3f sMinizoPositions[9] = {
    { -99.0f,  226.0f, -286.0f },
    { -108.0f, 226.0f, -310.8999938964844f },
    { -127.0999984741211f, 226.0f, -295.0f },
    { -123.80000305175781f, 226.0f, -310.79998779296875f },
    { -90.0f,  226.0f, -313.0f },
    { -108.0f, 226.0f, -266.29998779296875f },
    { -76.0999984741211f, 226.0f, -295.0f },
    { -83.30000305175781f, 226.0f, -270.29998779296875f },
    { -134.89999389648438f, 226.0f, -268.1000061035156f },
};

static const StageBridgeZoneBox sHatchTriggerZones[2] = {
    { { -284.0f, 174.5f, -310.0f }, { -261.0f, 212.0f, -287.0f } },
    { { -351.0f, 135.5f, -244.0f }, { -327.0f, 173.0f, -222.0f } },
};

static void StageBridge_CopyModelColorsFromGameState(StageBridgeSpanModel *model) {
    void *gs_raw = &gGameState;
    const StageBridgeGameStateView *gs_view = gs_raw;

    model->color_18 = gs_view->color_2B0C;
    model->color_24 = gs_view->color_7C;
}

static void StageBridge_DispatchMainState(StageBridgeMinizoActor *actor, u8 state) {
    switch (state) {
        case BRIDGE_MINIZO_STATE_INIT:
            StageBridgeSpan_Math_0002(actor);
            break;
        case BRIDGE_MINIZO_STATE_UPDATE:
            StageBridgeSpan_Leaf_0003(actor);
            break;
        default:
            break;
    }
}

static void StageBridge_RunDoorSubStep(StageBridgeHatchActor *actor, s32 is_closing) {
    StageBridgeHatchWork *work = actor->work;
    StageBridgeSpanSpawnData *spawn = actor->spawn_data;
    StageBridgeSpanModel *model = actor->model;
    StageBridgeStateSlot *slot;

    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;

    if (!is_closing) {
        switch (slot->state) {
            case BRIDGE_DOOR_STEP_0:
                StageBridgeSpan_Leaf_0011(actor);
                break;
            case BRIDGE_DOOR_STEP_1:
                StageBridgeSpan_Math_0017(actor);
                break;
            case BRIDGE_DOOR_STEP_2:
                WorldDoor_Step_0085(actor);
                break;
            case BRIDGE_DOOR_STEP_3:
                StageBridgeSpan_Leaf_0012(actor);
                break;
            case BRIDGE_DOOR_STEP_4:
                StageBridgeSpan_Leaf_0013(actor);
                break;
            case BRIDGE_DOOR_STEP_5:
                WorldDoor_Leaf_0094(actor);
                break;
            default:
                break;
        }
    } else {
        switch (slot->state) {
            case BRIDGE_DOOR_STEP_0:
                WorldDoor_Step_0087(actor);
                break;
            case BRIDGE_DOOR_STEP_1:
                StageBridgeSpan_Leaf_0015(actor);
                break;
            case BRIDGE_DOOR_STEP_2:
                StageBridgeSpan_Leaf_0014(actor);
                break;
            case BRIDGE_DOOR_STEP_3:
                WorldDoor_Step_0089(actor);
                break;
            case BRIDGE_DOOR_STEP_4:
                StageBridgeSpan_Math_0018(actor);
                break;
            case BRIDGE_DOOR_STEP_5:
                WorldDoor_Leaf_0094(actor);
                break;
            default:
                break;
        }
    }

    actor->state_depth--;
    model->pos.x = spawn->pos.x + ((f32)work->slide_dir * work->slide_dist);
    model->pos.y = spawn->pos.y + (-1.0f * work->hatch_lift);
}

static void StageBridge_TriggerDoorMessage(StageBridgeHatchActor *actor, s32 use_exit_handler) {
    const StageBridgeHatchConfig *config = actor->work->config;
    StageBridgeSpanModel *player_model = NULL;
    u8 msg_id;

    memcpy(&player_model, &gWorkMem_0460,
           sizeof(gWorkMem_0460) < sizeof(player_model) ? sizeof(gWorkMem_0460) : sizeof(player_model));

    if (player_model->pos.y < actor->model->pos.y) {
        msg_id = config->msg_above;
    } else {
        msg_id = config->msg_below;
    }

    if (msg_id != BRIDGE_DOOR_MSG_NONE) {
        void *msg_handle = WorldGen_Step_0030((s32)msg_id);
        if (msg_handle != NULL) {
            if (use_exit_handler) {
                WorldGen_Leaf_0027(msg_handle);
            } else {
                WorldGen_Leaf_0026(msg_handle);
            }
        }
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void *StageBridgeSpan_Leaf_0001(void *node) {
    StageBridgeMinizoActor *actor = node;
    StageBridgeStateSlot *slot;

    actor->state_depth++;
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    StageBridge_DispatchMainState(actor, slot->state);
    actor->state_depth--;
    return NULL;
}

void *StageBridgeSpan_Math_0002(void *node) {
    StageBridgeMinizoActor *actor = node;
    StageBridgeSpanSpawnData *spawn = actor->spawn_data;
    void *table_raw = &gStageOvlData_017;
    const StageBridgeMinizoConfig *configs = table_raw;
    StageBridgeSpanModel *model;
    StageBridgeStateSlot *slot;

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    actor->model = model;
    if (model == NULL) {
        actor->callback(actor);
        return NULL;
    }

    actor->config = &configs[spawn->variant];
    model->scene_ctx = gGameState.state_field_2B14;
    model->flags |= 0x100U;
    model->flags |= 0x800U;
    model->dlist_id = actor->config->dlist_id;
    StageBridge_CopyModelColorsFromGameState(model);

    WorldGen_Leaf_0036(actor, model);
    actor->pos_index = 0;
    actor->active_flags = actor->config->init_flags;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, BRIDGE_MINIZO_TIMER_LIMIT) != 0) {
        model->pos = sMinizoPositions[actor->config->default_pos];
        model->rot.y = 0;
        actor->active_flags |= 1U;
    }

    if (actor->spawn_data != NULL) {
        WorldGen_Leaf_0039(actor);
    }

    CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 1);
    slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    StageBridge_DispatchMainState(actor, slot->state);
    return NULL;
}

void *StageBridgeSpan_Leaf_0003(void *node) {
    StageBridgeMinizoActor *actor = node;
    StageBridgeSpanModel *model = actor->model;
    StageBridgeSpanSpawnData *spawn = actor->spawn_data;
    u8 next_index;

    if (WorldGen_Step_0034(actor, &model->pos) != 0) {
        actor->callback(actor);
        return NULL;
    }

    StageBridge_CopyModelColorsFromGameState(model);

    if ((actor->active_flags & 1U) == 0) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, BRIDGE_MINIZO_TIMER_LIMIT) != 0) {
            model->pos = sMinizoPositions[actor->config->default_pos];
            model->rot.y = 0;
            actor->active_flags |= 1U;
        }

        next_index = actor->target_pos_index;
        if (next_index != actor->pos_index) {
            actor->pos_index = next_index;
            if (next_index != 0) {
                model->pos = sMinizoPositions[next_index - 1];
                model->rot.z = 0;
                model->rot.y = 0;
                model->rot.x = 0;
            } else {
                model->pos = spawn->pos;
                model->rot.x = 0;
                model->rot.y = (s16)spawn->rot_y;
                model->rot.z = 0;
            }
        }
    }

    return NULL;
}

void StageBridgeSpan_Step_0004(s32 index, u16 state) {
    StageBridgeHatchActor *actor = WorldGen_Step_0137(BRIDGE_HATCH_KIND_ID, index & 0xFFFF);

    if (actor != NULL) {
        actor->door_state = state;
    }
}

void StageBridgeSpan_Step_0005(void) {
    s32 index = 0;

    while (index < BRIDGE_HATCH_DOOR_COUNT) {
        StageBridgeHatchActor *actor = WorldGen_Step_0137(BRIDGE_HATCH_KIND_ID, index);

        if (actor == NULL) {
            break;
        }
        actor->door_state = 0;
        index = (index + 1) & 0xFFFF;
    }
}

s32 StageBridgeSpan_Step_0006(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;
    const StageBridgeHatchConfig *config;
    StageBridgeSpanModel *model;
    u32 resolved_id;
    void *id_ptr = NULL;

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    actor->model = model;
    if (model == NULL) {
        return 0;
    }

    model->scene_ctx = gWorkMem_0473;
    config = work->config;

    if ((config->tex_bank != BRIDGE_TEX_BANK_NONE) && (config->dlist_id != 0)) {
        u32 tagged_id = config->dlist_id | BRIDGE_TEX_DYNAMIC_FLAG;
        void *tagged_ptr = NULL;
        const u32 *resolved_ptr;

        model->dlist_id = tagged_id;
        model->anim_a = config->tex_bank;
        model->anim_b = config->tex_idx;
        memcpy(&tagged_ptr, &tagged_id,
               sizeof(tagged_id) < sizeof(tagged_ptr) ? sizeof(tagged_id) : sizeof(tagged_ptr));
        resolved_ptr = WorldGen_Leaf_0139(tagged_ptr, model->scene_ctx);
        resolved_id = *resolved_ptr;
    } else {
        resolved_id = config->dlist_id;
        model->dlist_id = resolved_id;
    }

    model->flags |= 0x800U;
    model->flags |= 0x100U;

    memcpy(&id_ptr, &resolved_id,
           sizeof(resolved_id) < sizeof(id_ptr) ? sizeof(resolved_id) : sizeof(id_ptr));
    model->col_handle = WorldGen_Step_0104(id_ptr, model->scene_ctx, 1);
    model->color_18 = gWorkMem_0471;
    model->color_24 = gWorkMem_0410;

    WorldGen_Leaf_0036(actor, model);
    actor->flags |= 0x1000U;
    actor->col_ctx = WorldGen_Step_0103(id_ptr, model->scene_ctx);
    actor->flags |= 0x800U;
    actor->col_callback = StageBridgeSpan_Step_0007;

    if (WorldGen_Step_0123(actor) == 0) {
        work->coll_active = 1;
        work->saved_callback = actor->callback;
        actor->callback = WorldDoor_Step_0015;
    }

    WorldGen_Leaf_0159(model, &work->trigger);
    return 1;
}

s32 StageBridgeSpan_Step_0007(void *node, void *param) {
    StageBridgeHatchActor *actor = node;

    WorldGen_Leaf_0157(actor->model, param, &actor->work->trigger);
    return 0;
}

void StageBridgeSpan_Step_0008(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;
    StageBridgeSpanModel *model = actor->model;
    StageBridgeSpanSpawnData *spawn = actor->spawn_data;
    StageBridgeZoneBox zone_box = sHatchTriggerZones[spawn->variant];
    u8 in_bounds;

    in_bounds = (StageBridgeSpan_Leaf_0016(&zone_box) != 0.0f) ? 1 : 0;
    if (work->trigger.active != in_bounds) {
        if (in_bounds != 0) {
            WorldDoor_Leaf_0100(actor);
        } else {
            WorldDoor_Leaf_0101(actor);
        }
    }

    work->trigger.active = in_bounds;
    WorldGen_Leaf_0159(model, &work->trigger);

    if ((work->state != 0) && (work->state != work->prev_state)) {
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 0);
    }

    switch (work->state) {
        case BRIDGE_HATCH_MODE_OPEN:
            StageBridgeSpan_Leaf_0009(actor);
            break;
        case BRIDGE_HATCH_MODE_CLOSE:
            StageBridgeSpan_Leaf_0010(actor);
            break;
        default:
            break;
    }

    work->prev_state = work->state;
}

void *StageBridgeSpan_Leaf_0009(void *node) {
    StageBridge_RunDoorSubStep(node, 0);
    return NULL;
}

void *StageBridgeSpan_Leaf_0010(void *node) {
    StageBridge_RunDoorSubStep(node, 1);
    return NULL;
}

s32 StageBridgeSpan_Leaf_0011(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;

    switch (work->config->dir_kind) {
        case BRIDGE_DOOR_DIR_KIND_POS:
            work->slide_dir = 1;
            break;
        case BRIDGE_DOOR_DIR_KIND_NEG:
            work->slide_dir = -1;
            break;
        default:
            break;
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    return 0;
}

void StageBridgeSpan_Leaf_0012(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;

    work->hatch_lift += BRIDGE_HATCH_LIFT_STEP;
    if (work->hatch_lift >= BRIDGE_HATCH_LIFT_MAX) {
        work->hatch_lift = BRIDGE_HATCH_LIFT_MAX;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageBridgeSpan_Leaf_0013(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;

    work->slide_dist += BRIDGE_HATCH_SLIDE_STEP;
    if (work->slide_dist >= BRIDGE_HATCH_SLIDE_MAX) {
        work->slide_dist = BRIDGE_HATCH_SLIDE_MAX;
        work->slide_done = 1;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageBridgeSpan_Leaf_0014(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;

    work->hatch_lift -= BRIDGE_HATCH_LIFT_STEP;
    if (work->hatch_lift <= 0.0f) {
        work->hatch_lift = 0.0f;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageBridgeSpan_Leaf_0015(void *node) {
    StageBridgeHatchActor *actor = node;
    StageBridgeHatchWork *work = actor->work;

    work->slide_dist -= BRIDGE_HATCH_SLIDE_STEP;
    if (work->slide_dist <= 0.0f) {
        work->slide_dist = 0.0f;
        work->slide_done = 2;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

f32 StageBridgeSpan_Leaf_0016(void *node) {
    const StageBridgeZoneBox *zone = node;
    StageBridgeSpanModel *player_model = NULL;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;

    memcpy(&player_model, &gWorkMem_0460,
           sizeof(gWorkMem_0460) < sizeof(player_model) ? sizeof(gWorkMem_0460) : sizeof(player_model));

    pos_x = player_model->pos.x;
    if (pos_x < zone->min.x) {
        return 0.0f;
    }
    pos_y = player_model->pos.y;
    if (pos_y < zone->min.y) {
        return 0.0f;
    }
    pos_z = player_model->pos.z;
    if (pos_z < zone->min.z) {
        return 0.0f;
    }
    if (zone->max.x < pos_x) {
        return 0.0f;
    }
    if (zone->max.y < pos_y) {
        return 0.0f;
    }
    if (zone->max.z < pos_z) {
        return 0.0f;
    }

    return 1.0f;
}

void StageBridgeSpan_Math_0017(void *node) {
    StageBridge_TriggerDoorMessage(node, 0);
}

void StageBridgeSpan_Math_0018(void *node) {
    StageBridge_TriggerDoorMessage(node, 1);
}
