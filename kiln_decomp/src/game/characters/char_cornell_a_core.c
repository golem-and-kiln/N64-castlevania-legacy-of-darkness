/* Cornell playable character initialization, state machine, and core movement handlers. */
#include "game_api.h"
#include "characters/char_cornell_a_core.h"

static s32 sCornellFreezeState = 0;
static s32 sCornellPartBitIndex = 0;

static const CornellSegmentRange sCornellSegRanges[2] = {
    { 0x06000000U, 0x06007D90U },
    { 0x06000000U, 0x060091F0U },
};

static const u32 sCornellSkipPartMasks[2] = {
    0x00020008U,
    0x00000400U,
};

static CornellModelDef sCornellModelFormA = {
    0x00000060U,
    {
        { 0x06006C30U, 0x4000, 0x0000, 0x06AE, -0x002D },
        { 0x06007D60U, 0x6000, 0x0000, 0x0000,  0x0000 },
        { 0x060071A0U, 0x4000, 0x02A2, 0x003B,  0x0000 },
        { 0x060072E8U, (s16)0x8000, 0x0000, 0x0000, 0x0000 },
        { 0x06007D70U, 0x6000, 0x021B, -0x000F, 0x0149 },
        { 0x06007460U, (s16)0xC000, 0x01E0, 0x0000, 0x0000 },
        { 0x060074D8U, (s16)0x8000, 0x014A, 0x0000, 0x0000 },
        { 0x06007D80U, 0x6000, 0x021B, -0x000F, -0x014A },
        { 0x06007700U, (s16)0xC000, 0x01E0, 0x0000, 0x0000 },
        { 0x06007778U, (s16)0x8000, 0x014A, 0x0000, 0x0000 },
        { 0x06007830U, (s16)0x8000, 0x0000, 0x0000, 0x0000 },
        { 0x06007958U, 0x4000, 0x010E, -0x000F, 0x0077 },
        { 0x06007A58U, (s16)0xC000, 0x0275, 0x0000, 0x0000 },
        { 0x06007AC8U, (s16)0x8000, 0x02B2, 0x0000, 0x0000 },
        { 0x06007B90U, 0x4000, 0x010E, -0x000E, -0x0078 },
        { 0x06007C90U, (s16)0xC000, 0x0275, 0x0000, 0x0000 },
        { 0x06007D00U, (s16)0x8000, 0x02B2, 0x0000, 0x0000 },
        { 0x06007D48U, (s16)0x8000, 0x0000, 0x0000, 0x0000 },
    },
};

static CornellModelDef sCornellModelFormB = {
    0x00000061U,
    {
        { 0x06009190U, 0x6000, 0x0000, 0x06AE,  0x0000 },
        { 0x060091A0U, 0x6000, 0x0000, 0x0000,  0x0000 },
        { 0x060084B0U, 0x4000, 0x02A2, 0x003B,  0x0000 },
        { 0x06008600U, (s16)0x8000, 0x0000, 0x0000, 0x0000 },
        { 0x060091B0U, 0x6000, 0x021B, -0x000E, 0x0149 },
        { 0x06008788U, (s16)0xC000, 0x01E0, 0x0000, 0x0000 },
        { 0x060091C0U, (s16)0xA000, 0x014A, 0x0000, 0x0000 },
        { 0x060091D0U, (s16)0xE000, 0x021B, -0x000E, -0x014A },
        { 0x06008A10U, (s16)0xC000, 0x01E0, 0x0000, 0x0000 },
        { 0x060091E0U, (s16)0xA000, 0x014A, 0x0000, 0x0000 },
        { 0x06008BC0U, 0x4000, 0x010E, -0x000F, 0x0077 },
        { 0x06008CC0U, (s16)0xC000, 0x0275, 0x0000, 0x0000 },
        { 0x06008DB0U, (s16)0x8000, 0x02B2, 0x0000, 0x0000 },
        { 0x06008E78U, 0x4000, 0x010E, -0x000E, -0x0078 },
        { 0x06008F78U, (s16)0xC000, 0x0275, 0x0000, 0x0000 },
        { 0x06009068U, (s16)0x8000, 0x02B2, 0x0000, 0x0000 },
        { 0x060090B0U, (s16)0x8000, 0x0000, 0x0000, 0x0000 },
        { 0x00000000U, 0, 0, 0, 0 },
    },
};

static CornellModelDef *const sCornellModelDefs[2] = {
    &sCornellModelFormA,
    &sCornellModelFormB,
};

