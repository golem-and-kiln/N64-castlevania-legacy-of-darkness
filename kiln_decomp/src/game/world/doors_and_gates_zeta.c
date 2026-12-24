/*
 * World door and gate object state handlers, sound triggers, trigger box checks,
 * and stage-specific audio/warp transitions.
 */

#include "game_api.h"
#include "world/doors_and_gates_zeta.h"

static void WorldDoor_DispatchState(DoorObject *door, void *table_raw) {
    DoorsAndGatesDoorStateSlotV3 *slot = &door->state_slots[door->state_depth];
    const DoorStateFunc *handlers = table_raw;

    slot->step++;
    handlers[slot->handler_id](door);
}

static void WorldDoor_AdvanceAndDispatch(DoorObject *door, void *table_raw) {
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    WorldDoor_DispatchState(door, table_raw);
}

static s32 WorldDoor_SetCommand(void *node, u8 command) {
    DoorObject *door = node;

    if (door == NULL) {
        return 1;
    }
    door->action.parts.command = command;
    door->status.parts.active = 0;
    return 0;
}

void WorldDoor_Leaf_0157(void *node) {
    DoorObject *door = node;
    const DoorMotionConfig *cfg = door->config;
    f32 target;

    if (cfg->max_speed <= door->speed) {
        door->speed = cfg->max_speed;
    } else {
        door->speed += cfg->accel;
    }
    door->progress += door->speed;
    target = cfg->target_pos;
    if (target <= door->progress) {
        door->progress = target;
        door->status.parts.door_state = 1;
        door->speed = 0.0f;
        CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    }
}

void WorldDoor_Leaf_0158(void *node) {
    DoorObject *door = node;
    const DoorMotionConfig *cfg = door->config;

    if (cfg->max_speed <= door->speed) {
        door->speed = cfg->max_speed;
    } else {
        door->speed += cfg->accel;
    }
    door->progress -= door->speed;
    if (door->progress <= 0.0) {
        door->status.parts.door_state = 2;
        door->progress = 0.0f;
        door->speed = 0.0f;
        CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    }
}

void WorldDoor_Leaf_0159(void *node) {
    DoorObject *door = node;
    const DoorMotionConfig *cfg = door->config;

    door->status.parts.door_state = 1;
    door->progress = cfg->target_pos;
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
}

void WorldDoor_Leaf_0160(void *node) {
    DoorObject *door = node;

    door->status.parts.door_state = 2;
    door->progress = 0.0f;
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
}

s32 WorldDoor_Step_0161(void *node, void *sfx_entry) {
    DoorObject *door = node;
    DoorSfxEntry *sfx = sfx_entry;
    DoorsAndGatesDoorFigure *fig = door->figure_root;
    s32 handle;

    if (sfx->sound_id == 0) {
        return 0;
    }
    if (sfx->flags & 0x80U) {
        if (WorldGen_Math_0154(fig, fig->bound_data) == 0) {
            return 0;
        }
    }
    switch (sfx->flags & 0x0FU) {
    case DOOR_SFX_MODE_SIMPLE:
        Archive_Step_0184(sfx->sound_id);
        return 1;
    case DOOR_SFX_MODE_POS:
        Archive_Math_0176(sfx->sound_id, &fig->pos);
        return 1;
    case DOOR_SFX_MODE_HANDLE:
        handle = Archive_Step_0209(sfx->sound_id, &fig->pos);
        door->sound_handle = handle;
        if (Archive_Step_0220(handle) == 0) {
            return 0;
        }
        Archive_Math_0215(door->sound_handle, 1.0f, 0.0f);
        return 1;
    default:
        return 1;
    }
}

