/* Stage mechanism actors: falling blocks, torch/vfx emitters, floating platforms, and proximity triggers. */

#include "game_api.h"
#include "world/stage_mechanisms_core.h"

#define WORLD_MECH_GRID_COUNT 13
#define WORLD_MECH_PROXIMITY_RANGE 100.0
#define WORLD_MECH_PHASE_A_MAX 482
#define WORLD_MECH_PHASE_B_MAX 198

static s32 WorldMech_ReadS32FromU32Global(const void *global_addr) {
    s32 val = 0;
    memcpy(&val, global_addr, sizeof(val));
    return val;
}

static void *WorldMech_ReadPtrFromGlobal(const void *global_addr) {
    void *ptr = NULL;
    memcpy(&ptr, global_addr, sizeof(ptr));
    return ptr;
}

static void WorldMech_DispatchSubState(WorldMechObject *obj, void *table_sym) {
    WorldMechStateFn *table = table_sym;
    WorldMechStateEntry *entry;

    obj->state_depth += 1;
    entry = &obj->state_stack[obj->state_depth];
    entry->step += 1;
    table[entry->state](obj);
    obj->state_depth -= 1;
}

static void WorldMech_AdvanceAndRunState(WorldMechObject *obj, void *table_sym) {
    WorldMechStateFn *table = table_sym;
    WorldMechStateEntry *entry;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    entry = &obj->state_stack[obj->state_depth];
    entry->step += 1;
    table[entry->state](obj);
}

static s32 WorldMech_IsPlayerNearFigure(const WorldMechObject *obj) {
    WorldMechFigure *figure = obj->figure;
    WorldMechFigure *player = WorldMech_ReadPtrFromGlobal(&gWorkMem_0460);
    f32 dx;
    f32 dy;
    f32 dz;

    dx = (player->pos.x < figure->pos.x) ? -(player->pos.x - figure->pos.x)
                                         : (player->pos.x - figure->pos.x);
    if ((f64)dx >= WORLD_MECH_PROXIMITY_RANGE) {
        return 0;
    }

    dy = (player->pos.y < figure->pos.y) ? -(player->pos.y - figure->pos.y)
                                         : (player->pos.y - figure->pos.y);
    if ((f64)dy >= WORLD_MECH_PROXIMITY_RANGE) {
        return 0;
    }

    dz = (player->pos.z < figure->pos.z) ? -(player->pos.z - figure->pos.z)
                                         : (player->pos.z - figure->pos.z);
    return ((f64)dz < WORLD_MECH_PROXIMITY_RANGE) ? 1 : 0;
}

