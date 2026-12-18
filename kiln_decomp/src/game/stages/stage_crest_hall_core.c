/* Crest Hall stage object logic: crest door controller, time-of-day sky/chime state machine, door triggers, and XZ zone BSP lookup. */

#include "game_api.h"
#include "stages/stage_crest_hall_core.h"

static const CrestHallCrestPair sCrestHallCrestPair = {
    { 0x06014288U, 0x0018U, 0x0098U },
    { 0x060143C0U, 0x0019U, 0x0099U },
};

static void *sCrestHallController = NULL;

static CrestHallBspNode sCrestHallMainBsp[58] = {
    { 2, 0x02, 0x01, 0, 506 },
    { 0, 0x90, 0x8F, 0, -898 },
    { 0, 0x03, 0x06, 0, -863 },
    { 2, 0x04, 0x90, 0, 451 },
    { 2, 0x65, 0x05, 0, 120 },
    { 2, 0x95, 0x94, 0, 206 },
    { 0, 0x07, 0x19, 0, -219 },
    { 2, 0x08, 0x11, 0, -57 },
    { 0, 0x09, 0x0B, 0, -593 },
    { 2, 0x68, 0x0A, 0, -393 },
    { 0, 0x69, 0x67, 0, -644 },
    { 2, 0x0C, 0x6D, 0, -212 },
    { 2, 0x0E, 0x0D, 0, -269 },
    { 0, 0x6B, 0x75, 0, -478 },
    { 0, 0x0F, 0x10, 0, -396 },
    { 2, 0x68, 0x6A, 0, -393 },
    { 0, 0x76, 0x77, 0, -334 },
    { 2, 0x12, 0x15, 0, 206 },
    { 0, 0x13, 0x6D, 0, -437 },
    { 2, 0x66, 0x14, 0, -7 },
    { 2, 0x6C, 0x92, 0, 51 },
    { 2, 0x17, 0x16, 0, 335 },
    { 0, 0x91, 0x8F, 0, -650 },
    { 0, 0x94, 0x18, 0, -754 },
    { 0, 0x92, 0x93, 0, -704 },
    { 2, 0x1A, 0x2A, 0, -57 },
    { 0, 0x1B, 0x22, 0, 175 },
    { 2, 0x1C, 0x1D, 0, -640 },
    { 0, 0x79, 0x7E, 0, -23 },
    { 2, 0x1E, 0x6D, 0, -183 },
    { 2, 0x1F, 0x7C, 0, -262 },
    { 2, 0x20, 0x7B, 0, -361 },
    { 2, 0x21, 0x7A, 0, -412 },
    { 0, 0x78, 0x7D, 0, -157 },
    { 2, 0x23, 0x26, 0, -377 },
    { 0, 0x24, 0x82, 0, 445 },
    { 2, 0x7F, 0x25, 0, -640 },
    { 2, 0x80, 0x81, 0, -538 },
    { 0, 0x27, 0x84, 0, 752 },
    { 0, 0x28, 0x83, 0, 690 },
    { 2, 0x88, 0x29, 0, -242 },
    { 2, 0x87, 0x86, 0, -143 },
    { 0, 0x2B, 0x8C, 0, 914 },
    { 0, 0x2C, 0x35, 0, 326 },
    { 2, 0x2D, 0x74, 0, 354 },
    { 2, 0x2E, 0x73, 0, 255 },
    { 2, 0x2F, 0x70, 0, 209 },
    { 0, 0x6D, 0x30, 0, -206 },
    { 0, 0x31, 0x86, 0, 269 },
    { 2, 0x32, 0x33, 0, -7 },
    { 0, 0x6E, 0x89, 0, 145 },
    { 0, 0x34, 0x6F, 0, 93 },
    { 2, 0x72, 0x71, 0, 110 },
    { 2, 0x36, 0x37, 0, 77 },
    { 0, 0x86, 0x85, 0, 500 },
    { 2, 0x8A, 0x38, 0, 149 },
    { 2, 0x8B, 0x39, 0, 199 },
    { 2, 0x8D, 0x8E, 0, 275 },
};