static const CornellActionParam sCornellActionParams[8] = {
    { 0x238EDC72U, 0x2000E000U, 100.0f },
    { 0x7FFF8000U, 0x31C7C000U,  25.0f },
    { 0x7FFF8000U, 0x31C7C000U, 100.0f },
    { 0x6000A000U, 0x31C7C000U, 100.0f },
    { 0x238EDC72U, 0x2000E000U, 200.0f },
    { 0x4000C000U, 0x2AAAD556U, 150.0f },
    { 0x31C7CE39U, 0x2AAAD556U, 200.0f },
    { 0x2AAAD556U, 0x38E3D556U, 180.0f },
};

/* Thin dispatch wrappers to unify heterogeneous callee signatures cleanly */
static void Cornell_Call_Leaf0002(void *node) { CharCornellA_Leaf_0002(node); }
static void Cornell_Call_GfxModelMath0034(void *node) { GfxModel_Math_0034(node, 0); }
static void Cornell_Call_GfxModelLeaf0087(void *node) { GfxModel_Leaf_0087(node, NULL); }
static void Cornell_Call_GfxRenderLeaf0022(void *node) { GfxRender_Leaf_0022(node); }
static void Cornell_Call_GfxRenderLeaf0004(void *node) { (void)node; GfxRender_Leaf_0004(); }
static void Cornell_Call_GfxRenderLeaf0026(void *node) { GfxRender_Leaf_0026(node); }

static void Cornell_Call_Step0005(void *node) { CharCornellA_Step_0005(node); }
static void Cornell_Call_Leaf0006(void *node) { CharCornellA_Leaf_0006(node); }
static void Cornell_Call_Math0007(void *node) { CharCornellA_Math_0007(node); }
static void Cornell_Call_Leaf0008(void *node) { CharCornellA_Leaf_0008(node); }

static void Cornell_Call_Leaf0014(void *node) { CharCornellA_Leaf_0014(node); }
static void Cornell_Call_Leaf0015(void *node) { CharCornellA_Leaf_0015(node); }
static void Cornell_Call_Leaf0016(void *node) { CharCornellA_Leaf_0016(node); }
static void Cornell_Call_Leaf0017(void *node) { CharCornellA_Leaf_0017(node); }
static void Cornell_Call_Leaf0018(void *node) { CharCornellA_Leaf_0018(node); }
static void Cornell_Call_Leaf0019(void *node) { CharCornellA_Leaf_0019(node); }
static void Cornell_Call_Leaf0020(void *node) { CharCornellA_Leaf_0020(node); }
static void Cornell_Call_Step0023(void *node) { CharCornellA_Step_0023(node); }
static void Cornell_Call_Leaf0034(void *node) { CharCornellA_Leaf_0034(node); }
static void Cornell_Call_Leaf0043(void *node) { CharCornellA_Leaf_0043(node); }

static const CornellNodeFn sCornellMainTable[12] = {
    Cornell_Call_Leaf0002,
    Cornell_Call_GfxModelMath0034,
    GfxModel_Leaf_0042,
    GfxModel_Leaf_0061,
    Cornell_Call_GfxModelLeaf0087,
    GfxModel_Leaf_0110,
    Cornell_Call_GfxRenderLeaf0022,
    GfxModel_Leaf_0091,
    GfxModel_Leaf_0115,
    Cornell_Call_GfxRenderLeaf0004,
    GfxRender_Step_0008,
    Cornell_Call_GfxRenderLeaf0026,
};

static const CornellNodeFn sCornellLifecycleTable[5] = {
    CharCornellA_Step_0004,
    Cornell_Call_Step0005,
    Cornell_Call_Leaf0006,
    Cornell_Call_Math0007,
    Cornell_Call_Leaf0008,
};

static const CornellNodeFn sCornellSubStateTable[10] = {
    Cornell_Call_Leaf0014,
    Cornell_Call_Leaf0015,
    Cornell_Call_Leaf0016,
    Cornell_Call_Leaf0017,
    Cornell_Call_Leaf0018,
    Cornell_Call_Leaf0019,
    Cornell_Call_Leaf0020,
    Cornell_Call_Step0023,
    Cornell_Call_Leaf0034,
    Cornell_Call_Leaf0043,
};

static void Cornell_AdvanceSubState(CornellActorObject *actor_obj, const CornellNodeFn *table) {
    s32 slot_base = (s32)actor_obj->state_depth * 2;
    u8 fn_idx;

    actor_obj->state_stack[slot_base] += 1;
    fn_idx = actor_obj->state_stack[slot_base + 1];
    table[fn_idx](actor_obj);
}

