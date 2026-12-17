/*
 * Carrie Fernandez (beta) charged-aim and multi-orb projectile spell logic.
 */
#include "game_api.h"
#include "characters/char_carrie_beta.h"
#include <string.h>

static s32 s_cast_abort_count = 0;
static s16 s_charge_timer = 0;
static s16 s_charge_aim_step = 0;
static f32 s_charge_blend = 0.0f;
static f32 s_charge_scale_max = 1.0f;
static CharCarrieVfx *s_charge_vfx = NULL;

static u16 s_charge_sfx_table[6] = {
    0x03F5, 0x03F7, 0x040A, 0x03F5, 0x0323, 0x0000,
};

static s32 s_aim_axis_zero_a = 0;
static s16 s_release_timer = 0;
static s16 s_release_aim_step = 0;
static f32 s_release_blend = 0.0f;
static s32 s_release_lock_id = 0;

static u16 s_release_sfx_table[6] = {
    0x03F5, 0x03F7, 0x040A, 0x03F5, 0x0323, 0x0000,
};

static s32 s_aim_axis_zero_b = 0;

static const s16 s_orb_spawn_frames[2][4][3] = {
    { { 6, 8, 10 }, { 6, -1, -1 }, { 6, 8, -1 }, { 6, 8, -1 } },
    { { 4, 6, 8 }, { 4, -1, -1 }, { 4, 6, -1 }, { 4, 6, -1 } },
};

static s32 s_orb_spawn_budget = 0;
static const s16 s_orb_obj_ids[4] = { 0x00A3, 0x00A4, 0x00A5, 0x00A6 };

static const f32 s_missile_speeds[5] = {
    3000.0f, 3000.0f, 3000.0f, 3000.0f, 3000.0f,
};

static const s32 s_missile_lifetimes[3] = { 500, 900, 1300 };

static const u16 s_missile_sfx_table[2][3] = {
    { 0x02F0, 0x01DE, 0x01E0 },
    { 0x039C, 0x01DF, 0x01E1 },
};

static s32 s_missile_sfx_toggle = 0;

static void *read_global_ptr(const void *src, size_t src_size) {
    void *ptr = NULL;
    size_t copy_size = src_size < sizeof(ptr) ? src_size : sizeof(ptr);

    memcpy(&ptr, src, copy_size);
    return ptr;
}

static s32 ptr_to_s32(const void *ptr) {
    s32 bits = 0;
    size_t copy_size = sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr);

    memcpy(&bits, &ptr, copy_size);
    return bits;
}

