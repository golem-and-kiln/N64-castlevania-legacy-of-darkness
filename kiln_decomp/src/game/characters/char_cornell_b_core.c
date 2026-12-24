/* Core actor lifecycle, model setup, and top-level state dispatch for alternate Cornell. */

#include "game_api.h"
#include "characters/char_cornell_b_core.h"

static void cornell_b_dispatch_00(void *node) {
    CharCornellB_Leaf_0002(node);
}

static void cornell_b_dispatch_01(void *node) {
    GfxModel_Math_0034(node, 0);
}

static void cornell_b_dispatch_02(void *node) {
    GfxModel_Leaf_0042(node);
}

static void cornell_b_dispatch_03(void *node) {
    GfxModel_Leaf_0061(node);
}

static void cornell_b_dispatch_04(void *node) {
    GfxModel_Leaf_0087(node, NULL);
}

static void cornell_b_dispatch_05(void *node) {
    GfxModel_Leaf_0110(node);
}

static void cornell_b_dispatch_06(void *node) {
    GfxRender_Leaf_0022(node);
}

static void cornell_b_dispatch_07(void *node) {
    GfxModel_Leaf_0091(node);
}

static void cornell_b_dispatch_08(void *node) {
    GfxModel_Leaf_0115(node);
}

static void cornell_b_dispatch_09(void *node) {
    (void)node;
    GfxRender_Leaf_0004();
}

static void cornell_b_dispatch_10(void *node) {
    GfxRender_Step_0008(node);
}

static void cornell_b_dispatch_11(void *node) {
    GfxRender_Leaf_0026(node);
}

static const CornellNodeFn sCornellRootTable[12] = {
    cornell_b_dispatch_00,
    cornell_b_dispatch_01,
    cornell_b_dispatch_02,
    cornell_b_dispatch_03,
    cornell_b_dispatch_04,
    cornell_b_dispatch_05,
    cornell_b_dispatch_06,
    cornell_b_dispatch_07,
    cornell_b_dispatch_08,
    cornell_b_dispatch_09,
    cornell_b_dispatch_10,
    cornell_b_dispatch_11,
};

static u32 sCornellPauseToken = 0;
static u32 sCornellPoseBitIndex = 0;

static const u32 sCornellSkipMasks[2] = {
    0x00401800U,
    0x00380440U,
};

static const CornellSegRange sCornellSegRanges[2] = {
    { 0x06000000U, 0x06007220U },
    { 0x06000000U, 0x060084C0U },
};

static CornellModelDesc0 sCornellModel0 = {
    0x64,
    {
        { 0x06006130U,  0x4000,  0x0000,  0x04FB, (s16)0xFFF1 },
        { 0x06007208U,  0x6000,  0x0000,  0x0000,  0x0000 },
        { 0x06006500U,  0x0000,  0x020D,  0x0000,  0x0000 },
        { 0x06006750U,  0x4000,  0x0159,  0x0000,  0x00D1 },
        { 0x06006888U, (s16)0xC000,  0x013B,  0x0000,  0x0000 },
        { 0x060068E8U, (s16)0xC000,  0x010D,  0x0000,  0x0000 },
        { 0x06006928U, (s16)0x8000, (s16)0xFFE3, (s16)0xFFF2,  0x001E },
        { 0x06006998U,  0x4000,  0x0159,  0x0000, (s16)0xFF2E },
        { 0x06006AA8U, (s16)0xC000,  0x013B,  0x0000,  0x0000 },
        { 0x06006B08U, (s16)0xC000,  0x010E,  0x0000,  0x0000 },
        { 0x06006B48U, (s16)0x8000, (s16)0xFFE2, (s16)0xFFF1, (s16)0xFFE3 },
        { 0x06006BB8U,  0x0000,  0x0000,  0x0000,  0x0000 },
        { 0x06006BC0U, (s16)0x8000,  0x0000,  0x0000,  0x0000 },
        { 0x06006C20U,  0x4000,  0x00F0, (s16)0xFFF1,  0x0068 },
        { 0x06006CA0U, (s16)0xC000,  0x01C2,  0x0000,  0x0000 },
        { 0x06006DB8U, (s16)0x8000,  0x01EF,  0x0000,  0x0000 },
        { 0x06006E50U,  0x4000,  0x00F0, (s16)0xFFF2, (s16)0xFF97 },
        { 0x06006ED0U, (s16)0xC000,  0x01C2,  0x0000,  0x0000 },
        { 0x06006FE8U, (s16)0x8000,  0x01EF,  0x0000,  0x0000 },
        { 0x06007030U,  0x0000,  0x0000,  0x0000,  0x0000 },
        { 0x06007120U,  0x0000,  0x0000,  0x0000,  0x0000 },
        { 0x060071C0U,  0x0000,  0x0000,  0x0000,  0x0000 },
        { 0x060071F0U, (s16)0x8000,  0x0000,  0x0000,  0x0000 },
    },
};

