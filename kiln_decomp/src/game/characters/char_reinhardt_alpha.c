/* Reinhardt whip action dispatchers, input evaluation, and combat VFX helpers. */

#include "game_api.h"
#include "characters/char_reinhardt_alpha.h"

static s16 sAlphaStepCounter = 0;
static s16 sAlphaEffectPhase = 0;
static f32 sAlphaBlendRatio = 0.0f;
static CvlReinhardtVfx *sAlphaPrimaryVfx = NULL;
static CvlReinhardtVfx *sAlphaSecondaryVfx = NULL;
static s32 sAlphaActiveTrigger = 0;
static u16 sAlphaSoundSeq[6] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U
};
static const f32 sAlphaDurationScales[2] = { 1.0f, 2.0f };
static u16 sAlphaModelAngles[4] = { 0U, 0U, 0U, 0U };

static s16 sBetaEffectPhase = 0;
static s16 sBetaStepCounter = 0;
static CvlReinhardtVfx *sBetaPrimaryVfx = NULL;
static CvlReinhardtVfx *sBetaSecondaryVfx = NULL;
static s32 sBetaCounterA = 0;
static s32 sBetaCounterB = 0;
static s32 sBetaActiveTrigger = 0;
static u16 sBetaSoundSeq[6] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U
};
static const f32 sBetaDurationScales[2] = { 1.0f, 2.0f };

static s32 CharReinhardt_EncodeTargetHandle(void *target) {
    s32 bits = 0;

    memcpy(&bits, &target, sizeof(bits) < sizeof(target) ? sizeof(bits) : sizeof(target));
    return bits;
}

static void *CharReinhardt_DecodeWordHandle(const s32 *word_addr) {
    void *handle = NULL;

    memcpy(&handle, word_addr,
           sizeof(handle) < sizeof(*word_addr) ? sizeof(handle) : sizeof(*word_addr));
    return handle;
}

static void CharReinhardt_DispatchMainState(CvlReinhardtNode *node, u8 state) {
    switch (state) {
    case CHAR_REINHARDT_MAIN_0:
        CharReinhardt_Leaf_0014(node);
        break;
    case CHAR_REINHARDT_MAIN_1:
        CharReinhardt_Math_0015(node);
        break;
    case CHAR_REINHARDT_MAIN_2:
        CharReinhardt_Leaf_0016(node);
        break;
    case CHAR_REINHARDT_MAIN_3:
        CharReinhardt_Math_0017(node);
        break;
    case CHAR_REINHARDT_MAIN_4:
        CharReinhardt_Leaf_0018(node);
        break;
    case CHAR_REINHARDT_MAIN_5:
        CharReinhardt_Math_0019(node);
        break;
    case CHAR_REINHARDT_MAIN_6:
        CharReinhardt_Leaf_0020(node);
        break;
    case CHAR_REINHARDT_MAIN_7:
        CharReinhardt_Step_0023(node);
        break;
    case CHAR_REINHARDT_MAIN_8:
        CharReinhardt_Leaf_0033(node);
        break;
    case CHAR_REINHARDT_MAIN_9:
        CharReinhardt_Leaf_0042(node);
        break;
    case CHAR_REINHARDT_MAIN_10:
        CharReinhardt_Leaf_0052(node);
        break;
    default:
        break;
    }
}

static void CharReinhardt_DispatchAltState(CvlReinhardtNode *node, u8 state) {
    switch (state) {
    case CHAR_REINHARDT_ALT_0:
        CharReinhardt_Step_0023(node);
        break;
    case CHAR_REINHARDT_ALT_1:
        CharReinhardt_Leaf_0033(node);
        break;
    case CHAR_REINHARDT_ALT_2:
        CharReinhardt_Leaf_0042(node);
        break;
    case CHAR_REINHARDT_ALT_3:
        CharReinhardt_Leaf_0052(node);
        break;
    default:
        break;
    }
}

