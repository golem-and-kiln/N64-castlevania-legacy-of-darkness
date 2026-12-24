/* Model animation state transitions, step sequencing, and attachment updates. */

#include "game_api.h"
#include "gfx/display_list_and_model_gamma.h"

static f32 sLocalStepAudioEntry = 1.60167876e-37f;

static CvlModelGameState *CvlModelGamma_GetGameState(void) {
    void *raw = &gGameState;

    return raw;
}

static s32 CvlModelGamma_IsPauseButtonTriggered(void) {
    void *raw = &gWorkMem_0110;
    CvlModelInputState *input = raw;

    return (input->active != 0) && ((input->buttons & 0x2000U) != 0);
}

static void CvlModelGamma_AdvanceAndDispatch(CvlModelCtrlNode *node, void *table_raw) {
    CvlModelStateFn *table = table_raw;
    DisplayListAndCvlModelStateSlot *slot = &node->state_slots[node->state_depth];

    slot->timer++;
    table[slot->state_id](node);
}

static s32 CvlModelGamma_AsInt32(const void *ptr) {
    return (s32)(size_t)ptr;
}

static void CvlModelGamma_TransitionState(CvlModelCtrlNode *node, s16 next_state, void *table_raw) {
    CoreObj_Leaf_0044(&node->state_slots[0], &node->state_depth, next_state);
    CvlModelGamma_AdvanceAndDispatch(node, table_raw);
}

static s32 CvlModelGamma_IsAltActionActive(CvlModelActorData *actor, CvlModelGameState *gs) {
    if ((actor->flags & 0x10000000U) != 0) {
        return 1;
    }
    return ((actor->flags & 0x08000000U) != 0) && (gs->timer_287A < 0x1388);
}

static void *CvlModelGamma_UpdateAnim(CvlModelCtrlNode *node, CvlModelActorData *actor,
                                      CvlModelGameState *gs, void *anim_table_raw) {
    s32 *anim_table = anim_table_raw;
    s32 anim_id = anim_table[gs->char_id];

    if (gs->char_id == 0) {
        return InputSave_Step_0069(&actor->anim_flags, &gStaticData_0056,
                                   anim_id, gs->anim_speed_bits);
    }
    return GfxModel_Math_0008(&actor->anim_flags, node->figure_node, &gStaticData_0056, anim_id, 0.0f);
}

static s32 CvlModelGamma_ShouldResetCounter(CvlModelGameState *gs) {
    CvlModelActorData *player_actor;

    if (gs->first_person_cam_active != 0) {
        return 1;
    }
    player_actor = gs->player_node->actor_data;
    return (player_actor->state_kind == 0x18U) && (player_actor->flags == 9U);
}

static void CvlModelGamma_SetAnimFromTable(CvlModelCtrlNode *node, void *anim_table_raw) {
    s32 *anim_table = anim_table_raw;
    void *char_raw = &gWorkMem_0436;
    s16 *char_idx = char_raw;

    node->actor_data->anim_id = (s16)anim_table[*char_idx];
}

static void CvlModelGamma_TriggerJointEffect(CvlModelJointNode *joint, f32 scale_val,
                                             void *double_const_raw, f32 duration) {
    f64 *factor = double_const_raw;
    f32 param = (f32)((f64)scale_val * (*factor));

    GfxRender_Math_0050(CvlModelGamma_AsInt32(&joint->pos_A8), -1.0f, param, 3.0f, duration);
}

void GfxModel_Leaf_0036(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();
    s16 count;

    if (((actor->status_flags & 0x40000000U) != 0) || CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 4, &gStaticData_0093);
        return;
    }
    if (CvlModelGamma_IsAltActionActive(actor, gs)) {
        CvlModelGamma_TransitionState(node, 2, &gStaticData_0093);
        return;
    }

    actor->flags &= ~8U;
    if (CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0087) != NULL) {
        actor->counter_E0 = 0;
    }
    if (CvlModelGamma_ShouldResetCounter(gs)) {
        actor->counter_E0 = 0;
    }

    count = actor->counter_E0;
    actor->counter_E0 = count + 1;
    if ((u32)(gs->frame_scale * 30.0f) < (u32)count) {
        CvlModelGamma_TransitionState(node, 3, &gStaticData_0093);
        return;
    }

    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);
}

