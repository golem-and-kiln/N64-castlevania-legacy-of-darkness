/* Castle Keep stage interactive objects: static props, bobbing fixtures,
 * scrolling surfaces, rotating gears, conveyor belts, and floating platforms. */

#include "game_api.h"
#include "stages/stage_castle_keep_core.h"

#define KEEP_PROP_DL_OFFSET          0x060121A0U
#define KEEP_SEG_FLAG_BIT            0x40000000U
#define KEEP_MODEL_FLAG_PROP         0x0840U
#define KEEP_MODEL_FLAG_DYNAMIC      0x0900U
#define KEEP_ACTOR_FLAG_COLLISION    0x1000U
#define KEEP_ACTOR_FLAG_CONVEYOR     0x0800U
#define KEEP_ACTOR_FLAG_PROXIMITY    0x0800U
#define KEEP_DIFFICULTY_EASY         0x0010U
#define KEEP_DIFFICULTY_HARD         0x0040U
#define KEEP_PLAYER_FLAG_AIRBORNE    0x2000U
#define KEEP_PLATFORM_CHILD_KIND     0x2183
#define KEEP_RAND_SCALE_MAX          10000
#define KEEP_ANGLE_MASK              0xFFFFU
#define KEEP_BOB_PHASE_STEP          0x0444U
#define KEEP_GEAR_ANGLE_STEP         (-0x0111)

#define KEEP_STATE_INIT              0
#define KEEP_STATE_UPDATE            1
#define KEEP_STATE_DESTROY           2
#define KEEP_SUBSTATE_PRIMARY        0
#define KEEP_SUBSTATE_SECONDARY      1
#define KEEP_CONVEYOR_VARIANT_5      5
#define KEEP_CONVEYOR_VARIANT_7      7
#define KEEP_CONVEYOR_VARIANT_9      9

static const StageKeepPropDesc sKeepPropDescs[] = {
    { KEEP_PROP_DL_OFFSET, 0, 0 },
    { KEEP_PROP_DL_OFFSET, 1, 0 },
    { KEEP_PROP_DL_OFFSET, 2, 0 },
};

static const f32 sKeepWaterScrollSpeeds[] = {
    1.0f, 1.0f, 1.0f, 1.0f,
    -1.0f, -1.0f, -1.0f, -1.0f,
};

static const s16 sKeepGearDirections[] = {
    1, 1, 1, -1, -1, -1, -1, 0,
};

static const f32 sKeepConveyorSpeeds[] = {
    2.0f / 3.0f,
    1.0f / 3.0f,
    2.0f / 3.0f,
    5.0f / 6.0f,
    0.4f,
    2.0f / 3.0f,
    1.0f,
    1.0f / 3.0f,
    1.0f,
    5.0f / 3.0f,
};

static const StageKeepPlatformDesc sKeepPlatformDescs[] = {
    { 1, 0,   0.0f,   0,  90, 240, 0 },
    { 0, 0,  -3.0f, 120, 105, 240, 0 },
    { 1, 0,   0.0f, 180, 105, 240, 0 },
    { 0, 0,  -3.0f,   0,  90, 180, 0 },
    { 1, 0,   2.0f,  60, 105, 240, 0 },
    { 1, 0,   0.0f, 180,  90, 270, 0 },
    { 0, 0,  -1.0f,   0,  90, 240, 0 },
    { 0, 0,  -5.0f, 150, 105, 240, 0 },
    { 0, 0,  -2.0f,  60,  90, 240, 0 },
    { 0, 0,   0.0f,   0, 105, 270, 0 },
    { 0, 0,  -4.0f, 180, 120, 270, 0 },
    { 1, 0,   0.0f,  60, 165, 210, 0 },
    { 1, 0, -10.0f,   0, 210, 240, 0 },
    { 1, 0,   0.0f,  30, 255, 270, 0 },
    { 0, 0,   0.0f,   0, 120, 180, 0 },
};