static CrestHallBspNode sCrestHallSubBspA[14] = {
    { 2, 0x70, 0x01, 0, -95 },
    { 2, 0x04, 0x0D, 0, 41 },
    { 0, 0x71, 0x03, 0, -369 },
    { 0, 0x69, 0x6A, 0, -340 },
    { 0, 0x72, 0x05, 0, -369 },
    { 0, 0x08, 0x06, 0, -292 },
    { 2, 0x6E, 0x07, 0, -58 },
    { 2, 0x0C, 0x6C, 0, -10 },
    { 2, 0x6F, 0x09, 0, -49 },
    { 2, 0x0A, 0x0B, 0, -19 },
    { 0, 0x67, 0x66, 0, -340 },
    { 0, 0x68, 0x6B, 0, -340 },
    { 0, 0x65, 0x6D, 0, -244 },
    { 2, 0x02, 0x73, 0, 77 },
};

static CrestHallBspNode sCrestHallSubBspB[13] = {
    { 2, 0x01, 0x70, 0, 31 },
    { 2, 0x02, 0x04, 0, -110 },
    { 0, 0x03, 0x71, 0, 437 },
    { 0, 0x6A, 0x69, 0, 408 },
    { 0, 0x05, 0x72, 0, 437 },
    { 0, 0x06, 0x08, 0, 360 },
    { 2, 0x07, 0x6E, 0, -10 },
    { 2, 0x6C, 0x0C, 0, -58 },
    { 2, 0x09, 0x6F, 0, -19 },
    { 2, 0x0B, 0x0A, 0, -49 },
    { 0, 0x66, 0x67, 0, 408 },
    { 0, 0x6B, 0x68, 0, 408 },
    { 0, 0x6D, 0x65, 0, 312 },
};

static CrestHallBspNode sCrestHallSubBspC[9] = {
    { 2, 0x01, 0x66, 0, -433 },
    { 0, 0x65, 0x02, 0, 507 },
    { 0, 0x03, 0x67, 0, 818 },
    { 2, 0x04, 0x6D, 0, -577 },
    { 0, 0x08, 0x05, 0, 624 },
    { 0, 0x06, 0x68, 0, 762 },
    { 0, 0x07, 0x69, 0, 700 },
    { 2, 0x6A, 0x6D, 0, -647 },
    { 0, 0x6C, 0x6B, 0, 560 },
};

static void CrestHall_DispatchState(u8 state, void *node) {
    switch (state) {
    case CREST_HALL_STATE_SPAWN_DOOR:
        StageCrestHall_Step_0002(node);
        break;
    case CREST_HALL_STATE_INIT_CRESTS:
        StageCrestHall_Step_0003(node);
        break;
    case CREST_HALL_STATE_UPDATE_CRESTS:
        StageCrestHall_Step_0004(node);
        break;
    case CREST_HALL_STATE_SYNC_TIME_PHASE:
        StageCrestHall_Step_0008(node);
        break;
    case CREST_HALL_STATE_DISPATCH_CHIME:
        StageCrestHall_Leaf_0009(node);
        break;
    case CREST_HALL_STATE_CHIME_DAWN:
        StageCrestHall_Step_0010(node);
        break;
    case CREST_HALL_STATE_CHIME_MORNING:
        StageCrestHall_Step_0011(node);
        break;
    case CREST_HALL_STATE_CHIME_DUSK:
        StageCrestHall_Step_0012(node);
        break;
    case CREST_HALL_STATE_CHIME_NIGHT:
        StageCrestHall_Step_0013(node);
        break;
    default:
        break;
    }
}

static CrestHallFigureNode *CrestHall_CreateCrestFigure(
    CrestHallCtrlObj *ctrl, u32 model_offset, CrestHallFigureNode **out_slot) {
    CrestHallFigureNode *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *offset_ptr = NULL;

    *out_slot = fig;
    if (fig == NULL) {
        ctrl->callback(ctrl);
        return NULL;
    }

    fig->segment_base = gGameState.state_field_2B14;
    fig->render_flags |= 0x800U;
    fig->render_flags |= 0x100U;
    fig->model_offset = model_offset;
    memcpy(&offset_ptr, &model_offset,
           sizeof(model_offset) < sizeof(offset_ptr) ? sizeof(model_offset) : sizeof(offset_ptr));
    fig->model_data = WorldGen_Step_0104(offset_ptr, gGameState.state_field_2B14, 8);
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(u32));
    WorldGen_Leaf_0036(ctrl, fig);
    return fig;
}

