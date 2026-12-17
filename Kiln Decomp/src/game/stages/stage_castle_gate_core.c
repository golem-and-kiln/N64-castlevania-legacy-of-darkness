/* Castle gate stage actors: swinging banners, drawbridge portcullis winch, and gate doors. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_castle_gate_core.h"

static const CastleGateBannerVariant sBannerVariants[6] = {
    { CASTLE_GATE_SEG06_BANNER_A, -2 },
    { CASTLE_GATE_SEG06_BANNER_A, -2 },
    { CASTLE_GATE_SEG06_BANNER_B, 1 },
    { CASTLE_GATE_SEG06_BANNER_B, 1 },
    { CASTLE_GATE_SEG06_BANNER_A, -2 },
    { CASTLE_GATE_SEG06_BANNER_A, -2 },
};

static void *stage_castle_gate_seg_dlist(u32 seg_offset) {
    void *ptr = NULL;
    memcpy(&ptr, &seg_offset, sizeof(seg_offset) < sizeof(ptr) ? sizeof(seg_offset) : sizeof(ptr));
    return ptr;
}

static s32 stage_castle_gate_actor_bits(void *actor) {
    s32 bits = 0;
    memcpy(&bits, &actor, sizeof(bits) < sizeof(actor) ? sizeof(bits) : sizeof(actor));
    return bits;
}

static void stage_castle_gate_sync_model_env(CastleGateModelNode *model) {
    memcpy(&model->lighting_slot, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&model->render_env, &gGameState.state_field_007C, sizeof(u32));
}

static void stage_castle_gate_dispatch_banner(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_BANNER_STATE_INIT:
        StageCastleGate_Step_0002(actor);
        break;
    case CASTLE_GATE_BANNER_STATE_UPDATE:
        StageCastleGate_Leaf_0003(actor);
        break;
    case CASTLE_GATE_BANNER_STATE_EXIT:
        StageCastleGate_Leaf_0009(actor);
        break;
    }
}

static void stage_castle_gate_dispatch_banner_sub(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_BANNER_SUB_WAIT:
        StageCastleGate_Leaf_0004(actor);
        break;
    case CASTLE_GATE_BANNER_SUB_ACCEL:
        StageCastleGate_Leaf_0005(actor);
        break;
    case CASTLE_GATE_BANNER_SUB_HOLD:
        StageCastleGate_Leaf_0006(actor);
        break;
    case CASTLE_GATE_BANNER_SUB_DECEL:
        StageCastleGate_Leaf_0007(actor);
        break;
    case CASTLE_GATE_BANNER_SUB_IDLE:
        StageCastleGate_Leaf_0008(stage_castle_gate_actor_bits(actor));
        break;
    }
}

static void stage_castle_gate_dispatch_arch(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_ARCH_STATE_INIT:
        StageCastleGate_Leaf_0012(actor);
        break;
    case CASTLE_GATE_ARCH_STATE_UPDATE:
        StageCastleGate_Math_0013(actor);
        break;
    case CASTLE_GATE_ARCH_STATE_EXIT:
        StageCastleGate_Leaf_0014(actor);
        break;
    }
}

static void stage_castle_gate_dispatch_portcullis(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_PORTCULLIS_STATE_INIT:
        StageCastleGate_Step_0017(actor);
        break;
    case CASTLE_GATE_PORTCULLIS_STATE_UPDATE:
        StageCastleGate_Step_0018(actor);
        break;
    case CASTLE_GATE_PORTCULLIS_STATE_EXIT:
        StageCastleGate_Leaf_0022(actor);
        break;
    }
}

static void stage_castle_gate_dispatch_portcullis_sub(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_PORTCULLIS_SUB_WAIT:
        StageCastleGate_Leaf_0019(actor);
        break;
    case CASTLE_GATE_PORTCULLIS_SUB_RAISE:
        StageCastleGate_Leaf_0020(actor);
        break;
    case CASTLE_GATE_PORTCULLIS_SUB_IDLE:
        StageCastleGate_Leaf_0021(stage_castle_gate_actor_bits(actor));
        break;
    }
}

static void stage_castle_gate_dispatch_door(CastleGateBaseActor *actor) {
    CastleGateStateSlot *slot = &actor->state_slots[actor->state_depth];
    slot->step++;
    switch (slot->state) {
    case CASTLE_GATE_DOOR_STEP_00:
        StageCastleGate_Leaf_0028(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_01:
        WorldDoor_Step_0163(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_02:
        StageCastleGate_Leaf_0029(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_03:
        WorldDoor_Step_0164(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_04:
        StageCastleGate_Leaf_0030(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_05:
        WorldDoor_Step_0163(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_06:
        StageCastleGate_Leaf_0031(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_07:
        WorldDoor_Step_0164(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_08:
        StageCastleGate_Leaf_0032(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_09:
        WorldDoor_Step_0163(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_10:
        StageCastleGate_Leaf_0033(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_11:
        WorldDoor_Step_0164(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_12:
        WorldDoor_Leaf_0168(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_13:
        StageCastleGate_Leaf_0034(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_14:
        WorldDoor_Step_0164(actor);
        break;
    case CASTLE_GATE_DOOR_STEP_15:
        StageCastleGate_Leaf_0035(actor);
        break;
    }
}

void * StageCastleGate_Leaf_0001(void *node) {
    CastleGateBaseActor *actor = node;
    actor->state_depth++;
    stage_castle_gate_dispatch_banner(actor);
    actor->state_depth--;
    return NULL;
}

void * StageCastleGate_Step_0002(void *node) {
    CastleGateBannerActor *actor = node;
    CastleGateSpawnData *spawn = actor->spawn_data;
    CastleGateModelNode *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);

    actor->primary_model = model;
    if (model == NULL) {
        actor->callback(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->asset_base = gGameState.state_field_2B14;
    void *dlist = stage_castle_gate_seg_dlist(sBannerVariants[spawn->variant].dlist_offset);
    model->draw_flags |= 0x900U;
    model->dlist = dlist;
    stage_castle_gate_sync_model_env(model);
    model->collision = WorldGen_Step_0104(dlist, gGameState.state_field_2B14, 8);

    actor->state_timer = 0;
    actor->step_dir = sBannerVariants[spawn->variant].step_dir;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    stage_castle_gate_dispatch_banner(node);
    return NULL;
}

void * StageCastleGate_Leaf_0003(void *node) {
    CastleGateBannerActor *actor = node;
    CastleGateModelNode *model = actor->primary_model;

    if (WorldGen_Step_0034(actor, &actor->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        stage_castle_gate_dispatch_banner(node);
        return NULL;
    }

    if (actor->state_timer == -1) {
        actor->state_timer = 0;
        actor->speed = 0;
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 0);
    }

    stage_castle_gate_sync_model_env(model);
    actor->state_depth++;
    stage_castle_gate_dispatch_banner_sub(node);
    actor->state_depth--;
    model->rot.z = (s16)((actor->accum * actor->step_dir) / 8);
    return NULL;
}

void StageCastleGate_Leaf_0004(void *node) {
    CastleGateBannerActor *actor = node;
    if (actor->state_timer == 6) {
        actor->state_timer = 0;
        actor->speed = 0;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageCastleGate_Leaf_0005(void *node) {
    CastleGateBannerActor *actor = node;
    s32 cur_speed = actor->speed;
    s32 next_speed = cur_speed + 0x1E;

    actor->accum += cur_speed;
    actor->speed = next_speed;
    if (next_speed >= 0x1E01) {
        actor->speed = 0x1E00;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageCastleGate_Leaf_0006(void *node) {
    CastleGateBannerActor *actor = node;
    actor->accum += actor->speed;
    if (actor->state_timer == 5) {
        actor->state_timer = 0;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageCastleGate_Leaf_0007(void *node) {
    CastleGateBannerActor *actor = node;
    s32 cur_speed = actor->speed;
    s32 next_speed = cur_speed - 0x1E;

    actor->accum += cur_speed;
    actor->speed = next_speed;
    if (next_speed < 0) {
        actor->speed = 0;
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, 0);
    }
}

void StageCastleGate_Leaf_0008(s32 unused) {
    (void)unused;
}

void StageCastleGate_Leaf_0009(void *node) {
    CastleGateBaseActor *actor = node;
    actor->callback(actor);
}

void * StageCastleGate_Leaf_0010(void *node) {
    CastleGateBaseActor *actor = node;
    void *ctx = NULL;

    memcpy(&ctx, &gWorkMem_0490, sizeof(gWorkMem_0490) < sizeof(ctx) ? sizeof(gWorkMem_0490) : sizeof(ctx));
    CoreObj_Step_0054(ctx, 0x1EB);
    actor->callback(actor);
    return NULL;
}

void * StageCastleGate_Leaf_0011(void *node) {
    CastleGateBaseActor *actor = node;
    actor->state_depth++;
    stage_castle_gate_dispatch_arch(actor);
    actor->state_depth--;
    return NULL;
}

void * StageCastleGate_Leaf_0012(void *node) {
    CastleGateBaseActor *actor = node;
    void *model_arg = NULL;
    CastleGateModelNode *model;
    u16 draw_flags;

    memcpy(&model_arg, gStaticData_1621, sizeof(u32) < sizeof(model_arg) ? sizeof(u32) : sizeof(model_arg));
    model = CoreObj_Math_0131(0x210, model_arg);
    actor->primary_model = model;
    if (model == NULL) {
        actor->callback(actor);
        return NULL;
    }

    draw_flags = model->draw_flags | 0x800U;
    model->dlist = stage_castle_gate_seg_dlist(CVL_SEG06_OFF_016ED8);
    model->draw_flags = draw_flags;
    model->asset_base = gGameState.state_field_2B14;
    model->scale.z = 0.5f;
    model->scale.y = 0.5f;
    model->scale.x = 0.5f;
    model->draw_flags = draw_flags | 0x80U;
    model->pos.x = -300.0f;
    model->pos.y = 300.0f;
    model->pos.z = -270.0f;
    stage_castle_gate_sync_model_env(model);

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    stage_castle_gate_dispatch_arch(actor);
    return NULL;
}

s32 StageCastleGate_Math_0013(void *node) {
    CastleGateBaseActor *actor = node;
    CastleGateModelNode *model = actor->primary_model;
    void *player_raw = gGameState.state_field_2960;
    CastleGateModelNode *player_model = player_raw;

    stage_castle_gate_sync_model_env(model);
    if (600.0 < (f64)Archive_Step_0092(&player_model->pos, &model->pos)) {
        model->kind_flags |= CVL_FLAG_HIGH_BIT16;
    } else {
        model->kind_flags &= 0x7FFFU;
    }
    return 0;
}

void StageCastleGate_Leaf_0014(void *node) {
    CastleGateBaseActor *actor = node;
    actor->callback(actor);
}

void StageCastleGate_Leaf_0015(void) {
}

void * StageCastleGate_Leaf_0016(void *node) {
    CastleGateBaseActor *actor = node;
    actor->state_depth++;
    stage_castle_gate_dispatch_portcullis(actor);
    actor->state_depth--;
    return NULL;
}

void * StageCastleGate_Step_0017(void *node) {
    CastleGatePortcullisActor *actor = node;
    CastleGateModelNode *primary = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    CastleGateModelNode *secondary;
    s16 flag_mode = 0;

    actor->primary_model = primary;
    if (primary == NULL) {
        actor->callback(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, primary);
    primary->dlist = stage_castle_gate_seg_dlist(CVL_SEG06_OFF_017E40);
    primary->rot.x = 0;
    primary->draw_flags |= 0x980U;
    primary->asset_base = gGameState.state_field_2B14;
    stage_castle_gate_sync_model_env(primary);
    actor->object_flags |= 0x1000U;
    actor->collision_obj = WorldGen_Step_0103(primary->dlist, primary->asset_base);
    primary->collision = WorldGen_Step_0104(primary->dlist, primary->asset_base, 1);

    secondary = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    actor->secondary_model = secondary;
    if (secondary == NULL) {
        actor->callback(actor);
        return NULL;
    }

    secondary->dlist = stage_castle_gate_seg_dlist(CVL_SEG06_OFF_017458);
    secondary->draw_flags |= 0x980U;
    secondary->asset_base = gGameState.state_field_2B14;
    stage_castle_gate_sync_model_env(secondary);
    StageCastleGate_Leaf_0023(primary, secondary, 0, 0);

    actor->state_timer = 0;
    actor->lift_height = 0;
    actor->lift_speed = 0;
    if (WorldGen_Step_0123(actor) != 0) {
        actor->callback(actor);
        return NULL;
    }

    actor->saved_callback = actor->callback;
    actor->callback = StageCastleGate_Step_0024;
    WorldGen_Leaf_0039(actor);

    memcpy(&flag_mode, &gWorkMem_0435, sizeof(flag_mode));
    if (flag_mode == 3 && CoreObj_Leaf_0106(gWorkMem_0431, 0x15) != 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 2);
        stage_castle_gate_dispatch_portcullis(node);
        return NULL;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x37) != 0) {
        secondary->kind_flags |= CVL_FLAG_HIGH_BIT16;
        primary->rot.x = -0x4000;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 2);
        stage_castle_gate_dispatch_portcullis(node);
        return NULL;
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    stage_castle_gate_dispatch_portcullis(node);
    return NULL;
}

void * StageCastleGate_Step_0018(void *node) {
    CastleGatePortcullisActor *actor = node;
    CastleGateModelNode *secondary = actor->secondary_model;
    CastleGateModelNode *primary = actor->primary_model;

    if (WorldGen_Step_0034(actor, &actor->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        stage_castle_gate_dispatch_portcullis(node);
        return NULL;
    }

    if (actor->state_timer == -1) {
        actor->state_timer = 0;
        actor->lift_height = 0x400000;
        secondary->kind_flags |= CVL_FLAG_HIGH_BIT16;
        primary->rot.x = (s16)(-(actor->lift_height >> 8));
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 2);
    }

    actor->state_depth++;
    stage_castle_gate_dispatch_portcullis_sub(node);
    actor->state_depth--;

    stage_castle_gate_sync_model_env(secondary);
    stage_castle_gate_sync_model_env(primary);
    StageCastleGate_Leaf_0023(primary, secondary, 0, 0);
    return NULL;
}

void StageCastleGate_Leaf_0019(void *node) {
    CastleGatePortcullisActor *actor = node;
    if (actor->state_timer == 1) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

s32 StageCastleGate_Leaf_0020(void *node) {
    CastleGatePortcullisActor *actor = node;
    CastleGateModelNode *primary = actor->primary_model;
    CastleGateModelNode *secondary = actor->secondary_model;
    s32 next_height = actor->lift_height + actor->lift_speed;

    actor->lift_height = next_height;
    if (next_height >= 0x400001) {
        actor->lift_height = 0x400000;
        secondary->kind_flags |= CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    } else if (actor->lift_speed < 0x4444) {
        actor->lift_speed += 0x123;
    }

    primary->rot.x = (s16)(-(actor->lift_height >> 8));
    return 0;
}

void StageCastleGate_Leaf_0021(s32 unused) {
    (void)unused;
}

void StageCastleGate_Leaf_0022(void *node) {
    CastleGateBaseActor *actor = node;
    actor->callback(actor);
}

s32 StageCastleGate_Leaf_0023(void *src_ptr, void *dst_ptr, s32 unused_a2, s32 unused_a3) {
    CastleGateModelNode *src = src_ptr;
    CastleGateModelNode *dst = dst_ptr;
    u16 angle = (u16)src->rot.x;
    f32 next_y;
    f32 next_z;
    s16 next_rot_x;

    (void)unused_a2;
    (void)unused_a3;

    next_y = (f32)((f64)src->pos.y - (((f64)sins(angle) / 32768.0) * 195.0));
    next_z = (f32)((((f64)coss(angle) / 32768.0) * 195.0) + (f64)src->pos.z);
    next_rot_x = (s16)CoreObj_Leaf_0110(
        (s32)((215.0 - (f64)next_y) * 65536.0),
        (s32)(((f64)next_z - 100.0) * 65536.0)
    );

    dst->pos.x = src->pos.x;
    dst->rot.x = next_rot_x;
    dst->pos.z = next_z;
    dst->pos.y = next_y;
    return 0;
}

s32 StageCastleGate_Step_0024(void *node) {
    CastleGatePortcullisActor *actor = node;
    WorldGen_Leaf_0125(actor);
    actor->saved_callback(actor);
    return 0;
}

s32 StageCastleGate_Step_0025(void *node) {
    CastleGateDoorActor *actor = node;
    u8 mode;

    if (actor->door_mode != 0 && actor->door_mode != actor->door_prev_mode) {
        CoreObj_Leaf_0047(actor->state_slots, &actor->state_depth, 0);
    }

    mode = actor->door_mode;
    switch (mode) {
    case CASTLE_GATE_DOOR_MODE_1:
        StageCastleGate_Leaf_0026(actor);
        mode = actor->door_mode;
        break;
    case CASTLE_GATE_DOOR_MODE_3:
        StageCastleGate_Leaf_0027(actor);
        mode = actor->door_mode;
        break;
    }
    actor->door_prev_mode = mode;
    return 0;
}

void * StageCastleGate_Leaf_0026(void *node) {
    CastleGateDoorActor *actor = node;
    CastleGateSpawnData *spawn = actor->spawn_data;
    CastleGateModelNode *model = actor->primary_model;

    actor->state_depth++;
    stage_castle_gate_dispatch_door(node);
    actor->state_depth--;
    model->pos.y = spawn->pos.y + actor->y_offset;
    return NULL;
}
