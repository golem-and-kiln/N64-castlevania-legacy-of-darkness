/* Door transition triggers, screen fade handlers, and animated door/gate effect objects. */

#include <string.h>
#include "game_api.h"
#include "world/doors_and_gates_eta.h"

static void WorldDoor_InvokeStep0193(void *node) {
    WorldDoor_Step_0193(node, 0);
}

static void WorldDoor_InvokeStep0196(void *node) {
    WorldDoor_Step_0196(node, 0);
}

static void WorldDoor_InvokeMath0199(void *node) {
    WorldDoor_Math_0199(node, 0);
}

static const DoorActionFn sDoorEffectStatesMode0[] = {
    WorldDoor_InvokeStep0193,
    WorldDoor_Leaf_0194,
    WorldDoor_Leaf_0203,
    WorldDoor_Math_0195,
    WorldDoor_InvokeStep0196,
    WorldDoor_Leaf_0197,
    WorldDoor_InvokeMath0199,
};

static const DoorActionFn sDoorEffectStatesMode1[] = {
    WorldDoor_Leaf_0194,
    WorldDoor_Leaf_0203,
    WorldDoor_Math_0195,
    WorldDoor_InvokeStep0196,
    WorldDoor_Leaf_0197,
    WorldDoor_InvokeMath0199,
};

static const DoorActionFn sDoorEffectStatesMode2[] = {
    WorldDoor_InvokeStep0193,
    WorldDoor_Math_0202,
    WorldDoor_Leaf_0203,
    WorldDoor_Math_0200,
    WorldDoor_InvokeStep0196,
    WorldDoor_Leaf_0201,
    WorldDoor_InvokeMath0199,
};

static const DoorActionFn sDoorEffectStatesMode3[] = {
    WorldDoor_Math_0202,
    WorldDoor_Leaf_0203,
    WorldDoor_Math_0200,
    WorldDoor_InvokeStep0196,
    WorldDoor_Leaf_0201,
    WorldDoor_InvokeMath0199,
};

static const DoorActionFn sDoorEffectStatesMode4[] = {
    WorldDoor_InvokeStep0193,
    WorldDoor_Leaf_0204,
    WorldDoor_Math_0195,
    WorldDoor_InvokeStep0196,
    WorldDoor_Leaf_0197,
    WorldDoor_InvokeMath0199,
};

static void WorldDoor_InvokeCurrentSlot(DoorEffectObject *obj, const DoorActionFn *table) {
    DoorsAndGatesDoorStateSlot *slot = &obj->states[obj->state_depth];

    slot->counter++;
    table[slot->state](obj);
}

static void WorldDoor_DispatchModeTable(DoorEffectObject *obj, const DoorActionFn *table) {
    obj->state_depth++;
    WorldDoor_InvokeCurrentSlot(obj, table);
    obj->state_depth--;
}

static void WorldDoor_StepAlongSpawnDir(DoorEffectObject *obj,
                                        f32 planar_x_speed,
                                        f32 planar_z_speed,
                                        f32 full_x_speed,
                                        f32 full_y_speed,
                                        f32 full_z_speed) {
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = obj->model;

    if ((obj->action_flags & 0x10) != 0) {
        model->pos.x -= planar_x_speed * (sins(spawn->rot_y) / 32768.0f);
        model->pos.z -= planar_z_speed * (coss(spawn->rot_y) / 32768.0f);
    } else {
        s16 sin_y = sins(spawn->rot_y);
        s16 cos_y;

        model->pos.x += (full_x_speed * (sins(spawn->rot_x) / 32768.0f)) * (sin_y / 32768.0f);
        model->pos.y += full_y_speed * (coss(spawn->rot_x) / 32768.0f);
        cos_y = coss(spawn->rot_y);
        model->pos.z += (full_z_speed * (sins(spawn->rot_x) / 32768.0f)) * (cos_y / 32768.0f);
    }
}

void * WorldDoor_Leaf_0183(void *node) {
    DoorWarpObject *obj = node;
    DoorsAndGatesDoorStateSlot *slot;

    if (obj->warp_entry->mode == 1) {
        void *raw_tbl = gStaticData_1476;
        const DoorWarpTransitionFn *transition_tbl = raw_tbl;

        obj->state_depth++;
        slot = &obj->states[obj->state_depth];
        slot->counter++;
        transition_tbl[slot->state](&obj->state_depth, obj);
        obj->state_depth--;
        return NULL;
    }

    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    slot = &obj->states[obj->state_depth];
    slot->counter++;
    {
        void *raw_tbl = gStaticData_1475;
        const DoorActionFn *action_tbl = raw_tbl;

        action_tbl[slot->state](obj);
    }
    return NULL;
}

