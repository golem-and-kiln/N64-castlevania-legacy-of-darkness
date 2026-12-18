/* Reinhardt character core update loop, initialization, model setup, and state dispatch */

#include <string.h>
#include "game_api.h"
#include "characters/char_reinhardt_core.h"

typedef void (*ReinhardtDispatchFn)(void *node);
typedef u16 (*ReinhardtCheckFn)(void *node);

static void dispatch_leaf_0002(void *actor) { (void)CharReinhardt_Leaf_0002(actor); }
static void dispatch_gfx_math_0034(void *actor) { GfxModel_Math_0034(actor, 0); }
static void dispatch_gfx_render_leaf_0022(void *actor) { (void)GfxRender_Leaf_0022(actor); }
static void dispatch_gfx_model_leaf_0087(void *actor) { GfxModel_Leaf_0087(actor, NULL); }
static void dispatch_gfx_render_leaf_0004(void *actor) { (void)actor; GfxRender_Leaf_0004(); }
static void dispatch_gfx_render_leaf_0026(void *actor) { (void)GfxRender_Leaf_0026(actor); }

static void dispatch_step_0005(void *actor) { (void)CharReinhardt_Step_0005(actor); }
static void dispatch_leaf_0006(void *actor) { (void)CharReinhardt_Leaf_0006(actor); }
static void dispatch_math_0007(void *actor) { (void)CharReinhardt_Math_0007(actor); }
static void dispatch_leaf_0008(void *actor) { (void)CharReinhardt_Leaf_0008(actor); }

static void dispatch_leaf_0014(void *actor) { (void)CharReinhardt_Leaf_0014(actor); }
static void dispatch_math_0015(void *actor) { (void)CharReinhardt_Math_0015(actor); }
static void dispatch_leaf_0016(void *actor) { (void)CharReinhardt_Leaf_0016(actor); }
static void dispatch_math_0017(void *actor) { (void)CharReinhardt_Math_0017(actor); }
static void dispatch_leaf_0018(void *actor) { (void)CharReinhardt_Leaf_0018(actor); }
static void dispatch_math_0019(void *actor) { (void)CharReinhardt_Math_0019(actor); }
static void dispatch_leaf_0020(void *actor) { (void)CharReinhardt_Leaf_0020(actor); }
static void dispatch_step_0023(void *actor) { (void)CharReinhardt_Step_0023(actor); }
static void dispatch_leaf_0033(void *actor) { (void)CharReinhardt_Leaf_0033(actor); }
static void dispatch_leaf_0042(void *actor) { (void)CharReinhardt_Leaf_0042(actor); }
static void dispatch_leaf_0052(void *actor) { (void)CharReinhardt_Leaf_0052(actor); }

static const ReinhardtDispatchFn s_main_dispatch_table[12] = {
    dispatch_leaf_0002,
    dispatch_gfx_math_0034,
    GfxModel_Leaf_0042,
    GfxModel_Leaf_0061,
    dispatch_gfx_model_leaf_0087,
    GfxModel_Leaf_0110,
    dispatch_gfx_render_leaf_0022,
    GfxModel_Leaf_0091,
    GfxModel_Leaf_0115,
    dispatch_gfx_render_leaf_0004,
    GfxRender_Step_0008,
    dispatch_gfx_render_leaf_0026,
};

static const ReinhardtDispatchFn s_init_state_table[5] = {
    CharReinhardt_Step_0004,
    dispatch_step_0005,
    dispatch_leaf_0006,
    dispatch_math_0007,
    dispatch_leaf_0008,
};

static const ReinhardtDispatchFn s_action_state_table[11] = {
    dispatch_leaf_0014,
    dispatch_math_0015,
    dispatch_leaf_0016,
    dispatch_math_0017,
    dispatch_leaf_0018,
    dispatch_math_0019,
    dispatch_leaf_0020,
    dispatch_step_0023,
    dispatch_leaf_0033,
    dispatch_leaf_0042,
    dispatch_leaf_0052,
};

static s32 s_flame_timer = 0;
static s32 s_saved_pause_state = 0;

static const ReinhardtDmaRange s_archive_dma_ranges[4] = {
    { 0x06000000U, 0x060087F0U },
    { 0x06000000U, 0x060081A0U },
    { 0x06000000U, 0x060066D0U },
    { 0x06000000U, 0x06006870U },
};

