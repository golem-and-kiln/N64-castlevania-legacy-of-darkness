/* Cornell special-action visual effects, lock-on tracking, burst spawning, and HUD gauge logic. */

#include "game_api.h"
#include "characters/char_cornell_a_beta.h"

static s16 sTimerA1 = 0;
static s16 sEffectTimerA = 0;
static f32 sBlendFactorA = 0.0f;
static CornellVfxParams *sCornellVfxParams = NULL;

static u16 sSfxTableA[6] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U
};

static s32 sModelZeroArgA = 0;
static s16 sTimerB1 = 0;
static s16 sEffectTimerB = 0;
static f32 sBlendFactorB = 0.0f;
static s32 sPhaseBActive = 0;

static u16 sSfxTableB[6] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U
};

static s32 sModelZeroArgB = 0;

static const s16 sBurstFrameTable[2][4][3] = {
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

static s32 sBurstCharge = 0;
static const s16 sCornellObjIds[4] = { 0x00A3, 0x00A4, 0x00A5, 0x00A6 };
static s32 sSavedFrameCount = 0;

static CornellSpriteVtxEntry sSpriteVtxData[6] = {
    { 0x03000000U, 1.0f },
    { 0x02010000U, 1.0f },
    { 0x03050000U, 1.5f },
    { 0x02040000U, 1.5f },
    { 0x040A0000U, 1.75f },
    { 0xFFFF0000U, 255.0f },
};

static u32 sSpriteFrameData[32] = {
    0x030B020CU, 0x00060107U, 0x05090408U, 0x0A0DFFFFU,
    0x00000001U, 0x00040005U, 0x000A8000U, 0x00000000U,
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06000800U,
    0xF5500000U, 0x07098260U, 0xE6000000U, 0x00000000U,
    0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU,
    0xFD100000U, 0x06004820U, 0xE8000000U, 0x00000000U,
    0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
};

static CornellSpriteDesc sSpriteDesc = {
    0x00010000U,
    530.0f,
    -150.0f,
    80.0f,
    3.0f,
    6.0f,
    6.0f,
    0,
    0,
    0x00008000U,
    &sSpriteFrameData[4],
};

static s8 sHudTriggerState = 1;

static CornellActorState *Cornell_GetActorFromWorkMem(void) {
    void *raw = gWorkMem_0462;
    return raw;
}

static CornellActorState *Cornell_GetGameStateActor(void) {
    CornellActorState *actor = NULL;
    memcpy(&actor, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    return actor;
}

static CornellModelNode *Cornell_GetFocusModel(void) {
    CornellModelNode *model = NULL;
    memcpy(&model, &gWorkMem_0460, sizeof(gWorkMem_0460));
    return model;
}

static CornellModelNode *Cornell_GetPlayerModel(void) {
    void *raw = gGameState.state_field_2960;
    return raw;
}

static void *Cornell_GetRenderCtx(void) {
    void *ctx = NULL;
    memcpy(&ctx, &gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
    return ctx;
}

static u32 Cornell_ReadWorkMemFlags(u8 *work_mem) {
    void *raw = work_mem;
    const u32 *flags_ptr = raw;
    return *flags_ptr;
}

static void Cornell_ResetAnimFlags(CornellAnimCtrl *anim) {
    if (anim != NULL) {
        anim->flags_68 &= 0xF0ECU;
        anim->param_64 = 0;
        anim->param_65 = 0;
        anim->flags_68 |= 0x0080U;
        anim->flags_68 &= 0x7FFFU;
        anim->param_63 = 0;
        anim->flags_68 &= 0xFFBFU;
    }
}

static void Cornell_TrackTargetYaw(u8 *work_mem, f32 blend) {
    void *raw_pos = TransformNode_ResolveBuffer(work_mem);
    const Vec3f *target_pos = raw_pos;
    CornellModelNode *focus_model = Cornell_GetFocusModel();
    f32 dx = target_pos->x - focus_model->pos.x;
    f32 dz = target_pos->z - focus_model->pos.z;
    s16 target_yaw = CoreObj_Math_0111(-dz, dx);
    s16 cur_yaw = focus_model->rot.y;
    s16 diff = (s16)(target_yaw - cur_yaw);

    focus_model->rot.y = (s16)(cur_yaw + (diff * blend));
}

static void Cornell_UpdateTargetModel(u8 *work_mem, void *zero_arg, s16 timer, f32 blend) {
    void *raw_pos = TransformNode_ResolveBuffer(work_mem);
    const Vec3f *target_pos = raw_pos;

    if ((Cornell_ReadWorkMemFlags(work_mem) >> 29) != 0) {
        CornellModelNode *focus_model = Cornell_GetFocusModel();
        CornellModelNode *player_model = Cornell_GetPlayerModel();
        Vec3f offset;

        offset.x = target_pos->x - focus_model->pos.x;
        offset.y = target_pos->y - focus_model->pos.y;
        offset.z = target_pos->z - focus_model->pos.z;
        GfxModel_Math_0019(&offset, &offset, 0, 0x471C, -0x471C, zero_arg, timer);
        offset.x += player_model->pos.x;
        offset.y += player_model->pos.y;
        offset.z += player_model->pos.z;
        GfxModel_Math_0021(Cornell_GetRenderCtx(), &offset, blend, &gGameState);
    }
}

static void Cornell_DispatchPhaseA(CornellEffectObj *obj) {
    switch (obj->states[obj->state_depth].handler_id) {
        case CORNELL_PHASE_A_0:
            CharCornellA_Math_0035(obj);
            break;
        case CORNELL_PHASE_A_1:
            CharCornellA_Step_0036(obj);
            break;
        case CORNELL_PHASE_A_2:
            CharCornellA_Math_0037(obj);
            break;
        case CORNELL_PHASE_A_3:
            CharCornellA_Math_0038(obj);
            break;
        case CORNELL_PHASE_A_4:
            CharCornellA_Math_0039(obj);
            break;
        default:
            break;
    }
}

static void Cornell_DispatchPhaseB(CornellEffectObj *obj) {
    switch (obj->states[obj->state_depth].handler_id) {
        case CORNELL_PHASE_B_0:
            CharCornellA_Leaf_0044(obj);
            break;
        case CORNELL_PHASE_B_1:
            CharCornellA_Step_0045(obj);
            break;
        case CORNELL_PHASE_B_2:
            CharCornellA_Math_0046(obj);
            break;
        case CORNELL_PHASE_B_3:
            CharCornellA_Math_0047(obj);
            break;
        case CORNELL_PHASE_B_4:
            CharCornellA_Math_0048(obj);
            break;
        default:
            break;
    }
}

static void Cornell_DispatchPhaseC(CornellEffectObj *obj) {
    switch (obj->states[obj->state_depth].handler_id) {
        case CORNELL_PHASE_C_0:
            CharCornellA_Leaf_0054(obj);
            break;
        case CORNELL_PHASE_C_1:
            CharCornellA_Step_0055(obj);
            break;
        case CORNELL_PHASE_C_2:
            CharCornellA_Step_0056(obj);
            break;
        case CORNELL_PHASE_C_3:
            CharCornellA_Leaf_0057(obj);
            break;
        default:
            break;
    }
}

static void Cornell_DispatchPhaseD(CornellEffectObj *obj) {
    switch (obj->states[obj->state_depth].handler_id) {
        case CORNELL_PHASE_D_0:
            UiSprite_Leaf_0078(obj);
            break;
        case CORNELL_PHASE_D_1:
            CharCornellA_Leaf_0059(obj);
            break;
        case CORNELL_PHASE_D_2:
            CharCornellA_Math_0060(obj);
            break;
        case CORNELL_PHASE_D_3:
            CharCornellA_Leaf_0061(obj);
            break;
        case CORNELL_PHASE_D_4: {
            s32 param = 0;
            memcpy(&param, &obj, sizeof(param));
            Archive_Leaf_0014(param);
            break;
        }
        default:
            break;
    }
}

void * CharCornellA_Math_0035(void *node) {
    CornellEffectObj *obj = node;
    void *raw_1622 = gStaticData_1622;
    void **parent_model_slot = raw_1622;
    CornellModelNode *fig = CoreObj_Math_0131(0x10, *parent_model_slot);
    CornellModelNode *focus_model = Cornell_GetFocusModel();
    CornellVfxParams *vfx;
    void *world_pos_ptr;
    s32 world_pos_handle = 0;

    obj->figure = fig;
    fig->flags |= 0x80U;
    fig->dlist_addr = CVL_SEG06_OFF_000160;
    fig->alpha = 0x63;
    fig->type_id |= (s16)CVL_FLAG_HIGH_BIT16;
    fig->flags |= CVL_FLAG_HIGH_BIT16;
    fig->scale.z = 1.0f;
    fig->scale.y = 1.0f;
    fig->scale.x = 1.0f;
    fig->owner_link = focus_model->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;

    vfx = GfxVfx_Step_0012(fig, 2, 0x500);
    sCornellVfxParams = vfx;
    if (vfx == NULL) {
        obj->destroy(obj);
        return NULL;
    }

    vfx->flags_0A &= 0x89FFU;
    vfx->flags_00 &= 0xFAFFU;
    vfx->kind_02 = 1;
    vfx->timer_06 = 0x1F4;
    vfx->flags_0A |= 0x1000U;
    vfx->min_val = -25.0f;
    vfx->max_val = 45.0f;

    world_pos_ptr = &fig->world_pos;
    memcpy(&world_pos_handle, &world_pos_ptr, sizeof(world_pos_handle));
    GfxVfx_Step_0221(8, 0, 0, 5, -0x5A, 0, 0x6E006E00, (s32)0xFF009618U, 1, obj, world_pos_handle);

    Cornell_ResetAnimFlags(obj->anim);
    if (obj->anim != NULL) {
        obj->anim->mode_60 = 5;
    }

    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    obj->states[obj->state_depth].sub_step++;
    Cornell_DispatchPhaseA(obj);
    return NULL;
}

void * CharCornellA_Step_0036(void *node) {
    CornellEffectObj *obj = node;
    CornellModelNode *fig = obj->figure;
    CornellActorState *actor = Cornell_GetGameStateActor();

    if (actor->flags_0C & 4U) {
        CornellModelNode *player_model = Cornell_GetPlayerModel();

        fig->type_id &= 0x7FFF;
        sEffectTimerA = 0;
        if (actor->flags_0E & 0x400U) {
            fig->owner_link = player_model->first_child->first_child->first_child->next_sibling->first_child->first_child;
        } else {
            fig->owner_link = player_model->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
        }
        actor->flags_184 |= 0x40000000U;
        CoreObj_Leaf_0011(actor->block_1A4, gWorkMem_0162, 0x24U);

        Cornell_ResetAnimFlags(obj->anim);
        if ((obj->anim != NULL) && !(obj->anim->flags_68 & 0x100U)) {
            obj->anim->param_64 = 1;
            obj->anim->param_66 = 0x19;
            obj->anim->flags_68 &= 0xFF7FU;
            obj->anim->flags_68 |= 0x10U;
        }
        if ((obj->anim != NULL) && !(obj->anim->flags_68 & 0x200U)) {
            obj->anim->param_65 = 2;
            obj->anim->param_67 = 0xA;
            obj->anim->flags_68 &= 0xFF7FU;
            obj->anim->flags_68 |= 0x18U;
        }

        Archive_Math_0176(0x219U, &player_model->pos);
        Audio_TriggerIndexedEntry(sSfxTableA, 0);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseA(obj);
    }
    return NULL;
}

s32 CharCornellA_Math_0037(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();
    CornellModelNode *fig = obj->figure;
    f32 scale_y;
    f32 blend;

    CharCornellA_Step_0040(0);
    sTimerA1 += 1;
    scale_y = (f32)(sTimerA1 * 0.25);
    if (scale_y > 1.0) {
        scale_y = 1.0f;
    }
    fig->scale.y = scale_y;

    blend = (f32)(sTimerA1 / 5.0);
    if (blend > 1.0) {
        blend = 1.0f;
    }
    if (blend == 1.0) {
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }

    if ((actor->flags_0E & 0x100U) && ((Cornell_ReadWorkMemFlags(gWorkMem_0162) >> 29) != 0) && !(actor->flags_0C & 0x400U)) {
        Cornell_TrackTargetYaw(gWorkMem_0162, blend);
    }

    sBlendFactorA = blend;
    CharCornellA_Math_0041(obj);
    return 0;
}

void * CharCornellA_Math_0038(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();

    CharCornellA_Step_0040(0);
    if (!(actor->flags_0C & 4U)) {
        sTimerA1 = 5;
        actor->flags_184 &= ~0x40000000U;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseA(obj);
        return NULL;
    }

    sBlendFactorA = 1.0f;
    CharCornellA_Math_0041(obj);
    return NULL;
}

void * CharCornellA_Math_0039(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();
    CornellModelNode *fig = obj->figure;
    f32 blend;

    CharCornellA_Step_0040(0);
    if (actor->flags_0C & 4U) {
        sTimerA1 = (s16)((sTimerA1 - obj->states[obj->state_depth].sub_step) + 1);
        CoreObj_Leaf_0044(obj->states, &obj->state_depth, 1);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseA(obj);
        return NULL;
    }

    blend = (f32)(sTimerA1 - obj->states[obj->state_depth].sub_step) / (f32)sTimerA1;
    if (blend < 0.0) {
        blend = 0.0f;
    }
    if (blend == 0.0) {
        fig->type_id |= (s16)CVL_FLAG_HIGH_BIT16;
        sTimerA1 = 0;
        Cornell_ResetAnimFlags(obj->anim);
        sCornellVfxParams->flags_00 &= 0xFAFFU;
        CoreObj_Leaf_0044(obj->states, &obj->state_depth, 1);
    }

    fig->scale.y = blend;
    sBlendFactorA = blend;
    CharCornellA_Math_0041(obj);
    return NULL;
}

void CharCornellA_Step_0040(s32 unused) {
    CornellActorState *actor = Cornell_GetActorFromWorkMem();

    (void)unused;
    if ((sEffectTimerA < 7) && (actor->flags_184 & 0x40000000U)) {
        CoreObj_Leaf_0011(actor->block_1A4, gWorkMem_0162, 0x24U);
    }
}

s32 CharCornellA_Math_0041(void *node) {
    CornellEffectObj *obj = node;
    CornellModelNode *fig = obj->figure;

    Cornell_UpdateTargetModel(gWorkMem_0162, &sModelZeroArgA, sEffectTimerA, sBlendFactorA);
    CoreMath_Step_0098(fig);
    CharCornellA_Leaf_0042(obj);
    return 0;
}

s32 CharCornellA_Leaf_0042(void *node) {
    (void)node;
    if (sEffectTimerA == 1) {
        sCornellVfxParams->flags_00 |= 0x500U;
    }
    if (sEffectTimerA == 0xE) {
        sCornellVfxParams->flags_00 &= 0xFAFFU;
    }
    sEffectTimerA += 1;
    return 0;
}

s32 CharCornellA_Leaf_0043(void *node) {
    CornellEffectObj *obj = node;

    if (obj->flags & 0x1000U) {
        CornellActorState *actor = Cornell_GetGameStateActor();

        if (actor->flags_2C8 < 0) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sPhaseBActive == 0) {
                sPhaseBActive = gGameState.state_field_2BC8;
                sTimerB1 = 0;
                CoreObj_Leaf_0047(obj->states, &obj->state_depth, 1);
            }
            return 0;
        }
        if (sPhaseBActive != 0) {
            sPhaseBActive = 0;
        }
    }

    obj->state_depth += 1;
    obj->states[obj->state_depth].sub_step++;
    Cornell_DispatchPhaseB(obj);
    obj->state_depth -= 1;
    return 0;
}

void * CharCornellA_Leaf_0044(void *node) {
    CornellEffectObj *obj = node;

    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    obj->states[obj->state_depth].sub_step++;
    Cornell_DispatchPhaseB(obj);
    return NULL;
}

void * CharCornellA_Step_0045(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();

    if (actor->flags_0C & 2U) {
        sEffectTimerB = 0;
        actor->flags_134 |= 0x20000000U;
        CoreObj_Leaf_0011(actor->block_154, gWorkMem_0164, 0x24U);
        Audio_TriggerIndexedEntry(sSfxTableB, 0);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseB(obj);
    }
    return NULL;
}

void CharCornellA_Math_0046(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();
    f32 blend;

    CharCornellA_Step_0049(0);
    sTimerB1 += 1;
    blend = (f32)(sTimerB1 / 5.0);
    if (blend > 1.0) {
        blend = 1.0f;
    }
    if (blend == 1.0) {
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }

    if ((actor->flags_0E & 0x10U) && ((Cornell_ReadWorkMemFlags(gWorkMem_0164) >> 29) != 0) && !(actor->flags_0C & 0x40U)) {
        Cornell_TrackTargetYaw(gWorkMem_0164, blend);
    }

    sBlendFactorB = blend;
    CharCornellA_Math_0050(obj);
}

void * CharCornellA_Math_0047(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();

    CharCornellA_Step_0049(0);
    if (!(actor->flags_0C & 2U)) {
        sTimerB1 = 5;
        actor->flags_134 &= ~0x20000000U;
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseB(obj);
        return NULL;
    }

    sBlendFactorB = 1.0f;
    CharCornellA_Math_0050(obj);
    return NULL;
}

void * CharCornellA_Math_0048(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetActorFromWorkMem();
    f32 blend;

    CharCornellA_Step_0049(0);
    if (actor->flags_0C & 2U) {
        sTimerB1 = (s16)((sTimerB1 - obj->states[obj->state_depth].sub_step) + 1);
        CoreObj_Leaf_0044(obj->states, &obj->state_depth, 1);
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseB(obj);
        return NULL;
    }

    blend = (f32)(sTimerB1 - obj->states[obj->state_depth].sub_step) / (f32)sTimerB1;
    if (blend < 0.0) {
        blend = 0.0f;
    }
    if (blend == 0.0) {
        sTimerB1 = 0;
        CoreObj_Leaf_0044(obj->states, &obj->state_depth, 1);
    }

    sBlendFactorB = blend;
    CharCornellA_Math_0050(obj);
    return NULL;
}

void CharCornellA_Step_0049(s32 unused) {
    CornellActorState *actor = Cornell_GetActorFromWorkMem();

    (void)unused;
    if ((sEffectTimerB < 7) && (actor->flags_134 & 0x20000000U)) {
        CoreObj_Leaf_0011(actor->block_154, gWorkMem_0164, 0x24U);
    }
}

void CharCornellA_Math_0050(void *node) {
    Cornell_UpdateTargetModel(gWorkMem_0164, &sModelZeroArgB, sEffectTimerB, sBlendFactorB);
    CharCornellA_Step_0051(node);
}

void CharCornellA_Step_0051(void *node) {
    void *raw_input = gWorkMem_0110;
    const CornellInputState *input = raw_input;
    void *raw_cond = gStaticData_0163;
    const s16 (*cond_table)[4] = raw_cond;
    s16 timer = sEffectTimerB;
    s32 slot;

    if (timer == 0) {
        sBurstCharge = 1;
    } else if ((input->active != 0) && (input->held & 4U)) {
        sBurstCharge += 1;
    }

    for (slot = 0; slot < 3; slot++) {
        if (timer == sBurstFrameTable[gGameState.stage_music_flag][gGameState.state_field_287E - 1][slot]) {
            if (sBurstCharge != 0) {
                sBurstCharge -= 1;
                if ((slot == 0) || (gGameState.state_field_287E != 3) || (gGameState.state_field_2B66 == 2)) {
                    if (GfxRender_Math_0007(Cornell_GetRenderCtx()) != 0) {
                        if ((slot == 0) || (UiMenu_Leaf_0058(2, cond_table[gGameState.state_field_2B58][gGameState.state_field_287E - 1]) >= 0)) {
                            void *slot_param = NULL;
                            memcpy(&slot_param, &slot, sizeof(slot));
                            CharCornellA_Step_0052(node, slot_param);
                        }
                    }
                }
            }
        }
    }

    sEffectTimerB = (s16)(timer + 1);
}

void CharCornellA_Step_0052(void *parent, void *slot_param) {
    void *raw_idx = &gWorkMem_0439;
    const s16 *idx_ptr = raw_idx;
    CornellChildObj *child = CoreObj_Step_0054(parent, sCornellObjIds[*idx_ptr - 1]);

    if (child != NULL) {
        child->param_50 = slot_param;
    }
}

void * CharCornellA_Leaf_0053(void *node) {
    CornellEffectObj *obj = node;

    obj->state_depth += 1;
    obj->states[obj->state_depth].sub_step++;
    Cornell_DispatchPhaseC(obj);
    obj->state_depth -= 1;
    return NULL;
}

void * CharCornellA_Leaf_0054(void *node) {
    CornellEffectObj *obj = node;

    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    obj->states[obj->state_depth].sub_step++;
    Cornell_DispatchPhaseC(obj);
    return NULL;
}

void CharCornellA_Step_0055(void *node) {
    CornellEffectObj *obj = node;
    CornellActorState *actor = Cornell_GetGameStateActor();

    if (actor->flags_00 & 0x01000000U) {
        CornellModelNode *player_model = Cornell_GetPlayerModel();

        sSavedFrameCount = gGameState.state_field_0020;
        player_model->type_id |= (s16)CVL_FLAG_HIGH_BIT16;
        actor->flags_00 |= 0x00800000U;
        CharCornellA_Step_0012(Cornell_GetRenderCtx());
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void CharCornellA_Step_0056(void *node) {
    CornellEffectObj *obj = node;

    if ((s32)(gWorkMem_0396 - (u32)sSavedFrameCount) >= 2) {
        s32 slot_id = CharCornellA_Leaf_0009();

        Archive_Step_0045((s32)gPiDmaQueue, slot_id, NULL, &gWorkMem_0465);
        Archive_Step_0035(slot_id);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}

void CharCornellA_Leaf_0057(void *node) {
    CornellEffectObj *obj = node;

    if (gGameState.state_field_2AE0 != 0) {
        CornellModelNode *player_model = Cornell_GetPlayerModel();
        CornellActorState *actor = Cornell_GetGameStateActor();

        player_model->type_id &= 0x7FFF;
        actor->flags_00 &= ~0x00800000U;
        actor->flags_00 &= ~0x01000000U;
        CoreObj_Leaf_0044(obj->states, &obj->state_depth, 1);
    }
}

void * CharCornellA_Leaf_0058(void *node) {
    CornellEffectObj *obj = node;

    if (gGameState.state_field_2878 == 0) {
        sHudTriggerState = 0;
    } else if (gGameState.state_field_2878 == 1) {
        CornellModelNode *player_model = Cornell_GetPlayerModel();
        s8 state = sHudTriggerState;

        if (state == 0) {
            if (player_model->type_id < 0) {
                state += 1;
            }
            sHudTriggerState = state;
        } else if (state == 1) {
            state += 1;
            if (player_model->type_id >= 0) {
                sHudTriggerState = state;
            }
        }
    }

    if (sHudTriggerState == 2) {
        obj->state_depth += 1;
        obj->states[obj->state_depth].sub_step++;
        Cornell_DispatchPhaseD(obj);
        obj->state_depth -= 1;
    }
    return NULL;
}

void CharCornellA_Leaf_0059(void *node) {
    CornellEffectObj *obj = node;
    CornellSpriteSlot *sprite = obj->sprite;
    u8 *seg06_base = NULL;
    u8 *tex_ptr;
    void *raw_gs = &gGameState;
    const CornellGameTimeView *gs_time = raw_gs;

    memcpy(&seg06_base, &gWorkMem_0427, sizeof(gWorkMem_0427));
    tex_ptr = &seg06_base[CVL_SEG06_OFF_0060D0 & 0xFFFFFFU];

    sprite->vtx_table = sSpriteVtxData;
    sprite->gfx_data = sSpriteFrameData;
    sprite->tex_addr = tex_ptr;
    if (UiSprite_Step_0042(obj, sprite, tex_ptr, 0xE0, 0x20) == NULL) {
        obj->destroy(obj);
        return;
    }

    sSpriteDesc.angle_1E = (s16)((gs_time->time_cur / gs_time->time_max) * 2048.0f);
    UiSprite_Leaf_0051(&sprite->draw_ctrl, &sSpriteDesc);
    CoreObj_Leaf_0039(obj->states, &obj->state_depth);
}

void CharCornellA_Math_0060(void *node) {
    CornellEffectObj *obj = node;
    CornellSpriteSlot *sprite = obj->sprite;
    CornellModelNode *target = obj->figure->first_child->first_child->first_child->next_sibling->next_sibling->next_sibling;
    Vec3f pos_out = { 0.0f, 0.0f, 0.0f };
    Vec3f scale_out = { 0.0f, 0.0f, 0.0f };

    CoreObj_Math_0090(&target->world_pos, &pos_out, &scale_out);
    if ((scale_out.x != 0.0f) && (scale_out.y != 0.0f) && (scale_out.z != 0.0f)) {
        UiSprite_Step_0066(sprite, 5, target);
        CoreObj_Leaf_0039(obj->states, &obj->state_depth);
    }
}
