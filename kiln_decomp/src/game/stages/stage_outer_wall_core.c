/* Outer Wall stage core actors: rotating mechanisms, target VFX trackers, and sliding gates/doors. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_outer_wall_core.h"

static const s16 sGearAngleSteps[] = {
    136, 204, -204, -136, 273, -136,
};

static const u16 sDoorFlagIds[] = {
    0, 0x0246U,
};

static const StageOuterWallOuterWallGateConfig sGateConfigs[] = {
    { 70.0f, 120.0f, 0x0243U, 0 },
    { -20.0f, 30.0f, 0x0244U, 0 },
    { 370.0f, 420.0f, 0x0245U, 0 },
    { 580.0f, 630.0f, 0x0246U, 0 },
};

static u32 sOuterWallFlags = 0;

static void *OuterWall_ResolveSegOffset(u32 seg_offset) {
    void *ptr = NULL;
    size_t copy_len = sizeof(seg_offset) < sizeof(ptr) ? sizeof(seg_offset) : sizeof(ptr);

    memcpy(&ptr, &seg_offset, copy_len);
    return ptr;
}

static void OuterWall_DispatchGearState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_GEAR_STEP_0:
            StageOuterWall_Step_0002(obj);
            break;
        case OUTER_WALL_GEAR_STEP_1:
            StageOuterWall_Leaf_0003(obj);
            break;
        case OUTER_WALL_GEAR_STEP_2:
            StageOuterWall_Leaf_0004(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_DispatchTrackerState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_TRACKER_STEP_0:
            StageOuterWall_Leaf_0007(obj);
            break;
        case OUTER_WALL_TRACKER_STEP_1:
            StageOuterWall_Step_0008(obj);
            break;
        case OUTER_WALL_TRACKER_STEP_2:
            StageOuterWall_Math_0009(obj);
            break;
        case OUTER_WALL_TRACKER_STEP_3:
            StageOuterWall_Leaf_0010(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_DispatchDoorState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_DOOR_STEP_0:
            StageOuterWall_Math_0014(obj);
            break;
        case OUTER_WALL_DOOR_STEP_1:
            StageOuterWall_Leaf_0015(obj);
            break;
        case OUTER_WALL_DOOR_STEP_2:
            StageOuterWall_Leaf_0019(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_DispatchDoorSubState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_DOOR_SUB_0:
            StageOuterWall_Leaf_0016(obj);
            break;
        case OUTER_WALL_DOOR_SUB_1:
            StageOuterWall_Leaf_0017(obj);
            break;
        case OUTER_WALL_DOOR_SUB_2: {
            s32 arg_bits = 0;
            size_t copy_len = sizeof(arg_bits) < sizeof(obj) ? sizeof(arg_bits) : sizeof(obj);

            memcpy(&arg_bits, &obj, copy_len);
            StageOuterWall_Leaf_0018(arg_bits);
            break;
        }
        default:
            break;
    }
}

static void OuterWall_DispatchGateState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_GATE_STEP_0:
            StageOuterWall_Math_0024(obj);
            break;
        case OUTER_WALL_GATE_STEP_1:
            StageOuterWall_Leaf_0025(obj);
            break;
        case OUTER_WALL_GATE_STEP_2:
            StageOuterWall_Leaf_0029(obj);
            break;
        default:
            break;
    }
}

static void OuterWall_DispatchGateSubState(OuterWallObject *obj, u8 state_index) {
    switch (state_index) {
        case OUTER_WALL_GATE_SUB_0:
            StageOuterWall_Leaf_0026(obj);
            break;
        case OUTER_WALL_GATE_SUB_1:
            StageOuterWall_Leaf_0027(obj);
            break;
        case OUTER_WALL_GATE_SUB_2: {
            s32 arg_bits = 0;
            size_t copy_len = sizeof(arg_bits) < sizeof(obj) ? sizeof(arg_bits) : sizeof(obj);

            memcpy(&arg_bits, &obj, copy_len);
            StageOuterWall_Leaf_0028(arg_bits);
            break;
        }
        default:
            break;
    }
}

void * StageOuterWall_Leaf_0001(void *node) {
    OuterWallObject *obj = node;
    s16 next_depth = (s16)(obj->state_depth + 1);
    StageOuterWallOuterWallStateSlotV2 *slot = &obj->state_stack[next_depth];

    obj->state_depth = next_depth;
    slot->call_count++;
    OuterWall_DispatchGearState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void * StageOuterWall_Step_0002(void *node) {
    OuterWallObject *obj = node;
    OuterWallSpawnData *spawn = obj->spawn_data;
    StageOuterWallOuterWallFigureV2 *fig;
    u32 diff_flags;
    s32 sound_handle;
    StageOuterWallOuterWallStateSlotV2 *slot;

    if ((gGameState.state_field_2858 & 0x10) && ((spawn->kind % 3U) == 1U)) {
        obj->callback(obj);
        return NULL;
    }

    obj->u.gear.angles = &sGearAngleSteps[spawn->kind];
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->seg_asset = OuterWall_ResolveSegOffset(CVL_SEG06_OFF_014880);
    fig->flags |= 0x900U;
    fig->asset_bank = gGameState.state_field_2B14;
    memcpy(fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));
    fig->anim_or_col = WorldGen_Step_0104(fig->seg_asset, gGameState.state_field_2B14, 8);

    obj->u.gear.vfx = NULL;
    obj->u.gear.angle_step = *obj->u.gear.angles;
    obj->u.gear.frame_count = gGameState.state_field_2918;

    diff_flags = (u32)gGameState.state_field_2858;
    if (diff_flags & 0x10U) {
        obj->u.gear.angle_step = (s16)(obj->u.gear.angle_step / 2);
        diff_flags = gWorkMem_0432;
    }
    if (diff_flags & 0x40U) {
        obj->u.gear.angle_step = (s16)(obj->u.gear.angle_step * 2);
    }

    obj->u.gear.saved_callback = obj->callback;
    obj->callback = StageOuterWall_Leaf_0005;

    if (StageOuterWall_Leaf_0011(obj, fig) == 0) {
        obj->callback(obj);
        return NULL;
    }

    sound_handle = Archive_Step_0209(0x187U, &fig->pos);
    obj->u.gear.sound_handle = sound_handle;
    if (Archive_Step_0220(sound_handle) != 0) {
        Archive_Math_0214(obj->u.gear.sound_handle, 40.0f, 100.0f);
        Archive_Math_0215(obj->u.gear.sound_handle, 3.0f, 0.0f);
        Archive_Step_0212(obj->u.gear.sound_handle, 0);
    }

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    slot = &obj->state_stack[obj->state_depth];
    slot->call_count++;
    OuterWall_DispatchGearState(obj, slot->state_index);
    return NULL;
}

void * StageOuterWall_Leaf_0003(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *fig = obj->fig;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        StageOuterWallOuterWallStateSlotV2 *slot;

        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchGearState(obj, slot->state_index);
        return NULL;
    }

    obj->u.gear.frame_count++;
    fig->rot.x = (s16)(obj->u.gear.angle_step * obj->u.gear.frame_count);
    return NULL;
}

void StageOuterWall_Leaf_0004(void *node) {
    OuterWallObject *obj = node;

    obj->callback(obj);
}

s32 StageOuterWall_Leaf_0005(void *node) {
    OuterWallObject *obj = node;

    if (Archive_Step_0220(obj->u.gear.sound_handle) != 0) {
        Archive_Step_0211(obj->u.gear.sound_handle);
    }
    if (obj->u.gear.vfx != NULL) {
        Flags_SetHighBit16(obj->u.gear.vfx);
    }
    obj->u.gear.saved_callback(obj);
    return 0;
}

void * StageOuterWall_Leaf_0006(void *node) {
    OuterWallObject *obj = node;
    s16 next_depth = (s16)(obj->state_depth + 1);
    StageOuterWallOuterWallStateSlotV2 *slot = &obj->state_stack[next_depth];

    obj->state_depth = next_depth;
    slot->call_count++;
    OuterWall_DispatchTrackerState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageOuterWall_Leaf_0007(void *node) {
    OuterWallObject *obj = node;

    obj->callback(obj);
}

void * StageOuterWall_Step_0008(void *node) {
    OuterWallObject *obj = node;
    s32 idx;

    for (idx = 0; idx < 6; idx++) {
        if (obj->u.tracker.targets[idx] != NULL) {
            break;
        }
    }

    if (idx < 6) {
        StageOuterWallOuterWallStateSlotV2 *slot;

        if (StageOuterWall_Leaf_0011(obj, obj->u.tracker.targets[idx]) == 0) {
            obj->callback(obj);
            return NULL;
        }
        obj->u.tracker.active_index = (s16)idx;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchTrackerState(obj, slot->state_index);
    }
    return NULL;
}

void StageOuterWall_Math_0009(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *player_fig = NULL;
    f32 player_z;
    f32 active_z;
    f32 best_dist;
    s16 best_idx;
    s16 idx;
    OuterWallVfx *vfx;
    size_t ptr_copy_len = sizeof(gWorkMem_0460) < sizeof(player_fig) ? sizeof(gWorkMem_0460) : sizeof(player_fig);

    if (obj->u.tracker.targets[obj->u.tracker.active_index] == NULL) {
        Flags_SetHighBit16(obj->u.tracker.vfx);
        obj->u.tracker.vfx = NULL;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
        return;
    }

    memcpy(&player_fig, &gWorkMem_0460, ptr_copy_len);
    player_z = player_fig->pos.z;
    best_idx = obj->u.tracker.active_index;
    active_z = obj->u.tracker.targets[best_idx]->pos.z;
    best_dist = (active_z < player_z) ? -(active_z - player_z) : (active_z - player_z);

    for (idx = 0; idx < 6; idx++) {
        StageOuterWallOuterWallFigureV2 *target = obj->u.tracker.targets[idx];

        if (target != NULL) {
            f32 cand_z = target->pos.z;
            f32 cand_dist = (cand_z < player_z) ? -(cand_z - player_z) : (cand_z - player_z);

            if (cand_dist < best_dist) {
                best_dist = cand_dist;
                best_idx = idx;
            }
        }
    }

    vfx = obj->u.tracker.vfx;
    if ((f64)best_dist < 100.0) {
        vfx->type_flags |= 0x0100U;
        vfx->type_flags |= 0x0800U;
    } else {
        vfx->type_flags &= 0xFEFFU;
        vfx->type_flags &= 0xF7FFU;
    }

    if (best_idx != obj->u.tracker.active_index) {
        Flags_SetHighBit16(obj->u.tracker.vfx);
        obj->u.tracker.vfx = NULL;
        if (StageOuterWall_Leaf_0011(obj, obj->u.tracker.targets[best_idx]) == 0) {
            obj->callback(obj);
            return;
        }
        obj->u.tracker.active_index = best_idx;
    }
}

void StageOuterWall_Leaf_0010(void *node) {
    OuterWallObject *obj = node;

    obj->callback(obj);
}

s32 StageOuterWall_Leaf_0011(void *node, void *target) {
    OuterWallObject *obj = node;
    OuterWallVfx *vfx;
    OuterWallVfxPart *part_a;
    OuterWallVfxPart *part_b;
    s16 duration = 0x5DC;

    if (gWorkMem_0432 & 0x10U) {
        duration = 0x1F4;
    }
    if (gWorkMem_0432 & 0x40U) {
        duration = 0x7D0;
    }

    vfx = GfxVfx_Step_0008(target);
    if (vfx == NULL) {
        return 0;
    }

    obj->u.gear.vfx = vfx;
    vfx->render_flags &= 0xF9FFU;
    vfx->render_flags |= 0x0400U;
    vfx->render_flags &= 0xFFFCU;
    vfx->render_flags |= 0x0003U;

    part_a = GfxVfx_Step_0010(target, 1);
    if (part_a == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(vfx, part_a, 9);
    part_a->offset_x = -650.0f;
    part_a->speed_y = 30.0f;
    part_a->flags = 0x4001U;
    part_a->lifetime = duration;
    part_a->range = 1300.0f;

    part_b = GfxVfx_Step_0010(target, 1);
    if (part_b == NULL) {
        return 0;
    }
    GfxVfx_Leaf_0014(vfx, part_b, 9);
    part_b->angle_z = 0x4000;
    part_b->offset_z = -650.0f;
    part_b->speed_y = 30.0f;
    part_b->flags = 0x4001U;
    part_b->lifetime = duration;
    part_b->range = 1300.0f;
    return 1;
}

void StageOuterWall_Leaf_0012(void *node) {
    OuterWallObject *obj = node;

    if (obj->u.tracker.vfx != NULL) {
        Flags_SetHighBit16(obj->u.tracker.vfx);
    }
    obj->u.tracker.post_vfx_callback(obj);
}

void * StageOuterWall_Leaf_0013(void *node) {
    OuterWallObject *obj = node;
    s16 next_depth = (s16)(obj->state_depth + 1);
    StageOuterWallOuterWallStateSlotV2 *slot = &obj->state_stack[next_depth];

    obj->state_depth = next_depth;
    slot->call_count++;
    OuterWall_DispatchDoorState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void * StageOuterWall_Math_0014(void *node) {
    OuterWallObject *obj = node;
    OuterWallSpawnData *spawn = obj->spawn_data;
    StageOuterWallOuterWallFigureV2 *fig;
    u16 flag_id;
    s32 flag_set;
    StageOuterWallOuterWallStateSlotV2 *slot;

    obj->u.door.flag_ptr = &sDoorFlagIds[spawn->kind];
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->seg_asset = OuterWall_ResolveSegOffset(CVL_SEG06_OFF_017A38);
    fig->flags |= 0x900U;
    fig->asset_bank = gGameState.state_field_2B14;
    memcpy(fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));

    obj->kind_id |= 0x1000U;
    obj->col_data = WorldGen_Step_0103(fig->seg_asset, fig->asset_bank);
    fig->anim_or_col = WorldGen_Step_0104(fig->seg_asset, fig->asset_bank, 1);
    obj->kind_id |= 0x0800U;
    obj->col_callback = StageOuterWall_Step_0020;

    WorldGen_Leaf_0159(fig, &obj->u.door.base_pos);
    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->u.door.saved_callback = obj->callback;
    obj->callback = StageOuterWall_Step_0022;
    WorldGen_Leaf_0039(obj);

    flag_id = *obj->u.door.flag_ptr;
    flag_set = 0;
    if (flag_id != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, (s32)flag_id);
    }

    if ((flag_id == 0) || (flag_set != 0)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchDoorState(obj, slot->state_index);
        return NULL;
    }

    fig->pos.x = (f32)((f64)spawn->pos.x + 27.0);
    fig->anim_or_col = WorldGen_Step_0104(fig->seg_asset, fig->asset_bank, 8);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    slot = &obj->state_stack[obj->state_depth];
    slot->call_count++;
    OuterWall_DispatchDoorState(obj, slot->state_index);
    return NULL;
}

void * StageOuterWall_Leaf_0015(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *fig = obj->fig;
    s16 next_depth;
    StageOuterWallOuterWallStateSlotV2 *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchDoorState(obj, slot->state_index);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &obj->u.door.base_pos);
    memcpy(fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));

    next_depth = (s16)(obj->state_depth + 1);
    obj->state_depth = next_depth;
    slot = &obj->state_stack[next_depth];
    slot->call_count++;
    OuterWall_DispatchDoorSubState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageOuterWall_Leaf_0016(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *fig = obj->fig;
    u16 flag_id = *obj->u.door.flag_ptr;
    s32 flag_set = 0;

    if (flag_id != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, (s32)flag_id);
    }
    if (flag_set != 0) {
        fig->anim_or_col = WorldGen_Step_0104(fig->seg_asset, fig->asset_bank, 1);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0017(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *fig = obj->fig;
    OuterWallSpawnData *spawn = obj->spawn_data;
    u16 frame_tick = 0;

    fig->pos.x = (f32)((f64)fig->pos.x - 0.166666666667);
    memcpy(&frame_tick, &gWorkMem_0421, sizeof(frame_tick));
    if ((frame_tick % 15U) == 1U) {
        f32 scale_val = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.5) + 1.2);
        Vec3f part_scale;
        Vec3f part_pos;
        void *sprite;

        part_scale.x = scale_val;
        part_scale.y = scale_val;
        part_scale.z = scale_val;
        part_pos.x = (f32)((f64)spawn->pos.x + 2.0);
        part_pos.y = (f32)((f64)spawn->pos.y + 12.0);
        part_pos.z = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 22.0) + (f64)spawn->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &part_pos, 0x20000000);
        if (sprite != NULL) {
            OuterWallSpriteCallback cb = StageOuterWall_Leaf_0021;
            void *cb_ptr = NULL;
            u32 color_val = 0x908050FFU;
            s32 color_arg = 0;
            size_t cb_len = sizeof(cb) < sizeof(cb_ptr) ? sizeof(cb) : sizeof(cb_ptr);

            UiSprite_Math_0138(sprite, &part_scale, 0x2000U);
            memcpy(&color_arg, &color_val, sizeof(color_arg));
            UiSprite_Step_0144(sprite, color_arg, 0x0800U);
            memcpy(&cb_ptr, &cb, cb_len);
            UiSprite_Step_0152(sprite, cb_ptr);
        }
    }

    if (fig->pos.x < spawn->pos.x) {
        if (Archive_Step_0220(obj->u.door.sound_handle) != 0) {
            Archive_Step_0211(obj->u.door.sound_handle);
            obj->u.door.sound_handle = 0;
        }
        fig->pos.x = spawn->pos.x;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0018(s32 unused_param) {
    (void)unused_param;
}

void StageOuterWall_Leaf_0019(void *node) {
    OuterWallObject *obj = node;

    obj->callback(obj);
}

s32 StageOuterWall_Step_0020(void *node, void *col_arg) {
    OuterWallObject *obj = node;

    return WorldGen_Leaf_0157(obj->fig, col_arg, &obj->u.door.base_pos);
}

void StageOuterWall_Leaf_0021(void *sprite) {
    Vec3f scale_delta = { 0.01f, 0.01f, 0.01f };
    Vec3f vel_delta = { 0.0f, -0.5f, 0.0f };

    UiSprite_Math_0136(sprite, &vel_delta, 0x4000U);
    UiSprite_Math_0138(sprite, &scale_delta, 0x4000U);
}

s32 StageOuterWall_Step_0022(void *node) {
    OuterWallObject *obj = node;

    obj->kind_id &= 0xF7FFU;
    WorldGen_Leaf_0125(obj);
    obj->u.door.saved_callback(obj);
    return 0;
}

void * StageOuterWall_Leaf_0023(void *node) {
    OuterWallObject *obj = node;
    s16 next_depth = (s16)(obj->state_depth + 1);
    StageOuterWallOuterWallStateSlotV2 *slot = &obj->state_stack[next_depth];

    obj->state_depth = next_depth;
    slot->call_count++;
    OuterWall_DispatchGateState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void * StageOuterWall_Math_0024(void *node) {
    OuterWallObject *obj = node;
    const StageOuterWallOuterWallGateConfig *cfg = &sGateConfigs[obj->spawn_data->kind];
    StageOuterWallOuterWallFigureV2 *fig;
    u16 flag_id;
    s32 flag_set;
    StageOuterWallOuterWallStateSlotV2 *slot;

    obj->u.gate.cfg = cfg;
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->seg_asset = OuterWall_ResolveSegOffset(CVL_SEG06_OFF_018C30);
    fig->flags |= 0x900U;
    fig->asset_bank = gGameState.state_field_2B14;
    memcpy(fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));

    obj->kind_id |= 0x1000U;
    obj->col_data = WorldGen_Step_0103(fig->seg_asset, fig->asset_bank);
    fig->anim_or_col = WorldGen_Step_0104(fig->seg_asset, fig->asset_bank, 1);
    obj->kind_id |= 0x0800U;
    obj->col_callback = StageOuterWall_Step_0030;

    WorldGen_Leaf_0159(fig, &obj->u.gate.base_pos);
    fig->pos.y = cfg->closed_y;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->u.gate.saved_callback = obj->callback;
    obj->callback = StageOuterWall_Step_0031;
    WorldGen_Leaf_0039(obj);

    flag_id = cfg->flag_id;
    flag_set = 0;
    if (flag_id != 0) {
        flag_set = CoreObj_Leaf_0106(gWorkMem_0431, (s32)flag_id);
    }

    if ((flag_id != 0) && (flag_set != 0)) {
        fig->pos.y = cfg->open_y;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchGateState(obj, slot->state_index);
        return NULL;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    slot = &obj->state_stack[obj->state_depth];
    slot->call_count++;
    OuterWall_DispatchGateState(obj, slot->state_index);
    return NULL;
}

void * StageOuterWall_Leaf_0025(void *node) {
    OuterWallObject *obj = node;
    StageOuterWallOuterWallFigureV2 *fig = obj->fig;
    s16 next_depth;
    StageOuterWallOuterWallStateSlotV2 *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_data->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->call_count++;
        OuterWall_DispatchGateState(obj, slot->state_index);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, &obj->u.gate.base_pos);
    memcpy(fig->color_18, &gGameState.state_field_2B0C, sizeof(fig->color_18));
    memcpy(fig->color_24, &gGameState.state_field_007C, sizeof(fig->color_24));

    next_depth = (s16)(obj->state_depth + 1);
    obj->state_depth = next_depth;
    slot = &obj->state_stack[next_depth];
    slot->call_count++;
    OuterWall_DispatchGateSubState(obj, slot->state_index);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageOuterWall_Leaf_0026(void *node) {
    OuterWallObject *obj = node;
    u32 kind_masks[4] = {
        0x10000000U,
        0x20000000U,
        0x40000000U,
        0x80000000U,
    };
    u32 flags = sOuterWallFlags;

    if (flags & 0x00200000U) {
        obj->fig->pos.y = obj->u.gate.cfg->open_y;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    if ((kind_masks[obj->spawn_data->kind] & flags) && (flags & 0x00010000U)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}