static void CharReinhardt_DispatchAlphaSub(CvlReinhardtNode *node, u8 state) {
    switch (state) {
    case CHAR_REINHARDT_ALPHA_SUB_0:
        CharReinhardt_Math_0024(node);
        break;
    case CHAR_REINHARDT_ALPHA_SUB_1:
        CharReinhardt_Leaf_0025(node);
        break;
    case CHAR_REINHARDT_ALPHA_SUB_2:
        CharReinhardt_Math_0026(node);
        break;
    case CHAR_REINHARDT_ALPHA_SUB_3:
        CharReinhardt_Math_0027(node);
        break;
    case CHAR_REINHARDT_ALPHA_SUB_4:
        CharReinhardt_Math_0028(node);
        break;
    case CHAR_REINHARDT_ALPHA_SUB_5:
        CharReinhardt_Math_0029(node);
        break;
    default:
        break;
    }
}

static void CharReinhardt_DispatchBetaSub(CvlReinhardtNode *node, u8 state) {
    switch (state) {
    case CHAR_REINHARDT_BETA_SUB_0:
        CharReinhardt_Leaf_0034(node);
        break;
    case CHAR_REINHARDT_BETA_SUB_1:
        CharReinhardt_Math_0035(node);
        break;
    case CHAR_REINHARDT_BETA_SUB_2:
        CharReinhardt_Math_0036(node);
        break;
    case CHAR_REINHARDT_BETA_SUB_3:
        CharReinhardt_Math_0037(node);
        break;
    case CHAR_REINHARDT_BETA_SUB_4:
        CharReinhardt_Math_0038(node);
        break;
    default:
        break;
    }
}

static void CharReinhardt_ResetTrail(CvlReinhardtTrailNode *trail) {
    if (trail != NULL) {
        trail->flags = (trail->flags & 0xF0ECU) | 0x80U;
        trail->step_a = 0;
        trail->step_b = 0;
        trail->flags &= 0x7FFFU;
        trail->timer = 0;
        trail->flags &= 0xFFBFU;
    }
}

static CvlReinhardtVfx *CharReinhardt_SpawnWhipVfx(
    CvlReinhardtNode *node, CvlReinhardtBone *vfx_target, CvlReinhardtBone *attach_bone,
    s16 duration, u16 attr_bit, f32 radius_inner, f32 radius_outer,
    s16 param_a, s16 param_b, s16 param_d, s32 color_a, s32 color_b) {
    CvlReinhardtVfx *vfx = GfxVfx_Step_0012(vfx_target, 2, 0x500);
    u16 attr;

    if (vfx == NULL) {
        node->callback(node);
        return NULL;
    }

    attr = vfx->attr_flags & 0xF9FFU;
    vfx->attr_flags = attr;
    attr &= 0x8FFFU;
    vfx->flags &= (s16)0xFAFFU;
    vfx->state = 1;
    vfx->duration = duration;
    vfx->attr_flags = attr | attr_bit;
    vfx->radius_inner = radius_inner;
    vfx->radius_outer = radius_outer;

    GfxVfx_Step_0221(param_a, param_b, 0, param_d, 0, 0, color_a, color_b, 1, node,
                     CharReinhardt_EncodeTargetHandle(attach_bone->attach_point));

    if (node->trail != NULL) {
        CharReinhardt_ResetTrail(node->trail);
        node->trail->mode = 5;
    }
    return vfx;
}

void * CharReinhardt_Math_0019(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtControl *ctrl = node->control;
    void *work_param = node->work_param;
    void *raw_input = &gWorkMem_0110;
    const CvlReinhardtInputState *input = raw_input;
    void *raw_data = &gStaticData_0056;
    s32 scale_bits = 0;
    s32 anim_mode = 0x20;
    u8 header_flags;
    u8 *slot;

    ctrl->anim_flags = (ctrl->anim_flags & ~0x700U) | 0x400U;
    ctrl->ctrl_flags = (ctrl->ctrl_flags & 0xFFF1U) | 2U;

    if (ctrl->anim_slots[0].header_flags & 2U) {
        ctrl->anim_slots[ctrl->anim_slots[0].header_flags & 1U].frame_data = 0;
    }

    if (input->active != 0 && (input->held & 0x2000U)) {
        anim_mode = 0x21;
    }
    memcpy(&scale_bits, &gWorkMem_0394, sizeof(scale_bits));
    GfxModel_Step_0003(&ctrl->anim_slots[0], work_param, raw_data, anim_mode, scale_bits);

    header_flags = ctrl->anim_slots[0].header_flags & 0xFDU;
    ctrl->anim_slots[0].header_flags = header_flags;
    if (ctrl->anim_slots[header_flags & 1U].state_flags & 0x10U) {
        ctrl->prev_ctrl_flags |= 0x40U;
    } else {
        ctrl->prev_ctrl_flags &= 0xFFBFU;
    }

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchMainState(node, slot[1]);
    return NULL;
}