s32 WorldMech_Leaf_0001(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsCoreWorldMechSpawnData *spawn = obj->spawn_data;
    WorldMechFigure *figure = obj->figure;
    f64 spread;
    f32 sprite_scale[3];
    f32 sprite_pos[3];
    s32 row;
    s32 col;
    void *sprite;

    if (figure->pos.y < spawn->target_y) {
        sprite_scale[0] = 2.20000005f;
        sprite_scale[1] = 2.20000005f;
        sprite_scale[2] = 2.20000005f;
        spread = (f64)obj->work.drop.desc->spread_size;

        for (row = 0; row < 4; row++) {
            for (col = 0; col < 4; col++) {
                s32 rand_x = CoreObj_Leaf_0102(0x4E20) - 0x2710;
                s32 rand_z;

                sprite_pos[0] = (f32)((((f64)rand_x * 0.0001) * 5.0) +
                                      ((f64)figure->pos.x + ((spread * ((f64)row - 1.5)) / 2.0)));
                sprite_pos[1] = (f32)((f64)figure->pos.y + 12.0);
                rand_z = CoreObj_Leaf_0102(0x4E20) - 0x2710;
                sprite_pos[2] = (f32)((((f64)rand_z * 0.0001) * 5.0) +
                                      ((f64)figure->pos.z + ((spread * ((f64)col - 1.5)) / 2.0)));

                sprite = UiSprite_Step_0113(0x1E, 0x1E, sprite_pos, 0x20000000);
                if (sprite != NULL) {
                    UiSprite_Math_0138(sprite, sprite_scale, 0x2000);
                    UiSprite_Step_0144(sprite, 0x9090A0FFU, 0x800);
                }
            }
        }

        figure->pos.y = spawn->target_y;
        obj->work.drop.vel_y = 0.0f;
        Archive_Math_0176(0x160, &figure->pos);
        Archive_Math_0176(0x105, &figure->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return 0;
    }

    obj->work.drop.vel_y += -0.108888887f;
    return 0;
}

void WorldMech_Leaf_0002(void *node) {
    WorldMechObject *obj = node;

    if (obj->work.drop.timer < 0x3C) {
        obj->work.drop.timer += 1;
        return;
    }

    obj->work.drop.timer = 0;
    obj->work.drop.vel_y = 0.266666681f;
    Archive_Math_0176(0x2CD, &obj->figure->pos);
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
}

void WorldMech_Leaf_0003(void *node) {
    WorldMechObject *obj = node;

    obj->callback(obj);
}

void *WorldMech_Leaf_0004(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsCoreWorldMechSpawnData *spawn = obj->spawn_data;
    void *stage_raw = &gWorkMem_0445;
    s16 *stage_ptr = stage_raw;
    s16 stage_id = *stage_ptr;
    u16 idx = spawn->entry_index;
    void *tbl_raw;
    WorldMechStageTableEntry16 *tbl;

    switch (stage_id) {
        case WORLD_MECH_STAGE_08:
            tbl_raw = &gStaticData_1509;
            tbl = tbl_raw;
            return &tbl[idx];
        case WORLD_MECH_STAGE_14:
            tbl_raw = &gStaticData_1510;
            tbl = tbl_raw;
            return &tbl[idx];
        default:
            return NULL;
    }
}

s32 WorldMech_Leaf_0005(void *node) {
    WorldMechObject *obj = node;
    WorldMechFigure *figure = obj->figure;
    u32 stage_flags = (u32)WorldMech_ReadS32FromU32Global(&gWorkMem_0432);
    s16 duration = 0x5DC;
    WorldMechVfxNode *vfx;

    if (stage_flags & 0x10U) {
        duration = 0x1F4;
    }
    if (stage_flags & 0x40U) {
        duration = 0x9C4;
    }

    vfx = GfxVfx_Step_0012(figure, 1, 0x900);
    if (vfx == NULL) {
        return 0;
    }

    obj->work.vfx.vfx_node = vfx;
    vfx->mode_flags = (vfx->mode_flags & 0xF9FFU) | 0x400U;
    vfx->mode_flags = (vfx->mode_flags & 0xFFFCU) | 3U;
    vfx->kind = 0x4001;
    vfx->duration = duration;
    vfx->rot_x = 0;
    vfx->rot_y = 0;
    vfx->rot_z = 0;
    vfx->offset.x = 0.0f;
    vfx->offset.y = 0.0f;
    vfx->offset.z = 0.0f;
    vfx->scale_min = 40.0f;
    vfx->scale_max = 150.0f;
    return 1;
}

s32 WorldMech_Step_0006(void *node) {
    WorldMechObject *obj = node;

    obj->flags &= 0xF7FFU;
    if (obj->work.vfx.vfx_node != NULL) {
        Flags_SetHighBit16(obj->work.vfx.vfx_node);
    }
    WorldGen_Leaf_0125(obj);
    obj->work.vfx.step_fn(obj);
    return 0;
}

s32 WorldMech_Step_0007(void *node, void *param1) {
    WorldMechObject *obj = node;

    return WorldGen_Leaf_0157(obj->figure, param1, obj->work.vfx.col_data);
}

s32 WorldMech_Leaf_0008(void *node) {
    WorldMechObject *obj = node;
    WorldMechFigure *figure = obj->figure;
    WorldMechFigure *player = WorldMech_ReadPtrFromGlobal(&gWorkMem_0460);
    void *tbl_raw = &gStaticData_1511;
    const WorldMechGridOffset *table = tbl_raw;
    WorldMechVfxNode *vfx = obj->work.vfx.vfx_node;
    f64 player_x = (f64)player->pos.x;
    f64 player_z = (f64)player->pos.z;
    f64 base_x = (f64)figure->pos.x;
    f64 base_z = (f64)figure->pos.z;
    f32 best_dist_sq = 0.0f;
    s16 best_idx = 0;
    s32 i;

    for (i = 0; i < WORLD_MECH_GRID_COUNT; i++) {
        f32 dx = (f32)(player_x - (((f64)table[i].x * 10.0) + base_x));
        f32 dz = (f32)(player_z - (((f64)table[i].z * 10.0) + base_z));
        f32 dist_sq = (dx * dx) + (dz * dz);

        if ((i == 0) || (dist_sq < best_dist_sq)) {
            best_dist_sq = dist_sq;
            best_idx = (s16)i;
        }
    }

    vfx->offset.x = (f32)(((f64)table[best_idx].x * 10.0) * 10.0);
    vfx->offset.z = (f32)(((f64)table[best_idx].z * 10.0) * 10.0);
    return 0;
}

void *WorldMech_Leaf_0009(void *node) {
    WorldMechObject *obj = node;

    WorldMech_DispatchSubState(obj, &gStaticData_1519);
    return NULL;
}

void *WorldMech_Math_0010(void *node) {
    WorldMechObject *obj = node;
    WorldMechFloatDesc *desc;
    WorldMechFigure *figure;

    desc = WorldMech_Leaf_0017(obj);
    obj->work.platform.desc = desc;
    if (desc == NULL) {
        obj->callback(obj);
        return NULL;
    }

    figure = CoreObj_Math_0131(1, WorldMech_ReadPtrFromGlobal(&gWorkMem_0319));
    obj->figure = figure;
    if (figure == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, figure);
    figure->stage_ctx = gGameState.state_field_2B14;
    figure->flags_02 |= 0x900U;
    figure->model_data = desc->model_data;
    figure->slot_18 = WorldMech_ReadS32FromU32Global(&gGameState.state_field_2B0C);
    figure->slot_24 = WorldMech_ReadS32FromU32Global(&gGameState.state_field_007C);
    obj->flags |= 0x1000U;
    obj->model_handle = WorldGen_Step_0103(figure->model_data, figure->stage_ctx);
    figure->anim_ctx = WorldGen_Step_0104(figure->model_data, figure->stage_ctx, 1);
    obj->flags |= 0x800U;
    obj->collision_cb = WorldMech_Step_0018;

    obj->work.platform.active = 0;
    obj->work.platform.prev_active = 0;
    obj->work.platform.state_5c = 0;
    obj->work.platform.vel_y = 0.0f;
    obj->work.platform.bump_vel = 0.0f;
    obj->work.platform.phase_a = (s16)(CoreObj_Leaf_0102(0) % 481);
    obj->work.platform.phase_b = (s16)(CoreObj_Leaf_0102(0) % 197);
    obj->work.platform.col_state = 1;
    obj->work.platform.pos_y = figure->pos.y;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->work.platform.saved_callback = obj->callback;
    obj->callback = WorldMech_Step_0019;
    WorldGen_Leaf_0039(obj);
    WorldMech_AdvanceAndRunState(obj, &gStaticData_1519);
    return NULL;
}

void *WorldMech_Math_0011(void *node) {
    WorldMechObject *obj = node;
    WorldMechFigure *figure = obj->figure;
    s32 *flag_ptr = WorldMech_ReadPtrFromGlobal(&gWorkMem_0461);
    s32 sin_angle;
    s32 cos_angle;
    s16 sin_val;
    s32 cos_val;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->trigger) != 0) {
        WorldMech_AdvanceAndRunState(obj, &gStaticData_1519);
        return NULL;
    }

    WorldGen_Leaf_0159(figure, obj->work.platform.col_data);
    figure->slot_18 = WorldMech_ReadS32FromU32Global(&gGameState.state_field_2B0C);
    figure->slot_24 = WorldMech_ReadS32FromU32Global(&gGameState.state_field_007C);

    if (*flag_ptr < 0) {
        obj->work.platform.active = 1;
    }

    WorldMech_DispatchSubState(obj, &gStaticData_1520);

    obj->work.platform.phase_a += 1;
    if (obj->work.platform.phase_a >= WORLD_MECH_PHASE_A_MAX) {
        obj->work.platform.phase_a = 0;
    }

    obj->work.platform.phase_b += 1;
    if (obj->work.platform.phase_b >= WORLD_MECH_PHASE_B_MAX) {
        obj->work.platform.phase_b = 0;
    }

    sin_angle = (s32)((u32)((f32)obj->work.platform.phase_a * 136.0f) & 0xFFFFU);
    sin_val = (s16)sins((u16)sin_angle);
    cos_angle = (s32)((u32)((f32)obj->work.platform.phase_b * 332.0f) & 0xFFFFU);
    cos_val = coss((u16)cos_angle);

    figure->pos.y = (f32)((((((f64)((f32)cos_val / 32768.0f) * 0.5) +
                              (f64)((f32)sin_val / 32768.0f)) - 1.5) * 1.5) +
                          (f64)obj->work.platform.pos_y);

    obj->work.platform.prev_active = obj->work.platform.active;
    obj->work.platform.active = 0;
    return NULL;
}