static s32 CrestHall_CheckEventFlag(u16 flag_id) {
    if (flag_id == 0) {
        return 0;
    }
    return CoreObj_Leaf_0106(gWorkMem_0431, flag_id);
}

static void CrestHall_UpdateFigureVisibility(CrestHallFigureNode *fig, u16 flag_id) {
    if (CrestHall_CheckEventFlag(flag_id) != 0) {
        fig->type_flags &= 0x7FFFU;
    } else {
        fig->type_flags |= CVL_FLAG_HIGH_BIT16;
    }
}

static s32 CrestHall_WaitAndEnsureArchive(CrestHallClockObj *clock_obj, u16 archive_id) {
    if (clock_obj->delay_timer < 0x78) {
        clock_obj->delay_timer++;
        return 0;
    }
    if (Archive_Step_0136(archive_id) == 0) {
        Archive_Step_0184(archive_id);
    }
    return 1;
}

static CrestHallActorPos *CrestHall_GetPlayerActor(void) {
    CrestHallActorPos *actor = NULL;
    memcpy(&actor, &gWorkMem_0460,
           sizeof(actor) < sizeof(gWorkMem_0460) ? sizeof(actor) : sizeof(gWorkMem_0460));
    return actor;
}

void *StageCrestHall_Leaf_0001(void *node) {
    CrestHallCtrlObj *ctrl = node;
    s16 depth = ctrl->state_depth + 1;
    CrestHallStateSlot *slot = &ctrl->state_slots[depth];

    ctrl->state_depth = depth;
    slot->step++;
    CrestHall_DispatchState(slot->state, node);
    ctrl->state_depth--;
    return NULL;
}

void *StageCrestHall_Step_0002(void *node) {
    CrestHallCtrlObj *ctrl = node;
    CrestHallDoorSpawnData *spawn = WorldGen_Step_0137(0x1B8, 0x14);
    CrestHallStateSlot *slot;

    if (spawn != NULL && spawn->door_fig != NULL) {
        ctrl->door_fig = spawn->door_fig;
        CoreObj_Leaf_0039(ctrl->state_slots, &ctrl->state_depth);
        slot = &ctrl->state_slots[ctrl->state_depth];
        slot->step++;
        CrestHall_DispatchState(slot->state, node);
    }
    return NULL;
}

void StageCrestHall_Step_0003(void *node) {
    CrestHallCtrlObj *ctrl = node;

    ctrl->crest_pair = &sCrestHallCrestPair;
    if (CrestHall_CreateCrestFigure(ctrl, ctrl->crest_pair->left.model_offset, &ctrl->left_fig) == NULL) {
        return;
    }
    if (CrestHall_CreateCrestFigure(ctrl, ctrl->crest_pair->right.model_offset, &ctrl->right_fig) == NULL) {
        return;
    }

    ctrl->saved_callback = ctrl->callback;
    ctrl->callback = StageCrestHall_Leaf_0006;
    StageCrestHall_Leaf_0005(ctrl);
    sCrestHallController = ctrl;
    WorldGen_Leaf_0039(ctrl);
    CoreObj_Leaf_0039(ctrl->state_slots, &ctrl->state_depth);
}

s32 StageCrestHall_Step_0004(void *node) {
    CrestHallCtrlObj *ctrl = node;
    CrestHallFigureNode *left_fig = ctrl->left_fig;
    CrestHallFigureNode *right_fig = ctrl->right_fig;
    CrestHallFigureNode *door_fig;

    if (WorldGen_Step_0034(ctrl, &ctrl->door_extra->state_bytes) != 0) {
        ctrl->callback(ctrl);
        return 0;
    }

    memcpy(&left_fig->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&left_fig->fog_color, &gGameState.state_field_007C, sizeof(u32));
    memcpy(&right_fig->ambient_color, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&right_fig->fog_color, &gGameState.state_field_007C, sizeof(u32));
    StageCrestHall_Leaf_0005(ctrl);

    door_fig = ctrl->door_fig;
    if (door_fig->type_flags != 0) {
        left_fig->frame_id = door_fig->frame_id;
        right_fig->frame_id = door_fig->frame_id;
        return 0;
    }

    ctrl->callback(ctrl);
    return 0;
}