static const CornellModelDesc1 sCornellModel1 = {
    0x65,
    {
        { 0x06007540U,  0x4000,  0x0000,  0x04FA, (s16)0xFFF1 },
        { 0x06008498U,  0x6000,  0x0000,  0x0000,  0x0000 },
        { 0x06007A30U,  0x0000,  0x020D,  0x0000,  0x0000 },
        { 0x060084A8U,  0x6000,  0x0159,  0x0000,  0x00D1 },
        { 0x06007D40U, (s16)0xC000,  0x013B,  0x0000,  0x0000 },
        { 0x06007E00U, (s16)0x8000,  0x010D,  0x0000,  0x0000 },
        { 0x06007E40U,  0x4000,  0x0159,  0x0000, (s16)0xFF2E },
        { 0x06007EA0U, (s16)0xC000,  0x013B,  0x0000,  0x0000 },
        { 0x06007F60U, (s16)0x8000,  0x010E,  0x0000,  0x0000 },
        { 0x06007FA0U,  0x0000,  0x0000,  0x0000,  0x0000 },
        { 0x06008040U, (s16)0x8000,  0x0000,  0x0000,  0x0000 },
        { 0x060080F0U,  0x4000,  0x00F0, (s16)0xFFF1,  0x0068 },
        { 0x06008170U, (s16)0xC000,  0x01C2,  0x0000,  0x0000 },
        { 0x060081F0U, (s16)0x8000,  0x01EF,  0x0000,  0x0000 },
        { 0x06008250U,  0x4000,  0x00F0, (s16)0xFFF2, (s16)0xFF97 },
        { 0x060082D0U, (s16)0xC000,  0x01C2,  0x0000,  0x0000 },
        { 0x06008350U, (s16)0x8000,  0x01EF,  0x0000,  0x0000 },
        { 0x06008398U, (s16)0x8000,  0x0000,  0x0000,  0x0000 },
    },
};

static u32 sCornellAnimParamTable[24] = {
    0x238EDC72U, 0x2000E000U, 0x43340000U,
    0x7FFF8000U, 0x31C7C000U, 0x41C80000U,
    0x7FFF8000U, 0x31C7C000U, 0x42C80000U,
    0x6000A000U, 0x31C7C000U, 0x42C80000U,
    0x238EDC72U, 0x2000E000U, 0x43340000U,
    0x4000C000U, 0x2AAAD556U, 0x43160000U,
    0x31C7CE39U, 0x2AAAD556U, 0x43340000U,
    0x2AAAD556U, 0x38E3D556U, 0x43340000U,
};

static void cornell_init_00(void *node) {
    CharCornellB_Step_0004(node);
}

static void cornell_init_01(void *node) {
    CharCornellB_Step_0005(node);
}

static void cornell_init_02(void *node) {
    CharCornellB_Leaf_0006(node);
}

static void cornell_init_03(void *node) {
    CharCornellB_Math_0007(node);
}

static void cornell_init_04(void *node) {
    CharCornellB_Leaf_0008(node);
}

static const CornellNodeFn sCornellInitTable[5] = {
    cornell_init_00,
    cornell_init_01,
    cornell_init_02,
    cornell_init_03,
    cornell_init_04,
};

static void cornell_action_00(void *node) {
    CharCornellB_Leaf_0014(node);
}

static void cornell_action_01(void *node) {
    CharCornellB_Leaf_0015(node);
}

static void cornell_action_02(void *node) {
    CharCornellB_Leaf_0016(node);
}

static void cornell_action_03(void *node) {
    CharCornellB_Leaf_0017(node);
}

static void cornell_action_04(void *node) {
    CharCornellB_Leaf_0018(node);
}

static void cornell_action_05(void *node) {
    CharCornellB_Leaf_0019(node);
}

static void cornell_action_06(void *node) {
    CharCornellB_Leaf_0020(node);
}

static void cornell_action_07(void *node) {
    CharCornellB_Step_0023(node);
}

static void cornell_action_08(void *node) {
    CharCornellB_Leaf_0035(node);
}

static void cornell_action_09(void *node) {
    CharCornellB_Leaf_0044(node);
}

static const CornellNodeFn sCornellActionTable[10] = {
    cornell_action_00,
    cornell_action_01,
    cornell_action_02,
    cornell_action_03,
    cornell_action_04,
    cornell_action_05,
    cornell_action_06,
    cornell_action_07,
    cornell_action_08,
    cornell_action_09,
};

