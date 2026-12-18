/* Cornell cloak and cape chain simulation, display-list setup, and vertex clamping. */

#include <string.h>
#include "game_api.h"
#include "characters/char_cornell_a_gamma.h"

static u32 sCornellCapeA_SetupDl[32] = {
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06000800U,
    0xF5500000U, 0x07098260U, 0xE6000000U, 0x00000000U,
    0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU,
    0xFD100000U, 0x06004820U, 0xE8000000U, 0x00000000U,
    0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U,
    0xFA000000U, 0x999999FFU, 0xDF000000U, 0x00000000U,
};

static u32 sCornellCapeA_TriDl[12] = {
    0x06040200U, 0x00060400U, 0x060C0A08U, 0x000E0C08U,
    0x06141210U, 0x00021012U, 0x06000212U, 0x00160C0EU,
    0x0618160EU, 0x001A080AU, 0xDF000000U, 0x00000000U,
};

static u32 sCornellCapeA_SegParams[8] = {
    0x03020000U, 0x3F800000U, 0x06010000U, 0x3F800000U,
    0x02000000U, 0x3F800000U, 0xFFFF0000U, 0x437F0000U,
};

static u32 sCornellCapeA_IndexList[2] = {
    0x02080104U, 0x0009FFFFU,
};

static u32 sCornellCapeA_SpriteDesc[2] = {
    0x00000001U, 0x00028000U,
};

static u32 sCornellCapeA_SubSetupDl[4] = {
    0xE7000000U, 0x00000000U, 0xDF000000U, 0x00000000U,
};

static u32 sCornellCapeA_SubTriDl[8] = {
    0x06040200U, 0x00040602U, 0x060C0A08U, 0x000E0206U,
    0x0610080AU, 0x00101208U, 0xDF000000U, 0x00000000U,
};

static s8 sCornellCapeA_InitPhase = 1;

static const CornellCapeInitParams sCornellCapeA_InitParams = {
    0x00010000U,
    { 20.0f, -10.0f, 170.0f },
    { 3.0f, 3.0f, 6.0f },
    0,
    -0x8000,
    sCornellCapeA_SpriteDesc,
    CharCornellA_Step_0069,
};

static void *sCornellCapeA_SubSetupList[2] = {
    sCornellCapeA_SubSetupDl, NULL,
};

static void *sCornellCapeA_SubTriList[2] = {
    sCornellCapeA_SubTriDl, NULL,
};

static u32 sCornellCapeA_SubCounts[3] = {
    0x0000000AU, 0x000000FFU, 0x00000000U,
};

static u32 sCornellCapeB_SegParams[12] = {
    0x04120000U, 0x3F800000U, 0x05030000U, 0x3F800000U,
    0x06080000U, 0x3F800000U, 0x0B070000U, 0x3F800000U,
    0x01000000U, 0x3F800000U, 0xFFFF0000U, 0x437F0000U,
};

static u32 sCornellCapeB_IndexList[3] = {
    0x1213030CU, 0x080F0709U, 0x0010FFFFU,
};

static u32 sCornellCapeB_SpriteDesc[3] = {
    0x00000003U, 0x00070008U, 0x00128000U,
};

static u32 sCornellCapeB_SubSetupDl[30] = {
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06001800U,
    0xF5500000U, 0x07098260U, 0xE6000000U, 0x00000000U,
    0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU,
    0xFD100000U, 0x06005860U, 0xE8000000U, 0x00000000U,
    0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U,
    0xDF000000U, 0x00000000U,
};

static u32 sCornellCapeB_SubTriDl[22] = {
    0x06040200U, 0x000A0806U, 0x060A060CU, 0x00100E0CU,
    0x06161412U, 0x00081A18U, 0x061E181CU, 0x0016121CU,
    0x06042014U, 0x00121420U, 0x06220E02U, 0x0000020EU,
    0x06042408U, 0x00240608U, 0x06040826U, 0x00081826U,
    0x06100C06U, 0x001A1C18U, 0x061E1C12U, 0x00220C0EU,
    0xDF000000U, 0x00000000U,
};

static s8 sCornellCapeB_InitPhase = 1;

static const CornellCapeInitParams sCornellCapeB_InitParams = {
    0x00010000U,
    { 20.0f, -30.0f, 0.0f },
    { 3.5f, 3.5f, 3.5f },
    0,
    -0x8000,
    sCornellCapeB_SpriteDesc,
    CharCornellA_Step_0076,
};

