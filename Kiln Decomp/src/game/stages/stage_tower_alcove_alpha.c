/* Tower Alcove interactive gate and light-beam state machine controllers. */

#include "game_api.h"
#include "stages/stage_tower_alcove_alpha.h"

#include <string.h>

#define TOWER_ALCOVE_FLAG_PLAYER_IN_GATE 0x0001U
#define TOWER_ALCOVE_FLAG_BEAM_RETRACT   0x0002U
#define TOWER_ALCOVE_FLAG_GATE_CLOSED    0x0004U

#define TOWER_ALCOVE_TIMER_HOLD          0x3C

static TowerAlcoveBounds sGateTriggerBounds = {
    -15.0f, 0.0f, -15.0f, 15.0f, 30.0f, 15.0f
};

static u32 sTowerAlcoveFlags = 0;

static void StageTowerAlcove_DispatchState(void *obj, u8 state_id) {
    switch (state_id) {
        case TOWER_ALCOVE_STATE_GATE_INIT:
            StageTowerAlcove_Math_0029(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_UPDATE:
            StageTowerAlcove_Math_0030(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_DESTROY:
            StageTowerAlcove_Leaf_0036(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_WAIT_TRIGGER:
            StageTowerAlcove_Leaf_0031(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_OPEN:
            StageTowerAlcove_Leaf_0032(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_HOLD:
            StageTowerAlcove_Leaf_0033(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_CLOSE:
            StageTowerAlcove_Leaf_0034(obj);
            break;
        case TOWER_ALCOVE_STATE_GATE_WAIT_LEAVE:
            StageTowerAlcove_Leaf_0035(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_INIT:
            StageTowerAlcove_Step_0041(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_UPDATE:
            StageTowerAlcove_Leaf_0042(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_DESTROY:
            StageTowerAlcove_Leaf_0049(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_WAIT_EVENT:
            StageTowerAlcove_Leaf_0043(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_SHRINK:
            StageTowerAlcove_Leaf_0044(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_WAIT_CLEAR:
            StageTowerAlcove_Leaf_0045(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_CHECK_ACTIVE:
            StageTowerAlcove_Leaf_0046(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_EXPAND:
            StageTowerAlcove_Leaf_0047(obj);
            break;
        case TOWER_ALCOVE_STATE_BEAM_WAIT_GATE_CLOSE:
            StageTowerAlcove_Leaf_0048(obj);
            break;
        default:
            break;
    }
}

static void StageTowerAlcove_PlayGateAudio(TowerAlcoveGate *gate, TowerAlcoveFigure *fig) {
    s32 sound_handle;

    sound_handle = Archive_Step_0209(0x172, &fig->pos);
    gate->sound_handle = sound_handle;
    if (Archive_Step_0220(sound_handle) != 0) {
        Archive_Math_0214(gate->sound_handle, 0x41F00000, 0x42F00000);
        Archive_Math_0215(gate->sound_handle, 0x40400000, 0);
    }
}

static void StageTowerAlcove_InitFigureCommon(TowerAlcoveFigure *fig, u32 asset_offset) {
    size_t copy_size = sizeof(asset_offset) < sizeof(fig->asset_offset)
        ? sizeof(asset_offset)
        : sizeof(fig->asset_offset);

    fig->asset_offset = NULL;
    memcpy(&fig->asset_offset, &asset_offset, copy_size);
    fig->flags |= 0x900U;
    fig->palette_index = gGameState.state_field_2B14;
    memcpy(&fig->stage_flags, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->game_flags, &gGameState.state_field_007C, sizeof(u32));
}

static void StageTowerAlcove_StepBeamOpen(TowerAlcoveBeam *beam, TowerAlcoveFigure *fig) {
    sTowerAlcoveFlags &= ~TOWER_ALCOVE_FLAG_BEAM_RETRACT;
    fig->model_handle = WorldGen_Step_0104(fig->asset_offset, fig->palette_index, 8);
    beam->vfx_group->flags |= 0x800U;
    beam->beam_scale = 27.0f;
    beam->beam_speed = 0.0f;
    Archive_Math_0176(0x11E, &fig->pos);
}

void StageTowerAlcove_Leaf_0027(void *node) {
    TowerAlcoveGate *gate = node;

    gate->callback(gate);
}

void *StageTowerAlcove_Leaf_0028(void *node) {
    TowerAlcoveGate *gate = node;
    s16 next_depth;
    TowerAlcoveStateSlot *slot;

    next_depth = (s16)(gate->state_depth + 1);
    gate->state_depth = next_depth;
    slot = &gate->state_slots[next_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(gate, slot->mode);
    gate->state_depth--;
    return NULL;
}

void *StageTowerAlcove_Math_0029(void *node) {
    TowerAlcoveGate *gate = node;
    TowerAlcoveFigure *fig;
    TowerAlcoveStateSlot *slot;
    TowerAlcoveStepFn destroy_fn = StageTowerAlcove_Step_0039;

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    gate->figure = fig;
    if (fig == NULL) {
        gate->callback(gate);
        return NULL;
    }

    WorldGen_Leaf_0036(gate, fig);
    StageTowerAlcove_InitFigureCommon(fig, CVL_SEG06_OFF_011C30);
    gate->flags |= 0x1000;
    gate->col_handle = WorldGen_Step_0103(fig->asset_offset, fig->palette_index);
    fig->model_handle = WorldGen_Step_0104(fig->asset_offset, fig->palette_index, 1);
    gate->flags |= 0x800;
    gate->col_callback = StageTowerAlcove_Leaf_0037;

    gate->wait_timer = 0;
    gate->sound_handle = 0;
    gate->base_y = fig->pos.y;
    gate->vel_y = 0.0f;
    gate->offset_y = 0.0f;
    WorldGen_Leaf_0159(fig, &gate->base_pos);
    if (WorldGen_Step_0123(gate) != 0) {
        gate->callback(gate);
        return NULL;
    }

    gate->saved_callback = gate->callback;
    memcpy(&gate->callback, &destroy_fn, sizeof(gate->callback));
    WorldGen_Leaf_0039(gate);

    if (gWorkMem_0446 == 2) {
        gate->offset_y = 20.0f;
        gate->vel_y = 0.5f;
        fig->pos.y = gate->base_y + 20.0f;
        StageTowerAlcove_PlayGateAudio(gate, fig);
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
        CoreObj_Leaf_0047(&gate->state_slots[0], &gate->state_depth, 3);
        slot = &gate->state_slots[gate->state_depth];
        slot->substate++;
        StageTowerAlcove_DispatchState(gate, slot->mode);
        return NULL;
    }

    sTowerAlcoveFlags &= ~TOWER_ALCOVE_FLAG_PLAYER_IN_GATE;
    fig->pos.y = gate->base_y + gate->offset_y;
    CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
    slot = &gate->state_slots[gate->state_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(gate, slot->mode);
    return NULL;
}

void *StageTowerAlcove_Math_0030(void *node) {
    TowerAlcoveGate *gate = node;
    TowerAlcoveFigure *fig = gate->figure;
    TowerAlcoveStateSlot *slot;
    s16 next_depth;

    if (WorldGen_Step_0034(gate, &gate->spawn_desc->info) != 0) {
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
        slot = &gate->state_slots[gate->state_depth];
        slot->substate++;
        StageTowerAlcove_DispatchState(gate, slot->mode);
        return NULL;
    }

    if (Archive_Step_0220(gate->sound_handle) != 0) {
        Archive_Step_0218(gate->sound_handle, &fig->pos);
    }

    memcpy(&fig->stage_flags, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->game_flags, &gGameState.state_field_007C, sizeof(u32));
    WorldGen_Leaf_0159(fig, &gate->base_pos);
    gate->in_range = (s16)StageTowerAlcove_Leaf_0038(fig, &sGateTriggerBounds);
    if (gate->in_range == 1) {
        sTowerAlcoveFlags |= TOWER_ALCOVE_FLAG_PLAYER_IN_GATE;
    } else {
        sTowerAlcoveFlags &= ~TOWER_ALCOVE_FLAG_PLAYER_IN_GATE;
    }

    next_depth = (s16)(gate->state_depth + 1);
    gate->state_depth = next_depth;
    slot = &gate->state_slots[next_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(gate, (u8)(slot->mode + 3U));
    gate->state_depth--;
    fig->pos.y = gate->base_y + gate->offset_y;
    return NULL;
}

void StageTowerAlcove_Leaf_0031(void *node) {
    TowerAlcoveGate *gate = node;
    TowerAlcoveFigure *fig = gate->figure;

    if ((sTowerAlcoveFlags & TOWER_ALCOVE_FLAG_BEAM_RETRACT) != 0 && gate->in_range == 1) {
        sTowerAlcoveFlags &= ~TOWER_ALCOVE_FLAG_GATE_CLOSED;
        gate->vel_y = 0.0f;
        Archive_Step_0184(0x152);
        StageTowerAlcove_PlayGateAudio(gate, fig);
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
    }
}

void StageTowerAlcove_Leaf_0032(void *node) {
    TowerAlcoveGate *gate = node;

    if ((f64)gate->vel_y < 0.5) {
        gate->vel_y = (f32)((f64)gate->vel_y + 0.00833333333333);
    }
    gate->offset_y += gate->vel_y;
    if ((f64)gate->offset_y > 50.0) {
        gate->wait_timer = TOWER_ALCOVE_TIMER_HOLD;
        gate->vel_y = 0.0f;
        gate->offset_y = 50.0f;
        Archive_Step_0184(0x152);
        if (Archive_Step_0220(gate->sound_handle) != 0) {
            Archive_Step_0211(gate->sound_handle);
            gate->sound_handle = 0;
        }
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
    }
}

void StageTowerAlcove_Leaf_0033(void *node) {
    TowerAlcoveGate *gate = node;
    TowerAlcoveFigure *fig = gate->figure;

    gate->wait_timer--;
    if (gate->wait_timer < 0) {
        gate->vel_y = 0.0f;
        Archive_Step_0184(0x152);
        StageTowerAlcove_PlayGateAudio(gate, fig);
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
    }
}

void StageTowerAlcove_Leaf_0034(void *node) {
    TowerAlcoveGate *gate = node;

    if ((f64)gate->vel_y < 0.5) {
        gate->vel_y = (f32)((f64)gate->vel_y + 0.00833333333333);
    }
    gate->offset_y -= gate->vel_y;
    if ((f64)gate->offset_y < 0.0) {
        gate->vel_y = 0.0f;
        gate->offset_y = 0.0f;
        sTowerAlcoveFlags |= TOWER_ALCOVE_FLAG_GATE_CLOSED;
        Archive_Step_0184(0x152);
        if (Archive_Step_0220(gate->sound_handle) != 0) {
            Archive_Step_0211(gate->sound_handle);
            gate->sound_handle = 0;
        }
        CoreObj_Leaf_0039(&gate->state_slots[0], &gate->state_depth);
    }
}

void StageTowerAlcove_Leaf_0035(void *node) {
    TowerAlcoveGate *gate = node;

    if (gate->in_range == 0) {
        sTowerAlcoveFlags &= ~TOWER_ALCOVE_FLAG_PLAYER_IN_GATE;
        CoreObj_Leaf_0044(&gate->state_slots[0], &gate->state_depth, 0);
    }
}

void StageTowerAlcove_Leaf_0036(void *node) {
    TowerAlcoveGate *gate = node;

    gate->callback(gate);
}

s32 StageTowerAlcove_Leaf_0037(void *node, void *other) {
    TowerAlcoveGate *gate = node;

    return WorldGen_Leaf_0157(gate->figure, other, &gate->base_pos);
}

f32 StageTowerAlcove_Leaf_0038(void *fig_ptr, void *bounds_ptr) {
    TowerAlcoveFigure *fig = fig_ptr;
    const TowerAlcoveBounds *bounds = bounds_ptr;
    TowerAlcoveFigure *player;
    f32 origin;
    f32 target;

    memcpy(&player, &gWorkMem_0460, sizeof(player));
    origin = fig->pos.x;
    target = player->pos.x;
    if (target < (bounds->min_x + origin) || (bounds->max_x + origin) < target) {
        return 0.0f;
    }

    origin = fig->pos.y;
    target = player->pos.y;
    if (target < (bounds->min_y + origin) || (bounds->max_y + origin) < target) {
        return 0.0f;
    }

    origin = fig->pos.z;
    target = player->pos.z;
    if (target < (bounds->min_z + origin) || (bounds->max_z + origin) < target) {
        return 0.0f;
    }

    return 1.0f;
}

s32 StageTowerAlcove_Step_0039(void *node) {
    TowerAlcoveGate *gate = node;

    if (Archive_Step_0220(gate->sound_handle) != 0) {
        Archive_Step_0211(gate->sound_handle);
    }
    WorldGen_Leaf_0125(gate);
    gate->saved_callback(gate);
    return 0;
}

void *StageTowerAlcove_Leaf_0040(void *node) {
    TowerAlcoveBeam *beam = node;
    s16 next_depth;
    TowerAlcoveStateSlot *slot;

    next_depth = (s16)(beam->state_depth + 1);
    beam->state_depth = next_depth;
    slot = &beam->state_slots[next_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(beam, (u8)(slot->mode + 8U));
    beam->state_depth--;
    return NULL;
}

void *StageTowerAlcove_Step_0041(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig;
    TowerAlcoveStateSlot *slot;
    TowerAlcoveStepFn destroy_fn = StageTowerAlcove_Step_0050;

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    beam->figure = fig;
    if (fig == NULL) {
        beam->callback(beam);
        return NULL;
    }

    WorldGen_Leaf_0036(beam, fig);
    StageTowerAlcove_InitFigureCommon(fig, CVL_SEG06_OFF_011ED8);
    beam->flags |= 0x1000;
    beam->col_handle = WorldGen_Step_0103(fig->asset_offset, fig->palette_index);
    fig->model_handle = WorldGen_Step_0104(fig->asset_offset, fig->palette_index, 1);
    beam->vfx_group = NULL;

    if (WorldGen_Step_0123(beam) != 0) {
        beam->callback(beam);
        return NULL;
    }

    beam->saved_callback = beam->callback;
    memcpy(&beam->callback, &destroy_fn, sizeof(beam->callback));
    if (StageTowerAlcove_Leaf_0051(beam) == 0) {
        beam->callback(beam);
        return NULL;
    }

    beam->vfx_group->flags &= ~0x800U;
    WorldGen_Leaf_0039(beam);
    if (gWorkMem_0446 == 2) {
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
        CoreObj_Leaf_0047(&beam->state_slots[0], &beam->state_depth, 5);
    } else {
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
    }

    slot = &beam->state_slots[beam->state_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(beam, (u8)(slot->mode + 8U));
    return NULL;
}

void *StageTowerAlcove_Leaf_0042(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;
    TowerAlcoveStateSlot *slot;
    s16 next_depth;

    if (WorldGen_Step_0034(beam, &beam->spawn_desc->info) != 0) {
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
        slot = &beam->state_slots[beam->state_depth];
        slot->substate++;
        StageTowerAlcove_DispatchState(beam, (u8)(slot->mode + 8U));
        return NULL;
    }

    memcpy(&fig->stage_flags, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->game_flags, &gGameState.state_field_007C, sizeof(u32));
    next_depth = (s16)(beam->state_depth + 1);
    beam->state_depth = next_depth;
    slot = &beam->state_slots[next_depth];
    slot->substate++;
    StageTowerAlcove_DispatchState(beam, (u8)(slot->mode + 11U));
    beam->state_depth--;

    if ((sTowerAlcoveFlags & TOWER_ALCOVE_FLAG_PLAYER_IN_GATE) != 0) {
        beam->active_flag = 1;
    } else {
        beam->active_flag = 0;
    }
    return NULL;
}

void StageTowerAlcove_Leaf_0043(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x105) != 0) {
        StageTowerAlcove_StepBeamOpen(beam, fig);
        beam->active_flag = 0;
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
    }
}

s32 StageTowerAlcove_Leaf_0044(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;
    f64 scale;

    if ((f64)beam->beam_speed < 0.9) {
        beam->beam_speed = (f32)((f64)beam->beam_speed + 0.03);
    }
    beam->beam_scale -= beam->beam_speed;
    scale = (f64)beam->beam_scale;
    if (scale < 1.0) {
        beam->vfx_group->flags &= ~0x800U;
        beam->wait_timer = TOWER_ALCOVE_TIMER_HOLD;
        beam->beam_scale = 1.0f;
        beam->beam_speed = 0.0f;
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
        scale = (f64)beam->beam_scale;
    }
    fig->beam_alpha = (f32)((scale / 27.0) / 10.0);
    return 0;
}

void StageTowerAlcove_Leaf_0045(void *node) {
    TowerAlcoveBeam *beam = node;

    if ((sTowerAlcoveFlags & TOWER_ALCOVE_FLAG_PLAYER_IN_GATE) == 0) {
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
    }
}

void StageTowerAlcove_Leaf_0046(void *node) {
    TowerAlcoveBeam *beam = node;

    if (beam->active_flag == 1) {
        beam->vfx_group->flags |= 0x800U;
        Archive_Math_0176(0x11E, &beam->figure->pos);
        CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
    }
}

void StageTowerAlcove_Leaf_0047(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;
    f64 scale;

    if ((f64)beam->beam_speed < 0.9) {
        beam->beam_speed = (f32)((f64)beam->beam_speed + 0.03);
    }
    beam->beam_scale += beam->beam_speed;
    scale = (f64)beam->beam_scale;
    if (scale > 27.0) {
        fig->model_handle = WorldGen_Step_0104(fig->asset_offset, fig->palette_index, 1);
        beam->vfx_group->flags &= ~0x800U;
        beam->beam_scale = 27.0f;
        beam->beam_speed = 0.0f;
        if ((sTowerAlcoveFlags & TOWER_ALCOVE_FLAG_PLAYER_IN_GATE) != 0) {
            sTowerAlcoveFlags |= TOWER_ALCOVE_FLAG_BEAM_RETRACT;
            CoreObj_Leaf_0039(&beam->state_slots[0], &beam->state_depth);
            scale = (f64)beam->beam_scale;
        } else {
            StageTowerAlcove_StepBeamOpen(beam, fig);
            CoreObj_Leaf_0044(&beam->state_slots[0], &beam->state_depth, 1);
            scale = (f64)beam->beam_scale;
        }
    }
    fig->beam_alpha = (f32)((scale / 27.0) / 10.0);
}

void StageTowerAlcove_Leaf_0048(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;

    if ((sTowerAlcoveFlags & TOWER_ALCOVE_FLAG_GATE_CLOSED) != 0) {
        StageTowerAlcove_StepBeamOpen(beam, fig);
        CoreObj_Leaf_0044(&beam->state_slots[0], &beam->state_depth, 1);
    }
}

void StageTowerAlcove_Leaf_0049(void *node) {
    TowerAlcoveBeam *beam = node;

    beam->callback(beam);
}

s32 StageTowerAlcove_Step_0050(void *node) {
    TowerAlcoveBeam *beam = node;

    if (beam->vfx_group != NULL) {
        Flags_SetHighBit16(beam->vfx_group);
    }
    WorldGen_Leaf_0125(beam);
    beam->saved_callback(beam);
    return 0;
}

s32 StageTowerAlcove_Leaf_0051(void *node) {
    TowerAlcoveBeam *beam = node;
    TowerAlcoveFigure *fig = beam->figure;
    TowerAlcoveVfxGroup *vfx_group;
    TowerAlcoveVfxSegment *seg;
    s32 i;

    vfx_group = GfxVfx_Step_0008(fig);
    if (vfx_group == NULL) {
        return 0;
    }

    beam->vfx_group = vfx_group;
    vfx_group->draw_flags = (u16)((vfx_group->draw_flags & ~0x0600U) | 0x0400U);
    vfx_group->draw_flags = (u16)((vfx_group->draw_flags & ~0x0003U) | 0x0003U);

    for (i = 0; i < 3; i++) {
        seg = GfxVfx_Step_0010(fig, 1);
        if (seg == NULL) {
            return 0;
        }
        GfxVfx_Leaf_0014(vfx_group, seg, 8);
        seg->rot_x = 0;
        seg->rot_y = 0;
        seg->rot_z = 0;
        seg->offset_x = 0.0f;
        seg->offset_y = 0.0f;
        seg->scale_x = 25.0f;
        seg->scale_y = 270.0f;
        seg->offset_z = (f32)(((f64)i * -25.0) + -25.0);
    }
    return 1;
}