static const u32 s_empty_dlist[2] = { 0xDF000000U, 0x00000000U };

static const u32 s_reinhardt_tuning_table[24] = {
    0x238EDC72U, 0x2000E000U, 0x42C80000U, 0x7FFF8000U,
    0x31C7C000U, 0x41C80000U, 0x7FFF8000U, 0x31C7C000U,
    0x42C80000U, 0x6000A000U, 0x31C7C000U, 0x42C80000U,
    0x238EDC72U, 0x2000E000U, 0x43520000U, 0x4000C000U,
    0x2AAAD556U, 0x430C0000U, 0x31C7CE39U, 0x2AAAD556U,
    0x433E0000U, 0x2AAAD556U, 0x38E3D556U, 0x43200000U,
};

static ReinhardtModelDesc s_model_descs[4] = {
    {
        0x00000066U,
        {
            { 0x060087B8U, 0x6000U, 0x0000, 0x06AE, -45 },
            { 0x060087C8U, 0x6000U, 0x0000, 0x0000, 0x0000 },
            { 0x06007CD8U, 0x0000U, 0x02A2, 0x003B, 0x0000 },
            { 0x06007F88U, 0x4000U, 0x01DF, -14, 0x011C },
            { 0x06008068U, 0xC000U, 0x01E0, 0x0000, 0x0000 },
            { 0x060087D8U, 0xA000U, 0x014A, 0x0000, 0x0000 },
            { 0x060081E0U, 0xC000U, 0x01DF, -15, -285 },
            { 0x06008258U, 0xC000U, 0x01E0, 0x0000, 0x0000 },
            { 0x060082D0U, 0x8000U, 0x014A, 0x0000, 0x0000 },
            { 0x060083B8U, 0x4000U, 0x010E, -15, 0x0078 },
            { 0x060084B8U, 0xC000U, 0x0276, 0x0000, 0x0000 },
            { 0x06008528U, 0x8000U, 0x02B2, 0x0000, 0x0000 },
            { 0x060085F0U, 0xC000U, 0x010E, -14, -119 },
            { 0x060086F0U, 0xC000U, 0x0276, 0x0000, 0x0000 },
            { 0x06008760U, 0x8000U, 0x02B2, 0x0000, 0x0000 },
        },
    },
    {
        0x00000067U,
        {
            { 0x06006E70U, 0x4000U, 0x0000, 0x06AE, -44 },
            { 0x06008130U, 0x6000U, 0x0000, 0x0000, 0x0000 },
            { 0x06008140U, 0x2000U, 0x02A2, 0x003C, 0x0000 },
            { 0x06008150U, 0x6000U, 0x01E0, -14, 0x011C },
            { 0x06007770U, 0xC000U, 0x01E0, 0x0000, 0x0000 },
            { 0x060077E8U, 0x8000U, 0x014A, 0x0000, 0x0000 },
            { 0x06007850U, 0xC000U, 0x01DF, -14, -285 },
            { 0x060078C8U, 0xC000U, 0x01DF, 0x0000, 0x0000 },
            { 0x06007940U, 0x8000U, 0x014A, 0x0000, 0x0000 },
            { 0x06008160U, 0x6000U, 0x010E, -14, 0x0078 },
            { 0x06008170U, 0xE000U, 0x0276, 0x0000, 0x0000 },
            { 0x06007E38U, 0x8000U, 0x02B2, 0x0000, 0x0000 },
            { 0x06008180U, 0xE000U, 0x010E, -14, -119 },
            { 0x06008190U, 0xE000U, 0x0276, 0x0000, 0x0000 },
            { 0x060080D8U, 0x8000U, 0x02B2, 0x0000, 0x0000 },
        },
    },
    {
        0x00000068U,
        {
            { 0x06005840U, 0x4000U, 0x0000, 0x06AE, -45 },
            { 0x060059E8U, 0x4000U, 0x0000, 0x0000, 0x0000 },
            { 0x06005C58U, 0x0000U, 0x02ED, 0x0059, 0x0000 },
            { 0x06005DD0U, 0x4000U, 0x01DF, -14, 0x011C },
            { 0x06005F00U, 0xC000U, 0x01E0, 0x0000, 0x0000 },
            { 0x06005FD0U, 0x8000U, 0x014A, 0x0000, 0x0000 },
            { 0x060060A0U, 0xC000U, 0x01DF, -15, -285 },
            { 0x06006160U, 0xC000U, 0x01E0, 0x0000, 0x0000 },
            { 0x060061F8U, 0x8000U, 0x014A, 0x0000, 0x0000 },
            { 0x060062E0U, 0x4000U, 0x010E, -15, 0x0078 },
            { 0x060063E0U, 0xC000U, 0x0276, 0x0000, 0x0000 },
            { 0x06006450U, 0x8000U, 0x02B2, 0x0000, 0x0000 },
            /* TODO: trailing parts of variant 2 truncated in shard pack */
            { 0U, 0U, 0, 0, 0 },
            { 0U, 0U, 0, 0, 0 },
            { 0U, 0U, 0, 0, 0 },
        },
    },
    {
        0x00000069U,
        {
            /* TODO: variant 3 parts truncated in shard pack */
            { 0U, 0U, 0, 0, 0 },
        },
    },
};