s32 WorldDoor_Step_0162(void *node, void *sfx_entry) {
    DoorObject *door = node;
    DoorSfxEntry *sfx = sfx_entry;
    u16 sound_id = sfx->sound_id;

    if (sound_id == 0) {
        return 0;
    }
    switch (sfx->flags & 0x0FU) {
    case DOOR_SFX_MODE_SIMPLE:
    case DOOR_SFX_MODE_POS:
        Archive_Step_0184((s32)((sound_id | 0x8000U) & 0xFFFFU));
        break;
    case DOOR_SFX_MODE_HANDLE:
        if (Archive_Step_0220(door->sound_handle) != 0) {
            Archive_Step_0211(door->sound_handle);
            door->sound_handle = 0;
        }
        break;
    default:
        break;
    }
    return 1;
}

s32 WorldDoor_Step_0163(void *node) {
    DoorObject *door = node;
    DoorSoundConfig *cfg = door->config;

    WorldDoor_Step_0161(door, &cfg->sfx_open);
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    return 0;
}

s32 WorldDoor_Step_0164(void *node) {
    DoorObject *door = node;
    DoorSoundConfig *cfg = door->config;

    WorldDoor_Step_0162(door, &cfg->sfx_open);
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    return 0;
}

s32 WorldDoor_Step_0165(void *node) {
    DoorObject *door = node;
    DoorSoundConfig *cfg = door->config;

    WorldDoor_Step_0161(door, &cfg->sfx_close);
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    return 0;
}

s32 WorldDoor_Step_0166(void *node) {
    DoorObject *door = node;
    DoorSoundConfig *cfg = door->config;

    WorldDoor_Step_0162(door, &cfg->sfx_close);
    WorldDoor_Step_0162(door, &cfg->sfx_open);
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
    return 0;
}

void WorldDoor_Step_0167(void *node) {
    DoorObject *door = node;
    DoorSoundConfig *cfg = door->config;
    DoorPlacement *placement = door->placement;
    void *stage_raw = &gWorkMem_0445;
    const s16 *stage_id = stage_raw;

    WorldDoor_Step_0161(door, &cfg->sfx_move);
    if ((*stage_id == 2) && (placement->variant_id == 3)) {
        Archive_Step_0225(0x82);
    }
    CoreObj_Leaf_0039(door->state_slots, &door->state_depth);
}

void WorldDoor_Leaf_0168(void *node) {
    DoorObject *door = node;

    door->status.parts.active = 1;
    door->action.parts.command = 0;
    CoreObj_Leaf_0044(door->state_slots, &door->state_depth, 0);
}

u8 WorldDoor_Leaf_0169(void *node) {
    DoorObject *door = node;
    const DoorHeaderConfig *cfg;

    if (door != NULL) {
        cfg = door->config;
        return cfg->state_byte;
    }
    return 0;
}

u8 WorldDoor_Leaf_0170(void *node) {
    DoorObject *door = node;

    if (door != NULL) {
        return door->status.parts.door_state;
    }
    return 0;
}

s32 WorldDoor_Leaf_0171(void *node) {
    return WorldDoor_SetCommand(node, 1);
}

s32 WorldDoor_Leaf_0172(void *node) {
    return WorldDoor_SetCommand(node, 2);
}

s32 WorldDoor_Leaf_0173(void *node) {
    return WorldDoor_SetCommand(node, 3);
}

s32 WorldDoor_Leaf_0174(void *node) {
    return WorldDoor_SetCommand(node, 4);
}

void * WorldDoor_Leaf_0175(void *node) {
    DoorObject *door = node;

    door->state_depth++;
    WorldDoor_DispatchState(door, gStaticData_1474);
    door->state_depth--;
    return NULL;
}

void * WorldDoor_Step_0176(void *node) {
    DoorObject *door = node;
    DoorPlacement *placement = door->placement;
    void *stage_raw = &gWorkMem_0445;
    const s16 *stage_id = stage_raw;
    void *table_raw = gStaticData_1473;
    DoorsAndGatesDoorStageEntry *const *stage_tables = table_raw;

    door->config = &stage_tables[*stage_id][placement->variant_id];
    WorldGen_Leaf_0039(door);
    WorldDoor_AdvanceAndDispatch(door, gStaticData_1474);
    return NULL;
}