static void Cornell_PushAndDispatchState(CornellActorObject *actor_obj, const CornellNodeFn *table) {
    s16 next_depth = (s16)(actor_obj->state_depth + 1);
    s32 slot_base = (s32)next_depth * 2;
    u8 fn_idx;

    actor_obj->state_depth = next_depth;
    actor_obj->state_stack[slot_base] += 1;
    fn_idx = actor_obj->state_stack[slot_base + 1];
    table[fn_idx](actor_obj);
    actor_obj->state_depth -= 1;
}

static void Cornell_BeginMoveState(
    CornellActorObject *actor_obj,
    u32 action_bit,
    u16 anim_bit,
    s32 anim_alt,
    s32 anim_normal,
    u16 combat_mask
) {
    CornellActorWork *actor = actor_obj->actor_data;
    CornellMotionCtrl *motion = &actor->player.motion_ctrl_a;
    void *raw_sys = &gWorkMem_0110;
    CvlDualSlotState *sys_state = raw_sys;
    u8 *entry_ptr;
    s32 anim_id;
    s32 input_ctx = 0;

    actor->action_flags = (actor->action_flags & ~0x700U) | action_bit;
    actor->player.anim_flags = (u16)((actor->player.anim_flags & 0xFFF1U) | anim_bit);

    if (motion->flags & 2U) {
        motion->slots[motion->flags & 1U].state_word = 0U;
    }

    if (sys_state->slots[0].flags != 0 && (sys_state->slots[0].reserved & 0x2000U)) {
        anim_id = anim_alt;
    } else {
        anim_id = anim_normal;
    }

    memcpy(&input_ctx, gWorkMem_0394, sizeof(input_ctx));
    entry_ptr = InputSave_Step_0068(motion, &gStaticData_0056, anim_id, input_ctx);
    if (entry_ptr != NULL && (actor->player.combat_flags & combat_mask)) {
        *entry_ptr |= 0x10U;
    }

    motion->flags &= (u8)~0x02U;
    CoreObj_Leaf_0039(actor_obj->state_stack, &actor_obj->state_depth);
    Cornell_AdvanceSubState(actor_obj, sCornellSubStateTable);
}

static void Cornell_StepMoveState(
    CornellActorObject *actor_obj,
    u16 f1_clear_mask,
    u16 end_clear_mask,
    s32 dampen_vel
) {
    CornellActorWork *actor = actor_obj->actor_data;
    CharCornellACornellPlayerWork *player = &actor->player;
    s16 next_id;

    GfxModel_Step_0023(actor_obj);
    next_id = player->anim_next_id;
    if (next_id == 0xF1) {
        player->anim_flags &= f1_clear_mask;
        next_id = player->anim_next_id;
    }
    if (next_id == -1) {
        player->status_flags |= 0x20000000U;
    }

    GfxModel_Math_0033(actor_obj);
    if (dampen_vel) {
        player->vel.x = (f32)(player->vel.x * 0.7);
        player->vel.z = (f32)(player->vel.z * 0.7);
    }
    if (player->status_flags & 0x20000000U) {
        player->anim_flags &= end_clear_mask;
    }
}