static const ReinhardtVariantPatch s_variant_patches[4] = {
    { CVL_SEG06_OFF_0087A8 | 0x40000000U, CVL_SEG06_OFF_008338, CVL_SEG06_OFF_008570, 0 },
    { CVL_SEG06_OFF_008120 | 0x40000000U, CVL_SEG06_OFF_0079A8, CVL_SEG06_OFF_007E80, 0 },
    { 0U, CVL_SEG06_OFF_006260, CVL_SEG06_OFF_006498, 1 },
    { 0U, CVL_SEG06_OFF_006290, CVL_SEG06_OFF_006618, 1 },
};

static const ReinhardtModelDesc * const s_model_desc_ptrs[4] = {
    &s_model_descs[0],
    &s_model_descs[1],
    &s_model_descs[2],
    &s_model_descs[3],
};

static s32 ptr_to_s32(const void *ptr) {
    s32 bits = 0;

    memcpy(&bits, &ptr, sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr));
    return bits;
}

static u32 ptr_to_u32(const void *ptr) {
    u32 bits = 0;

    memcpy(&bits, &ptr, sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr));
    return bits;
}

static s32 read_s32_word(const void *src) {
    s32 val = 0;

    memcpy(&val, src, sizeof(val));
    return val;
}

static void dispatch_current_state(ReinhardtActor *actor, const ReinhardtDispatchFn *table) {
    s32 slot_base = actor->state_depth * 2;

    actor->state_stack[slot_base]++;
    table[actor->state_stack[slot_base + 1]](actor);
}

static void enter_action_state(ReinhardtActor *actor, u32 work_flag_bit, u16 sub_state_bit,
                               s32 normal_anim_id, s32 alt_anim_id, u16 motion_flag_bit) {
    ReinhardtWork *work = actor->work;
    ReinhardtModelNode *fig = actor->figure;
    ReinhardtMotionCtrl *motion = &work->sub.motion_a;
    void *status_raw = &gWorkMem_0110;
    const ReinhardtStatusMem *status = status_raw;
    s32 anim_id;

    work->flags = (work->flags & ~0x700U) | work_flag_bit;
    work->sub.state_flags = (work->sub.state_flags & 0xFFF1U) | sub_state_bit;
    if (motion->flags & 2U) {
        motion->slots[motion->flags & 1U].state_val = 0;
    }

    anim_id = (status->active != 0 && (status->flags_06 & 0x2000U)) ? alt_anim_id : normal_anim_id;
    GfxModel_Step_0003(motion, fig, &gStaticData_0056, anim_id, read_s32_word(gWorkMem_0394));

    motion->flags &= 0xFDU;
    if (motion->slots[motion->flags & 1U].flags & 0x10U) {
        work->sub.motion_flags |= motion_flag_bit;
    } else {
        work->sub.motion_flags &= (u16)~motion_flag_bit;
    }

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    dispatch_current_state(actor, s_action_state_table);
}