void *WorldMech_Leaf_0012(void *node) {
    WorldMechObject *obj = node;
    WorldMechFloatDesc *desc = obj->work.platform.desc;
    WorldMechStateFn *table;
    void *tbl_raw = &gStaticData_1520;
    WorldMechStateEntry *entry;

    table = tbl_raw;
    switch (desc->mode_kind) {
        case WORLD_MECH_FLOAT_MODE_3:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
            entry = &obj->state_stack[obj->state_depth];
            entry->step += 1;
            table[entry->state](obj);
            return NULL;
        case WORLD_MECH_FLOAT_MODE_5:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
            entry = &obj->state_stack[obj->state_depth];
            entry->step += 1;
            table[entry->state](obj);
            return NULL;
        default:
            obj->callback(obj);
            return NULL;
    }
}

void *WorldMech_Leaf_0013(void *node) {
    WorldMechObject *obj = node;

    WorldMech_DispatchSubState(obj, &gStaticData_1521);
    return NULL;
}

void *WorldMech_Math_0014(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsCoreWorldMechSpawnData *spawn = obj->spawn_data;
    WorldMechFigure *figure = obj->figure;
    WorldMechFloatDesc *desc = obj->work.platform.desc;

    if (WorldGen_Leaf_0134((s32)desc->switch_id) != 0) {
        if (obj->work.platform.pos_y <= (spawn->target_y - desc->rise_limit)) {
            if (obj->work.platform.col_state == 1) {
                figure->anim_ctx = WorldGen_Step_0104(figure->model_data, figure->stage_ctx, 8);
                obj->work.platform.col_state = 0;
            }
            obj->work.platform.vel_y = 0.0f;
            return NULL;
        }
        obj->work.platform.active = 1;
    } else if (obj->work.platform.col_state == 0) {
        figure->anim_ctx = WorldGen_Step_0104(figure->model_data, figure->stage_ctx, 1);
        obj->work.platform.col_state = 1;
    }

    WorldMech_DispatchSubState(obj, &gStaticData_1522);
    return NULL;
}

