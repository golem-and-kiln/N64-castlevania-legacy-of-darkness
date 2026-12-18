/* Outer wall stage puzzle, cutscene camera, and target spawn state machines. */
#include "game_api.h"
#include "stages/stage_outer_wall_gamma.h"

#include <string.h>

static u32 sOuterWallStateFlags;

static const u16 kOuterWallFlagBits[4] = {
    0x0243U,
    0x0244U,
    0x0245U,
    0x0246U,
};

/* Advances the nested state depth, increments its step counter, and returns the state ID. */
static u8 StageOuterWall_PushStateStep(StageOuterWallNode *obj) {
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->state_stack[depth].step++;
    return obj->state_stack[depth].state;
}

/* Dispatches a state ID from the root outer wall state table. */
static void StageOuterWall_DispatchRootState(StageOuterWallNode *obj, u8 state_id) {
    switch ((StageOuterWallRootState)state_id) {
        case WALL_ROOT_INIT:
            StageOuterWall_Step_0082(obj);
            break;
        case WALL_ROOT_LOOP:
            StageOuterWall_Leaf_0083(obj);
            break;
        case WALL_ROOT_CLEANUP:
            StageOuterWall_Leaf_0105(obj);
            break;
        case WALL_ROOT_SCAN_SLOTS:
            StageOuterWall_Step_0084(obj);
            break;
        case WALL_ROOT_SPAWN_TARGET:
            StageOuterWall_Leaf_0085(obj);
            break;
        case WALL_ROOT_ACTIVATE_STAGE:
            StageOuterWall_Step_0086(obj);
            break;
        case WALL_ROOT_WAIT_TRIGGER:
            StageOuterWall_Step_0087(obj);
            break;
        case WALL_ROOT_CUTSCENE:
            StageOuterWall_Leaf_0088(obj);
            break;
        case WALL_ROOT_COMPLETE:
            StageOuterWall_Leaf_0094(obj);
            break;
        case WALL_ROOT_ALL_DONE:
            StageOuterWall_Leaf_0098(obj);
            break;
        case WALL_ROOT_IDLE_NOP:
            StageOuterWall_Leaf_0099(0);
            break;
        case WALL_ROOT_ALT_MODE:
            StageOuterWall_Leaf_0100(obj);
            break;
        default:
            break;
    }
}

/* Applies the cutscene camera eye/target pose for the active outer wall slot. */
static void StageOuterWall_ApplyCameraPose(const StageOuterWallNode *obj, void *camera_ctx, s32 reset_cam) {
    static const Vec3f kCamEyePositions[2] = {
        { -355.0f, 251.0f, 343.0f },
        { 896.0f, 660.0f, -1619.0f },
    };
    static const Vec3f kCamLookTargets[2] = {
        { -237.0f, 161.0f, 537.0f },
        { 1119.0f, 630.0f, -1460.0f },
    };
    Vec3f eye[2];
    Vec3f target[2];
    s32 cam_idx;

    eye[0] = kCamEyePositions[0];
    eye[1] = kCamEyePositions[1];
    target[0] = kCamLookTargets[0];
    target[1] = kCamLookTargets[1];
    cam_idx = (obj->selected_slot == 0) ? 0 : 1;

    PlayerCore_Leaf_0088(camera_ctx, 0);
    if (reset_cam != 0) {
        PlayerCore_Step_0105(camera_ctx);
    }
    PlayerCore_Step_0094(camera_ctx, &eye[cam_idx]);
    PlayerCore_Step_0101(camera_ctx, &target[cam_idx]);
}

void * StageOuterWall_Leaf_0079(void *node) {
    f32 scale[2];
    f32 offset[3];

    scale[0] = 0.00999999978f;
    scale[1] = 0.00999999978f;
    offset[0] = 0.0f;
    offset[1] = -0.5f;
    offset[2] = 0.0f;
    UiSprite_Math_0136(NULL, offset, 0x4000U);
    return UiSprite_Math_0138(node, scale, 0x4000U);
}

s32 StageOuterWall_Step_0080(void *node) {
    StageOuterWallPropNode *prop = node;
    const StageOuterWallActionFn *action_slot = &prop->action;

    prop->flags &= 0xF7FFU;
    if (Archive_Step_0220(prop->archive_handle) != 0) {
        Archive_Step_0211(prop->archive_handle);
    }
    WorldGen_Leaf_0125(prop);
    return (*action_slot)(prop);
}