void * CharReinhardt_Math_0001(void *node) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work;
    ReinhardtModelNode *fig;
    void *status_raw = &gWorkMem_0110;
    const ReinhardtStatusMem *status = status_raw;
    f32 frame_scale = kFloatConst_0276;
    u32 *state_ptr_2968 = NULL;

    GfxModel_Math_0012((s32)gWorkMem_0463);

    if (actor->flags & 0x1000U) {
        work = actor->work;
        fig = actor->figure;

        if (gWorkMem_0494 != 0) {
            if (s_saved_pause_state == 0) {
                s_saved_pause_state = (s32)gWorkMem_0494;
                work->flags &= 0xFFC01808U;
                work->sub.flags &= 0x73FFFFFFU;
                work->sub.flags_0A = 0;
                work->sub.state_flags = 0;
                work->sub.flags_08 &= 0xF7FFU;
            }
            return NULL;
        }

        if (s_saved_pause_state != 0) {
            s_saved_pause_state = 0;
            work->sub.pos.x = fig->offset.x;
            work->sub.pos.y = fig->offset.y;
            work->sub.vel.x = 0.0f;
            work->sub.vel.y = 0.0f;
            work->sub.vel.z = 0.0f;
            work->sub.pos.z = fig->offset.z;

            CoreMath_Leaf_0056(&work->sub.motion_a, 4);
            InputSave_Step_0066(&work->sub.motion_a, &gStaticData_0056, 0x96, read_s32_word(gWorkMem_0394));
            work->sub.motion_a.flags &= 0xFDU;
            CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 1);
        }

        work->sub.frame_timer = 0;
        if (work->sub.timer_EE != 0) {
            work->sub.timer_EE--;
            work->flags |= 0x20000000U;
        } else {
            work->flags &= 0xDFFFFFFFU;
        }

        if (work->sub.timer_EC != 0) {
            work->sub.timer_EC--;
            work->flags |= 0x60000000U;
        } else {
            work->flags &= 0xBFFFFFFFU;
        }

        if (work->sub.timer_F0 != 0) {
            work->sub.timer_F0--;
        }
        if (work->sub.timer_F4 != 0) {
            work->sub.timer_F4--;
        }
        if (work->sub.timer_F6 != 0) {
            work->sub.timer_F6--;
        }

        if (GfxModel_Leaf_0059(actor) != 0) {
            CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 2);
        } else {
            GfxModel_Math_0085(actor);
        }

        if (GfxModel_Leaf_0090(actor) != 0) {
            CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 4);
        }
    }

    actor->state_depth++;
    dispatch_current_state(actor, s_main_dispatch_table);
    actor->state_depth--;

    if (actor->flags & 0x1000U) {
        GfxRender_Math_0005(actor);
        GfxModel_Leaf_0026(actor);
        GfxModel_Leaf_0014();

        memcpy(&state_ptr_2968, &gGameState.state_field_2968, sizeof(gGameState.state_field_2968));

        if (gGameState.state_field_2876 == 2 &&
            !(*state_ptr_2968 & 0x01000000U) &&
            status->active != 0 &&
            (status->flags_08 & 0x20U) &&
            UiMenu_Leaf_0059(2) >= 10 &&
            UiMenu_Leaf_0058(2, 1) >= 0) {
            *state_ptr_2968 |= 0x01000000U;
            s_flame_timer = (s32)(frame_scale * 1.0f);
            gGameState.state_field_28C4 &= 0xF3FFFFFF;
        }

        if (gGameState.state_field_2876 == 4 && !(*state_ptr_2968 & 0x01000000U)) {
            s_flame_timer--;
            if (s_flame_timer <= 0) {
                s32 level = UiMenu_Leaf_0059(2);
                if (UiMenu_Leaf_0058(2, 1) >= 0) {
                    s_flame_timer = (s32)(frame_scale * 1.0f);
                } else {
                    ReinhardtSubWork *sub_ptr = NULL;
                    memcpy(&sub_ptr, &gWorkMem_0462, sizeof(gWorkMem_0462));
                    sub_ptr->flags |= 0x01000000U;
                }
                if (level != 0 && level < 3) {
                    ActorCore_Math_0079(actor, (s32)(frame_scale * 1.0f), 1);
                }
            } else {
                s32 level = UiMenu_Leaf_0059(2);
                if ((level == 0 && s_flame_timer == (s32)(frame_scale * 2.0f)) ||
                    (level < 2 && s_flame_timer == (s32)(frame_scale * 1.0f))) {
                    ActorCore_Math_0079(actor, (s32)(frame_scale * 1.0f), 1);
                }
            }
        }

        GfxModel_Leaf_0024(actor);
    }

    return NULL;
}

