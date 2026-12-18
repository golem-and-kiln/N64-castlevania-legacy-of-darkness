/* Tower corridor obstacle actors: rotating pendulums, drop traps, and timed gates. */

#include "game_api.h"
#include "stages/stage_tower_corridor_core.h"

static const TowerPendulumConfig sPendulumConfigs[2] = {
    { TOWER_SEG06_PENDULUM_A, -9320 },
    { TOWER_SEG06_PENDULUM_B, 18640 },
};

static const TowerGateBounds sGateBounds[6] = {
    { { 80.0f, 0.0f, -394.0f }, { 110.0f, 30.0f, -354.0f } },
    { { 140.0f, 0.0f, -394.0f }, { 170.0f, 30.0f, -354.0f } },
    { { -270.0f, 0.0f, -186.0f }, { -240.0f, 30.0f, -146.0f } },
    { { -210.0f, 0.0f, -186.0f }, { -180.0f, 30.0f, -146.0f } },
    { { -110.0f, 0.0f, -186.0f }, { -80.0f, 30.0f, -146.0f } },
    { { -50.0f, 0.0f, -186.0f }, { -20.0f, 30.0f, -146.0f } },
};

static u32 sGateActiveMask = 0;
static TowerCorridorNode *sGateTrackers[2] = { NULL, NULL };

static void sync_figure_env_state(TowerCorridorFigure *fig) {
    const void *src_2b0c = &gGameState.state_field_2B0C;
    const void *src_007c = &gGameState.state_field_007C;

    memcpy(&fig->state_2b0c, src_2b0c, sizeof(fig->state_2b0c));
    memcpy(&fig->state_007c, src_007c, sizeof(fig->state_007c));
}

static TowerCorridorFigure *init_corridor_figure(TowerCorridorNode *node, u32 asset_offset) {
    TowerCorridorFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *seg_ptr = NULL;

    node->figure = fig;
    if (fig == NULL) {
        node->callback(node);
        return NULL;
    }

    WorldGen_Leaf_0036(node, fig);
    fig->state_2b14 = gGameState.state_field_2B14;
    fig->flags |= 0x900;
    fig->asset_offset = asset_offset;
    sync_figure_env_state(fig);
    node->flags |= 0x1000;

    memcpy(&seg_ptr, &fig->asset_offset, sizeof(fig->asset_offset));
    node->collision_data = WorldGen_Step_0103(seg_ptr, fig->state_2b14);
    fig->extra_handle = WorldGen_Step_0104(seg_ptr, fig->state_2b14, 1);
    return fig;
}

static void begin_corridor_node(TowerCorridorNode *node, TowerStepCallback step_fn) {
    node->work.saved_callback = node->callback;
    memcpy(&node->callback, &step_fn, sizeof(node->callback));
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

static void dispatch_pendulum_lifecycle(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_PHASE_INIT:
            StageTowerCorridor_Step_0002(node);
            break;
        case TOWER_PHASE_UPDATE:
            StageTowerCorridor_Leaf_0003(node);
            break;
        case TOWER_PHASE_CLEANUP:
            StageTowerCorridor_Leaf_0006(node);
            break;
        default:
            break;
    }
}

static void dispatch_pendulum_step(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_PENDULUM_SWING:
            StageTowerCorridor_Leaf_0004(node);
            break;
        case TOWER_PENDULUM_TIMED_SWING:
            StageTowerCorridor_Leaf_0005(node);
            break;
        default:
            break;
    }
}

static void dispatch_trap_lifecycle(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_PHASE_INIT:
            StageTowerCorridor_Math_0010(node);
            break;
        case TOWER_PHASE_UPDATE:
            StageTowerCorridor_Leaf_0011(node);
            break;
        case TOWER_PHASE_CLEANUP:
            StageTowerCorridor_Leaf_0017(node);
            break;
        default:
            break;
    }
}

static void dispatch_trap_step(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_TRAP_IDLE:
            StageTowerCorridor_Leaf_0012(node);
            break;
        case TOWER_TRAP_ARMING:
            StageTowerCorridor_Leaf_0013(node);
            break;
        case TOWER_TRAP_DROPPING:
            StageTowerCorridor_Leaf_0014(node);
            break;
        case TOWER_TRAP_SETTLED:
            StageTowerCorridor_Leaf_0015(node);
            break;
        case TOWER_TRAP_RISING:
            StageTowerCorridor_Leaf_0016(node);
            break;
        default:
            break;
    }
}