void StageCrestHall_Leaf_0005(void *node) {
    CrestHallCtrlObj *ctrl = node;

    CrestHall_UpdateFigureVisibility(ctrl->left_fig, ctrl->crest_pair->left.flag_id);
    CrestHall_UpdateFigureVisibility(ctrl->right_fig, ctrl->crest_pair->right.flag_id);
}

void StageCrestHall_Leaf_0006(void *node) {
    CrestHallCtrlObj *ctrl = node;

    sCrestHallController = NULL;
    ctrl->saved_callback(node);
}

void *StageCrestHall_Leaf_0007(void *node) {
    CrestHallClockObj *clock_obj = node;
    s16 depth = clock_obj->state_depth + 1;
    s32 half_day = (gGameState.state_field_285C * 7 + gGameState.state_field_285E + 1) & 1;
    s32 ticks = (half_day * 0x278D00) +
                (gGameState.state_field_2860 * 0x1A5E0) +
                (gGameState.state_field_2862 * 0x708) +
                (gGameState.state_field_2864 * 0x1E);
    CrestHallStateSlot *slot = &clock_obj->state_slots[depth];

    clock_obj->time_value = ticks / 100;
    clock_obj->state_depth = depth;
    slot->step++;
    CrestHall_DispatchState((u8)(slot->state + 3), node);
    clock_obj->state_depth--;
    return NULL;
}

s32 StageCrestHall_Step_0008(void *node) {
    CrestHallClockObj *clock_obj = node;
    s32 time_val;

    CoreObj_Leaf_0039(clock_obj->state_slots, &clock_obj->state_depth);
    time_val = clock_obj->time_value;
    clock_obj->delay_timer = 0;

    if (time_val < 0x14BE) {
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x133);
    } else if (time_val < 0x4B96) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(clock_obj->state_slots, &clock_obj->state_depth, 1);
    } else if (time_val < 0x79FE) {
        gWorkMem_0480 = 1;
        Archive_Step_0184(0x134);
        CoreObj_Leaf_0047(clock_obj->state_slots, &clock_obj->state_depth, 2);
    } else if (time_val < 0xB0D6) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(clock_obj->state_slots, &clock_obj->state_depth, 3);
    } else {
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x133);
    }

    return WorldGen_Leaf_0039(node);
}

void *StageCrestHall_Leaf_0009(void *node) {
    CrestHallClockObj *clock_obj = node;
    s16 depth = clock_obj->state_depth + 1;
    CrestHallStateSlot *slot = &clock_obj->state_slots[depth];

    clock_obj->state_depth = depth;
    slot->step++;
    CrestHall_DispatchState((u8)(slot->state + 5), node);
    clock_obj->state_depth--;
    return NULL;
}

void StageCrestHall_Step_0010(void *node) {
    CrestHallClockObj *clock_obj = node;
    s32 time_val;

    if (CrestHall_WaitAndEnsureArchive(clock_obj, 0x133U) == 0) {
        return;
    }

    time_val = clock_obj->time_value;
    if (time_val < 0xB0D6 && time_val >= 0x14BF) {
        clock_obj->delay_timer = 0;
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x3E9);
        CoreObj_Leaf_0039(clock_obj->state_slots, &clock_obj->state_depth);
    }
}

void StageCrestHall_Step_0011(void *node) {
    CrestHallClockObj *clock_obj = node;

    if (CrestHall_WaitAndEnsureArchive(clock_obj, 0x132U) == 0) {
        return;
    }

    if (clock_obj->time_value >= 0x4B97) {
        clock_obj->delay_timer = 0;
        gWorkMem_0480 = 1;
        Archive_Step_0184(0x3E7);
        CoreObj_Leaf_0039(clock_obj->state_slots, &clock_obj->state_depth);
    }
}

void StageCrestHall_Step_0012(void *node) {
    CrestHallClockObj *clock_obj = node;

    if (CrestHall_WaitAndEnsureArchive(clock_obj, 0x134U) == 0) {
        return;
    }

    if (clock_obj->time_value >= 0x79FF) {
        clock_obj->delay_timer = 0;
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x3EA);
        CoreObj_Leaf_0039(clock_obj->state_slots, &clock_obj->state_depth);
    }
}

