/* Rotating stairway and guillotine stage objects for stage_rot_stairway_core. */
#include <string.h>
#include "game_api.h"
#include "stages/stage_rot_stairway_core.h"

#define ROT_STAIRWAY_GUILLOTINE_SEG 0x060209A0U

static const s16 sStairwayOffsetX[4] = { 14, 4, -4, -14 };
static const s16 sStairwayOffsetY[4] = { -3, 3, 8, 14 };

static const GuillotineVariantConfig sGuillotineConfigs[8] = {
    { ROT_STAIRWAY_GUILLOTINE_SEG, 1U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 0U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 1U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 0U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 2U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 0U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 1U, 0U },
    { ROT_STAIRWAY_GUILLOTINE_SEG, 0U, 0U },
};

static void RotStairway_SyncFigureLight(RotStairwayFigure *fig) {
    fig->color_2B0C[0] = gGameState.state_field_2B0C;
    fig->color_2B0C[1] = gGameState.state_field_2B0D;
    fig->color_2B0C[2] = gGameState.state_field_2B0E;
    fig->color_2B0C[3] = gGameState.pad_gs_2B0F[0];
    fig->param_007C[0] = gGameState.state_field_007C;
    fig->param_007C[1] = gGameState.state_field_007D;
    fig->param_007C[2] = gGameState.state_field_007E;
    fig->param_007C[3] = gGameState.state_field_007F;
}

static void RotStairway_Dispatch(RotStairwayObj *obj, s32 base_index) {
    RotStairwayStateSlot *slot = &obj->state_slots[obj->state_depth];
    s32 entry = base_index + (s32)slot->state;

    switch (entry) {
        case ROT_STAIRWAY_SLOT_INIT:
            StageRotStairway_Step_0002(obj);
            break;
        case ROT_STAIRWAY_SLOT_MAIN:
            StageRotStairway_Math_0003(obj);
            break;
        case ROT_STAIRWAY_SLOT_WAIT_TRIGGER:
            StageRotStairway_Leaf_0004(obj);
            break;
        case ROT_STAIRWAY_SLOT_PRE_DELAY_A:
        case ROT_STAIRWAY_SLOT_PRE_DELAY_B:
            StageRotStairway_Leaf_0005(obj);
            break;
        case ROT_STAIRWAY_SLOT_ROTATE_HALF_A:
        case ROT_STAIRWAY_SLOT_ROTATE_HALF_B:
            StageRotStairway_Leaf_0006(obj);
            break;
        case ROT_STAIRWAY_SLOT_MID_DELAY_A:
        case ROT_STAIRWAY_SLOT_MID_DELAY_B:
            StageRotStairway_Leaf_0007(obj);
            break;
        case ROT_STAIRWAY_SLOT_ROTATE_END_A:
        case ROT_STAIRWAY_SLOT_ROTATE_END_B:
            StageRotStairway_Leaf_0008(obj);
            break;
        case ROT_STAIRWAY_SLOT_STATIC_IDLE:
            StageRotStairway_Leaf_0009(obj);
            break;
        default:
            break;
    }
}

static void Guillotine_Dispatch(GuillotineObj *obj, s32 base_index) {
    RotStairwayStateSlot *slot = &obj->state_slots[obj->state_depth];
    s32 entry = base_index + (s32)slot->state;

    switch (entry) {
        case GUILLOTINE_SLOT_INIT:
            StageRotStairway_Math_0017(obj);
            break;
        case GUILLOTINE_SLOT_MAIN:
            StageRotStairway_Math_0018(obj);
            break;
        case GUILLOTINE_SLOT_TIMED_WAIT_A:
        case GUILLOTINE_SLOT_TIMED_WAIT_C:
            StageRotStairway_Step_0020(obj, 0, 0, 0);
            break;
        case GUILLOTINE_SLOT_DROP_A:
        case GUILLOTINE_SLOT_DROP_B:
        case GUILLOTINE_SLOT_DROP_C:
            StageRotStairway_Leaf_0021(obj);
            break;
        case GUILLOTINE_SLOT_HOLD_A:
        case GUILLOTINE_SLOT_HOLD_B:
        case GUILLOTINE_SLOT_HOLD_C:
            StageRotStairway_Leaf_0022(obj);
            break;
        case GUILLOTINE_SLOT_RAISE_A:
        case GUILLOTINE_SLOT_RAISE_B:
        case GUILLOTINE_SLOT_RAISE_C:
            StageRotStairway_Leaf_0023(obj);
            break;
        case GUILLOTINE_SLOT_PROX_WAIT_B:
        case GUILLOTINE_SLOT_PROX_WAIT_C:
            StageRotStairway_Math_0019(obj, 0, 0, 0);
            break;
        default:
            break;
    }
}