void * CharReinhardt_Leaf_0002(void *node) {
    ReinhardtActor *actor = node;

    actor->state_depth++;
    dispatch_current_state(actor, s_init_state_table);
    actor->state_depth--;
    return NULL;
}

void * CharReinhardt_Leaf_0003(void *node) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work = actor->work;
    ReinhardtModelNode *fig = actor->figure;
    ReinhardtVfxGroup *vfx_group;
    ReinhardtVfxNode *vfx;

    vfx_group = GfxVfx_Step_0008(fig);
    if (vfx_group == NULL) {
        return NULL;
    }

    work->vfx_group = vfx_group;
    vfx_group->flags_0A &= 0xF9FFU;
    vfx_group->flags_0A &= 0xFFFCU;
    vfx_group->flags_0A |= 1U;

    vfx = GfxVfx_Step_0010(fig->first_child->first_child, 1);
    if (vfx == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_group, vfx, 0xE);
    vfx->flags_00 &= 0xFBFFU;
    vfx->angle_16 = -0x4000;
    vfx->offset_x = -12.0f;
    vfx->size_24 = 28.0f;
    vfx->size_28 = 60.0f;

    vfx = GfxVfx_Step_0010(fig->first_child->first_child->first_child, 1);
    if (vfx == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_group, vfx, 0xE);
    vfx->flags_00 &= 0xFBFFU;
    vfx->angle_16 = -0x8000;
    vfx->offset_y = 2.0f;
    vfx->size_24 = 8.0f;
    vfx->size_28 = 22.0f;

    vfx = GfxVfx_Step_0010(fig->first_child, 1);
    if (vfx == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_group, vfx, 0xF);
    vfx->flags_0A &= 0x8FFFU;
    vfx->flags_00 &= 0xFAFFU;
    vfx->angle_16 = -0x4000;
    vfx->mode_02 = 2;
    vfx->param_06 = 0x320;
    vfx->flags_0A |= 0x2000U;
    vfx->size_24 = 30.0f;
    vfx->size_28 = 70.0f;

    vfx = GfxVfx_Step_0010(
        fig->first_child->first_child->first_child->next_sibling->first_child->first_child, 2);
    if (vfx == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_group, vfx, 5);
    vfx->flags_0A &= 0x8FFFU;
    vfx->flags_00 &= 0xFAFFU;
    vfx->mode_02 = 1;
    vfx->param_06 = 0x3E8;
    vfx->flags_0A |= 0x1000U;
    vfx->offset_x = 8.0f;
    vfx->size_24 = 12.0f;

    vfx = GfxVfx_Step_0010(
        fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child,
        2);
    if (vfx == NULL) {
        return NULL;
    }
    GfxVfx_Leaf_0014(vfx_group, vfx, 5);
    vfx->flags_0A &= 0x8FFFU;
    vfx->flags_00 &= 0xFAFFU;
    vfx->mode_02 = 1;
    vfx->param_06 = 0x3E8;
    vfx->flags_0A |= 0x1000U;
    vfx->offset_x = 8.0f;
    vfx->size_24 = 12.0f;

    work->sub.flags_08 |= 0xE000U;
    return vfx_group;
}

