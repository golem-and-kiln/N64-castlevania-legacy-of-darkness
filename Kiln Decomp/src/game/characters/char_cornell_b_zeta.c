/* Cornell (Beast) cloth, cape, and tail physics simulation and rendering routines. */
#include "game_api.h"
#include "characters/char_cornell_b_zeta.h"

static u32 sCornellClothDlEmptyA[] = {
    0xE7000000U, 0x00000000U, 0xDF000000U, 0x00000000U,
};

static u32 sCornellClothDlPrimA[] = {
    0x06040200U, 0x00060400U, 0x060C0A08U, 0x00080A0EU,
    0x0610080EU, 0x00120406U, 0xDF000000U, 0x00000000U,
};

static const CornellClothWeight sCornellClothWeightsB[] = {
    { 0x00U, 0x02U, 0x0000U, 1.0f },
    { 0x06U, 0x0CU, 0x0000U, 1.0f },
    { 0x08U, 0x07U, 0x0000U, 1.0f },
    { 0x0EU, 0x0AU, 0x0000U, 1.0f },
    { 0x09U, 0x0BU, 0x0000U, 1.0f },
    { 0x04U, 0x05U, 0x0000U, 1.0f },
    { 0x00U, 0x01U, 0x0000U, 1.0f },
    { 0xFFU, 0xFFU, 0x0000U, 255.0f },
};

static const u16 sCornellClothEdgesB[] = {
    0x0213U, 0x0220U, 0x0C22U, 0x071BU, 0x0725U, 0x0A0DU,
    0x0A14U, 0x0A1DU, 0x0A24U, 0x0A27U, 0x0B1FU, 0x0B2AU,
    0x051AU, 0x0529U, 0x0103U, 0x0111U, 0x0117U, 0xFFFFU,
};

static const s16 sCornellClothPinnedB[] = {
    1, 2, 5, 7, 10, 11, 12, -32768,
};

static u32 sCornellClothDlSetupB[] = {
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06000000U,
    0xF5500000U, 0x07098260U, 0xE6000000U, 0x00000000U,
    0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU,
    0xFD100000U, 0x06005000U, 0xE8000000U, 0x00000000U,
    0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U,
    0xDF000000U, 0x00000000U,
};

static u32 sCornellClothDlDrawB0[] = {
    0x06040200U, 0x000A0806U, 0x06100E0CU, 0x00161412U,
    0x06080A12U, 0x0018040CU, 0x060E101AU, 0x001C1214U,
    0x0616120AU, 0x00180C0EU, 0x06000C04U, 0x001E0608U,
    0x06201A10U, 0x00262422U, 0x062C2A28U, 0x0032302EU,
    0x06342E30U, 0x002A3836U, 0x063E3C3AU, 0x00303C34U,
    0xDF000000U, 0x00000000U,
};

static u32 sCornellClothDlDrawB1[] = {
    0x06040200U, 0x000A0806U, 0x06100E0CU, 0x0014120CU,
    0x06040A02U, 0x00160002U, 0xDF000000U, 0x00000000U,
};

static s8 sCornellClothTriggerB = 1;

static const CornellClothParams sCornellClothParamsB = {
    1,
    0,
    { 0.0f, -60.0f, 0.0f },
    { 3.0f, 3.0f, 3.0f },
    0,
    0,
    0x00008000U,
    sCornellClothPinnedB,
};

static u32 *sCornellClothSetupListB[] = {
    sCornellClothDlSetupB,
    NULL,
};

static u32 *sCornellClothDrawListB[] = {
    sCornellClothDlDrawB0,
    sCornellClothDlDrawB1,
    NULL,
};

static s32 sCornellClothAttrB[] = { 32, 12, 255 };

static const CornellClothWeight sCornellClothWeightsC[] = {
    { 0x07U, 0x01U, 0x0000U, 1.0f },
    { 0x07U, 0x02U, 0x0000U, 1.0f },
    { 0x01U, 0x05U, 0x0000U, 1.0f },
    { 0x02U, 0x00U, 0x0000U, 1.0f },
    { 0xFFU, 0xFFU, 0x0000U, 255.0f },
};

static const u16 sCornellClothEdgesC[] = {
    0x0104U, 0x0206U, 0x0508U, 0x0003U, 0xFFFFU,
};

static const s16 sCornellClothPinnedC[] = {
    0, 1, 2, 5, -32768,
};

