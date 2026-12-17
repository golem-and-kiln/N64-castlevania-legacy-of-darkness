/* Cornell B attack/combo state machine, camera targeting, and special effect handlers. */

#include "game_api.h"
#include "characters/char_cornell_b_beta.h"

static s16 sVfxStepTimer = 0;
static u16 *sFlagPtrA = NULL;
static u16 *sFlagPtrB = NULL;
static u32 sModelOriginA = 0;
static s16 sBlendTimer = 0;
static s16 sAttackTimer = 0;
static f32 sBlendRatio = 0.0f;
static s32 sSavedStateFlag = 0;
static s16 sAudioTrackList[] = { 0x03F5, 0x03F7, 0x040A, 0x03F5, 0x0323, 0 };
static u32 sModelOriginB = 0;

static const s16 sComboTimingTable[2][4][3] = {
    {
        { 6, 8, 10 },
        { 6, -1, -1 },
        { 6, 8, -1 },
        { 6, 8, -1 },
    },
    {
        { 2, 4, 6 },
        { 2, -1, -1 },
        { 2, 4, -1 },
        { 2, 4, -1 },
    },
};

static s32 sAttackInputCount = 0;
static const s16 sSubAttackObjIds[4] = { 0x00A3, 0x00A4, 0x00A5, 0x00A6 };
static s32 sLoadStartFrame = 0;

static void CornellB_DispatchPhaseA(u8 phase, void *node) {
    switch (phase) {
        case CORNELL_B_PHASE_A_0:
            CharCornellB_Leaf_0045(node);
            break;
        case CORNELL_B_PHASE_A_1:
            CharCornellB_Step_0046(node);
            break;
        case CORNELL_B_PHASE_A_2:
            CharCornellB_Math_0047(node);
            break;
        case CORNELL_B_PHASE_A_3:
            CharCornellB_Math_0048(node);
            break;
        case CORNELL_B_PHASE_A_4:
            CharCornellB_Math_0049(node);
            break;
        default:
            break;
    }
}

static void CornellB_DispatchPhaseB(u8 phase, void *node) {
    switch (phase) {
        case CORNELL_B_PHASE_B_0:
            CharCornellB_Leaf_0055(node);
            break;
        case CORNELL_B_PHASE_B_1:
            CharCornellB_Step_0056(node);
            break;
        case CORNELL_B_PHASE_B_2:
            CharCornellB_Step_0057(node);
            break;
        case CORNELL_B_PHASE_B_3:
            CharCornellB_Leaf_0058(node);
            break;
        default:
            break;
    }
}

static void CornellB_DispatchPhaseC(u8 phase, void *node) {
    switch (phase) {
        case CORNELL_B_PHASE_C_0:
            CharCornellB_Math_0060(node);
            break;
        case CORNELL_B_PHASE_C_1:
            CharCornellB_Math_0061(node);
            break;
        case CORNELL_B_PHASE_C_2:
            CharCornellB_Math_0062(node);
            break;
        case CORNELL_B_PHASE_C_3:
            CharCornellB_Math_0063(node);
            break;
        case CORNELL_B_PHASE_C_4:
            CharCornellB_Step_0064(node);
            break;
        case CORNELL_B_PHASE_C_5:
            CharCornellB_Math_0065(node);
            break;
        case CORNELL_B_PHASE_C_6:
            CharCornellB_Math_0066(node);
            break;
        case CORNELL_B_PHASE_C_7:
            CharCornellB_Math_0067(node);
            break;
        case CORNELL_B_PHASE_C_8:
            CharCornellB_Math_0086(node);
            break;
        case CORNELL_B_PHASE_C_9:
            CharCornellB_Leaf_0088(node);
            break;
        default:
            break;
    }
}

static CornellBModelNode *CornellB_GetPlayerModel(void) {
    CornellBModelNode *model = NULL;
    memcpy(&model, &gWorkMem_0460, sizeof(model) < sizeof(gWorkMem_0460) ? sizeof(model) : sizeof(gWorkMem_0460));
    return model;
}

static CornellBPlayerWork *CornellB_GetPlayerWork(void) {
    CornellBPlayerWork *work = NULL;
    memcpy(&work, &gWorkMem_0462, sizeof(work) < sizeof(gWorkMem_0462) ? sizeof(work) : sizeof(gWorkMem_0462));
    return work;
}