static s32 f32_to_bits(f32 val) {
    s32 bits = 0;

    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

static f32 read_gs_float_0008(void) {
    f32 val = 0.0f;

    memcpy(&val, &gGameState.state_field_0008, sizeof(val));
    return val;
}

static void reset_sibling_ctrl(CharCarrieSiblingCtrl *ctrl, s32 set_blend) {
    if (ctrl != NULL) {
        ctrl->state_flags &= 0xF0EC;
        ctrl->fade_a_mode = 0;
        ctrl->fade_b_mode = 0;
        ctrl->state_flags |= 0x80;
        ctrl->state_flags &= 0x7FFF;
        ctrl->alpha_channel = 0;
        ctrl->state_flags &= 0xFFBF;
        if (set_blend) {
            ctrl->blend_mode = 5;
        }
    }
}

static void configure_sibling_fades(CharCarrieSiblingCtrl *ctrl, u8 a_mode, u8 a_rate, u8 b_mode, u8 b_rate) {
    if (ctrl != NULL && !(ctrl->state_flags & 0x100)) {
        ctrl->fade_a_mode = a_mode;
        ctrl->fade_a_rate = a_rate;
        ctrl->state_flags &= 0xFF7F;
        ctrl->state_flags |= 0x10;
    }
    if (ctrl != NULL && !(ctrl->state_flags & 0x200)) {
        ctrl->fade_b_mode = b_mode;
        ctrl->fade_b_rate = b_rate;
        ctrl->state_flags &= 0xFF7F;
        ctrl->state_flags |= 0x18;
    }
}

static void update_player_yaw_toward_target(void *target_mem, f32 blend_t) {
    Vec3f *aim_pos = TransformNode_ResolveBuffer(target_mem);
    CharCarrieFigure *wm_fig = read_global_ptr(&gWorkMem_0460, sizeof(gWorkMem_0460));
    f32 dx = aim_pos->x - wm_fig->pos.x;
    f32 dy = aim_pos->y - wm_fig->pos.y;
    f32 dz = aim_pos->z - wm_fig->pos.z;
    s16 cur_yaw = wm_fig->yaw;

    (void)dy;
    wm_fig->yaw = (s16)(cur_yaw + (s16)((f32)(s16)(CoreObj_Math_0111(-dz, dx) - cur_yaw) * blend_t));
}

static void update_lock_on_reticle(void *target_mem, s32 *axis_zero, s16 aim_step, f32 blend_t) {
    CharCarrieTargetBlock *target_blk = target_mem;
    Vec3f *aim_pos = TransformNode_ResolveBuffer(target_mem);

    if ((target_blk->flags >> 29) != 0) {
        CharCarrieFigure *wm_fig = read_global_ptr(&gWorkMem_0460, sizeof(gWorkMem_0460));
        void *pfig_raw = gGameState.state_field_2960;
        CharCarrieFigure *pfig = pfig_raw;
        void *cam_ptr = read_global_ptr(&gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
        Vec3f offset;

        offset.x = aim_pos->x - wm_fig->pos.x;
        offset.y = aim_pos->y - wm_fig->pos.y;
        offset.z = aim_pos->z - wm_fig->pos.z;
        GfxModel_Math_0019(&offset, &offset, 0, 0x471C, -0x471C, axis_zero, aim_step);
        offset.x += pfig->pos.x;
        offset.y += pfig->pos.y;
        offset.z += pfig->pos.z;
        GfxModel_Math_0021(cam_ptr, &offset, blend_t, &gGameState);
    }
}

static void dispatch_charge_phase(u8 phase, void *node) {
    switch (phase) {
    case CARRIE_CHARGE_INIT:
        CharCarrie_Math_0039(node);
        break;
    case CARRIE_CHARGE_START:
        CharCarrie_Step_0040(node);
        break;
    case CARRIE_CHARGE_RAMP:
        CharCarrie_Math_0041(node);
        break;
    case CARRIE_CHARGE_HOLD:
        CharCarrie_Math_0042(node);
        break;
    case CARRIE_CHARGE_DECAY:
        CharCarrie_Math_0043(node);
        break;
    default:
        break;
    }
}

static void dispatch_release_phase(u8 phase, void *node) {
    switch (phase) {
    case CARRIE_RELEASE_INIT:
        CharCarrie_Leaf_0048(node);
        break;
    case CARRIE_RELEASE_START:
        CharCarrie_Step_0049(node);
        break;
    case CARRIE_RELEASE_RAMP:
        CharCarrie_Math_0050(node);
        break;
    case CARRIE_RELEASE_HOLD:
        CharCarrie_Math_0051(node);
        break;
    case CARRIE_RELEASE_DECAY:
        CharCarrie_Math_0052(node);
        break;
    default:
        break;
    }
}

static void dispatch_missile_phase(u8 phase, void *node) {
    switch (phase) {
    case CARRIE_MISSILE_INIT:
        CharCarrie_Math_0058(node);
        break;
    case CARRIE_MISSILE_UPDATE:
        CharCarrie_Math_0059(node);
        break;
    case CARRIE_MISSILE_CLEANUP:
        CharCarrie_Leaf_0060(node);
        break;
    default:
        break;
    }
}

void * CharCarrie_Math_0039(void *node) {
    CharCarrieObject *obj = node;
    CharCarrieFigure *fig;
    CharCarrieFigure *wm_fig;
    CharCarrieVfx *vfx;
    CharCarrieStateSlot *slot;
    void *static_ctx;
    s32 high_bit = -0x8000;

    static_ctx = read_global_ptr(gStaticData_1622, sizeof(u32));
    fig = CoreObj_Math_0131(0x10, static_ctx);
    obj->figure = fig;
    fig->flags |= 0x80;
    fig->dlist_addr = CVL_SEG06_OFF_000160;
    fig->priority = 0x63;
    fig->kind_flags = (s16)(fig->kind_flags | high_bit);
    fig->flags |= 0x8000;
    fig->scale.z = 1.0f;
    fig->scale.y = 1.0f;
    fig->scale.x = 1.0f;

    wm_fig = read_global_ptr(&gWorkMem_0460, sizeof(gWorkMem_0460));
    fig->owner_node = wm_fig->child_node->child_node->child_node->alt_node->alt_node->child_node->child_node;

    vfx = GfxVfx_Step_0012(fig, 2, 0x500);
    s_charge_vfx = vfx;
    if (vfx == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    vfx->render_flags &= 0xF9FF;
    vfx->render_flags &= 0x8FFF;
    vfx->flags_00 &= 0xFAFF;
    vfx->active_flag = 1;
    vfx->duration = 0x1F4;
    vfx->render_flags |= 0x1000;
    vfx->offset_y = -25.0f;
    vfx->scale = 45.0f;

    GfxVfx_Step_0221(8, 0, 0, 5, -0x5A, 0, CARRIE_RGBA8(0x6E, 0x00, 0x6E, 0x00),
                     CARRIE_RGBA8(0xFF, 0x00, 0x96, 0x18), 1, obj, ptr_to_s32(&fig->attach_pos));

    reset_sibling_ctrl(obj->sibling_ctrl, 1);

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    slot = &obj->state_slots[obj->state_depth];
    slot->step += 1;
    dispatch_charge_phase(slot->phase, obj);
    return NULL;
}

void * CharCarrie_Step_0040(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieFigure *fig;
    CharCarrieFigure *pfig;
    CharCarrieStateSlot *slot;
    void *pfig_raw;
    u16 in_flags;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    fig = obj->figure;
    if (player->input_flags & 4) {
        fig->kind_flags &= 0x7FFF;
        s_charge_aim_step = 0;
        pfig_raw = gGameState.state_field_2960;
        pfig = pfig_raw;
        if (player->action_flags & 0x400) {
            fig->owner_node = pfig->child_node->child_node->child_node->alt_node->child_node->child_node;
        } else {
            fig->owner_node = pfig->child_node->child_node->child_node->alt_node->alt_node->child_node->child_node;
        }
        player->status_b |= 0x40000000U;
        CoreObj_Leaf_0011(&player->target_b, &gWorkMem_0162, 0x24);

        reset_sibling_ctrl(obj->sibling_ctrl, 0);
        configure_sibling_fades(obj->sibling_ctrl, 1, 0x19, 2, 0x0A);

        Archive_Math_0176(0x219, &pfig->pos);
        Audio_TriggerIndexedEntry(s_charge_sfx_table, 0);

        in_flags = player->input_flags;
        if (!(in_flags & 0x8000) && (in_flags & 0x4000)) {
            player->input_flags = in_flags & 0xBFFF;
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_charge_phase(slot->phase, obj);
    }
    return NULL;
}

s32 CharCarrie_Math_0041(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieFigure *fig;
    void *target_raw;
    CharCarrieTargetBlock *target_blk;
    f32 scale_t;
    f32 blend_t;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    fig = obj->figure;
    CharCarrie_Step_0044(0);
    s_charge_timer += 1;
    scale_t = (f32)s_charge_timer * 0.25;
    if (scale_t > 1.0) {
        scale_t = 1.0f;
    }
    fig->scale.y = scale_t * s_charge_scale_max;
    blend_t = (f32)s_charge_timer / 5.0;
    if (blend_t > 1.0) {
        blend_t = 1.0f;
    }
    if (blend_t == 1.0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }

    target_raw = &gWorkMem_0162;
    target_blk = target_raw;
    if ((player->action_flags & 0x100) && ((target_blk->flags >> 29) != 0) && !(player->input_flags & 0x400)) {
        update_player_yaw_toward_target(&gWorkMem_0162, blend_t);
    }
    s_charge_blend = blend_t;
    CharCarrie_Math_0045(obj);
    return 0;
}

void * CharCarrie_Math_0042(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieStateSlot *slot;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    CharCarrie_Step_0044(0);
    if (!(player->input_flags & 4)) {
        s_charge_timer = 5;
        player->status_b &= 0xBFFFFFFFU;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_charge_phase(slot->phase, obj);
        return NULL;
    }
    s_charge_blend = 1.0f;
    CharCarrie_Math_0045(obj);
    return NULL;
}

void * CharCarrie_Math_0043(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieFigure *fig;
    CharCarrieStateSlot *slot;
    f32 blend_t;
    s32 high_bit = -0x8000;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    fig = obj->figure;
    CharCarrie_Step_0044(0);
    if (player->input_flags & 4) {
        s_charge_timer = (s16)((s_charge_timer - obj->state_slots[obj->state_depth].step) + 1);
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_charge_phase(slot->phase, obj);
        return NULL;
    }
    blend_t = (f32)(s_charge_timer - obj->state_slots[obj->state_depth].step) / (f32)s_charge_timer;
    if (blend_t < 0.0) {
        blend_t = 0.0f;
    }
    if (blend_t == 0.0) {
        fig->kind_flags = (s16)(fig->kind_flags | high_bit);
        s_charge_timer = 0;
        reset_sibling_ctrl(obj->sibling_ctrl, 0);
        s_charge_vfx->flags_00 &= 0xFAFF;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
    }
    fig->scale.y = blend_t * s_charge_scale_max;
    s_charge_blend = blend_t;
    CharCarrie_Math_0045(obj);
    return NULL;
}

void CharCarrie_Step_0044(s32 unused) {
    CharCarriePlayer *player;

    (void)unused;
    if (s_charge_aim_step < 7) {
        player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
        if (player->status_b & 0x40000000U) {
            CoreObj_Leaf_0011(&player->target_b, &gWorkMem_0162, 0x24);
        }
    }
}

s32 CharCarrie_Math_0045(void *node) {
    CharCarrieObject *obj = node;

    update_lock_on_reticle(&gWorkMem_0162, &s_aim_axis_zero_a, s_charge_aim_step, s_charge_blend);
    CoreMath_Step_0098(obj->figure);
    CharCarrie_Leaf_0046(obj);
    return 0;
}

s32 CharCarrie_Leaf_0046(void *node) {
    (void)node;
    if (s_charge_aim_step == 1) {
        s_charge_vfx->flags_00 |= 0x500;
    }
    if (s_charge_aim_step == 0x0E) {
        s_charge_vfx->flags_00 &= 0xFAFF;
    }
    s_charge_aim_step += 1;
    return 0;
}

s32 CharCarrie_Leaf_0047(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieStateSlot *slot;
    s32 run_substate = 0;

    if (!(obj->flags & 0x1000)) {
        run_substate = 1;
    } else {
        player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
        if (!(player->lock_flags & 0x80000000U)) {
            if (gGameState.state_field_2BC8 != 0) {
                if (s_release_lock_id == 0) {
                    s_release_lock_id = gGameState.state_field_2BC8;
                    s_release_timer = 0;
                    CoreObj_Leaf_0047(obj->state_slots, &obj->state_depth, 1);
                }
            } else {
                if (s_release_lock_id != 0) {
                    s_release_lock_id = 0;
                }
                run_substate = 1;
            }
        }
    }

    if (run_substate) {
        obj->state_depth += 1;
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_release_phase(slot->phase, obj);
        obj->state_depth -= 1;
    }
    return 0;
}

void * CharCarrie_Leaf_0048(void *node) {
    CharCarrieObject *obj = node;
    CharCarrieStateSlot *slot;

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    slot = &obj->state_slots[obj->state_depth];
    slot->step += 1;
    dispatch_release_phase(slot->phase, obj);
    return NULL;
}

void * CharCarrie_Step_0049(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieStateSlot *slot;
    u16 in_flags;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    if (player->input_flags & 2) {
        s_release_aim_step = 0;
        player->status_a |= 0x20000000U;
        CoreObj_Leaf_0011(&player->target_a, &gWorkMem_0164, 0x24);
        Audio_TriggerIndexedEntry(s_release_sfx_table, 0);
        in_flags = player->input_flags;
        if (!(in_flags & 0x8000) && (in_flags & 0x4000)) {
            player->input_flags = in_flags & 0xBFFF;
        }
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_release_phase(slot->phase, obj);
    }
    return NULL;
}

void CharCarrie_Math_0050(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    void *target_raw = &gWorkMem_0164;
    CharCarrieTargetBlock *target_blk = target_raw;
    f32 blend_t;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    CharCarrie_Step_0053(0);
    s_release_timer += 1;
    blend_t = (f32)s_release_timer / 5.0;
    if (blend_t > 1.0) {
        blend_t = 1.0f;
    }
    if (blend_t == 1.0) {
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
    if ((player->action_flags & 0x10) && ((target_blk->flags >> 29) != 0) && !(player->input_flags & 0x40)) {
        update_player_yaw_toward_target(&gWorkMem_0164, blend_t);
    }
    s_release_blend = blend_t;
    CharCarrie_Math_0054(obj);
}

void * CharCarrie_Math_0051(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieStateSlot *slot;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    CharCarrie_Step_0053(0);
    if (!(player->input_flags & 2)) {
        s_release_timer = 5;
        player->status_a &= 0xDFFFFFFFU;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_release_phase(slot->phase, obj);
        return NULL;
    }
    s_release_blend = 1.0f;
    CharCarrie_Math_0054(obj);
    return NULL;
}

void * CharCarrie_Math_0052(void *node) {
    CharCarrieObject *obj = node;
    CharCarriePlayer *player;
    CharCarrieStateSlot *slot;
    f32 blend_t;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    CharCarrie_Step_0053(0);
    if (player->input_flags & 2) {
        s_release_timer = (s16)((s_release_timer - obj->state_slots[obj->state_depth].step) + 1);
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_release_phase(slot->phase, obj);
        return NULL;
    }
    blend_t = (f32)(s_release_timer - obj->state_slots[obj->state_depth].step) / (f32)s_release_timer;
    if (blend_t < 0.0) {
        blend_t = 0.0f;
    }
    if (blend_t == 0.0) {
        s_release_timer = 0;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
    }
    s_release_blend = blend_t;
    CharCarrie_Math_0054(obj);
    return NULL;
}

void CharCarrie_Step_0053(s32 unused) {
    CharCarriePlayer *player;

    (void)unused;
    if (s_release_aim_step < 7) {
        player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
        if (player->status_a & 0x20000000U) {
            CoreObj_Leaf_0011(&player->target_a, &gWorkMem_0164, 0x24);
        }
    }
}

void CharCarrie_Math_0054(void *node) {
    update_lock_on_reticle(&gWorkMem_0164, &s_aim_axis_zero_b, s_release_aim_step, s_release_blend);
    CharCarrie_Step_0055(node);
}

void CharCarrie_Step_0055(void *node) {
    void *input_raw = &gWorkMem_0110;
    CharCarrieInputState *input = input_raw;
    void *cost_raw = &gStaticData_0163;
    const s16 *cost_tbl = cost_raw;
    void *cam_ptr;
    s16 step;
    s32 i;

    step = s_release_aim_step;
    if (step == 0) {
        s_orb_spawn_budget = 1;
    } else if (input->active != 0 && (input->pressed_buttons & 4)) {
        s_orb_spawn_budget += 1;
    }

    for (i = 0; i < 3; i++) {
        if (step == s_orb_spawn_frames[gGameState.state_field_0084][gGameState.state_field_287E - 1][i] &&
            s_orb_spawn_budget != 0) {
            s_orb_spawn_budget -= 1;
            if (i == 0 || gGameState.state_field_287E != 3 || gGameState.state_field_2B66 == 2) {
                cam_ptr = read_global_ptr(&gGameState.state_field_295C, sizeof(gGameState.state_field_295C));
                if (GfxRender_Math_0007(cam_ptr) != 0) {
                    if (i == 0 || UiMenu_Leaf_0058(2, cost_tbl[(gGameState.state_field_2B58 * 4) + gGameState.state_field_287E - 1]) >= 0) {
                        void *slot_arg = NULL;
                        memcpy(&slot_arg, &i, sizeof(i));
                        CharCarrie_Step_0056(node, slot_arg);
                    }
                }
            }
        }
    }
    s_release_aim_step += 1;
}

void CharCarrie_Step_0056(void *parent, void *slot_id) {
    CvlObjectNode *child;

    child = CoreObj_Step_0054(parent, s_orb_obj_ids[gWorkMem_0439 - 1]);
    if (child != NULL) {
        child->extra_data = slot_id;
    }
}

void * CharCarrie_Leaf_0057(void *node) {
    CharCarrieObject *obj = node;
    CharCarrieStateSlot *slot;

    obj->state_depth += 1;
    slot = &obj->state_slots[obj->state_depth];
    slot->step += 1;
    dispatch_missile_phase(slot->phase, obj);
    obj->state_depth -= 1;
    return NULL;
}

void * CharCarrie_Math_0058(void *node) {
    CharCarrieObject *obj = node;
    CharCarrieMissileWork *work;
    CharCarrieMissileState *state;
    CharCarrieFigure *fig;
    CharCarrieVfx *vfx;
    CharCarriePlayer *player;
    CharCarrieFigure *wm_fig;
    CharCarrieStateSlot *slot;
    Vec3f dir_a;
    Vec3f dir_b;
    Vec3f ray_origin;
    Vec3f ray_delta;
    Vec3f aim_delta;
    Vec3f *aim_pos;
    void *static_ctx;
    s32 hit_flags;
    f32 speed;
    f32 dist_xz;
    f32 inv_dist;
    f32 boost;
    f32 dot;
    s16 lifetime;
    s16 yaw;

    if (CoreObj_Step_0067(obj, 0, 0xB8, 0) == 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    work = obj->work;
    state = &work->state;
    state->kind = 5;

    static_ctx = read_global_ptr(gStaticData_1622, sizeof(u32));
    fig = CoreObj_Math_0131(0x210, static_ctx);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    fig->flags |= 0x880;
    fig->dlist_addr = CVL_SEG06_OFF_000AE0;
    fig->priority = 0x6B;
    fig->node_id = -1;
    state->slot_index = gWorkMem_0488;

    vfx = GfxVfx_Step_0012(fig, 2, 0x100);
    work->vfx = vfx;
    if (vfx == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    vfx->render_flags &= 0xF9FF;
    vfx->active_flag = 1;
    vfx->scale = 10.0f;
    vfx->render_flags &= 0x8FFF;
    vfx->duration = (s16)s_missile_lifetimes[state->slot_index];
    vfx->render_flags |= 0x3000;

    GfxVfx_Step_0221(0, -0xA, 0, 0, 0xA, 0, CARRIE_RGBA8(0xA0, 0x40, 0x80, 0x00),
                     CARRIE_RGBA8(0x80, 0x00, 0x80, 0x18), 1, obj, ptr_to_s32(&fig->attach_pos));

    reset_sibling_ctrl(obj->sibling_ctrl, 1);
    configure_sibling_fades(obj->sibling_ctrl, 0, 0x64, (u8)(kFloatConst_0276 * 0.100000001f), 0x19);

    CharCarrie_Math_0061(&state->pos, &dir_a);
    state->prev_pos = state->pos;
    fig->pos = state->pos;

    state->trail_pos[0] = state->pos;
    state->trail_pos[1] = state->pos;
    state->trail_pos[2] = state->pos;

    player = read_global_ptr(&gGameState.state_field_2968, sizeof(gGameState.state_field_2968));
    ray_origin.x = player->pos_x;
    ray_origin.y = state->pos.y;
    ray_origin.z = player->pos_z;
    ray_delta.x = state->pos.x - ray_origin.x;
    ray_delta.y = 0.0f;
    ray_delta.z = state->pos.z - ray_origin.z;
    GfxRender_Math_0095(&ray_origin, &ray_delta, f32_to_bits(0.1f), f32_to_bits(-0.1f), &hit_flags);

    if (hit_flags & 0x10000000) {
        s_cast_abort_count += 1;
        (void)s_cast_abort_count;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 2);
        slot = &obj->state_slots[obj->state_depth];
        slot->step += 1;
        dispatch_missile_phase(slot->phase, obj);
        return NULL;
    }

    CharCarrie_Step_0069(state->slot_index);
    CoreObj_Leaf_0011(&gWorkMem_0160, &state->target, 0x24);

    if ((state->target.flags >> 29) != 0) {
        aim_pos = TransformNode_ResolveBuffer(&state->target);
        aim_delta.x = aim_pos->x - state->pos.x;
        aim_delta.y = aim_pos->y - state->pos.y;
        aim_delta.z = aim_pos->z - state->pos.z;
        CoreObj_Math_0100(&dir_a, 1.0f);
        dir_b = aim_delta;
        CoreObj_Math_0100(&dir_b, 1.0f);
        dot = (dir_b.x * dir_a.x) + (dir_b.y * dir_a.y) + (dir_b.z * dir_a.z);
        if ((f64)dot < 0.9848078) {
            CoreObj_Math_0100(&dir_a, player->speed_info->proj_speed);
            aim_delta = dir_a;
        }
    } else {
        wm_fig = read_global_ptr(&gWorkMem_0460, sizeof(gWorkMem_0460));
        yaw = wm_fig->yaw;
        aim_delta.x = (player->speed_info->proj_speed * ((f32)coss(yaw) / 32767.0f) + wm_fig->pos.x) - state->pos.x;
        aim_delta.y = ((f32)((f64)player->aim_height * 0.5) + wm_fig->pos.y) - state->pos.y;
        aim_delta.z = (player->speed_info->proj_speed * -((f32)sins(yaw) / 32767.0f) + wm_fig->pos.z) - state->pos.z;
    }

    speed = s_missile_speeds[gGameState.state_field_2876] * (f32)(1.0 / (f64)read_gs_float_0008());
    dist_xz = __osSdkHelper_118((aim_delta.z * aim_delta.z) + (aim_delta.x * aim_delta.x));
    if (dist_xz != 0.0f) {
        inv_dist = (f32)(1.0 / (f64)dist_xz);
        boost = (player->vel_x * (aim_delta.x * inv_dist)) + ((aim_delta.z * inv_dist) * player->vel_z);
        if ((f64)boost > 0.0) {
            speed += boost;
        }
    }

    lifetime = (s16)(dist_xz / speed);
    state->lifetime_a = lifetime;
    state->lifetime_b = lifetime;
    state->gravity = player->gravity;

    dir_a = aim_delta;
    CoreObj_Math_0100(&dir_a, 1.0f);
    state->vel.x = dir_a.x * speed;
    state->vel.y = dir_a.y * speed;
    state->vel.z = dir_a.z * speed;
    state->vel.y = (f32)((f64)state->vel.y + (0.5 * (f64)(-state->gravity) * (f64)state->lifetime_a));
    CoreMath_Math_0001(fig, 0, state->vel.x, state->vel.y, state->vel.z);

    s_missile_sfx_toggle += 1;
    wm_fig = read_global_ptr(&gWorkMem_0460, sizeof(gWorkMem_0460));
    Archive_Math_0176(s_missile_sfx_table[s_missile_sfx_toggle & 1][state->slot_index], &wm_fig->pos);

    obj->flags |= 0x1000;
    CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    return NULL;
}