static StageKeepTexDesc sKeepWaterTexDesc = {
    {
        0x06011EC0U, CVL_SEG06_OFF_011EF0, 0x0600A200U, 0x0600CE20U,
        0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
        0x00010405U, 0x00000000U,
    },
};

static StageKeepTexDesc sKeepConveyorTexDesc = {
    {
        0x060133E8U, CVL_SEG06_OFF_013418, 0x06003000U, 0x0600CB20U,
        0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U,
        0x00011506U, 0x00000000U,
    },
};

static void StageCastleKeep_SyncModelColors(StageKeepModel *model) {
    model->fog_color.r = gGameState.state_field_2B0C;
    model->fog_color.g = gGameState.state_field_2B0D;
    model->fog_color.b = gGameState.state_field_2B0E;
    model->fog_color.a = gGameState.pad_gs_2B0F[0];
    model->env_color.r = gGameState.state_field_007C;
    model->env_color.g = gGameState.state_field_007D;
    model->env_color.b = gGameState.state_field_007E;
    model->env_color.a = gGameState.state_field_007F;
}

static void *StageCastleKeep_U32ToHandle(u32 value) {
    void *handle = NULL;
    memcpy(&handle, &value, sizeof(value) < sizeof(handle) ? sizeof(value) : sizeof(handle));
    return handle;
}

static void *StageCastleKeep_S32ToHandle(s32 value) {
    void *handle = NULL;
    memcpy(&handle, &value, sizeof(value) < sizeof(handle) ? sizeof(value) : sizeof(handle));
    return handle;
}

