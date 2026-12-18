/* Carrie Fernandez core character initialization, state dispatch, and locomotion handlers. */

#include "game_api.h"
#include "characters/char_carrie_core.h"

typedef void (*CarrieNodeCallback)(void *node);
typedef s32 (*CarrieStatePredicate)(void *obj);
typedef u16 (*CarrieStep21Fn)(void *obj);
typedef void (*CarrieInputFn)(s32 arg);
typedef s32 (*CarrieJointWalkFn)(void *fig, s32 unused_arg, void *cursor);

/* Static data tables and state variables for Carrie */
static s32 sCarrieFreezeState = 0;
static s32 sCarrieJointBitIndex = 0;
static const u32 sCarrieCostumeMasks[2] = { 0x80000000U, 0x80000000U };

static const CarrieSegRange sCarrieAssetRanges[2] = {
    { 0x06000000U, CVL_SEG06_OFF_009588 + 0x88U },
    { 0x06000000U, CVL_SEG06_OFF_009588 + 0x88U },
};

static CarrieModelDesc sCarrieModelDesc = {
    0x0000006AU,
    {
        { 0x06009598U,  0x6000, 0x0000,  0x06AE,  0x0000 },
        { 0x060095A8U,  0x6000, 0x0000,  0x0000,  0x0000 },
        { 0x06008998U,  0x0000, 0x02A2,  0x003B,  0x0000 },
        { 0x060095B8U,  0x6000, 0x021B,  0x0000,  0x013A },
        { 0x06008C90U, -0x4000, 0x01E0,  0x0000,  0x0000 },
        { 0x06008D08U, -0x8000, 0x014A,  0x0000,  0x0000 },
        { 0x060095C8U, -0x2000, 0x021B,  0x0000, -0x013B },
        { 0x06008F18U, -0x4000, 0x01E0,  0x0000,  0x0000 },
        { 0x06008F90U, -0x8000, 0x014A,  0x0000,  0x0000 },
        { 0x060095D8U,  0x6000, 0x010E, -0x000F,  0x0077 },
        { 0x060091C8U, -0x4000, 0x0275,  0x0000,  0x0000 },
        { 0x06009238U, -0x8000, 0x02B2,  0x0000,  0x0000 },
        { 0x060095E8U,  0x6000, 0x010E, -0x000E, -0x0078 },
        { 0x06009400U, -0x4000, 0x0275,  0x0000,  0x0000 },
        { 0x06009470U, -0x8000, 0x02B2,  0x0000,  0x0000 },
        { 0x060095F8U, -0x6000, 0x0000,  0x0000,  0x0000 },
    },
};

static CarrieModelDesc * const sCarrieCostumeTables[2] = {
    &sCarrieModelDesc,
    &sCarrieModelDesc,
};

static u32 sCarrieAttackData[24] = {
    0x238EDC72U, 0x2000E000U, 0x43340000U,
    0x7FFF8000U, 0x31C7C000U, 0x41C80000U,
    0x7FFF8000U, 0x31C7C000U, 0x42C80000U,
    0x6000A000U, 0x31C7C000U, 0x42C80000U,
    0x238EDC72U, 0x2000E000U, 0x437A0000U,
    0x4000C000U, 0x2AAAD556U, 0x43340000U,
    0x31C7CE39U, 0x2AAAD556U, 0x435C0000U,
    0x2AAAD556U, 0x38E3D556U, 0x43480000U,
};

/* Wrappers for heterogeneous child callbacks in Carrie's dispatch table */
static void carrie_cb_leaf_0002(void *node) {
    CharCarrie_Leaf_0002(node);
}

static void carrie_cb_gfx_math_0034(void *node) {
    GfxModel_Math_0034(node, 0);
}

static void carrie_cb_gfx_leaf_0087(void *node) {
    GfxModel_Leaf_0087(node, NULL);
}

static void carrie_cb_render_leaf_0022(void *node) {
    GfxRender_Leaf_0022(node);
}

static void carrie_cb_render_leaf_0004(void *node) {
    (void)node;
    GfxRender_Leaf_0004();
}

static void carrie_cb_render_leaf_0026(void *node) {
    GfxRender_Leaf_0026(node);
}