s32 CharReinhardt_Leaf_0020(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtControl *ctrl = node->control;
    s16 action_id;

    GfxModel_Step_0023(node);
    action_id = ctrl->action_id;
    if (action_id == 0xF1) {
        ctrl->ctrl_flags &= 0xFF7FU;
        action_id = ctrl->action_id;
    }
    if (action_id == -1) {
        ctrl->sub_flags |= 0x20000000U;
    }
    GfxModel_Math_0033(node);
    if (ctrl->sub_flags & 0x20000000U) {
        ctrl->ctrl_flags &= 0xFFFDU;
    }
    return 0;
}

u16 CharReinhardt_Step_0021(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtControl *ctrl = node->control;
    void *raw_input = &gWorkMem_0110;
    const CvlReinhardtInputState *input = raw_input;
    u16 result = 0;
    u16 cflags;
    u8 main_state;

    if (ctrl->ctrl_flags & 0x8880U) {
        return 0;
    }

    cflags = ctrl->ctrl_flags & (u16)~0x3330U;
    ctrl->ctrl_flags = cflags;

    if (input->active != 0 && (input->pressed & 0x4000U)) {
        ctrl->ctrl_flags |= 0x2000U;
    } else if ((input->active == 0 || !(input->held & 0x4000U)) &&
               input->alt_active != 0 && (input->alt_pressed & 0x4000U)) {
        ctrl->ctrl_flags |= 0x1000U;
    }

    if (input->active != 0 && (input->pressed & 2U)) {
        ctrl->ctrl_flags |= 0x200U;
    } else if ((input->active == 0 || !(input->held & 2U)) &&
               input->alt_active != 0 && (input->alt_pressed & 2U)) {
        ctrl->ctrl_flags |= 0x100U;
    }

    if (input->active != 0 && (input->pressed & 4U)) {
        ctrl->ctrl_flags |= 0x20U;
    } else if ((input->active == 0 || !(input->held & 4U)) &&
               input->alt_active != 0 && (input->alt_pressed & 4U)) {
        ctrl->ctrl_flags |= 0x10U;
    }

    cflags = ctrl->ctrl_flags;
    if (cflags & 8U) {
        if (cflags & 0x4000U) {
            cflags &= 0xDFFFU;
            ctrl->ctrl_flags = cflags;
        }
        if (input->active != 0 && (input->held & 2U)) {
            cflags |= 0x200U;
            ctrl->ctrl_flags = cflags;
        }
        if (input->active != 0 && (input->held & 4U)) {
            cflags |= 0x20U;
            ctrl->ctrl_flags = cflags;
        }
    }

    if ((cflags & 4U) && (cflags & 0x400U)) {
        cflags &= 0xFDFFU;
        ctrl->ctrl_flags = cflags;
    }

    if (cflags & 2U) {
        if (input->active != 0 && (input->held & 2U)) {
            cflags |= 0x200U;
            ctrl->ctrl_flags = cflags;
        }
        if (cflags & 0x40U) {
            cflags &= 0xFFDFU;
            ctrl->ctrl_flags = cflags;
        }
    }

    if (ctrl->anim_flags & 0x04000000U) {
        cflags &= 0xDFFFU;
        ctrl->ctrl_flags = cflags;
    }

    if (cflags & 0x20U) {
        void *raw_table = &gStaticData_0162;
        const s16 *entry_table = raw_table;
        s32 entry_idx = (gGameState.state_field_2B58 * 4) + gGameState.state_field_287E;

        if (gGameState.state_field_2876 == 4 || gGameState.state_field_287E == 0 ||
            UiMenu_Leaf_0058(2, entry_table[entry_idx]) < 0) {
            ctrl->ctrl_flags &= 0xFFDFU;
        }
    }

    main_state = node->state_stack[1];
    switch (main_state) {
    case CHAR_REINHARDT_MAIN_1:
        cflags = ctrl->ctrl_flags;
        if (cflags & 0x2000U) {
            cflags |= 0x8000U;
            ctrl->ctrl_flags = cflags;
            return cflags & 0x8880U;
        }
        if (cflags & 0x200U) {
            cflags |= 0x800U;
            ctrl->ctrl_flags = cflags;
            return cflags & 0x8880U;
        }
        if (cflags & 0x20U) {
            cflags |= 0x80U;
            ctrl->ctrl_flags = cflags;
        }
        return cflags & 0x8880U;

    case CHAR_REINHARDT_MAIN_7:
        cflags = ctrl->ctrl_flags;
        if (cflags & 0x2000U) {
            ctrl->ctrl_flags = cflags | 0x8000U;
            return 0;
        }
        if (cflags & 0x200U) {
            ctrl->ctrl_flags = cflags | 0x800U;
        } else if (cflags & 0x20U) {
            ctrl->ctrl_flags = cflags | 0x80U;
        }
        return 0;

    case CHAR_REINHARDT_MAIN_9:
        cflags = ctrl->ctrl_flags;
        if (node->state_stack[3] == 2) {
            if (cflags & 0x200U) {
                cflags |= 0x800U;
                ctrl->ctrl_flags = cflags;
                return cflags & 0x8880U;
            }
            if (cflags & 0x20U) {
                cflags |= 0x80U;
                ctrl->ctrl_flags = cflags;
                return cflags & 0x8880U;
            }
        } else if (node->state_stack[3] == 6 && (cflags & 0x200U)) {
            cflags |= 0x800U;
            ctrl->ctrl_flags = cflags;
        }
        return cflags & 0x8880U;

    case CHAR_REINHARDT_MAIN_10: {
        u16 prev_mask;

        cflags = ctrl->ctrl_flags;
        if (cflags & 0x2000U) {
            ctrl->ctrl_flags = cflags | 0x8000U;
        } else if (cflags & 0x200U) {
            ctrl->ctrl_flags = cflags | 0x800U;
        } else if (cflags & 0x20U) {
            ctrl->ctrl_flags = cflags | 0x80U;
        }

        prev_mask = ctrl->prev_ctrl_flags;
        if ((prev_mask & 0x8000U) && gGameState.state_field_2876 != 4) {
            result = ctrl->ctrl_flags & 0x8000U;
        }
        if (prev_mask & 0x800U) {
            result |= ctrl->ctrl_flags & 0x800U;
        }
        if (prev_mask & 0x80U) {
            result |= ctrl->ctrl_flags & 0x80U;
        }
        return result;
    }

    case CHAR_REINHARDT_MAIN_4:
        cflags = ctrl->ctrl_flags;
        if (cflags & 0x200U) {
            ctrl->ctrl_flags = cflags | 0x800U;
        }
        return 0;

    default:
        return 0;
    }
}