void CharReinhardt_Step_0004(void *node) {
    ReinhardtActor *actor = node;
    s32 max_size = 0;
    s32 i;
    void *dma_buf;
    s32 archive_id;

    for (i = 0; i < 4; i++) {
        s32 span = (s32)((s_archive_dma_ranges[i].end_off & 0x00FFFFFFU) -
                         (s_archive_dma_ranges[i].start_off & 0x00FFFFFFU));
        if (max_size < span) {
            max_size = span;
        }
    }

    dma_buf = CoreObj_Step_0066(actor, 0, max_size, 8);
    archive_id = CharReinhardt_Leaf_0009();
    Archive_Step_0045((s32)gPiDmaQueue, archive_id, dma_buf, &gWorkMem_0465);
    Archive_Step_0035(archive_id);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void * CharReinhardt_Step_0005(void *node) {
    ReinhardtActor *actor = node;

    if (read_s32_word(gWorkMem_0465) != 0) {
        GfxModel_Step_0011();
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        dispatch_current_state(actor, s_init_state_table);
    }
    return NULL;
}

void * CharReinhardt_Leaf_0006(void *node) {
    ReinhardtActor *actor = node;

    if (read_s32_word(gWorkMem_0465) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        dispatch_current_state(actor, s_init_state_table);
    }
    return NULL;
}

void * CharReinhardt_Math_0007(void *node) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work;
    ReinhardtSubWork *sub;
    ReinhardtArchiveHandle *archive_handle;
    ReinhardtModelNode *fig;
    ReinhardtActor *child;
    void *raw_data = &gStaticData_0054;
    const void *dispatch_ptr = s_main_dispatch_table;
    const void *tuning_ptr = s_reinhardt_tuning_table;
    ReinhardtCheckFn check_fn = CharReinhardt_Step_0021;
    void *col_handle;
    f64 frame_dt;

    if (CoreObj_Step_0067(actor, 0, 0x2E0, 0) == NULL) {
        actor->callback(actor);
        return NULL;
    }

    work = actor->work;
    sub = &work->sub;

    if (gGameState.state_field_2876 != 2 && gGameState.state_field_2876 != 4) {
        gGameState.state_field_2876 = 2;
    }

    memcpy(&gWorkMem_0118, &dispatch_ptr,
           sizeof(gWorkMem_0118) < sizeof(dispatch_ptr) ? sizeof(gWorkMem_0118) : sizeof(dispatch_ptr));
    memcpy(&gWorkMem_0158, &check_fn,
           sizeof(gWorkMem_0158) < sizeof(check_fn) ? sizeof(gWorkMem_0158) : sizeof(check_fn));
    memcpy(&gWorkMem_0166, &tuning_ptr,
           sizeof(gWorkMem_0166) < sizeof(tuning_ptr) ? sizeof(gWorkMem_0166) : sizeof(tuning_ptr));

    archive_handle = Archive_Step_0080(actor);
    sub->archive_handle = archive_handle;

    fig = CoreObj_Math_0135(0x10, archive_handle->payload, s_model_descs);
    actor->figure = fig;
    fig->seg_base_38 = ptr_to_u32(raw_data) & 0x00FFFFFFU;

    Archive_Leaf_0085(ptr_to_s32(archive_handle), 0xC0000, 0);
    Archive_Leaf_0085(ptr_to_s32(archive_handle), 0x200001, ptr_to_s32(&fig->offset));

    fig->first_child->first_child->part_flags |= 2U;
    fig->first_child->first_child->first_child->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->first_child->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->first_child->first_child->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->next_sibling->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->part_flags |= 2U;
    fig->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child->part_flags |= 2U;

    CharReinhardt_Step_0012(actor);

    frame_dt = (f64)kFloatConst_0276;
    sub->move_accel = (f32)((220.0 / frame_dt) / (1.0 - frame_dt));
    sub->param_274 = 18.8999996f;
    sub->param_278 = 13.8999996f;
    sub->param_27C = 6.0f;
    sub->param_280 = 4.5f;
    sub->param_284 = (f32)(3.2 / frame_dt);
    sub->param_28C = (f32)(20.0 / frame_dt);
    sub->param_294 = (f32)(40.0 / frame_dt);
    sub->param_29C = (f32)(55.0 / frame_dt);
    sub->param_290 = 0.25f;
    sub->param_298 = 0.25f;
    sub->param_288 = 0.200000003f;
    sub->param_2A0 = 0.600000024f;
    sub->param_2A4 = 0.129999995f;
    sub->param_2A8 = 0.0599999987f;
    sub->param_2AC = 0.0250000004f;
    sub->param_2B0 = 0.0299999993f;
    sub->param_2B4 = 0.0199999996f;
    sub->param_2BC = sub->param_29C;
    sub->param_2B8 = 0.275000006f;
    sub->motion_flags |= 0xA330U;
    sub->param_2C4 = sub->param_294;
    sub->param_2C0 = (f32)((f64)sub->param_29C * 0.8);

    child = ObjectNode_CreateChild(actor, 0x94);
    child->state_stack[1] = 0;
    child = ObjectNode_CreateChild(actor, 0x94);
    child->state_stack[1] = 1;
    child = ObjectNode_CreateChild(actor, 0x94);
    child->state_stack[1] = 2;
    ObjectNode_CreateChild(actor, 0x95);

    col_handle = WorldCol_Step_0055(fig->first_child, 1.4f, 0x20000, ptr_to_s32(actor));
    if (col_handle != NULL) {
        CvlSpriteDescriptor *desc = UiSprite_Step_0162(col_handle);
        desc->attributes |= 0x400U;
    }
    if (col_handle != NULL) {
        CvlSpriteDescriptor *desc = UiSprite_Step_0162(col_handle);
        desc->attributes |= 0x20000000U;
    }

    CharReinhardt_Leaf_0003(actor);

    CoreMath_Step_0055(&sub->motion_a, 0x10, 4, ptr_to_s32(InputSave_Step_0060), 0);
    InputSave_Step_0066(&sub->motion_a, &gStaticData_0056, 0, read_s32_word(gWorkMem_0394));
    CoreMath_Math_0092(&sub->motion_a, fig);

    sub->motion_b_mode = 4;
    CoreMath_Step_0055(&sub->motion_b, 0x10, 4, ptr_to_s32(InputSave_Step_0064), 2);
    InputSave_Step_0066(&sub->motion_b, &gStaticData_0056, 0, read_s32_word(gWorkMem_0394));
    CoreMath_Math_0092(&sub->motion_b, fig);

    actor->flags |= 0x1000U;
    gGameState.state_field_295C = ptr_to_s32(actor);
    {
        void *fig_raw = actor->figure;
        gGameState.state_field_2960 = fig_raw;
    }
    gGameState.state_field_2964 = ptr_to_s32(work);
    memcpy(&gWorkMem_0462, &sub,
           sizeof(gWorkMem_0462) < sizeof(sub) ? sizeof(gWorkMem_0462) : sizeof(sub));
    gGameState.state_field_2908 |= 0x20000000;

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    dispatch_current_state(actor, s_init_state_table);
    return NULL;
}