static const CarrieNodeCallback sCarrieChildCallbacks[12] = {
    carrie_cb_leaf_0002,
    carrie_cb_gfx_math_0034,
    GfxModel_Leaf_0042,
    GfxModel_Leaf_0061,
    carrie_cb_gfx_leaf_0087,
    GfxModel_Leaf_0110,
    carrie_cb_render_leaf_0022,
    GfxModel_Leaf_0091,
    GfxModel_Leaf_0115,
    carrie_cb_render_leaf_0004,
    GfxRender_Step_0008,
    carrie_cb_render_leaf_0026,
};

static void carrie_dispatch_root_state(CarrieObj *obj, u8 state) {
    switch (state) {
        case CARRIE_ROOT_STATE_LOAD:
            CharCarrie_Step_0004(obj);
            break;
        case CARRIE_ROOT_STATE_WAIT_MODEL:
            CharCarrie_Step_0005(obj);
            break;
        case CARRIE_ROOT_STATE_WAIT_LOAD:
            CharCarrie_Leaf_0006(obj);
            break;
        case CARRIE_ROOT_STATE_INIT:
            CharCarrie_Math_0007(obj);
            break;
        case CARRIE_ROOT_STATE_ACTIVE:
            CharCarrie_Leaf_0008(obj);
            break;
        default:
            break;
    }
}

static void carrie_dispatch_anim_state(CarrieObj *obj, u8 state) {
    switch (state) {
        case CARRIE_SUB_STATE_0:
            CharCarrie_Step_0014(obj);
            break;
        case CARRIE_SUB_STATE_1:
            CharCarrie_Leaf_0015(obj);
            break;
        case CARRIE_SUB_STATE_2:
            CharCarrie_Leaf_0016(obj);
            break;
        case CARRIE_SUB_STATE_3:
            CharCarrie_Leaf_0017(obj);
            break;
        case CARRIE_SUB_STATE_4:
            CharCarrie_Leaf_0018(obj);
            break;
        case CARRIE_SUB_STATE_5:
            CharCarrie_Leaf_0019(obj);
            break;
        case CARRIE_SUB_STATE_6:
            CharCarrie_Leaf_0020(obj);
            break;
        default:
            break;
    }
}

static void carrie_dispatch_child_from_global(CarrieObj *obj) {
    s32 depth = obj->state_depth;
    u8 cb_index;
    CarrieNodeCallback *table = NULL;

    obj->state_stack[depth * 2] += 1U;
    cb_index = obj->state_stack[depth * 2 + 1];
    memcpy(&table, &gWorkMem_0118, sizeof(gWorkMem_0118) < sizeof(table) ? sizeof(gWorkMem_0118) : sizeof(table));
    if (table != NULL) {
        table[cb_index](obj);
    }
}