void * CharCornellA_Math_0001(void *node) {
    CornellActorObject *actor_obj = node;

    GfxModel_Math_0012(gWorkMem_0463);
    if (actor_obj->flags & 0x1000U) {
        CornellActorWork *actor = actor_obj->actor_data;
        CharCornellACornellPlayerWork *player = &actor->player;
        CharCornellACornellModelNode *fig = actor_obj->figure;

        if (gWorkMem_0494 != 0) {
            if (sCornellFreezeState == 0) {
                sCornellFreezeState = gWorkMem_0494;
                actor->action_flags &= 0xFFC01808U;
                player->status_flags &= 0x73FFFFFFU;
                player->state_flags_0A = 0;
                player->anim_flags = 0;
                player->state_flags_08 &= 0xF7FFU;
            }
            return NULL;
        }

        if (sCornellFreezeState != 0) {
            s32 input_ctx = 0;

            sCornellFreezeState = 0;
            player->pos.x = fig->pos.x;
            player->pos.y = fig->pos.y;
            player->vel.x = 0.0f;
            player->vel.y = 0.0f;
            player->vel.z = 0.0f;
            player->pos.z = fig->pos.z;
            memcpy(&input_ctx, gWorkMem_0394, sizeof(input_ctx));
            CoreMath_Leaf_0056(&player->motion_ctrl_a, 4);
            InputSave_Step_0066(&player->motion_ctrl_a, &gStaticData_0056, 0, input_ctx);
            player->motion_ctrl_a.flags &= (u8)~0x02U;
            CoreObj_Leaf_0047(actor_obj->state_stack, &actor_obj->state_depth, 1);
        }

        player->flags_04 = 0;
        if (player->timer_EE != 0) {
            player->timer_EE -= 1;
            actor->action_flags |= 0x20000000U;
        } else {
            actor->action_flags &= 0xDFFFFFFFU;
        }

        if (player->timer_EC != 0) {
            player->timer_EC -= 1;
            actor->action_flags |= 0x60000000U;
        } else {
            actor->action_flags &= 0xBFFFFFFFU;
        }

        if (player->timer_F0 != 0) {
            player->timer_F0 -= 1;
        }
        if (player->timer_F4 != 0) {
            player->timer_F4 -= 1;
        }
        if (player->timer_F6 != 0) {
            player->timer_F6 -= 1;
        }

        if (GfxModel_Leaf_0059(actor_obj) != 0) {
            CoreObj_Leaf_0047(actor_obj->state_stack, &actor_obj->state_depth, 2);
        } else {
            GfxModel_Math_0085(actor_obj);
        }

        if (GfxModel_Leaf_0090(actor_obj) != 0) {
            CoreObj_Leaf_0047(actor_obj->state_stack, &actor_obj->state_depth, 4);
        }
    }

    Cornell_PushAndDispatchState(actor_obj, sCornellMainTable);

    if (actor_obj->flags & 0x1000U) {
        GfxRender_Math_0005(actor_obj);
        GfxModel_Leaf_0026(actor_obj);
        GfxModel_Leaf_0014();
        GfxModel_Leaf_0024(actor_obj);
    }
    return NULL;
}

void * CharCornellA_Leaf_0002(void *node) {
    CornellActorObject *actor_obj = node;

    Cornell_PushAndDispatchState(actor_obj, sCornellLifecycleTable);
    return NULL;
}

void * CharCornellA_Leaf_0003(void *node) {
    CornellActorObject *actor_obj = node;
    CornellActorWork *actor = actor_obj->actor_data;
    CharCornellACornellModelNode *fig = actor_obj->figure;
    CornellVfxNode *vfx_root = GfxVfx_Step_0008(fig);
    CornellVfxNode *child;

    if (vfx_root == NULL) {
        return NULL;
    }

    actor->vfx_root = vfx_root;
    vfx_root->mode_flags = (u16)(((vfx_root->mode_flags & 0xF9FFU) & 0xFFFCU) | 1U);

    child = GfxVfx_Step_0010(fig->first_child->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_root, child, 0xE);
    child->flags_00 &= 0xFBFFU;
    child->angle_16 = -0x4000;
    child->offset.x = -12.0f;
    child->width_min = 28.0f;
    child->width_max = 60.0f;

    child = GfxVfx_Step_0010(fig->first_child->first_child->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_root, child, 0xE);
    child->flags_00 &= 0xFBFFU;
    child->angle_16 = -0x8000;
    child->offset.y = 2.0f;
    child->width_min = 8.0f;
    child->width_max = 22.0f;

    child = GfxVfx_Step_0010(fig->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_root, child, 0xF);
    child->mode_flags = (u16)((child->mode_flags & 0x8FFFU) | 0x2000U);
    child->flags_00 &= 0xFAFFU;
    child->angle_16 = -0x4000;
    child->count_02 = 2;
    child->param_06 = 0x320;
    child->width_min = 30.0f;
    child->width_max = 70.0f;

    actor->player.state_flags_08 = (u16)(actor->player.state_flags_08 | 0xE000U);
    return vfx_root;
}

void CharCornellA_Step_0004(void *node) {
    CornellActorObject *actor_obj = node;
    s32 max_size = 0;
    void *dma_buf;
    s32 seg_id;
    s32 i;

    for (i = 0; i < 2; i++) {
        s32 size = (s32)((sCornellSegRanges[i].end_addr & 0xFFFFFFU) - (sCornellSegRanges[i].start_addr & 0xFFFFFFU));
        if (max_size < size) {
            max_size = size;
        }
    }

    dma_buf = CoreObj_Step_0066(actor_obj, 0, max_size, 8);
    seg_id = CharCornellA_Leaf_0009();
    Archive_Step_0045(gPiDmaQueue, seg_id, dma_buf, gWorkMem_0465);
    Archive_Step_0035(seg_id);
    CoreObj_Leaf_0039(actor_obj->state_stack, &actor_obj->state_depth);
}