/* Dispatches the 5-state initialization/step sub-machine */
static void cornell_b_dispatch_init_state(u8 state, void *node) {
    if (state < 5U) {
        sCornellInitTable[state](node);
    }
}

/* Dispatches the 10-state primary movement/action sub-machine */
static void cornell_b_dispatch_action_state(u8 state, void *node) {
    if (state < 10U) {
        sCornellActionTable[state](node);
    }
}

/* Shared helper for starting locomotion/idle animation states */
static void cornell_b_enter_motion_state(CornellObjectNode *node, u32 work_flag_bit, u16 actor_flag_bit,
                                         s32 alt_anim_id, s32 base_anim_id, u16 ext_flag_mask) {
    CornellWork *work = node->work;
    CornellActor *actor = &work->actor;
    CharCornellBCornellAnimSlot *slots = actor->anim_slots;
    void *sub_raw = gWorkMem_0110;
    const CornellSubFlags *sub_flags = sub_raw;
    s32 save_ctx = 0;
    s32 anim_id;
    u8 *anim_res;

    work->flags0 = (work->flags0 & ~0x700U) | work_flag_bit;
    actor->flags_0C = (actor->flags_0C & 0xFFF1U) | actor_flag_bit;

    if (slots[0].flags & 2U) {
        slots[slots[0].flags & 1U].active = 0;
    }

    memcpy(&save_ctx, gWorkMem_0394, sizeof(save_ctx));
    if (sub_flags->active != 0 && (sub_flags->mode_flags & 0x2000U)) {
        anim_id = alt_anim_id;
    } else {
        anim_id = base_anim_id;
    }
    anim_res = InputSave_Step_0068(&slots[0], gStaticData_0056, anim_id, save_ctx);
    if (anim_res != NULL && (actor->flags_0E & ext_flag_mask)) {
        *anim_res |= 0x10U;
    }

    slots[0].flags &= 0xFDU;
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    node->state_slots[node->state_depth].counter++;
    cornell_b_dispatch_action_state(node->state_slots[node->state_depth].state, node);
}

/* Shared helper for stepping locomotion/idle animation states */
static void cornell_b_step_motion_state(CornellObjectNode *node, u16 clear_mask_f1, u16 clear_mask_done,
                                        s32 damp_velocity) {
    CornellWork *work = node->work;
    CornellActor *actor = &work->actor;
    s16 anim_state;

    GfxModel_Step_0023(node);
    anim_state = actor->anim_status;
    if (anim_state == 0xF1) {
        actor->flags_0C &= clear_mask_f1;
        anim_state = actor->anim_status;
    }
    if (anim_state == -1) {
        actor->flags0 |= 0x20000000U;
    }

    GfxModel_Math_0033(node);
    if (damp_velocity) {
        actor->vel.x = (f32)((f64)actor->vel.x * 0.7);
        actor->vel.z = (f32)((f64)actor->vel.z * 0.7);
    }
    if (actor->flags0 & 0x20000000U) {
        actor->flags_0C &= clear_mask_done;
    }
}

void * CharCornellB_Math_0001(void *node_ptr) {
    CornellObjectNode *node = node_ptr;

    GfxModel_Math_0012((s32)gWorkMem_0463);

    if (node->flags & 0x1000U) {
        CornellWork *work = node->work;
        CornellFigure *fig = node->figure;
        CornellActor *actor = &work->actor;

        if (gWorkMem_0494 != 0) {
            if (sCornellPauseToken == 0) {
                sCornellPauseToken = gWorkMem_0494;
                work->flags0 &= 0xFFC01808U;
                actor->flags0 &= 0x73FFFFFFU;
                actor->flags_0A = 0;
                actor->flags_0C = 0;
                actor->flags_08 &= 0xF7FFU;
            }
            return NULL;
        }

        if (sCornellPauseToken != 0) {
            s32 save_ctx = 0;

            sCornellPauseToken = 0;
            actor->pos.x = fig->pos.x;
            actor->pos.y = fig->pos.y;
            actor->vel.x = 0.0f;
            actor->vel.y = 0.0f;
            actor->vel.z = 0.0f;
            actor->pos.z = fig->pos.z;
            CoreMath_Leaf_0056(&actor->anim_slots[0], 4);
            memcpy(&save_ctx, gWorkMem_0394, sizeof(save_ctx));
            InputSave_Step_0066(&actor->anim_slots[0], gStaticData_0056, 0x4D, save_ctx);
            actor->anim_slots[0].flags &= 0xFDU;
            CoreObj_Leaf_0047(node->state_slots, &node->state_depth, 1);
        }

        actor->vfx_ptr_04 = NULL;
        if (actor->timer_EE != 0) {
            actor->timer_EE--;
            work->flags0 |= 0x20000000U;
        } else {
            work->flags0 &= 0xDFFFFFFFU;
        }

        if (actor->timer_EC != 0) {
            actor->timer_EC--;
            work->flags0 |= 0x60000000U;
        } else {
            work->flags0 &= 0xBFFFFFFFU;
        }

        if (actor->timer_F0 != 0) {
            actor->timer_F0--;
        }
        if (actor->timer_F4 != 0) {
            actor->timer_F4--;
        }
        if (actor->timer_F6 != 0) {
            actor->timer_F6--;
        }

        {
            void *sub_node = NULL;
            memcpy(&sub_node, &gWorkMem_0159,
                   sizeof(sub_node) < sizeof(gWorkMem_0159) ? sizeof(sub_node) : sizeof(gWorkMem_0159));
            CharCornellB_Leaf_0033(sub_node);
        }

        if (GfxModel_Leaf_0059(node) != 0) {
            CoreObj_Leaf_0047(node->state_slots, &node->state_depth, 2);
        } else {
            GfxModel_Math_0085(node);
        }

        if (GfxModel_Leaf_0090(node) != 0) {
            CoreObj_Leaf_0047(node->state_slots, &node->state_depth, 4);
        }
    }

    node->state_depth++;
    node->state_slots[node->state_depth].counter++;
    sCornellRootTable[node->state_slots[node->state_depth].state](node);
    node->state_depth--;

    if (node->flags & 0x1000U) {
        GfxRender_Math_0005(node);
        GfxModel_Leaf_0026(node);
        GfxModel_Leaf_0014();
        GfxModel_Leaf_0024(node);
    }

    return NULL;
}

