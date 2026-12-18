/*
 * Catacomb Hall stage visual effects: falling/drifting particles, scrolling
 * translucent plane effects, and an orbiting 12-orb ring around the player.
 */
#include <string.h>
#include "game_api.h"
#include "stages/stage_catacomb_hall.h"

static const StageCatacombHallDlistEntry sDriftParticleVariants[9] = {
    { 0x06016890U, 0.4f },
    { 0x06016A50U, 0.4f },
    { 0x060171C0U, 0.6f },
    { 0x06017390U, 0.46666667f },
    { 0x06017518U, 0.53333336f },
    { 0x060176C0U, 0.6666667f },
    { 0x06016890U, 0.33333334f },
    { 0x060171C0U, 0.33333334f },
    { 0x06017390U, 0.33333334f },
};

static StageCatacombHallVfxDesc sScrollVfxVariants[2] = {
    {
        0x06018460U, 0x06018490U, 0x06001E00U, 0x0600B720U,
        { 0.25f, 0.125f }, { 0.0f, 0.0f },
        0x00010606U, 0x000F000FU,
    },
    {
        0x06018780U, 0x060187B8U, 0x06001E00U, 0x0600B700U,
        { -0.25f, -0.25f }, { 0.0f, 0.0f },
        0x00010606U, 0x000F000FU,
    },
};

static const u8 sScrollVfxAlphaByVariant[2] = { 0x10U, 0x40U };

static const StageCatacombHallOrbEntry sOrbRingEntries[12] = {
    { 0.1f,   500.0f,  0x0000U, 0x0009U },
    { 0.1f,   500.0f,  0x9555U, 0x0009U },
    { 0.075f, 700.0f,  0x2AAAU, 0x0006U },
    { 0.06f,  800.0f,  0x8000U, 0x0006U },
    { 0.075f, 700.0f,  0xD555U, 0x0006U },
    { 0.05f,  900.0f,  0x1555U, 0x0004U },
    { 0.04f,  950.0f,  0x6AAAU, 0x0004U },
    { 0.05f,  900.0f,  0xC000U, 0x0004U },
    { 0.04f,  950.0f,  0x0000U, 0x0004U },
    { 0.025f, 1000.0f, 0x4000U, 0x0003U },
    { 0.02f,  1000.0f, 0x5555U, 0x0003U },
    { 0.025f, 1000.0f, 0xAAAAU, 0x0003U },
};

static void *resolve_seg_dlist(u32 seg_addr) {
    void *handle = NULL;
    size_t copy_len = sizeof(seg_addr) < sizeof(handle) ? sizeof(seg_addr) : sizeof(handle);

    memcpy(&handle, &seg_addr, copy_len);
    return handle;
}

static s32 marshal_node_arg(void *node) {
    s32 bits = 0;
    size_t copy_len = sizeof(bits) < sizeof(node) ? sizeof(bits) : sizeof(node);

    memcpy(&bits, &node, copy_len);
    return bits;
}

static u32 read_gamestate_tint_color(void) {
    u32 color = 0;

    memcpy(&color, &gGameState.state_field_007C, sizeof(color));
    return color;
}

