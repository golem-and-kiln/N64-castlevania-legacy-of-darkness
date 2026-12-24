/* Doors, gates, proximity audio/collision management, and spark particle behavior. */
#include "game_api.h"
#include "world/doors_and_gates_theta.h"

/* Dispatches the next step of the active state table for a door object. */
static void WorldDoor_DispatchStep(DoorsAndGatesWorldDoorObjectV2 *door, void *table_raw) {
    WorldDoorStateFn const *state_fns = table_raw;
    s16 depth = (s16)(door->state_depth + 1);

    door->state_depth = depth;
    door->state_stack[depth].step++;
    state_fns[door->state_stack[depth].state_id](door);
    door->state_depth = (s16)(door->state_depth - 1);
}

/* Advances the active state step at the current depth without pushing. */
static void WorldDoor_AdvanceCurrentState(DoorsAndGatesWorldDoorObjectV2 *door, void *table_raw) {
    WorldDoorStateFn const *state_fns = table_raw;
    s16 depth = door->state_depth;

    door->state_stack[depth].step++;
    state_fns[door->state_stack[depth].state_id](door);
}

/* Updates looping door movement audio position and pause/resume flag. */
static void WorldDoor_UpdateLoopSound(DoorsAndGatesWorldDoorWorkV3 *work, Vec3f *pos) {
    if (Archive_Step_0220(work->sound_handle) == 0) {
        return;
    }
    Archive_Step_0218(work->sound_handle, pos);
    if (gWorkMem_0496 & 1) {
        if (Archive_Step_0222(work->sound_handle) == 0) {
            Archive_Step_0221(work->sound_handle, 1);
        }
    } else if (Archive_Step_0222(work->sound_handle) != 0) {
        Archive_Step_0221(work->sound_handle, 0);
    }
}

/* Computes random vertical jitter offset during door trigger impact/pause. */
static f32 WorldDoor_ComputeJitterY(f32 base_y) {
    s32 rand_val = CoreObj_Leaf_0102(8);
    f32 rand_f = (f32)rand_val;

    if (rand_val < 0) {
        rand_f += 4294967296.0f;
    }
    return ((rand_f * 0.125f) - 0.5f) + base_y;
}

/* Finalizes door movement at an endpoint, toggles open state, and plays stop SFX. */
static void WorldDoor_FinishMotion(DoorsAndGatesWorldDoorObjectV2 *door, DoorsAndGatesWorldDoorFigureV2 *fig, s32 always_play_sfx, u16 clear_mask, u16 set_mask) {
    const DoorsAndGatesWorldDoorConfigV3 *cfg = door->work.config;

    if (door->work.door_flags & 1) {
        fig->pos.y = cfg->closed_y;
        door->work.door_flags &= (u16)~1U;
    } else {
        fig->pos.y = cfg->open_y;
        door->work.door_flags |= 1;
    }
    door->work.timer = 0;
    door->work.progress = 0.0f;
    if (always_play_sfx) {
        Archive_Math_0176(cfg->stop_sfx_id, &fig->pos);
    }
    if (!(gWorkMem_0496 & 1)) {
        Archive_Math_0176(cfg->stop_sfx_id, &fig->pos);
    }
    if (Archive_Step_0220(door->work.sound_handle) != 0) {
        Archive_Step_0211(door->work.sound_handle);
        door->work.sound_handle = 0;
    }
    door->work.door_flags = (u16)((door->work.door_flags & clear_mask) | set_mask);
    CoreObj_Leaf_0039(door->state_stack, &door->state_depth);
}