void * CharCornellB_Leaf_0002(void *node_ptr) {
    CornellObjectNode *node = node_ptr;

    node->state_depth++;
    node->state_slots[node->state_depth].counter++;
    cornell_b_dispatch_init_state(node->state_slots[node->state_depth].state, node);
    node->state_depth--;
    return NULL;
}

void * CharCornellB_Leaf_0003(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    CornellWork *work = node->work;
    CornellFigure *fig = node->figure;
    CharCornellBCornellVfxNode *vfx;
    CharCornellBCornellVfxNode *child;

    vfx = GfxVfx_Step_0008(fig);
    if (vfx == NULL) {
        return NULL;
    }
    work->vfx_handle = vfx;
    vfx->flags_0A = (vfx->flags_0A & 0xF9FCU) | 1U;

    child = GfxVfx_Step_0010(fig->first_child->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, child, 0xE);
    child->flags_00 &= (s16)0xFBFF;
    child->angle_z = -0x4000;
    child->offset_x = -10.0f;
    child->size_a = 17.0f;
    child->size_b = 45.0f;

    child = GfxVfx_Step_0010(fig->first_child->first_child->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, child, 0xF);
    child->flags_00 &= (s16)0xFAFF;
    child->angle_z = -0x8000;
    child->hit_type = 2;
    child->damage = 0x258;
    child->flags_0A = (child->flags_0A & 0x8FFFU) | 0x4000U;
    child->offset_y = 3.0f;
    child->size_a = 10.0f;
    child->size_b = 26.0f;

    child = GfxVfx_Step_0010(fig->first_child, 1);
    if (child == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, child, 0xE);
    child->flags_00 &= (s16)0xFBFF;
    child->angle_z = -0x4000;
    child->size_a = 20.0f;
    child->size_b = 80.0f;

    work->actor.flags_08 |= 0xE000U;
    return vfx;
}

void CharCornellB_Step_0004(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    s32 max_size = 0;
    s32 i;
    void *dst_buf;
    s32 seg_id;

    for (i = 0; i < 2; i++) {
        s32 span = (s32)((sCornellSegRanges[i].end & 0xFFFFFFU) - (sCornellSegRanges[i].start & 0xFFFFFFU));
        if (max_size < span) {
            max_size = span;
        }
    }

    dst_buf = CoreObj_Step_0066(node, 0, (u32)max_size, 8);
    seg_id = CharCornellB_Leaf_0009();
    Archive_Step_0045((s32)gPiDmaQueue, seg_id, dst_buf, gWorkMem_0465);
    Archive_Step_0035(seg_id);
    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
}

void * CharCornellB_Step_0005(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    u32 ready = 0;

    memcpy(&ready, gWorkMem_0465, sizeof(ready));
    if (ready != 0) {
        GfxModel_Step_0011();
        CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        node->state_slots[node->state_depth].counter++;
        cornell_b_dispatch_init_state(node->state_slots[node->state_depth].state, node);
    }
    return NULL;
}