void WorldDoor_Leaf_0184(void *node) {
    DoorWarpObject *obj = node;
    void *raw_owner = gGameState.state_field_294C;
    DoorOwnerBlock *owner = raw_owner;
    DoorOwnerSub *sub = owner->sub_60;

    UiMenu_Step_0066((s16)(10000 - gGameState.state_field_287A), 0x1C000000, 1);
    sub->active_flag = 1;
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
}

void WorldDoor_Leaf_0185(void *node) {
    DoorWarpObject *obj = node;
    u8 active = 0;

    memcpy(&active, &gStaticData_0430, sizeof(active));
    if (active != 0) {
        obj->states[obj->state_depth - 1].counter = 0;
        CoreObj_Leaf_0037(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0186(void) {
}

void * WorldDoor_Leaf_0187(void *node) {
    DoorWarpObject *obj = node;
    DoorWarpEntry *entry = obj->warp_entry;
    s32 stage_id = entry->target_stage;
    s32 entrance_id = entry->target_entrance;
    void *raw_fade = gStaticData_1472;
    const DoorWarpFadeDesc *fade_tbl = raw_fade;
    const DoorWarpFadeDesc *fade = &fade_tbl[entry->fade_index];
    u8 color_r = fade->color_r;
    u8 color_g = fade->color_g;
    u8 color_b = fade->color_b;
    u16 fade_in = fade->fade_in_time;
    u16 fade_out = fade->fade_out_time;

    if ((obj->trigger_flags & CVL_FLAG_HIGH_BIT32) != 0) {
        if ((f64)fade_in <= 22.5) {
            fade_in = 22;
        }
        if ((f64)fade_out <= 22.5) {
            fade_out = 22;
        }
    }

    if (gGameState.char_overlay_index == 3 &&
        gGameState.stage_overlay_index == 0x1A &&
        obj->spawn_params->variant == 4) {
        if (gGameState.state_field_2860 >= 0 && gGameState.state_field_2860 < 8) {
            stage_id = 7;
            Bitset_SetBit(gWorkMem_0431, 0x2A1);
            Bitset_ClearBit(gWorkMem_0431, 0x2A2);
            Bitset_ClearBit(gWorkMem_0431, 0x2A3);
        } else if (gGameState.state_field_2860 >= 8 && gGameState.state_field_2860 < 16) {
            stage_id = 8;
            Bitset_ClearBit(gWorkMem_0431, 0x2A1);
            Bitset_SetBit(gWorkMem_0431, 0x2A2);
            Bitset_ClearBit(gWorkMem_0431, 0x2A3);
        } else {
            stage_id = 0x2A;
            Bitset_ClearBit(gWorkMem_0431, 0x2A1);
            Bitset_ClearBit(gWorkMem_0431, 0x2A2);
            Bitset_SetBit(gWorkMem_0431, 0x2A3);
        }
    }

    gGameState.state_field_2BB8 = (s16)stage_id;
    gGameState.state_field_2BBA = (s16)entrance_id;
    gGameState.state_field_2BBC = color_r;
    gGameState.state_field_2BBD = color_g;
    gGameState.state_field_2BBE = color_b;
    gGameState.state_field_2BC0 = (s16)fade_in;
    gGameState.state_field_2BC2 = (s16)fade_out;
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    return NULL;
}

void * WorldDoor_Leaf_0188(void *node) {
    DoorWarpObject *obj = node;
    void *raw_tbl = gStaticData_1483;
    const DoorActionFn *action_tbl = raw_tbl;
    DoorsAndGatesDoorStateSlot *slot;

    obj->state_depth++;
    slot = &obj->states[obj->state_depth];
    slot->counter++;
    action_tbl[slot->state](obj);
    obj->state_depth--;
    return NULL;
}

void WorldDoor_Leaf_0189(void) {
}

void * WorldDoor_Math_0190(void *node) {
    DoorEffectObject *obj = node;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *raw_presets;
    const DoorEffectPreset *presets;
    void *model_handle = NULL;
    f32 neg_dist;
    void *raw_tbl = gStaticData_1483;
    const DoorActionFn *action_tbl = raw_tbl;

    obj->model = model;
    if (model == NULL) {
        obj->callback(obj);
        return NULL;
    }

    model->flags |= 0x100;
    model->flags |= 0x800;
    model->asset_bank = gGameState.state_field_2B14;

    if (gGameState.stage_overlay_index == DOOR_STAGE_OVERLAY_0X1E) {
        raw_presets = gStaticData_1477;
        presets = raw_presets;
        obj->preset = &presets[spawn->variant];
    } else {
        switch (gGameState.stage_overlay_index) {
        case DOOR_STAGE_OVERLAY_0X20:
            raw_presets = gStaticData_1478;
            presets = raw_presets;
            obj->preset = &presets[spawn->variant];
            break;
        case DOOR_STAGE_OVERLAY_0X23:
            raw_presets = (spawn->variant != 0) ? gStaticData_1480 : gStaticData_1479;
            obj->preset = raw_presets;
            break;
        default:
            obj->callback(obj);
            return NULL;
        }
    }

    model->model_id = obj->preset->model_id;
    WorldGen_Leaf_0036(obj, model);
    memcpy(&model->slot_18, &gGameState.state_field_2B0C, sizeof(model->slot_18));
    memcpy(&model->slot_24, &gGameState.state_field_007C, sizeof(model->slot_24));
    obj->action_flags = obj->preset->flags | CVL_FLAG_HIGH_BIT16;
    obj->saved_callback = obj->callback;
    obj->callback = WorldDoor_Step_0205;

    memcpy(&model_handle, &model->model_id, sizeof(model->model_id));
    if ((obj->action_flags & 0x20) != 0) {
        model->collision_handle = WorldGen_Step_0104(model_handle, model->asset_bank, 8);
    } else {
        model->collision_handle = WorldGen_Step_0104(model_handle, model->asset_bank, 1);
        WorldGen_Step_0123(obj);
    }

    neg_dist = -obj->preset->travel_dist;
    if ((obj->action_flags & 0x10) != 0) {
        obj->target_pos.x = spawn->pos.x - ((sins(spawn->rot_y) / 32768.0f) * neg_dist);
        model->pos.x = obj->target_pos.x;
        obj->target_pos.y = spawn->pos.y;
        model->pos.y = obj->target_pos.y;
        obj->target_pos.z = spawn->pos.z - ((coss(spawn->rot_y) / 32768.0f) * neg_dist);
        model->pos.z = obj->target_pos.z;
    } else {
        s16 sin_x = sins(spawn->rot_x);

        obj->target_pos.x = ((sins(spawn->rot_y) / 32768.0f) * (neg_dist * (sin_x / 32768.0f))) + spawn->pos.x;
        model->pos.x = obj->target_pos.x;
        obj->target_pos.y = ((coss(spawn->rot_x) / 32768.0f) * neg_dist) + spawn->pos.y;
        model->pos.y = obj->target_pos.y;
        sin_x = sins(spawn->rot_x);
        obj->target_pos.z = ((coss(spawn->rot_y) / 32768.0f) * (neg_dist * (sin_x / 32768.0f))) + spawn->pos.z;
        model->pos.z = obj->target_pos.z;
    }

    if ((obj->action_flags & 2) != 0) {
        model->rot.y = (s16)CoreObj_Leaf_0102(0);
        model->pos.x = ((f32)(u32)CoreObj_Leaf_0102(100) + spawn->pos.x) - 50.0f;
        model->pos.z = ((f32)(u32)CoreObj_Leaf_0102(100) + spawn->pos.z) - 50.0f;
    }

    model->rot.x = (s16)spawn->rot_x;
    model->rot.z = 0;
    model->rot.y = (s16)spawn->rot_y;

    if (WorldDoor_Leaf_0206(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    if (WorldDoor_Leaf_0215(obj) != 0) {
        obj->action_flags |= 0x200;
    }
    if (obj->spawn_params != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    if (obj->preset->wait_frames != 0) {
        obj->step_timer = 0;
    } else {
        obj->step_timer = (s16)(-CoreObj_Leaf_0102(0) % 30);
    }

    CoreObj_Leaf_0044(obj->states, &obj->state_depth, 2);
    WorldDoor_InvokeCurrentSlot(obj, action_tbl);
    return NULL;
}

void * WorldDoor_Leaf_0191(void *node) {
    DoorEffectObject *obj = node;

    if ((obj->action_flags & CVL_FLAG_HIGH_BIT16) != 0) {
        u16 frame_counter = 0;

        memcpy(&frame_counter, &gWorkMem_0421, sizeof(frame_counter));
        if ((frame_counter % 256) == 0) {
            obj->action_flags &= (u16)~CVL_FLAG_HIGH_BIT16;
        }
    } else {
        obj->step_timer++;
        if (obj->step_timer >= obj->preset->wait_frames) {
            void *raw_tbl = gStaticData_1483;
            const DoorActionFn *action_tbl = raw_tbl;

            obj->step_timer = 0;
            CoreObj_Leaf_0044(obj->states, &obj->state_depth, 2);
            WorldDoor_InvokeCurrentSlot(obj, action_tbl);
        }
    }
    return NULL;
}

void * WorldDoor_Math_0192(void *node) {
    DoorEffectObject *obj = node;
    DoorModelNode *model = obj->model;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *target = NULL;
    const u32 *player_flags_ptr = NULL;
    void *model_handle = NULL;
    u16 mode;

    memcpy(&target, &gWorkMem_0460, sizeof(target));
    if (WorldGen_Step_0034(target, &spawn->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&model->slot_18, &gGameState.state_field_2B0C, sizeof(model->slot_18));
    memcpy(&model->slot_24, &gGameState.state_field_007C, sizeof(model->slot_24));
    memcpy(&player_flags_ptr, &gGameState.state_field_2964, sizeof(player_flags_ptr));
    if ((*player_flags_ptr & 0x00200000U) != 0) {
        WorldDoor_Leaf_0208(obj);
        return NULL;
    }

    obj->action_flags |= 0x3000;
    obj->dist_to_player = WorldGen_Math_0148(&model->pos, &target->pos);

    mode = obj->action_flags & 0xF;
    switch (mode) {
    case DOOR_EFFECT_MODE_0:
        WorldDoor_DispatchModeTable(obj, sDoorEffectStatesMode0);
        break;
    case DOOR_EFFECT_MODE_1:
        WorldDoor_DispatchModeTable(obj, sDoorEffectStatesMode1);
        break;
    case DOOR_EFFECT_MODE_2:
        WorldDoor_DispatchModeTable(obj, sDoorEffectStatesMode2);
        break;
    case DOOR_EFFECT_MODE_3:
        WorldDoor_DispatchModeTable(obj, sDoorEffectStatesMode3);
        break;
    case DOOR_EFFECT_MODE_4:
        WorldDoor_DispatchModeTable(obj, sDoorEffectStatesMode4);
        break;
    default:
        break;
    }

    memcpy(&model_handle, &model->model_id, sizeof(model->model_id));
    if ((f64)obj->dist_to_player > 60.0) {
        model->collision_handle = WorldGen_Step_0104(model_handle, model->asset_bank, 8);
    } else {
        model->collision_handle = WorldGen_Step_0104(model_handle, model->asset_bank, 1);
    }

    if ((obj->action_flags & 0x3000) != 0 && (f64)obj->dist_to_player > 40.0) {
        obj->action_flags &= 0xCFFF;
    }

    if ((obj->action_flags & 0x3000) != 0) {
        if ((obj->action_flags & 0x1000) != 0) {
            WorldDoor_Leaf_0207(obj);
        } else {
            WorldDoor_Leaf_0209(obj);
        }
    } else {
        WorldDoor_Leaf_0208(obj);
    }

    if ((obj->action_flags & 0x200) != 0) {
        u16 frame_counter = 0;

        memcpy(&frame_counter, &gWorkMem_0421, sizeof(frame_counter));
        if ((frame_counter % 8) == 0 && WorldDoor_Leaf_0215(obj) == 0) {
            obj->action_flags &= 0xFDFF;
        }
    }
    return NULL;
}

void WorldDoor_Step_0193(void *node, s32 unused) {
    DoorEffectObject *obj = node;

    (void)unused;
    obj->action_flags &= 0xCFFF;
    if (obj->preset->wait_frames != 0) {
        if ((s32)(gWorkMem_0453 % obj->preset->phase_mod) != obj->preset->wait_frames) {
            return;
        }
    } else {
        obj->step_timer++;
        if (obj->step_timer < 0x18) {
            return;
        }
        obj->step_timer = 0;
    }

    if ((WorldDoor_Leaf_0210(obj, 0) & 0x02000000) == 0) {
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0194(void *node) {
    DoorEffectObject *obj = node;
    DoorModelNode *model = obj->model;

    obj->action_flags &= 0xCFFF;
    WorldDoor_StepAlongSpawnDir(obj,
                                kFloatConst_0035,
                                kFloatConst_0036,
                                kFloatConst_0037,
                                kFloatConst_0038,
                                kFloatConst_0039);

    if (WorldGen_Math_0148(&model->pos, &obj->target_pos) >= 4.0f) {
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Math_0195(void *node) {
    DoorEffectObject *obj = node;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = obj->model;

    if (obj->step_timer == 0) {
        WorldDoor_Leaf_0214(obj);
    }

    obj->action_flags |= 0x7000;
    WorldDoor_StepAlongSpawnDir(obj,
                                kFloatConst_0040,
                                kFloatConst_0041,
                                kFloatConst_0042,
                                kFloatConst_0043,
                                kFloatConst_0044);

    obj->step_timer++;
    if (WorldGen_Math_0148(&model->pos, &obj->target_pos) >= obj->preset->travel_dist) {
        Archive_Leaf_0097(&model->pos, &spawn->pos);
        obj->action_flags &= 0xFBFF;
        obj->step_timer = 0;
        obj->action_flags &= 0xF7FF;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Step_0196(void *node, s32 unused) {
    DoorEffectObject *obj = node;

    (void)unused;
    if ((WorldDoor_Leaf_0210(obj, 0) & 0x02000000) != 0) {
        obj->step_timer = 7;
    }

    obj->step_timer++;
    if (obj->step_timer >= 6) {
        obj->step_timer = 0;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0197(void *node) {
    DoorEffectObject *obj = node;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = obj->model;

    WorldDoor_StepAlongSpawnDir(obj,
                                kFloatConst_0045,
                                kFloatConst_0046,
                                kFloatConst_0047,
                                kFloatConst_0048,
                                kFloatConst_0049);

    if (WorldGen_Math_0148(&model->pos, &spawn->pos) >= obj->preset->travel_dist) {
        Archive_Leaf_0097(&model->pos, &obj->target_pos);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0198(void) {
}

void WorldDoor_Math_0199(void *node, s32 unused) {
    DoorEffectObject *obj = node;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = obj->model;
    void *raw_player = gGameState.state_field_2960;
    DoorModelNode *player_model = raw_player;
    DoorPlayerParams *player_params = NULL;

    (void)unused;
    memcpy(&player_params, &gGameState.state_field_2968, sizeof(player_params));
    obj->action_flags &= 0xCFFF;

    if ((obj->action_flags & 1) != 0) {
        if (obj->step_timer == 0) {
            obj->step_timer = (s16)(CoreObj_Leaf_0102(0x10) + 0x10);
            return;
        }
        obj->step_timer--;
        if (obj->step_timer != 0) {
            return;
        }
        if ((WorldDoor_Leaf_0210(obj, 0) & 1) != 0) {
            return;
        }
    }

    if ((obj->action_flags & 2) != 0) {
        model->rot.y = (s16)CoreObj_Leaf_0102(0);
        if ((obj->action_flags & 8) != 0) {
            s16 quarter_sin = sins(0x4000);
            f32 pred_x = ((sins((u16)player_model->rot.y) / 32768.0f) *
                          ((player_params->speed_x * 8.0f) * (quarter_sin / 32768.0f))) +
                         player_model->pos.x;
            f32 pred_z;

            quarter_sin = sins(0x4000);
            pred_z = ((coss((u16)player_model->rot.y) / 32768.0f) *
                      ((player_params->speed_z * 8.0f) * (quarter_sin / 32768.0f))) +
                     player_model->pos.z;

            if (pred_x < (spawn->pos.x - 50.0f)) {
                model->pos.x = spawn->pos.x - 50.0f;
            } else if ((spawn->pos.x + 50.0f) < pred_x) {
                model->pos.x = spawn->pos.x + 50.0f;
            } else {
                model->pos.x = player_model->pos.x;
            }

            if (pred_z < (spawn->pos.z - 50.0f)) {
                model->pos.z = spawn->pos.z - 50.0f;
            } else if ((spawn->pos.z + 50.0f) < pred_z) {
                model->pos.z = spawn->pos.z + 50.0f;
            } else {
                model->pos.z = player_model->pos.z;
            }
        } else {
            model->pos.x = ((f32)(u32)CoreObj_Leaf_0102(100) + spawn->pos.x) - 50.0f;
            model->pos.z = ((f32)(u32)CoreObj_Leaf_0102(100) + spawn->pos.z) - 50.0f;
        }
    }

    CoreObj_Leaf_0044(obj->states, &obj->state_depth, 0);
}

void WorldDoor_Math_0200(void *node) {
    DoorEffectObject *obj = node;
    DoorsAndGatesDoorSpawnParams *spawn = obj->spawn_params;
    DoorModelNode *model = obj->model;

    if (obj->step_timer == 0) {
        WorldDoor_Leaf_0214(obj);
    }

    obj->action_flags |= 0x7000;
    if ((obj->action_flags & 0x100) != 0 && obj->step_timer == 0) {
        WorldDoor_Leaf_0211(obj);
    }

    model->pos.y += kFloatConst_0050;
    obj->step_timer++;
    if (model->pos.y >= spawn->pos.y) {
        model->pos.y = spawn->pos.y;
        obj->step_timer = 0;
        obj->action_flags &= 0xFBFF;
        obj->action_flags &= 0xF7FF;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0201(void *node) {
    DoorEffectObject *obj = node;
    DoorModelNode *model = obj->model;

    model->pos.y += kFloatConst_0051;
    if (model->pos.y <= obj->target_pos.y) {
        model->pos.y = obj->target_pos.y;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Math_0202(void *node) {
    DoorEffectObject *obj = node;
    DoorModelNode *model = obj->model;

    obj->action_flags &= 0xCFFF;
    model->pos.y += kFloatConst_0052;
    if (model->pos.y >= (obj->target_pos.y + 4.0f)) {
        WorldDoor_Leaf_0211(obj);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Leaf_0203(void *node) {
    DoorEffectObject *obj = node;

    obj->action_flags &= 0xCFFF;
    if ((obj->action_flags & 4) != 0) {
        if ((f64)obj->dist_to_player >= 40.0) {
            return;
        }
    } else {
        obj->step_timer++;
        if (obj->step_timer < 0x12) {
            return;
        }
    }

    obj->step_timer = 0;
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
}

void WorldDoor_Leaf_0204(void *node) {
    DoorEffectObject *obj = node;

    obj->action_flags &= 0xCFFF;
    if (!((f64)obj->dist_to_player > 40.0)) {
        obj->step_timer = 0;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void WorldDoor_Step_0205(void *node) {
    DoorEffectObject *obj = node;

    if (obj->vfx != NULL) {
        Flags_SetHighBit16(obj->vfx);
    }
    if ((obj->action_flags & 0x20) == 0) {
        WorldGen_Leaf_0125(obj);
    }
    WorldDoor_Leaf_0216(obj);
    obj->saved_callback(obj);
}

s32 WorldDoor_Leaf_0206(void *node) {
    DoorEffectObject *obj = node;
    DoorVfxNode *vfx = GfxVfx_Step_0012(obj->model, 1, 0);
    void *raw_tbl = gStaticData_1481;
    const DoorVfxPreset *vfx_tbl = raw_tbl;
    const DoorVfxPreset *vp;

    if (vfx == NULL) {
        return 0;
    }

    obj->vfx = vfx;
    vfx->kind = 1;
    vfx->active_flags = 0x640;
    vfx->mode_flags = (vfx->mode_flags & 0xFFFCU) | 3;
    vfx->mode_flags = (vfx->mode_flags & 0xF9FFU) | 0x400;

    vp = &vfx_tbl[(obj->action_flags & 0xF0) >> 4];
    vfx->scale_x = (f32)vp->scale_x;
    vfx->scale_y = (f32)vp->scale_y;
    vfx->offset.x = (f32)vp->pos_x;
    vfx->offset.y = (f32)vp->pos_y;
    vfx->offset.z = (f32)vp->pos_z;
    vfx->param_4E = vp->param_0A;
    vfx->param_50 = vp->param_0C;
    vfx->param_52 = vp->param_0E;
    return 1;
}

s32 WorldDoor_Leaf_0207(void *node) {
    DoorEffectObject *obj = node;
    DoorVfxNode *vfx = obj->vfx;
    DoorCameraDir *cam = gWorkMem_0462;

    if ((obj->action_flags & 0x4000) == 0) {
        if ((obj->action_flags & 0x10) == 0 && (f64)cam->dir_z < 0.0) {
            vfx->flags_00 |= 0x900;
        } else {
            vfx->flags_00 &= 0xF6FF;
        }
    } else {
        vfx->flags_00 |= 0x900;
        obj->action_flags &= 0xBFFF;
    }
    return 0;
}

s32 WorldDoor_Leaf_0208(void *node) {
    DoorEffectObject *obj = node;

    obj->vfx->flags_00 &= 0xF6FF;
    return 0;
}