/* Looks up the stage-specific door configuration entry for the current stage overlay. */
static const DoorsAndGatesWorldDoorConfigV3 *WorldDoor_GetStageConfig(s16 stage_idx, u16 table_index) {
    static const WorldDoorStageTableEntry stage_tables[] = {
        { 3, &gStageOvlData_022 },
        { 7, &gStageOvlData_052 },
        { 15, &gStageOvlData_004 },
        { 17, &gStageOvlData_047 },
        { 20, &gStageOvlData_053 },
        { 27, &gStageOvlData_006 },
        { 33, &gStageOvlData_060 },
        { 34, &gStageOvlData_067 },
        { 35, &gStageOvlData_005 },
        { 36, &gStageOvlData_062 },
        { 40, &gStageOvlData_008 },
        { 41, &gStageOvlData_041 },
        { 42, &gStageOvlData_059 }
    };
    u32 i;

    for (i = 0; i < (u32)(sizeof(stage_tables) / sizeof(stage_tables[0])); i++) {
        if (stage_tables[i].stage_overlay_index == stage_idx) {
            const DoorsAndGatesWorldDoorConfigV3 *configs = stage_tables[i].config_table;

            return &configs[table_index];
        }
    }
    return NULL;
}

s32 WorldDoor_Leaf_0209(void *obj) {
    WorldFlagRefObject *ref_obj = obj;

    *ref_obj->flags_ptr &= (u16)~0x0100U;
    return 0;
}

s32 WorldDoor_Leaf_0210(void *obj, s32 param) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig_a = NULL;
    DoorsAndGatesWorldDoorFigureV2 *fig_b = NULL;
    s32 work_a = 0;
    s32 work_b = 0;
    s32 result;

    memcpy(&fig_a, &gWorkMem_0460, sizeof(fig_a));
    memcpy(&fig_b, &gStaticData_1622, sizeof(fig_b));
    if (fig_a == NULL || fig_b == NULL) {
        return 0;
    }
    memcpy(&work_a, &gWorkMem_0460, sizeof(work_a));
    memcpy(&work_b, &gStaticData_1622, sizeof(work_b));
    result = WorldGen_Math_0149(&door->spawn_info->pos, param, work_a, work_b);
    if (result & 0x02000000) {
        if (WorldGen_Math_0148(&fig_b->pos, &fig_a->pos) <= 20.0f) {
            return result | 1;
        }
        if (WorldGen_Math_0148(&door->spawn_info->pos, &fig_a->pos) >= 40.0f) {
            return result | 1;
        }
    }
    return result;
}

void WorldDoor_Leaf_0211(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorSpawnInfo *spawn = door->spawn_info;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    Vec3f pos;
    Vec3f scale;
    void *sprite;
    WorldDoorSparkData *spark;

    pos.x = fig->pos.x;
    pos.y = (f32)(fig->pos.y + 18.0);
    pos.z = fig->pos.z;
    sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20800000);
    if (sprite != NULL) {
        scale.x = 2.0f;
        scale.y = 2.0f;
        scale.z = 2.0f;
        UiSprite_Math_0138(sprite, &scale, 0x2000);
        UiSprite_Step_0144(sprite, 0x604020FF, 0x800);
        spark = UiSprite_Step_0162(sprite);
        if (spark != NULL) {
            spark->timer = 0;
            spark->angle = (u16)CoreObj_Leaf_0102(0);
            spark->speed = 0.5f;
            spark->start_y = (f32)(spawn->pos.y + 2.0);
            UiSprite_Step_0152(sprite, WorldDoor_Leaf_0212);
        }
    }
}

void WorldDoor_Leaf_0212(void *obj) {
    WorldDoorSparkData *spark;
    DoorsAndGatesWorldDoorFigureV2 *fig;
    Vec3f vel;
    u16 step;

    if (obj == NULL) {
        return;
    }
    spark = UiSprite_Step_0162(obj);
    if (spark == NULL) {
        return;
    }
    fig = UiSprite_Step_0160(obj);
    if (fig != NULL && spark->start_y < fig->pos.y) {
        step = spark->timer;
        vel.y = (f32)(-((f64)(s32)(step * step) * 4.9) / 900.0);
        spark->speed = (f32)(spark->speed - 0.0625);
        vel.x = (sins(spark->angle) / 32768.0f) * spark->speed;
        vel.z = (coss(spark->angle) / 32768.0f) * spark->speed;
        UiSprite_Math_0136(obj, &vel, 0x4000);
        spark->timer = (u16)(spark->timer + 1);
        return;
    }
    UiSprite_Step_0153(obj);
}