void * CharCornellB_Leaf_0006(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    u32 ready = 0;

    memcpy(&ready, gWorkMem_0465, sizeof(ready));
    if (ready != 0) {
        CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
        node->state_slots[node->state_depth].counter++;
        cornell_b_dispatch_init_state(node->state_slots[node->state_depth].state, node);
    }
    return NULL;
}

void * CharCornellB_Math_0007(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    CornellWork *work;
    CornellActor *actor;
    CornellArchiveHandle *arc;
    CornellFigure *fig;
    CornellFigure *limb;
    CornellFigure *branch_a;
    CornellFigure *branch_b;
    CornellObjectNode *child;
    void *gs_raw = &gGameState;
    const CornellGameStateHead *gs_head = gs_raw;
    f64 frame_scale;
    s32 save_ctx = 0;
    s32 col_node_bits = 0;
    void *col;

    if (CoreObj_Step_0067(node, 0, 0x2E8U, 0) == NULL) {
        node->destroy_cb(node);
        return NULL;
    }

    {
        u16 one = 1;
        const CornellNodeFn *root_tbl = sCornellRootTable;
        CornellCheckFn step_fn = CharCornellB_Step_0021;

        memcpy(&gWorkMem_0436, &one, sizeof(one));
        memcpy(&gWorkMem_0118, &root_tbl,
               sizeof(gWorkMem_0118) < sizeof(root_tbl) ? sizeof(gWorkMem_0118) : sizeof(root_tbl));
        memcpy(&gWorkMem_0158, &step_fn,
               sizeof(gWorkMem_0158) < sizeof(step_fn) ? sizeof(gWorkMem_0158) : sizeof(step_fn));
        gWorkMem_0166 = sCornellAnimParamTable;
    }

    work = node->work;
    actor = &work->actor;
    arc = Archive_Step_0080(node);
    actor->archive_handle = arc;

    fig = CoreObj_Math_0135(0x10, arc->model_root, &sCornellModel0);
    node->figure = fig;
    {
        void *static_ptr = gStaticData_0054;
        u32 static_addr = 0;
        memcpy(&static_addr, &static_ptr,
               sizeof(static_addr) < sizeof(static_ptr) ? sizeof(static_addr) : sizeof(static_ptr));
        fig->phys_addr = static_addr & 0x00FFFFFFU;
    }

    {
        s32 arc_bits = 0;
        s32 pos_bits = 0;
        void *pos_ptr = &fig->pos;

        memcpy(&arc_bits, &arc, sizeof(arc_bits) < sizeof(arc) ? sizeof(arc_bits) : sizeof(arc));
        memcpy(&pos_bits, &pos_ptr, sizeof(pos_bits) < sizeof(pos_ptr) ? sizeof(pos_bits) : sizeof(pos_ptr));
        Archive_Leaf_0085(arc_bits, 0x000C0000, 0);
        Archive_Leaf_0085(arc_bits, 0x00200001, pos_bits);
    }

    branch_a = fig->first_child->first_child;
    branch_a->flags2 |= 2U;
    branch_b = branch_a->first_child;
    branch_b->flags2 |= 2U;
    branch_b->next_sibling->flags2 |= 2U;
    branch_b->next_sibling->first_child->flags2 |= 2U;
    branch_b->next_sibling->first_child->first_child->flags2 |= 2U;
    branch_b->next_sibling->next_sibling->flags2 |= 2U;
    branch_b->next_sibling->next_sibling->first_child->flags2 |= 2U;
    branch_b->next_sibling->next_sibling->first_child->first_child->flags2 |= 2U;

    branch_b->next_sibling->first_child->first_child->first_child->flags0 |= 8;
    branch_b->next_sibling->next_sibling->first_child->first_child->first_child->flags0 |= 8;

    limb = branch_a->next_sibling->next_sibling->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    limb = limb->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    limb = limb->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    limb = limb->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    limb = branch_b->next_sibling->next_sibling->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    limb = limb->next_sibling;
    limb->flags0 |= 8;
    limb->scale.x = 0.1f;
    limb->scale.y = 0.1f;
    limb->scale.z = 0.1f;

    CharCornellB_Step_0012(node);

    frame_scale = (f64)gs_head->frame_scale;
    actor->gravity = (f32)((220.0 / frame_scale) / (1.0 - frame_scale));
    actor->stat_274 = 15.9f;
    actor->stat_278 = 9.9f;
    actor->stat_27C = 6.0f;
    actor->stat_280 = 3.5f;
    actor->stat_284 = (f32)(3.2 / frame_scale);
    actor->stat_28C = (f32)(20.0 / frame_scale);
    actor->stat_294 = (f32)(40.0 / frame_scale);
    actor->stat_29C = (f32)(55.0 / frame_scale);
    actor->stat_290 = 0.25f;
    actor->stat_298 = 0.25f;
    actor->stat_288 = 0.2f;
    actor->stat_2A0 = 0.65f;
    actor->stat_2A4 = 0.135f;
    actor->stat_2A8 = 0.06f;
    actor->stat_2AC = 0.025f;
    actor->stat_2B0 = 0.03f;
    actor->stat_2B8 = 0.25f;
    actor->stat_2BC = actor->stat_29C;
    actor->stat_2B4 = 0.023f;
    actor->flags_0E |= 0x110U;
    actor->stat_2C4 = actor->stat_294;
    actor->stat_2C0 = (f32)((f64)actor->stat_29C * 0.8);

    child = ObjectNode_CreateChild(node, 0x91);
    memcpy(&gWorkMem_0159, &child,
           sizeof(gWorkMem_0159) < sizeof(child) ? sizeof(gWorkMem_0159) : sizeof(child));
    child->state_slots[0].state = 0;

    child = ObjectNode_CreateChild(node, 0x91);
    memcpy(&gWorkMem_0161, &child,
           sizeof(gWorkMem_0161) < sizeof(child) ? sizeof(gWorkMem_0161) : sizeof(child));
    child->state_slots[0].state = 1;

    child = ObjectNode_CreateChild(node, 0x91);
    memcpy(&gWorkMem_0163, &child,
           sizeof(gWorkMem_0163) < sizeof(child) ? sizeof(gWorkMem_0163) : sizeof(child));
    child->state_slots[0].state = 2;

    ObjectNode_CreateChild(node, 0x92);
    child = ObjectNode_CreateChild(node, 0x9B);
    child->figure = fig;
    child = ObjectNode_CreateChild(node, 0x9C);
    child->figure = fig;
    child = ObjectNode_CreateChild(node, 0x9D);
    child->figure = fig;
    child = ObjectNode_CreateChild(node, 0x9E);
    child->figure = fig;
    child = ObjectNode_CreateChild(node, 0x9F);
    child->figure = fig;
    child = ObjectNode_CreateChild(node, 0xA0);
    child->figure = fig;

    memcpy(&col_node_bits, &node,
           sizeof(col_node_bits) < sizeof(node) ? sizeof(col_node_bits) : sizeof(node));
    col = WorldCol_Step_0055(fig->first_child, 1.4f, 0x20000, col_node_bits);
    if (col != NULL) {
        CornellColFlags *col_flags = UiSprite_Step_0162(col);
        col_flags->flags |= 0x400U;
        col_flags = UiSprite_Step_0162(col);
        col_flags->flags |= 0x20000000U;
    }

    CharCornellB_Leaf_0003(node);

    memcpy(&save_ctx, gWorkMem_0394, sizeof(save_ctx));
    {
        CornellAnimFn fn_0060 = InputSave_Step_0060;
        s32 fn_0060_bits = 0;

        memcpy(&fn_0060_bits, &fn_0060,
               sizeof(fn_0060_bits) < sizeof(fn_0060) ? sizeof(fn_0060_bits) : sizeof(fn_0060));
        CoreMath_Step_0055(&actor->anim_slots[0], 0x10, 4, fn_0060_bits, 0);
        InputSave_Step_0066(&actor->anim_slots[0], gStaticData_0056, 0x4D, save_ctx);
        CoreMath_Math_0092(&actor->anim_slots[0], fig);
    }

    actor->anim_mode = 4;

    {
        CornellAnimFn fn_0064 = InputSave_Step_0064;
        s32 fn_0064_bits = 0;

        memcpy(&fn_0064_bits, &fn_0064,
               sizeof(fn_0064_bits) < sizeof(fn_0064) ? sizeof(fn_0064_bits) : sizeof(fn_0064));
        CoreMath_Step_0055(&actor->sub_anim, 0x10, 4, fn_0064_bits, 2);
        InputSave_Step_0066(&actor->sub_anim, gStaticData_0056, 0x4D, save_ctx);
        CoreMath_Math_0092(&actor->sub_anim, fig);
    }

    node->flags |= 0x1000U;
    memcpy(&gGameState.state_field_295C, &node,
           sizeof(gGameState.state_field_295C) < sizeof(node) ? sizeof(gGameState.state_field_295C) : sizeof(node));
    {
        void *fig_raw = node->figure;
        gGameState.state_field_2960 = fig_raw;
    }
    memcpy(&gGameState.state_field_2964, &work,
           sizeof(gGameState.state_field_2964) < sizeof(work) ? sizeof(gGameState.state_field_2964) : sizeof(work));
    gWorkMem_0462 = actor;
    gGameState.state_field_2908 |= 0x20000000;

    CoreObj_Leaf_0039(node->state_slots, &node->state_depth);
    node->state_slots[node->state_depth].counter++;
    cornell_b_dispatch_init_state(node->state_slots[node->state_depth].state, node);
    return NULL;
}