void * StageOuterWall_Leaf_0081(void *node) {
    StageOuterWallNode *obj = node;
    u8 state_id = StageOuterWall_PushStateStep(obj);

    StageOuterWall_DispatchRootState(obj, state_id);
    obj->state_depth--;
    return NULL;
}

void * StageOuterWall_Step_0082(void *node) {
    StageOuterWallNode *obj = node;
    s16 depth;

    sOuterWallStateFlags = 0U;
    if (CoreObj_Step_0067(obj, 0, 0x20U, 0) == NULL) {
        obj->destroy(obj);
        return NULL;
    }
    obj->progress_state = 0;
    obj->selected_slot = 0;
    obj->target_obj = NULL;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    depth = obj->state_depth;
    obj->state_stack[depth].step++;
    StageOuterWall_DispatchRootState(obj, obj->state_stack[depth].state);
    return NULL;
}

void * StageOuterWall_Leaf_0083(void *node) {
    StageOuterWallNode *obj = node;
    u8 state_id = StageOuterWall_PushStateStep(obj);

    StageOuterWall_DispatchRootState(obj, (u8)(state_id + WALL_ROOT_SCAN_SLOTS));
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Step_0084(void *node) {
    static const u32 kSlotMasks[4] = {
        0x10000000U,
        0x20000000U,
        0x40000000U,
        0x80000000U,
    };
    StageOuterWallNode *obj = node;
    s16 slot_idx;
    s32 completed_count = 0;

    if ((gWorkMem_0496 & 1U) != 0U) {
        obj->selected_slot = 3;
        sOuterWallStateFlags |= 0x80000000U;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 8);
        return;
    }

    for (slot_idx = 0; slot_idx < 4; slot_idx++) {
        u16 bit_id = kOuterWallFlagBits[slot_idx];
        s32 is_set = 0;

        if (bit_id != 0U) {
            is_set = CoreObj_Leaf_0106(gWorkMem_0431, bit_id);
        }
        if (is_set != 0) {
            completed_count++;
            continue;
        }
        if (StageOuterWall_Leaf_0106(slot_idx) != NULL) {
            u32 slot_masks[4];
            s16 work_val = 0;

            slot_masks[0] = kSlotMasks[0];
            slot_masks[1] = kSlotMasks[1];
            slot_masks[2] = kSlotMasks[2];
            slot_masks[3] = kSlotMasks[3];
            memcpy(&work_val, &gWorkMem_0435, sizeof(work_val));
            if ((work_val != 2) || (slot_idx != 3)) {
                obj->selected_slot = slot_idx;
                sOuterWallStateFlags |= slot_masks[slot_idx];
                CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
            }
            return;
        }
    }

    if (completed_count == 4) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
    }
}

void StageOuterWall_Leaf_0085(void *node) {
    static const StageOuterWallSpawnConfig kSpawnConfigs[4] = {
        { { -230.0f, 80.0f, 560.0f }, 0x20B3, 1U, 0U, 0U },
        { { 800.0f, 25.0f, 550.0f }, 0x20EF, 2U, 0U, 0U },
        { { 260.0f, 380.0f, -1425.0f }, 0x20B3, 4U, 0U, 0U },
        { { 1120.0f, 590.0f, -1470.0f }, 0x20B6, 1U, 0U, 0U },
    };
    StageOuterWallNode *obj = node;
    StageOuterWallParams *params = obj->params;
    const StageOuterWallSpawnConfig *cfg = &kSpawnConfigs[obj->selected_slot];
    void *parent_obj = NULL;
    StageOuterWallChildNode *child;

    params->flags |= 0x8000U;
    params->pos = cfg->pos;
    params->kind_id = cfg->kind_id;
    params->spawn_param = cfg->spawn_param;
    params->rot_x = cfg->rot_x;
    params->rot_y = cfg->rot_y;

    memcpy(&parent_obj, &gWorkMem_0455, sizeof(parent_obj));
    child = ObjectNode_CreateChild(parent_obj, params->kind_id);
    obj->target_obj = child;
    if (child == NULL) {
        obj->destroy(obj);
        return;
    }
    child->callback = StageOuterWall_Leaf_0107;
    child->params = params;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Step_0086(void *node) {
    StageOuterWallNode *obj = node;

    sOuterWallStateFlags |= 0x10000U;
    if (obj->selected_slot == 1) {
        WorldGen_Leaf_0133(1);
    }
    if (obj->selected_slot == 2) {
        WorldGen_Leaf_0133(2);
    }
    Archive_Step_0228(0x15U);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Step_0087(void *node) {
    StageOuterWallNode *obj = node;
    u32 *player_flags = NULL;

    memcpy(&player_flags, &gGameState.state_field_2964, sizeof(player_flags));
    if (((gGameState.char_overlay_index != 2) || (obj->selected_slot != 3)) &&
        ((obj->params->flags & 0x8000U) == 0U)) {
        sOuterWallStateFlags = 0U;
        obj->target_obj = NULL;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 0);
        return;
    }
    if ((sOuterWallStateFlags & 0x2000U) != 0U) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 4);
        return;
    }
    if ((GfxVfx_Step_0069(obj->target_obj) & 0x10) != 0) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 5);
        return;
    }
    if ((*player_flags & 0x80000000U) != 0U) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 6);
    }
}