void * StageRotStairway_Leaf_0001(void *node) {
    RotStairwayObj *obj = node;

    obj->state_depth++;
    obj->state_slots[obj->state_depth].sub_step++;
    RotStairway_Dispatch(obj, 0);
    obj->state_depth--;
    return NULL;
}

void * StageRotStairway_Step_0002(void *node) {
    RotStairwayObj *obj = node;
    RotStairwaySpawnInfo *spawn = obj->spawn_info;
    RotStairwayFigure *fig;
    u32 seg_offset = CVL_SEG06_OFF_0205D0;

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x100U;
    memcpy(&fig->seg_offset, &seg_offset, sizeof(seg_offset));
    fig->flags |= 0x800U;
    fig->bank_param = gGameState.state_field_2B14;
    RotStairway_SyncFigureLight(fig);

    WorldGen_Leaf_0036(obj, fig);

    if (spawn->variant != 0U) {
        obj->work_flags = 0x10U;
    } else {
        obj->work_flags = 1U;
    }

    obj->saved_callback = obj->callback;
    obj->callback = StageRotStairway_Step_0010;

    fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->bank_param, 8);
    if (fig->anim_handle == NULL) {
        obj->callback(obj);
        return NULL;
    }

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->event_cb = StageRotStairway_Leaf_0014;
    obj->obj_flags |= 0x800U;

    if (StageRotStairway_Leaf_0011(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
    obj->state_slots[obj->state_depth].sub_step++;
    RotStairway_Dispatch(obj, 0);
    return NULL;
}

void * StageRotStairway_Math_0003(void *node) {
    RotStairwayObj *obj = node;
    RotStairwayFigure *fig = obj->figure;
    RotStairwayFigure *player_fig = NULL;
    f32 player_dist;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, obj->hit_work);

    if (obj->work_flags & 0x10U) {
        obj->state_depth++;
        obj->state_slots[obj->state_depth].sub_step++;
        RotStairway_Dispatch(obj, 11);
        obj->state_depth--;
    } else if (obj->work_flags & 1U) {
        obj->state_depth++;
        obj->state_slots[obj->state_depth].sub_step++;
        RotStairway_Dispatch(obj, 2);
        obj->state_depth--;
    } else {
        obj->state_depth++;
        obj->state_slots[obj->state_depth].sub_step++;
        RotStairway_Dispatch(obj, 7);
        obj->state_depth--;
    }

    RotStairway_SyncFigureLight(fig);
    player_dist = WorldGen_Math_0148(&player_fig->pos, &fig->pos);

    if (fig->anim_handle != NULL) {
        if (player_dist <= 30.0) {
            fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->bank_param, 1);
        } else {
            fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->bank_param, 8);
        }
    }

    if (obj->work_flags & 0x100U) {
        StageRotStairway_Leaf_0012(obj);
    } else {
        StageRotStairway_Leaf_0013(obj);
    }

    obj->work_flags &= 0xEFFFU;
    return NULL;
}

