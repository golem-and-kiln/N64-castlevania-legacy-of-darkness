/* Outer Wall stage prop controllers: rising lifts, rumbling lowering gates,
 * and collapsing wall slabs with particle dust and sound effects. */

#include <string.h>

#include "game_api.h"
#include "stages/stage_outer_wall_alpha.h"

static u32 sOuterWallFlags = 0U;
static f32 sOuterWallGateHeight = 0.0f;

static const OuterWallGateConfig sOuterWallGateConfigs[2] = {
    { 138.0f, 0x0243U, 0U },
    { 660.0f, 0x0246U, 0U },
};

static const u16 sOuterWallSlabFlags[8] = {
    0x0243U, 0x0243U, 0x0243U, 0x0243U,
    0x0246U, 0x0246U, 0x0246U, 0x0246U,
};

static void StageOuterWall_DispatchGateMain(OuterWallGateObj *obj) {
    u8 state_id = obj->state_stack[obj->state_depth].state_id;

    switch (state_id) {
    case OUTER_WALL_GATE_MAIN_INIT:
        StageOuterWall_Math_0033(obj);
        break;
    case OUTER_WALL_GATE_MAIN_UPDATE:
        StageOuterWall_Math_0034(obj);
        break;
    case OUTER_WALL_GATE_MAIN_DESTROY:
        StageOuterWall_Leaf_0042(obj);
        break;
    default:
        break;
    }
}

static void StageOuterWall_DispatchGateSub(OuterWallGateObj *obj) {
    u8 state_id = obj->state_stack[obj->state_depth].state_id;

    switch (state_id) {
    case OUTER_WALL_GATE_SUB_WAIT_TRIGGER:
        StageOuterWall_Leaf_0035(obj);
        break;
    case OUTER_WALL_GATE_SUB_RUMBLE_WAIT:
        StageOuterWall_Leaf_0036(obj);
        break;
    case OUTER_WALL_GATE_SUB_RUMBLE_STEP:
        StageOuterWall_Leaf_0037(obj);
        break;
    case OUTER_WALL_GATE_SUB_WAIT_DROP:
        StageOuterWall_Leaf_0038(obj);
        break;
    case OUTER_WALL_GATE_SUB_DROP:
        StageOuterWall_Leaf_0039(obj);
        break;
    case OUTER_WALL_GATE_SUB_SPAWN_DUST:
        StageOuterWall_Leaf_0040(obj);
        break;
    case OUTER_WALL_GATE_SUB_IDLE:
        StageOuterWall_Leaf_0041(0);
        break;
    default:
        break;
    }
}

static void StageOuterWall_DispatchSlabMain(OuterWallSlabObj *obj) {
    u8 state_id = obj->state_stack[obj->state_depth].state_id;

    switch (state_id) {
    case OUTER_WALL_SLAB_MAIN_INIT:
        StageOuterWall_Math_0045(obj);
        break;
    case OUTER_WALL_SLAB_MAIN_UPDATE:
        StageOuterWall_Leaf_0046(obj);
        break;
    case OUTER_WALL_SLAB_MAIN_DESTROY:
        StageOuterWall_Leaf_0054(obj);
        break;
    default:
        break;
    }
}

static void StageOuterWall_DispatchSlabSub(OuterWallSlabObj *obj) {
    u8 state_id = obj->state_stack[obj->state_depth].state_id;

    switch (state_id) {
    case OUTER_WALL_SLAB_SUB_WAIT_TRIGGER:
        StageOuterWall_Leaf_0047(obj);
        break;
    case OUTER_WALL_SLAB_SUB_LOWER:
        StageOuterWall_Leaf_0048(obj);
        break;
    case OUTER_WALL_SLAB_SUB_WAIT_COLLAPSE:
        StageOuterWall_Leaf_0049(obj);
        break;
    case OUTER_WALL_SLAB_SUB_COLLAPSE:
        StageOuterWall_Leaf_0050(obj);
        break;
    case OUTER_WALL_SLAB_SUB_IDLE:
        StageOuterWall_Leaf_0053(0);
        break;
    default:
        break;
    }
}

