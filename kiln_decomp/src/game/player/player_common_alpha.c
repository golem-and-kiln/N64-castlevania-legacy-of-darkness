/* Player state-machine dispatchers, stage camera hooks, and movement updates. */
#include "game_api.h"
#include "player/player_common_alpha.h"

typedef void *(*PlayerStateHandler)(void *node);
typedef void (*StageHookFn)(void);

static void *PlayerCore_DispatchState(void *node, void *table_raw) {
    PlayerObjectNode *obj = node;
    const PlayerStateHandler *table = table_raw;
    s16 depth = obj->state_depth + 1;
    PlayerStateEntry *entry = &obj->state_stack[depth];
    void *result;

    obj->state_depth = depth;
    entry->step++;
    result = table[entry->index](obj);
    obj->state_depth--;
    return result;
}

static void PlayerCore_WritePtrGlobal(void *dst, void *ptr) {
    memcpy(dst, &ptr, sizeof(u32));
}

static PlayerCameraFig *PlayerCore_ReadCameraFig(const void *src) {
    PlayerCameraFig *fig = NULL;

    memcpy(&fig, src, sizeof(u32));
    return fig;
}

void *PlayerCore_Leaf_0027(void *node) {
    void *raw = &gStaticData_1612;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Leaf_0028(void *node) {
    PlayerObjectNode *obj = node;

    Archive_Step_0184(0x408);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Leaf_0029(void *node) {
    void *raw = &gStaticData_1613;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Leaf_0030(void *node) {
    PlayerObjectNode *obj = node;

    if (gWorkMem_0494 == 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void PlayerCore_Leaf_0031(void *node) {
    PlayerObjectNode *obj = node;

    Archive_Step_0184(0x1ED);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Leaf_0032(void *node) {
    void *raw = &gStaticData_1614;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Step_0033(void *node) {
    PlayerObjectNode *obj = node;

    if (Archive_Step_0136(0x1BB) == 0) {
        Archive_Step_0184(0x1BB);
    }
    if (Archive_Step_0136(0x369) == 0) {
        Archive_Step_0184(0x369);
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Leaf_0034(void *node) {
    void *raw = &gStaticData_1615;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Step_0035(void *node) {
    PlayerObjectNode *obj = node;

    if (Archive_Step_0136(0x188) == 0) {
        Archive_Step_0184(0x188);
    }
    if (Archive_Step_0136(0x368) == 0) {
        Archive_Step_0184(0x368);
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Leaf_0036(void *node) {
    void *raw = &gStaticData_1616;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Math_0037(s32 unused) {
    PlayerCameraFig *fig = NULL;
    f64 pos_x;
    f64 pos_z;

    (void)unused;
    memcpy(&fig, &gWorkMem_0460, sizeof(u32));
    pos_x = fig->primary_pos.x;
    if ((pos_x < -222.0) && (pos_x > -688.0)) {
        pos_z = fig->primary_pos.z;
        if ((pos_z < -286.0) && (pos_z > -989.0)) {
            if (Archive_Step_0136(0x188) == 0) {
                Archive_Step_0184(0x188);
            }
            if (Archive_Step_0136(0x368) == 0) {
                Archive_Step_0184(0x368);
            }
            return;
        }
    }

    if (Archive_Step_0136(0x188) != 0) {
        Archive_Step_0184(0x8188);
    }
    if (Archive_Step_0136(0x368) != 0) {
        Archive_Step_0184(0x8368);
    }
}

void *PlayerCore_Leaf_0038(void *node) {
    void *raw = &gStaticData_1617;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Step_0039(void *node) {
    PlayerObjectNode *obj = node;

    if (Archive_Step_0136(0x188) == 0) {
        Archive_Step_0184(0x188);
    }
    Archive_Step_0184(0x3EC);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Leaf_0040(void *node) {
    void *raw = &gStaticData_1619;

    return PlayerCore_DispatchState(node, raw);
}

void *PlayerCore_Leaf_0041(void *node) {
    PlayerObjectNode *obj = node;
    void *raw = &gStaticData_1619;
    const PlayerStateHandler *table = raw;
    PlayerStateEntry *entry;
    u16 mode;

    memcpy(&mode, &gWorkMem_0445, sizeof(mode));
    switch (mode) {
    case PLAYER_HOOK_MODE_00:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, &gStageOvlData_061);
        break;
    case PLAYER_HOOK_MODE_03:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, &gStageOvlData_010);
        break;
    case PLAYER_HOOK_MODE_04:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, &gStageOvlData_021);
        break;
    case PLAYER_HOOK_MODE_05:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, &gStageOvlData_038);
        break;
    case PLAYER_HOOK_MODE_06:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, &gStageOvlData_003);
        break;
    default:
        PlayerCore_WritePtrGlobal(&gStaticData_1618, NULL);
        Archive_Step_0184(0x8133);
        Archive_Step_0184(0x8134);
        Archive_Step_0184(0x8132);
        Archive_Step_0184(0x83E9);
        Archive_Step_0184(0x83EA);
        Archive_Step_0184(0x83E6);
        Archive_Step_0184(0x83E7);
        obj->callback(obj);
        return NULL;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    entry = &obj->state_stack[obj->state_depth];
    entry->step++;
    return table[entry->index](obj);
}

void PlayerCore_Leaf_0042(void) {
    StageHookFn fn = NULL;

    memcpy(&fn, &gStaticData_1618, sizeof(u32));
    fn();
}

void PlayerCore_Step_0043(void *node, void *target) {
    PlayerObjectNode *obj = node;
    PlayerWork *work = obj->work;

    Archive_Leaf_0097(&work->look_pos, target);
    PlayerCore_Step_0191(work->target_obj, target);
}

void PlayerCore_Step_0044(void *node, void *target) {
    PlayerObjectNode *obj = node;
    PlayerWork *work = obj->work;

    Archive_Leaf_0097(&work->look_pos, target);
    PlayerCore_Step_0193(work->target_obj, target);
}

s32 PlayerCore_Step_0045(void *node, s32 stage_id) {
    PlayerObjectNode *obj = node;
    PlayerWork *work = obj->work;
    PlayerObjectNode *sub_obj;

    switch (stage_id) {
    case PLAYER_STAGE_ID_00:
    case PLAYER_STAGE_ID_01:
    case PLAYER_STAGE_ID_02:
    case PLAYER_STAGE_ID_03:
    case PLAYER_STAGE_ID_34:
    case PLAYER_STAGE_ID_51:
        return 1;
    case PLAYER_STAGE_ID_08:
        StageCrystalCavern_Math_0022(node);
        return 1;
    case PLAYER_STAGE_ID_09:
        StageCrystalCavern_Math_0024(node);
        return 1;
    case PLAYER_STAGE_ID_10:
        StageCrystalCavern_Math_0026(node);
        return 1;
    case PLAYER_STAGE_ID_11:
        StageFinalStairway_Math_0039(node);
        return 1;
    case PLAYER_STAGE_ID_12:
        StageFinalStairway_Math_0041(node);
        return 1;
    case PLAYER_STAGE_ID_13:
        StageBossCamera_Math_0003(node);
        return 1;
    case PLAYER_STAGE_ID_16:
        StageMazeGarden_Math_0006(node);
        return 1;
    case PLAYER_STAGE_ID_17:
        StageMonsyoBridge_Step_0106(node);
        return 1;
    case PLAYER_STAGE_ID_18:
        StageCastleGate_Math_0048(node);
        return 1;
    case PLAYER_STAGE_ID_19:
        StageDraculaCoffin_Math_0021(node);
        return 1;
    case PLAYER_STAGE_ID_20:
        StageDestructWall_Step_0010(node);
        return 1;
    case PLAYER_STAGE_ID_21:
        StageOuterWall_Math_0118(node);
        return 1;
    case PLAYER_STAGE_ID_22:
        StageCrateWarehouse_Math_0049(node);
        return 1;
    case PLAYER_STAGE_ID_23:
        StageSawBoss_Math_0074(node);
        return 1;
    case PLAYER_STAGE_ID_24:
        StageCrestHall_Math_0044(node);
        return 1;
    case PLAYER_STAGE_ID_25:
        StageFinalStairway_Math_0043(node);
        return 1;
    case PLAYER_STAGE_ID_26:
        StageEventGate_Math_0003(node);
        return 1;
    case PLAYER_STAGE_ID_27:
        StageDestructWall_Step_0014(node);
        return 1;
    case PLAYER_STAGE_ID_28:
        StageOuterWall_Math_0121(node);
        return 1;
    case PLAYER_STAGE_ID_29:
        StageClockTower_Math_0221(node);
        return 1;
    case PLAYER_STAGE_ID_30:
        StageOuterWall_Math_0124(node);
        return 1;
    case PLAYER_STAGE_ID_31:
        StageOuterWall_Math_0127(node);
        return 1;
    case PLAYER_STAGE_ID_32:
        StageFinalStairway_Math_0049(node);
        return 1;
    case PLAYER_STAGE_ID_33:
        StageMonsyoBridge_Math_0123(node);
        return 1;
    case PLAYER_STAGE_ID_48:
        sub_obj = work->target_obj;
        sub_obj->work->active_flag = 4;
        PlayerCore_Step_0173(node);
        return 1;
    case PLAYER_STAGE_ID_49:
        sub_obj = work->target_obj;
        sub_obj->work->active_flag = 3;
        PlayerCore_Step_0174(node);
        return 1;
    case PLAYER_STAGE_ID_50:
        PlayerCore_Math_0180(node);
        return 1;
    default:
        return 0;
    }
}

u32 PlayerCore_Leaf_0046(void *node) {
    PlayerObjectNode *obj = node;

    return (u32)(obj->work->flags >> 4) & 1U;
}

void *PlayerCore_Leaf_0047(void *node) {
    void *raw = &gStaticData_1630;

    return PlayerCore_DispatchState(node, raw);
}

void PlayerCore_Math_0048(void *node) {
    PlayerObjectNode *obj = node;
    PlayerWork *work;
    u16 zero16 = 0;

    if (gGameState.state_field_2B6C != 0) {
        obj->callback(obj);
        return;
    }

    memcpy(&gGameState.state_field_2B6C, &node, sizeof(gGameState.state_field_2B6C));
    work = CoreObj_Step_0067(obj, 0, 0x588, 0);
    PlayerCore_Math_0049(obj);

    work->flags &= (u8)~0x80U;
    work->flags |= 0x40U;
    work->root_fig = PlayerCore_ReadCameraFig(&gStaticData_1622);
    work->flags &= (u8)~0x20U;
    work->target_mode = 0x31;
    work->current_mode = 0;
    work->flags |= 0x10U;

    work->max_bounds.x = 9.0f;
    work->min_bounds.x = 9.0f;
    work->max_bounds.y = 60.0f;
    work->min_bounds.y = 60.0f;
    work->max_bounds.z = 65.0f;
    work->min_bounds.z = 65.0f;
    work->eye_pos.z = 100.0f;
    work->speed_scale = 1.0f;
    work->aux_handle = PlayerCore_Math_0165();

    memcpy(&gWorkMem_0466, &zero16, sizeof(zero16));
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void *PlayerCore_Math_0049(void *node) {
    PlayerObjectNode *obj = node;
    PlayerCameraFig *figs[9];
    void *work42;
    void *result = NULL;
    s32 i;

    figs[0] = CoreObj_Step_0124(0x40, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1620, figs[0]);

    figs[4] = CoreObj_Step_0124(0x40, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1624, figs[4]);

    figs[8] = CoreObj_Step_0124(0x40, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1628, figs[8]);

    figs[2] = CoreObj_Step_0124(0x80, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1622, figs[2]);
    figs[2]->flags |= 0x60U;

    figs[1] = CoreObj_Step_0124(0x80, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1621, figs[1]);
    figs[1]->flags |= 0x60U;

    figs[3] = CoreObj_Step_0124(0x80, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1623, figs[3]);
    figs[3]->flags |= 0x60U;

    figs[5] = CoreObj_Step_0124(0x40, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1625, figs[5]);
    figs[5]->flags |= 0x60U;

    figs[6] = CoreObj_Step_0124(0x80, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1626, figs[6]);
    figs[6]->flags |= 0x60U;

    figs[7] = CoreObj_Step_0124(0x80, 0);
    PlayerCore_WritePtrGlobal(&gStaticData_1627, figs[7]);
    figs[7]->flags |= 0x60U;

    for (i = 0; i < 9; i++) {
        figs[i]->primary_pos.z = 1000.0f;
    }

    obj->base_fig = figs[0];
    work42 = NULL;
    memcpy(&work42, &gWorkMem_0042, sizeof(u32));
    for (i = 0; i < 9; i++) {
        result = CoreObj_Leaf_0127(figs[i], work42);
    }
    return result;
}

void PlayerCore_Step_0050(void *node) {
    u32 flags447 = 0;
    s32 busy_val;
    PlayerCameraFig *fig_a;
    PlayerCameraFig *fig_b;
    PlayerCameraFig *fig_c;

    memcpy(&flags447, &gWorkMem_0447, sizeof(u32));
    if ((flags447 & 0x10000000U) != 0U) {
        busy_val = 1;
        memcpy(&gStaticData_1586, &busy_val, sizeof(gStaticData_1586));
        PlayerCore_Step_0114();
        if ((gWorkMem_0496 & 1) != 0) {
            PlayerCore_Math_0052(node);
        } else {
            PlayerCore_Step_0051(node);
        }
        PlayerCore_Math_0061(node);
        busy_val = 0;
        memcpy(&gStaticData_1586, &busy_val, sizeof(gStaticData_1586));

        fig_a = PlayerCore_ReadCameraFig(&gStaticData_1621);
        fig_b = PlayerCore_ReadCameraFig(&gStaticData_1622);
        fig_c = PlayerCore_ReadCameraFig(&gStaticData_1623);

        Archive_Leaf_0097(&fig_a->primary_pos, &fig_b->primary_pos);
        Archive_Leaf_0097(&fig_a->secondary_pos, &fig_b->secondary_pos);
        Archive_Leaf_0097(&fig_c->primary_pos, &fig_b->primary_pos);
        Archive_Leaf_0097(&fig_c->secondary_pos, &fig_b->secondary_pos);
    }
}

void PlayerCore_Step_0051(void *node) {
    PlayerObjectNode *obj = node;
    PlayerWork *work = obj->work;
    PlayerCameraFig *fig_main;
    Vec3f delta;
    s32 target_mode;
    s32 prev_mode;

    if (gGameState.state_field_295C == 0) {
        return;
    }

    work->target_obj = NULL;
    memcpy(&work->target_obj, &gGameState.state_field_2B70, sizeof(gGameState.state_field_2B70));
    if (work->target_obj == NULL) {
        return;
    }

    target_mode = work->target_mode;
    prev_mode = work->current_mode;
    work->current_mode = target_mode;
    work->flags = (u8)((((prev_mode != target_mode) ? 0x10U : 0U)) | (work->flags & (u8)~0x10U));

    PlayerCore_Step_0062(obj);
    PlayerCore_Leaf_0064(obj);
    PlayerCore_Step_0192(work->target_obj, &work->look_pos);
    Camera_Step_0030(obj, 0);

    if (work->active_flag != 0) {
        Archive_Leaf_0106(&work->velocity, 0.0f, 0.0f, 0.0f);
        PlayerCore_Step_0053(obj);
    } else if (work->snap_flag == 0) {
        PlayerCore_Step_0055(obj);
        PlayerCore_Leaf_0065(obj);
        PlayerCore_Step_0054(obj);
        Archive_Leaf_0099(&work->velocity, &work->velocity, work->speed_scale);
    }

    Camera_Math_0083(obj);
    Archive_Leaf_0095(&work->eye_pos, &work->eye_pos, &work->velocity);
    Archive_Leaf_0106(&work->velocity, 0.0f, 0.0f, 0.0f);
    Camera_Step_0030(obj, 1);

    fig_main = PlayerCore_ReadCameraFig(&gStaticData_1622);
    Archive_Leaf_0096(&delta, &work->eye_pos, &fig_main->primary_pos);
    if (work->snap_flag != 1) {
        Archive_Leaf_0099(&delta, &delta, 0.55f);
    }
    Archive_Leaf_0095(&fig_main->primary_pos, &fig_main->primary_pos, &delta);

    Archive_Leaf_0096(&delta, &work->look_pos, &fig_main->secondary_pos);
    if (work->snap_flag != 1) {
        Archive_Leaf_0099(&delta, &delta, 0.55f);
    }
    Archive_Leaf_0095(&fig_main->secondary_pos, &fig_main->secondary_pos, &delta);

    work->snap_flag = 0;
}

void PlayerCore_Math_0052(void *node) {
    PlayerObjectNode *obj = node;
    PlayerWork *work = obj->work;
    PlayerCameraFig *fig_main = PlayerCore_ReadCameraFig(&gStaticData_1622);

    Archive_Leaf_0097(&work->eye_pos, &fig_main->primary_pos);
    Archive_Leaf_0097(&work->look_pos, &fig_main->secondary_pos);
    Archive_Leaf_0106(&work->velocity, 0.0f, 0.0f, 0.0f);
    work->speed_scale = 0.0f;
    PlayerCore_Leaf_0166(work->aux_handle, 0);
}