void *WorldDoor_Math_0213(void *obj) {
    WorldDoorManager *mgr = obj;
    DoorsAndGatesWorldDoorFigureV2 *ref_fig = NULL;
    void *sfx_raw = &gStaticData_1482;
    const u16 *sfx_table = sfx_raw;
    f32 dists[8];
    s32 count = 0;
    s32 i;
    s32 pass;

    memcpy(&ref_fig, &gStaticData_1622, sizeof(ref_fig));
    if (mgr->state == 0) {
        mgr->state++;
        if (mgr->target != NULL) {
            WorldGen_Leaf_0039(mgr);
        }
    }
    if (((u16)gWorkMem_0421 % 4) != 0) {
        for (i = 0; i < 8; i++) {
            if (mgr->doors[i] != NULL) {
                dists[i] = WorldGen_Math_0148(&mgr->doors[i]->figure->pos, &ref_fig->pos);
                count++;
            } else {
                dists[i] = kFloatConst_0053;
            }
        }
        if (count != 0) {
            for (pass = 0; pass < 7; pass++) {
                for (i = 0; i < 7; i++) {
                    if (dists[i + 1] < dists[i]) {
                        f32 tmp_dist = dists[i];
                        DoorsAndGatesWorldDoorObjectV2 *tmp_door = mgr->doors[i];

                        dists[i] = dists[i + 1];
                        dists[i + 1] = tmp_dist;
                        mgr->doors[i] = mgr->doors[i + 1];
                        mgr->doors[i + 1] = tmp_door;
                    }
                }
            }
            for (i = 0; i < 8; i++) {
                if (mgr->doors[i] == NULL) {
                    break;
                }
                if ((f64)dists[i] > 200.0) {
                    mgr->doors[i]->sfx_id = 0;
                    break;
                }
                if (i < 3) {
                    mgr->doors[i]->sfx_id = sfx_table[i];
                } else {
                    mgr->doors[i]->sfx_id = 0;
                }
            }
        }
    }
    return NULL;
}

void WorldDoor_Leaf_0214(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;

    if (door->sfx_id != 0) {
        Archive_Math_0176(door->sfx_id, &door->figure->pos);
    }
}

s32 WorldDoor_Leaf_0215(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    WorldDoorManager *mgr = CoreObj_Step_0056(0x1C8);
    s32 i;

    if (mgr == NULL) {
        return 0x200;
    }
    for (i = 0; i < 8; i++) {
        if (mgr->doors[i] == NULL) {
            mgr->doors[i] = door;
            return 0;
        }
    }
    return 0x200;
}

void WorldDoor_Leaf_0216(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    WorldDoorManager *mgr = CoreObj_Step_0056(0x1C8);
    s32 i;

    if (mgr != NULL) {
        for (i = 0; i < 8; i++) {
            if (mgr->doors[i] == door) {
                mgr->doors[i] = NULL;
                return;
            }
        }
    }
}

void *WorldDoor_Leaf_0217(void *obj) {
    WorldDoor_DispatchStep(obj, &gStaticData_1485);
    return NULL;
}