static void StageOuterWall_DispatchSlabCollapse(OuterWallSlabObj *obj) {
    u8 state_id = obj->state_stack[obj->state_depth].state_id;

    switch (state_id) {
    case OUTER_WALL_SLAB_COLLAPSE_TIP:
        StageOuterWall_Leaf_0051(obj);
        break;
    case OUTER_WALL_SLAB_COLLAPSE_FALL:
        StageOuterWall_Leaf_0052(obj);
        break;
    default:
        break;
    }
}

void StageOuterWall_Leaf_0027(void *obj_raw) {
    OuterWallLiftObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;
    f32 target_y;

    if ((sOuterWallFlags & 0x00200000U) != 0U) {
        fig->pos.y = obj->config->target_y;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    fig->pos.y = (f32)((f64)fig->pos.y + (2.0 / 3.0));
    target_y = obj->config->target_y;
    if (target_y < fig->pos.y) {
        fig->pos.y = target_y;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0028(s32 unused) {
    (void)unused;
}

void StageOuterWall_Leaf_0029(void *obj_raw) {
    OuterWallLiftObj *obj = obj_raw;

    obj->destroy_fn(obj);
}

s32 StageOuterWall_Step_0030(void *obj_raw, void *collision_ctx) {
    OuterWallLiftObj *obj = obj_raw;

    return WorldGen_Leaf_0157(obj->figure, collision_ctx, &obj->collision_work);
}

s32 StageOuterWall_Step_0031(void *obj_raw) {
    OuterWallLiftObj *obj = obj_raw;

    obj->flags &= 0xF7FFU;
    WorldGen_Leaf_0125(obj);
    return obj->saved_destroy_fn(obj);
}

void *StageOuterWall_Leaf_0032(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;

    obj->state_depth++;
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchGateMain(obj);
    obj->state_depth--;
    return NULL;
}

void *StageOuterWall_Math_0033(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    OuterWallFigure *fig;
    const s16 variant_modes[2] = { 0, 3 };
    u32 seg_addr = CVL_SEG06_OFF_0187D0;
    void *seg_handle = NULL;
    u16 event_flag;

    obj->config = &sOuterWallGateConfigs[spawn->variant];
    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    memcpy(&seg_handle, &seg_addr,
           sizeof(seg_handle) < sizeof(seg_addr) ? sizeof(seg_handle) : sizeof(seg_addr));
    fig->display_list = seg_handle;
    fig->flags |= 0x0900U;
    fig->asset_table = gGameState.state_field_2B14;
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->diffuse_color, &gGameState.state_field_007C, sizeof(fig->diffuse_color));
    obj->flags |= 0x1000U;
    obj->collision_data = WorldGen_Step_0103(fig->display_list, fig->asset_table);
    fig->extra_data = WorldGen_Step_0104(fig->display_list, fig->asset_table, 1);
    obj->current_y = fig->pos.y;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    obj->saved_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageOuterWall_Step_0043;
    WorldGen_Leaf_0039(obj);

    if (gWorkMem_0435 == 2 && variant_modes[spawn->variant] == 3) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 6);
        obj->state_stack[obj->state_depth].step_count++;
        StageOuterWall_DispatchGateMain(obj);
        return NULL;
    }

    event_flag = obj->config->event_flag;
    if (event_flag != 0U && CoreObj_Leaf_0106(&gWorkMem_0431, event_flag) != 0) {
        fig->pos.y = (f32)((f64)spawn->pos.y - 60.0);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 6);
        obj->state_stack[obj->state_depth].step_count++;
        StageOuterWall_DispatchGateMain(obj);
        return NULL;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchGateMain(obj);
    return NULL;
}