void StageCrestHall_Step_0013(void *node) {
    CrestHallClockObj *clock_obj = node;

    if (CrestHall_WaitAndEnsureArchive(clock_obj, 0x132U) == 0) {
        return;
    }

    if (clock_obj->time_value >= 0xB0D7) {
        clock_obj->delay_timer = 0;
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x3E6);
        CoreObj_Leaf_0044(clock_obj->state_slots, &clock_obj->state_depth, 0);
    }
}

s32 StageCrestHall_Leaf_0014(void) {
    CrestHallTargetObj *target = CoreObj_Step_0056(0x20F2);
    CrestHallActorPos *player_actor;
    CrestHallActorPos *target_actor;
    Vec3f diff;
    f32 dist_sq;

    if (target == NULL) {
        return 0;
    }

    target_actor = target->actor_pos;
    if (target_actor == NULL) {
        return 0;
    }

    player_actor = CrestHall_GetPlayerActor();
    Archive_Leaf_0096(&diff, &player_actor->pos, &target_actor->pos);
    dist_sq = (diff.z * diff.z) + ((diff.x * diff.x) + (diff.y * diff.y));
    if (1225.0f < dist_sq) {
        return 0;
    }
    return 1;
}

s32 StageCrestHall_Leaf_0015(s32 unused) {
    CrestHallActorPos *player_actor = CrestHall_GetPlayerActor();

    (void)unused;
    if (505.0f <= player_actor->pos.z) {
        return 1;
    }
    return 0;
}

s32 StageCrestHall_Leaf_0016(s32 unused) {
    CrestHallActorPos *player_actor = CrestHall_GetPlayerActor();

    (void)unused;
    if (505.0f <= player_actor->pos.z && -565.0f <= player_actor->pos.x) {
        return 1;
    }
    return 0;
}

s32 StageCrestHall_Leaf_0017(s32 unused) {
    (void)unused;
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x94) != 0) {
        return 0;
    }
    return 1;
}

s32 StageCrestHall_Leaf_0018(s32 unused) {
    (void)unused;
    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x94) == 0) {
        s16 state_val = 0;

        memcpy(&state_val, &gWorkMem_0446, sizeof(state_val));
        if (state_val == 1) {
            return 0;
        }
    }
    return 1;
}

s32 StageCrestHall_Leaf_0019(s32 unused) {
    CrestHallActorPos *player_actor = CrestHall_GetPlayerActor();

    (void)unused;
    if (player_actor->pos.z <= -540.0f && player_actor->pos.x <= 330.0f) {
        return 1;
    }
    return 0;
}

s32 StageCrestHall_Step_0020(void *node) {
    CrestHallDoorObj *door = node;
    CrestHallDoorParam *door_param = door->door_param;
    CrestHallCtrlObj *ctrl = sCrestHallController;
    const CrestHallCrestPair *pair;
    s32 left_triggered = 0;
    s32 right_triggered = 0;

    if (ctrl == NULL) {
        return 1;
    }

    pair = ctrl->crest_pair;
    if (UiMenu_Leaf_0059(pair->left.text_id) != 0) {
        UiMenu_Leaf_0058(pair->left.text_id, 1);
        Bitset_SetBit(gWorkMem_0431, pair->left.flag_id);
        left_triggered = 1;
    }

    if (UiMenu_Leaf_0059(pair->right.text_id) != 0) {
        UiMenu_Leaf_0058(pair->right.text_id, 1);
        Bitset_SetBit(gWorkMem_0431, pair->right.flag_id);
        right_triggered = 1;
    }

    if (right_triggered == 1 && left_triggered == 1) {
        door_param->door_mode = 0xD;
        door_param->door_state = 0x15;
    } else if (left_triggered == 1) {
        door_param->door_mode = 0xD;
        door_param->door_state = 0x13;
    } else if (right_triggered == 1) {
        door_param->door_mode = 0xD;
        door_param->door_state = 0x14;
    } else if (CrestHall_CheckEventFlag(pair->left.flag_id) != 0 &&
               CrestHall_CheckEventFlag(pair->right.flag_id) != 0) {
        door_param->door_mode = 0;
        door_param->door_state = 0;
    } else if (CrestHall_CheckEventFlag(pair->left.flag_id) != 0 ||
               CrestHall_CheckEventFlag(pair->right.flag_id) != 0) {
        door_param->door_mode = 0xD;
        door_param->door_state = 0x12;
    } else {
        door_param->door_mode = 0xC;
        door_param->door_state = 0x11;
    }

    if (CrestHall_CheckEventFlag(pair->left.flag_id) != 0 &&
        CrestHall_CheckEventFlag(pair->right.flag_id) != 0) {
        return 0;
    }
    return 1;
}