void * CharCornellA_Step_0005(void *node) {
    CornellActorObject *actor_obj = node;
    u32 load_done = 0;

    memcpy(&load_done, gWorkMem_0465, sizeof(load_done));
    if (load_done != 0U) {
        GfxModel_Step_0011();
        CoreObj_Leaf_0039(actor_obj->state_stack, &actor_obj->state_depth);
        Cornell_AdvanceSubState(actor_obj, sCornellLifecycleTable);
    }
    return NULL;
}

void * CharCornellA_Leaf_0006(void *node) {
    CornellActorObject *actor_obj = node;
    u32 load_done = 0;

    memcpy(&load_done, gWorkMem_0465, sizeof(load_done));
    if (load_done != 0U) {
        CoreObj_Leaf_0039(actor_obj->state_stack, &actor_obj->state_depth);
        Cornell_AdvanceSubState(actor_obj, sCornellLifecycleTable);
    }
    return NULL;
}

void * CharCornellA_Math_0007(void *node) {
    CornellActorObject *actor_obj = node;
    CornellActorWork *actor;
    CharCornellACornellPlayerWork *player;
    CornellArchiveEntry *archive_entry;
    CharCornellACornellModelNode *root_fig;
    CharCornellACornellModelNode *limb;
    CornellActorObject *child_obj;
    void *col_handle;
    CvlSpriteEntity *col_sprite;
    const void *raw_ptr;
    const CornellNodeFn *main_tbl = sCornellMainTable;
    CornellCheckFn step_0021_fn = CharCornellA_Step_0021;
    CornellInputStepFn step_0060_fn = InputSave_Step_0060;
    CornellInputStepFn step_0064_fn = InputSave_Step_0064;
    void *rw_ptr;
    u32 addr_bits = 0;
    s32 fn_bits = 0;
    s32 archive_bits = 0;
    s32 pos_bits = 0;
    s32 actor_bits = 0;
    s32 input_ctx = 0;
    f64 frame_scale;
    f32 param_29c;

    if (CoreObj_Step_0067(actor_obj, 0, 0x314, 0) == 0) {
        actor_obj->callback(actor_obj);
        return NULL;
    }

    gWorkMem_0436 = 0;
    memcpy(&gWorkMem_0118, &main_tbl, sizeof(gWorkMem_0118) < sizeof(main_tbl) ? sizeof(gWorkMem_0118) : sizeof(main_tbl));
    memcpy(&gWorkMem_0158, &step_0021_fn, sizeof(gWorkMem_0158) < sizeof(step_0021_fn) ? sizeof(gWorkMem_0158) : sizeof(step_0021_fn));
    raw_ptr = sCornellActionParams;
    memcpy(&gWorkMem_0166, &raw_ptr, sizeof(gWorkMem_0166) < sizeof(raw_ptr) ? sizeof(gWorkMem_0166) : sizeof(raw_ptr));

    actor = actor_obj->actor_data;
    archive_entry = Archive_Step_0080(actor_obj);
    actor->player.archive_handle = archive_entry;
    player = &actor->player;

    root_fig = CoreObj_Math_0135(0x10, archive_entry->model_data, &sCornellModelFormA);
    actor_obj->figure = root_fig;
    raw_ptr = &gStaticData_0054;
    memcpy(&addr_bits, &raw_ptr, sizeof(addr_bits));
    root_fig->seg_offset = addr_bits & 0xFFFFFFU;

    memcpy(&archive_bits, &archive_entry, sizeof(archive_bits) < sizeof(archive_entry) ? sizeof(archive_bits) : sizeof(archive_entry));
    rw_ptr = &root_fig->pos;
    memcpy(&pos_bits, &rw_ptr, sizeof(pos_bits) < sizeof(rw_ptr) ? sizeof(pos_bits) : sizeof(rw_ptr));
    Archive_Leaf_0085(archive_bits, 0xC0000, 0);
    Archive_Leaf_0085(archive_bits, 0x200001, pos_bits);

    root_fig->first_child->first_child->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->first_child->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->first_child->first_child->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->next_sibling->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->vis_flags |= 2U;
    root_fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child->vis_flags |= 2U;

    limb = root_fig->first_child->first_child->first_child->next_sibling->next_sibling->next_sibling;
    limb->scale.z = 0.1f;
    limb->type_flags |= 8U;
    limb->scale.y = limb->scale.z;
    limb->scale.x = limb->scale.z;

    limb = root_fig->first_child->first_child->first_child->first_child;
    limb->scale.z = 0.1f;
    limb->scale.y = 0.1f;
    limb->type_flags |= 8U;
    limb->scale.x = 0.1f;

    limb = root_fig->first_child->first_child->next_sibling->next_sibling->next_sibling;
    limb->scale.z = 0.1f;
    limb->scale.y = 0.1f;
    limb->type_flags |= 8U;
    limb->scale.x = 0.1f;

    CharCornellA_Step_0012(actor_obj);

    frame_scale = gGameState.state_field_000C;
    player->gravity = (f32)((220.0 / frame_scale) / (1.0 - frame_scale));
    player->speed_274 = 18.9f;
    player->speed_278 = 13.9f;
    player->speed_27C = 6.0f;
    player->speed_280 = 4.5f;
    player->param_284 = (f32)(3.2 / gGameState.state_field_000C);
    player->param_28C = (f32)(20.0 / gGameState.state_field_000C);
    player->param_294 = (f32)(40.0 / gGameState.state_field_000C);
    player->param_29C = (f32)(55.0 / gGameState.state_field_000C);
    player->param_290 = 0.25f;
    player->param_298 = 0.25f;
    player->param_288 = 0.2f;
    param_29c = player->param_29C;
    player->param_2A0 = 0.6f;
    player->param_2A4 = 0.13f;
    player->param_2A8 = 0.06f;
    player->param_2AC = 0.025f;
    player->param_2B0 = 0.03f;
    player->param_2B4 = 0.02f;
    player->param_2BC = param_29c;
    player->param_2B8 = 0.275f;
    player->combat_flags |= 0x8110U;
    player->param_2C4 = player->param_294;
    player->param_2C0 = (f32)(param_29c * 0.8);

    child_obj = ObjectNode_CreateChild(actor_obj, 0x8E);
    child_obj->state_stack[1] = 0;
    child_obj = ObjectNode_CreateChild(actor_obj, 0x8E);
    child_obj->state_stack[1] = 1;
    child_obj = ObjectNode_CreateChild(actor_obj, 0x8E);
    child_obj->state_stack[1] = 2;
    ObjectNode_CreateChild(actor_obj, 0x8F);
    child_obj = ObjectNode_CreateChild(actor_obj, 0x98);
    child_obj->figure = root_fig;
    child_obj = ObjectNode_CreateChild(actor_obj, 0x99);
    child_obj->figure = root_fig;
    child_obj = ObjectNode_CreateChild(actor_obj, 0x9A);
    child_obj->figure = root_fig;

    memcpy(&actor_bits, &actor_obj, sizeof(actor_bits) < sizeof(actor_obj) ? sizeof(actor_bits) : sizeof(actor_obj));
    col_handle = WorldCol_Step_0055(root_fig->first_child, 1.4f, 0x20000, actor_bits);
    if (col_handle != NULL) {
        col_sprite = UiSprite_Step_0162(col_handle);
        col_sprite->attributes |= 0x400U;
    }
    if (col_handle != NULL) {
        col_sprite = UiSprite_Step_0162(col_handle);
        col_sprite->attributes |= 0x20000000U;
    }

    CharCornellA_Leaf_0003(actor_obj);

    memcpy(&input_ctx, gWorkMem_0394, sizeof(input_ctx));
    memcpy(&fn_bits, &step_0060_fn, sizeof(fn_bits) < sizeof(step_0060_fn) ? sizeof(fn_bits) : sizeof(step_0060_fn));
    CoreMath_Step_0055(&player->motion_ctrl_a, 0x10, 4, fn_bits, 0);
    InputSave_Step_0066(&player->motion_ctrl_a, &gStaticData_0056, 0, input_ctx);
    CoreMath_Math_0092(&player->motion_ctrl_a, root_fig);

    player->motion_index = 4;
    memcpy(&fn_bits, &step_0064_fn, sizeof(fn_bits) < sizeof(step_0064_fn) ? sizeof(fn_bits) : sizeof(step_0064_fn));
    CoreMath_Step_0055(&player->motion_ctrl_b, 0x10, 4, fn_bits, 2);
    InputSave_Step_0066(&player->motion_ctrl_b, &gStaticData_0056, 0, input_ctx);
    CoreMath_Math_0092(&player->motion_ctrl_b, root_fig);

    actor_obj->flags |= 0x1000U;
    raw_ptr = actor_obj;
    memcpy(&gGameState.state_field_295C, &raw_ptr, sizeof(gGameState.state_field_295C) < sizeof(raw_ptr) ? sizeof(gGameState.state_field_295C) : sizeof(raw_ptr));
    memcpy(&gGameState.state_field_2960, &actor_obj->figure, sizeof(gGameState.state_field_2960));
    raw_ptr = actor;
    memcpy(&gGameState.state_field_2964, &raw_ptr, sizeof(gGameState.state_field_2964) < sizeof(raw_ptr) ? sizeof(gGameState.state_field_2964) : sizeof(raw_ptr));
    raw_ptr = player;
    memcpy(&gWorkMem_0462, &raw_ptr, sizeof(gWorkMem_0462) < sizeof(raw_ptr) ? sizeof(gWorkMem_0462) : sizeof(raw_ptr));
    gGameState.state_field_2908 |= 0x20000000;

    CoreObj_Leaf_0039(actor_obj->state_stack, &actor_obj->state_depth);
    Cornell_AdvanceSubState(actor_obj, sCornellLifecycleTable);
    return NULL;
}

