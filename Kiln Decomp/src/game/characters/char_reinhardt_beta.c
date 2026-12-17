/* Reinhardt whip tracking, ribbon trails, and sub-weapon projectile launch handlers. */
#include "game_api.h"
#include "characters/char_reinhardt_beta.h"

static s16 sReinhardtTimerA = 0;
static s16 sReinhardtAnimFrameA = 0;
static f32 sReinhardtBlendWeightA = 0.0f;
static s16 *sReinhardtFlagPtrA = NULL;
static s16 *sReinhardtFlagPtrB = NULL;
static s32 sReinhardtTrackConfigA = 0;

static s16 sReinhardtTimerB = 0;
static s16 sReinhardtAnimFrameB = 0;
static f32 sReinhardtBlendWeightB = 0.0f;
static s32 sReinhardtTargetLock = 0;

static s16 sReinhardtSoundIds[6] = {
    0x03F5, 0x03F7, 0x040A, 0x03F5, 0x0323, 0x0000,
};

static s32 sReinhardtTrackConfigB = 0;

static const s16 sReinhardtComboTiming[2][4][3] = {
    {
        { 6, 8, 10 },
        { 6, -1, -1 },
        { 6, 8, -1 },
        { 6, 8, -1 },
    },
    {
        { 4, 6, 8 },
        { 4, -1, -1 },
        { 4, 6, -1 },
        { 4, 6, -1 },
    },
};

static s32 sReinhardtHitWindowCount = 0;

static const s16 sReinhardtChildObjIds[5] = {
    0x0000, 0x00A3, 0x00A4, 0x00A5, 0x00A6,
};

static const f32 sReinhardtShotSpeed[5] = {
    200.0f, 200.0f, 200.0f, 200.0f, 250.0f,
};

static const f32 sReinhardtDamageScale[2][3] = {
    { 1.0f, 1.25f, 1.5f },
    { 2.0f, 2.5f, 3.0f },
};

static const Vec3f sReinhardtHandOffset = { 0.0f, -1.0f, 0.0f };

/* Dispatch helper for the primary whip aim/blend state table (states 2..4 in this shard). */
static void CharReinhardt_DispatchPrimaryState(u8 state_id, void *node) {
    switch (state_id) {
        case REINHARDT_AIM_PRIMARY_BLEND:
            CharReinhardt_Math_0036(node);
            break;
        case REINHARDT_AIM_PRIMARY_HOLD:
            CharReinhardt_Math_0037(node);
            break;
        case REINHARDT_AIM_PRIMARY_RETURN:
            CharReinhardt_Math_0038(node);
            break;
        default:
            /* States 0..1 reside in the preceding character shard. */
            break;
    }
}

/* Dispatch helper for the secondary whip/sub-weapon aim state table (states 0..4). */
static void CharReinhardt_DispatchSecondaryState(u8 state_id, void *node) {
    switch (state_id) {
        case REINHARDT_AIM_SECONDARY_ENTER:
            CharReinhardt_Leaf_0043(node);
            break;
        case REINHARDT_AIM_SECONDARY_START:
            CharReinhardt_Step_0044(node);
            break;
        case REINHARDT_AIM_SECONDARY_BLEND:
            CharReinhardt_Math_0045(node);
            break;
        case REINHARDT_AIM_SECONDARY_HOLD:
            CharReinhardt_Math_0046(node);
            break;
        case REINHARDT_AIM_SECONDARY_RETURN:
            CharReinhardt_Math_0047(node);
            break;
        default:
            break;
    }
}

/* Dispatch helper for the attack-spawn state table (state 0 in this shard). */
static void CharReinhardt_DispatchAttackState(u8 state_id, void *node) {
    switch (state_id) {
        case REINHARDT_ATTACK_LAUNCH:
            CharReinhardt_Math_0053(node);
            break;
        default:
            /* States 1..3 reside in the following character shard. */
            break;
    }
}

/* Clear and hide a ribbon trail slot when an attack phase ends or restarts. */
static void CharReinhardt_ResetRibbonSlot(ReinhardtRibbonCtrl *slot) {
    if (slot == NULL) {
        return;
    }
    slot->flags_68 &= 0xF0EC;
    slot->mode_64 = 0;
    slot->mode_65 = 0;
    slot->flags_68 |= 0x0080;
    slot->flags_68 &= 0x7FFF;
    slot->alpha_63 = 0;
    slot->flags_68 &= 0xFFBF;
}