void WorldMech_Math_0015(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsCoreWorldMechSpawnData *spawn = obj->spawn_data;
    WorldMechPlayerMotion *motion = WorldMech_ReadPtrFromGlobal(&gGameState.state_field_2968);
    f32 motion_vel_y = motion->vel_y;

    obj->work.platform.pos_y += obj->work.platform.vel_y;
    if ((f64)motion_vel_y < 0.0) {
        obj->work.platform.bump_vel = motion_vel_y;
    }

    if ((obj->work.platform.active == 1) || (obj->work.platform.prev_active == 1)) {
        f32 target_vel = -0.0566666685f;
        f32 cap_vel = 0.0f;
        f32 cur_vel;
        s32 *flag_ptr;

        if (!(gGameState.state_field_2858 & 0x10)) {
            f64 d_vel = (f64)motion->vel_y;
            f32 bump_vel;

            if (d_vel > 0.0) {
                cap_vel = (f32)((d_vel * 0.8) * -0.0566666685045);
            }
            bump_vel = obj->work.platform.bump_vel;
            if ((f64)bump_vel < 0.0) {
                obj->work.platform.bump_vel = 0.0f;
                cap_vel = (f32)((-(f64)bump_vel * 0.8) * -0.0566666685045);
            }
        }

        if (cap_vel < obj->work.platform.vel_y) {
            obj->work.platform.vel_y = cap_vel;
        }

        if (gGameState.state_field_2858 & 0x10) {
            target_vel = (f32)((f64)(-0.0566666685f) * 0.25);
        } else if (gGameState.state_field_2858 & 0x40) {
            target_vel = (f32)((f64)(-0.0566666685f) * 1.25);
        }

        if ((obj->work.platform.desc->mode_kind == WORLD_MECH_FLOAT_MODE_5) &&
            (WorldGen_Leaf_0134((s32)obj->work.platform.desc->switch_id) != 0)) {
            target_vel = -0.113333337f;
        }

        cur_vel = obj->work.platform.vel_y;
        if (target_vel != cur_vel) {
            if (target_vel < cur_vel) {
                obj->work.platform.vel_y = cur_vel + -0.00266666664f;
                if (obj->work.platform.vel_y < target_vel) {
                    obj->work.platform.vel_y = target_vel;
                }
            } else {
                obj->work.platform.vel_y = cur_vel + 0.00333333341f;
                if (target_vel < obj->work.platform.vel_y) {
                    obj->work.platform.vel_y = target_vel;
                }
            }
        }

        flag_ptr = WorldMech_ReadPtrFromGlobal(&gGameState.state_field_2964);
        if (*flag_ptr < 0) {
            obj->work.platform.vel_y = -0.0113333333f;
        }
    } else {
        f32 cur_vel = obj->work.platform.vel_y;

        if (cur_vel < 0.0833333358f) {
            obj->work.platform.vel_y = cur_vel + 0.00333333341f;
        } else {
            obj->work.platform.vel_y = 0.0833333358f;
        }

        if (spawn->target_y <= obj->work.platform.pos_y) {
            obj->work.platform.pos_y = spawn->target_y;
            obj->work.platform.vel_y = 0.0f;
        }
    }
}