void * CharReinhardt_Leaf_0022(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    u8 *slot;

    node->state_depth += 1;
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchAltState(node, slot[1]);
    node->state_depth -= 1;
    return NULL;
}

s32 CharReinhardt_Step_0023(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    u8 *slot;

    if (node->flags & 0x1000U) {
        CvlReinhardtPlayer *player = CharReinhardt_DecodeWordHandle(&gGameState.state_field_2968);

        if (player->combat_flags & 0x80000000U) {
            CharReinhardt_Math_0031(node);
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sAlphaActiveTrigger == 0) {
                sAlphaActiveTrigger = gGameState.state_field_2BC8;
                sAlphaStepCounter = 0;
                sAlphaPrimaryVfx->flags &= (s16)0xFAFFU;
                sAlphaSecondaryVfx->flags &= (s16)0xFAFFU;
                CoreObj_Leaf_0047(node->state_stack, &node->state_depth, 2);
            }
            return 0;
        }
        if (sAlphaActiveTrigger != 0) {
            sAlphaActiveTrigger = 0;
        }
    }

    node->state_depth += 1;
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchAlphaSub(node, slot[1]);
    node->state_depth -= 1;
    return 0;
}

void * CharReinhardt_Math_0024(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtPlayer *player = CharReinhardt_DecodeWordHandle(&gGameState.state_field_2968);
    void *raw_skel = gGameState.state_field_2960;
    CvlReinhardtBone *root_bone = raw_skel;
    CvlReinhardtBone *bone_a = root_bone->first_child->first_child->first_child->next_sibling;
    CvlReinhardtBone *bone_b;
    void *raw_skel2;
    CvlReinhardtBone *root_bone2;
    u8 *slot;

    sAlphaPrimaryVfx = CharReinhardt_SpawnWhipVfx(
        node, bone_a->first_child->first_child, bone_a, 0x3E8, 0x3000U, 30.0f, 50.0f,
        0x14, 0, 0x78, 0x6E006E00, 0xFF009618);
    if (sAlphaPrimaryVfx == NULL) {
        return NULL;
    }

    raw_skel2 = gGameState.state_field_2960;
    root_bone2 = raw_skel2;
    bone_b = root_bone2->first_child->first_child->first_child->next_sibling->next_sibling;
    sAlphaSecondaryVfx = CharReinhardt_SpawnWhipVfx(
        node, bone_b->first_child->first_child, bone_b, 0x3E8, 0x3000U, 30.0f, 50.0f,
        0x14, 0, 0x78, 0x6E006E00, 0xFF009618);
    if (sAlphaSecondaryVfx == NULL) {
        return NULL;
    }

    player->whip_state = 0;
    player->whip_substate = 0;
    player->whip_node = ObjectNode_CreateChild(node, 0x127);

    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchAlphaSub(node, slot[1]);
    return NULL;
}

