/* Final Stairway clock tower hands, collapsing stairway pieces, BGM triggers, and doors. */

#include "game_api.h"
#include "stages/stage_final_stairway_core.h"

static u32 sClockworkModeFlags = 0x00000020U;

static u32 sStairwayPieceDListOpaqueA[16] = {
    0xE7000000U, 0x00000000U, 0xE3000A01U, 0x00100000U,
    0xE200001CU, 0xC8112078U, 0xE3001801U, 0x00000000U,
    0xE3001A01U, 0x00000030U, 0xE2001E01U, 0x00000000U,
    0xFC126203U, 0xFFFFFFF8U, 0xDF000000U, 0x00000000U,
};

static u32 sStairwayPieceDListAlphaA[16] = {
    0xE7000000U, 0x00000000U, 0xE3000A01U, 0x00100000U,
    0xE200001CU, 0xC810007BU, 0xE3001801U, 0x00000000U,
    0xE3001A01U, 0x00000030U, 0xE2001E01U, 0x00000003U,
    0xFC127E03U, 0xFF07F7FFU, 0xDF000000U, 0x00000000U,
};

static u32 sStairwayPieceDListOpaqueB[14] = {
    0xE7000000U, 0x00000000U, 0xE3000A01U, 0x00100000U,
    0xE200001CU, 0xC8112078U, 0xE3001801U, 0x00000000U,
    0xE3001A01U, 0x00000030U, 0xFC127FFFU, 0xFFFFF238U,
    0xDF000000U, 0x00000000U,
};

static u32 sStairwayPieceDListAlphaB[16] = {
    0xE7000000U, 0x00000000U, 0xE3000A01U, 0x00100000U,
    0xE200001CU, 0xC810007BU, 0xE3001801U, 0x00000000U,
    0xE3001A01U, 0x00000030U, 0xE2001E01U, 0x00000003U,
    0xFC127FFFU, 0xFF07F63FU, 0xDF000000U, 0x00000000U,
};

static const StairwayPieceDesc sStairwayPieceTable[16] = {
    { 0x06012948U, 0x0800U, 0U },
    { 0x060131F0U, 0x0000U, 0U },
    { 0x06012948U, 0x0000U, 0U },
    { 0x060131F0U, 0x0000U, 0U },
    { 0x06013F30U, 0x0F11U, 0U },
    { 0x060137C8U, 0x0F21U, 0U },
    { 0x06012948U, 0x0000U, 0U },
    { 0x060131F0U, 0x0000U, 0U },
    { 0x06012948U, 0x0000U, 0U },
    { 0x060131F0U, 0x0000U, 0U },
    { 0x06013F30U, 0x0F12U, 0U },
    { 0x060137C8U, 0x0F22U, 0U },
    { 0x06012948U, 0x0080U, 0U },
    { 0x060131F0U, 0x0080U, 0U },
    { 0x06012948U, 0x0080U, 0U },
    { 0x06012C90U, 0x0080U, 0U },
};

static const u16 sStairwayFallDelayTable[4] = { 90U, 90U, 72U, 0U };

static void stairway_dispatch_clock_piece(u8 state_idx, void *node) {
    switch (state_idx) {
        case STAIRWAY_CLOCK_STEP_INIT_CLOCK:
            StageFinalStairway_Math_0002(node);
            break;
        case STAIRWAY_CLOCK_STEP_UPDATE_CLOCK:
            StageFinalStairway_Leaf_0003(node);
            break;
        case STAIRWAY_CLOCK_STEP_INIT_PIECE:
            StageFinalStairway_Step_0005(node);
            break;
        case STAIRWAY_CLOCK_STEP_UPDATE_PIECE:
            StageFinalStairway_Leaf_0006(node);
            break;
        case STAIRWAY_CLOCK_STEP_CHECK_TRIGGER:
            StageFinalStairway_Step_0007(node);
            break;
        case STAIRWAY_CLOCK_STEP_SHAKE:
            StageFinalStairway_Leaf_0008(node);
            break;
        case STAIRWAY_CLOCK_STEP_FALL:
            StageFinalStairway_Math_0009(node);
            break;
        case STAIRWAY_CLOCK_STEP_FADE_OUT:
            StageFinalStairway_Leaf_0010(node);
            break;
        case STAIRWAY_CLOCK_STEP_DESTROY:
            StageFinalStairway_Leaf_0011(node);
            break;
        default:
            break;
    }
}