s16 CharCornellB_Leaf_0008(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    u32 flags = 0;

    memcpy(&flags, gWorkMem_0447, sizeof(flags));
    if (flags & 0x10000000U) {
        node->state_slots[node->state_depth - 1].counter = 0;
        CoreObj_Leaf_0037(node->state_slots, &node->state_depth);
    }
    return GfxModel_Step_0023(node);
}

s32 CharCornellB_Leaf_0009(void) {
    s16 form_flag = 0;

    memcpy(&form_flag, &gWorkMem_0437, sizeof(form_flag));
    if (form_flag != 0) {
        return 0x64;
    }
    return 0x65;
}

s32 CharCornellB_Leaf_0010(void *fig_ptr, s32 unused, void *cursor_ptr) {
    CornellFigure *fig = fig_ptr;
    const CornellPoseEntry **entry_cursor = cursor_ptr;
    s16 form_flag = 0;
    s32 mode;
    u32 mask;
    u32 bit;

    (void)unused;

    memcpy(&form_flag, &gWorkMem_0437, sizeof(form_flag));
    mode = (form_flag != 0) ? 0 : 1;
    mask = sCornellSkipMasks[mode];
    bit = 1U << sCornellPoseBitIndex;
    sCornellPoseBitIndex++;

    if (bit & mask) {
        fig->flags0 |= (s16)0x8000;
        if (mode == 0) {
            *entry_cursor += 1;
        }
    } else {
        const CornellPoseEntry *entry = *entry_cursor;

        fig->flags0 &= 0x7FFF;
        fig->model_id = fig->parent->model_id;
        if (entry->flags & 0x2000) {
            fig->dlist_addr = entry->dlist | 0x40000000U;
        } else {
            fig->dlist_addr = entry->dlist;
        }
        fig->pos.x = (f32)entry->x / 15.0f;
        fig->pos.y = (f32)entry->y / 15.0f;
        fig->pos.z = (f32)entry->z / 15.0f;
        *entry_cursor += 1;
    }

    return 0;
}