static void dispatch_gate_lifecycle(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_PHASE_INIT:
            StageTowerCorridor_Math_0021(node);
            break;
        case TOWER_PHASE_UPDATE:
            StageTowerCorridor_Leaf_0022(node);
            break;
        case TOWER_PHASE_CLEANUP:
            StageTowerCorridor_Leaf_0027(node);
            break;
        default:
            break;
    }
}

static void dispatch_gate_step(TowerCorridorNode *node) {
    TowerStateSlot *slot = &node->state_stack[node->state_depth];

    slot->counter++;
    switch (slot->mode) {
        case TOWER_GATE_CLOSED:
            StageTowerCorridor_Leaf_0023(node);
            break;
        case TOWER_GATE_OPENING:
            StageTowerCorridor_Leaf_0024(node);
            break;
        case TOWER_GATE_OPEN_WAIT:
            StageTowerCorridor_Leaf_0025(node);
            break;
        case TOWER_GATE_CLOSING:
            StageTowerCorridor_Math_0026(node);
            break;
        default:
            break;
    }
}

void * StageTowerCorridor_Leaf_0001(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->state_depth++;
    dispatch_pendulum_lifecycle(node);
    node->state_depth--;
    return NULL;
}

void * StageTowerCorridor_Step_0002(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    const TowerPendulumConfig *cfg = &sPendulumConfigs[node->actor_param->type_index];
    TowerCorridorFigure *fig = init_corridor_figure(node, cfg->asset_offset);

    if (fig == NULL) {
        return NULL;
    }

    node->flags |= 0x800;
    node->collision_cb = StageTowerCorridor_Leaf_0007;
    node->work.pendulum.timer = 0;
    node->work.pendulum.angle_step = cfg->angle_step;
    fig->rot_y = (s16)(node->work.pendulum.angle >> 8);

    if (WorldGen_Step_0123(node) != 0) {
        node->callback(node);
        return NULL;
    }

    begin_corridor_node(node, StageTowerCorridor_Step_0008);
    dispatch_pendulum_lifecycle(node);
    return NULL;
}

void * StageTowerCorridor_Leaf_0003(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;
    s32 *flags_ptr = NULL;

    if (WorldGen_Step_0034(node, node->actor_param->collision_info) != 0) {
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        dispatch_pendulum_lifecycle(node);
        return NULL;
    }

    if (node->work.pendulum.timer == 0) {
        memcpy(&flags_ptr, &gWorkMem_0461, sizeof(gWorkMem_0461));
        if (*flags_ptr < 0) {
            CoreObj_Leaf_0047(node->state_stack, &node->state_depth, 1);
        }
    }

    WorldGen_Leaf_0160(fig, &node->work.pendulum.pos);
    sync_figure_env_state(fig);

    node->state_depth++;
    dispatch_pendulum_step(node);
    node->state_depth--;

    fig->rot_y = (s16)(node->work.pendulum.angle >> 8);
    return NULL;
}

void StageTowerCorridor_Leaf_0004(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->work.pendulum.angle += node->work.pendulum.angle_step;
}

void StageTowerCorridor_Leaf_0005(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    node->work.pendulum.timer++;
    switch ((u32)(s32)node->work.pendulum.timer % 5U) {
        case TOWER_CYCLE_BACKWARD_A:
        case TOWER_CYCLE_BACKWARD_B:
            node->work.pendulum.angle -= node->work.pendulum.angle_step;
            fig->rot_y = (s16)(node->work.pendulum.angle >> 8);
            break;
        case TOWER_CYCLE_FORWARD_A:
        case TOWER_CYCLE_FORWARD_B:
        case TOWER_CYCLE_FORWARD_C:
            sync_figure_env_state(fig);
            node->work.pendulum.angle += node->work.pendulum.angle_step;
            fig->rot_y = (s16)(node->work.pendulum.angle >> 8);
            break;
        default:
            break;
    }

    if ((u32)(s32)node->work.pendulum.timer >= 0x25U) {
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 0);
    }
}

void StageTowerCorridor_Leaf_0006(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->callback(node);
}

s32 StageTowerCorridor_Leaf_0007(void *node_ptr, void *ctx) {
    TowerCorridorNode *node = node_ptr;

    return WorldGen_Math_0158(node->figure, ctx, &node->work.pendulum.pos);
}