static void stairway_dispatch_bgm(u8 state_idx, void *node) {
    s32 unused_arg = 0;

    switch (state_idx) {
        case STAIRWAY_BGM_STEP_INIT:
            StageFinalStairway_Step_0015(node);
            break;
        case STAIRWAY_BGM_STEP_DISPATCH:
            StageFinalStairway_Leaf_0016(node);
            break;
        case STAIRWAY_BGM_STEP_WAIT_ENTER:
            StageFinalStairway_Step_0017(node);
            break;
        case STAIRWAY_BGM_STEP_WAIT_EXIT:
            StageFinalStairway_Step_0018(node);
            break;
        case STAIRWAY_BGM_STEP_CHECK_TOP:
            StageFinalStairway_Leaf_0019(node);
            break;
        case STAIRWAY_BGM_STEP_NOOP_A:
        case STAIRWAY_BGM_STEP_NOOP_B:
            memcpy(&unused_arg, &node, sizeof(unused_arg));
            StageFinalStairway_Leaf_0020(unused_arg);
            break;
        case STAIRWAY_BGM_STEP_CHECK_FLAG:
            StageFinalStairway_Step_0021(node);
            break;
        case STAIRWAY_BGM_STEP_TRIGGER_ALT:
            StageFinalStairway_Leaf_0022(node);
            break;
        default:
            break;
    }
}

static void stairway_dispatch_door(u8 state_idx, void *node) {
    switch (state_idx) {
        case STAIRWAY_DOOR_STEP_0:
        case STAIRWAY_DOOR_STEP_12:
            StageFinalStairway_Leaf_0030(node);
            break;
        case STAIRWAY_DOOR_STEP_1:
        case STAIRWAY_DOOR_STEP_13:
            WorldDoor_Leaf_0090(node);
            break;
        case STAIRWAY_DOOR_STEP_2:
            WorldDoor_Step_0085(node);
            break;
        case STAIRWAY_DOOR_STEP_3:
            StageFinalStairway_Leaf_0032(node);
            break;
        case STAIRWAY_DOOR_STEP_4:
        case STAIRWAY_DOOR_STEP_15:
            WorldDoor_Step_0086(node);
            break;
        case STAIRWAY_DOOR_STEP_5:
        case STAIRWAY_DOOR_STEP_11:
        case STAIRWAY_DOOR_STEP_16:
        case STAIRWAY_DOOR_STEP_20:
        case STAIRWAY_DOOR_STEP_26:
            WorldDoor_Leaf_0094(node);
            break;
        case STAIRWAY_DOOR_STEP_6:
        case STAIRWAY_DOOR_STEP_21:
            WorldDoor_Step_0087(node);
            break;
        case STAIRWAY_DOOR_STEP_7:
            StageFinalStairway_Leaf_0035(node);
            break;
        case STAIRWAY_DOOR_STEP_8:
        case STAIRWAY_DOOR_STEP_19:
        case STAIRWAY_DOOR_STEP_23:
            WorldDoor_Step_0088(node);
            break;
        case STAIRWAY_DOOR_STEP_9:
        case STAIRWAY_DOOR_STEP_24:
            WorldDoor_Step_0089(node);
            break;
        case STAIRWAY_DOOR_STEP_10:
        case STAIRWAY_DOOR_STEP_18:
        case STAIRWAY_DOOR_STEP_25:
            WorldDoor_Step_0093(node);
            break;
        case STAIRWAY_DOOR_STEP_14:
            StageFinalStairway_Leaf_0033(node);
            break;
        case STAIRWAY_DOOR_STEP_17:
            StageFinalStairway_Leaf_0036(node);
            break;
        case STAIRWAY_DOOR_STEP_22:
            StageFinalStairway_Leaf_0037(node);
            break;
        default:
            break;
    }
}

static void stairway_apply_env_lighting(StairwayFigure *fig) {
    memcpy(&fig->color_r, &gGameState.state_field_2B0C, 4);
    memcpy(&fig->color_extra, &gGameState.state_field_007C, sizeof(fig->color_extra));
}

static void stairway_set_dlist_offset(StairwayFigure *fig, u32 dlist_offset) {
    fig->dlist = NULL;
    memcpy(&fig->dlist, &dlist_offset,
           sizeof(dlist_offset) < sizeof(fig->dlist) ? sizeof(dlist_offset) : sizeof(fig->dlist));
}