void WorldMech_Leaf_0016(void *node) {
    WorldMechObject *obj = node;

    obj->callback(obj);
}

void *WorldMech_Leaf_0017(void *node) {
    WorldMechObject *obj = node;
    StageMechanismsCoreWorldMechSpawnData *spawn = obj->spawn_data;
    void *stage_raw = &gWorkMem_0445;
    s16 *stage_ptr = stage_raw;
    s16 stage_id = *stage_ptr;
    u16 idx = spawn->entry_index;
    void *tbl_raw;
    WorldMechFloatDesc *tbl;

    switch (stage_id) {
        case WORLD_MECH_STAGE_30:
            tbl_raw = &gStaticData_1516;
            tbl = tbl_raw;
            return &tbl[idx];
        case WORLD_MECH_STAGE_32:
            tbl_raw = &gStaticData_1517;
            tbl = tbl_raw;
            return &tbl[idx];
        case WORLD_MECH_STAGE_39:
            tbl_raw = &gStaticData_1518;
            tbl = tbl_raw;
            return &tbl[idx];
        default:
            return NULL;
    }
}

s32 WorldMech_Step_0018(void *node, void *sender) {
    WorldMechObject *obj = node;

    if (sender == &gWorkMem_0115) {
        obj->work.platform.active = 1;
    }
    return WorldGen_Leaf_0157(obj->figure, sender, obj->work.platform.col_data);
}

s32 WorldMech_Step_0019(void *node) {
    WorldMechObject *obj = node;

    obj->flags &= 0xF7FFU;
    WorldGen_Leaf_0125(obj);
    obj->work.platform.saved_callback(obj);
    return 0;
}

void *WorldMech_Leaf_0020(void *node) {
    WorldMechObject *obj = node;

    WorldMech_DispatchSubState(obj, &gStaticData_1523);
    return NULL;
}

void *WorldMech_Step_0021(void *node) {
    WorldMechObject *obj = node;
    WorldMechFigure *figure;

    figure = CoreObj_Math_0131(0x1000, WorldMech_ReadPtrFromGlobal(&gStaticData_1622));
    obj->figure = figure;
    if (figure == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, figure);
    figure->rot_x = 0;
    figure->rot_y = 0;

    if (WorldMech_Leaf_0028(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0039(obj);
    WorldMech_AdvanceAndRunState(obj, &gStaticData_1523);
    return NULL;
}

void *WorldMech_Leaf_0022(void *node) {
    WorldMechObject *obj = node;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->trigger) != 0) {
        WorldMech_AdvanceAndRunState(obj, &gStaticData_1523);
        return NULL;
    }

    WorldMech_DispatchSubState(obj, &gStaticData_1524);
    return NULL;
}

s32 WorldMech_Leaf_0023(void *node) {
    WorldMechObject *obj = node;
    u16 idx = obj->spawn_data->entry_index;

    switch (idx) {
        case WORLD_MECH_ENTRY_INDEX_0:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
            break;
        case WORLD_MECH_ENTRY_INDEX_1:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
            break;
        case WORLD_MECH_ENTRY_INDEX_2:
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
            break;
        default:
            obj->callback(obj);
            break;
    }
    return 0;
}

s32 WorldMech_Leaf_0024(void *node) {
    WorldMechObject *obj = node;

    if (WorldMech_IsPlayerNearFigure(obj) != 0) {
        obj->work.flags_target->flags |= 0x100;
    } else {
        obj->work.flags_target->flags &= 0xFEFF;
    }
    return 0;
}

s32 WorldMech_Leaf_0025(void *node) {
    WorldMechObject *obj = node;

    if (WorldMech_IsPlayerNearFigure(obj) != 0) {
        obj->work.flags_target->flags |= 0x800;
    } else {
        obj->work.flags_target->flags &= 0xF7FF;
    }
    return 0;
}

s32 WorldMech_Leaf_0026(void *node) {
    WorldMechObject *obj = node;

    if (WorldMech_IsPlayerNearFigure(obj) != 0) {
        obj->work.flags_target->flags |= 0x100;
    } else {
        obj->work.flags_target->flags &= 0xFEFF;
    }
    obj->work.flags_target->flags |= 0x800;
    return 0;
}