void GfxModel_Math_0037(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();

    if (((actor->status_flags & 0x40000000U) != 0) || CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 5, &gStaticData_0093);
        return;
    }
    if (!CvlModelGamma_IsAltActionActive(actor, gs)) {
        CvlModelGamma_TransitionState(node, 1, &gStaticData_0093);
        return;
    }

    actor->flags &= ~8U;
    CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0088);
    GfxModel_Step_0023(node);
    if ((actor->anim_flags & 0x20U) != 0) {
        Audio_TriggerIndexedEntry(&gStaticData_0094, 0);
    }
    GfxModel_Math_0033(node);
}

void GfxModel_Math_0038(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelJointNode *fig = node->figure_node;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();
    s16 char_id;

    void *wm_0124_raw = &gWorkMem_0124;
    u32 *wm_0124 = wm_0124_raw;
    void *wm_0142_raw = &gWorkMem_0142;
    s16 *wm_0142 = wm_0142_raw;
    void *wm_0436_raw = &gWorkMem_0436;
    s16 *wm_0436 = wm_0436_raw;

    if (((actor->status_flags & 0x40000000U) != 0) || CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 5, &gStaticData_0093);
        return;
    }

    actor->flags &= ~8U;
    CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0089);

    if (GfxModel_Step_0023(node) == -1) {
        CoreObj_Leaf_0044(&node->state_slots[0], &node->state_depth, 1);
    } else if ((actor->frame_tag == 0xFE) && ((*wm_0124 & 0x10U) != 0)) {
        GfxRender_Step_0111(*wm_0142, CvlModelGamma_AsInt32(&fig->pos_50));
    }

    char_id = gs->char_id;
    if ((char_id == 1) && (node->state_slots[node->state_depth].timer == 0xF)) {
        Archive_Math_0176(0x2A9U, &gs->joint_2960->pos_50);
        char_id = *wm_0436;
    }
    if ((char_id == 4) && (node->state_slots[node->state_depth].timer == 0x1E)) {
        Archive_Math_0176(0x324U, &gs->joint_2960->pos_50);
    }

    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0039(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();
    s16 count;

    if (((actor->status_flags & 0x40000000U) == 0) && !CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 1, &gStaticData_0093);
        return;
    }
    if (CvlModelGamma_IsAltActionActive(actor, gs)) {
        CvlModelGamma_TransitionState(node, 5, &gStaticData_0093);
        return;
    }

    actor->flags |= 8U;
    if (CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0090) != NULL) {
        actor->counter_E0 = 0;
    }
    if (CvlModelGamma_ShouldResetCounter(gs)) {
        actor->counter_E0 = 0;
    }

    count = actor->counter_E0;
    actor->counter_E0 = count + 1;
    if ((u32)(gs->frame_scale * 30.0f) < (u32)count) {
        CvlModelGamma_TransitionState(node, 6, &gStaticData_0093);
        return;
    }

    GfxModel_Step_0023(node);
    GfxModel_Math_0033(node);
}

void GfxModel_Math_0040(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();

    if (((actor->status_flags & 0x40000000U) == 0) && !CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 2, &gStaticData_0093);
        return;
    }
    if (!CvlModelGamma_IsAltActionActive(actor, gs)) {
        CvlModelGamma_TransitionState(node, 4, &gStaticData_0093);
        return;
    }

    actor->flags |= 8U;
    CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0091);
    GfxModel_Step_0023(node);
    if ((actor->anim_flags & 0x20U) != 0) {
        Audio_TriggerIndexedEntry(&gStaticData_0095, 0);
    }
    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0041(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();

    if (((actor->status_flags & 0x40000000U) == 0) && !CvlModelGamma_IsPauseButtonTriggered()) {
        CvlModelGamma_TransitionState(node, 2, &gStaticData_0093);
        return;
    }

    actor->flags |= 8U;
    CvlModelGamma_UpdateAnim(node, actor, gs, &gStaticData_0092);
    if (GfxModel_Step_0023(node) == -1) {
        CoreObj_Leaf_0044(&node->state_slots[0], &node->state_depth, 4);
    }
    GfxModel_Math_0033(node);
}