static void StageCastleKeep_DispatchPropState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Step_0002(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0003(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0004(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchBobPropState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Step_0006(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0007(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0008(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchWaterState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Step_0011(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0012(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0013(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchGearState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Step_0015(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0016(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0017(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchConveyorState(StageKeepConveyorActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Math_0019(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0020(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0021(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchPlatformState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_STATE_INIT:
        StageCastleKeep_Math_0025(actor);
        break;
    case KEEP_STATE_UPDATE:
        StageCastleKeep_Leaf_0026(actor);
        break;
    case KEEP_STATE_DESTROY:
        StageCastleKeep_Leaf_0029(actor);
        break;
    default:
        break;
    }
}

static void StageCastleKeep_DispatchPlatformSubState(StageKeepActor *actor, u8 func_index) {
    switch (func_index) {
    case KEEP_SUBSTATE_PRIMARY:
        StageCastleKeep_Math_0027(actor);
        break;
    case KEEP_SUBSTATE_SECONDARY:
        StageCastleKeep_Math_0028(actor);
        break;
    default:
        break;
    }
}

static f64 StageCastleKeep_RandUnit(void) {
    u32 sample = (u32)CoreObj_Leaf_0102(KEEP_RAND_SCALE_MAX);
    return (f64)(f32)sample * 0.0001;
}

static s16 StageCastleKeep_RandBobTimer(void) {
    return (s16)((StageCastleKeep_RandUnit() * 120.0) + 30.0);
}

static f64 StageCastleKeep_RandBobSpeed(void) {
    return (StageCastleKeep_RandUnit() * (7.0 / 30.0)) + (1.0 / 30.0);
}

void *StageCastleKeep_Leaf_0001(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchPropState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Step_0002(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *model;
    u32 dl_addr;
    void *resolved_raw;
    const u32 *resolved_dl;
    StageKeepStateSlot *slot;

    actor->work.prop.desc = &sKeepPropDescs[spawn->variant_index];
    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->segment_table = gGameState.state_field_2B14;
    model->flags |= KEEP_MODEL_FLAG_PROP;
    dl_addr = actor->work.prop.desc->dl_offset | KEEP_SEG_FLAG_BIT;
    model->dl_offset = dl_addr;
    StageCastleKeep_SyncModelColors(model);
    model->variant_param = actor->work.prop.desc->variant_param;

    resolved_raw = WorldGen_Leaf_0139(
        StageCastleKeep_U32ToHandle(dl_addr),
        gGameState.state_field_2B14
    );
    resolved_dl = resolved_raw;
    model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(*resolved_dl),
        model->segment_table,
        8
    );

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchPropState(actor, slot->func_index);
    return NULL;
}

void *StageCastleKeep_Leaf_0003(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepModel *model = actor->model;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepStateSlot *slot;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->tick_count = (u8)(slot->tick_count + 1);
        StageCastleKeep_DispatchPropState(actor, slot->func_index);
        return NULL;
    }

    StageCastleKeep_SyncModelColors(model);
    return NULL;
}

void StageCastleKeep_Leaf_0004(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;

    actor->destroy_fn(actor);
}

void *StageCastleKeep_Leaf_0005(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchBobPropState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Step_0006(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepModel *model;
    StageKeepStateSlot *slot;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dl_offset = CVL_SEG06_OFF_0121B0;
    model->flags |= KEEP_MODEL_FLAG_DYNAMIC;
    model->segment_table = gGameState.state_field_2B14;
    StageCastleKeep_SyncModelColors(model);
    model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(CVL_SEG06_OFF_0121B0),
        gGameState.state_field_2B14,
        8
    );

    actor->work.bob_prop.phase_angle = (u16)(CoreObj_Leaf_0102(0) * 2);
    actor->work.bob_prop.saved_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageCastleKeep_Leaf_0009;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchBobPropState(actor, slot->func_index);
    return NULL;
}

void *StageCastleKeep_Leaf_0007(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *model = actor->model;
    StageKeepStateSlot *slot;
    u16 phase;
    f32 sin_norm;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->tick_count = (u8)(slot->tick_count + 1);
        StageCastleKeep_DispatchBobPropState(actor, slot->func_index);
        return NULL;
    }

    StageCastleKeep_SyncModelColors(model);
    phase = (u16)(actor->work.bob_prop.phase_angle + KEEP_BOB_PHASE_STEP);
    actor->work.bob_prop.phase_angle = phase;
    sin_norm = (f32)sins(phase & KEEP_ANGLE_MASK) / 32768.0f;
    model->pos.y = (f32)(((f64)sin_norm * 30.0) + (f64)spawn->pos.y);
    return NULL;
}

void StageCastleKeep_Leaf_0008(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;

    actor->destroy_fn(actor);
}

void StageCastleKeep_Leaf_0009(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;

    actor->work.bob_prop.saved_destroy_fn(actor);
}

void *StageCastleKeep_Leaf_0010(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchWaterState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Step_0011(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepTexScroll *tex_scroll;
    StageKeepModel *model;
    StageKeepStateSlot *slot;

    actor->work.water.scroll_speed_ptr = &sKeepWaterScrollSpeeds[spawn->variant_index];
    tex_scroll = WorldGen_Step_0128(actor, &sKeepWaterTexDesc, 0);
    if (tex_scroll == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    actor->work.water.tex_scroll = tex_scroll;
    tex_scroll->alpha_level = 0x80;
    tex_scroll->color_b = 0x99;
    tex_scroll->color_g = 0x99;
    tex_scroll->color_r = 0x99;
    tex_scroll->color_a = 0;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dl_offset = CVL_SEG06_OFF_011EF0;
    model->flags |= KEEP_MODEL_FLAG_DYNAMIC;
    model->segment_table = gGameState.state_field_2B14;
    StageCastleKeep_SyncModelColors(model);
    model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(CVL_SEG06_OFF_011EF0),
        gGameState.state_field_2B14,
        8
    );
    model->tex_scroll_dl = WorldGen_Math_0127(tex_scroll);

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchWaterState(actor, slot->func_index);
    return NULL;
}

void *StageCastleKeep_Leaf_0012(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *model = actor->model;
    StageKeepTexScroll *tex_scroll;
    StageKeepStateSlot *slot;
    f32 wrap_limit;
    f32 delta;
    int channel;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->tick_count = (u8)(slot->tick_count + 1);
        StageCastleKeep_DispatchWaterState(actor, slot->func_index);
        return NULL;
    }

    StageCastleKeep_SyncModelColors(model);
    tex_scroll = actor->work.water.tex_scroll;
    wrap_limit = (f32)(1 << tex_scroll->wrap_shift);
    delta = (f32)((f64)(*actor->work.water.scroll_speed_ptr) * 1.0);
    for (channel = 0; channel < 2; channel++) {
        tex_scroll->uv_offsets[channel] += delta;
        if (tex_scroll->uv_offsets[channel] > wrap_limit) {
            tex_scroll->uv_offsets[channel] -= wrap_limit;
        }
    }

    model->tex_scroll_dl = WorldGen_Math_0127(tex_scroll);
    return NULL;
}

void StageCastleKeep_Leaf_0013(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;

    actor->destroy_fn(actor);
}

void *StageCastleKeep_Leaf_0014(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchGearState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Step_0015(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *root_model;
    StageKeepModel *child_model;
    StageKeepStateSlot *slot;

    actor->work.gear.direction_ptr = &sKeepGearDirections[spawn->variant_index];
    root_model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = root_model;
    if (root_model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, root_model);
    root_model->dl_offset = 0;
    root_model->segment_table = (s32)gWorkMem_0473;
    root_model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(CVL_SEG06_OFF_011FA0),
        (s32)gWorkMem_0473,
        8
    );

    child_model = CoreObj_Math_0132(0x10, root_model);
    if (child_model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    child_model->dl_offset = CVL_SEG06_OFF_011FA0;
    child_model->flags |= KEEP_MODEL_FLAG_DYNAMIC;
    child_model->segment_table = gGameState.state_field_2B14;
    StageCastleKeep_SyncModelColors(child_model);

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchGearState(actor, slot->func_index);
    return NULL;
}

void *StageCastleKeep_Leaf_0016(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *root_model = actor->model;
    StageKeepModel *child_model;
    StageKeepStateSlot *slot;
    u16 next_angle;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->tick_count = (u8)(slot->tick_count + 1);
        StageCastleKeep_DispatchGearState(actor, slot->func_index);
        return NULL;
    }

    child_model = root_model->child;
    StageCastleKeep_SyncModelColors(child_model);
    next_angle = (u16)(actor->work.gear.angle + (*actor->work.gear.direction_ptr * KEEP_GEAR_ANGLE_STEP));
    actor->work.gear.angle = next_angle;
    child_model->rot_z = (s16)next_angle;
    return NULL;
}

void StageCastleKeep_Leaf_0017(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;

    actor->destroy_fn(actor);
}

void *StageCastleKeep_Leaf_0018(void *actor_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchConveyorState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Math_0019(void *actor_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepTexScroll *tex_scroll;
    StageKeepModel *model;
    StageKeepStateSlot *slot;

    actor->base_speed_ptr = &sKeepConveyorSpeeds[spawn->variant_index];
    tex_scroll = WorldGen_Step_0128(actor, &sKeepConveyorTexDesc, 0);
    if (tex_scroll == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    actor->tex_scroll = tex_scroll;
    tex_scroll->alpha_level = 0x80;
    tex_scroll->color_b = 0x99;
    tex_scroll->color_g = 0x99;
    tex_scroll->color_r = 0x99;
    tex_scroll->color_a = 0;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dl_offset = CVL_SEG06_OFF_013418;
    model->flags |= KEEP_MODEL_FLAG_DYNAMIC;
    model->segment_table = gGameState.state_field_2B14;
    StageCastleKeep_SyncModelColors(model);

    actor->flags |= KEEP_ACTOR_FLAG_COLLISION;
    actor->collision_data = WorldGen_Step_0103(
        StageCastleKeep_U32ToHandle(model->dl_offset),
        model->segment_table
    );
    model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(model->dl_offset),
        model->segment_table,
        1
    );
    actor->flags |= KEEP_ACTOR_FLAG_CONVEYOR;
    actor->ride_callback = StageCastleKeep_Leaf_0022;
    model->tex_scroll_dl = WorldGen_Math_0127(tex_scroll);

    if (WorldGen_Step_0123(actor) != 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    actor->player_riding = 0;
    actor->prev_player_riding = 0;
    actor->scroll_speed = *actor->base_speed_ptr;

    if ((gWorkMem_0432 & KEEP_DIFFICULTY_EASY) != 0) {
        actor->scroll_speed = (f32)((f64)actor->scroll_speed * 0.5);
    }
    if ((gWorkMem_0432 & KEEP_DIFFICULTY_HARD) != 0) {
        switch (spawn->variant_index) {
        case KEEP_CONVEYOR_VARIANT_5:
            actor->scroll_speed = 1.0f;
            break;
        case KEEP_CONVEYOR_VARIANT_7:
            actor->scroll_speed = 2.0f / 3.0f;
            break;
        case KEEP_CONVEYOR_VARIANT_9:
            actor->scroll_speed = -1.0f;
            break;
        default:
            break;
        }
    }

    actor->saved_destroy_fn = actor->destroy_fn;
    actor->destroy_fn = StageCastleKeep_Step_0023;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchConveyorState(actor, slot->func_index);
    return NULL;
}

s32 StageCastleKeep_Leaf_0020(void *actor_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;
    StageKeepModel *model = actor->model;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepTexScroll *tex_scroll;
    f32 wrap_limit;
    s16 riding_now;
    int channel;

    StageCastleKeep_SyncModelColors(model);

    if (((gGameState.state_field_2858 & KEEP_DIFFICULTY_HARD) != 0) && (spawn->variant_index == 9)) {
        void *player_raw = gGameState.state_field_2960;
        StageKeepModel *player_model = player_raw;

        if (((f64)player_model->pos.x < -120.0) && ((f64)player_model->pos.y > 480.0)) {
            actor->scroll_speed = 3.0f;
        } else {
            actor->scroll_speed = -1.0f;
        }
    }

    tex_scroll = actor->tex_scroll;
    wrap_limit = (f32)(1 << tex_scroll->wrap_shift);
    for (channel = 0; channel < 2; channel++) {
        f32 offset = tex_scroll->uv_offsets[channel] + actor->scroll_speed;
        tex_scroll->uv_offsets[channel] = offset;
        if ((f64)offset < 0.0) {
            tex_scroll->uv_offsets[channel] = offset + wrap_limit;
        } else if (offset > wrap_limit) {
            tex_scroll->uv_offsets[channel] = offset - wrap_limit;
        }
    }

    model->tex_scroll_dl = WorldGen_Math_0127(tex_scroll);

    riding_now = actor->player_riding;
    if ((riding_now == 0) && (actor->prev_player_riding == 1)) {
        StageKeepPlayerStatus *player_status = StageCastleKeep_S32ToHandle(gGameState.state_field_2964);
        if ((player_status->flags & KEEP_PLAYER_FLAG_AIRBORNE) != 0) {
            StageKeepPlayerMotion *player_motion = StageCastleKeep_S32ToHandle(gGameState.state_field_2968);
            f32 speed = actor->scroll_speed;
            u16 yaw = (u16)(spawn->yaw_angle & KEEP_ANGLE_MASK);

            player_motion->vel_x += (-((f32)coss(yaw) / 32768.0f)) * speed;
            player_motion->vel_z += ((f32)sins(yaw) / 32768.0f) * speed;
            riding_now = actor->player_riding;
        }
    }

    actor->prev_player_riding = riding_now;
    actor->player_riding = 0;
    return 0;
}

void StageCastleKeep_Leaf_0021(void *actor_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;

    actor->destroy_fn(actor);
}

s32 StageCastleKeep_Leaf_0022(void *actor_ptr, void *rider_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;
    StageKeepModel *rider = rider_ptr;
    void *player_ref = &gWorkMem_0115;
    f32 speed = actor->scroll_speed;
    u16 yaw;

    if (rider_ptr == player_ref) {
        actor->player_riding = 1;
    }

    yaw = (u16)(actor->spawn_data->yaw_angle & KEEP_ANGLE_MASK);
    rider->pos.x += (-((f32)coss(yaw) / 32768.0f)) * speed;
    rider->pos.z += ((f32)sins(yaw) / 32768.0f) * speed;
    return 0;
}

s32 StageCastleKeep_Step_0023(void *actor_ptr) {
    StageKeepConveyorActor *actor = actor_ptr;

    actor->flags &= (u16)(~KEEP_ACTOR_FLAG_CONVEYOR);
    WorldGen_Leaf_0125(actor);
    actor->saved_destroy_fn(actor);
    return 0;
}

void *StageCastleKeep_Leaf_0024(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    s16 depth = actor->state_depth + 1;
    StageKeepStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchPlatformState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageCastleKeep_Math_0025(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepPlatformWork *work = &actor->work.platform;
    const StageKeepPlatformDesc *desc;
    StageKeepModel *model;
    StageKeepPlatformChild *child_obj;
    StageKeepStateSlot *slot;
    f32 initial_vel;
    s16 range_param;
    s16 period;

    work->desc = &sKeepPlatformDescs[spawn->variant_index];
    model = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dl_offset = CVL_SEG06_OFF_012580;
    model->flags |= KEEP_MODEL_FLAG_DYNAMIC;
    model->segment_table = gGameState.state_field_2B14;
    StageCastleKeep_SyncModelColors(model);
    model->material_data = WorldGen_Step_0104(
        StageCastleKeep_U32ToHandle(CVL_SEG06_OFF_012580),
        gGameState.state_field_2B14,
        8
    );

    model->pos.y = spawn->pos.y + work->desc->base_y_offset;
    work->bob_timer = StageCastleKeep_RandBobTimer();
    initial_vel = (f32)(-StageCastleKeep_RandBobSpeed());
    work->bob_target_vel = initial_vel;
    work->bob_vel = initial_vel;
    work->flag_target = NULL;
    work->child_obj = NULL;
    work->sub_counter = 0;
    work->active_duration = work->desc->active_duration;

    if (StageCastleKeep_Leaf_0030(actor) == 0) {
        actor->destroy_fn(actor);
        return NULL;
    }

    child_obj = ObjectNode_CreateChild(
        StageCastleKeep_U32ToHandle(gWorkMem_0456),
        KEEP_PLATFORM_CHILD_KIND
    );
    work->child_obj = child_obj;
    if (child_obj != NULL) {
        child_obj->host_model = actor->model;
        child_obj->scale_param = 0.2f;
    }
    if (work->child_obj == NULL) {
        actor->destroy_fn(actor);
        return NULL;
    }

    work->sound_handle = 0;
    range_param = 1000;
    if ((gGameState.state_field_2858 & KEEP_DIFFICULTY_EASY) != 0) {
        range_param = 500;
    }
    if ((gGameState.state_field_2858 & KEEP_DIFFICULTY_HARD) != 0) {
        range_param = 1500;
    }
    work->child_obj->range_param = range_param;
    work->child_obj->param_56 = 45;

    desc = work->desc;
    period = desc->cycle_period;
    work->cycle_timer = (s16)(((period - desc->phase_offset) + gGameState.state_field_2918) % period);
    if ((gGameState.state_field_2858 & KEEP_DIFFICULTY_EASY) != 0) {
        work->active_duration = (s16)(work->active_duration - 30);
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    slot = &actor->state_slots[actor->state_depth];
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchPlatformState(actor, slot->func_index);
    return NULL;
}

void *StageCastleKeep_Leaf_0026(void *actor_ptr) {
    StageKeepActor *actor = actor_ptr;
    StageKeepSpawnData *spawn = actor->spawn_data;
    StageKeepModel *model = actor->model;
    StageKeepModel *player_model = StageCastleKeep_U32ToHandle(gWorkMem_0460);
    StageKeepPlatformWork *work = &actor->work.platform;
    StageKeepStateSlot *slot;
    s16 depth;
    f32 dx;
    f32 dy;
    f32 dz;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        slot = &actor->state_slots[actor->state_depth];
        slot->tick_count = (u8)(slot->tick_count + 1);
        StageCastleKeep_DispatchPlatformState(actor, slot->func_index);
        return NULL;
    }

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &model->pos);
    }

    StageCastleKeep_SyncModelColors(model);

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_slots[depth];
    actor->state_depth = depth;
    slot->tick_count = (u8)(slot->tick_count + 1);
    StageCastleKeep_DispatchPlatformSubState(actor, slot->func_index);
    actor->state_depth = (s16)(actor->state_depth - 1);

    work->cycle_timer = (s16)(work->cycle_timer + 1);
    if (work->cycle_timer > work->desc->cycle_period) {
        work->cycle_timer = 0;
    }

    dx = player_model->pos.x - model->pos.x;
    if (dx < 0.0f) {
        dx = -dx;
    }
    dy = player_model->pos.y - model->pos.y;
    if (dy < 0.0f) {
        dy = -dy;
    }
    dz = player_model->pos.z - model->pos.z;
    if (dz < 0.0f) {
        dz = -dz;
    }

    if (((f64)dx < 100.0) && ((f64)dy < 100.0) && ((f64)dz < 100.0)) {
        work->flag_target->flags |= (s16)KEEP_ACTOR_FLAG_PROXIMITY;
    } else {
        work->flag_target->flags &= (s16)(~KEEP_ACTOR_FLAG_PROXIMITY);
    }

    if (work->desc->is_fixed == 0) {
        f32 base_y;

        model->pos.y += work->bob_vel;
        if (work->bob_vel < work->bob_target_vel) {
            work->bob_vel = (f32)((f64)work->bob_vel + (1.0 / 180.0));
        } else if (work->bob_vel > work->bob_target_vel) {
            work->bob_vel = (f32)((f64)work->bob_vel - (1.0 / 180.0));
        }

        work->bob_timer = (s16)(work->bob_timer - 1);
        if (work->bob_timer <= 0) {
            u16 mag_sample;
            s32 dir_sample;
            s32 sign;
            f64 speed;

            work->bob_timer = StageCastleKeep_RandBobTimer();
            mag_sample = (u16)CoreObj_Leaf_0102(KEEP_RAND_SCALE_MAX);
            dir_sample = CoreObj_Leaf_0102(0);
            sign = ((dir_sample % 2) * 2) - 1;
            speed = ((f64)(f32)mag_sample * 0.0001 * (7.0 / 30.0)) + (1.0 / 30.0);
            work->bob_target_vel = (f32)((f64)sign * speed);
        }

        base_y = spawn->pos.y + work->desc->base_y_offset;
        if (model->pos.y > base_y) {
            work->bob_timer = StageCastleKeep_RandBobTimer();
            work->bob_vel = 0.0f;
            work->bob_target_vel = (f32)(-StageCastleKeep_RandBobSpeed());
            model->pos.y = spawn->pos.y + work->desc->base_y_offset;
            base_y = spawn->pos.y + work->desc->base_y_offset;
        }
        if ((f64)model->pos.y < ((f64)base_y - 7.0)) {
            work->bob_timer = StageCastleKeep_RandBobTimer();
            work->bob_vel = 0.0f;
            work->bob_target_vel = (f32)StageCastleKeep_RandBobSpeed();
            model->pos.y = (f32)((f64)(spawn->pos.y + work->desc->base_y_offset) - 7.0);
        }
    } else {
        model->pos.y = spawn->pos.y + work->desc->base_y_offset;
    }

    return NULL;
}