s32 CharCornellB_Leaf_0011(void *node_ptr, s32 form_idx) {
    CornellObjectNode *node = node_ptr;
    CornellFigure *fig = node->figure;
    Vec3f saved_pos = fig->first_child->pos;
    const CornellPoseEntry *pose_cursor;
    s32 cursor_bits = 0;
    s32 cursor_ptr_bits = 0;
    const CornellPoseEntry **cursor_addr = &pose_cursor;
    CornellPoseCb pose_cb = CharCornellB_Leaf_0010;
    void *cb_ptr = NULL;

    if (form_idx == 0) {
        fig->model_id = sCornellModel0.model_id;
        pose_cursor = sCornellModel0.entries;
    } else {
        fig->model_id = sCornellModel1.model_id;
        pose_cursor = sCornellModel1.entries;
    }

    sCornellPoseBitIndex = 0;
    memcpy(&cb_ptr, &pose_cb, sizeof(cb_ptr) < sizeof(pose_cb) ? sizeof(cb_ptr) : sizeof(pose_cb));
    memcpy(&cursor_bits, &pose_cursor,
           sizeof(cursor_bits) < sizeof(pose_cursor) ? sizeof(cursor_bits) : sizeof(pose_cursor));
    memcpy(&cursor_ptr_bits, &cursor_addr,
           sizeof(cursor_ptr_bits) < sizeof(cursor_addr) ? sizeof(cursor_ptr_bits) : sizeof(cursor_addr));

    CoreObj_Leaf_0115(fig->first_child, cb_ptr, cursor_bits, cursor_ptr_bits);
    fig->first_child->pos = saved_pos;

    if (form_idx == 0) {
        fig->dlist_addr = CVL_SEG06_OFF_0071F8 | 0x40000000U;
        fig->first_child->first_child->next_sibling->seg_offset = CVL_SEG06_OFF_006BC8;
        fig->first_child->first_child->next_sibling->next_sibling->seg_offset = CVL_SEG06_OFF_006E00;
    } else if (form_idx == 1) {
        fig->dlist_addr = CVL_SEG06_OFF_008488 | 0x40000000U;
        fig->first_child->first_child->next_sibling->seg_offset = CVL_SEG06_OFF_008070;
        fig->first_child->first_child->next_sibling->next_sibling->seg_offset = CVL_SEG06_OFF_008238;
    }

    return 0;
}