void GfxModel_Leaf_0042(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    node->state_depth++;
    CvlModelGamma_AdvanceAndDispatch(node, &gStaticData_0104);
    node->state_depth--;
}

void GfxModel_Leaf_0043(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    void *scale_raw = &gStaticData_0663;
    f32 *scale_ptr = scale_raw;
    void *wm_0145_raw = &gWorkMem_0145;
    u32 *wm_0145 = wm_0145_raw;
    void *wm_0146_raw = &gWorkMem_0146;
    u32 *wm_0146 = wm_0146_raw;
    void *wm_0147_raw = &gWorkMem_0147;
    u32 *wm_0147 = wm_0147_raw;
    void *wm_0149_raw = &gWorkMem_0149;
    u32 *wm_0149 = wm_0149_raw;

    *wm_0145 = 0;
    *wm_0146 = (u32)(kFloatConst_0276 * 1.5f);
    *wm_0147 = (u32)(kFloatConst_0276 * (*scale_ptr));
    *wm_0149 = 0;
    UiMenu_Step_0064(0x2710, 0);
    CvlModelGamma_TransitionState(node, 1, &gStaticData_0104);
}

s32 GfxModel_Step_0044(void) {
    CvlModelCtrlNode * volatile node_slot = NULL;
    CvlModelCtrlNode *node = node_slot;
    CvlModelActorData *actor;
    void *joint_ptr_raw = &gWorkMem_0460;
    CvlModelJointNode **joint_ptr = joint_ptr_raw;
    s16 next_state;

    if (node == NULL) {
        return 0;
    }

    actor = node->actor_data;
    if ((actor->step_mode < CVL_MODEL_STEP_01) || (actor->step_mode > CVL_MODEL_STEP_11)) {
        if ((actor->flags & 0x4000U) != 0) {
            actor->step_mode = ((actor->step_flags & 0x80U) != 0) ? CVL_MODEL_STEP_04 : CVL_MODEL_STEP_05;
        } else if ((actor->flags & 0x08000000U) != 0) {
            actor->step_mode = CVL_MODEL_STEP_02;
        } else {
            actor->step_mode = CVL_MODEL_STEP_01;
        }
    }

    switch (actor->step_mode) {
    case CVL_MODEL_STEP_01:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 2;
        break;
    case CVL_MODEL_STEP_02:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 3;
        break;
    case CVL_MODEL_STEP_03:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 4;
        break;
    case CVL_MODEL_STEP_04:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 5;
        break;
    case CVL_MODEL_STEP_05:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 6;
        break;
    case CVL_MODEL_STEP_06:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        Archive_Math_0176(0x25BU, &(*joint_ptr)->pos_50);
        next_state = 7;
        break;
    case CVL_MODEL_STEP_07:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        Archive_Math_0176(0x246U, &(*joint_ptr)->pos_50);
        Archive_Math_0176(0x2CBU, &(*joint_ptr)->pos_50);
        next_state = 8;
        break;
    case CVL_MODEL_STEP_08:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        Archive_Math_0176(0x231U, &(*joint_ptr)->pos_50);
        next_state = 9;
        break;
    case CVL_MODEL_STEP_09:
        next_state = 0xB;
        break;
    case CVL_MODEL_STEP_10:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        Archive_Math_0176(0x231U, &(*joint_ptr)->pos_50);
        next_state = 0xC;
        break;
    case CVL_MODEL_STEP_11:
    default:
        Audio_TriggerIndexedEntry(&sLocalStepAudioEntry, 0);
        next_state = 0xD;
        break;
    }

    CvlModelGamma_TransitionState(node, next_state, &gStaticData_0104);
    return 0;
}