void *WorldDoor_Math_0218(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorSpawnInfo *spawn = door->spawn_info;
    void *asset_ptr = NULL;
    DoorsAndGatesWorldDoorFigureV2 *fig;
    const DoorsAndGatesWorldDoorConfigV3 *cfg;
    void *model_asset_ptr = NULL;

    memcpy(&asset_ptr, &gWorkMem_0319, sizeof(asset_ptr));
    fig = CoreObj_Math_0131(1, asset_ptr);
    door->figure = fig;
    if (fig == NULL) {
        door->callback(door);
        return NULL;
    }
    fig->flags |= 0x900;
    fig->segment_base = gGameState.state_field_2B14;
    cfg = WorldDoor_GetStageConfig(gGameState.stage_overlay_index, spawn->table_index);
    if (cfg == NULL) {
        door->callback(door);
        return NULL;
    }
    door->work.config = cfg;
    fig->model_asset = cfg->model_asset;
    door->work.door_flags = (u16)(cfg->init_flags | 8);
    memcpy(&fig->env_color_a, &gGameState.state_field_2B0C, sizeof(fig->env_color_a));
    memcpy(&fig->env_color_b, &gGameState.state_field_007C, sizeof(fig->env_color_b));
    WorldGen_Leaf_0036(door, fig);
    door->flags |= 0x1000;
    memcpy(&model_asset_ptr, &fig->model_asset, sizeof(fig->model_asset));
    door->col_handle = WorldGen_Step_0103(model_asset_ptr, fig->segment_base);
    fig->collision_mesh = WorldGen_Step_0104(model_asset_ptr, fig->segment_base, 1);
    WorldGen_Step_0123(door);
    door->work.saved_callback = door->callback;
    door->callback = WorldDoor_Math_0230;
    door->flags |= 0x800;
    door->message_cb = WorldDoor_Step_0233;
    door->work.timer = 0;
    door->work.cooldown = 0;

    switch (WorldDoor_Math_0234(door)) {
        case WORLD_DOOR_INIT_CLOSED:
            fig->pos.y = cfg->closed_y;
            break;
        case WORLD_DOOR_INIT_OPEN:
            fig->pos.y = cfg->open_y;
            door->work.door_flags |= 1;
            break;
        case WORLD_DOOR_INIT_PARTIAL_40:
            fig->pos.y = (f32)(cfg->closed_y + (((f64)(cfg->open_y - cfg->closed_y) * 2.0) / 5.0));
            door->work.door_flags |= 0x0401;
            break;
        case WORLD_DOOR_INIT_PARTIAL_75:
            fig->pos.y = (f32)(cfg->closed_y + ((f64)(cfg->open_y - cfg->closed_y) * 3.0 * 0.25));
            door->work.door_flags |= 0x0800;
            break;
        default:
            break;
    }
    if (door->spawn_info != NULL) {
        WorldGen_Leaf_0039(door);
    }
    CoreObj_Leaf_0044(door->state_stack, &door->state_depth, 1);
    WorldDoor_AdvanceCurrentState(door, &gStaticData_1485);
    return NULL;
}

void *WorldDoor_Math_0219(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    void *raw_player = gGameState.state_field_2960;
    DoorsAndGatesWorldDoorFigureV2 *player_fig = raw_player;
    s32 *player_flags_ptr = NULL;

    memcpy(&player_flags_ptr, &gGameState.state_field_2964, sizeof(player_flags_ptr));
    if (WorldGen_Math_0148(&door->spawn_info->pos, &player_fig->pos) > 1200.0f) {
        door->callback(door);
        return NULL;
    }
    memcpy(&fig->env_color_a, &gWorkMem_0471, sizeof(fig->env_color_a));
    memcpy(&fig->env_color_b, &gWorkMem_0410, sizeof(fig->env_color_b));
    if (door->work.door_flags & 4) {
        door->work.door_flags &= (u16)~4U;
    } else {
        WorldGen_Leaf_0159(fig, &door->work.offset);
    }
    WorldDoor_DispatchStep(door, &gStaticData_1486);

    if (!(door->work.door_flags & 0x1000) && (door->work.door_flags & 0x2000) &&
        (*player_flags_ptr & 0x2000) && (door->work.cooldown == 0)) {
        f32 delta_y = door->work.offset.y - fig->pos.y;
        WorldCameraShakeState *cam = NULL;

        if (delta_y < 0.0f) {
            delta_y *= 0.75f;
        }
        memcpy(&cam, &gWorkMem_0462, sizeof(cam));
        cam->target_y -= delta_y;
        door->work.cooldown = 10;
    } else if (door->work.cooldown != 0) {
        door->work.cooldown--;
    }

    if (door->work.door_flags & 0x1000) {
        door->work.door_flags |= 0x2000;
    } else {
        door->work.door_flags &= (u16)~0x2000U;
    }
    door->work.door_flags &= (u16)~0x1000U;
    if (door->work.door_flags & 2) {
        door->work.door_flags &= (u16)~2U;
        CoreObj_Leaf_0047(door->state_stack, &door->state_depth, 0);
    }
    return NULL;
}