static void *CornellB_GetCamObj(void) {
    void *cam = NULL;
    memcpy(&cam, &gGameState.state_field_295C, sizeof(cam) < sizeof(gGameState.state_field_295C) ? sizeof(cam) : sizeof(gGameState.state_field_295C));
    return cam;
}

s32 CharCornellB_Math_0042(void *node) {
    CornellBObj *obj = node;
    CornellBModelNode *model = obj->model;
    CornellBModelNode *sub_model;
    CornellBModelNode *player_model;
    CornellBModelNode *cam_target;
    CornellBModelNode *hand_mtx;
    CornellBModelNode *hand_mtx_sub;
    Vec3f *resolved;
    Vec3f offset;
    Vec3f rand_off;
    f32 dist;
    f32 dist2;
    u32 target_flags = 0;

    resolved = TransformNode_ResolveBuffer(&gWorkMem_0162);
    memcpy(&target_flags, &gWorkMem_0162, sizeof(target_flags));
    if ((target_flags >> 29) != 0) {
        void *cam_raw = gGameState.state_field_2960;
        player_model = CornellB_GetPlayerModel();
        offset.x = resolved->x - player_model->pos.x;
        offset.y = resolved->y - player_model->pos.y;
        offset.z = resolved->z - player_model->pos.z;
        GfxModel_Math_0019(&offset, &offset, 0, 0x471C, -0x471C, &sModelOriginA, sVfxStepTimer);
        cam_target = cam_raw;
        offset.x += cam_target->pos.x;
        offset.y += cam_target->pos.y;
        offset.z += cam_target->pos.z;
        GfxModel_Math_0021(CornellB_GetCamObj(), &offset, 0.0f, NULL);
    }

    player_model = CornellB_GetPlayerModel();
    hand_mtx = player_model->first_child->first_child->first_child->next_sibling->first_child->first_child;
    CoreMath_Step_0098(hand_mtx);
    dist = (f32)(model->scale.x * 350.0);
    offset.x = hand_mtx->mtx_axis_x.x * dist;
    offset.y = hand_mtx->mtx_axis_x.y * dist;
    offset.z = hand_mtx->mtx_axis_x.z * dist;
    model->pos.x = offset.x + hand_mtx->mtx_trans.x;
    model->pos.y = offset.y + hand_mtx->mtx_trans.y;
    model->pos.z = offset.z + hand_mtx->mtx_trans.z;

    rand_off.x = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.1) * hand_mtx->mtx_axis_y.x + hand_mtx->mtx_axis_z.x;
    rand_off.y = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.1) * hand_mtx->mtx_axis_y.y + hand_mtx->mtx_axis_z.y;
    rand_off.z = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.1) * hand_mtx->mtx_axis_y.z + hand_mtx->mtx_axis_z.z;
    CoreMath_Math_0003(model, model->rot_y, rand_off.x, rand_off.y, rand_off.z);
    model->rot_y += 0x1000;
    model->color_a = (gGameState.state_field_052C & 1) ? 0x80 : 0xF0;

    {
        void *cam_raw = gGameState.state_field_2960;
        cam_target = cam_raw;
    }
    hand_mtx_sub = cam_target->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
    CoreMath_Step_0098(hand_mtx_sub);
    sub_model = model->first_child;
    dist2 = (f32)(sub_model->scale.x * 350.0);
    offset.x = hand_mtx_sub->mtx_axis_x.x * dist2;
    offset.y = hand_mtx_sub->mtx_axis_x.y * dist2;
    offset.z = hand_mtx_sub->mtx_axis_x.z * dist2;
    sub_model->pos.x = offset.x + hand_mtx_sub->mtx_trans.x;
    sub_model->pos.y = offset.y + hand_mtx_sub->mtx_trans.y;
    sub_model->pos.z = offset.z + hand_mtx_sub->mtx_trans.z;

    rand_off.x = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.4) * hand_mtx_sub->mtx_axis_y.x + hand_mtx_sub->mtx_axis_z.x;
    rand_off.y = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.4) * hand_mtx_sub->mtx_axis_y.y + hand_mtx_sub->mtx_axis_z.y;
    rand_off.z = (f32)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 0.4) * hand_mtx_sub->mtx_axis_y.z + hand_mtx_sub->mtx_axis_z.z;
    CoreMath_Math_0003(sub_model, sub_model->rot_y, rand_off.x, rand_off.y, rand_off.z);
    sub_model->rot_y += 0x1000;
    sub_model->color_a = (gWorkMem_0421 & 1) ? 0x80 : 0xF0;

    return CharCornellB_Leaf_0043(node);
}