/* Initialize trail mode timers on a ribbon slot when frame 2 begins. */
static void CharReinhardt_InitRibbonTrail(ReinhardtRibbonCtrl *slot) {
    if (slot == NULL) {
        return;
    }
    if (!(slot->flags_68 & 0x0100)) {
        slot->mode_64 = 2;
        slot->param_66 = 0x19;
        slot->flags_68 &= 0xFF7F;
        slot->flags_68 |= 0x0010;
    }
    if (!(slot->flags_68 & 0x0200)) {
        slot->mode_65 = 2;
        slot->param_67 = 0x0A;
        slot->flags_68 &= 0xFF7F;
        slot->flags_68 |= 0x0018;
    }
}

/* Resolve the active target bone node from the character rig hierarchy. */
static ReinhardtRigNode *CharReinhardt_GetHandBone(ReinhardtRigNode *root, s32 use_primary_branch) {
    ReinhardtRigNode *branch = root->first_child->first_child->first_child->next_sibling;
    if (use_primary_branch == 0) {
        branch = branch->next_sibling;
    }
    return branch->first_child->first_child;
}

/* Compute and apply yaw blend toward an active lock-on target buffer. */
static void CharReinhardt_BlendYawToTarget(void *target_buf, f32 blend) {
    Vec3f *target_pos = TransformNode_ResolveBuffer(target_buf);
    ReinhardtRigNode *rig_root = NULL;
    f32 dx;
    f32 dz;
    s16 cur_yaw;
    s16 delta_yaw;

    memcpy(&rig_root, &gWorkMem_0460, sizeof(rig_root));
    dx = target_pos->x - rig_root->pos.x;
    dz = target_pos->z - rig_root->pos.z;
    cur_yaw = rig_root->rot.y;
    delta_yaw = (s16)(CoreObj_Math_0111(-dz, dx) - cur_yaw);
    rig_root->rot.y = (s16)((f32)cur_yaw + ((f32)delta_yaw * blend));
}