void * CharReinhardt_Leaf_0025(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;
    u8 *slot;

    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;
    if (player->whip_node->flags & 0x1000U) {
        node->flags |= 0x1000U;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        slot = &node->state_stack[node->state_depth * 2];
        slot[0] += 1;
        CharReinhardt_DispatchAlphaSub(node, slot[1]);
    }
    return NULL;
}

void * CharReinhardt_Math_0026(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtPlayer *player = CharReinhardt_DecodeWordHandle(&gGameState.state_field_2968);

    if (player->status_flags & 8U) {
        void *raw_skel = gGameState.state_field_2960;
        CvlReinhardtBone *root_bone = raw_skel;
        u8 *slot;

        sAlphaEffectPhase = 0;
        if (player->whip_level != gGameState.state_field_2B62) {
            s32 scale_idx = (gGameState.state_field_2876 == 4) ? 1 : 0;
            s16 duration = (s16)(sAlphaDurationScales[scale_idx] * 1000.0f);

            player->whip_level = gGameState.state_field_2B62;
            sAlphaPrimaryVfx->duration = duration;
            sAlphaSecondaryVfx->duration = duration;
        }

        player->special_flags |= 0x20000000U;
        CoreObj_Leaf_0011(player->transform_buf_a, &gWorkMem_0160, 0x24U);
        Audio_TriggerIndexedEntry(sAlphaSoundSeq, 0);
        Archive_Math_0176(0x2F1, &root_bone->pos);
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        slot = &node->state_stack[node->state_depth * 2];
        slot[0] += 1;
        CharReinhardt_DispatchAlphaSub(node, slot[1]);
    }
    return NULL;
}