s32 StageTowerCorridor_Step_0008(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    WorldGen_Leaf_0125(node);
    node->work.saved_callback(node);
    return 0;
}

void * StageTowerCorridor_Leaf_0009(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->state_depth++;
    dispatch_trap_lifecycle(node);
    node->state_depth--;
    return NULL;
}

void * StageTowerCorridor_Math_0010(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = init_corridor_figure(node, CVL_SEG06_OFF_02B010);

    if (fig == NULL) {
        return NULL;
    }

    node->flags |= 0x800;
    node->collision_cb = StageTowerCorridor_Leaf_0018;
    node->work.trap.origin = fig->pos;
    node->work.trap.timer = 0;
    node->work.trap.delay_limit = 0x15;
    node->work.trap.triggered = 0;
    node->work.trap.velocity = 0.0f;
    node->work.trap.offset_y = 0.0f;

    if (WorldGen_Step_0123(node) != 0) {
        node->callback(node);
        return NULL;
    }

    begin_corridor_node(node, StageTowerCorridor_Step_0019);
    dispatch_trap_lifecycle(node);
    return NULL;
}

void * StageTowerCorridor_Leaf_0011(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    if (WorldGen_Step_0034(node, node->actor_param->collision_info) != 0) {
        Archive_Step_0184(0x829E);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        dispatch_pendulum_lifecycle(node);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &node->work.trap.rot);
    sync_figure_env_state(fig);

    if (!(gGameState.state_field_2858 & 0x10)) {
        node->state_depth++;
        dispatch_trap_step(node);
        node->state_depth--;
        node->work.trap.triggered = 0;
    }
    return NULL;
}

void StageTowerCorridor_Leaf_0012(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    if (node->work.trap.triggered == 1) {
        node->work.trap.timer++;
        if ((gWorkMem_0432 & 0x40) != 0) {
            node->work.trap.timer++;
        }
        if (node->work.trap.delay_limit < node->work.trap.timer) {
            node->work.trap.timer = node->work.trap.delay_limit;
            CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        }
    } else {
        node->work.trap.timer = 0;
    }
}

void StageTowerCorridor_Leaf_0013(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    node->work.trap.timer--;
    if (node->work.trap.timer < 0) {
        node->flags &= 0xF7FFU;
        Archive_Math_0176(0x27D, &fig->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }

    fig->pos.x = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.3) + (f64)node->work.trap.origin.x);
    fig->pos.z = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.3) + (f64)node->work.trap.origin.z);
}

void StageTowerCorridor_Leaf_0014(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    if ((f64)node->work.trap.velocity < 11.6666666667) {
        node->work.trap.velocity = (f32)((f64)node->work.trap.velocity + 0.233333333333);
    }

    node->work.trap.offset_y += node->work.trap.velocity;
    if ((f64)node->work.trap.offset_y > 35.0) {
        node->work.trap.timer = 0x96;
        node->work.trap.offset_y = 35.0f;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }

    fig->pos.x = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.3) + (f64)node->work.trap.origin.x);
    fig->pos.y = node->work.trap.origin.y - node->work.trap.offset_y;
    fig->pos.z = (f32)(((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.3) + (f64)node->work.trap.origin.z);
}