static void *sCornellCapeB_SubSetupList[2] = {
    sCornellCapeB_SubSetupDl, NULL,
};

static void *sCornellCapeB_SubTriList[2] = {
    sCornellCapeB_SubTriDl, NULL,
};

static u32 sCornellCapeB_SubCounts[3] = {
    0x00000014U, 0x000000FFU, 0x00000000U,
};

static const CornellVtxBias sCornellCapeB_VtxBiases[] = {
    { 0, 0, 0x00, 100.0f },
    { 0, 0, 0x03, 100.0f },
    { 0, 0, 0x07, 100.0f },
    { 0, 0, 0x08, 100.0f },
    { 0, 0, 0x12, 100.0f },
    { 1, 1, 0x00, -240.0f },
    { 1, 2, 0x00, -110.0f },
    { 0, 1, 0x03, 60.0f },
    { 0, 2, 0x03, 220.0f },
    { 1, 0, 0x03, 210.0f },
    { 0, 1, 0x07, 60.0f },
    { 1, 0, 0x07, 210.0f },
    { 1, 2, 0x07, -220.0f },
    { 0, 1, 0x08, 160.0f },
    { 1, 0, 0x08, 210.0f },
    { 0, 2, 0x12, 100.0f },
    { 1, 1, 0x12, -240.0f },
};

static s16 CornellCloak_GetCurrentSlot(void) {
    void *slot_raw = &gWorkMem_0400;
    const s16 *slot_ptr = slot_raw;

    return *slot_ptr;
}

static f32 CornellCloak_GetTimingRatio(void) {
    void *gs_raw = &gGameState;
    const CornellGammaGameStateTiming *timing = gs_raw;

    return timing->time_num / timing->time_den;
}

static void CornellCloak_CallArchiveDestroy(void *node) {
    s32 bits = 0;
    size_t copy_len = sizeof(bits) < sizeof(node) ? sizeof(bits) : sizeof(node);

    memcpy(&bits, &node, copy_len);
    Archive_Leaf_0014(bits);
}

static void CornellCloak_AdvanceInitPhase(s8 *phase_ptr) {
    void *input_raw = gGameState.state_field_2960;
    const s16 *input_state = input_raw;

    if (gGameState.state_field_2878 == 1) {
        *phase_ptr = 0;
        return;
    }

    if (gGameState.state_field_2878 == 0) {
        s8 phase = *phase_ptr;

        if (phase == 0) {
            if (*input_state < 0) {
                phase++;
            }
            *phase_ptr = phase;
        } else if (phase == 1) {
            phase++;
            if (*input_state >= 0) {
                *phase_ptr = phase;
            }
        }
    }
}