void * WorldDoor_Step_0177(void *node) {
    DoorObject *door = node;

    if ((WorldGen_Step_0034(door, door->placement->trigger_data) != 0) && (door->status.raw != 1)) {
        door->callback(door);
        return NULL;
    }
    door->state_depth++;
    WorldDoor_DispatchState(door, gStaticData_1475);
    door->state_depth--;
    return NULL;
}

void * WorldDoor_Leaf_0178(void *node) {
    DoorObject *door = node;
    const DoorTriggerBox *box = door->config;
    void *target_raw = &gWorkMem_0460;
    const DoorTargetPos *const *target_slot = target_raw;
    const DoorTargetPos *target = *target_slot;
    f32 max_x = (f32)box->max_x;
    f32 max_y = (f32)box->max_y;
    f32 max_z = (f32)box->max_z;
    f32 min_x = (f32)box->min_x;
    f32 min_y = (f32)box->min_y;
    f32 min_z = (f32)box->min_z;
    f32 px = target->pos.x;
    f32 py;
    f32 pz;

    if (((min_x - 1.0f) < px) && (px < (max_x + 1.0f))) {
        py = target->pos.y;
        if (((min_y - 1.0f) < py) && (py < (max_y + 1.0f))) {
            pz = target->pos.z;
            if (((min_z - 1.0f) < pz) && (pz < (max_z + 1.0f))) {
                door->status.raw = 1;
                WorldDoor_AdvanceAndDispatch(door, gStaticData_1475);
            }
        }
    }
    return NULL;
}

void * WorldDoor_Leaf_0179(void *node) {
    DoorObject *door = node;
    void *gs_raw = &gGameState;
    const DoorGameStateFlagView *flag_view = gs_raw;
    const DoorGameStateCamView *cam_view = gs_raw;

    if (!(gGameState.state_field_2908 & 0x8000)) {
        if (*flag_view->flag_ptr < 0) {
            cam_view->cam_ptr->vel_x = 0.0f;
            cam_view->cam_ptr->vel_y = 0.0f;
            return NULL;
        }
        WorldDoor_AdvanceAndDispatch(door, gStaticData_1475);
    }
    return NULL;
}

void * WorldDoor_Step_0180(void *node) {
    DoorObject *door = node;
    void *gs_raw = &gGameState;
    const DoorGameStatePlayerView *player_view = gs_raw;
    DoorPlayerNode *player = player_view->player_ptr;
    s32 player_state;

    gGameState.state_field_2908 |= 0x40;
    gGameState.state_field_2908 |= 0x8;
    gGameState.state_field_2908 |= 0x80;

    player_state = player->config->state_val;
    door->action.raw = (u16)player_state;
    if ((player_state & 0xFFFF) != 0x33) {
        PlayerCore_Leaf_0088(player, 0);
        PlayerCore_Step_0105(player);
    }
    WorldDoor_AdvanceAndDispatch(door, gStaticData_1475);
    return NULL;
}

static void WorldDoor_PlayBellSfx(void) {
    Archive_Step_0225(0x81BB);
    Archive_Step_0225(0x8369);
}

static void WorldDoor_PlayGateSfx(void) {
    Archive_Step_0225(0x8188);
    Archive_Step_0225(0x8368);
}