s16 CharReinhardt_Leaf_0008(void *node) {
    ReinhardtActor *actor = node;

    if (read_s32_word(gWorkMem_0447) & 0x10000000) {
        actor->state_stack[(actor->state_depth - 1) * 2] = 0;
        CoreObj_Leaf_0037(actor->state_stack, &actor->state_depth);
    }
    GfxModel_Step_0023(actor);
    return 0;
}

s32 CharReinhardt_Leaf_0009(void) {
    if (gGameState.state_field_2876 == 4) {
        if (gGameState.state_field_2878 != 0) {
            return 0x69;
        }
        return 0x68;
    }
    if (gGameState.state_field_2878 != 0) {
        return 0x67;
    }
    return 0x66;
}

s32 CharReinhardt_Leaf_0010(void *node, s32 unused, void *part_cursor) {
    ReinhardtModelNode *fig = node;
    const ReinhardtModelPart **cursor = part_cursor;
    const ReinhardtModelPart *part;

    (void)unused;
    fig->material_40 = fig->parent->material_40;
    if (!(fig->flags & 8U)) {
        part = *cursor;
        if (part->flags & 0x2000U) {
            fig->dlist_3C = part->dlist_offset | 0x40000000U;
        } else {
            fig->dlist_3C = part->dlist_offset;
        }
        fig->offset.x = (f32)part->pos_x / 15.0f;
        fig->offset.y = (f32)part->pos_y / 15.0f;
        fig->offset.z = (f32)part->pos_z / 15.0f;
    }
    *cursor = *cursor + 1;
    return 0;
}

s32 CharReinhardt_Leaf_0011(void *node, s32 variant) {
    ReinhardtActor *actor = node;
    ReinhardtModelNode *fig = actor->figure;
    const ReinhardtModelDesc *desc = s_model_desc_ptrs[variant];
    Vec3f saved_offset = fig->first_child->offset;
    const ReinhardtModelPart *cursor;

    const ReinhardtVariantPatch *patch;
    void *cb_ptr = NULL;
    s32 (*cb_fn)(void *node, s32 unused, void *part_cursor) = CharReinhardt_Leaf_0010;

    fig->material_40 = desc->material_id;
    cursor = desc->parts;
    memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr));
    CoreObj_Leaf_0115(fig->first_child, cb_ptr, 0, ptr_to_s32(&cursor));
    fig->first_child->offset = saved_offset;

    if (variant >= 0 && variant < 4) {
        patch = &s_variant_patches[variant];
        fig->dlist_3C = patch->use_empty_root
                            ? (ptr_to_u32(s_empty_dlist) & 0x00FFFFFFU)
                            : patch->root_dlist;
        fig->first_child->first_child->next_sibling->dlist_34 = patch->arm_a_dlist;
        fig->first_child->first_child->next_sibling->next_sibling->dlist_34 = patch->arm_b_dlist;
    }

    return 0;
}

