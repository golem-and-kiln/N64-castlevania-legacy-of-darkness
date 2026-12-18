/* Rotating stairway stage door objects, collision volumes, and open/close state machine. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_rot_stairway_alpha.h"

static StageRotStairwayDoorConfig sDoorConfigs[] = {
    { 0x06020358U, 0x0000, 0x0078, 0x00B4, 1, 0 },
    { 0x06020358U, 0x003C, 0x00B4, 0x00F0, 1, 0 },
    { 0x06020358U, 0x001E, 0x00F0, 0x0168, 1, 0 },
    { 0x06020358U, 0x0000, 0x0096, 0x00F0, 1, 0 },
    { 0x06020358U, 0x005A, 0x0096, 0x00B4, 1, 0 },
    { 0x06020358U, 0x0000, 0x0078, 0x00B4, 1, 0 },
    { 0x06020358U, 0x001E, 0x0096, 0x0168, 1, 0 },
    { 0x06020358U, 0x005A, 0x014A, 0x0168, 1, 0 },
    { 0x06020358U, 0x003C, 0x012C, 0x0168, 1, 0 },
    { 0x06020358U, 0x001E, 0x010E, 0x0168, 1, 0 },
    { 0x06020358U, 0x0000, 0x00F0, 0x0168, 1, 0 },
    { 0x06020358U, 0x0000, 0x005A, 0x003C, 1, 0 },
    { 0x06020358U, 0x0000, 0x005A, 0x003C, 1, 0 },
    { 0x06020358U, 0x0000, 0x0057, 0x00B4, 1, 0 },
    { 0x06020358U, 0x005A, 0x00B1, 0x00B4, 1, 0 },
    { 0x06020358U, 0x0000, 0x0057, 0x00B4, 1, 0 },
    { 0x06020358U, 0x005A, 0x00B1, 0x00B4, 1, 0 },
    { 0x06020358U, 0x003C, 0x00D2, 0x00F0, 1, 0 },
    { 0x06020358U, 0x003C, 0x00D2, 0x00F0, 1, 0 },
};

static const s16 sDoorTargetOffsets[4] = { -3, -1, 1, 3 };

static void *StageRotStairway_SegmentToPtr(u32 seg_addr) {
    void *ptr = NULL;

    memcpy(&ptr, &seg_addr, sizeof(seg_addr) < sizeof(ptr) ? sizeof(seg_addr) : sizeof(ptr));
    return ptr;
}

static StageRotStairwayFigure *StageRotStairway_GetPlayerFigure(void) {
    StageRotStairwayFigure *fig = NULL;

    memcpy(&fig, &gWorkMem_0460, sizeof(fig) < sizeof(gWorkMem_0460) ? sizeof(fig) : sizeof(gWorkMem_0460));
    return fig;
}

static void StageRotStairway_DispatchState(StageRotStairwayObj *obj, u8 state_id) {
    switch (state_id) {
        case STAGE_ROT_DOOR_STATE_INIT:
            StageRotStairway_Step_0029(obj);
            break;
        case STAGE_ROT_DOOR_STATE_UPDATE:
            StageRotStairway_Math_0030(obj);
            break;
        case STAGE_ROT_DOOR_STATE_CALLBACK:
            StageRotStairway_Leaf_0036(obj);
            break;
        case STAGE_ROT_DOOR_STATE_WAIT_NEAR:
            StageRotStairway_Leaf_0031(obj);
            break;
        case STAGE_ROT_DOOR_STATE_OPENING:
            StageRotStairway_Leaf_0032(obj);
            break;
        case STAGE_ROT_DOOR_STATE_WAIT_OPEN:
            StageRotStairway_Leaf_0033(obj);
            break;
        case STAGE_ROT_DOOR_STATE_CLOSING:
            StageRotStairway_Leaf_0034(obj);
            break;
        case STAGE_ROT_DOOR_STATE_WAIT_CLOSE:
            StageRotStairway_Leaf_0035(obj);
            break;
        default:
            break;
    }
}

static void StageRotStairway_DispatchSubState(StageRotStairwayObj *obj, u8 state_id) {
    switch (state_id) {
        case STAGE_ROT_DOOR_SUB_WAIT_NEAR:
            StageRotStairway_Leaf_0031(obj);
            break;
        case STAGE_ROT_DOOR_SUB_OPENING:
            StageRotStairway_Leaf_0032(obj);
            break;
        case STAGE_ROT_DOOR_SUB_WAIT_OPEN:
            StageRotStairway_Leaf_0033(obj);
            break;
        case STAGE_ROT_DOOR_SUB_CLOSING:
            StageRotStairway_Leaf_0034(obj);
            break;
        case STAGE_ROT_DOOR_SUB_WAIT_CLOSE:
            StageRotStairway_Leaf_0035(obj);
            break;
        default:
            break;
    }
}

static f32 StageRotStairway_AbsDiff(f32 a, f32 b) {
    if (a < b) {
        return -(a - b);
    }
    return a - b;
}

static void StageRotStairway_PlayDoorSoundIfNear(Vec3f *root_pos) {
    void *cam_raw = gGameState.state_field_2960;
    StageRotStairwayFigure *cam_fig = cam_raw;

    if (Archive_Step_0092(&cam_fig->pos, root_pos) < 120.0) {
        Archive_Math_0176(0x27D, root_pos);
    }
}

s32 StageRotStairway_Leaf_0027(void *node) {
    StageRotStairwayObj *obj = node;

    obj->collider->flags &= ~0x0100;
    return 0;
}

void *StageRotStairway_Leaf_0028(void *node) {
    StageRotStairwayObj *obj = node;
    s16 depth = obj->state_depth + 1;
    u8 state_id;

    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    state_id = obj->state_stack[depth * 2 + 1];
    StageRotStairway_DispatchState(obj, state_id);
    obj->state_depth -= 1;
    return NULL;
}

void *StageRotStairway_Step_0029(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayDoorConfig *door_cfg;
    StageRotStairwayFigure *parent_fig;
    StageRotStairwayFigure *child_fig;
    u32 gs_2b0c = 0;
    u32 gs_007c = 0;
    u8 state_id;

    door_cfg = StageRotStairway_Leaf_0037(obj);
    obj->door_cfg = door_cfg;
    if (door_cfg == NULL) {
        obj->callback(obj);
        return NULL;
    }

    parent_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->root_fig = parent_fig;
    if (parent_fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, parent_fig);
    parent_fig->model_seg_addr = 0;
    parent_fig->material_id = gWorkMem_0473;
    parent_fig->display_handle = WorldGen_Step_0104(
        StageRotStairway_SegmentToPtr(obj->door_cfg->model_seg_addr), gWorkMem_0473, 8);

    child_fig = CoreObj_Math_0132(1, parent_fig);
    if (child_fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    memcpy(&gs_2b0c, &gGameState.state_field_2B0C, sizeof(gs_2b0c));
    memcpy(&gs_007c, &gGameState.state_field_007C, sizeof(gs_007c));
    child_fig->material_id = gGameState.state_field_2B14;
    child_fig->flags |= 0x0900U;
    child_fig->model_seg_addr = obj->door_cfg->model_seg_addr;
    child_fig->render_param_18 = gs_2b0c;
    child_fig->render_param_24 = gs_007c;

    obj->flags |= 0x1000;
    obj->model_asset_ptr = WorldGen_Step_0103(
        StageRotStairway_SegmentToPtr(child_fig->model_seg_addr), child_fig->material_id);
    child_fig->display_handle = WorldGen_Step_0104(
        StageRotStairway_SegmentToPtr(child_fig->model_seg_addr), child_fig->material_id, 1);

    obj->flags |= 0x0800;
    obj->step_callback = StageRotStairway_Step_0040;
    obj->col_state = 0;
    obj->collider = NULL;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->saved_callback = obj->callback;
    obj->callback = StageRotStairway_Step_0039;
    if (StageRotStairway_Leaf_0038(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    WorldGen_Leaf_0039(obj);
    if (obj->door_cfg->auto_cycle == 1) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
    } else {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    obj->state_stack[obj->state_depth * 2] += 1;
    state_id = obj->state_stack[obj->state_depth * 2 + 1];
    StageRotStairway_DispatchState(obj, state_id);
    return NULL;
}

void *StageRotStairway_Math_0030(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *player_fig = StageRotStairway_GetPlayerFigure();
    StageRotStairwayFigure *root_fig = obj->root_fig;
    StageRotStairwayFigure *door_fig;
    s16 depth;
    u32 gs_2b0c = 0;
    u32 gs_007c = 0;
    u8 state_id;

    if (WorldGen_Step_0034(obj, &obj->spawn_desc->trigger_data[0]) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        obj->state_stack[obj->state_depth * 2] += 1;
        state_id = obj->state_stack[obj->state_depth * 2 + 1];
        StageRotStairway_DispatchState(obj, state_id);
        return NULL;
    }

    WorldGen_Leaf_0159(root_fig, obj->col_work);
    memcpy(&gs_2b0c, &gGameState.state_field_2B0C, sizeof(gs_2b0c));
    memcpy(&gs_007c, &gGameState.state_field_007C, sizeof(gs_007c));
    root_fig->render_param_18 = gs_2b0c;
    root_fig->render_param_24 = gs_007c;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    state_id = obj->state_stack[depth * 2 + 1];
    StageRotStairway_DispatchSubState(obj, state_id);
    obj->state_depth -= 1;

    door_fig = root_fig->parent;
    if ((f64)StageRotStairway_AbsDiff(player_fig->pos.x, root_fig->pos.x) < 40.0 &&
        (f64)StageRotStairway_AbsDiff(player_fig->pos.y, root_fig->pos.y) < 40.0 &&
        (f64)StageRotStairway_AbsDiff(player_fig->pos.z, root_fig->pos.z) < 40.0) {
        obj->collider->flags |= 0x0100;
        StageRotStairway_Leaf_0041(obj);
        door_fig->display_handle = WorldGen_Step_0104(
            StageRotStairway_SegmentToPtr(door_fig->model_seg_addr), door_fig->material_id, 1);
        return NULL;
    }

    obj->collider->flags &= ~0x0100;
    door_fig->display_handle = WorldGen_Step_0104(
        StageRotStairway_SegmentToPtr(door_fig->model_seg_addr), door_fig->material_id, 8);
    return NULL;
}

void StageRotStairway_Leaf_0031(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *player_fig = StageRotStairway_GetPlayerFigure();
    StageRotStairwayFigure *root_fig = obj->root_fig;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 dist_sq;

    if (obj->door_cfg->auto_cycle != 0) {
        obj->callback(obj);
        return;
    }

    dx = player_fig->pos.x - root_fig->pos.x;
    dy = player_fig->pos.y - root_fig->pos.y;
    dz = player_fig->pos.z - root_fig->pos.z;
    dist_sq = (dx * dx) + (dy * dy) + (dz * dz);
    if (!(2500.0 < (f64)dist_sq)) {
        if (Archive_Step_0092(&player_fig->pos, &root_fig->pos) < 120.0) {
            Archive_Math_0176(0x27D, &root_fig->pos);
        }
        obj->col_state = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0032(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *door_fig = obj->root_fig->parent;
    s16 next_angle = door_fig->rot.x + 0x333;

    if (next_angle < 0) {
        door_fig->rot.x = -0x8000;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }
    door_fig->rot.x = next_angle;
}

void StageRotStairway_Leaf_0033(void *node) {
    StageRotStairwayObj *obj = node;
    s16 period = obj->door_cfg->cycle_frames;

    if (gGameState.state_field_2858 & 0x10) {
        period *= 2;
    }
    if (obj->door_cfg->open_phase == (gGameState.state_field_2918 % period)) {
        StageRotStairway_PlayDoorSoundIfNear(&obj->root_fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageRotStairway_Leaf_0034(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *door_fig = obj->root_fig->parent;
    s16 next_angle = door_fig->rot.x + 0x333;

    if (next_angle > 0) {
        door_fig->rot.x = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }
    door_fig->rot.x = next_angle;
}

void StageRotStairway_Leaf_0035(void *node) {
    StageRotStairwayObj *obj = node;
    s16 period = obj->door_cfg->cycle_frames;
    s16 close_phase = obj->door_cfg->close_phase;

    if (gGameState.state_field_2858 & 0x10) {
        period *= 2;
        close_phase += obj->door_cfg->cycle_frames;
    }
    if (close_phase == (gGameState.state_field_2918 % period)) {
        StageRotStairway_PlayDoorSoundIfNear(&obj->root_fig->pos);
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
}

void StageRotStairway_Leaf_0036(void *node) {
    StageRotStairwayObj *obj = node;

    obj->callback(obj);
}

void *StageRotStairway_Leaf_0037(void *node) {
    StageRotStairwayObj *obj = node;

    if (gWorkMem_0445 == 1) {
        return &sDoorConfigs[obj->spawn_desc->entry_index];
    }
    return NULL;
}

s32 StageRotStairway_Leaf_0038(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *root_fig = obj->root_fig;
    StageRotStairwayCollider *col;
    s16 duration = 0x3E8;

    if (gWorkMem_0432 & 0x10) {
        duration = 0x1F4;
    }
    if (gWorkMem_0432 & 0x40) {
        duration = 0x5DC;
    }

    col = GfxVfx_Step_0012(root_fig->parent, 1, 0x100);
    if (col == NULL) {
        return 0;
    }

    obj->collider = col;
    col->attr_flags &= 0xF9FFU;
    col->attr_flags |= 0x0400U;
    col->attr_flags &= 0xFFFCU;
    col->attr_flags |= 0x0003U;
    col->kind = 1;
    col->param_06 = duration;
    col->rot_x = 0x4000;
    col->rot_y = 0;
    col->rot_z = 0;
    col->offset_z = -220.0f;
    col->offset_x = 0.0f;
    col->offset_y = 0.0f;
    col->radius = 35.0f;
    col->height = 430.0f;
    return 1;
}

s32 StageRotStairway_Step_0039(void *node) {
    StageRotStairwayObj *obj = node;

    obj->flags &= ~0x0800;
    if (obj->collider != NULL) {
        Flags_SetHighBit16(obj->collider);
    }
    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

s32 StageRotStairway_Step_0040(void *node, void *param) {
    StageRotStairwayObj *obj = node;

    return WorldGen_Leaf_0157(obj->root_fig, param, obj->col_work);
}

void StageRotStairway_Leaf_0041(void *node) {
    StageRotStairwayObj *obj = node;
    StageRotStairwayFigure *player_fig = StageRotStairway_GetPlayerFigure();
    StageRotStairwayFigure *root_fig = obj->root_fig;
    Vec3f local_offset;
    Vec3f world_pos;
    f32 best_dist_sq = 0.0f;
    s16 best_idx = 0;
    s16 i;

    for (i = 0; i < 4; i++) {
        f32 dx;
        f32 dy;
        f32 dz;
        f32 dist_sq;

        local_offset.y = 0.0f;
        local_offset.z = 0.0f;
        local_offset.x = (f32)((f64)sDoorTargetOffsets[i] * 0.5 * 8.0 * 10.0);
        CoreObj_Leaf_0080(&local_offset, root_fig->parent->xform_data, &world_pos);

        dx = player_fig->pos.x - world_pos.x;
        dy = player_fig->pos.y - world_pos.y;
        dz = player_fig->pos.z - world_pos.z;
        dist_sq = (dx * dx) + (dy * dy) + (dz * dz);

        if (i == 0 || dist_sq < best_dist_sq) {
            best_dist_sq = dist_sq;
            best_idx = i;
        }
    }

    obj->collider->offset_x = (f32)((f64)sDoorTargetOffsets[best_idx] * 0.5 * 8.0 * 10.0);
}