void * WorldDoor_Leaf_0181(void *node) {
    DoorObject *door = node;
    DoorPlacement *placement = door->placement;
    void *stage_raw = &gWorkMem_0445;
    const s16 *stage_id = stage_raw;
    u16 variant;

    switch (*stage_id) {
    case DOOR_STAGE_ID_02:
        variant = placement->variant_id;
        if ((variant == 0) || (variant == 1) || (variant == 5)) {
            Archive_Step_0225(0x8136);
            variant = placement->variant_id;
        }
        if (variant == 5) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
        }
        break;
    case DOOR_STAGE_ID_06:
        variant = placement->variant_id;
        if (variant == 0) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
            variant = placement->variant_id;
        }
        if (variant == 2) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
        }
        break;
    case DOOR_STAGE_ID_07:
    case DOOR_STAGE_ID_08:
    case DOOR_STAGE_ID_19:
        if (placement->variant_id == 0) {
            Archive_Step_0225(0x829E);
        }
        break;
    case DOOR_STAGE_ID_17:
        if (placement->variant_id == 1) {
            Archive_Leaf_0236(1);
            Archive_Step_0227();
            Archive_Step_0225(0x1A9);
        }
        break;
    case DOOR_STAGE_ID_18:
        if (placement->variant_id == 0) {
            Archive_Step_0225(0x829E);
            Archive_Step_0225(0x8136);
        }
        break;
    case DOOR_STAGE_ID_20:
        variant = placement->variant_id;
        if (variant == 1) {
            Archive_Step_0225(0x829E);
            variant = placement->variant_id;
        }
        if ((variant == 2) || (variant == 3) || (variant == 4)) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
            variant = placement->variant_id;
        }
        if (variant == 1) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
        }
        break;
    case DOOR_STAGE_ID_25:
        Archive_Step_0225(0x81ED);
        break;
    case DOOR_STAGE_ID_30:
        variant = placement->variant_id;
        if (variant == 0) {
            WorldDoor_PlayBellSfx();
            variant = placement->variant_id;
        }
        if (variant == 7) {
            WorldDoor_PlayBellSfx();
        }
        break;
    case DOOR_STAGE_ID_32:
        variant = placement->variant_id;
        if (variant == 3) {
            WorldDoor_PlayBellSfx();
            variant = placement->variant_id;
        }
        if (variant == 4) {
            WorldDoor_PlayBellSfx();
        }
        break;
    case DOOR_STAGE_ID_33:
        variant = placement->variant_id;
        if (variant == 0) {
            WorldDoor_PlayGateSfx();
            variant = placement->variant_id;
        }
        if (variant == 2) {
            WorldDoor_PlayGateSfx();
            variant = placement->variant_id;
        }
        if (variant == 1) {
            WorldDoor_PlayGateSfx();
        }
        break;
    case DOOR_STAGE_ID_41:
        if (placement->variant_id == 1) {
            Archive_Step_0225(0x0A);
            door->anim_flags |= 0x80U;
        }
        break;
    case DOOR_STAGE_ID_42:
        variant = placement->variant_id;
        if (variant == 3) {
            Archive_Step_0225(0x838B);
            Archive_Step_0225(0x838C);
            Archive_Step_0225(0x838D);
            Archive_Step_0225(0x838E);
            Archive_Step_0225(0x838F);
            Archive_Step_0225(0x8390);
            Archive_Step_0225(0x8391);
            Archive_Step_0225(0x8392);
            variant = placement->variant_id;
        }
        if (variant == 10) {
            Archive_Step_0225(0x81BF);
            Archive_Step_0225(0x8172);
        }
        break;
    default:
        break;
    }

    WorldDoor_AdvanceAndDispatch(door, gStaticData_1475);
    return NULL;
}

void * WorldDoor_Leaf_0182(void *node) {
    DoorObject *door = node;
    const DoorHeaderConfig *cfg = door->config;
    u16 warp_id = cfg->warp_id;
    void *table_raw = gStaticData_1688;
    const DoorsAndGatesDoorWarpEntry *warp_table = table_raw;
    const DoorsAndGatesDoorWarpEntry *entry;
    s32 blocked;

    if (warp_id != 0) {
        entry = &warp_table[warp_id - 1];
        blocked = 0;
        if (entry->check_param != 0) {
            blocked = CoreObj_Leaf_0106(gWorkMem_0431, entry->check_param);
        }
        if (blocked == 0) {
            gWorkMem_0495 = entry->next_stage_id;
            if (entry->warp_flag == 1) {
                gGameState.state_field_2BD0 |= 0x10;
            }
        }
    }

    WorldDoor_AdvanceAndDispatch(door, gStaticData_1475);
    return NULL;
}