static void carrie_enter_move_state(
    CarrieObj *obj,
    u32 flag00_bit,
    u16 flag0c_bit,
    s32 alt_anim_id,
    s32 default_anim_id,
    u16 flag0e_mask,
    s32 clear_anim_flag
) {
    CarrieWork *work = obj->work;
    void *input_raw = &gWorkMem_0110;
    const CarrieInputStatus *input_status = input_raw;
    u8 *anim_result;
    s32 depth;
    u8 next_state;

    s32 work_394_bits = 0;

    memcpy(&work_394_bits, gWorkMem_0394, sizeof(work_394_bits));

    work->flags_00 = (work->flags_00 & ~0x700U) | flag00_bit;
    work->sub.flags_0C = (work->sub.flags_0C & 0xFFF1U) | flag0c_bit;

    if ((work->sub.anim_0.flags & 2U) != 0U) {
        if ((work->sub.anim_0.flags & 1U) != 0U) {
            work->sub.anim_0.slot1_val = 0U;
        } else {
            work->sub.anim_0.slot0_val = 0U;
        }
    }

    if ((input_status->active_04 != 0U) && ((input_status->flags_06 & 0x2000U) != 0U)) {
        anim_result = InputSave_Step_0068(&work->sub.anim_0, &gStaticData_0056, alt_anim_id, work_394_bits);
    } else {
        anim_result = InputSave_Step_0068(&work->sub.anim_0, &gStaticData_0056, default_anim_id, work_394_bits);
    }

    if ((anim_result != NULL) && ((work->sub.flags_0E & flag0e_mask) != 0U)) {
        *anim_result |= 0x10U;
    }

    if (clear_anim_flag != 0) {
        work->sub.anim_0.flags &= 0xFDU;
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1U;
    next_state = obj->state_stack[depth * 2 + 1];
    carrie_dispatch_anim_state(obj, next_state);
}

static void carrie_update_move_state(
    CarrieObj *obj,
    u16 mask_on_f1,
    u16 mask_on_done,
    s32 damp_velocity
) {
    CarrieWork *work = obj->work;
    s16 anim_id;

    GfxModel_Step_0023(obj);
    anim_id = work->sub.anim_id_E2;
    if (anim_id == 0xF1) {
        work->sub.flags_0C &= mask_on_f1;
        anim_id = work->sub.anim_id_E2;
    }
    if (anim_id == -1) {
        work->sub.flags_00 |= 0x20000000U;
    }

    GfxModel_Math_0033(obj);

    if (damp_velocity != 0) {
        work->sub.vel.x = (f32)((f64)work->sub.vel.x * 0.7);
        work->sub.vel.z = (f32)((f64)work->sub.vel.z * 0.7);
    }

    if ((work->sub.flags_00 & 0x20000000U) != 0U) {
        work->sub.flags_0C &= mask_on_done;
    }
}

void * CharCarrie_Math_0001(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    CarrieWork *work;
    CarrieFigNode *fig;
    s32 depth;
    u8 cb_index;

    GfxModel_Math_0012(gWorkMem_0463);

    if ((obj->flags & 0x1000U) != 0U) {
        work = obj->work;
        fig = obj->root_fig;

        if (gWorkMem_0494 != 0) {
            if (sCarrieFreezeState == 0) {
                sCarrieFreezeState = gWorkMem_0494;
                work->flags_00 &= 0xFFC01808U;
                work->sub.flags_00 &= 0x73FFFFFFU;
                work->sub.flags_0A = 0;
                work->sub.flags_0C = 0U;
                work->sub.flags_08 &= 0xF7FFU;
            }
            return NULL;
        }

        if (sCarrieFreezeState != 0) {
            s32 work_394_bits = 0;

            sCarrieFreezeState = 0;
            work->sub.pos.x = fig->pos.x;
            work->sub.pos.y = fig->pos.y;
            work->sub.pos.z = fig->pos.z;
            work->sub.vel.x = 0.0f;
            work->sub.vel.y = 0.0f;
            work->sub.vel.z = 0.0f;
            CoreMath_Leaf_0056(&work->sub.anim_0, 4);
            memcpy(&work_394_bits, gWorkMem_0394, sizeof(work_394_bits));
            InputSave_Step_0066(&work->sub.anim_0, &gStaticData_0056, 0xA5, work_394_bits);
            work->sub.anim_0.flags &= 0xFDU;
            CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
        }

        work->sub.flags_04 = 0;
        if (work->sub.timer_EE != 0) {
            work->sub.timer_EE -= 1;
            work->flags_00 |= 0x20000000U;
        } else {
            work->flags_00 &= 0xDFFFFFFFU;
        }

        if (work->sub.timer_EC != 0) {
            work->sub.timer_EC -= 1;
            work->flags_00 |= 0x60000000U;
        } else {
            work->flags_00 &= 0xBFFFFFFFU;
        }

        if (work->sub.timer_F0 != 0) {
            work->sub.timer_F0 -= 1;
        }
        if (work->sub.timer_F4 != 0) {
            work->sub.timer_F4 -= 1;
        }
        if (work->sub.timer_F6 != 0) {
            work->sub.timer_F6 -= 1;
        }

        if (GfxModel_Leaf_0059(obj) != 0) {
            CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        } else {
            GfxModel_Math_0085(obj);
        }

        if (GfxModel_Leaf_0090(obj) != 0) {
            CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 4);
        }
    }

    obj->state_depth += 1;
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1U;
    cb_index = obj->state_stack[depth * 2 + 1];
    sCarrieChildCallbacks[cb_index](obj);
    obj->state_depth -= 1;

    if ((obj->flags & 0x1000U) != 0U) {
        GfxRender_Math_0005(obj);
        GfxModel_Leaf_0026(obj);
        GfxModel_Leaf_0014();
        GfxModel_Leaf_0024(obj);
    }

    return NULL;
}