s32 CharCornellB_Leaf_0043(void *node) {
    CornellBPlayerWork *player = CornellB_GetPlayerWork();
    s16 prev_step;

    (void)node;
    if (sVfxStepTimer == 2) {
        *sFlagPtrA |= 0x500;
        if (!(player->weapon_slots[player->weapon_slots[0].index].flags & 0x40000000U)) {
            *sFlagPtrB |= 0x500;
        }
    }
    if (sVfxStepTimer == 0xF) {
        *sFlagPtrA &= 0xFAFF;
        *sFlagPtrB &= 0xFAFF;
    }
    prev_step = sVfxStepTimer;
    sVfxStepTimer += 1;
    return prev_step;
}

s32 CharCornellB_Leaf_0044(void *node) {
    CornellBObj *obj = node;

    if (obj->flags & 0x1000) {
        CornellBPlayerWork *pw = NULL;
        memcpy(&pw, &gGameState.state_field_2968, sizeof(pw) < sizeof(gGameState.state_field_2968) ? sizeof(pw) : sizeof(gGameState.state_field_2968));
        if (pw->flags_2C8 & 0x80000000U) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sSavedStateFlag == 0) {
                sSavedStateFlag = gGameState.state_field_2BC8;
                sBlendTimer = 0;
                CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
            }
            return 0;
        }
        if (sSavedStateFlag != 0) {
            sSavedStateFlag = 0;
        }
    }

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth * 2] += 1;
    CornellB_DispatchPhaseA(obj->state_stack[obj->state_depth * 2 + 1], obj);
    obj->state_depth -= 1;
    return 0;
}

void *CharCornellB_Leaf_0045(void *node) {
    CornellBObj *obj = node;

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    obj->state_stack[obj->state_depth * 2] += 1;
    CornellB_DispatchPhaseA(obj->state_stack[obj->state_depth * 2 + 1], obj);
    return NULL;
}

void *CharCornellB_Step_0046(void *node) {
    CornellBObj *obj = node;
    CornellBPlayerWork *pw = CornellB_GetPlayerWork();

    if (pw->action_flags & 2) {
        sAttackTimer = 0;
        pw->effect_flags |= 0x20000000U;
        CoreObj_Leaf_0011(pw->anim_data, &gWorkMem_0164, 0x24);
        Audio_TriggerIndexedEntry(sAudioTrackList, 0);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        obj->state_stack[obj->state_depth * 2] += 1;
        CornellB_DispatchPhaseA(obj->state_stack[obj->state_depth * 2 + 1], obj);
    }
    return NULL;
}