/* Update upper-body look-at IK offset toward an active target buffer. */
static void CharReinhardt_UpdateAimOffset(void *target_buf, void *track_cfg, s16 frame, f32 weight) {
    Vec3f *target_pos = TransformNode_ResolveBuffer(target_buf);
    const u32 *target_word0 = target_buf;

    if ((*target_word0 >> 29) != 0) {
        ReinhardtRigNode *rig_root = NULL;
        void *raw_state_rig = gGameState.state_field_2960;
        ReinhardtRigNode *state_rig = raw_state_rig;
        void *gfx_handle = NULL;
        Vec3f offset;

        memcpy(&rig_root, &gWorkMem_0460, sizeof(rig_root));
        offset.x = target_pos->x - rig_root->pos.x;
        offset.y = target_pos->y - rig_root->pos.y;
        offset.z = target_pos->z - rig_root->pos.z;
        GfxModel_Math_0019(&offset, &offset, 0, 0x471C, -0x471C, track_cfg, frame);
        offset.x += state_rig->pos.x;
        offset.y += state_rig->pos.y;
        offset.z += state_rig->pos.z;
        memcpy(&gfx_handle, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
        GfxModel_Math_0021(gfx_handle, &offset, weight, &gGameState);
    }
}

s32 CharReinhardt_Math_0036(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;
    void *target_buf = &gWorkMem_0162;
    const u32 *target_word0 = target_buf;
    f32 blend;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0039(node);
    sReinhardtTimerA += 1;
    blend = (f32)((f64)sReinhardtTimerA / 5.0);
    if ((f64)blend > 1.0) {
        blend = 1.0f;
    }
    if ((f64)blend == 1.0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    if ((work_state->flags_0E & 0x0100) && ((*target_word0 >> 29) != 0) && !(work_state->flags_0C & 0x0400)) {
        CharReinhardt_BlendYawToTarget(target_buf, blend);
    }
    sReinhardtBlendWeightA = blend;
    CharReinhardt_Math_0040(node);
    return 0;
}

void *CharReinhardt_Math_0037(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0039(node);
    if (!(work_state->flags_0C & 4)) {
        s32 slot_idx;

        sReinhardtTimerA = 5;
        work_state->flags_184 &= 0xBFFFFFFFU;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot_idx = obj->state_depth * 2;
        obj->state_stack[slot_idx] += 1;
        CharReinhardt_DispatchPrimaryState(obj->state_stack[slot_idx + 1], node);
        return NULL;
    }
    sReinhardtBlendWeightA = 1.0f;
    CharReinhardt_Math_0040(node);
    return NULL;
}

void *CharReinhardt_Math_0038(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;
    s32 slot_idx;
    f32 blend;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0039(node);
    if (work_state->flags_0C & 4) {
        slot_idx = obj->state_depth * 2;
        sReinhardtTimerA = (s16)((sReinhardtTimerA - (s32)obj->state_stack[slot_idx]) + 1);
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
        slot_idx = obj->state_depth * 2;
        obj->state_stack[slot_idx] += 1;
        CharReinhardt_DispatchPrimaryState(obj->state_stack[slot_idx + 1], node);
        return NULL;
    }
    slot_idx = obj->state_depth * 2;
    blend = (f32)(sReinhardtTimerA - (s32)obj->state_stack[slot_idx]) / (f32)sReinhardtTimerA;
    if ((f64)blend < 0.0) {
        blend = 0.0f;
    }
    if ((f64)blend == 0.0) {
        ReinhardtRibbonCtrl *primary = obj->ribbon;
        s16 *flag_ptr;

        sReinhardtTimerA = 0;
        CharReinhardt_ResetRibbonSlot(primary);
        if (primary != NULL) {
            CharReinhardt_ResetRibbonSlot(primary->linked);
        }
        flag_ptr = (work_state->flags_0E & 0x0400) ? sReinhardtFlagPtrA : sReinhardtFlagPtrB;
        if (flag_ptr != NULL) {
            *flag_ptr &= 0xFAFF;
        }
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
    sReinhardtBlendWeightA = blend;
    CharReinhardt_Math_0040(node);
    return NULL;
}

void CharReinhardt_Step_0039(void *node) {
    ReinhardtWorkState *work_state = NULL;

    (void)node;
    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    if ((sReinhardtAnimFrameA < 7) && (work_state->flags_184 & 0x40000000U)) {
        CoreObj_Leaf_0011(work_state->buf_1A4, &gWorkMem_0162, 0x24);
    }
}

s32 CharReinhardt_Math_0040(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;
    ReinhardtRigNode *rig_root = NULL;
    ReinhardtRigNode *bone;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_UpdateAimOffset(&gWorkMem_0162, &sReinhardtTrackConfigA, sReinhardtAnimFrameA, sReinhardtBlendWeightA);
    memcpy(&rig_root, &gWorkMem_0460, sizeof(rig_root));
    bone = CharReinhardt_GetHandBone(rig_root, (s32)(work_state->flags_0E & 0x0400));
    CoreMath_Step_0098(bone);

    if (sReinhardtAnimFrameA == 2) {
        ReinhardtRibbonCtrl *slot = (work_state->flags_0E & 0x0400)
            ? obj->ribbon
            : ((obj->ribbon != NULL) ? obj->ribbon->linked : NULL);
        CharReinhardt_ResetRibbonSlot(slot);
        CharReinhardt_InitRibbonTrail(slot);
    }
    if (sReinhardtAnimFrameA == 9) {
        if (obj->ribbon != NULL) {
            obj->ribbon->flags_68 |= 0x8000;
            if (obj->ribbon->linked != NULL) {
                obj->ribbon->linked->flags_68 |= 0x8000;
            }
        }
    }
    CharReinhardt_Leaf_0041(node);
    return 0;
}

s32 CharReinhardt_Leaf_0041(void *node) {
    ReinhardtWorkState *work_state = NULL;
    s16 *flag_ptr;

    (void)node;
    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    if (sReinhardtAnimFrameA == 2) {
        flag_ptr = (work_state->flags_0E & 0x0400) ? sReinhardtFlagPtrA : sReinhardtFlagPtrB;
        if (flag_ptr != NULL) {
            *flag_ptr |= 0x0500;
        }
    }
    if (sReinhardtAnimFrameA == 10) {
        flag_ptr = (work_state->flags_0E & 0x0400) ? sReinhardtFlagPtrA : sReinhardtFlagPtrB;
        if (flag_ptr != NULL) {
            *flag_ptr &= 0xFAFF;
        }
    }
    sReinhardtAnimFrameA += 1;
    return 0;
}

s32 CharReinhardt_Leaf_0042(void *node) {
    ReinhardtAttackObj *obj = node;
    s32 slot_idx;

    if (obj->flags & 0x1000) {
        ReinhardtPlayerState *player = NULL;

        memcpy(&player, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
        if (player->flags_2C8 < 0) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sReinhardtTargetLock == 0) {
                sReinhardtTargetLock = gGameState.state_field_2BC8;
                sReinhardtTimerB = 0;
                CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
            }
            return 0;
        }
        if (sReinhardtTargetLock != 0) {
            sReinhardtTargetLock = 0;
        }
    }
    obj->state_depth += 1;
    slot_idx = obj->state_depth * 2;
    obj->state_stack[slot_idx] += 1;
    CharReinhardt_DispatchSecondaryState(obj->state_stack[slot_idx + 1], node);
    obj->state_depth -= 1;
    return 0;
}

void *CharReinhardt_Leaf_0043(void *node) {
    ReinhardtAttackObj *obj = node;
    s32 slot_idx;

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    slot_idx = obj->state_depth * 2;
    obj->state_stack[slot_idx] += 1;
    CharReinhardt_DispatchSecondaryState(obj->state_stack[slot_idx + 1], node);
    return NULL;
}

void *CharReinhardt_Step_0044(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    if (work_state->flags_0C & 2) {
        s32 slot_idx;

        sReinhardtAnimFrameB = 0;
        work_state->flags_134 |= 0x20000000U;
        CoreObj_Leaf_0011(work_state->buf_154, &gWorkMem_0164, 0x24);
        Audio_TriggerIndexedEntry(sReinhardtSoundIds, 0);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot_idx = obj->state_depth * 2;
        obj->state_stack[slot_idx] += 1;
        CharReinhardt_DispatchSecondaryState(obj->state_stack[slot_idx + 1], node);
    }
    return NULL;
}

void CharReinhardt_Math_0045(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;
    void *target_buf = &gWorkMem_0164;
    const u32 *target_word0 = target_buf;
    f32 blend;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0048(0);
    sReinhardtTimerB += 1;
    blend = (f32)((f64)sReinhardtTimerB / 5.0);
    if ((f64)blend > 1.0) {
        blend = 1.0f;
    }
    if ((f64)blend == 1.0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    if (((*target_word0 >> 29) != 0) && !(work_state->flags_0C & 0x40)) {
        CharReinhardt_BlendYawToTarget(target_buf, blend);
    }
    sReinhardtBlendWeightB = blend;
    CharReinhardt_Math_0049(node);
}

void *CharReinhardt_Math_0046(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0048(0);
    if (!(work_state->flags_0C & 2)) {
        s32 slot_idx;

        sReinhardtTimerB = 5;
        work_state->flags_134 &= 0xDFFFFFFFU;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot_idx = obj->state_depth * 2;
        obj->state_stack[slot_idx] += 1;
        CharReinhardt_DispatchSecondaryState(obj->state_stack[slot_idx + 1], node);
        return NULL;
    }
    sReinhardtBlendWeightB = 1.0f;
    CharReinhardt_Math_0049(node);
    return NULL;
}

void *CharReinhardt_Math_0047(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtWorkState *work_state = NULL;
    s32 slot_idx;
    f32 blend;

    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    CharReinhardt_Step_0048(0);
    if (work_state->flags_0C & 2) {
        slot_idx = obj->state_depth * 2;
        sReinhardtTimerB = (s16)((sReinhardtTimerB - (s32)obj->state_stack[slot_idx]) + 1);
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
        slot_idx = obj->state_depth * 2;
        obj->state_stack[slot_idx] += 1;
        CharReinhardt_DispatchSecondaryState(obj->state_stack[slot_idx + 1], node);
        return NULL;
    }
    slot_idx = obj->state_depth * 2;
    blend = (f32)(sReinhardtTimerB - (s32)obj->state_stack[slot_idx]) / (f32)sReinhardtTimerB;
    if ((f64)blend < 0.0) {
        blend = 0.0f;
    }
    if ((f64)blend == 0.0) {
        sReinhardtTimerB = 0;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
    sReinhardtBlendWeightB = blend;
    CharReinhardt_Math_0049(node);
    return NULL;
}

void CharReinhardt_Step_0048(s32 unused) {
    ReinhardtWorkState *work_state = NULL;

    (void)unused;
    memcpy(&work_state, &gWorkMem_0462, sizeof(work_state));
    if ((sReinhardtAnimFrameB < 7) && (work_state->flags_134 & 0x20000000U)) {
        CoreObj_Leaf_0011(work_state->buf_154, &gWorkMem_0164, 0x24);
    }
}

void CharReinhardt_Math_0049(void *node) {
    CharReinhardt_UpdateAimOffset(&gWorkMem_0164, &sReinhardtTrackConfigB, sReinhardtAnimFrameB, sReinhardtBlendWeightB);
    CharReinhardt_Step_0050(node);
}

void CharReinhardt_Step_0050(void *node) {
    s16 frame = sReinhardtAnimFrameB;
    void *raw_input = &gWorkMem_0110;
    const ReinhardtInputState *input = raw_input;
    void *raw_mp = &gStaticData_0163;
    const ReinhardtMpCostRow *mp_cost_tbl = raw_mp;
    s32 slot;

    if (frame == 0) {
        sReinhardtHitWindowCount = 1;
    } else if ((input->active != 0) && (input->buttons & 4)) {
        sReinhardtHitWindowCount += 1;
    }

    for (slot = 0; slot < 3; slot++) {
        void *gfx_handle = NULL;
        void *slot_arg = NULL;

        if (frame != sReinhardtComboTiming[gGameState.state_field_0084][gGameState.state_field_287E - 1][slot]) {
            continue;
        }
        if (sReinhardtHitWindowCount == 0) {
            continue;
        }
        sReinhardtHitWindowCount -= 1;
        if ((slot != 0) && (gGameState.state_field_287E == 3) && (gGameState.state_field_2B66 != 2)) {
            continue;
        }
        if (gGameState.state_field_2876 == 4) {
            continue;
        }
        memcpy(&gfx_handle, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
        if (GfxRender_Math_0007(gfx_handle) == 0) {
            continue;
        }
        if ((slot != 0) && (UiMenu_Leaf_0058(2, mp_cost_tbl[gGameState.state_field_2B58][gGameState.state_field_287E - 1]) < 0)) {
            continue;
        }
        memcpy(&slot_arg, &slot, sizeof(slot));
        CharReinhardt_Step_0051(node, slot_arg);
    }

    sReinhardtAnimFrameB += 1;
}

void CharReinhardt_Step_0051(void *node, void *slot_arg) {
    s16 obj_idx = 0;
    ReinhardtAttackObj *child;

    memcpy(&obj_idx, &gWorkMem_0439, sizeof(obj_idx));
    child = CoreObj_Step_0054(node, sReinhardtChildObjIds[obj_idx]);
    if (child != NULL) {
        s32 slot_val = 0;
        memcpy(&slot_val, &slot_arg, sizeof(slot_val));
        child->slot_index = slot_val;
    }
}

void *CharReinhardt_Leaf_0052(void *node) {
    ReinhardtAttackObj *obj = node;
    s32 slot_idx;

    obj->state_depth += 1;
    slot_idx = obj->state_depth * 2;
    obj->state_stack[slot_idx] += 1;
    CharReinhardt_DispatchAttackState(obj->state_stack[slot_idx + 1], node);
    obj->state_depth -= 1;
    return NULL;
}

void CharReinhardt_Math_0053(void *node) {
    ReinhardtAttackObj *obj = node;
    ReinhardtSubWeaponData *sub_data;
    ReinhardtSubWeaponHeader *sub_hdr;
    ReinhardtProjWork *work;
    ReinhardtPlayerState *player = NULL;
    void *raw_state_rig;
    ReinhardtRigNode *state_rig;
    ReinhardtRigNode *hand_bone;
    ReinhardtAttackObj *slot_obj;
    ReinhardtRigNode *whip_rig;
    s32 is_powered_up;
    f32 range_limit;
    f32 gs_dt = 0.0f;
    f32 base_speed;
    f32 horiz_dist;
    f32 speed;
    s16 travel_frames;
    s16 yaw;
    s32 is_sub4;
    s32 damage;
    Vec3f dir;
    Vec3f norm_dir;

    if (CoreObj_Step_0067(node, 0, 0xB8, 0) == NULL) {
        obj->callback(node);
        return;
    }

    sub_data = obj->sub_data;
    raw_state_rig = sub_data;
    sub_hdr = raw_state_rig;
    sub_hdr->state_0E = 4;
    sub_hdr->slot_0C = (s16)obj->slot_index;

    memcpy(&player, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    is_powered_up = (player->flags_0E & 0x4000) ? 1 : 0;

    raw_state_rig = gGameState.state_field_2960;
    state_rig = raw_state_rig;
    hand_bone = CharReinhardt_GetHandBone(state_rig, is_powered_up);
    CoreMath_Step_0098(hand_bone);

    work = &sub_data->work;
    work->pos.x = sReinhardtHandOffset.x + hand_bone->world_pos.x;
    work->pos.y = sReinhardtHandOffset.y + hand_bone->world_pos.y;
    work->pos.z = sReinhardtHandOffset.z + hand_bone->world_pos.z;
    work->pos_48 = work->pos;
    work->pos_74 = work->pos;
    work->pos_80 = work->pos;
    work->pos_8C = work->pos;
    work->charge_level = gGameState.state_field_2B62;

    range_limit = (f32)(sReinhardtShotSpeed[gGameState.state_field_2876] * 0.4);
    CoreObj_Leaf_0011(&gWorkMem_0160, &work->target_ref_word0, 0x24);

    if ((work->target_ref_word0 >> 29) != 0) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(&work->target_ref_word0);
        dir.x = target_pos->x - work->pos.x;
        dir.y = target_pos->y - work->pos.y;
        dir.z = target_pos->z - work->pos.z;
        if (range_limit < __osSdkHelper_118((dir.z * dir.z) + (dir.x * dir.x))) {
            CoreObj_Math_0100(&dir, range_limit);
        }
    } else {
        dir.x = ((f32)coss(state_rig->rot.y) / 32767.0f) * range_limit;
        dir.y = (f32)(player->height_274 * 0.5);
        dir.z = -((f32)sins(state_rig->rot.y) / 32767.0f) * range_limit;
        dir.x = (dir.x + state_rig->pos.x) - work->pos.x;
        dir.y = (dir.y + state_rig->pos.y) - work->pos.y;
        dir.z = (dir.z + state_rig->pos.z) - work->pos.z;
    }

    memcpy(&gs_dt, &gGameState.state_field_0008, sizeof(gs_dt));
    base_speed = (f32)(sReinhardtShotSpeed[gGameState.state_field_2876] * (1.0 / (f64)gs_dt));
    horiz_dist = __osSdkHelper_118((dir.z * dir.z) + (dir.x * dir.x));
    speed = base_speed;
    if (horiz_dist != 0.0f) {
        f32 inv_dist = (f32)(1.0 / (f64)horiz_dist);
        f32 forward_proj = (player->vel_2C * (dir.x * inv_dist)) + ((dir.z * inv_dist) * player->vel_34);
        if ((f64)forward_proj > 0.0) {
            speed += forward_proj;
        }
    }

    travel_frames = (s16)(horiz_dist / speed);
    work->timer_38 = travel_frames;
    work->timer_3A = travel_frames;
    norm_dir = dir;
    CoreObj_Math_0100(&norm_dir, 1.0f);
    work->vel.x = (f32)((f64)(norm_dir.x * speed) + ((0.5 * (f64)(-work->accel.x)) * (f64)work->timer_38));
    work->vel.y = (f32)((f64)(norm_dir.y * speed) + ((0.5 * (f64)(-work->accel.y)) * (f64)work->timer_38));
    work->vel.z = (f32)((f64)(norm_dir.z * speed) + ((0.5 * (f64)(-work->accel.z)) * (f64)work->timer_38));

    yaw = CoreObj_Math_0111(-work->vel.z, work->vel.x);
    CharReinhardt_Leaf_0085(&work->pos_48, yaw, is_powered_up, (s16)(work->charge_level + 1));

    slot_obj = player->whip_slots[player->active_slot].obj;
    if ((CharReinhardt_Leaf_0081(slot_obj, &work->pos_48, (s16)is_powered_up, 0, (s16)(work->charge_level + 1), 0.5f) == NULL)
        || (CharReinhardt_Leaf_0084(slot_obj, 0x02000000) == 0)) {
        obj->callback(node);
        return;
    }

    slot_obj = player->whip_slots[player->active_slot].obj;
    obj->active_whip = slot_obj;
    CharReinhardt_Leaf_0082(slot_obj, 0x01000000);

    is_sub4 = (gGameState.state_field_2876 == 4) ? 1 : 0;
    damage = (s32)(sReinhardtDamageScale[is_sub4][work->charge_level] * 1300.0f);
    if (gGameState.state_field_2876 == 4) {
        damage = (s32)((f64)damage * 1.5);
    }

    slot_obj = player->whip_slots[player->active_slot].obj;
    if (slot_obj->sub_data != NULL) {
        slot_obj->sub_data->work.charge_level = (s16)damage;
    }

    whip_rig = slot_obj->whip_rig;
    obj->whip_rig = whip_rig;
    whip_rig->pos = work->pos;

    CoreMath_Math_0001(whip_rig, 0, work->vel.x, work->vel.y, work->vel.z);

    player->active_slot += 1;
    if (player->active_slot == 1) {
        player->active_slot = 0;
    }
    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}