void *StageCatacombHall_Leaf_0001(void *node) {
    StageCatacombHallObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageCatacombHallStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter = (u8)(slot->counter + 1);

    switch (slot->state) {
    case CATACOMB_PHASE_INIT:
        StageCatacombHall_Math_0002(obj);
        break;
    case CATACOMB_PHASE_UPDATE:
        StageCatacombHall_Leaf_0003(obj);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCatacombHall_Math_0002(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallSpawnDesc *spawn_desc = obj->spawn_desc;
    StageCatacombHallFig *fig;
    u16 variant;
    void *dlist_ptr;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->fig = fig;
    fig->ctx_handle = gWorkMem_0473;
    variant = spawn_desc->variant_id;
    dlist_ptr = resolve_seg_dlist(sDriftParticleVariants[variant].dlist_seg_addr);
    fig->dlist = dlist_ptr;
    WorldGen_Leaf_0036(obj, fig);

    fig->flags |= 0x900U;
    fig->color_index = gGameState.state_field_2B0C;
    fig->tint_color = read_gamestate_tint_color();
    WorldGen_Step_0138(fig, fig->dlist);

    obj->data.drift.drop_speed = sDriftParticleVariants[spawn_desc->variant_id].drop_speed;
    obj->data.drift.base_x = fig->pos.x;
    obj->data.drift.base_y = fig->pos.y;
    obj->data.drift.base_z = fig->pos.z;
    WorldGen_Leaf_0039(obj);

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    if (spawn_desc->variant_id >= 6U) {
        fig->rot.z = -0x1000;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 3);
    }
}

void *StageCatacombHall_Leaf_0003(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallFig *fig = obj->fig;
    s16 depth;
    StageCatacombHallStateSlot *slot;

    fig->color_index = gGameState.state_field_2B0C;
    fig->tint_color = read_gamestate_tint_color();

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter = (u8)(slot->counter + 1);

    switch (slot->state) {
    case CATACOMB_SUBSTATE_0:
        StageCatacombHall_Leaf_0004(obj);
        break;
    case CATACOMB_SUBSTATE_1:
        StageCatacombHall_Leaf_0005(obj);
        break;
    case CATACOMB_SUBSTATE_2:
        StageCatacombHall_Leaf_0006(obj);
        break;
    case CATACOMB_SUBSTATE_3:
        StageCatacombHall_Leaf_0007(marshal_node_arg(obj));
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCatacombHall_Leaf_0004(void *node) {
    StageCatacombHallObj *obj = node;
    u16 active_flags = 0;

    memcpy(&active_flags, gWorkMem_0423, sizeof(active_flags));
    if ((active_flags & 0x2000U) != 0U) {
        obj->data.drift.timer = ((CoreObj_Leaf_0102(0x7FFF) & 0x700) >> 8) + 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCatacombHall_Leaf_0005(void *node) {
    StageCatacombHallObj *obj = node;

    obj->data.drift.timer--;
    if (obj->data.drift.timer < 0) {
        obj->data.drift.drop_offset = 0.0f;
        obj->data.drift.timer = ((CoreObj_Leaf_0102(0x7FFF) & 0x700) >> 8) + 1;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageCatacombHall_Leaf_0006(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallFig *fig = obj->fig;
    u32 jitter_x;
    u32 jitter_z;

    obj->data.drift.drop_offset += obj->data.drift.drop_speed;
    if (250.0 < (f64)obj->data.drift.drop_offset) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }

    fig->pos.y = obj->data.drift.base_y - obj->data.drift.drop_offset;
    jitter_x = (u32)CoreObj_Leaf_0102(2);
    fig->pos.x = (f32)jitter_x + obj->data.drift.base_x;
    jitter_z = (u32)CoreObj_Leaf_0102(2);
    fig->pos.z = (f32)jitter_z + obj->data.drift.base_z;

    obj->data.drift.timer--;
    if (obj->data.drift.timer == 0) {
        CoreObj_Leaf_0102(0x64);
        CoreObj_Leaf_0102(0x64);
        CoreObj_Leaf_0102(0x7FFF);
        obj->data.drift.timer = ((CoreObj_Leaf_0102(0x7FFF) & 0x700) >> 8) + 1;
    }
}

void StageCatacombHall_Leaf_0007(s32 unused) {
    (void)unused;
}

void *StageCatacombHall_Leaf_0008(void *node) {
    StageCatacombHallObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageCatacombHallStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter = (u8)(slot->counter + 1);

    switch (slot->state) {
    case CATACOMB_SUBSTATE_0:
        StageCatacombHall_Math_0009(obj);
        break;
    case CATACOMB_SUBSTATE_1:
        StageCatacombHall_Leaf_0010(obj);
        break;
    case CATACOMB_SUBSTATE_2:
        StageCatacombHall_Leaf_0011(marshal_node_arg(obj));
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCatacombHall_Math_0009(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallSpawnDesc *spawn_desc = obj->spawn_desc;
    StageCatacombHallFig *fig;
    void *dlist_ptr;

    fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    obj->fig = fig;
    WorldGen_Leaf_0036(obj, fig);

    dlist_ptr = resolve_seg_dlist(CVL_SEG06_OFF_018838);
    fig->dlist = dlist_ptr;
    fig->flags |= 0x900U;
    fig->ctx_handle = (u32)gGameState.state_field_2B14;
    fig->color_index = gGameState.state_field_2B0C;
    fig->tint_color = read_gamestate_tint_color();
    WorldGen_Step_0138(fig, dlist_ptr);
    WorldGen_Leaf_0039(obj);

    if (spawn_desc->variant_id != 0U) {
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        return;
    }

    obj->data.fall.offset_y = -50.0f;
    obj->data.fall.anchor_y = (f32)((f64)fig->pos.y + (-50.0));
    fig->pos.y = obj->data.fall.anchor_y + (-50.0f);
    fig->pos.z = (f32)((f64)fig->pos.z - 20.0);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageCatacombHall_Leaf_0010(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallFig *fig = obj->fig;

    obj->data.fall.offset_y = (f32)((f64)obj->data.fall.offset_y + 0.166666666667);
    if (300.0 <= (f64)obj->data.fall.offset_y) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
    fig->pos.y = obj->data.fall.anchor_y + obj->data.fall.offset_y;
}

void StageCatacombHall_Leaf_0011(s32 unused) {
    (void)unused;
}

void *StageCatacombHall_Leaf_0012(void *node) {
    StageCatacombHallObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageCatacombHallStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter = (u8)(slot->counter + 1);

    switch (slot->state) {
    case CATACOMB_PHASE_INIT:
        StageCatacombHall_Math_0013(obj);
        break;
    case CATACOMB_PHASE_UPDATE:
        StageCatacombHall_Leaf_0014(obj);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCatacombHall_Math_0013(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallSpawnDesc *spawn_desc = obj->spawn_desc;
    StageCatacombHallFig *fig;
    StageCatacombHallVfx *vfx;
    StageCatacombHallVfxDesc *desc;
    void *dlist_ptr;
    void *desc_ptr;
    s16 sub_idx = 0;
    s32 i;

    fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    obj->fig = fig;
    WorldGen_Leaf_0036(obj, fig);

    if (spawn_desc->variant_id == 0U) {
        memcpy(&sub_idx, &gWorkMem_0446, sizeof(sub_idx));
        desc = &sScrollVfxVariants[sub_idx];
        fig->alpha = sScrollVfxAlphaByVariant[sub_idx];
    } else {
        desc = &sScrollVfxVariants[1];
        fig->alpha = sScrollVfxAlphaByVariant[1];
    }

    fig->ctx_handle = gWorkMem_0473;
    fig->flags |= 0x480U;
    dlist_ptr = resolve_seg_dlist(desc->dlist_b);
    fig->dlist = dlist_ptr;
    WorldGen_Step_0138(fig, dlist_ptr);

    desc_ptr = desc;
    vfx = WorldGen_Step_0128(obj, desc_ptr, 0);
    obj->data.vfx.handle = vfx;

    if (spawn_desc->variant_id == 0U) {
        vfx->color_b = 0xFFU;
        vfx->color_g = 0xFFU;
        vfx->color_r = 0xFFU;
        vfx->blend_mode = 1U;
    } else {
        vfx->color_r = gGameState.state_field_2B0C;
        vfx->color_g = gGameState.state_field_2B0D;
        vfx->color_b = gGameState.state_field_2B0E;
    }

    vfx->alpha = fig->alpha;
    for (i = 0; i < 2; i++) {
        obj->data.vfx.scroll_u[i] = desc->scroll_u[i];
        obj->data.vfx.scroll_v[i] = desc->scroll_v[i];
    }
    obj->data.vfx.pulse_phase = 0U;

    fig->vfx_result = WorldGen_Math_0127(vfx);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageCatacombHall_Leaf_0014(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallSpawnDesc *spawn_desc = obj->spawn_desc;
    StageCatacombHallFig *fig = obj->fig;
    StageCatacombHallVfx *vfx = obj->data.vfx.handle;
    f32 wrap_u;
    f32 wrap_v;
    u32 phase;
    s32 i;

    if (WorldGen_Step_0034(&fig->pos, vfx) != 0) {
        obj->callback(obj);
        return 0;
    }

    wrap_u = (f32)(1 << vfx->tile_w_shift);
    wrap_v = (f32)(1 << vfx->tile_h_shift);

    for (i = 1; i >= 0; i--) {
        vfx->uv_u[i] += obj->data.vfx.scroll_u[i];
        vfx->uv_v[i] += obj->data.vfx.scroll_v[i];

        if ((f64)vfx->uv_u[i] < 0.0) {
            vfx->uv_u[i] += wrap_u;
        } else if (wrap_u < vfx->uv_u[i]) {
            vfx->uv_u[i] -= wrap_u;
        }

        if ((f64)vfx->uv_v[i] < 0.0) {
            vfx->uv_v[i] += wrap_v;
        } else if (wrap_v < vfx->uv_v[i]) {
            vfx->uv_v[i] -= wrap_v;
        }
    }

    phase = (obj->data.vfx.pulse_phase + 0x444U) & 0xFFFFU;
    obj->data.vfx.pulse_phase = phase;
    vfx->alpha_anim = (s16)((s32)((f64)((f32)((f64)sins((u16)phase) / 32768.0)) * 64.0) + 0x80);

    if (spawn_desc->variant_id != 0U) {
        vfx->color_r = gGameState.state_field_2B0C;
        vfx->color_g = gGameState.state_field_2B0D;
        vfx->color_b = gGameState.state_field_2B0E;
    }

    fig->vfx_result = WorldGen_Math_0127(vfx);
    return 0;
}

void *StageCatacombHall_Leaf_0015(void *node) {
    StageCatacombHallObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    StageCatacombHallStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter = (u8)(slot->counter + 1);

    switch (slot->state) {
    case CATACOMB_PHASE_INIT:
        StageCatacombHall_Math_0016(obj);
        break;
    case CATACOMB_PHASE_UPDATE:
        StageCatacombHall_Step_0017(obj);
        break;
    default:
        break;
    }

    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void StageCatacombHall_Math_0016(void *node) {
    StageCatacombHallObj *obj = node;
    StageCatacombHallFig *fig;
    void *static_arg = NULL;
    void *main_dlist;
    void *orb_dlist;
    f32 orb_y;
    s32 i;

    memcpy(&static_arg, gStaticData_1621,
           sizeof(u32) < sizeof(static_arg) ? sizeof(u32) : sizeof(static_arg));

    fig = CoreObj_Math_0131(1, static_arg);
    obj->fig = fig;
    main_dlist = resolve_seg_dlist(CVL_SEG06_OFF_0179D0);
    fig->dlist = main_dlist;
    fig->flags |= 0x900U;
    fig->color_index = -1;
    fig->tint_color = 0x6870B8FFU;
    fig->pos.x = 1500.0f;
    fig->pos.z = 1500.0f;
    fig->ctx_handle = (u32)gGameState.state_field_2B14;
    fig->pos.y = 450.0f;

    switch (gGameState.state_field_2BC8) {
    case CATACOMB_ORB_MODE_43:
        orb_y = 225.0f;
        break;
    case CATACOMB_ORB_MODE_44:
        orb_y = 325.0f;
        break;
    case CATACOMB_ORB_MODE_45:
        orb_y = 125.0f;
        break;
    default:
        orb_y = 325.0f;
        break;
    }

    orb_dlist = resolve_seg_dlist(CVL_SEG06_OFF_017F50);
    for (i = 0; i < 12; i++) {
        StageCatacombHallFig *orb = CoreObj_Math_0131(0x201, static_arg);
        f32 scale = sOrbRingEntries[i].scale;

        obj->data.ring.orbs[i] = orb;
        orb->dlist = orb_dlist;
        orb->color_index = -1;
        orb->flags |= 0x900U;
        orb->tint_color = 0x6870B8FFU;
        orb->pos.y = orb_y;
        orb->ctx_handle = (u32)gGameState.state_field_2B14;
        orb->rot.y = (s16)sOrbRingEntries[i].initial_angle;
        orb->scale.z = scale;
        orb->scale.y = scale;
        orb->scale.x = scale;
        WorldGen_Step_0138(orb, orb_dlist);
    }

    obj->data.ring.saved_callback = obj->callback;
    obj->callback = StageCatacombHall_Leaf_0019;
    WorldGen_Leaf_0039(obj);
    StageCatacombHall_Leaf_0018(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

s32 StageCatacombHall_Step_0017(void *node) {
    StageCatacombHallObj *obj = node;
    s32 i;

    for (i = 0; i < 12; i++) {
        StageCatacombHallFig *orb = obj->data.ring.orbs[i];
        orb->rot.y = (s16)(orb->rot.y + (s16)sOrbRingEntries[i].angle_speed);
    }

    StageCatacombHall_Leaf_0018(obj);
    return 0;
}

s32 StageCatacombHall_Leaf_0018(void *node) {
    StageCatacombHallObj *obj = node;
    void *player_fig_raw = gGameState.state_field_2960;
    const StageCatacombHallFig *player_fig = player_fig_raw;
    s32 i;

    for (i = 0; i < 12; i++) {
        StageCatacombHallFig *orb = obj->data.ring.orbs[i];
        u16 angle = (u16)((0x1BFFF - (s32)orb->rot.y) & 0xFFFF);
        f32 radius = sOrbRingEntries[i].radius;

        orb->pos.x = (f32)(((f64)coss(angle) / 32768.0) * (f64)radius + (f64)player_fig->pos.x);
        orb->pos.z = (f32)(((f64)sins(angle) / 32768.0) * (f64)radius + (f64)player_fig->pos.z);
    }

    return 0;
}

void StageCatacombHall_Leaf_0019(void *node) {
    StageCatacombHallObj *obj = node;
    s32 i;

    for (i = 0; i < 12; i++) {
        CoreObj_Step_0117(obj->data.ring.orbs[i], 0);
    }

    obj->data.ring.saved_callback(obj);
}