void CharCornellB_Math_0047(void *node) {
    CornellBObj *obj = node;
    CornellBPlayerWork *pw = CornellB_GetPlayerWork();
    f32 ratio;
    u32 target_flags = 0;

    CharCornellB_Step_0050(0);
    sBlendTimer += 1;
    ratio = (f32)((f64)sBlendTimer / 5.0);
    if ((f64)ratio > 1.0) {
        ratio = 1.0f;
    }
    if ((f64)ratio == 1.0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    memcpy(&target_flags, &gWorkMem_0164, sizeof(target_flags));
    if ((pw->status_flags & 0x10) && ((target_flags >> 29) != 0) && !(pw->action_flags & 0x40)) {
        Vec3f *resolved = TransformNode_ResolveBuffer(&gWorkMem_0164);
        CornellBModelNode *pm = CornellB_GetPlayerModel();
        f32 dx = resolved->x - pm->pos.x;
        f32 dz = resolved->z - pm->pos.z;
        s16 cur_yaw = pm->rot_y;
        s16 target_yaw = CoreObj_Math_0111(-dz, dx);
        pm->rot_y = (s16)((f32)cur_yaw + ((f32)(s16)(target_yaw - cur_yaw) * ratio));
    }

    sBlendRatio = ratio;
    CharCornellB_Math_0051(obj);
}

void *CharCornellB_Math_0048(void *node) {
    CornellBObj *obj = node;
    CornellBPlayerWork *pw = CornellB_GetPlayerWork();

    CharCornellB_Step_0050(0);
    if (!(pw->action_flags & 2)) {
        sBlendTimer = 5;
        pw->effect_flags &= 0xDFFFFFFFU;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        obj->state_stack[obj->state_depth * 2] += 1;
        CornellB_DispatchPhaseA(obj->state_stack[obj->state_depth * 2 + 1], obj);
        return NULL;
    }

    sBlendRatio = 1.0f;
    CharCornellB_Math_0051(obj);
    return NULL;
}

void *CharCornellB_Math_0049(void *node) {
    CornellBObj *obj = node;
    CornellBPlayerWork *pw = CornellB_GetPlayerWork();
    f32 ratio;

    CharCornellB_Step_0050(0);
    if (pw->action_flags & 2) {
        sBlendTimer = (sBlendTimer - obj->state_stack[obj->state_depth * 2]) + 1;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
        obj->state_stack[obj->state_depth * 2] += 1;
        CornellB_DispatchPhaseA(obj->state_stack[obj->state_depth * 2 + 1], obj);
        return NULL;
    }

    ratio = (f32)(sBlendTimer - obj->state_stack[obj->state_depth * 2]) / (f32)sBlendTimer;
    if ((f64)ratio < 0.0) {
        ratio = 0.0f;
    }
    if ((f64)ratio == 0.0) {
        sBlendTimer = 0;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }

    sBlendRatio = ratio;
    CharCornellB_Math_0051(obj);
    return NULL;
}

void CharCornellB_Step_0050(s32 unused) {
    CornellBPlayerWork *pw = CornellB_GetPlayerWork();

    (void)unused;
    if ((sAttackTimer < 7) && (pw->effect_flags & 0x20000000U)) {
        CoreObj_Leaf_0011(pw->anim_data, &gWorkMem_0164, 0x24);
    }
}

void CharCornellB_Math_0051(void *node) {
    Vec3f *resolved = TransformNode_ResolveBuffer(&gWorkMem_0164);
    u32 target_flags = 0;

    memcpy(&target_flags, &gWorkMem_0164, sizeof(target_flags));
    if ((target_flags >> 29) != 0) {
        CornellBModelNode *pm = CornellB_GetPlayerModel();
        void *cam_raw = gGameState.state_field_2960;
        CornellBModelNode *cam_target = cam_raw;
        Vec3f offset;

        offset.x = resolved->x - pm->pos.x;
        offset.y = resolved->y - pm->pos.y;
        offset.z = resolved->z - pm->pos.z;
        GfxModel_Math_0019(&offset, &offset, 0, 0x471C, -0x471C, &sModelOriginB, sAttackTimer);
        offset.x += cam_target->pos.x;
        offset.y += cam_target->pos.y;
        offset.z += cam_target->pos.z;
        GfxModel_Math_0021(CornellB_GetCamObj(), &offset, sBlendRatio, &gGameState);
    }
    CharCornellB_Step_0052(node);
}

void CharCornellB_Step_0052(void *node) {
    void *input_raw = &gWorkMem_0110;
    const CornellBInputWork *input_work = input_raw;
    void *table_raw = &gStaticData_0163;
    const s16 (*param_table)[4] = table_raw;
    s16 timer = sAttackTimer;
    s32 slot;

    if (timer == 0) {
        sAttackInputCount = 1;
    } else if ((input_work->active != 0) && (input_work->buttons & 4)) {
        sAttackInputCount += 1;
    }

    for (slot = 0; slot < 3; slot++) {
        if (timer == sComboTimingTable[gGameState.state_field_0084][gGameState.state_field_287E - 1][slot]) {
            if (sAttackInputCount != 0) {
                sAttackInputCount -= 1;
                if ((slot == 0) || (gGameState.state_field_287E != 3) || (gGameState.state_field_2B66 == 2)) {
                    if (GfxRender_Math_0007(CornellB_GetCamObj()) != 0) {
                        if ((slot == 0) || (UiMenu_Leaf_0058(2, param_table[gGameState.state_field_2B58][gGameState.state_field_287E - 1]) >= 0)) {
                            void *slot_arg = NULL;
                            memcpy(&slot_arg, &slot, sizeof(slot) < sizeof(slot_arg) ? sizeof(slot) : sizeof(slot_arg));
                            CharCornellB_Step_0053(node, slot_arg);
                        }
                    }
                }
            }
        }
    }

    sAttackTimer += 1;
}

void CharCornellB_Step_0053(void *parent, void *slot_param) {
    CornellBObj *sub = CoreObj_Step_0054(parent, sSubAttackObjIds[gWorkMem_0439 - 1]);

    if (sub != NULL) {
        sub->work_data = slot_param;
    }
}

void *CharCornellB_Leaf_0054(void *node) {
    CornellBObj *obj = node;

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth * 2] += 1;
    CornellB_DispatchPhaseB(obj->state_stack[obj->state_depth * 2 + 1], obj);
    obj->state_depth -= 1;
    return NULL;
}