void * CharCarrie_Leaf_0002(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    s32 depth;
    u8 next_state;

    obj->state_depth += 1;
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1U;
    next_state = obj->state_stack[depth * 2 + 1];
    carrie_dispatch_root_state(obj, next_state);
    obj->state_depth -= 1;
    return NULL;
}

void * CharCarrie_Leaf_0003(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    CarrieWork *work = obj->work;
    CarrieFigNode *fig = obj->root_fig;
    CarrieVfxNode *vfx;
    CarrieVfxNode *part0;
    CarrieVfxNode *part1;
    CarrieVfxNode *part2;
    CarrieVfxNode *part3;

    vfx = GfxVfx_Step_0008(fig);
    if (vfx == NULL) {
        return NULL;
    }

    work->vfx_04 = vfx;
    vfx->flags_0A = ((vfx->flags_0A & 0xF9FFU) & 0xFFFCU) | 1U;

    part0 = GfxVfx_Step_0010(fig->first_child->first_child, 1);
    if (part0 == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, part0, 0xE);
    part0->flags_00 &= 0xFBFFU;
    part0->angle_z = -0x4000;
    part0->offset_x = -12.0f;
    part0->half_width = 28.0f;
    part0->half_length = 60.0f;

    part1 = GfxVfx_Step_0010(fig->first_child->first_child->first_child, 1);
    if (part1 == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, part1, 0xE);
    part1->flags_00 &= 0xFBFFU;
    part1->angle_z = -0x8000;
    part1->offset_y = 2.0f;
    part1->half_width = 8.0f;
    part1->half_length = 22.0f;

    part2 = GfxVfx_Step_0010(fig->first_child, 1);
    if (part2 == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, part2, 0xF);
    part2->flags_0A = (part2->flags_0A & 0x8FFFU) | 0x2000U;
    part2->flags_00 &= 0xFAFFU;
    part2->angle_z = -0x4000;
    part2->hit_type = 2;
    part2->damage = 0x320;
    part2->half_width = 30.0f;
    part2->half_length = 70.0f;

    part3 = GfxVfx_Step_0010(
        fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child,
        1
    );
    if (part3 == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx, part3, 5);
    part3->flags_0A &= 0x8FFFU;
    part3->flags_00 &= 0xFAFFU;
    part3->hit_type = 2;
    part3->damage = 0x3E8;
    part3->half_width = 10.0f;
    part3->half_length = 100.0f;

    work->sub.flags_08 |= 0xE000U;
    return vfx;
}