static u32 sCornellClothDlSetupC[] = {
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06001400U,
    0xF5500000U, 0x07098250U, 0xE6000000U, 0x00000000U,
    0xF3000000U, 0x071FF400U, 0xE7000000U, 0x00000000U,
    0xF5400400U, 0x00098250U, 0xF2000000U, 0x0007C0FCU,
    0xFD100000U, 0x06005060U, 0xE8000000U, 0x00000000U,
    0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U,
    0xFA000000U, 0x999999FFU, 0xDF000000U, 0x00000000U,
};

static u32 sCornellClothDlDrawC[] = {
    0x06040200U, 0x000A0806U, 0x060C0608U, 0x000E0C08U,
    0x06100002U, 0x00120204U, 0xDF000000U, 0x00000000U,
};

static s8 sCornellClothTriggerC = 1;

static const CornellClothParams sCornellClothParamsC = {
    1,
    0,
    { 20.0f, 220.0f, -130.0f },
    { 0.0f, 2.0f, 4.0f },
    0,
    0,
    0x00008000U,
    sCornellClothPinnedC,
};

static u32 *sCornellClothSetupListC[] = {
    sCornellClothDlSetupC,
    NULL,
};

static u32 *sCornellClothDrawListC[] = {
    sCornellClothDlDrawC,
    NULL,
};

static s32 sCornellClothAttrC[] = { 32, 12, 255 };

static const CornellClothWeight sCornellClothWeightsD[] = {
    { 0x02U, 0x00U, 0x0000U, 1.0f },
    { 0x02U, 0x01U, 0x0000U, 1.0f },
    { 0x00U, 0x04U, 0x0000U, 1.0f },
    { 0x01U, 0x07U, 0x0000U, 1.0f },
    { 0xFFU, 0xFFU, 0x0000U, 255.0f },
};

static const u16 sCornellClothEdgesD[] = {
    0x0005U, 0x0103U, 0x0406U, 0x0708U, 0xFFFFU,
};

static const s16 sCornellClothPinnedD[] = {
    0, 1, 4, 7, -32768,
};

static u32 sCornellClothDlSetupD[] = {
    0xE7000000U, 0x00000000U, 0xDF000000U, 0x00000000U,
};

static u32 sCornellClothDlDrawD[] = {
    0x06040200U, 0x000A0806U, 0x0600020CU, 0x000E0608U,
    0x06100C02U, 0x00120A06U, 0xDF000000U, 0x00000000U,
};

static s8 sCornellClothTriggerD = 1;

static const CornellClothParams sCornellClothParamsD = {
    1,
    0,
    { 0.0f, 170.0f, 130.0f },
    { 1.0f, 2.0f, 4.0f },
    0,
    0,
    0x00009000U,
    sCornellClothPinnedD,
};

static u32 *sCornellClothSetupListD[] = {
    sCornellClothDlSetupD,
    NULL,
};

static u32 *sCornellClothDrawListD[] = {
    sCornellClothDlDrawD,
    NULL,
};

static s32 sCornellClothAttrD[] = { 32, 12, 255 };

static f32 CornellCloth_ReadStateFloat4(void) {
    f32 val = 0.0f;

    memcpy(&val, &gGameState.state_field_0004, sizeof(val));
    return val;
}

static f32 CornellCloth_ReadStateFloat8(void) {
    f32 val = 0.0f;

    memcpy(&val, &gGameState.state_field_0008, sizeof(val));
    return val;
}

static s32 CornellCloth_FloatBits(f32 val) {
    s32 bits = 0;

    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

static void CornellCloth_CallArchiveCallback(void *node) {
    s32 arg = 0;

    memcpy(&arg, &node, sizeof(arg));
    Archive_Leaf_0014(arg);
}

static void CornellCloth_UpdateTrigger(s8 *trigger) {
    s16 input_val = 0;

    if (gGameState.state_field_2878 == 1) {
        *trigger = 0;
    } else if (gGameState.state_field_2878 == 0) {
        memcpy(&input_val, gGameState.state_field_2960, sizeof(input_val));
        if (*trigger == 0) {
            if (input_val < 0) {
                *trigger = 1;
            }
        } else if (*trigger == 1) {
            if (input_val >= 0) {
                *trigger = 2;
            }
        }
    }
}

static void CornellCloth_SetupCommon(
    void *node,
    const CornellClothParams *template_params,
    const CornellClothWeight *weights,
    const u16 *edges,
    u32 seg_offset,
    s32 param_a,
    s32 param_b
) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellClothParams local_params = *template_params;
    f32 dt = CornellCloth_ReadStateFloat4() / CornellCloth_ReadStateFloat8();
    u32 tex_addr;
    void *tex_ptr = NULL;

    local_params.step_scale = (s16)(dt * 2048.0f);
    cloth->weights = weights;
    cloth->edges = edges;
    tex_addr = (u32)gGameState.state_field_0704 + (seg_offset & 0x00FFFFFFU);
    cloth->seg_addr = tex_addr;
    memcpy(&tex_ptr, &tex_addr, sizeof(tex_addr));
    if (UiSprite_Step_0042(obj, cloth, tex_ptr, param_a, param_b) == NULL) {
        obj->destroy_cb(obj);
        return;
    }
    UiSprite_Leaf_0051(&cloth->params, &local_params);
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
}