s32 CharReinhardt_Math_0027(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;
    f32 ratio;
    u32 target_flags = 0;

    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;
    CharReinhardt_Step_0030(node);

    sAlphaStepCounter += 1;
    ratio = (f32)((f64)sAlphaStepCounter / 5.0);
    if ((f64)ratio > 1.0) {
        ratio = 1.0f;
    }
    if ((f64)ratio == 1.0) {
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    }

    memcpy(&target_flags, &gWorkMem_0160, sizeof(target_flags));
    if ((player->action_flags & 0x1000U) && ((target_flags >> 29) != 0U) &&
        !(player->status_flags & 0x4000U)) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(&gWorkMem_0160);
        void *raw_skel = NULL;
        CvlReinhardtBone *skel;
        f32 dx;
        f32 dz;
        s16 cur_yaw;
        s16 target_yaw;
        s16 delta;

        memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
        skel = raw_skel;
        dx = target_pos->x - skel->pos.x;
        dz = target_pos->z - skel->pos.z;
        cur_yaw = skel->rot.y;
        target_yaw = CoreObj_Math_0111(-dz, dx);
        delta = (s16)(target_yaw - cur_yaw);
        skel->rot.y = (s16)((f32)cur_yaw + ((f32)delta * ratio));
    }

    sAlphaBlendRatio = ratio;
    CharReinhardt_Math_0031(node);
    return 0;
}

void * CharReinhardt_Math_0028(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;

    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;
    CharReinhardt_Step_0030(node);

    if (!(player->status_flags & 8U)) {
        u8 *slot;

        sAlphaStepCounter = 5;
        player->special_flags &= 0xDFFFFFFFU;
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        slot = &node->state_stack[node->state_depth * 2];
        slot[0] += 1;
        CharReinhardt_DispatchAlphaSub(node, slot[1]);
        return NULL;
    }

    sAlphaBlendRatio = 1.0f;
    CharReinhardt_Math_0031(node);
    return NULL;
}

void * CharReinhardt_Math_0029(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;
    u8 *slot;
    f32 ratio;

    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;
    CharReinhardt_Step_0030(node);

    slot = &node->state_stack[node->state_depth * 2];
    if (player->status_flags & 8U) {
        sAlphaStepCounter = (s16)((sAlphaStepCounter - slot[0]) + 1);
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 2);
        slot = &node->state_stack[node->state_depth * 2];
        slot[0] += 1;
        CharReinhardt_DispatchAlphaSub(node, slot[1]);
        return NULL;
    }

    ratio = (f32)(sAlphaStepCounter - slot[0]) / (f32)sAlphaStepCounter;
    if ((f64)ratio < 0.0) {
        ratio = 0.0f;
    }
    if ((f64)ratio == 0.0) {
        CvlReinhardtVfx *vfx;

        sAlphaStepCounter = 0;
        if (node->trail != NULL) {
            CharReinhardt_ResetTrail(node->trail);
            if (node->trail->next != NULL) {
                CharReinhardt_ResetTrail(node->trail->next);
            }
        }
        vfx = (player->action_flags & 0x4000U) ? sAlphaPrimaryVfx : sAlphaSecondaryVfx;
        vfx->flags &= (s16)0xFAFFU;
        CoreObj_Leaf_0044(node->state_stack, &node->state_depth, 2);
    }

    sAlphaBlendRatio = ratio;
    CharReinhardt_Math_0031(node);
    return NULL;
}

void CharReinhardt_Step_0030(void *unused) {
    s16 phase = sAlphaEffectPhase;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;

    (void)unused;
    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;

    if (phase < 7 && (player->special_flags & 0x20000000U)) {
        CoreObj_Leaf_0011(player->transform_buf_a, &gWorkMem_0160, 0x24U);
    }
    if (phase == 6) {
        GfxModel_Leaf_0018(&gWorkMem_0160);
    }
}