void CharCarrie_Step_0004(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    u32 max_size = 0U;
    u32 idx;
    void *buf;
    s32 asset_id;
    s32 queue_bits = 0;

    for (idx = 0U; idx < 2U; idx++) {
        u32 size = (sCarrieAssetRanges[idx].end & 0xFFFFFFU) - (sCarrieAssetRanges[idx].start & 0xFFFFFFU);
        if (max_size < size) {
            max_size = size;
        }
    }

    buf = CoreObj_Step_0066(obj, 0, (s32)max_size, 8);
    asset_id = CharCarrie_Leaf_0009();
    memcpy(&queue_bits, &gPiDmaQueue, sizeof(queue_bits) < sizeof(gPiDmaQueue) ? sizeof(queue_bits) : sizeof(gPiDmaQueue));
    Archive_Step_0045(queue_bits, asset_id, buf, &gWorkMem_0465);
    Archive_Step_0035(asset_id);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * CharCarrie_Step_0005(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    s32 work_465_val = 0;
    s32 depth;
    u8 next_state;

    memcpy(&work_465_val, gWorkMem_0465, sizeof(work_465_val));
    if (work_465_val != 0) {
        GfxModel_Step_0011();
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1U;
        next_state = obj->state_stack[depth * 2 + 1];
        carrie_dispatch_root_state(obj, next_state);
    }
    return NULL;
}

void * CharCarrie_Leaf_0006(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    s32 work_465_val = 0;
    s32 depth;
    u8 next_state;

    memcpy(&work_465_val, gWorkMem_0465, sizeof(work_465_val));
    if (work_465_val != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1U;
        next_state = obj->state_stack[depth * 2 + 1];
        carrie_dispatch_root_state(obj, next_state);
    }
    return NULL;
}

void * CharCarrie_Math_0007(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    CarrieWork *work;
    CarrieSubWork *sub;
    CarrieArchiveObj *arch;
    CarrieFigNode *fig;
    CarrieFigNode *node_a;
    CarrieFigNode *node_b;
    CarrieFigNode *node_c;
    CarrieFigNode *node_v;
    CarrieObj *child;
    CarrieColNode *col_node;
    void *static_ptr = &gStaticData_0054;
    void *gs_raw = &gGameState;
    const f32 *gs_floats = gs_raw;
    const CarrieNodeCallback *cb_tbl = sCarrieChildCallbacks;
    CarrieStep21Fn fn_step_0021 = CharCarrie_Step_0021;
    u32 *atk_ptr = sCarrieAttackData;
    CarrieInputFn fn_input_60 = InputSave_Step_0060;
    CarrieInputFn fn_input_64 = InputSave_Step_0064;
    s32 cb_bits = 0;
    s32 step_21_bits = 0;
    s32 atk_bits = 0;
    s32 fn_60_bits = 0;
    s32 fn_64_bits = 0;
    s32 arch_bits = 0;
    s32 pos_bits = 0;
    s32 gs_000c_bits = 0;
    s32 obj_bits = 0;
    s32 work_bits = 0;
    s32 sub_bits = 0;
    u32 addr_bits = 0U;
    Vec3f *pos_ptr;
    f64 frame_scale;
    void *col;
    s32 depth;
    u8 next_state;

    if (CoreObj_Step_0067(obj, 0, 0x2D8, 0) == 0) {
        obj->callback(obj);
        return NULL;
    }

    gGameState.state_field_2876 = 3;

    memcpy(&cb_bits, &cb_tbl, sizeof(cb_bits) < sizeof(cb_tbl) ? sizeof(cb_bits) : sizeof(cb_tbl));
    memcpy(&gWorkMem_0118, &cb_bits, sizeof(gWorkMem_0118) < sizeof(cb_bits) ? sizeof(gWorkMem_0118) : sizeof(cb_bits));

    memcpy(&step_21_bits, &fn_step_0021, sizeof(step_21_bits) < sizeof(fn_step_0021) ? sizeof(step_21_bits) : sizeof(fn_step_0021));
    memcpy(&gWorkMem_0158, &step_21_bits, sizeof(gWorkMem_0158) < sizeof(step_21_bits) ? sizeof(gWorkMem_0158) : sizeof(step_21_bits));

    memcpy(&atk_bits, &atk_ptr, sizeof(atk_bits) < sizeof(atk_ptr) ? sizeof(atk_bits) : sizeof(atk_ptr));
    memcpy(&gWorkMem_0166, &atk_bits, sizeof(gWorkMem_0166) < sizeof(atk_bits) ? sizeof(gWorkMem_0166) : sizeof(atk_bits));

    work = obj->work;
    arch = Archive_Step_0080(obj);
    work->sub.archive_4C = arch;
    sub = &work->sub;

    fig = CoreObj_Math_0135(0x10, arch->data_ptr, &sCarrieModelDesc);
    obj->root_fig = fig;

    memcpy(&addr_bits, &static_ptr, sizeof(addr_bits) < sizeof(static_ptr) ? sizeof(addr_bits) : sizeof(static_ptr));
    fig->seg_base = addr_bits & 0x00FFFFFFU;

    pos_ptr = &fig->pos;
    memcpy(&arch_bits, &arch, sizeof(arch_bits) < sizeof(arch) ? sizeof(arch_bits) : sizeof(arch));
    memcpy(&pos_bits, &pos_ptr, sizeof(pos_bits) < sizeof(pos_ptr) ? sizeof(pos_bits) : sizeof(pos_ptr));
    Archive_Leaf_0085(arch_bits, 0xC0000, 0);
    Archive_Leaf_0085(arch_bits, 0x200001, pos_bits);

    node_a = fig->first_child->first_child;
    node_a->flags |= 2U;
    node_b = node_a->first_child;
    node_b->flags |= 2U;
    node_c = node_b->next_sibling;
    node_c->flags |= 2U;
    node_c->first_child->flags |= 2U;
    node_c->first_child->first_child->flags |= 2U;
    node_c->next_sibling->flags |= 2U;
    node_c->next_sibling->first_child->flags |= 2U;
    node_c->next_sibling->first_child->first_child->flags |= 2U;

    node_v = node_a->next_sibling->next_sibling->next_sibling;
    node_v->type_id |= 8U;
    node_v->scale.z = 0.1f;
    node_v->scale.y = node_v->scale.z;
    node_v->scale.x = node_v->scale.z;

    CharCarrie_Step_0012(obj);

    frame_scale = (f64)gs_floats[2];
    sub->gravity = (f32)((220.0 / frame_scale) / (1.0 - frame_scale));
    sub->param_274 = 18.9f;
    sub->param_278 = 13.9f;
    sub->param_27C = 6.0f;
    sub->param_280 = 4.5f;
    sub->param_284 = (f32)(3.2 / frame_scale);
    sub->param_28C = (f32)(20.0 / frame_scale);
    sub->param_294 = (f32)(40.0 / frame_scale);
    sub->param_29C = (f32)(55.0 / frame_scale);
    sub->param_290 = 0.25f;
    sub->param_298 = 0.25f;
    sub->param_288 = 0.2f;
    sub->param_2A0 = 0.6f;
    sub->param_2A4 = 0.13f;
    sub->param_2A8 = 0.06f;
    sub->param_2AC = 0.025f;
    sub->param_2B0 = 0.03f;
    sub->param_2B4 = 0.02f;
    sub->param_2BC = sub->param_29C;
    sub->param_2B8 = 0.275f;
    sub->flags_0E |= 0x550U;
    sub->param_2C4 = sub->param_294;
    sub->param_2C0 = (f32)((f64)sub->param_29C * 0.8);

    child = ObjectNode_CreateChild(obj, 0x97);
    child->state_stack[1] = 0U;
    child = ObjectNode_CreateChild(obj, 0x97);
    child->state_stack[1] = 1U;
    child = ObjectNode_CreateChild(obj, 0x97);
    child->state_stack[1] = 2U;
    child = ObjectNode_CreateChild(obj, 0xA1);
    child->root_fig = fig;

    memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));
    col = WorldCol_Step_0055(fig->first_child, 1.4f, 0x20000, obj_bits);
    if (col != NULL) {
        col_node = UiSprite_Step_0162(col);
        col_node->flags_04 |= 0x400;
        col_node = UiSprite_Step_0162(col);
        col_node->flags_04 |= 0x20000000;
    }

    CharCarrie_Leaf_0003(obj);

    memcpy(&gs_000c_bits, &gGameState.state_field_000C, sizeof(gs_000c_bits));
    memcpy(&fn_60_bits, &fn_input_60, sizeof(fn_60_bits) < sizeof(fn_input_60) ? sizeof(fn_60_bits) : sizeof(fn_input_60));
    CoreMath_Step_0055(&sub->anim_0, 0x10, 4, fn_60_bits, 0U);
    InputSave_Step_0066(&sub->anim_0, &gStaticData_0056, 0, gs_000c_bits);
    CoreMath_Math_0092(&sub->anim_0, fig);

    sub->anim_slot_count_94 = 4;

    memcpy(&fn_64_bits, &fn_input_64, sizeof(fn_64_bits) < sizeof(fn_input_64) ? sizeof(fn_64_bits) : sizeof(fn_input_64));
    CoreMath_Step_0055(&sub->anim_1, 0x10, 4, fn_64_bits, 2U);
    InputSave_Step_0066(&sub->anim_1, &gStaticData_0056, 0, gs_000c_bits);
    CoreMath_Math_0092(&sub->anim_1, fig);

    obj->flags |= 0x1000U;

    gGameState.state_field_295C = obj_bits;
    memcpy(&gGameState.state_field_2960, &fig, sizeof(gGameState.state_field_2960));
    memcpy(&work_bits, &work, sizeof(work_bits) < sizeof(work) ? sizeof(work_bits) : sizeof(work));
    gGameState.state_field_2964 = work_bits;
    memcpy(&sub_bits, &sub, sizeof(sub_bits) < sizeof(sub) ? sizeof(sub_bits) : sizeof(sub));
    memcpy(&gWorkMem_0462, &sub_bits, sizeof(gWorkMem_0462) < sizeof(sub_bits) ? sizeof(gWorkMem_0462) : sizeof(sub_bits));

    gGameState.state_field_2908 |= 0x20000000;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1U;
    next_state = obj->state_stack[depth * 2 + 1];
    carrie_dispatch_root_state(obj, next_state);
    return NULL;
}