s32 StageCrestHall_Step_0021(void *node) {
    CrestHallDoorObj *door = node;
    CrestHallDoorParam *door_param = door->door_param;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x91) != 0 && CoreObj_Leaf_0106(gWorkMem_0431, 0x92) == 0) {
        door_param->door_state = 9;
        return 1;
    }
    return WorldDoor_Step_0099(node);
}

s32 StageCrestHall_Step_0022(void *node) {
    CrestHallDoorObj *door = node;
    CrestHallDoorParam *door_param = door->door_param;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x93) != 0 && CoreObj_Leaf_0106(gWorkMem_0431, 0x94) == 0) {
        if (StageCrestHall_Leaf_0014() == 0) {
            door_param->door_state = 0xE;
            return 1;
        }
    }
    return WorldDoor_Step_0099(node);
}

s32 StageCrestHall_Step_0023(void *node) {
    CrestHallDoorObj *door = node;
    CrestHallDoorParam *door_param = door->door_param;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x93) != 0 && CoreObj_Leaf_0106(gWorkMem_0431, 0x94) == 0) {
        door_param->door_state = 0xE;
        return 1;
    }
    return WorldDoor_Step_0099(node);
}

s32 StageCrestHall_Step_0024(void *node) {
    CrestHallDoorObj *door = node;
    CrestHallDoorParam *door_param = door->door_param;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x94) != 0) {
        door_param->door_state = 0xD;
        return 1;
    }
    return WorldDoor_Step_0099(node);
}

void *StageCrestHall_Math_0025(void *pos_ptr, void *out_zone_ptr, void *out_leaf_ptr, void *out_subleaf_ptr) {
    s16 *out_zone = out_zone_ptr;
    s16 *out_leaf = out_leaf_ptr;
    s16 *out_subleaf = out_subleaf_ptr;
    s16 zone;
    s16 leaf = 0;

    StageCrestHall_Leaf_0026(pos_ptr, sCrestHallMainBsp, &leaf);

    if (leaf < 2) {
        zone = 0;
    } else if (leaf < 0x11) {
        zone = 1;
    } else if (leaf < 0x2B) {
        zone = 2;
    } else if (leaf < 0x2D) {
        zone = 3;
    } else {
        zone = 4;
    }

    switch (leaf) {
    case CREST_HALL_LEAF_SUB_A:
        StageCrestHall_Leaf_0026(pos_ptr, sCrestHallSubBspA, out_subleaf);
        break;
    case CREST_HALL_LEAF_SUB_C:
        StageCrestHall_Leaf_0026(pos_ptr, sCrestHallSubBspC, out_subleaf);
        break;
    case CREST_HALL_LEAF_SUB_B:
        StageCrestHall_Leaf_0026(pos_ptr, sCrestHallSubBspB, out_subleaf);
        break;
    default:
        *out_subleaf = 0;
        break;
    }

    *out_zone = zone;
    *out_leaf = leaf;
    return NULL;
}

s32 StageCrestHall_Leaf_0026(void *pos_ptr, void *tree_ptr, void *out_leaf_ptr) {
    const Vec3f *pos = pos_ptr;
    const CrestHallBspNode *nodes = tree_ptr;
    s16 *out_leaf = out_leaf_ptr;
    s16 px = (s16)pos->x;
    s16 pz = (s16)pos->z;
    u8 idx = 0;

    do {
        const CrestHallBspNode *node = &nodes[idx];
        s16 coord = (node->axis == 0) ? px : pz;

        if (coord < node->threshold) {
            idx = node->left_child;
        } else {
            idx = node->right_child;
        }
    } while (idx < 0x64);

    *out_leaf = (s16)(idx - 0x64);
    return 0;
}