static void CornellCloak_InitChain(void *node, const CornellCapeInitParams *init_template, void *seg_params,
                                   void *index_list, u32 seg06_off, s32 vtx_count) {
    CornellCloakObject *obj = node;
    CornellVfxCtrl *ctrl = obj->vfx_ctrl;
    CornellCapeInitParams params = *init_template;
    s32 dl_addr;
    void *dl_ptr = NULL;
    size_t copy_len;

    params.step_phase = (s16)(CornellCloak_GetTimingRatio() * 2048.0f);
    ctrl->seg_params = seg_params;
    ctrl->index_list = index_list;

    dl_addr = gGameState.state_field_06F4 + (s32)(seg06_off & CVL_PHYS_ADDR_MASK & 0x00FFFFFFU);
    ctrl->dl_addr = dl_addr;

    copy_len = sizeof(dl_addr) < sizeof(dl_ptr) ? sizeof(dl_addr) : sizeof(dl_ptr);
    memcpy(&dl_ptr, &dl_addr, copy_len);

    if (UiSprite_Step_0042(obj, ctrl, dl_ptr, vtx_count, 0x20) == NULL) {
        obj->callback(obj);
        return;
    }

    UiSprite_Leaf_0051(&ctrl->anim_state, &params);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

static void CornellCloak_ApplyChainTransform(void *node, CornellJointNode *joint, s32 chain_id) {
    CornellCloakObject *obj = node;
    CornellVfxCtrl *ctrl = obj->vfx_ctrl;
    Vec3f pos_out;
    Vec3f scale_out;

    CoreObj_Math_0090(&joint->transform_pos, &pos_out, &scale_out);
    if ((scale_out.x != 0.0f) && (scale_out.y != 0.0f) && (scale_out.z != 0.0f)) {
        UiSprite_Step_0066(ctrl, chain_id, joint);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

static void CornellCloak_StepRibbon(void *node, CornellJointNode *joint, s32 chain_id, f32 blend_scale,
                                    s32 is_secondary) {
    CornellCloakObject *obj = node;
    CornellVfxCtrl *ctrl = obj->vfx_ctrl;
    CvlMtx4f mtx_a;
    CvlMtx4f mtx_b;
    Vec3f pos_vec;

    UiSprite_Step_0048(&mtx_a, &mtx_b, joint);
    if ((ctrl->flags & 0x8000U) && (ctrl->flags & 0x1000U)) {
        UiSprite_Leaf_0083(ctrl);
    } else {
        UiSprite_Leaf_0084(ctrl, joint, chain_id, &mtx_a, &mtx_b, &pos_vec);
        UiSprite_Leaf_0085(ctrl, blend_scale, &pos_vec);
        if (is_secondary) {
            CharCornellA_Leaf_0077(obj);
        } else {
            CharCornellA_Leaf_0070(obj);
        }
        UiSprite_Leaf_0088(ctrl);
        if (is_secondary) {
            CharCornellA_Leaf_0078(obj);
        } else {
            CharCornellA_Leaf_0071(obj);
        }
        UiSprite_Leaf_0086(ctrl);
        UiSprite_Leaf_0043(ctrl);
    }
    UiSprite_Leaf_0089(ctrl, chain_id, &mtx_a);
}

static s32 CornellCloak_UpdateVfxScale(void *node, f32 sx, f32 sy, f32 sz) {
    CornellCloakObject *obj = node;
    CornellVfxCtrl *ctrl = obj->vfx_ctrl;

    UiSprite_Leaf_0052(ctrl, sx, sy, sz, (s16)(CornellCloak_GetTimingRatio() * 1024.0f));
    UiSprite_Leaf_0087(ctrl, &ctrl->anim_state);
    return 0;
}

static void CornellCloak_ClampJointEndpoint(CornellJointNode *joint, CornellVtxEntry *vtx_entry,
                                            f32 z_ge, f32 z_lt) {
    f32 x_limit = ((f32)coss((u16)joint->angle) / 32768.0f) * 220.0f;
    f32 z_limit;

    (void)sins((u16)joint->angle);

    if (joint->angle >= -0x445B) {
        z_limit = z_ge;
    } else {
        z_limit = z_lt;
    }

    if ((joint->angle < 0) && (x_limit < (f32)vtx_entry->x)) {
        vtx_entry->x = (s16)x_limit;
        vtx_entry->z = (s16)z_limit;
    }
}

void CharCornellA_Leaf_0061(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint =
        obj->skeleton_root->first_child->first_child->first_child->next_sibling->next_sibling->next_sibling;
    s16 depth;
    u8 func_idx;

    joint->vfx_handle = UiSprite_Step_0057(obj->vfx_ctrl, 0xE, sCornellCapeA_SetupDl, sCornellCapeA_TriDl);
    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2]++;
    func_idx = obj->state_stack[depth * 2 + 1];
    if (func_idx == 0) {
        CharCornellA_Math_0062(obj);
    }
    obj->state_depth--;
}

void CharCornellA_Math_0062(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *skeleton = obj->skeleton_root;
    CornellVfxCtrl *ctrl = obj->vfx_ctrl;
    CornellJointNode *joint =
        skeleton->first_child->first_child->first_child->next_sibling->next_sibling->next_sibling;
    u8 state_buf[0x64];
    CvlMtx4f mtx_buf;
    Vec3f vec_ec;
    Vec4f vec_f8;

    UiSprite_Leaf_0052(ctrl, 3.0f, 6.0f, 6.0f, (s16)(CornellCloak_GetTimingRatio() * 512.0f));
    UiSprite_Math_0050(ctrl, joint, 5, state_buf, &mtx_buf, &vec_f8);

    if ((ctrl->flags & 0x8000U) && (ctrl->flags & 0x1000U)) {
        UiSprite_Step_0039(ctrl);
    } else {
        f32 blend;
        u32 blend_bits = 0x3E924925U;

        memcpy(&blend, &blend_bits, sizeof(blend));
        CharCornellA_Step_0063(ctrl, blend, &vec_f8, skeleton, &mtx_buf);
    }

    UiSprite_Step_0065(ctrl, 5, &vec_ec, state_buf);
}

s32 CharCornellA_Step_0063(void *ctrl_ptr, f32 blend, void *vec_a, void *skeleton, void *mtx) {
    CornellVfxCtrl *ctrl = ctrl_ptr;

    UiSprite_Math_0063(ctrl, &ctrl->anim_state, blend, vec_a);
    CharCornellA_Leaf_0064(skeleton, ctrl, mtx);
    return UiSprite_Step_0064(ctrl);
}

void CharCornellA_Leaf_0064(void *skeleton, void *ctrl_ptr, void *mtx) {
    static const u16 kCapeA_ClampIndices[5] = { 0, 1, 5, 4, 10 };
    CornellVfxCtrl *ctrl = ctrl_ptr;
    void *entry = ctrl->slot_table->entries[CornellCloak_GetCurrentSlot()];
    CornellTrailVertex vertex;
    s32 i;

    (void)skeleton;
    (void)mtx;

    for (i = 0; i < 5; i++) {
        u16 idx = kCapeA_ClampIndices[i];

        UiSprite_Leaf_0058(entry, idx, &vertex);
        if (vertex.y > -180.0f) {
            vertex.y = -180.0f;
            UiSprite_Leaf_0060(entry, idx, &vertex);
        }
    }
}

void * CharCornellA_Leaf_0065(void *node) {
    CornellCloakObject *obj = node;

    CornellCloak_AdvanceInitPhase(&sCornellCapeA_InitPhase);
    if (sCornellCapeA_InitPhase == 2) {
        s16 depth = (s16)(obj->state_depth + 1);

        obj->state_depth = depth;
        obj->state_stack[depth * 2]++;
        switch (obj->state_stack[depth * 2 + 1]) {
            case CORNELL_CLOAK_SUBSTATE_SPRITE:
                UiSprite_Leaf_0078(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_INIT:
                CharCornellA_Leaf_0066(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_TRANSFORM:
                CharCornellA_Math_0067(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_ATTACH:
                CharCornellA_Leaf_0068(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_DESTROY:
                CornellCloak_CallArchiveDestroy(obj);
                break;
            default:
                break;
        }
        obj->state_depth--;
    }

    return NULL;
}

void CharCornellA_Leaf_0066(void *node) {
    CornellCloak_InitChain(node, &sCornellCapeA_InitParams, sCornellCapeA_SegParams,
                           sCornellCapeA_IndexList, CVL_SEG06_OFF_006840, 0xA0);
}

void CharCornellA_Math_0067(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint = obj->skeleton_root->first_child->first_child->first_child->first_child;

    CornellCloak_ApplyChainTransform(obj, joint, 6);
}

void CharCornellA_Leaf_0068(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint = obj->skeleton_root->first_child->first_child->first_child->first_child;
    s16 depth;
    u8 func_idx;

    joint->vfx_handle = UiSprite_Leaf_0081(obj->vfx_ctrl, sCornellCapeA_SubSetupList,
                                           sCornellCapeA_SubTriList, sCornellCapeA_SubCounts);
    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2]++;
    func_idx = obj->state_stack[depth * 2 + 1];
    if (func_idx == 0) {
        CharCornellA_Step_0069(obj);
    }
    obj->state_depth--;
}

void CharCornellA_Step_0069(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint = obj->skeleton_root->first_child->first_child->first_child->first_child;

    CornellCloak_StepRibbon(obj, joint, 6, 0.5f, 0);
}

s32 CharCornellA_Leaf_0070(void *node) {
    return CornellCloak_UpdateVfxScale(node, 3.0f, 3.0f, 6.0f);
}

void CharCornellA_Leaf_0071(void *node) {
    CornellCloakObject *obj = node;
    void *entry = obj->vfx_ctrl->slot_table->entries[CornellCloak_GetCurrentSlot()];

    UiSprite_Leaf_0091(1, 0, entry, 0, -200.0f);
    UiSprite_Leaf_0091(1, 0, entry, 1, -220.0f);
    UiSprite_Leaf_0091(1, 0, entry, 2, -220.0f);
}

void * CharCornellA_Leaf_0072(void *node) {
    CornellCloakObject *obj = node;

    CornellCloak_AdvanceInitPhase(&sCornellCapeB_InitPhase);
    if (sCornellCapeB_InitPhase == 2) {
        s16 depth = (s16)(obj->state_depth + 1);

        obj->state_depth = depth;
        obj->state_stack[depth * 2]++;
        switch (obj->state_stack[depth * 2 + 1]) {
            case CORNELL_CLOAK_SUBSTATE_SPRITE:
                UiSprite_Leaf_0078(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_INIT:
                CharCornellA_Leaf_0073(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_TRANSFORM:
                CharCornellA_Math_0074(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_ATTACH:
                CharCornellA_Leaf_0075(obj);
                break;
            case CORNELL_CLOAK_SUBSTATE_DESTROY:
                CornellCloak_CallArchiveDestroy(obj);
                break;
            default:
                break;
        }
        obj->state_depth--;
    }

    return NULL;
}

void CharCornellA_Leaf_0073(void *node) {
    CornellCloak_InitChain(node, &sCornellCapeB_InitParams, sCornellCapeB_SegParams,
                           sCornellCapeB_IndexList, CVL_SEG06_OFF_007460, 0x140);
}

void CharCornellA_Math_0074(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint =
        obj->skeleton_root->first_child->first_child->next_sibling->next_sibling->next_sibling;

    CornellCloak_ApplyChainTransform(obj, joint, 2);
}

void CharCornellA_Leaf_0075(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint =
        obj->skeleton_root->first_child->first_child->next_sibling->next_sibling->next_sibling;
    s16 depth;
    u8 func_idx;

    joint->vfx_handle = UiSprite_Leaf_0081(obj->vfx_ctrl, sCornellCapeB_SubSetupList,
                                           sCornellCapeB_SubTriList, sCornellCapeB_SubCounts);
    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_stack[depth * 2]++;
    func_idx = obj->state_stack[depth * 2 + 1];
    if (func_idx == 0) {
        CharCornellA_Step_0076(obj);
    }
    obj->state_depth--;
}

void CharCornellA_Step_0076(void *node) {
    CornellCloakObject *obj = node;
    CornellJointNode *joint =
        obj->skeleton_root->first_child->first_child->next_sibling->next_sibling->next_sibling;
    f32 blend_scale;
    u32 blend_bits = 0x3EAAAAABU;

    memcpy(&blend_scale, &blend_bits, sizeof(blend_scale));
    CornellCloak_StepRibbon(obj, joint, 2, blend_scale, 1);
}

s32 CharCornellA_Leaf_0077(void *node) {
    return CornellCloak_UpdateVfxScale(node, 3.5f, 3.5f, 3.5f);
}

s32 CharCornellA_Leaf_0078(void *node) {
    CornellCloakObject *obj = node;
    CornellVtxEntry *vtx = obj->vfx_ctrl->slot_table->entries[CornellCloak_GetCurrentSlot()];
    CornellJointNode *joint_a;
    CornellJointNode *joint_b;
    size_t i;

    for (i = 0; i < ARRAY_COUNT(sCornellCapeB_VtxBiases); i++) {
        UiSprite_Leaf_0091(sCornellCapeB_VtxBiases[i].op, sCornellCapeB_VtxBiases[i].axis, vtx,
                           sCornellCapeB_VtxBiases[i].vtx_idx, sCornellCapeB_VtxBiases[i].value);
    }

    if (gWorkMem_0494 == 0x2B) {
        UiSprite_Leaf_0091(1, 0, vtx, 0x12, 120.0f);
        UiSprite_Leaf_0091(0, 2, vtx, 0x12, 150.0f);
    }

    vtx = obj->vfx_ctrl->slot_table->entries[CornellCloak_GetCurrentSlot()];
    joint_a = obj->skeleton_root->first_child->first_child->next_sibling;
    CornellCloak_ClampJointEndpoint(joint_a, &vtx[0x12], 140.0f, 250.0f);

    joint_b = joint_a->next_sibling;
    CornellCloak_ClampJointEndpoint(joint_b, &vtx[0], -140.0f, -250.0f);

    return 0;
}