void GfxModel_Leaf_0045(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0096);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Leaf_0046(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0097);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Math_0047(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelJointNode *branch = node->figure_node->first_child->first_child->next_sibling;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0096);
    CvlModelGamma_TriggerJointEffect(branch->first_child, actor->scale_val, &gStaticData_0664, 2.0f);
    CvlModelGamma_TriggerJointEffect(branch->next_sibling->first_child, actor->scale_val, &gStaticData_0665, 2.0f);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Leaf_0048(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0098);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Leaf_0049(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0099);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Step_0050(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0100);
    GfxRender_Leaf_0045(node, NULL);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Leaf_0051(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0100);
    UiSprite_Step_0185(node->actor_data, 8, 0);
    CvlModelGamma_TransitionState(node, 0xE, &gStaticData_0104);
}

void GfxModel_Math_0052(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelActorData *actor = node->actor_data;
    CvlModelJointNode *child_root = node->figure_node->first_child->first_child;
    CvlModelJointNode *branch = child_root->next_sibling;
    void *dir_raw = &gWorkMem_0150;
    Vec3f *move_dir = dir_raw;

    CvlModelGamma_SetAnimFromTable(node, &gStaticData_0100);
    CvlModelGamma_TriggerJointEffect(branch->first_child, actor->scale_val, &gStaticData_0666, 2.0f);
    CvlModelGamma_TriggerJointEffect(branch->next_sibling->first_child, actor->scale_val, &gStaticData_0667, 2.0f);

    move_dir->x = actor->target_pos.x - child_root->pos_A8.x;
    move_dir->y = actor->target_pos.y - child_root->pos_A8.y;
    move_dir->z = actor->target_pos.z - child_root->pos_A8.z;
    CoreObj_Math_0100(&gWorkMem_0150, 1.0f);
    CoreObj_Leaf_0039(&node->state_slots[0], &node->state_depth);
    CvlModelGamma_AdvanceAndDispatch(node, &gStaticData_0104);
}

void GfxModel_Math_0053(void *node_raw) {
    CvlModelCtrlNode *node = node_raw;
    CvlModelJointNode *fig = node->figure_node;
    CvlModelActorData *actor = node->actor_data;
    CvlModelGameState *gs = CvlModelGamma_GetGameState();
    void *dir_raw = &gWorkMem_0150;
    Vec3f *move_dir = dir_raw;
    void *timer_thresh_raw = &gStaticData_0668;
    f32 *timer_thresh = timer_thresh_raw;
    void *wm_0146_raw = &gWorkMem_0146;
    u32 *wm_0146 = wm_0146_raw;
    void *wm_0148_raw = &gWorkMem_0148;
    u16 *wm_0148 = wm_0148_raw;
    f64 step;

    if (*wm_0146 != 0) {
        (*wm_0146)--;
        if (*wm_0146 == 0) {
            Archive_Leaf_0011(-0x8000, *wm_0148, 0, 0, 0);
        }
    } else if (Archive_Leaf_0012() == 0) {
        CvlModelGamma_TransitionState(node, 0xF, &gStaticData_0104);
        return;
    }

    GfxModel_Math_0008(&actor->anim_flags, fig, &gStaticData_0056, actor->anim_id, gs->frame_scale);
    GfxModel_Step_0023(node);

    step = 3.0 / (f64)gs->frame_scale;
    actor->pos.x = (f32)((f64)actor->pos.x + ((f64)move_dir->x * step));
    actor->pos.y = (f32)((f64)actor->pos.y + ((f64)move_dir->y * step));
    actor->pos.z = (f32)((f64)actor->pos.z + ((f64)move_dir->z * step));
    fig->pos_50.x = actor->pos.x;
    fig->pos_50.y = actor->pos.y;
    fig->pos_50.z = actor->pos.z;

    if ((u32)(gs->frame_scale * (*timer_thresh)) == (u32)node->state_slots[node->state_depth].timer) {
        CvlModelGamma_TriggerJointEffect(fig->first_child->first_child, actor->scale_val, &gStaticData_0669, 2.5f);
    }
}