s32 CharCornellB_Step_0012(void *node_ptr) {
    s16 form_flag = 0;

    memcpy(&form_flag, &gWorkMem_0437, sizeof(form_flag));
    return CharCornellB_Leaf_0011(node_ptr, (form_flag != 0) ? 0 : 1);
}

void * CharCornellB_Leaf_0013(void *node_ptr, void *unused) {
    CornellObjectNode *node = node_ptr;
    CornellWork *work = node->work;
    CornellActor *actor = &work->actor;

    (void)unused;

    if (!(actor->flags0 & 0x80000000U)) {
        CornellCheckFn check_fn = NULL;
        const CornellNodeFn *dispatch_tbl = NULL;

        if (work->flags0 & 0x3C000U) {
            work->flags0 &= ~0x700U;
            actor->flags_0C &= 0xFFF1U;
            actor->flags_0C &= 0x777FU;
            CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 3);
            node->state_slots[node->state_depth].counter++;
            memcpy(&dispatch_tbl, &gWorkMem_0118,
                   sizeof(dispatch_tbl) < sizeof(gWorkMem_0118) ? sizeof(dispatch_tbl) : sizeof(gWorkMem_0118));
            dispatch_tbl[node->state_slots[node->state_depth].state](node);
            return NULL;
        }

        memcpy(&check_fn, &gWorkMem_0158,
               sizeof(check_fn) < sizeof(gWorkMem_0158) ? sizeof(check_fn) : sizeof(gWorkMem_0158));
        if (check_fn(node) != 0) {
            work->flags0 &= ~0x700U;
            actor->flags_0C &= 0xFFF1U;
            CoreObj_Leaf_0047(node->state_slots, &node->state_depth, 0);
        }

        if (actor->flags0 & 0x20000000U) {
            work->flags0 &= ~0x7E0U;
            actor->flags_0C &= 0xFFF1U;
            actor->flags_0C &= 0x777FU;
            actor->vel.x = 0.0f;
            actor->vel.z = 0.0f;
            CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
            node->state_slots[node->state_depth].counter++;
            memcpy(&dispatch_tbl, &gWorkMem_0118,
                   sizeof(dispatch_tbl) < sizeof(gWorkMem_0118) ? sizeof(dispatch_tbl) : sizeof(gWorkMem_0118));
            dispatch_tbl[node->state_slots[node->state_depth].state](node);
            return NULL;
        }
    }

    node->state_depth++;
    node->state_slots[node->state_depth].counter++;
    cornell_b_dispatch_action_state(node->state_slots[node->state_depth].state, node);
    node->state_depth--;
    return NULL;
}

void * CharCornellB_Leaf_0014(void *node_ptr) {
    CornellObjectNode *node = node_ptr;
    CornellActor *actor = &node->work->actor;
    u16 flags = actor->flags_0C;

    if (flags & 0x8000U) {
        CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 1);
        node->state_slots[node->state_depth].counter++;
        cornell_b_dispatch_action_state(node->state_slots[node->state_depth].state, node);
        return NULL;
    }

    if (flags & 0x800U) {
        CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 3);
        node->state_slots[node->state_depth].counter++;
        cornell_b_dispatch_action_state(node->state_slots[node->state_depth].state, node);
        return NULL;
    }

    if (flags & 0x80U) {
        CoreObj_Leaf_0044(node->state_slots, &node->state_depth, 5);
        node->state_slots[node->state_depth].counter++;
        cornell_b_dispatch_action_state(node->state_slots[node->state_depth].state, node);
    }

    return NULL;
}

void * CharCornellB_Leaf_0015(void *node_ptr) {
    cornell_b_enter_motion_state(node_ptr, 0x200U, 8U, 0x69, 0x67, 0x4000U);
    return NULL;
}

s32 CharCornellB_Leaf_0016(void *node_ptr) {
    cornell_b_step_motion_state(node_ptr, 0x7FFFU, 0xFFF7U, 1);
    return 0;
}

void * CharCornellB_Leaf_0017(void *node_ptr) {
    cornell_b_enter_motion_state(node_ptr, 0x100U, 4U, 0x6A, 0x68, 0x0400U);
    return NULL;
}

s32 CharCornellB_Leaf_0018(void *node_ptr) {
    cornell_b_step_motion_state(node_ptr, 0xF7FFU, 0xFFFBU, 0);
    return 0;
}

void * CharCornellB_Leaf_0019(void *node_ptr) {
    cornell_b_enter_motion_state(node_ptr, 0x400U, 2U, 0x6C, 0x6B, 0x0040U);
    return NULL;
}

s32 CharCornellB_Leaf_0020(void *node_ptr) {
    cornell_b_step_motion_state(node_ptr, 0xFF7FU, 0xFFFDU, 0);
    return 0;
}