s16 CharCarrie_Leaf_0008(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    u32 work_447_val = 0U;

    memcpy(&work_447_val, gWorkMem_0447, sizeof(work_447_val));
    if ((work_447_val & 0x10000000U) != 0U) {
        if (obj->state_depth > 0) {
            obj->state_stack[(obj->state_depth - 1) * 2] = 0U;
        }
        CoreObj_Leaf_0037(obj->state_stack, &obj->state_depth);
    }
    GfxModel_Step_0023(obj);
    return 0;
}

s32 CharCarrie_Leaf_0009(void) {
    return 0x6A;
}

s32 CharCarrie_Leaf_0010(void *fig_ptr, s32 unused_arg, void *cursor_ptr) {
    CarrieFigNode *fig = fig_ptr;
    CarrieModelJoint **cursor = cursor_ptr;
    CarrieModelJoint *joint;
    s32 costume_idx;
    s32 bit_idx;

    (void)unused_arg;

    costume_idx = (gWorkMem_0437 != 0) ? 1 : 0;
    bit_idx = sCarrieJointBitIndex;
    sCarrieJointBitIndex = bit_idx + 1;

    if (((1U << bit_idx) & sCarrieCostumeMasks[costume_idx]) != 0U) {
        fig->type_id |= 0x8000U;
        if (costume_idx == 0) {
            *cursor += 1;
        }
        return 0;
    }

    fig->type_id &= 0x7FFFU;
    fig->model_id = fig->parent->model_id;
    joint = *cursor;
    if ((joint->flags & 0x2000) != 0) {
        fig->flags_3C = joint->dlist | 0x40000000U;
    } else {
        fig->flags_3C = joint->dlist;
    }
    fig->pos.x = (f32)joint->x / 15.0f;
    fig->pos.y = (f32)joint->y / 15.0f;
    fig->pos.z = (f32)joint->z / 15.0f;
    *cursor = joint + 1;
    return 0;
}