s16 CharCornellA_Leaf_0008(void *node) {
    CornellActorObject *actor_obj = node;
    u32 work_flags = 0;

    memcpy(&work_flags, gWorkMem_0447, sizeof(work_flags));
    if (work_flags & 0x10000000U) {
        actor_obj->state_stack[actor_obj->state_depth * 2 - 2] = 0;
        CoreObj_Leaf_0037(actor_obj->state_stack, &actor_obj->state_depth);
    }
    GfxModel_Step_0023(actor_obj);
    return 0;
}

s32 CharCornellA_Leaf_0009(void) {
    if (gWorkMem_0437 != 0) {
        return 0x60;
    }
    return 0x61;
}

s32 CharCornellA_Leaf_0010(void *fig_node, s32 unused, void *cursor_ptr) {
    CharCornellACornellModelNode *model = fig_node;
    const CornellModelPartEntry **cursor = cursor_ptr;
    s32 variant_idx = (gWorkMem_0437 != 0) ? 0 : 1;
    s32 bit_idx = sCornellPartBitIndex;

    (void)unused;
    sCornellPartBitIndex = bit_idx + 1;

    if (((1U << bit_idx) & sCornellSkipPartMasks[variant_idx]) != 0U) {
        model->type_flags |= 0x8000U;
        if (variant_idx == 0) {
            *cursor += 1;
        }
    } else {
        const CornellModelPartEntry *part = *cursor;

        model->type_flags &= 0x7FFFU;
        model->model_id = model->parent->model_id;
        if (part->flags & 0x2000) {
            model->display_list = part->display_list | 0x40000000U;
        } else {
            model->display_list = part->display_list;
        }
        model->pos.x = (f32)part->offset_x / 15.0f;
        model->pos.y = (f32)part->offset_y / 15.0f;
        model->pos.z = (f32)part->offset_z / 15.0f;
        *cursor += 1;
    }
    return 0;
}