void *WorldDoor_Leaf_0220(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    s32 mode = 1;
    u16 flags = door->work.door_flags;

    if (flags & 0x100) {
        mode = 2;
    }
    if (flags & 0x200) {
        mode = 3;
    }
    if (flags & 0xC00) {
        mode = 4;
    }
    CoreObj_Leaf_0044(door->state_stack, &door->state_depth, mode);
    WorldDoor_AdvanceCurrentState(door, &gStaticData_1486);
    return NULL;
}

void WorldDoor_Leaf_0221(s32 unused) {
    (void)unused;
}

void *WorldDoor_Leaf_0222(void *obj) {
    WorldDoor_DispatchStep(obj, &gStaticData_1487);
    return NULL;
}

void WorldDoor_Math_0223(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    const DoorsAndGatesWorldDoorConfigV3 *cfg;
    f32 span;
    f32 abs_span;
    f32 target_y;
    f32 dist;
    f32 abs_dist;
    f32 norm_pos;
    f32 step_amount;

    switch (WorldDoor_Math_0232(door)) {
        case WORLD_DOOR_BLOCK_PLAYER:
            fig->pos.y = WorldDoor_ComputeJitterY(door->work.offset.y);
            door->work.door_flags |= 4;
            return;
        case WORLD_DOOR_BLOCK_PAUSED:
            fig->pos.y = door->work.offset.y;
            door->work.door_flags |= 4;
            return;
        case WORLD_DOOR_BLOCK_NONE:
        default:
            fig->pos.y = door->work.offset.y;
            break;
    }

    cfg = door->work.config;
    span = cfg->open_y - cfg->closed_y;
    abs_span = (span > 0.0f) ? span : -span;
    target_y = (door->work.door_flags & 1) ? cfg->closed_y : cfg->open_y;
    dist = target_y - fig->pos.y;
    abs_dist = (dist > 0.0f) ? dist : -dist;

    if (abs_span != 0.0f) {
        f32 mid_offset = (f32)((f64)(abs_dist / abs_span) - 0.5);

        norm_pos = (mid_offset > 0.0f) ? mid_offset : -mid_offset;
        step_amount = (cfg->speed / 30.0f) * norm_pos * 2.0f;
    } else {
        norm_pos = 1.0f;
        step_amount = 0.0f;
    }
    WorldDoor_Leaf_0231(door, step_amount);

    if (door->work.door_flags & 8) {
        door->work.sound_handle = Archive_Step_0209(cfg->loop_sfx_id, &fig->pos);
        if (Archive_Step_0220(door->work.sound_handle) != 0) {
            Archive_Math_0214(door->work.sound_handle, 50.0f, 200.0f);
            Archive_Math_0215(door->work.sound_handle, 1.5f, 0.0f);
        }
        door->work.door_flags &= (u16)~8U;
    }
    WorldDoor_UpdateLoopSound(&door->work, &fig->pos);

    if ((f64)norm_pos >= 0.495) {
        WorldDoor_FinishMotion(door, fig, 1, 0xFFFFU, 8U);
    }
}