void StageTowerCorridor_Leaf_0015(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    node->work.trap.timer--;
    node->work.trap.offset_y = 35.0f;
    if (node->work.trap.timer < 0) {
        node->flags |= 0x800;
        node->work.trap.velocity = 0.0f;
        Archive_Math_0176(0x29E, &fig->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

s32 StageTowerCorridor_Leaf_0016(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    if ((f64)node->work.trap.velocity < 0.233333333333) {
        node->work.trap.velocity = (f32)((f64)node->work.trap.velocity + 0.194444444444);
    }

    node->work.trap.offset_y -= node->work.trap.velocity;
    if (node->work.trap.offset_y < 0.0f) {
        node->work.trap.offset_y = 0.0f;
        Archive_Math_0176(0x829E, &fig->pos);
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 0);
    }

    fig->pos.y = node->work.trap.origin.y - node->work.trap.offset_y;
    return 0;
}

void StageTowerCorridor_Leaf_0017(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->callback(node);
}

s32 StageTowerCorridor_Leaf_0018(void *node_ptr, void *ctx) {
    TowerCorridorNode *node = node_ptr;

    node->work.trap.triggered = 1;
    return WorldGen_Leaf_0157(node->figure, ctx, &node->work.trap.rot);
}

s32 StageTowerCorridor_Step_0019(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    WorldGen_Leaf_0125(node);
    node->work.saved_callback(node);
    return 0;
}

void * StageTowerCorridor_Leaf_0020(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->state_depth++;
    dispatch_gate_lifecycle(node);
    node->state_depth--;
    return NULL;
}

void * StageTowerCorridor_Math_0021(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = init_corridor_figure(node, CVL_SEG06_OFF_026D48);

    if (fig == NULL) {
        return NULL;
    }

    node->work.gate.base_angle = (s32)fig->rot_y << 8;
    node->work.gate.vel = 0;
    node->work.gate.offset = 0;
    node->work.gate.timer = (s32)((f64)(f32)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 300.0);

    if (WorldGen_Step_0123(node) != 0) {
        node->callback(node);
        return NULL;
    }

    begin_corridor_node(node, StageTowerCorridor_Step_0029);
    dispatch_gate_lifecycle(node);
    return NULL;
}

void * StageTowerCorridor_Leaf_0022(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;

    if (WorldGen_Step_0034(node, node->actor_param->collision_info) != 0) {
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        dispatch_gate_lifecycle(node);
        return NULL;
    }

    sync_figure_env_state(fig);
    node->state_depth++;
    dispatch_gate_step(node);
    node->state_depth--;

    fig->rot_y = (s16)((node->work.gate.base_angle + node->work.gate.offset) >> 8);
    return NULL;
}

void StageTowerCorridor_Leaf_0023(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    node->work.gate.offset = 0;
    if ((sGateActiveMask & (1U << node->actor_param->type_index)) != 0U) {
        node->work.gate.vel = 0;
        Archive_Math_0176(0x152, &node->figure->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageTowerCorridor_Leaf_0024(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;

    if ((f64)node->work.gate.vel < 139810.133333) {
        node->work.gate.vel = (s32)((f64)node->work.gate.vel + 9320.67555556);
    }

    node->work.gate.offset += node->work.gate.vel;
    if (node->work.gate.offset >= 0x400001) {
        node->work.gate.timer = 0x12C;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageTowerCorridor_Leaf_0025(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerCorridorFigure *fig = node->figure;
    TowerCorridorFigure *player_fig = NULL;
    Vec3f pos_copy = fig->pos;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist;
    s32 should_close = 1;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    node->work.gate.offset = 0x400000;

    dx = player_fig->pos.x - fig->pos.x;
    dy = player_fig->pos.y - fig->pos.y;
    dz = player_fig->pos.z - fig->pos.z;
    dist = __osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz));

    if ((GfxVfx_Math_0097(&pos_copy, 30.0f, 20.0f) == 1) || ((f64)dist <= 30.0)) {
        should_close = 0;
    }

    if (should_close != 0) {
        node->work.gate.vel = 0;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }
}

void StageTowerCorridor_Math_0026(void *node_ptr) {
    TowerCorridorNode *node = node_ptr;
    TowerActorParam *actor_param = node->actor_param;
    TowerCorridorFigure *fig = node->figure;
    TowerCorridorFigure *player_fig = NULL;
    TowerGateBounds bounds = sGateBounds[actor_param->type_index];
    s32 blocked = 0;
    s32 i;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    if (StageTowerCorridor_Leaf_0028(player_fig, &bounds) != 0) {
        blocked = 1;
    }

    for (i = 0; i < 2; i++) {
        if ((sGateTrackers[i] != NULL) && (sGateTrackers[i]->figure != NULL)) {
            if (StageTowerCorridor_Leaf_0028(sGateTrackers[i]->figure, &bounds) != 0) {
                blocked = 1;
            }
        }
    }

    if (blocked != 0) {
        node->work.gate.vel = 0;
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 1);
        return;
    }

    if ((f64)node->work.gate.vel < 139810.133333) {
        node->work.gate.vel = (s32)((f64)node->work.gate.vel + 9320.67555556);
    }

    node->work.gate.offset -= node->work.gate.vel;
    if (node->work.gate.offset < 0) {
        Archive_Math_0176(0x27D, &fig->pos);
        if (blocked == 0) {
            sGateActiveMask &= ~(1U << actor_param->type_index);
        }
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 0);
    }
}