static void CornellCloth_ApplyWindAndCheck(void *node, CornellBoneNode *bone, s32 sprite_kind) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    Vec3f pos_out;
    Vec3f vel_out;

    CoreObj_Math_0090(&bone->world_offset, &pos_out, &vel_out);
    if ((vel_out.x != 0.0f) && (vel_out.y != 0.0f) && (vel_out.z != 0.0f)) {
        UiSprite_Step_0066(cloth, sprite_kind, bone);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void CharCornellB_Leaf_0106(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *target = obj->bone_root->child->child->next->next->next->next->next;
    s16 depth;
    CornellClothStateSlot *slot;

    target->sprite_handle = UiSprite_Step_0057(obj->cloth, 0xA, sCornellClothDlEmptyA, sCornellClothDlPrimA);
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    slot = &obj->state_slots[depth];
    slot->phase += 1;
    if (slot->handler_index == 0) {
        CharCornellB_Math_0107(obj);
    }
    obj->state_depth -= 1;
}

void CharCornellB_Math_0107(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellBoneNode *target = obj->bone_root->child->child->next->next->next->next->next;
    f32 mtx_a[16];
    f32 mtx_b[16];
    Vec3f pos_a;
    Vec3f pos_b;
    f32 dt = CornellCloth_ReadStateFloat4() / CornellCloth_ReadStateFloat8();

    UiSprite_Leaf_0052(
        cloth,
        CornellCloth_FloatBits(3.0f),
        CornellCloth_FloatBits(3.0f),
        CornellCloth_FloatBits(6.0f),
        (s32)(dt * 704.0f)
    );
    UiSprite_Math_0050(cloth, target, 1, mtx_b, mtx_a, &pos_b);
    if ((cloth->flags & 0x8000U) && (cloth->flags & 0x1000U)) {
        UiSprite_Step_0039(cloth);
    } else {
        UiSprite_Math_0062(cloth, &cloth->params, CornellCloth_FloatBits(0.5f), &pos_b);
        CharCornellB_Leaf_0108(obj);
    }
    UiSprite_Step_0065(cloth, 1, &pos_a, mtx_b);
}

void CharCornellB_Leaf_0108(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellClothVertex *verts = cloth->buffers->vtx_buf[gWorkMem_0400];

    UiSprite_Leaf_0091(1, 2, verts, 3, -150.0f);
    UiSprite_Leaf_0091(1, 2, verts, 0, -150.0f);
    UiSprite_Leaf_0091(1, 2, verts, 2, -150.0f);
    UiSprite_Leaf_0091(1, 2, verts, 1, -150.0f);
}

void *CharCornellB_Leaf_0109(void *node) {
    CornellClothObject *obj = node;
    s16 depth;
    CornellClothStateSlot *slot;

    CornellCloth_UpdateTrigger(&sCornellClothTriggerB);
    if (sCornellClothTriggerB == 2) {
        depth = obj->state_depth + 1;
        obj->state_depth = depth;
        slot = &obj->state_slots[depth];
        slot->phase += 1;
        switch (slot->handler_index) {
            case CORNELL_CLOTH_STAGE_0:
                UiSprite_Leaf_0078(obj);
                break;
            case CORNELL_CLOTH_STAGE_1:
                CharCornellB_Leaf_0110(obj);
                break;
            case CORNELL_CLOTH_STAGE_2:
                CharCornellB_Math_0111(obj);
                break;
            case CORNELL_CLOTH_STAGE_3:
                CharCornellB_Leaf_0112(obj);
                break;
            case CORNELL_CLOTH_STAGE_4:
                CornellCloth_CallArchiveCallback(obj);
                break;
            default:
                break;
        }
        obj->state_depth -= 1;
    }
    return NULL;
}

void CharCornellB_Leaf_0110(void *node) {
    CornellCloth_SetupCommon(
        node,
        &sCornellClothParamsB,
        sCornellClothWeightsB,
        sCornellClothEdgesB,
        CVL_SEG06_OFF_006C20,
        0x2C0,
        0x38
    );
}

void CharCornellB_Math_0111(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellBoneNode *bone = obj->bone_root->child->child->next->next->next->next->next->next;
    Vec3f unused_vec;
    Vec3f delta;

    CoreObj_Math_0090(&bone->world_offset, &unused_vec, &delta);
    if ((delta.x != 0.0f) && (delta.y != 0.0f) && (delta.z != 0.0f)) {
        UiSprite_Step_0066(cloth, 6, bone);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void CharCornellB_Leaf_0112(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *target = obj->bone_root->child->child->next->next->next->next->next->next;
    s16 depth;
    CornellClothStateSlot *slot;

    target->sprite_handle = UiSprite_Leaf_0081(
        obj->cloth,
        sCornellClothSetupListB,
        sCornellClothDrawListB,
        sCornellClothAttrB
    );
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    slot = &obj->state_slots[depth];
    slot->phase += 1;
    if (slot->handler_index == 0) {
        CharCornellB_Step_0113(obj);
    }
    obj->state_depth -= 1;
}

void CharCornellB_Step_0113(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellBoneNode *bone = obj->bone_root->child->child->next->next->next->next->next->next;
    f32 mtx_a[16];
    f32 mtx_b[16];
    Vec3f vec;

    UiSprite_Step_0048(mtx_b, mtx_a, bone);
    if ((cloth->flags & 0x8000U) && (cloth->flags & 0x1000U)) {
        UiSprite_Leaf_0083(cloth);
    } else {
        UiSprite_Leaf_0084(cloth, bone, 6, mtx_b, mtx_a, &vec);
        UiSprite_Leaf_0085(cloth, CornellCloth_FloatBits(0.5f), &vec);
        CharCornellB_Leaf_0114(obj);
        UiSprite_Leaf_0088(cloth);
        CharCornellB_Leaf_0115(obj);
        UiSprite_Leaf_0086(cloth);
        UiSprite_Leaf_0043(cloth);
    }
    UiSprite_Leaf_0089(cloth, 6, mtx_b);
}

s32 CharCornellB_Leaf_0114(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    f32 dt = CornellCloth_ReadStateFloat4() / CornellCloth_ReadStateFloat8();

    UiSprite_Leaf_0052(
        cloth,
        CornellCloth_FloatBits(3.0f),
        CornellCloth_FloatBits(3.0f),
        CornellCloth_FloatBits(3.0f),
        (s32)(dt * 1024.0f)
    );
    UiSprite_Leaf_0087(cloth, &cloth->params);
    return 0;
}

s32 CharCornellB_Leaf_0115(void *node) {
    CornellClothObject *obj = node;
    CornellClothVertex *verts = obj->cloth->buffers->vtx_buf[gWorkMem_0400];
    CornellBoneNode *bone1;
    CornellBoneNode *bone2;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s32 updated = 0;

    UiSprite_Leaf_0091(0, 0, verts, 1, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 2, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 5, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 7, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 10, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 11, 240.0f);
    UiSprite_Leaf_0091(0, 0, verts, 12, 240.0f);
    UiSprite_Leaf_0091(1, 1, verts, 1, -70.0f);
    UiSprite_Leaf_0091(1, 1, verts, 2, -60.0f);
    UiSprite_Leaf_0091(1, 1, verts, 5, -60.0f);
    UiSprite_Leaf_0091(0, 1, verts, 7, 60.0f);
    UiSprite_Leaf_0091(0, 1, verts, 10, 60.0f);
    UiSprite_Leaf_0091(0, 2, verts, 2, 100.0f);
    UiSprite_Leaf_0091(0, 2, verts, 12, 130.0f);
    UiSprite_Leaf_0091(0, 2, verts, 7, 50.0f);
    UiSprite_Leaf_0091(1, 2, verts, 5, -100.0f);
    UiSprite_Leaf_0091(1, 2, verts, 11, -130.0f);
    UiSprite_Leaf_0091(1, 2, verts, 10, -50.0f);

    verts = obj->cloth->buffers->vtx_buf[gWorkMem_0400];
    bone1 = obj->bone_root->child->child->next;
    pos_x = (coss((u16)bone1->rot_angle) / 32768.0f) * 220.0f;
    pos_y = (sins((u16)bone1->rot_angle) / 32768.0f) * 220.0f;
    pos_z = 0.0f;
    if (bone1->rot_angle < 0) {
        if (bone1->rot_angle >= -0x445B) {
            pos_x += 130.0f;
            pos_y += -50.0f;
            pos_z += 190.0f;
            if (bone1->rot_angle >= -0x1FFF) {
                if (pos_y < (f32)verts[2].y) {
                    updated = 1;
                    verts[2].y = (s16)pos_y;
                    verts[2].z = (s16)pos_z;
                }
            } else if (pos_x < (f32)verts[2].x) {
                updated = 1;
                verts[2].x = (s16)pos_x;
                verts[2].y = (s16)pos_y;
                verts[2].z = (s16)pos_z;
            }
        } else {
            pos_x += 130.0f;
            pos_y += -50.0f;
            pos_z += 190.0f;
            updated = 1;
            verts[2].x = (s16)pos_x;
            verts[2].y = (s16)pos_y;
            verts[2].z = (s16)pos_z;
        }
    }

    bone2 = obj->bone_root->child->child->next->next;
    pos_x = (coss((u16)bone2->rot_angle) / 32768.0f) * 220.0f;
    pos_y = (sins((u16)bone2->rot_angle) / 32768.0f) * 220.0f;
    pos_z = 0.0f;
    if (bone2->rot_angle < 0) {
        if (bone2->rot_angle >= -0x445B) {
            pos_x += 130.0f;
            pos_y += -50.0f;
            pos_z += -190.0f;
            if (bone2->rot_angle >= -0x1FFF) {
                if (pos_y < (f32)verts[5].y) {
                    updated = 1;
                    verts[5].y = (s16)pos_y;
                    verts[5].z = (s16)pos_z;
                }
            } else if (pos_x < (f32)verts[5].x) {
                updated = 1;
                verts[5].x = (s16)pos_x;
                verts[5].y = (s16)pos_y;
                verts[5].z = (s16)pos_z;
            }
        } else {
            pos_x += 130.0f;
            pos_y += -50.0f;
            pos_z += -190.0f;
            updated = 1;
            verts[5].x = (s16)pos_x;
            verts[5].y = (s16)pos_y;
            verts[5].z = (s16)pos_z;
        }
    }

    if (updated != 0) {
        bone1 = obj->bone_root->child->child->next;
        if (bone1->rot_angle < bone1->next->rot_angle) {
            verts[1].z = 0;
            verts[1].x = verts[2].x - 20;
            verts[1].y = verts[2].y;
        } else {
            verts[1].z = 0;
            verts[1].x = verts[5].x - 20;
            verts[1].y = verts[5].y;
        }
    }
    return 0;
}

void *CharCornellB_Leaf_0116(void *node) {
    CornellClothObject *obj = node;
    s16 depth;
    CornellClothStateSlot *slot;

    CornellCloth_UpdateTrigger(&sCornellClothTriggerC);
    if (sCornellClothTriggerC == 2) {
        depth = obj->state_depth + 1;
        obj->state_depth = depth;
        slot = &obj->state_slots[depth];
        slot->phase += 1;
        switch (slot->handler_index) {
            case CORNELL_CLOTH_STAGE_0:
                UiSprite_Leaf_0078(obj);
                break;
            case CORNELL_CLOTH_STAGE_1:
                CharCornellB_Leaf_0117(obj);
                break;
            case CORNELL_CLOTH_STAGE_2:
                CharCornellB_Math_0118(obj);
                break;
            case CORNELL_CLOTH_STAGE_3:
                CharCornellB_Leaf_0119(obj);
                break;
            case CORNELL_CLOTH_STAGE_4:
                CornellCloth_CallArchiveCallback(obj);
                break;
            default:
                break;
        }
        obj->state_depth -= 1;
    }
    return NULL;
}

void CharCornellB_Leaf_0117(void *node) {
    CornellCloth_SetupCommon(
        node,
        &sCornellClothParamsC,
        sCornellClothWeightsC,
        sCornellClothEdgesC,
        CVL_SEG06_OFF_0067A0,
        0xA0,
        0x20
    );
}

void CharCornellB_Math_0118(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *bone = obj->bone_root->child->child->child->next->next->next;

    CornellCloth_ApplyWindAndCheck(obj, bone, 7);
}

void CharCornellB_Leaf_0119(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *target = obj->bone_root->child->child->child->next->next->next;
    s16 depth;
    CornellClothStateSlot *slot;

    target->sprite_handle = UiSprite_Leaf_0081(
        obj->cloth,
        sCornellClothSetupListC,
        sCornellClothDrawListC,
        sCornellClothAttrC
    );
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    slot = &obj->state_slots[depth];
    slot->phase += 1;
    if (slot->handler_index == 0) {
        CharCornellB_Step_0120(obj);
    }
    obj->state_depth -= 1;
}

void CharCornellB_Step_0120(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellBoneNode *bone = obj->bone_root->child->child->child->next->next->next;
    f32 mtx_a[16];
    f32 mtx_b[16];
    Vec3f vec;

    UiSprite_Step_0048(mtx_b, mtx_a, bone);
    if ((cloth->flags & 0x8000U) && (cloth->flags & 0x1000U)) {
        UiSprite_Leaf_0083(cloth);
    } else {
        UiSprite_Leaf_0084(cloth, bone, 7, mtx_b, mtx_a, &vec);
        UiSprite_Leaf_0085(cloth, CornellCloth_FloatBits(0.5f), &vec);
        CharCornellB_Leaf_0121(obj);
        UiSprite_Leaf_0088(cloth);
        if (gWorkMem_0494 != 0x2D) {
            CharCornellB_Leaf_0122(obj);
        }
        UiSprite_Leaf_0086(cloth);
        UiSprite_Leaf_0043(cloth);
    }
    UiSprite_Leaf_0089(cloth, 7, mtx_b);
}

s32 CharCornellB_Leaf_0121(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    f32 dt = CornellCloth_ReadStateFloat4() / CornellCloth_ReadStateFloat8();

    UiSprite_Leaf_0052(
        cloth,
        0,
        CornellCloth_FloatBits(2.0f),
        CornellCloth_FloatBits(4.0f),
        (s32)(dt * 1024.0f)
    );
    UiSprite_Leaf_0087(cloth, &cloth->params);
    return 0;
}

s32 CharCornellB_Leaf_0122(void *node) {
    CornellClothObject *obj = node;
    CornellClothVertex *verts = obj->cloth->buffers->vtx_buf[gWorkMem_0400];
    CornellBoneNode *bone;
    s16 angle_a;
    s16 angle_b;
    s16 min_angle;
    u16 angle_u;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s32 updated = 0;

    UiSprite_Leaf_0091(0, 1, verts, 0, 180.0f);
    UiSprite_Leaf_0091(0, 1, verts, 1, 100.0f);
    UiSprite_Leaf_0091(0, 1, verts, 2, 100.0f);
    UiSprite_Leaf_0091(0, 1, verts, 5, 190.0f);

    verts = obj->cloth->buffers->vtx_buf[gWorkMem_0400];
    bone = obj->bone_root->child->child->next;
    angle_a = bone->rot_angle;
    angle_b = bone->next->rot_angle;
    min_angle = (angle_a < angle_b) ? angle_a : angle_b;
    angle_u = (u16)min_angle;
    pos_x = -(coss(angle_u) / 32768.0f) * 220.0f;
    pos_y = -(sins(angle_u) / 32768.0f) * 220.0f;
    pos_z = 0.0f;

    if (min_angle < 0) {
        if (min_angle >= -0x445B) {
            pos_x += 30.0f;
            pos_y += 100.0f;
            pos_z += 90.0f;
            if (verts[0].x < verts[1].x) {
                if (min_angle >= -0x1FFF) {
                    if ((f32)verts[0].y < pos_y) {
                        updated = 1;
                        verts[0].y = (s16)pos_y;
                    }
                } else if ((f32)verts[0].x < pos_x) {
                    updated = 1;
                    verts[0].x = (s16)pos_x;
                    verts[0].y = (s16)pos_y;
                }
            }
        } else {
            pos_x += 30.0f;
            pos_y += 100.0f;
            pos_z += 90.0f;
            updated = 1;
            verts[0].x = (s16)pos_x;
            verts[0].y = (s16)pos_y;
            verts[1].x += 20;
            verts[1].y += 50;
            verts[2].x += 20;
            verts[0].z = (s16)pos_z;
            verts[2].y += 50;
        }
    }

    if (updated != 0) {
        verts[5].z = verts[0].z - 50;
        verts[5].x = verts[0].x;
        verts[5].y = verts[0].y;
    }
    return 0;
}

void *CharCornellB_Leaf_0123(void *node) {
    CornellClothObject *obj = node;
    s16 depth;
    CornellClothStateSlot *slot;

    CornellCloth_UpdateTrigger(&sCornellClothTriggerD);
    if (sCornellClothTriggerD == 2) {
        depth = obj->state_depth + 1;
        obj->state_depth = depth;
        slot = &obj->state_slots[depth];
        slot->phase += 1;
        switch (slot->handler_index) {
            case CORNELL_CLOTH_STAGE_0:
                UiSprite_Leaf_0078(obj);
                break;
            case CORNELL_CLOTH_STAGE_1:
                CharCornellB_Leaf_0124(obj);
                break;
            case CORNELL_CLOTH_STAGE_2:
                CharCornellB_Math_0125(obj);
                break;
            case CORNELL_CLOTH_STAGE_3:
                CharCornellB_Leaf_0126(obj);
                break;
            case CORNELL_CLOTH_STAGE_4:
                CornellCloth_CallArchiveCallback(obj);
                break;
            default:
                break;
        }
        obj->state_depth -= 1;
    }
    return NULL;
}

void CharCornellB_Leaf_0124(void *node) {
    CornellCloth_SetupCommon(
        node,
        &sCornellClothParamsD,
        sCornellClothWeightsD,
        sCornellClothEdgesD,
        CVL_SEG06_OFF_006840,
        0xA0,
        0x20
    );
}

void CharCornellB_Math_0125(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *bone = obj->bone_root->child->child->child->next->next->next->next;

    CornellCloth_ApplyWindAndCheck(obj, bone, 2);
}

void CharCornellB_Leaf_0126(void *node) {
    CornellClothObject *obj = node;
    CornellBoneNode *target = obj->bone_root->child->child->child->next->next->next->next;
    s16 depth;
    CornellClothStateSlot *slot;

    target->sprite_handle = UiSprite_Leaf_0081(
        obj->cloth,
        sCornellClothSetupListD,
        sCornellClothDrawListD,
        sCornellClothAttrD
    );
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    slot = &obj->state_slots[depth];
    slot->phase += 1;
    if (slot->handler_index == 0) {
        CharCornellB_Step_0127(obj);
    }
    obj->state_depth -= 1;
}

void CharCornellB_Step_0127(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    CornellBoneNode *bone = obj->bone_root->child->child->child->next->next->next->next;
    f32 mtx_a[16];
    f32 mtx_b[16];
    Vec3f vec;

    UiSprite_Step_0048(mtx_b, mtx_a, bone);
    if ((cloth->flags & 0x8000U) && (cloth->flags & 0x1000U)) {
        UiSprite_Leaf_0083(cloth);
    } else {
        UiSprite_Leaf_0084(cloth, bone, 2, mtx_b, mtx_a, &vec);
        UiSprite_Leaf_0085(cloth, CornellCloth_FloatBits(0.5f), &vec);
        CharCornellB_Leaf_0128(obj);
        UiSprite_Leaf_0088(cloth);
        if (gWorkMem_0494 != 0x2D) {
            CharCornellB_Leaf_0129(obj);
        }
        UiSprite_Leaf_0086(cloth);
        UiSprite_Leaf_0043(cloth);
    }
    UiSprite_Leaf_0089(cloth, 2, mtx_b);
}

s32 CharCornellB_Leaf_0128(void *node) {
    CornellClothObject *obj = node;
    CornellClothSim *cloth = obj->cloth;
    f32 dt = CornellCloth_ReadStateFloat4() / CornellCloth_ReadStateFloat8();

    UiSprite_Leaf_0052(
        cloth,
        CornellCloth_FloatBits(1.0f),
        CornellCloth_FloatBits(2.0f),
        CornellCloth_FloatBits(4.0f),
        (s32)(dt * 960.0f)
    );
    UiSprite_Leaf_0087(cloth, &cloth->params);
    return 0;
}