void *CharCornellB_Leaf_0055(void *node) {
    CornellBObj *obj = node;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    obj->state_stack[obj->state_depth * 2] += 1;
    CornellB_DispatchPhaseB(obj->state_stack[obj->state_depth * 2 + 1], obj);
    return NULL;
}

void CharCornellB_Step_0056(void *node) {
    CornellBObj *obj = node;
    CornellBPlayerWork *pw = NULL;

    memcpy(&pw, &gGameState.state_field_2968, sizeof(pw) < sizeof(gGameState.state_field_2968) ? sizeof(pw) : sizeof(gGameState.state_field_2968));
    if (pw->flags_00 & 0x01000000U) {
        void *cam_raw = gGameState.state_field_2960;
        CornellBModelNode *cam_target = cam_raw;

        sLoadStartFrame = gGameState.state_field_0020;
        cam_target->flags_lo |= 0x8000U;
        pw->flags_00 |= 0x00800000U;
        CharCornellB_Step_0012(CornellB_GetCamObj());
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCornellB_Step_0057(void *node) {
    CornellBObj *obj = node;

    if ((gWorkMem_0396 - sLoadStartFrame) >= 2) {
        s32 slot = CharCornellB_Leaf_0009();
        CornellBDmaTarget *dma_target = NULL;
        memcpy(&dma_target, &gWorkMem_0459, sizeof(dma_target) < sizeof(gWorkMem_0459) ? sizeof(dma_target) : sizeof(gWorkMem_0459));
        Archive_Step_0045(gPiDmaQueue, slot, dma_target->buffer_ptr, &gWorkMem_0465);
        Archive_Step_0035(slot);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCornellB_Leaf_0058(void *node) {
    CornellBObj *obj = node;

    if (gGameState.state_field_2AE0 != 0) {
        void *cam_raw = gGameState.state_field_2960;
        CornellBModelNode *cam_target = cam_raw;
        CornellBPlayerWork *pw = NULL;

        memcpy(&pw, &gGameState.state_field_2968, sizeof(pw) < sizeof(gGameState.state_field_2968) ? sizeof(pw) : sizeof(gGameState.state_field_2968));
        cam_target->flags_lo &= 0x7FFFU;
        pw->flags_00 &= 0xFF7FFFFFU;
        pw->flags_00 &= 0xFEFFFFFFU;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
}

void *CharCornellB_Leaf_0059(void *node) {
    CornellBObj *obj = node;
    u32 flags = obj->action_flags;

    if (flags & 0x80000000U) {
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 9);
        flags = obj->action_flags;
    }
    if ((flags & 0x20000000U) && (flags & 0x02000000U)) {
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 5);
        flags = obj->action_flags;
    }
    if (flags & 0x40000000U) {
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 7);
    }

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth * 2] += 1;
    CornellB_DispatchPhaseC(obj->state_stack[obj->state_depth * 2 + 1], obj);
    obj->state_depth -= 1;
    obj->timer_34 += 1;
    return NULL;
}

void CharCornellB_Math_0060(void *node) {
    CornellBObj *obj = node;
    CornellBInitParams *params = obj->init_params;
    CornellBWorkData *work;
    CornellBDescData *desc;
    CornellBModelNode *player_model;
    CornellBModelNode *root_model;
    CornellBModelNode *main_part;
    CornellBModelNode *part;
    CornellBChildObj *child;
    CornellBSubEffect *sub_vfx;
    void *model_arg = NULL;
    void *static_ptr = &gStaticData_0296;
    void *parent_raw = NULL;
    u32 pal_off = 0;
    s32 i;

    work = CoreObj_Step_0066(obj, 0, 0xC0, 7);
    desc = CoreObj_Step_0066(obj, 0, 0x20, 8);
    desc->active_frames = (u16)(u32)(params->duration_a * 30.0f);
    desc->fade_frames = (u16)(u32)(params->duration_b * 30.0f);
    desc->param_18 = params->param_14;
    desc->param_1C = params->param_24;
    desc->param_1E = params->param_26;

    work->state_val_0C = 0;
    work->state_val_10 = 0;
    player_model = CornellB_GetPlayerModel();
    work->player_model = player_model;
    work->hand_node = player_model->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;

    obj->callback = CharCornellB_Leaf_0087;
    memcpy(&model_arg, gStaticData_1623, sizeof(u32) < sizeof(model_arg) ? sizeof(u32) : sizeof(model_arg));
    root_model = CoreObj_Math_0131(0x1000, model_arg);
    obj->model = root_model;
    main_part = CoreObj_Math_0132(0x10, root_model);
    main_part->pos.y = 0.0f;
    main_part->pos.z = 0.0f;
    main_part->pos.x = 1.0f;

    CharCornellB_Leaf_0073(obj);

    memcpy(&pal_off, &static_ptr, sizeof(pal_off) < sizeof(static_ptr) ? sizeof(pal_off) : sizeof(static_ptr));
    pal_off &= 0xFFFFFFU;

    main_part->display_list = CVL_SEG06_OFF_0031E0;
    main_part->palette_offset = pal_off;
    main_part->draw_layer = 0xBE;
    work->scale = 0.001f;
    main_part->flags_lo |= 0x8200U;
    main_part->flags_hi |= 0x1060U;
    main_part->scale.x = 0.001f;
    main_part->scale.y = 0.001f;
    main_part->scale.z = 0.001f;
    CoreMath_Leaf_0187(main_part, 0, 0xFFF2FFFFU);
    CoreMath_Leaf_0187(main_part, 1, 0x1923E1FFU);

    for (i = 1; i < 7; i = (i + 1) & 0xFF) {
        part = CoreObj_Math_0131(0x10, main_part);
        part->display_list = CVL_SEG06_OFF_0031E0;
        part->palette_offset = pal_off;
        part->draw_layer = 0xBE;
        part->flags_lo |= 0x8200U;
        part->flags_hi |= 0x1060U;
        part->scale.z = 0.001f;
        part->scale.y = 0.001f;
        part->scale.x = 0.001f;
        CoreMath_Leaf_0187(part, 0, 0xFFF2FFFFU);
        CoreMath_Leaf_0187(part, 1, 0x1923E1FFU);
    }

    for (i = 0; i < 2; i = (i + 1) & 0xFF) {
        part = CoreObj_Math_0131(0x10, main_part);
        part->flags_lo |= 0x8200U;
        part->flags_hi |= 0x1000U;
        CoreMath_Leaf_0187(part, 1, 0xFFFFE6FFU);
        CoreMath_Leaf_0187(part, 0, 0x55FF61FFU);
        part->scale.z = 0.08f;
        part->scale.y = 0.08f;
        part->scale.x = 0.08f;
    }

    obj->timer_34 = 0;
    work->timer_22 = 0;
    work->total_frames = 0;
    work->alpha = 0;
    work->vec_30.z = 0.0f;
    work->vec_30.y = 0.0f;
    work->vec_30.x = 0.0f;
    work->timer_24 = work->timer_22;
    work->progress_28 = 0.0f;

    for (i = 0; i < 5; i = (i + 1) & 0xFF) {
        work->vec_array[i].x = 0.0f;
        work->vec_array[i].y = 0.0f;
        work->vec_array[i].z = 0.0f;
    }

    work->trail_param_86 = 0;
    work->trail_param_84 = 0;
    work->trail_param_88 = 0;

    memcpy(&parent_raw, &gWorkMem_0458, sizeof(parent_raw) < sizeof(gWorkMem_0458) ? sizeof(parent_raw) : sizeof(gWorkMem_0458));
    child = ObjectNode_CreateChild(parent_raw, 0x8C);
    obj->child = child;
    child->callback = CoreObj_Step_0073;
    child->pos = root_model->pos;
    child->state_depth = 0;
    CoreObj_Leaf_0039(child->state_stack, &child->state_depth);
    child->color_r = 0;
    child->color_g = 0;
    child->color_b = 0;
    child->color_a = 0xFF;
    child->owner = obj;
    child->param_40 = 0.0f;
    child->param_44 = 0.0f;

    sub_vfx = GfxVfx_Step_0012(root_model, 2, 0x900);
    sub_vfx->mode_flags &= 0xFFFCU;
    sub_vfx->mode_flags &= 0xF9FFU;
    sub_vfx->mode_flags |= 0x0800U;
    sub_vfx->mode_flags &= 0x8FFFU;
    sub_vfx->scale_factor = 1.5f;
    sub_vfx->param_06 = desc->param_1E;
    obj->sub_vfx = sub_vfx;
    sub_vfx->flags_00 &= 0xF6FFU;

    CharCornellB_Leaf_0073(obj);
    work->limit_26 = 0x7FFF;
    CharCornellB_Step_0082(obj);
    obj->action_flags = 0;
    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void CharCornellB_Math_0061(void *node) {
    CornellBObj *obj = node;
    CornellBWorkData *work = obj->work_data;
    CornellBChildObj *child = obj->child;
    CornellBModelNode *model = obj->model;

    if (obj->action_flags & 1) {
        CornellBModelNode *part;

        CharCornellB_Step_0082(obj);
        obj->action_flags |= 0x10000000U;
        obj->action_flags |= 0x02000000U;
        model->first_child->flags_lo &= 0x7FFFU;
        work->frame_step = 0;
        CharCornellB_Leaf_0073(obj);

        child->param_44 = 30.0f;
        child->color_r = 0;
        child->color_g = 0;
        child->color_b = 0;
        child->color_a = 0xFF;
        child->param_40 = 30.0f / 3.0f;

        Archive_Leaf_0106(&work->pos_A8, model->pos.x, model->pos.y, model->pos.z);
        work->sound_handle = Archive_Step_0209(0x2DE, &work->pos_A8);

        part = model->first_child->first_child->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling->next_sibling;
        part->flags_lo &= 0x7FFFU;
        part->next_sibling->flags_lo &= 0x7FFFU;
        work->alpha = 0;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCornellB_Math_0062(void *node) {
    CornellBObj *obj = node;
    CornellBWorkData *work = obj->work_data;
    CornellBDescData *desc = obj->desc_data;
    CornellBChildObj *child = obj->child;
    CornellBModelNode *model = obj->model;
    CornellBModelNode *first;
    f64 alpha_ratio;

    CharCornellB_Math_0077(obj);
    work->frame_step += 1;
    work->total_frames += 1;
    CharCornellB_Leaf_0073(obj);

    first = model->first_child;
    if ((f64)work->scale < 0.08) {
        work->scale = (f32)((f64)work->scale + (0.08 / (f64)desc->active_frames));
    }

    if ((work->frame_step % 2) != 0) {
        first->scale.x = work->scale;
    } else {
        first->scale.x = (f32)((f64)work->scale - ((f64)work->scale * 0.05));
    }
    first->scale.z = first->scale.x;
    first->scale.y = first->scale.x;

    alpha_ratio = (f64)work->scale / 0.08;
    child->color_r = (u8)((f64)first->color_r * alpha_ratio);
    child->color_g = (u8)((f64)first->color_g * alpha_ratio);
    child->color_b = (u8)((f64)first->color_b * alpha_ratio);

    CharCornellB_Leaf_0079(obj);
    if (desc->active_frames < work->frame_step) {
        work->frame_step = 0;
        work->scale = 0.08f;
        obj->action_flags |= 4U;
        CharCornellB_Math_0071(obj);
        child->color_r = first->color_r;
        child->color_g = first->color_g;
        child->color_b = first->color_b;
        child->color_a = first->color_a;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCornellB_Math_0063(void *node) {
    CornellBObj *obj = node;
    CornellBWorkData *work = obj->work_data;
    CornellBDescData *desc = obj->desc_data;

    CharCornellB_Math_0077(obj);
    work->frame_step += 1;
    work->total_frames += 1;
    CharCornellB_Leaf_0073(obj);
    CharCornellB_Leaf_0072(obj);
    CharCornellB_Leaf_0079(obj);

    if (work->frame_step < desc->fade_frames) {
        work->alpha = (u8)(255.0f * ((f32)work->frame_step / (f32)desc->fade_frames));
    } else {
        work->alpha = 0xFF;
        work->frame_step = desc->fade_frames;
        work->total_frames = desc->active_frames + desc->fade_frames;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    CharCornellB_Math_0071(obj);
}

s32 CharCornellB_Step_0064(void *node) {
    CharCornellB_Math_0077(node);
    CharCornellB_Leaf_0073(node);
    CharCornellB_Math_0071(node);
    CharCornellB_Leaf_0072(node);
    return CharCornellB_Leaf_0079(node);
}