s32 CharReinhardt_Math_0031(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;
    Vec3f *target_pos;
    u32 target_flags = 0;
    void *raw_skel = NULL;
    CvlReinhardtBone *skel;
    CvlReinhardtBone *bone_target;
    s16 phase;

    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;
    target_pos = TransformNode_ResolveBuffer(&gWorkMem_0160);
    memcpy(&target_flags, &gWorkMem_0160, sizeof(target_flags));

    if ((target_flags >> 29) != 0U) {
        void *raw_gs_skel = gGameState.state_field_2960;
        CvlReinhardtBone *gs_skel = raw_gs_skel;
        void *cam_arg = CharReinhardt_DecodeWordHandle(&gGameState.state_field_295C);
        Vec3f delta;

        memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
        skel = raw_skel;
        delta.x = target_pos->x - skel->pos.x;
        delta.y = target_pos->y - skel->pos.y;
        delta.z = target_pos->z - skel->pos.z;
        GfxModel_Math_0019(&delta, &delta, 0, 0x471C, -0x471C, sAlphaModelAngles, sAlphaEffectPhase);
        delta.x += gs_skel->pos.x;
        delta.y += gs_skel->pos.y;
        delta.z += gs_skel->pos.z;
        GfxModel_Math_0021(cam_arg, &delta, sAlphaBlendRatio, &gGameState);
    }

    memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
    skel = raw_skel;
    if (player->action_flags & 0x4000U) {
        bone_target = skel->first_child->first_child->first_child->next_sibling->first_child->first_child;
    } else {
        bone_target = skel->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
    }
    CoreMath_Step_0098(bone_target);

    phase = sAlphaEffectPhase;
    if (phase == 5) {
        CvlReinhardtTrailNode *trail;

        if (player->action_flags & 0x4000U) {
            trail = node->trail;
        } else {
            trail = (node->trail != NULL) ? node->trail->next : NULL;
        }

        if (trail != NULL) {
            CharReinhardt_ResetTrail(trail);
            if (!(trail->flags & 0x100U)) {
                trail->step_a = 2;
                trail->limit_a = 0x19;
                trail->flags = (trail->flags & 0xFF7FU) | 0x10U;
            }
            if (!(trail->flags & 0x200U)) {
                trail->step_b = 2;
                trail->limit_b = 0x0A;
                trail->flags = (trail->flags & 0xFF7FU) | 0x18U;
            }
            switch (player->whip_level) {
            case CHAR_REINHARDT_WHIP_LEVEL_0:
                GfxVfx_Leaf_0223(0x40408800U, 0xF0007018U, trail);
                break;
            case CHAR_REINHARDT_WHIP_LEVEL_1:
                GfxVfx_Leaf_0223(0x88408000U, 0xD0007018U, trail);
                break;
            case CHAR_REINHARDT_WHIP_LEVEL_2:
                GfxVfx_Leaf_0223(0xD0408000U, 0xC0007018U, trail);
                break;
            default:
                break;
            }
        }
        phase = sAlphaEffectPhase;
    }

    if (phase == 0x0F) {
        if (node->trail != NULL) {
            node->trail->flags |= 0x8000U;
            if (node->trail->next != NULL) {
                node->trail->next->flags |= 0x8000U;
            }
        }
        phase = sAlphaEffectPhase;
    }

    if (phase == 7) {
        void *raw_flag_ptr = NULL;
        const u32 *flag_ptr;

        memcpy(&raw_flag_ptr, &gWorkMem_0461, sizeof(raw_flag_ptr));
        flag_ptr = raw_flag_ptr;
        if ((*flag_ptr & 0x3C000U) == 0U) {
            CvlReinhardtNode *child = ObjectNode_CreateChild(node, 0x94);

            if (child != NULL) {
                child->state_stack[1] = 3;
            }
        }
    }

    CharReinhardt_Leaf_0032(node);
    return 0;
}

s32 CharReinhardt_Leaf_0032(void *node_arg) {
    void *raw_player = NULL;
    CvlReinhardtPlayer *player;

    (void)node_arg;
    memcpy(&raw_player, &gWorkMem_0462, sizeof(raw_player));
    player = raw_player;

    if (sAlphaEffectPhase == 5) {
        CvlReinhardtVfx *vfx = (player->action_flags & 0x4000U) ? sAlphaPrimaryVfx : sAlphaSecondaryVfx;
        vfx->flags |= 0x500;
    }
    if (sAlphaEffectPhase == 0x10) {
        CvlReinhardtVfx *vfx = (player->action_flags & 0x4000U) ? sAlphaPrimaryVfx : sAlphaSecondaryVfx;
        vfx->flags &= (s16)0xFAFFU;
    }
    if (!(player->combat_flags & 0x80000000U)) {
        sAlphaEffectPhase += 1;
    }
    return 0;
}