s32 CharCarrie_Leaf_0011(void *obj_ptr, s32 mode) {
    CarrieObj *obj = obj_ptr;
    CarrieFigNode *fig = obj->root_fig;
    CarrieModelDesc *desc = sCarrieCostumeTables[mode];
    void *cursor;
    void *cursor_addr;
    Vec3f saved_pos;
    CarrieJointWalkFn leaf_10_fn = CharCarrie_Leaf_0010;
    void *fn_ptr = NULL;
    s32 cursor_bits = 0;
    s32 cursor_addr_bits = 0;

    saved_pos = fig->first_child->pos;
    fig->model_id = desc->model_id;
    sCarrieJointBitIndex = 0;
    cursor = &desc->joints[0];
    cursor_addr = &cursor;

    memcpy(&fn_ptr, &leaf_10_fn, sizeof(fn_ptr) < sizeof(leaf_10_fn) ? sizeof(fn_ptr) : sizeof(leaf_10_fn));
    memcpy(&cursor_bits, &cursor, sizeof(cursor_bits) < sizeof(cursor) ? sizeof(cursor_bits) : sizeof(cursor));
    memcpy(&cursor_addr_bits, &cursor_addr, sizeof(cursor_addr_bits) < sizeof(cursor_addr) ? sizeof(cursor_addr_bits) : sizeof(cursor_addr));
    CoreObj_Leaf_0115(fig->first_child, fn_ptr, cursor_bits, cursor_addr_bits);

    fig->first_child->pos = saved_pos;

    if ((mode == 0) || (mode == 1)) {
        fig->flags_3C = CVL_SEG06_OFF_009588 | 0x40000000U;
        fig->first_child->first_child->next_sibling->dlist_offset = CVL_SEG06_OFF_009048;
        fig->first_child->first_child->next_sibling->next_sibling->dlist_offset = CVL_SEG06_OFF_009280;
    }
    return 0;
}