s32 CharCornellA_Leaf_0011(void *node, s32 form_index) {
    CornellActorObject *actor_obj = node;
    CharCornellACornellModelNode *root_fig = actor_obj->figure;
    const CornellModelDef *model_def = sCornellModelDefs[form_index];
    const CornellModelPartEntry *cursor;
    const CornellModelPartEntry **cursor_addr = &cursor;
    Vec3f saved_pos = root_fig->first_child->pos;
    CornellModelWalkFn fn_ptr = CharCornellA_Leaf_0010;
    void *cb_ptr = NULL;
    s32 cursor_bits = 0;
    s32 cursor_addr_bits = 0;

    root_fig->model_id = model_def->model_id;
    sCornellPartBitIndex = 0;
    cursor = model_def->parts;

    memcpy(&cb_ptr, &fn_ptr, sizeof(cb_ptr) < sizeof(fn_ptr) ? sizeof(cb_ptr) : sizeof(fn_ptr));
    memcpy(&cursor_bits, &cursor, sizeof(cursor_bits) < sizeof(cursor) ? sizeof(cursor_bits) : sizeof(cursor));
    memcpy(&cursor_addr_bits, &cursor_addr, sizeof(cursor_addr_bits) < sizeof(cursor_addr) ? sizeof(cursor_addr_bits) : sizeof(cursor_addr));
    CoreObj_Leaf_0115(root_fig->first_child, cb_ptr, cursor_bits, cursor_addr_bits);

    root_fig->first_child->pos = saved_pos;
    if (form_index == 0) {
        root_fig->display_list = CVL_SEG06_OFF_007D50 | 0x40000000U;
        root_fig->first_child->first_child->next_sibling->geom_offset = CVL_SEG06_OFF_0078D8;
        root_fig->first_child->first_child->next_sibling->next_sibling->geom_offset = CVL_SEG06_OFF_007B10;
    } else if (form_index == 1) {
        root_fig->display_list = CVL_SEG06_OFF_009180 | 0x40000000U;
        root_fig->first_child->first_child->next_sibling->geom_offset = CVL_SEG06_OFF_008B40;
        root_fig->first_child->first_child->next_sibling->next_sibling->geom_offset = CVL_SEG06_OFF_008DF8;
    }
    return 0;
}