void WorldDoor_Math_0224(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    void *raw_player = gGameState.state_field_2960;
    DoorsAndGatesWorldDoorFigureV2 *player_fig = raw_player;
    s32 trigger_state;
    u16 flags;
    s32 start_move = 0;

    if ((gGameState.state_field_2B38 != 0 && !(door->work.door_flags & 0x80)) ||
        (gGameState.state_field_2BC8 != 0 && !(door->work.door_flags & 0x40))) {
        return;
    }
    trigger_state = WorldDoor_Leaf_0236(door);
    if (trigger_state == 0) {
        flags = door->work.door_flags;
        if (flags & 0x10) {
            if (flags & 8) {
                if (flags & 0x1000) {
                    start_move = 1;
                }
            } else if (door->work.timer < 0x5A) {
                door->work.timer++;
                return;
            } else {
                const DoorsAndGatesWorldDoorConfigV3 *cfg = door->work.config;
                s32 in_range = WorldDoor_Leaf_0235(player_fig->pos.y, cfg->closed_y, cfg->open_y);

                flags = door->work.door_flags;
                if (flags & 1) {
                    if (in_range == 0 || (flags & 0x1000)) {
                        start_move = 1;
                    }
                } else if (in_range != 0 || (flags & 0x1000)) {
                    start_move = 1;
                }
            }
        } else if (flags & 1) {
            if (!(flags & 0x1000)) {
                start_move = 1;
            }
        } else if (flags & 0x1000) {
            start_move = 1;
        }
    } else if (trigger_state == 1) {
        flags = door->work.door_flags;
        start_move = 1;
    }

    if (start_move) {
        door->work.door_flags = (u16)((flags | 0x100) & ~8U);
        door->work.timer = 0;
        Archive_Math_0176(door->work.config->stop_sfx_id, &fig->pos);
        door->work.sound_handle = Archive_Step_0209(door->work.config->loop_sfx_id, &fig->pos);
        if (Archive_Step_0220(door->work.sound_handle) != 0) {
            Archive_Math_0214(door->work.sound_handle, 50.0f, 200.0f);
            Archive_Math_0215(door->work.sound_handle, 1.5f, 0.0f);
        }
        CoreObj_Leaf_0039(door->state_stack, &door->state_depth);
    }
}

void *WorldDoor_Leaf_0225(void *obj) {
    WorldDoor_DispatchStep(obj, &gStaticData_1488);
    return NULL;
}

void WorldDoor_Math_0226(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    f32 step_amount;

    switch (WorldDoor_Math_0232(door)) {
        case WORLD_DOOR_BLOCK_PLAYER:
            fig->pos.y = WorldDoor_ComputeJitterY(door->work.offset.y);
            door->work.door_flags |= 4;
            return;
        case WORLD_DOOR_BLOCK_PAUSED:
            return;
        case WORLD_DOOR_BLOCK_NONE:
        default:
            fig->pos.y = door->work.offset.y;
            break;
    }

    step_amount = (f32)door->work.timer * (door->work.config->speed / 900.0f);
    WorldDoor_Leaf_0231(door, step_amount);
    door->work.progress += step_amount;
    WorldDoor_UpdateLoopSound(&door->work, &fig->pos);
    door->work.timer++;
    if ((door->work.config->speed / 30.0f) <= step_amount) {
        CoreObj_Leaf_0039(door->state_stack, &door->state_depth);
    }
}

void WorldDoor_Math_0227(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    f32 remaining;

    switch (WorldDoor_Math_0232(door)) {
        case WORLD_DOOR_BLOCK_PLAYER:
            fig->pos.y = WorldDoor_ComputeJitterY(door->work.offset.y);
            door->work.door_flags |= 4;
            return;
        case WORLD_DOOR_BLOCK_PAUSED:
            return;
        case WORLD_DOOR_BLOCK_NONE:
        default:
            fig->pos.y = door->work.offset.y;
            break;
    }

    remaining = WorldDoor_Leaf_0231(door, door->work.config->speed / 30.0f);
    WorldDoor_UpdateLoopSound(&door->work, &fig->pos);
    if (remaining <= door->work.progress) {
        CoreObj_Leaf_0039(door->state_stack, &door->state_depth);
    }
}

void WorldDoor_Math_0228(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    f32 step_amount;

    switch (WorldDoor_Math_0232(door)) {
        case WORLD_DOOR_BLOCK_PLAYER:
            fig->pos.y = WorldDoor_ComputeJitterY(door->work.offset.y);
            door->work.door_flags |= 4;
            return;
        case WORLD_DOOR_BLOCK_PAUSED:
            return;
        case WORLD_DOOR_BLOCK_NONE:
        default:
            fig->pos.y = door->work.offset.y;
            break;
    }

    step_amount = (f32)door->work.timer * (door->work.config->speed / 900.0f);
    WorldDoor_Leaf_0231(door, step_amount);
    WorldDoor_UpdateLoopSound(&door->work, &fig->pos);
    door->work.timer--;
    if (door->work.timer <= 0) {
        WorldDoor_FinishMotion(door, fig, 0, 0x7FFFU, 0U);
    }
}