static StairwayFigure *stairway_alloc_clock_hand(StairwayPieceNode *obj, u32 dlist_offset) {
    StairwayFigure *fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    if (fig == NULL) {
        return NULL;
    }
    fig->flags |= 0x100U;
    stairway_set_dlist_offset(fig, dlist_offset);
    fig->flags |= 0x800U;
    fig->model_ctx = gGameState.state_field_2B14;
    stairway_apply_env_lighting(fig);
    WorldGen_Leaf_0036(obj, fig);
    return fig;
}

static s16 stairway_double_to_angle_s16(f64 angle) {
    if (angle < 0.0 || angle >= 4294967296.0) {
        return -1;
    }
    return (s16)(u32)angle;
}

static void *stairway_step_door(void *node, u8 table_offset) {
    StairwayDoorNode *obj = node;
    StairwayDoorData *door = obj->door_data;
    StairwaySpawnInfo *spawn = obj->spawn_info;
    StairwayFigure *fig = obj->fig_primary;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_door((u8)(obj->state_stack[depth * 2 + 1] + table_offset), obj);
    obj->state_depth = (s16)(obj->state_depth - 1);

    fig->pos.x = spawn->pos.x + ((f32)door->dir_sign * door->open_offset);
    return &door->anim_state[0];
}

void *StageFinalStairway_Leaf_0001(void *node) {
    StairwayPieceNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_clock_piece(obj->state_stack[depth * 2 + 1], obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageFinalStairway_Math_0002(void *node) {
    StairwayPieceNode *obj = node;
    StairwaySpawnInfo *spawn = obj->spawn_info;
    StairwayFigure *min_hand;
    StairwayFigure *hour_hand;
    s16 sin_y;
    s16 sin_x;
    s16 cos_y;
    s32 depth;

    min_hand = stairway_alloc_clock_hand(obj, CVL_SEG06_OFF_011FF0);
    obj->fig_primary = min_hand;
    if (min_hand == NULL) {
        obj->callback(obj);
        return NULL;
    }

    hour_hand = stairway_alloc_clock_hand(obj, CVL_SEG06_OFF_011F10);
    obj->fig_secondary = hour_hand;
    if (hour_hand == NULL) {
        obj->callback(obj);
        return NULL;
    }

    sin_y = (s16)sins(spawn->rot_y);
    sin_x = (s16)sins(spawn->rot_x);
    hour_hand->pos.x += (f32)(10.0 * (f64)((f32)sin_x / 32768.0f) * (f64)((f32)sin_y / 32768.0f));

    cos_y = (s16)coss(spawn->rot_y);
    sin_x = (s16)sins(spawn->rot_x);
    hour_hand->pos.z += (f32)(10.0 * (f64)((f32)sin_x / 32768.0f) * (f64)((f32)cos_y / 32768.0f));

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);

    depth = obj->state_depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_clock_piece(obj->state_stack[depth * 2 + 1], obj);
    return NULL;
}

void StageFinalStairway_Leaf_0003(void *node) {
    StairwayPieceNode *obj = node;
    StairwayFigure *min_hand = obj->fig_primary;
    StairwayFigure *hour_hand = obj->fig_secondary;
    f32 min_seconds;
    f32 hour_seconds;
    f64 min_angle;
    f64 hour_angle;

    if (WorldGen_Step_0034(obj, &min_hand->pos) != 0) {
        obj->callback(obj);
        return;
    }

    stairway_apply_env_lighting(min_hand);
    stairway_apply_env_lighting(hour_hand);

    min_seconds = (f32)(gGameState.state_field_2862 * 60 + gGameState.state_field_2864);
    min_angle = ((f64)min_seconds / 3600.0) * 65535.0;
    min_hand->angle_5C = stairway_double_to_angle_s16(min_angle);

    hour_seconds = (f32)(((gGameState.state_field_2860 % 12) * 3600) + min_seconds);
    hour_angle = ((f64)hour_seconds / 43200.0) * 65535.0;
    hour_hand->angle_5C = stairway_double_to_angle_s16(hour_angle);
}

void *StageFinalStairway_Leaf_0004(void *node) {
    StairwayPieceNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_clock_piece((u8)(obj->state_stack[depth * 2 + 1] + 2U), obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageFinalStairway_Step_0005(void *node) {
    StairwayPieceNode *obj = node;
    StairwaySpawnInfo *spawn = obj->spawn_info;
    StairwayFigure *fig;
    const StairwayPieceDesc *desc;
    s32 depth;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x171) != 0) {
        if (obj->spawn_info != NULL) {
            WorldGen_Leaf_0039(obj);
        }
        obj->callback(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig_primary = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    desc = &sStairwayPieceTable[spawn->piece_index];
    obj->piece_desc = desc;
    fig->model_ctx = gWorkMem_0473;
    stairway_set_dlist_offset(fig, desc->dlist_offset);

    if (obj->flags_4A & 0x10U) {
        fig->phys_dlist = osVirtualToPhysical(sStairwayPieceDListOpaqueA);
    } else {
        fig->phys_dlist = osVirtualToPhysical(sStairwayPieceDListOpaqueB);
    }

    fig->flags |= 0x100U;
    fig->flags |= 0x800U;
    memcpy(&fig->color_r, &gWorkMem_0471, 4);
    memcpy(&fig->color_extra, &gWorkMem_0410, sizeof(fig->color_extra));

    WorldGen_Leaf_0036(obj, fig);

    obj->kind_id |= 0x1000U;
    obj->col_handle = WorldGen_Step_0103(fig->dlist, fig->model_ctx);
    fig->anim_data = WorldGen_Step_0104(fig->dlist, fig->model_ctx, 1);
    WorldGen_Step_0123(obj);

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x17D) != 0) {
        obj->kind_id |= 0x800U;
        obj->hit_callback = StageFinalStairway_Leaf_0013;
    }

    obj->saved_callback = obj->callback;
    obj->callback = StageFinalStairway_Step_0012;
    obj->flags_4A = desc->flags;
    WorldGen_Leaf_0159(fig, obj->collision_buf);
    obj->fade_timer = 0xFFFF;

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);

    depth = obj->state_depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_clock_piece((u8)(obj->state_stack[depth * 2 + 1] + 2U), obj);
    return NULL;
}