s32 CharCornellA_Step_0012(void *node) {
    s32 form_index = (gWorkMem_0437 != 0) ? 0 : 1;

    return CharCornellA_Leaf_0011(node, form_index);
}

void * CharCornellA_Leaf_0013(void *node, void *unused) {
    CornellActorObject *actor_obj = node;
    CornellActorWork *actor = actor_obj->actor_data;
    CharCornellACornellPlayerWork *player = &actor->player;
    const CornellNodeFn *main_table = NULL;
    CornellCheckFn check_fn = NULL;

    (void)unused;
    memcpy(&main_table, &gWorkMem_0118, sizeof(main_table) < sizeof(gWorkMem_0118) ? sizeof(main_table) : sizeof(gWorkMem_0118));
    memcpy(&check_fn, &gWorkMem_0158, sizeof(check_fn) < sizeof(gWorkMem_0158) ? sizeof(check_fn) : sizeof(gWorkMem_0158));

    if ((player->status_flags & 0x80000000U) == 0U) {
        u32 action_flags = actor->action_flags;

        if (action_flags & 0x3C000U) {
            actor->action_flags = action_flags & ~0x700U;
            player->anim_flags = (u16)((player->anim_flags & 0xFFF1U) & 0x777FU);
            CoreObj_Leaf_0044(actor_obj->state_stack, &actor_obj->state_depth, 3);
            Cornell_AdvanceSubState(actor_obj, main_table);
            return NULL;
        }

        if (check_fn(actor_obj) != 0) {
            actor->action_flags &= ~0x700U;
            player->anim_flags &= 0xFFF1U;
            CoreObj_Leaf_0047(actor_obj->state_stack, &actor_obj->state_depth, 0);
        }

        if (player->status_flags & 0x20000000U) {
            actor->action_flags &= ~0x7E0U;
            player->anim_flags = (u16)((player->anim_flags & 0xFFF1U) & 0x777FU);
            player->vel.x = 0.0f;
            player->vel.z = 0.0f;
            CoreObj_Leaf_0044(actor_obj->state_stack, &actor_obj->state_depth, 1);
            Cornell_AdvanceSubState(actor_obj, main_table);
            return NULL;
        }
    }

    Cornell_PushAndDispatchState(actor_obj, sCornellSubStateTable);
    return NULL;
}

void * CharCornellA_Leaf_0014(void *node) {
    CornellActorObject *actor_obj = node;
    CornellActorWork *actor = actor_obj->actor_data;
    u16 anim_flags = actor->player.anim_flags;

    if (anim_flags & 0x8000U) {
        CoreObj_Leaf_0044(actor_obj->state_stack, &actor_obj->state_depth, 1);
        Cornell_AdvanceSubState(actor_obj, sCornellSubStateTable);
    } else if (anim_flags & 0x800U) {
        CoreObj_Leaf_0044(actor_obj->state_stack, &actor_obj->state_depth, 3);
        Cornell_AdvanceSubState(actor_obj, sCornellSubStateTable);
    } else if (anim_flags & 0x80U) {
        CoreObj_Leaf_0044(actor_obj->state_stack, &actor_obj->state_depth, 5);
        Cornell_AdvanceSubState(actor_obj, sCornellSubStateTable);
    }
    return NULL;
}

void * CharCornellA_Leaf_0015(void *node) {
    Cornell_BeginMoveState(node, 0x200U, 8U, 0x1C, 0x1A, 0x4000U);
    return NULL;
}

s32 CharCornellA_Leaf_0016(void *node) {
    Cornell_StepMoveState(node, 0x7FFFU, 0xFFF7U, 1);
    return 0;
}

void * CharCornellA_Leaf_0017(void *node) {
    Cornell_BeginMoveState(node, 0x100U, 4U, 0x1E, 0x1B, 0x400U);
    return NULL;
}

s32 CharCornellA_Leaf_0018(void *node) {
    Cornell_StepMoveState(node, 0xF7FFU, 0xFFFBU, 0);
    return 0;
}

void * CharCornellA_Leaf_0019(void *node) {
    Cornell_BeginMoveState(node, 0x400U, 2U, 0x21, 0x20, 0x40U);
    return NULL;
}

s32 CharCornellA_Leaf_0020(void *node) {
    Cornell_StepMoveState(node, 0xFF7FU, 0xFFFDU, 0);
    return 0;
}