void StageRotStairway_Leaf_0004(void *node) {
    RotStairwayObj *obj = node;

    if (obj->work_flags & 0x1000U) {
        obj->timer = 0U;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0005(void *node) {
    RotStairwayObj *obj = node;

    obj->timer++;
    if (obj->timer >= 0x15U) {
        obj->timer = 0U;
        obj->work_flags |= 0x100U;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0006(void *node) {
    RotStairwayObj *obj = node;
    RotStairwayFigure *fig = obj->figure;

    fig->rot.z += 0x400;
    if ((u16)fig->rot.z >= 0x8000U) {
        fig->rot.z = -0x8000;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0007(void *node) {
    RotStairwayObj *obj = node;

    obj->timer++;
    if (obj->timer >= 0x12U) {
        obj->timer = 0U;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0008(void *node) {
    RotStairwayObj *obj = node;
    RotStairwayFigure *fig = obj->figure;

    fig->rot.z += 0x400;
    if ((u16)fig->rot.z < 0x8001U) {
        obj->work_flags &= 0xFEFFU;
        fig->rot.z = 0;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 0);
    }
}

s32 StageRotStairway_Leaf_0009(void *node) {
    RotStairwayObj *obj = node;

    obj->figure->rot.z = 0;
    return 0;
}

s32 StageRotStairway_Step_0010(void *node) {
    RotStairwayObj *obj = node;

    if (obj->collider != NULL) {
        Flags_SetHighBit16(obj->collider);
    }
    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

s32 StageRotStairway_Leaf_0011(void *node) {
    RotStairwayObj *obj = node;
    RotStairwayCollider *col = GfxVfx_Step_0012(obj->figure, 1, 0);
    u16 col_flags;

    if (col == NULL) {
        return 0;
    }

    obj->collider = col;
    col_flags = (col->col_flags & 0xFFFCU) | 3U;
    col->col_flags = (col_flags & 0xF9FFU) | 0x400U;
    col->active_type = 1U;
    col->kind_code = 0x7D0U;
    col->rot_x = 0x4000;
    col->rot_y = 0;
    col->rot_z = 0;
    col->size_x = 30.0f;
    col->size_y = 480.0f;
    col->offset.x = 140.0f;
    col->offset.y = -30.0f;
    col->offset.z = -240.0f;
    return 1;
}

s32 StageRotStairway_Leaf_0012(void *node) {
    RotStairwayObj *obj = node;
    RotStairwayCollider *col = obj->collider;
    u32 idx = (u32)(obj->step_index % 4U);

    col->active_flags |= 0x100U;
    col->offset.x = (f32)((s32)sStairwayOffsetX[idx] * 10);
    col->offset.y = (f32)((s32)sStairwayOffsetY[idx] * 10);
    obj->step_index++;
    return 0;
}

s32 StageRotStairway_Leaf_0013(void *node) {
    RotStairwayObj *obj = node;

    obj->collider->active_flags &= 0xFEFFU;
    obj->step_index = 0U;
    return 0;
}

s32 StageRotStairway_Leaf_0014(void *node, void *msg) {
    RotStairwayObj *obj = node;

    if (msg == &gWorkMem_0115) {
        obj->work_flags |= 0x1000U;
    }
    WorldGen_Leaf_0157(obj->figure, msg, obj->hit_work);
    return 0;
}

void StageRotStairway_Step_0015(void *node) {
    RotStairwayObj *obj = node;
    s32 roll;

    /* Jump table has 3 distinct blocks across 0..4: ClearBit(0x33), SetBit(0x33), ClearBit(0x33). */
    switch ((u16)gWorkMem_0446) {
        case STAIRWAY_FLAG_CASE_ZERO:
            Bitset_ClearBit(&gWorkMem_0431, 0x33);
            break;
        case STAIRWAY_FLAG_CASE_ONE:
            Bitset_SetBit(&gWorkMem_0431, 0x33);
            break;
        case STAIRWAY_FLAG_CASE_TWO:
        case STAIRWAY_FLAG_CASE_THREE:
        case STAIRWAY_FLAG_CASE_FOUR:
            Bitset_ClearBit(&gWorkMem_0431, 0x33);
            break;
        default:
            break;
    }

    if (gWorkMem_0435 == 2) {
        roll = CoreObj_Leaf_0102(100);
        if (roll >= 0x47) {
            Bitset_SetBit(&gWorkMem_0431, 0x36);
            Bitset_ClearBit(&gWorkMem_0431, 0x35);
            Bitset_ClearBit(&gWorkMem_0431, 0x34);
        } else if (roll >= 0x1F) {
            Bitset_ClearBit(&gWorkMem_0431, 0x36);
            Bitset_SetBit(&gWorkMem_0431, 0x35);
            Bitset_ClearBit(&gWorkMem_0431, 0x34);
        } else {
            Bitset_ClearBit(&gWorkMem_0431, 0x36);
            Bitset_ClearBit(&gWorkMem_0431, 0x35);
            Bitset_SetBit(&gWorkMem_0431, 0x34);
        }
    } else {
        Bitset_ClearBit(&gWorkMem_0431, 0x36);
        Bitset_SetBit(&gWorkMem_0431, 0x35);
        Bitset_ClearBit(&gWorkMem_0431, 0x34);
    }

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    obj->callback(obj);
}

void * StageRotStairway_Leaf_0016(void *node) {
    GuillotineObj *obj = node;

    obj->state_depth++;
    obj->state_slots[obj->state_depth].sub_step++;
    Guillotine_Dispatch(obj, 0);
    obj->state_depth--;
    return NULL;
}

void * StageRotStairway_Math_0017(void *node) {
    GuillotineObj *obj = node;
    RotStairwaySpawnInfo *spawn = obj->spawn_info;
    RotStairwayFigure *fig;
    u32 seg_offset;

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    fig->flags |= 0x900U;
    fig->bank_param = gGameState.state_field_2B14;

    if (gGameState.stage_overlay_index == 1) {
        seg_offset = sGuillotineConfigs[spawn->variant].seg_offset;
        memcpy(&fig->seg_offset, &seg_offset, sizeof(seg_offset));
        obj->mode_flags = sGuillotineConfigs[spawn->variant].mode_flags;

        fig->pos.x = spawn->pos.x;
        fig->pos.y = spawn->pos.y;
        fig->rot.z = 0;
        fig->pos.z = spawn->pos.z;
        fig->rot.x = fig->rot.z;
        fig->rot.y = spawn->yaw;

        RotStairway_SyncFigureLight(fig);
        obj->obj_flags |= 0x1000U;

        obj->world_handle = WorldGen_Step_0103(fig->seg_offset, fig->bank_param);
        fig->anim_handle = WorldGen_Step_0104(fig->seg_offset, fig->bank_param, 1);
        WorldGen_Step_0123(obj);

        if (StageRotStairway_Leaf_0025(obj) == 0) {
            obj->callback(obj);
            return NULL;
        }

        if (obj->spawn_info != NULL) {
            WorldGen_Leaf_0039(obj);
        }

        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
        obj->state_slots[obj->state_depth].sub_step++;
        Guillotine_Dispatch(obj, 0);
        return NULL;
    }

    obj->callback(obj);
    return NULL;
}

void * StageRotStairway_Math_0018(void *node) {
    GuillotineObj *obj = node;
    RotStairwayFigure *fig = obj->figure;
    RotStairwayFigure *player_fig = NULL;
    Vec3f blade_pos;
    f32 dist;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }

    RotStairway_SyncFigureLight(fig);

    switch (obj->mode_flags & 0xFU) {
        case GUILLOTINE_MODE_TIMED:
            obj->state_depth++;
            obj->state_slots[obj->state_depth].sub_step++;
            Guillotine_Dispatch(obj, GUILLOTINE_SLOT_TIMED_WAIT_A);
            obj->state_depth--;
            break;
        case GUILLOTINE_MODE_PROXIMITY:
            obj->state_depth++;
            obj->state_slots[obj->state_depth].sub_step++;
            Guillotine_Dispatch(obj, GUILLOTINE_SLOT_PROX_WAIT_B);
            obj->state_depth--;
            break;
        case GUILLOTINE_MODE_DUAL:
            obj->state_depth++;
            obj->state_slots[obj->state_depth].sub_step++;
            Guillotine_Dispatch(obj, GUILLOTINE_SLOT_PROX_WAIT_C);
            obj->state_depth--;
            break;
        default:
            break;
    }

    blade_pos.x = fig->pos.x;
    blade_pos.y = fig->pos.y - 56.0f;
    blade_pos.z = fig->pos.z;
    dist = WorldGen_Math_0148(&blade_pos, &player_fig->pos);
    obj->player_dist = dist;

    if (dist > 40.0f) {
        obj->mode_flags &= 0xFEFFU;
    }

    if (obj->mode_flags & 0x100U) {
        StageRotStairway_Leaf_0026(obj);
    } else {
        StageRotStairway_Leaf_0027(obj);
    }

    return NULL;
}

void StageRotStairway_Math_0019(void *node, s32 unused_a1, s32 unused_a2, s32 unused_a3) {
    GuillotineObj *obj = node;
    RotStairwayFigure *fig = obj->figure;
    RotStairwayFigure *player_fig = NULL;
    s32 obj_bits = 0;
    f32 blade_y;
    f32 player_y;
    f32 dy;

    (void)unused_a2;
    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    (void)unused_a2;
    memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));

    if ((WorldGen_Math_0149(&fig->pos, unused_a1, obj_bits, unused_a3) & 0x02000000) == 0) {
        blade_y = fig->pos.y - 56.0f;
        player_y = player_fig->pos.y;
        dy = (blade_y < player_y) ? (player_y - blade_y) : -(player_y - blade_y);

        if ((dy <= 40.0f) && (obj->player_dist <= 40.0f)) {
            obj->wait_timer = 0U;
            obj->mode_flags |= 0x100U;
            CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        }
    }
}

void StageRotStairway_Step_0020(void *node, s32 unused_a1, s32 unused_a2, s32 unused_a3) {
    GuillotineObj *obj = node;
    s32 obj_bits = 0;

    (void)unused_a2;
    memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));

    if ((WorldGen_Math_0149(&obj->figure->pos, unused_a1, obj_bits, unused_a3) & 0x02000000) == 0) {
        obj->wait_timer++;
        if (obj->wait_timer >= 0x1EU) {
            obj->wait_timer = 0U;
            obj->mode_flags |= 0x100U;
            CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        }
    }
}

void StageRotStairway_Leaf_0021(void *node) {
    GuillotineObj *obj = node;
    RotStairwayFigure *fig = obj->figure;
    f64 ticks = (f64)obj->wait_timer;
    f32 floor_y;

    fig->pos.y -= (f32)((49.0 * ticks * ticks) / 900.0);
    obj->wait_timer++;

    floor_y = obj->spawn_info->pos.y - 56.0f;
    if (fig->pos.y <= floor_y) {
        fig->pos.y = floor_y;
        obj->wait_timer = 0U;
        obj->mode_flags &= 0xFEFFU;
        if (obj->player_dist < 70.0f) {
            Archive_Math_0176(0x121, &fig->pos);
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0022(void *node) {
    GuillotineObj *obj = node;

    obj->wait_timer++;
    if (obj->wait_timer >= 0x2DU) {
        obj->wait_timer = 0U;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0023(void *node) {
    GuillotineObj *obj = node;
    RotStairwayFigure *fig = obj->figure;
    f32 target_y;

    fig->pos.y += 1.2f;
    target_y = obj->spawn_info->pos.y;
    if (fig->pos.y >= target_y) {
        fig->pos.y = target_y;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 0);
    }
}

s32 StageRotStairway_Step_0024(void *node) {
    GuillotineObj *obj = node;

    if (obj->collider != NULL) {
        Flags_SetHighBit16(obj->collider);
    }
    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

s32 StageRotStairway_Leaf_0025(void *node) {
    GuillotineObj *obj = node;
    RotStairwayCollider *col;
    u16 col_flags;

    obj->saved_callback = obj->callback;
    obj->callback = StageRotStairway_Step_0024;

    col = GfxVfx_Step_0012(obj->figure, 1, 0);
    if (col == NULL) {
        return 0;
    }

    obj->collider = col;
    col_flags = (col->col_flags & 0xFFFCU) | 3U;
    col->col_flags = (col_flags & 0xF9FFU) | 0x400U;
    col->active_type = 1U;
    col->kind_code = 0x640U;
    col->rot_x = 0;
    col->rot_y = 0;
    col->rot_z = 0x4000;
    col->size_x = 30.0f;
    col->size_y = 460.0f;
    col->offset.x = 230.0f;
    col->offset.y = -200.0f;
    col->offset.z = 0.0f;
    return 1;
}

s32 StageRotStairway_Leaf_0026(void *node) {
    GuillotineObj *obj = node;

    obj->collider->active_flags |= 0x100U;
    return 0;
}