void *StageOuterWall_Math_0034(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;

    if (WorldGen_Step_0034(obj, &obj->spawn_params->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        obj->state_stack[obj->state_depth].step_count++;
        StageOuterWall_DispatchGateMain(obj);
        return NULL;
    }

    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->diffuse_color, &gGameState.state_field_007C, sizeof(fig->diffuse_color));
    obj->state_depth++;
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchGateSub(obj);
    obj->state_depth--;

    if (Archive_Step_0220(obj->sound_handle) != 0) {
        Archive_Step_0218(obj->sound_handle, &fig->pos);
    }

    sOuterWallGateHeight = obj->current_y;
    (void)sOuterWallGateHeight;
    return NULL;
}

void StageOuterWall_Leaf_0035(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;
    const u32 trigger_masks[2] = { 0x10000000U, 0x80000000U };

    obj->current_y = fig->pos.y;
    if ((trigger_masks[obj->spawn_params->variant] & sOuterWallFlags) != 0U &&
        (sOuterWallFlags & 0x00010000U) != 0U) {
        obj->sound_handle = Archive_Step_0209(0x186, &fig->pos);
        if (Archive_Step_0220(obj->sound_handle) != 0) {
            Archive_Math_0214(obj->sound_handle, 30.0f, 160.0f);
            Archive_Math_0215(obj->sound_handle, 3.0f, 0);
        }
        obj->wait_timer = 120;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0036(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;

    obj->current_y = fig->pos.y;
    if ((sOuterWallFlags & 0x00100000U) != 0U) {
        if (Archive_Step_0220(obj->sound_handle) != 0) {
            Archive_Step_0211(obj->sound_handle);
            obj->sound_handle = 0;
        }
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }

    if (Archive_Step_0220(obj->sound_handle) != 0 && (sOuterWallFlags & 0x00040000U) != 0U) {
        Archive_Step_0211(obj->sound_handle);
        obj->sound_handle = 0;
    }

    obj->wait_timer--;
    if (obj->wait_timer <= 0) {
        f32 current_y = fig->pos.y;
        obj->step_start_y = current_y;
        obj->current_y = current_y;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0037(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    OuterWallFigure *fig = obj->figure;
    s32 rand_x;
    s32 rand_y;
    s32 rand_z;

    rand_x = (s32)CoreObj_Leaf_0102(20000) - 10000;
    fig->pos.x = (f32)(((f64)(f32)rand_x * 0.0001 * 0.15) + (f64)spawn->pos.x);

    rand_y = (s32)CoreObj_Leaf_0102(20000) - 10000;
    fig->pos.y = (f32)(((f64)(f32)rand_y * 0.0001 * 0.15) + (f64)obj->current_y);

    rand_z = (s32)CoreObj_Leaf_0102(20000) - 10000;
    fig->pos.z = (f32)(((f64)(f32)rand_z * 0.0001 * 0.15) + (f64)spawn->pos.z);

    obj->current_y = (f32)((f64)obj->current_y - 0.05);

    if ((sOuterWallFlags & 0x00100000U) != 0U) {
        if (Archive_Step_0220(obj->sound_handle) != 0) {
            Archive_Step_0211(obj->sound_handle);
            obj->sound_handle = 0;
        }
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }

    if (Archive_Step_0220(obj->sound_handle) != 0 && (sOuterWallFlags & 0x00040000U) != 0U) {
        Archive_Step_0211(obj->sound_handle);
        obj->sound_handle = 0;
    }

    if ((gWorkMem_0421 % 15U) == 1U) {
        f32 offset_x = (f32)((f64)(f32)((s32)CoreObj_Leaf_0102(20000) - 10000) * 0.0001 * 85.0);
        f32 offset_z = (f32)((f64)(f32)((s32)CoreObj_Leaf_0102(20000) - 10000) * 0.0001 * 85.0);
        OuterWallDustObj *dust = ObjectNode_CreateChild(obj, 0x276);

        if (dust != NULL) {
            dust->pos.x = spawn->pos.x + offset_x;
            dust->pos.y = fig->pos.y;
            dust->pos.z = spawn->pos.z + offset_z;
        }
    }

    if (fig->pos.y <= obj->config->min_y) {
        if (Archive_Step_0220(obj->sound_handle) != 0) {
            Archive_Step_0211(obj->sound_handle);
            obj->sound_handle = 0;
        }
        fig->pos.x = spawn->pos.x;
        fig->pos.y = obj->config->min_y;
        fig->pos.z = spawn->pos.z;
        sOuterWallFlags |= 0x00002000U;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }

    if ((f64)obj->current_y <= ((f64)obj->step_start_y - 3.0)) {
        void *stack_ptr = obj->state_stack;
        s32 stack_bits = 0;

        fig->pos.x = spawn->pos.x;
        fig->pos.z = spawn->pos.z;
        fig->pos.y = (f32)((f64)obj->step_start_y - 3.0);
        obj->wait_timer = 120;
        memcpy(&stack_bits, &stack_ptr,
               sizeof(stack_bits) < sizeof(stack_ptr) ? sizeof(stack_bits) : sizeof(stack_ptr));
        CoreObj_Leaf_0043(stack_bits, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0038(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;

    obj->current_y = obj->figure->pos.y;
    if ((sOuterWallFlags & 0x00120000U) != 0U) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0039(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;
    f64 target_y;

    fig->pos.y = (f32)((f64)fig->pos.y - (4.0 / 3.0));
    obj->current_y = fig->pos.y;
    target_y = (f64)obj->spawn_params->pos.y - 60.0;
    if ((f64)fig->pos.y <= target_y) {
        f32 final_y = (f32)target_y;
        fig->pos.y = final_y;
        obj->current_y = final_y;
        sOuterWallFlags |= 0x00004000U;
        Archive_Step_0184(0x196);
        Archive_Step_0184(0x105);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0040(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;
    Vec3f scale_vec = { 8.0f, 8.0f, 8.0f };
    Vec3f spawn_pos;
    s32 step;
    s32 side;

    spawn_pos.y = fig->pos.y;
    for (step = 0; step < 5; step++) {
        for (side = 0; side < 4; side++) {
            u32 rand_val = (u32)CoreObj_Leaf_0102(10000);
            f32 along = (f32)(((((f64)(f32)rand_val * 0.0001 * 210.0) / 5.0) +
                               ((210.0 * (f64)step) / 5.0)) - 105.0);
            f64 scaled = (f64)along * 0.7;
            void *effect;

            switch (side) {
            case OUTER_WALL_SIDE_POS_Z:
                spawn_pos.x = (f32)((f64)fig->pos.x + scaled);
                spawn_pos.z = fig->pos.z + 105.0f;
                break;
            case OUTER_WALL_SIDE_NEG_Z:
                spawn_pos.x = (f32)((f64)fig->pos.x + scaled);
                spawn_pos.z = fig->pos.z - 105.0f;
                break;
            case OUTER_WALL_SIDE_POS_X:
                spawn_pos.x = fig->pos.x + 105.0f;
                spawn_pos.z = (f32)((f64)fig->pos.z + scaled);
                break;
            case OUTER_WALL_SIDE_NEG_X:
                spawn_pos.x = fig->pos.x - 105.0f;
                spawn_pos.z = (f32)((f64)fig->pos.z + scaled);
                break;
            default:
                break;
            }

            effect = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
            if (effect != NULL) {
                UiSprite_Math_0138(effect, &scale_vec, 0x2000);
            }
        }
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Leaf_0041(s32 unused) {
    (void)unused;
}

void StageOuterWall_Leaf_0042(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;

    obj->destroy_fn(obj);
}

void StageOuterWall_Step_0043(void *obj_raw) {
    OuterWallGateObj *obj = obj_raw;

    WorldGen_Leaf_0125(obj);
    if (Archive_Step_0220(obj->sound_handle) != 0) {
        Archive_Step_0211(obj->sound_handle);
    }
    obj->saved_destroy_fn(obj);
}

void *StageOuterWall_Leaf_0044(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;

    obj->state_depth++;
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchSlabMain(obj);
    obj->state_depth--;
    return NULL;
}

void *StageOuterWall_Math_0045(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    const u16 *flag_ptr = &sOuterWallSlabFlags[spawn->variant];
    OuterWallFigure *fig;
    OuterWallFigure *child;
    u32 seg_addr = CVL_SEG06_OFF_015380;
    void *seg_handle = NULL;

    obj->event_flag_ptr = flag_ptr;
    if (*flag_ptr != 0U && CoreObj_Leaf_0106(&gWorkMem_0431, *flag_ptr) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    memcpy(&seg_handle, &seg_addr,
           sizeof(seg_handle) < sizeof(seg_addr) ? sizeof(seg_handle) : sizeof(seg_addr));
    fig->display_list = NULL;
    fig->asset_table = gWorkMem_0473;
    obj->flags |= 0x1000U;
    obj->collision_data = WorldGen_Step_0103(seg_handle, fig->asset_table);
    fig->extra_data = WorldGen_Step_0104(seg_handle, fig->asset_table, 8);

    child = CoreObj_Math_0132(1, fig);
    if (child == NULL) {
        obj->destroy_fn(obj);
        return NULL;
    }

    child->display_list = seg_handle;
    child->flags |= 0x0900U;
    child->asset_table = gGameState.state_field_2B14;
    memcpy(&child->ambient_color, &gGameState.state_field_2B0C, sizeof(child->ambient_color));
    memcpy(&child->diffuse_color, &gGameState.state_field_007C, sizeof(child->diffuse_color));
    child->extra_data = WorldGen_Step_0104(seg_handle, gGameState.state_field_2B14, 1);
    child->parent->pos.y = (f32)((f64)child->parent->pos.y + 61.0);

    if (WorldGen_Step_0123(obj) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    obj->saved_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageOuterWall_Step_0055;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchSlabMain(obj);
    return NULL;
}

void *StageOuterWall_Leaf_0046(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;

    if (WorldGen_Step_0034(obj, &obj->spawn_params->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        obj->state_stack[obj->state_depth].step_count++;
        StageOuterWall_DispatchSlabMain(obj);
        return NULL;
    }

    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->diffuse_color, &gGameState.state_field_007C, sizeof(fig->diffuse_color));
    obj->state_depth++;
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchSlabSub(obj);
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Leaf_0047(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    const u32 trigger_masks[2] = { 0x10000000U, 0x80000000U };

    if ((sOuterWallFlags & 0x00200000U) != 0U) {
        obj->figure->pos.y = spawn->pos.y;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    if ((trigger_masks[spawn->variant / 4U] & sOuterWallFlags) != 0U &&
        (sOuterWallFlags & 0x00010000U) != 0U) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0048(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    OuterWallFigure *fig = obj->figure;

    if ((sOuterWallFlags & 0x00200000U) != 0U) {
        fig->pos.y = spawn->pos.y;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    fig->pos.y = (f32)((f64)fig->pos.y - 5.0);
    if (fig->pos.y <= spawn->pos.y) {
        Vec3f scale_vec = { 4.0f, 4.0f, 4.0f };
        Vec3f local_offset = { 0.0f, 0.0f, 0.0f };
        s32 step;

        for (step = 0; step < 5; step++) {
            u32 rand_val = (u32)CoreObj_Leaf_0102(10000);
            s32 fig_bits = 0;
            void *effect;

            local_offset.x = (f32)(((((f64)(f32)rand_val * 0.0001 * 130.0 * 10.0) / 5.0) +
                                    ((1300.0 * (f64)step) / 5.0)) - 650.0);
            memcpy(&fig_bits, &fig,
                   sizeof(fig_bits) < sizeof(fig) ? sizeof(fig_bits) : sizeof(fig));
            effect = UiSprite_Step_0114(fig_bits, 0x1E, 0x1E, &local_offset, NULL, 0x20000000);
            if (effect != NULL) {
                UiSprite_Math_0138(effect, &scale_vec, 0x2000);
            }
        }

        Archive_Step_0184(0x127);
        fig->pos.y = spawn->pos.y;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0049(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;

    if ((sOuterWallFlags & 0x00040000U) != 0U) {
        u16 variant = obj->spawn_params->variant;

        if (variant == 0U || variant == 6U) {
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
            return;
        }
        obj->angular_vel = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void *StageOuterWall_Leaf_0050(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;

    if ((f64)obj->figure->pos.y < ((f64)obj->spawn_params->pos.y - 200.0)) {
        obj->destroy_fn(obj);
        return NULL;
    }

    obj->state_depth++;
    obj->state_stack[obj->state_depth].step_count++;
    StageOuterWall_DispatchSlabCollapse(obj);
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Leaf_0051(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;

    obj->angular_vel += 9;
    fig->first_child->rot.x += obj->angular_vel;
    if (fig->first_child->rot.x >= 0x3D01) {
        Vec3f scale_vec = { 5.0f, 5.0f, 5.0f };
        Vec3f world_pos = { 0.0f, 0.0f, 0.0f };
        Vec3f local_pos;
        s32 step;

        for (step = 0; step < 5; step++) {
            u32 rand_x = (u32)CoreObj_Leaf_0102(10000);
            u32 rand_y;
            void *effect;

            local_pos.x = (f32)(((((f64)(f32)rand_x * 0.0001 * 130.0 * 10.0) / 5.0) +
                                 ((1300.0 * (f64)step) / 5.0)) - 650.0);
            rand_y = (u32)CoreObj_Leaf_0102(10000);
            local_pos.z = 30.0f;
            local_pos.y = (f32)((((f64)(f32)rand_y * 0.0001 * 0.7) + 0.2) * 60.0 * 10.0);
            CoreObj_Leaf_0080(&local_pos, fig->first_child->transform_mtx, &world_pos);
            effect = UiSprite_Step_0113(0x1E, 0x1E, &world_pos, 0x20000000);
            if (effect != NULL) {
                UiSprite_Math_0138(effect, &scale_vec, 0x2000);
            }
        }

        obj->fall_frame = 0;
        fig->first_child->extra_data = WorldGen_Step_0104(fig->display_list, fig->asset_table, 8);
        Archive_Math_0176(0x183, &fig->pos);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0052(void *obj_raw) {
    OuterWallSlabObj *obj = obj_raw;
    OuterWallFigure *fig = obj->figure;
    OuterWallSpawnParams *spawn = obj->spawn_params;
    f32 cos_val;
    f32 horiz_dist;
    f32 sin_val;
    f64 frame;

    fig->rot.x += 0x222;
    fig->rot.y += 0x11;
    fig->rot.z += 0x11;
    obj->fall_frame++;

    cos_val = (f32)coss(0x2400) / 32768.0f;
    horiz_dist = (f32)((f64)cos_val * 3.0 * (f64)obj->fall_frame);
    sin_val = (f32)sins(0x2400) / 32768.0f;
    frame = (f64)obj->fall_frame;
    fig->pos.y = (f32)((((f64)sin_val * 3.0 * frame) + ((-0.0544444434345) * frame * frame)) +
                       (f64)spawn->pos.y);

    switch (spawn->yaw) {
    case OUTER_WALL_YAW_POS_Z:
        fig->pos.z = spawn->pos.z + horiz_dist;
        break;
    case OUTER_WALL_YAW_POS_X:
        fig->pos.x = spawn->pos.x + horiz_dist;
        break;
    case OUTER_WALL_YAW_NEG_Z:
        fig->pos.z = spawn->pos.z - horiz_dist;
        break;
    case OUTER_WALL_YAW_NEG_X:
        fig->pos.x = spawn->pos.x - horiz_dist;
        break;
    default:
        break;
    }
}