s32 CharReinhardt_Step_0012(void *node) {
    s32 variant = (gGameState.state_field_2876 == 4) ? 2 : 0;

    if (gGameState.state_field_2878 != 0) {
        variant += 1;
    }
    return CharReinhardt_Leaf_0011(node, variant);
}

void * CharReinhardt_Leaf_0013(void *node, void *unused) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work = actor->work;
    const ReinhardtDispatchFn *dispatch_tbl = NULL;
    ReinhardtCheckFn check_fn = NULL;

    (void)unused;
    if (!(work->sub.flags & 0x80000000U)) {
        if (work->flags & 0x3C000U) {
            work->flags &= ~0x700U;
            work->sub.state_flags &= 0xFFF1U;
            work->sub.state_flags &= 0x777FU;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
            memcpy(&dispatch_tbl, &gWorkMem_0118, sizeof(gWorkMem_0118));
            dispatch_current_state(actor, dispatch_tbl);
            return NULL;
        }

        memcpy(&check_fn, &gWorkMem_0158, sizeof(gWorkMem_0158));
        if (check_fn(actor) != 0) {
            work->flags &= ~0x700U;
            work->sub.state_flags &= 0xFFF1U;
            CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 0);
        }

        if (work->sub.flags & 0x20000000U) {
            work->flags &= ~0x7E0U;
            work->sub.state_flags &= 0xFFF1U;
            work->sub.state_flags &= 0x777FU;
            work->sub.vel.x = 0.0f;
            work->sub.vel.z = 0.0f;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
            memcpy(&dispatch_tbl, &gWorkMem_0118, sizeof(gWorkMem_0118));
            dispatch_current_state(actor, dispatch_tbl);
            return NULL;
        }
    }

    actor->state_depth++;
    dispatch_current_state(actor, s_action_state_table);
    actor->state_depth--;
    return NULL;
}

void * CharReinhardt_Leaf_0014(void *node) {
    ReinhardtActor *actor = node;
    u16 state_flags = actor->work->sub.state_flags;

    if (state_flags & 0x8000U) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
        dispatch_current_state(actor, s_action_state_table);
    } else if (state_flags & 0x0800U) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
        dispatch_current_state(actor, s_action_state_table);
    } else if (state_flags & 0x0080U) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 5);
        dispatch_current_state(actor, s_action_state_table);
    }
    return NULL;
}

void * CharReinhardt_Math_0015(void *node) {
    enter_action_state(node, 0x200U, 8U, 0x9F, 0xA1, 0x4000U);
    return NULL;
}

s32 CharReinhardt_Leaf_0016(void *node) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work = actor->work;
    s16 next_action;

    GfxModel_Step_0023(actor);
    next_action = work->sub.next_action;
    if (next_action == 0xF1) {
        work->sub.state_flags &= 0x7FFFU;
        next_action = work->sub.next_action;
    }
    if (next_action == -1) {
        work->sub.flags |= 0x20000000U;
    }
    GfxModel_Math_0033(actor);
    work->sub.vel.x = (f32)((f64)work->sub.vel.x * 0.7);
    work->sub.vel.z = (f32)((f64)work->sub.vel.z * 0.7);
    if (work->sub.flags & 0x20000000U) {
        work->sub.state_flags &= 0xFFF7U;
    }
    return 0;
}

void * CharReinhardt_Math_0017(void *node) {
    enter_action_state(node, 0x100U, 4U, 0xA0, 0xA2, 0x0400U);
    return NULL;
}

s32 CharReinhardt_Leaf_0018(void *node) {
    ReinhardtActor *actor = node;
    ReinhardtWork *work = actor->work;
    s16 next_action;

    GfxModel_Step_0023(actor);
    next_action = work->sub.next_action;
    if (next_action == 0xF1) {
        next_action = work->sub.next_action;
        work->sub.state_flags &= 0xF7FFU;
    }
    if (next_action == -1) {
        work->sub.flags |= 0x20000000U;
    }
    GfxModel_Math_0033(actor);
    if (work->sub.flags & 0x20000000U) {
        work->sub.state_flags &= 0xFFFBU;
    }
    return 0;
}