void * StageOuterWall_Leaf_0088(void *node) {
    StageOuterWallNode *obj = node;

    switch ((StageOuterWallCutsceneState)StageOuterWall_PushStateStep(obj)) {
        case WALL_CUTSCENE_FADE_OUT:
            StageOuterWall_Leaf_0089(obj);
            break;
        case WALL_CUTSCENE_AIM_CAMERA:
            StageOuterWall_Step_0090(obj);
            break;
        case WALL_CUTSCENE_FADE_IN:
            StageOuterWall_Step_0091(obj);
            break;
        case WALL_CUTSCENE_HOLD_TIMER:
            StageOuterWall_Step_0092(obj);
            break;
        case WALL_CUTSCENE_IDLE_CAMERA:
            StageOuterWall_Step_0093(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Leaf_0089(void *node) {
    StageOuterWallNode *obj = node;

    Archive_Leaf_0011(-0x8000, 0x5A, 0, 0, 0U);
    gGameState.state_field_2908 |= 0x40;
    gGameState.state_field_2908 |= 8;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Step_0090(void *node) {
    StageOuterWallNode *obj = node;
    void *camera_ctx = NULL;

    if (Archive_Leaf_0012() == 0) {
        memcpy(&camera_ctx, &gGameState.state_field_2B6C, sizeof(camera_ctx));
        StageOuterWall_ApplyCameraPose(obj, camera_ctx, 1);
        Archive_Leaf_0011(0x4000, 0x3C, 0, 0, 0U);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Step_0091(void *node) {
    StageOuterWallNode *obj = node;
    void *camera_ctx = NULL;

    memcpy(&camera_ctx, &gWorkMem_0490, sizeof(camera_ctx));
    StageOuterWall_ApplyCameraPose(obj, camera_ctx, 0);
    if (Archive_Leaf_0012() == 0) {
        obj->timer = 0x1E;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Step_0092(void *node) {
    StageOuterWallNode *obj = node;
    u32 *player_flags = NULL;
    u32 *target_flags = obj->target_obj->status_flags;
    void *camera_ctx = NULL;

    memcpy(&player_flags, &gGameState.state_field_2964, sizeof(player_flags));
    memcpy(&camera_ctx, &gGameState.state_field_2B6C, sizeof(camera_ctx));
    StageOuterWall_ApplyCameraPose(obj, camera_ctx, 0);

    obj->timer--;
    if (obj->timer <= 0) {
        *player_flags |= 0x80000000U;
        *target_flags |= 0x80000000U;
        gGameState.state_field_2908 &= ~0x40;
        gGameState.state_field_2908 &= ~8;
        sOuterWallStateFlags |= 0x20000U;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Step_0093(void *node) {
    StageOuterWallNode *obj = node;
    void *camera_ctx = NULL;

    memcpy(&camera_ctx, &gWorkMem_0490, sizeof(camera_ctx));
    StageOuterWall_ApplyCameraPose(obj, camera_ctx, 0);
}

void * StageOuterWall_Leaf_0094(void *node) {
    StageOuterWallNode *obj = node;

    switch ((StageOuterWallCompleteState)StageOuterWall_PushStateStep(obj)) {
        case WALL_COMPLETE_RECORD_BIT:
            StageOuterWall_Step_0095(obj);
            break;
        case WALL_COMPLETE_CHECK_BOUNDS:
            StageOuterWall_Leaf_0096(obj);
            break;
        case WALL_COMPLETE_RESET_CHECK:
            StageOuterWall_Leaf_0097(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

s32 StageOuterWall_Step_0095(void *node) {
    StageOuterWallNode *obj = node;
    u16 bit_id;

    sOuterWallStateFlags |= 0x40000U;
    if (obj->selected_slot == 1) {
        WorldGen_Leaf_0135(1);
    }
    if (obj->selected_slot == 2) {
        WorldGen_Leaf_0135(2);
    }
    bit_id = kOuterWallFlagBits[obj->selected_slot];
    if (bit_id != 0U) {
        Bitset_SetBit(gWorkMem_0431, bit_id);
    }
    if ((obj->selected_slot == 1) || (obj->selected_slot == 2)) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    Archive_Step_0228(0x8BU);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return 0;
}

void StageOuterWall_Leaf_0096(void *node) {
    static const f32 kBoundsXZ[2][2] = {
        { -230.0f, 560.0f },
        { 1120.0f, -1470.0f },
    };
    StageOuterWallNode *obj = node;
    StageOuterWallEntityPos *player = NULL;
    s32 idx = (obj->selected_slot == 0) ? 0 : 1;
    f32 ref_x = kBoundsXZ[idx][0];
    f32 ref_z = kBoundsXZ[idx][1];
    f32 dist_x;
    f32 dist_z;

    memcpy(&player, &gWorkMem_0460, sizeof(player));
    dist_x = (player->pos.x < ref_x) ? -(player->pos.x - ref_x) : (player->pos.x - ref_x);
    if (!(dist_x > 160.0)) {
        dist_z = (player->pos.z < ref_z) ? -(player->pos.z - ref_z) : (player->pos.z - ref_z);
        if (!(dist_z > 160.0)) {
            return;
        }
    }
    sOuterWallStateFlags |= 0x100000U;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Leaf_0097(void *node) {
    StageOuterWallNode *obj = node;

    if ((((obj->selected_slot != 0) && (obj->selected_slot != 3)) ||
         ((sOuterWallStateFlags & 0x4000U) == 0U)) &&
        ((obj->params->flags & 0x8000U) == 0U)) {
        void *stack_ptr = obj->state_stack;
        s32 stack_bits = 0;

        sOuterWallStateFlags = 0U;
        obj->target_obj = NULL;
        memcpy(&stack_bits, &stack_ptr,
               sizeof(stack_bits) < sizeof(stack_ptr) ? sizeof(stack_bits) : sizeof(stack_ptr));
        CoreObj_Leaf_0046(stack_bits, &obj->state_depth, 0);
    }
}

void StageOuterWall_Leaf_0098(void *node) {
    StageOuterWallNode *obj = node;

    sOuterWallStateFlags |= 0x80000U;
    CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 7);
}

void StageOuterWall_Leaf_0099(s32 unused) {
    (void)unused;
}

s32 StageOuterWall_Leaf_0100(void *node) {
    StageOuterWallNode *obj = node;

    if (obj->progress_state == -1) {
        obj->progress_state = 0;
        sOuterWallStateFlags |= 0x200000U;
        sOuterWallStateFlags |= 0x10000U;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 3);
    }
    if ((gWorkMem_0496 & 1U) == 0U) {
        Archive_Step_0228(0x15U);
        sOuterWallStateFlags |= 0x10000U;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        return 0;
    }

    switch ((StageOuterWallAltState)StageOuterWall_PushStateStep(obj)) {
        case WALL_ALT_FIND_TARGET:
            StageOuterWall_Step_0101(obj);
            break;
        case WALL_ALT_WAIT_STATE:
            StageOuterWall_Leaf_0102(obj);
            break;
        case WALL_ALT_MARK_ACTIVE:
            StageOuterWall_Leaf_0103(obj);
            break;
        case WALL_ALT_IDLE_NOP:
            StageOuterWall_Leaf_0104(0);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return 0;
}

void StageOuterWall_Step_0101(void *node) {
    StageOuterWallNode *obj = node;
    void *target = CoreObj_Step_0056(0x20DC);

    if (target != NULL) {
        obj->target_obj = target;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0102(void *node) {
    StageOuterWallNode *obj = node;

    if (obj->progress_state == 6) {
        obj->progress_state = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0103(void *node) {
    StageOuterWallNode *obj = node;

    sOuterWallStateFlags |= 0x10000U;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageOuterWall_Leaf_0104(s32 unused) {
    (void)unused;
}