s32 CharReinhardt_Leaf_0033(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    u8 *slot;

    if (node->flags & 0x1000U) {
        CvlReinhardtPlayer *player = CharReinhardt_DecodeWordHandle(&gGameState.state_field_2968);

        if (player->combat_flags & 0x80000000U) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sBetaActiveTrigger == 0) {
                sBetaActiveTrigger = gGameState.state_field_2BC8;
                sBetaEffectPhase = 0;
                (void)sBetaEffectPhase;
                sBetaPrimaryVfx->flags &= (s16)0xFAFFU;
                sBetaSecondaryVfx->flags &= (s16)0xFAFFU;
                CoreObj_Leaf_0047(node->state_stack, &node->state_depth, 1);
            }
            return 0;
        }
        if (sBetaActiveTrigger != 0) {
            sBetaActiveTrigger = 0;
        }
    }

    node->state_depth += 1;
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchBetaSub(node, slot[1]);
    node->state_depth -= 1;
    return 0;
}

void * CharReinhardt_Leaf_0034(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    void *raw_skel = NULL;
    CvlReinhardtBone *root_bone;
    CvlReinhardtBone *target_a;
    CvlReinhardtBone *target_b;
    u8 *slot;

    memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
    root_bone = raw_skel;
    target_a = root_bone->first_child->first_child->first_child->next_sibling->first_child->first_child;

    sBetaPrimaryVfx = CharReinhardt_SpawnWhipVfx(
        node, target_a, target_a, 0x190, 0x1000U, 25.0f, 45.0f,
        0x46, 0x1E, 0x14, 0x32003200, 0xA0009618);
    if (sBetaPrimaryVfx == NULL) {
        return NULL;
    }

    memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
    root_bone = raw_skel;
    target_b = root_bone->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;

    sBetaSecondaryVfx = CharReinhardt_SpawnWhipVfx(
        node, target_b, target_b, 0x190, 0x1000U, 25.0f, 45.0f,
        0x46, 0x1E, 0x14, 0x32003200, 0x96009618);
    if (sBetaSecondaryVfx == NULL) {
        return NULL;
    }

    node->flags |= 0x1000U;
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
    slot = &node->state_stack[node->state_depth * 2];
    slot[0] += 1;
    CharReinhardt_DispatchBetaSub(node, slot[1]);
    return NULL;
}

void * CharReinhardt_Math_0035(void *node_arg) {
    CvlReinhardtNode *node = node_arg;
    CvlReinhardtPlayer *player = CharReinhardt_DecodeWordHandle(&gGameState.state_field_2968);

    if (player->status_flags & 4U) {
        s32 scale_idx = (gGameState.state_field_2876 == 4) ? 1 : 0;
        s16 duration = (s16)(sBetaDurationScales[scale_idx] * 400.0f);
        void *raw_skel = NULL;
        CvlReinhardtBone *skel;
        u8 *slot;

        sBetaStepCounter = 0;
        sBetaCounterA = 0;
        sBetaPrimaryVfx->extra_word = 0;
        sBetaCounterB = 0;
        sBetaSecondaryVfx->extra_word = 0;
        (void)sBetaStepCounter;
        (void)sBetaCounterA;
        (void)sBetaCounterB;
        sBetaPrimaryVfx->duration = duration;
        sBetaSecondaryVfx->duration = duration;

        player->alt_special_flags |= 0x40000000U;
        CoreObj_Leaf_0011(player->transform_buf_b, &gWorkMem_0162, 0x24U);
        Audio_TriggerIndexedEntry(sBetaSoundSeq, 0);

        memcpy(&raw_skel, &gWorkMem_0460, sizeof(raw_skel));
        skel = raw_skel;
        Archive_Math_0176(0x223, &skel->pos);
        CharReinhardt_Leaf_0063();
        CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
        slot = &node->state_stack[node->state_depth * 2];
        slot[0] += 1;
        CharReinhardt_DispatchBetaSub(node, slot[1]);
    }
    return NULL;
}