void *StageFinalStairway_Leaf_0006(void *node) {
    StairwayPieceNode *obj = node;
    StairwayFigure *fig = obj->fig_primary;
    s16 depth;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return NULL;
    }
    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x171) != 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0159(fig, obj->collision_buf);

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_clock_piece((u8)(obj->state_stack[depth * 2 + 1] + 4U), obj);
    obj->state_depth = (s16)(obj->state_depth - 1);

    stairway_apply_env_lighting(fig);
    obj->flags_4A &= 0xEFFFU;
    return NULL;
}

void StageFinalStairway_Step_0007(void *node) {
    StairwayPieceNode *obj = node;
    u16 flags;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x17D) == 0) {
        return;
    }
    if ((obj->flags_4A & 0x80U) && (CoreObj_Leaf_0106(&gWorkMem_0431, 0x16A) == 0)) {
        return;
    }
    if (gWorkMem_0496 & 1U) {
        return;
    }

    flags = obj->flags_4A;
    if (flags & 0x20U) {
        if (WorldGen_Leaf_0134(flags & 0xFU) != 0) {
            obj->timer_48 = 0U;
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    } else if (flags & 0x1000U) {
        if ((flags & 0xFU) != 0U) {
            WorldGen_Leaf_0133(flags & 0xFU);
        }
        obj->timer_48 = 0U;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 StageFinalStairway_Leaf_0008(void *node) {
    StairwayPieceNode *obj = node;
    StairwaySpawnInfo *spawn = obj->spawn_info;
    StairwayFigure *fig = obj->fig_primary;
    u32 rand_x;
    u32 rand_z;
    s32 delay_idx;

    rand_x = (u32)CoreObj_Leaf_0102(0x2710);
    fig->pos.x = (f32)(((f64)rand_x * 0.0001 * 0.5) + (f64)spawn->pos.x);

    rand_z = (u32)CoreObj_Leaf_0102(0x2710);
    fig->pos.z = (f32)(((f64)rand_z * 0.0001 * 0.5) + (f64)spawn->pos.z);

    if (!(obj->flags_4A & 0x100U)) {
        fig->pos.y -= 0.0625f;
    }

    obj->timer_48 = (u16)(obj->timer_48 + 1U);
    if (sClockworkModeFlags & 0x10U) {
        delay_idx = 0;
    } else if (sClockworkModeFlags & 0x40U) {
        delay_idx = 2;
    } else {
        delay_idx = 1;
    }

    if (obj->timer_48 >= sStairwayFallDelayTable[delay_idx]) {
        obj->timer_48 = 0U;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    return 0;
}

void StageFinalStairway_Math_0009(void *node) {
    StairwayPieceNode *obj = node;
    StairwaySpawnInfo *spawn = obj->spawn_info;
    StairwayFigure *fig = obj->fig_primary;
    f32 z_drift = 0.0f;
    u32 rand_x;
    u32 rand_z;
    f32 t_sq;

    if (!(obj->flags_4A & 0x800U)) {
        z_drift = (f32)((f64)obj->timer_48 * 0.4);
    }

    rand_x = (u32)CoreObj_Leaf_0102(0x2710);
    fig->pos.x = (f32)(((f64)rand_x * 0.0001 * 0.5) + (f64)spawn->pos.x);

    rand_z = (u32)CoreObj_Leaf_0102(0x2710);
    fig->pos.z = (f32)((((f64)rand_z * 0.0001 * 0.5) + (f64)spawn->pos.z) - (f64)z_drift);

    t_sq = (f32)((u32)obj->timer_48 * (u32)obj->timer_48);
    if (!(obj->flags_4A & 0x100U)) {
        fig->pos.y = (f32)((f64)fig->pos.y - (((0.490000009537 * (f64)t_sq) / 900.0) + 0.0625));
    } else {
        fig->pos.y = (f32)((f64)fig->pos.y - ((0.490000009537 * (f64)t_sq) / 900.0));
    }

    obj->timer_48 = (u16)(obj->timer_48 + 1U);
    if (obj->timer_48 >= 0x5AU) {
        if (obj->flags_4A & 0x10U) {
            fig->phys_dlist = osVirtualToPhysical(sStairwayPieceDListAlphaA);
        } else {
            fig->phys_dlist = osVirtualToPhysical(sStairwayPieceDListAlphaB);
        }
        obj->hit_callback = NULL;
        obj->kind_id &= 0xE7FFU;
        obj->flags_4A &= 0xEFFFU;
        fig->anim_data = WorldGen_Step_0104(fig->dlist, fig->model_ctx, 8);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageFinalStairway_Leaf_0010(void *node) {
    StairwayPieceNode *obj = node;
    StairwayFigure *fig = obj->fig_primary;
    f64 t;

    obj->fade_timer -= 0x444;
    if (obj->flags_4A & 0x10U) {
        fig->color_a = (u8)(obj->fade_timer >> 8);
    } else {
        u32 color_word = ((u32)(obj->fade_timer >> 8)) | 0x99999900U;
        memcpy(&fig->color_r, &color_word, sizeof(color_word));
    }

    t = (f64)obj->timer_48;
    fig->pos.y = (f32)((f64)fig->pos.y - ((0.490000009537 * t * t) / 900.0));

    if (obj->fade_timer <= 0) {
        obj->fade_timer = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageFinalStairway_Leaf_0011(void *node) {
    StairwayPieceNode *obj = node;

    obj->callback(obj);
}

s32 StageFinalStairway_Step_0012(void *node) {
    StairwayPieceNode *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

s32 StageFinalStairway_Leaf_0013(void *node, void *collider) {
    StairwayPieceNode *obj = node;

    if (collider == &gWorkMem_0115) {
        obj->flags_4A |= 0x1000U;
    }
    WorldGen_Leaf_0157(obj->fig_primary, collider, obj->collision_buf);
    return 0;
}

void *StageFinalStairway_Leaf_0014(void *node) {
    StairwayBgmNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_bgm(obj->state_stack[depth * 2 + 1], obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageFinalStairway_Step_0015(void *node) {
    StairwayBgmNode *obj = node;
    s32 depth;

    obj->bgm_substate = 0U;
    obj->bgm_flags = 0U;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x17D) != 0) {
        Archive_Step_0228(0x81);
        obj->bgm_flags |= 1U;
    } else if (gWorkMem_0446 == 4) {
        obj->bgm_flags |= 2U;
    } else if (gWorkMem_0446 == 0) {
        Archive_Step_0228(0x85);
    }

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);

    depth = obj->state_depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_bgm(obj->state_stack[depth * 2 + 1], obj);
    return NULL;
}

void *StageFinalStairway_Leaf_0016(void *node) {
    StairwayBgmNode *obj = node;
    u8 table_offset;
    s16 depth;

    if (obj->bgm_flags & 1U) {
        table_offset = 4U;
    } else if (obj->bgm_flags & 2U) {
        table_offset = 6U;
    } else {
        table_offset = 2U;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2] = (u8)(obj->state_stack[depth * 2] + 1U);
    stairway_dispatch_bgm((u8)(obj->state_stack[depth * 2 + 1] + table_offset), obj);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageFinalStairway_Step_0017(void *node) {
    StairwayBgmNode *obj = node;
    StairwayPlayer *player = NULL;

    memcpy(&player, &gWorkMem_0460, sizeof(player));
    if (player != NULL && StageFinalStairway_Leaf_0023(&player->pos) != 0) {
        obj->bgm_flags &= 0xFFEFU;
        Archive_Step_0184(0x8135);
        Archive_Step_0162(1);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageFinalStairway_Step_0018(void *node) {
    StairwayBgmNode *obj = node;
    StairwayPlayer *player = NULL;

    memcpy(&player, &gWorkMem_0460, sizeof(player));
    if (player == NULL || gGameState.state_field_2B38 != 0) {
        return;
    }

    if (gGameState.state_field_2BD0 & 1) {
        obj->bgm_flags |= 0x10U;
        return;
    }

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x168) != 0 && gGameState.state_field_2900 >= 0x7531) {
        obj->bgm_flags |= 0x10U;
    }

    if (StageFinalStairway_Leaf_0023(&player->pos) == 0) {
        if (obj->bgm_flags & 0x10U) {
            Archive_Step_0228(0x85);
        }
        Archive_Step_0184(0x135);
        Archive_Step_0162(0);
        obj->bgm_flags &= 0xFFEFU;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
    }
}

void StageFinalStairway_Leaf_0019(void *node) {
    StairwayBgmNode *obj = node;
    StairwayPlayer *player = NULL;

    memcpy(&player, &gWorkMem_0460, sizeof(player));
    if (!((f64)player->pos.x < 530.0) && !((f64)player->pos.z < -650.0) && !((f64)player->pos.y < 1030.0)) {
        Archive_Step_0227();
        Archive_Leaf_0236(2);
        Archive_Step_0184(0x3F9);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageFinalStairway_Leaf_0020(s32 unused) {
    (void)unused;
}

void StageFinalStairway_Step_0021(void *node) {
    StairwayBgmNode *obj = node;

    if (WorldGen_Leaf_0134(0x10) != 0) {
        Archive_Step_0184(0x81BF);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageFinalStairway_Leaf_0022(void *node) {
    StairwayBgmNode *obj = node;

    Archive_Step_0184(0x1BF);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageFinalStairway_Leaf_0023(void *pos_ptr) {
    const Vec3f *pos = pos_ptr;
    f64 x = pos->x;

    if (x > 400.0 && x < 600.0) {
        f64 z = pos->z;
        if (z < -1115.0 && z > -1330.0) {
            return 1;
        }
        if (z < -1830.0 && z > -2045.0) {
            return 1;
        }
    }
    return 0;
}

void StageFinalStairway_Step_0024(void *node) {
    StairwayDoorNode *obj = node;

    switch (obj->door_data->door_type) {
        case STAIRWAY_DOOR_TYPE_1:
        case STAIRWAY_DOOR_TYPE_10:
            StageFinalStairway_Leaf_0025(obj);
            break;
        case STAIRWAY_DOOR_TYPE_2:
            StageFinalStairway_Leaf_0026(obj);
            break;
        case STAIRWAY_DOOR_TYPE_3:
            StageFinalStairway_Leaf_0027(obj);
            break;
        case STAIRWAY_DOOR_TYPE_4:
            StageFinalStairway_Leaf_0028(obj);
            break;
        case STAIRWAY_DOOR_TYPE_11:
            StageFinalStairway_Leaf_0029(obj);
            break;
        case STAIRWAY_DOOR_TYPE_12:
            WorldDoor_Leaf_0074(obj);
            break;
        case STAIRWAY_DOOR_TYPE_13:
            WorldDoor_Leaf_0075(obj);
            break;
        default:
            break;
    }
}

void *StageFinalStairway_Leaf_0025(void *node) {
    return stairway_step_door(node, 0U);
}

void *StageFinalStairway_Leaf_0026(void *node) {
    return stairway_step_door(node, 6U);
}