s32 CharCarrie_Step_0012(void *obj_ptr) {
    s32 mode = (gWorkMem_0437 != 0) ? 1 : 0;

    CharCarrie_Leaf_0011(obj_ptr, mode);
    return 0;
}

void * CharCarrie_Leaf_0013(void *obj_ptr, void *unused_ptr) {
    CarrieObj *obj = obj_ptr;
    CarrieWork *work = obj->work;
    CarrieStatePredicate check_fn = NULL;
    s32 depth;
    u8 next_state;

    (void)unused_ptr;

    if ((work->sub.flags_00 & 0x80000000U) == 0U) {
        if ((work->flags_00 & 0x3C000U) != 0U) {
            work->flags_00 &= ~0x700U;
            work->sub.flags_0C = (work->sub.flags_0C & 0xFFF1U) & 0x777FU;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
            carrie_dispatch_child_from_global(obj);
            return NULL;
        }

        memcpy(&check_fn, &gWorkMem_0158, sizeof(gWorkMem_0158) < sizeof(check_fn) ? sizeof(gWorkMem_0158) : sizeof(check_fn));
        if ((check_fn != NULL) && (check_fn(obj) != 0)) {
            work->flags_00 &= ~0x700U;
            work->sub.flags_0C &= 0xFFF1U;
            CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 0);
        }

        if ((work->sub.flags_00 & 0x20000000U) != 0U) {
            work->flags_00 &= ~0x7E0U;
            work->sub.flags_0C = (work->sub.flags_0C & 0xFFF1U) & 0x777FU;
            work->sub.vel.x = 0.0f;
            work->sub.vel.z = 0.0f;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
            carrie_dispatch_child_from_global(obj);
            return NULL;
        }
    }

    obj->state_depth += 1;
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1U;
    next_state = obj->state_stack[depth * 2 + 1];
    carrie_dispatch_anim_state(obj, next_state);
    obj->state_depth -= 1;
    return NULL;
}

void * CharCarrie_Step_0014(void *obj_ptr) {
    CarrieObj *obj = obj_ptr;
    CarrieWork *work = obj->work;
    u16 flags;
    s32 step_code = 0;

    if ((work->sub.flags_0C & 0x4000U) != 0U) {
        work->sub.flags_90 &= 0xBFFFU;
        CoreMath_Step_0087(&work->sub.anim_1);
    }

    flags = work->sub.flags_0C;
    if ((flags & 0x8000U) != 0U) {
        step_code = 1;
    } else if ((flags & 0x800U) != 0U) {
        step_code = 3;
    } else if ((flags & 0x80U) != 0U) {
        step_code = 5;
    }

    if (step_code != 0) {
        s32 depth;
        u8 next_state;

        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, step_code);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1U;
        next_state = obj->state_stack[depth * 2 + 1];
        carrie_dispatch_anim_state(obj, next_state);
    }

    return NULL;
}

void * CharCarrie_Leaf_0015(void *obj_ptr) {
    carrie_enter_move_state(obj_ptr, 0x200U, 8U, 0x1C, 0xA7, 0x4000U, 0);
    return NULL;
}

s32 CharCarrie_Leaf_0016(void *obj_ptr) {
    carrie_update_move_state(obj_ptr, 0x7FFFU, 0xFFF7U, 1);
    return 0;
}

void * CharCarrie_Leaf_0017(void *obj_ptr) {
    carrie_enter_move_state(obj_ptr, 0x100U, 4U, 0x1E, 0x1B, 0x400U, 1);
    return NULL;
}

s32 CharCarrie_Leaf_0018(void *obj_ptr) {
    carrie_update_move_state(obj_ptr, 0xF7FFU, 0xFFFBU, 0);
    return 0;
}

void * CharCarrie_Leaf_0019(void *obj_ptr) {
    carrie_enter_move_state(obj_ptr, 0x400U, 2U, 0x21, 0x20, 0x40U, 1);
    return NULL;
}

s32 CharCarrie_Leaf_0020(void *obj_ptr) {
    carrie_update_move_state(obj_ptr, 0xFF7FU, 0xFFFDU, 0);
    return 0;
}