void WorldDoor_Leaf_0229(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    u16 flags;

    if (door->work.door_flags & 0x20) {
        door->work.door_flags |= 0x200;
    }
    flags = door->work.door_flags;
    if (flags & 0xC00) {
        flags &= (u16)~0x0C00U;
        door->work.door_flags = flags;
    }
    door->work.door_flags = (u16)((flags & ~0x0100U) | 2);
}

void WorldDoor_Math_0230(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;

    WorldGen_Leaf_0125(door);
    if (Archive_Step_0220(door->work.sound_handle) != 0) {
        Archive_Step_0211(door->work.sound_handle);
    }
    door->message_cb = NULL;
    door->flags &= (u16)~0x0800U;
    door->work.offset.x = 0.0f;
    door->work.offset.y = 0.0f;
    door->work.offset.z = 0.0f;
    door->work.saved_callback(door);
}

f32 WorldDoor_Leaf_0231(void *obj, f32 delta) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    f32 target_y = (door->work.door_flags & 1) ? door->work.config->closed_y : door->work.config->open_y;
    f32 cur_y = fig->pos.y;
    f32 diff = target_y - cur_y;

    if (diff < 0.0f) {
        fig->pos.y = cur_y - delta;
        return -diff;
    }
    fig->pos.y = cur_y + delta;
    return diff;
}

s32 WorldDoor_Math_0232(void *obj) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;
    DoorsAndGatesWorldDoorFigureV2 *fig = door->figure;
    void *raw_player = gGameState.state_field_2960;
    DoorsAndGatesWorldDoorFigureV2 *player_fig = raw_player;
    const DoorsAndGatesWorldDoorConfigV3 *cfg;
    void *bounds_raw = &gStaticData_1484;
    const WorldDoorBounds *bounds_table = bounds_raw;
    void *char_offsets_raw = &kFloatConst_0004;
    const f32 *char_offsets = char_offsets_raw;
    const WorldDoorBounds *bounds;
    f32 limit_y;
    f32 door_y;
    f32 player_y;
    f32 door_x;
    f32 player_x;
    f32 door_z;
    f32 player_z;

    if (gGameState.state_field_2908 & 0x40) {
        if (Archive_Step_0220(door->work.sound_handle) != 0) {
            Archive_Step_0218(door->work.sound_handle, &fig->pos);
            if (Archive_Step_0222(door->work.sound_handle) == 0) {
                Archive_Step_0221(door->work.sound_handle, 1);
            }
        }
        return 2;
    }

    if (Archive_Step_0220(door->work.sound_handle) != 0) {
        if (Archive_Step_0222(door->work.sound_handle) != 0) {
            Archive_Step_0221(door->work.sound_handle, 0);
        }
    }

    cfg = door->work.config;
    if (cfg->bounds_id == 0) {
        return 0;
    }
    limit_y = (door->work.door_flags & 1) ? cfg->open_y : cfg->closed_y;
    door_y = fig->pos.y;
    if (limit_y <= door_y) {
        return 0;
    }
    player_y = player_fig->pos.y;
    if (door_y < player_y) {
        return 0;
    }
    if (player_y < (door_y - char_offsets[(s16)gWorkMem_0435])) {
        return 0;
    }

    bounds = &bounds_table[cfg->bounds_id];
    door_x = fig->pos.x;
    player_x = player_fig->pos.x;
    if (player_x <= ((f32)bounds->min_x + door_x)) {
        return 0;
    }
    if (((f32)bounds->max_x + door_x) <= player_x) {
        return 0;
    }
    door_z = fig->pos.z;
    player_z = player_fig->pos.z;
    if (player_z <= ((f32)bounds->min_z + door_z)) {
        return 0;
    }
    if (((f32)bounds->max_z + door_z) <= player_z) {
        return 0;
    }
    return 1;
}

s32 WorldDoor_Step_0233(void *obj, void *sender) {
    DoorsAndGatesWorldDoorObjectV2 *door = obj;

    if (sender == &gWorkMem_0115) {
        door->work.door_flags |= 0x1000;
    }
    return WorldGen_Leaf_0157(door->figure, sender, &door->work.offset);
}
