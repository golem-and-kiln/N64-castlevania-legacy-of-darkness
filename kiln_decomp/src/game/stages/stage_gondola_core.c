/* Gondola stage actors: moving gondola platforms, scrolling surfaces, and falling weight traps. */
#include "game_api.h"
#include "stages/stage_gondola_core.h"

#define GONDOLA_EVENT_BIT          0xB4
#define GONDOLA_PLAYER_RIDE_MASK   0x2800U
#define GONDOLA_LEAVE_DELAY_FRAMES 90.0
#define GONDOLA_MUTE_HEIGHT_Y      370.0
#define GONDOLA_SCROLL_STEP        0.711111128f
#define GONDOLA_PUSH_HORIZ_SPEED   (-0.888888888889)
#define GONDOLA_PUSH_VERT_SPEED    (-0.111111111111)
#define GONDOLA_TRAP_TOP_OFFSET    20.0f
#define GONDOLA_TRAP_BOT_OFFSET    (-12.0f)
#define GONDOLA_TRAP_FALL_MAX      3.29999995f
#define GONDOLA_TRAP_FALL_ACCEL    0.219999999f
#define GONDOLA_TRAP_RISE_MAX      0.600000024f
#define GONDOLA_TRAP_RISE_ACCEL    0.0100000007f
#define GONDOLA_TRAP_SHAKE_SCALE   0.0001

static const GondolaConfig sGondolaConfigs[6] = {
    { 0U, { 0U, 0U, 0U }, 0x060220E8U, 0xFFU, 0xFFU, { 0U, 0U }, 0x06031570U, 1U, 3U, { 0U, 0U } },
    { 0U, { 0U, 0U, 0U }, 0x060220E8U, 0xFFU, 0xFFU, { 0U, 0U }, 0x06032700U, 1U, 3U, { 0U, 0U } },
    { 0U, { 0U, 0U, 0U }, 0x060220E8U, 0xFFU, 0xFFU, { 0U, 0U }, 0x06033890U, 1U, 3U, { 0U, 0U } },
    { 0U, { 0U, 0U, 0U }, 0x060220E8U, 0xFFU, 0xFFU, { 0U, 0U }, 0x06034A20U, 1U, 3U, { 0U, 0U } },
    { 1U, { 0U, 0U, 0U }, 0x060220D8U, 0x00U, 0x00U, { 0U, 0U }, 0x06035BB0U, 2U, 1U, { 0U, 0U } },
    { 1U, { 0U, 0U, 0U }, 0x060220D8U, 0x01U, 0x02U, { 0U, 0U }, 0x06036D40U, 2U, 1U, { 0U, 0U } },
};

static const GondolaHitboxSpec sGondolaHitboxSpecs[3] = {
    { 0x4000U, 0x0000U, 0x0000U, 0U, -20.0f, -220.0f, -310.0f, 60.0f, 450.0f },
    { 0x0000U, 0x0000U, 0x0000U, 0U, 0.0f, -200.0f, 0.0f, 30.0f, 400.0f },
    { 0x4000U, 0x4000U, 0x0000U, 0U, -150.0f, 180.0f, 0.0f, 60.0f, 300.0f },
};

static GondolaScrollDesc sWaterScrollDesc = {
    0x06027E50U, 0x06027E80U, 0x06001800U, 0x06011DC0U,
    0.5f, 0.5f, 0.0f, 0.0f,
    0x00010606U, 0U,
};

static const GondolaTrapVariant sTrapVariants[4] = {
    { 0x06027EA0U, 0x0003U, 0U },
    { 0x06027EA0U, 0x001EU, 0U },
    { 0x06028040U, 0x0003U, 0U },
    { 0x06028040U, 0x001EU, 0U },
};

static void *StageGondola_AssetHandle(u32 asset_offset) {
    void *handle = NULL;

    memcpy(&handle, &asset_offset, sizeof(asset_offset));
    return handle;
}

static void *StageGondola_LoadHandle(const void *slot, size_t slot_size) {
    void *handle = NULL;
    size_t copy_size = slot_size < sizeof(handle) ? slot_size : sizeof(handle);

    memcpy(&handle, slot, copy_size);
    return handle;
}

static void StageGondola_SyncColors(GondolaFigure *figure) {
    memcpy(figure->color_a, &gGameState.state_field_2B0C, sizeof(figure->color_a));
    memcpy(figure->color_c, &gGameState.state_field_007C, sizeof(figure->color_c));
}

static u16 StageGondola_ComputeDamage(void) {
    if ((gWorkMem_0432 & 0x10U) != 0U) {
        return (u16)GfxVfx_Leaf_0060(10.0f);
    }
    if ((gWorkMem_0432 & 0x20U) != 0U) {
        return (u16)GfxVfx_Leaf_0060(15.0f);
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        return (u16)GfxVfx_Leaf_0060(20.0f);
    }
    return 0U;
}

static void StageGondola_DispatchMain(void *node, u8 step) {
    switch (step) {
        case 0U:
            StageGondola_Leaf_0002(node);
            break;
        case 1U:
            StageGondola_Math_0003(node);
            break;
        case 2U:
            StageGondola_Math_0004(node);
            break;
        case 3U:
            StageGondola_Math_0005(node);
            break;
        case 4U:
            StageGondola_Math_0006(node);
            break;
        case 5U:
            StageGondola_Step_0007(node);
            break;
        default:
            break;
    }
}

void *StageGondola_Leaf_0001(void *node) {
    GondolaPlatformActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    GondolaStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->timer++;
    StageGondola_DispatchMain(node, slot->step);
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void *StageGondola_Leaf_0002(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaWorkBlock *work = CoreObj_Step_0067(node, 0, 0x68, 0);
    GondolaStateSlot *slot;

    if (work == NULL) {
        actor->destroy_cb(node);
        return NULL;
    }

    work->config = &sGondolaConfigs[spawn->variant];
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    slot = &actor->state_stack[actor->state_depth];
    slot->timer++;
    StageGondola_DispatchMain(node, slot->step);
    return NULL;
}

void StageGondola_Math_0003(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = CoreObj_Math_0131(0x801, gWorkMem_0319[0]);
    const GondolaConfig *config;
    u32 asset_addr;
    void *asset_handle;
    void *path_data;
    u8 mode;

    actor->figure = figure;
    if (figure == NULL) {
        return;
    }

    figure->segment_base = (s32)gWorkMem_0473;
    config = work->config;
    if (config->sub_mesh_a != 0xFFU) {
        u32 masked = config->model_asset | 0x40000000U;
        u32 *resolved;

        figure->asset_offset = masked;
        figure->mesh_index_a = (s16)config->sub_mesh_a;
        figure->mesh_index_b = (s16)config->sub_mesh_b;
        resolved = WorldGen_Leaf_0139(StageGondola_AssetHandle(masked), figure->segment_base);
        asset_addr = *resolved;
    } else {
        asset_addr = config->model_asset;
        figure->asset_offset = asset_addr;
    }

    figure->render_flags |= 0x800U;
    figure->render_flags |= 0x100U;
    asset_handle = StageGondola_AssetHandle(asset_addr);
    figure->col_data = WorldGen_Step_0104(asset_handle, figure->segment_base, 1);
    StageGondola_SyncColors(figure);
    WorldGen_Leaf_0036(node, figure);

    actor->flags |= 0x1000U;
    actor->col_handle = WorldGen_Step_0103(asset_handle, figure->segment_base);
    WorldGen_Step_0123(node);
    actor->flags |= 0x800U;
    actor->collision_cb = StageGondola_Step_0010;

    mode = work->config->mode;
    if (mode == 0U) {
        figure->rot.y = (s16)(figure->rot.y + 0x8000);
        mode = work->config->mode;
    }
    if ((mode == 0U) && (StageGondola_Leaf_0008(node, figure) == 0)) {
        if (actor->figure != NULL) {
            CoreObj_Step_0117(actor->figure, 0U);
            actor->figure = NULL;
        }
        return;
    }

    work->prev_destroy = actor->destroy_cb;
    actor->destroy_cb = StageGondola_Step_0011;
    path_data = WorldGen_Leaf_0139(StageGondola_AssetHandle(work->config->path_asset), (s32)gWorkMem_0473);
    StageGondola_Step_0027(&work->path, 2, 0U);
    StageGondola_Leaf_0030(&work->path, path_data, (f32)work->config->speed * 1.0f);
    StageGondola_Math_0009(node);
    figure->rot.y = spawn->initial_yaw;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void *StageGondola_Math_0004(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    GondolaFigure *figure = actor->figure;
    GondolaStateSlot *slot;
    s16 depth;
    u32 *player_flags;
    GondolaPlayerMover *player_mover;
    u32 pause_flags = 0U;
    u8 prev_contact;
    u8 prev_player_on;

    memcpy(&pause_flags, gWorkMem_0447, sizeof(pause_flags));
    if ((pause_flags & 0x40U) != 0U) {
        return NULL;
    }

    if (WorldGen_Leaf_0011(&figure->pos) != 0) {
        figure->type_flags |= 0x8000U;
    } else {
        figure->type_flags &= 0x7FFFU;
    }

    StageGondola_SyncColors(figure);
    WorldGen_Leaf_0160(figure, &work->saved_pos);

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    slot = &actor->state_stack[depth];
    slot->timer++;
    switch (slot->step) {
        case 0U:
            StageGondola_Math_0005(node);
            break;
        case 1U:
            StageGondola_Math_0006(node);
            break;
        case 2U:
            StageGondola_Step_0007(node);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);

    player_flags = StageGondola_LoadHandle(&gWorkMem_0461, sizeof(gWorkMem_0461));
    if ((work->player_on_curr == 1U) && ((work->prev_player_flags & GONDOLA_PLAYER_RIDE_MASK) == 0U) &&
        ((*player_flags & GONDOLA_PLAYER_RIDE_MASK) != 0U)) {
        player_mover = StageGondola_LoadHandle(&gWorkMem_0462, sizeof(gWorkMem_0462));
        player_mover->pos_x += figure->pos.x - work->saved_pos.x;
        player_mover->pos_z += figure->pos.z - work->saved_pos.z;
    }

    if ((work->player_on_prev == 0U) && (work->player_on_curr == 1U)) {
        Bitset_SetBit(&gWorkMem_0431, GONDOLA_EVENT_BIT);
        work->event_active = 1U;
        work->leave_timer = 0U;
    } else if ((work->event_active == 1U) && (CoreObj_Leaf_0106(&gWorkMem_0431, GONDOLA_EVENT_BIT) != 0) &&
               (work->player_on_curr == 0U)) {
        work->leave_timer++;
        if (GONDOLA_LEAVE_DELAY_FRAMES <= (f64)work->leave_timer) {
            Bitset_ClearBit(&gWorkMem_0431, GONDOLA_EVENT_BIT);
            work->event_active = 0U;
            work->leave_timer = 0U;
        }
    } else {
        work->leave_timer = 0U;
    }

    prev_contact = work->contact_curr;
    prev_player_on = work->player_on_curr;
    work->contact_curr = 0U;
    work->player_on_curr = 0U;
    work->contact_prev = prev_contact;
    work->player_on_prev = prev_player_on;
    work->prev_player_flags = (u16)(*player_flags);
    return NULL;
}

void StageGondola_Math_0005(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    GondolaFigure *figure = actor->figure;
    void *path_data;
    u16 sfx_id;

    if (WorldGen_Leaf_0134(1) != 0) {
        work->trigger_state = work->config->trigger_flag;
        path_data = WorldGen_Leaf_0139(StageGondola_AssetHandle(work->config->path_asset), (s32)gWorkMem_0473);
        StageGondola_Step_0027(&work->path, 2, 0U);
        StageGondola_Leaf_0030(&work->path, path_data, (f32)work->config->speed * 1.0f);
        Archive_Step_0184(0x152);
        sfx_id = (work->config->mode == 1U) ? 0x292U : 0x293U;
        work->sound_handle = Archive_Step_0209(sfx_id, &figure->pos);
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Math_0214(work->sound_handle, 30.0f, 200.0f);
            Archive_Math_0215(work->sound_handle, 10.0f, 0.0f);
            Archive_Step_0213(work->sound_handle, 1);
        }
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    if ((work->config->mode == 1U) && (work->contact_curr == 1U)) {
        WorldGen_Leaf_0133(1);
    }
}

void StageGondola_Math_0006(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    GondolaFigure *figure = actor->figure;
    GondolaFigure *player_figure;

    if (StageGondola_Math_0009(node) != 0) {
        void *path_data = WorldGen_Leaf_0139(StageGondola_AssetHandle(work->config->path_asset), (s32)gWorkMem_0473);

        StageGondola_Step_0027(&work->path, 2, 0U);
        StageGondola_Leaf_0030(&work->path, path_data, (f32)work->config->speed * 1.0f);
    }

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &figure->pos);
        player_figure = StageGondola_LoadHandle(&gWorkMem_0460, sizeof(gWorkMem_0460));
        if (GONDOLA_MUTE_HEIGHT_Y <= (f64)player_figure->pos.y) {
            Archive_Math_0215(work->sound_handle, 0.0f, 0.0f);
        } else {
            Archive_Math_0215(work->sound_handle, 10.0f, 0.0f);
        }
    }
}

void StageGondola_Step_0007(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;

    if (work->config->mode == 1U) {
        if (work->contact_curr == 0U) {
            WorldGen_Leaf_0135(1);
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
        }
    } else if (WorldGen_Leaf_0134(1) == 0) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

s32 StageGondola_Leaf_0008(void *node, void *figure) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    u16 damage = StageGondola_ComputeDamage();
    GondolaHitboxGroup *group = GfxVfx_Step_0008(figure);
    s32 index;

    if (group == NULL) {
        return 0;
    }

    work->hitbox_group = group;
    group->damage = damage;
    group->flags = (u16)((((group->flags & 0xF9FFU) | 0x200U) & 0xFFFCU) | 3U);

    for (index = 0; index < 3; index++) {
        GondolaHitboxBox *box = GfxVfx_Step_0010(figure, 1);
        const GondolaHitboxSpec *spec = &sGondolaHitboxSpecs[index];

        if (box == NULL) {
            if (work->hitbox_group != NULL) {
                Flags_SetHighBit16(work->hitbox_group);
                work->hitbox_group = NULL;
            }
            return 0;
        }

        GfxVfx_Leaf_0014(group, box, 9);
        box->flags = 0x4002U;
        box->rot_x = spec->rot_x;
        box->rot_y = spec->rot_y;
        box->rot_z = spec->rot_z;
        box->offset_x = spec->offset_x;
        box->offset_y = spec->offset_y;
        box->offset_z = spec->offset_z;
        box->half_width = spec->half_width;
        box->half_height = spec->half_height;
    }

    return 1;
}

s32 StageGondola_Math_0009(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaFigure *figure = actor->figure;
    GondolaWorkBlock *work = actor->work;
    f32 delta_x;
    f32 delta_z;

    work->prev_pos.x = figure->pos.x;
    work->prev_pos.z = figure->pos.z;
    StageGondola_Math_0039(figure, &work->path);
    StageGondola_Step_0035(&work->path);

    figure->pos.x = (f32)((f64)figure->pos.x * 10.0);
    figure->pos.y = (f32)((f64)figure->pos.y * 10.0);
    figure->pos.z = (f32)((f64)figure->pos.z * 10.0);

    delta_x = figure->pos.x - work->prev_pos.x;
    delta_z = figure->pos.z - work->prev_pos.z;
    if ((delta_x != 0.0f) || (delta_z != 0.0f)) {
        s16 heading = CoreObj_Math_0111(delta_z, delta_x);
        s16 target_yaw = (s16)(-heading);
        s16 yaw_diff;

        if (work->config->mode == 0U) {
            target_yaw = (s16)(-heading + 0x8000);
        }
        yaw_diff = (s16)(target_yaw - figure->rot.y);
        figure->rot.y = (s16)((f64)figure->rot.y + ((f64)yaw_diff / 12.0));
    }

    return (s32)(work->path.flags & 0xA0U);
}

s32 StageGondola_Step_0010(void *node, void *rider) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;
    GondolaFigure *figure = actor->figure;
    void *player_target = &gWorkMem_0115;

    work->contact_curr = 1U;
    if (rider == player_target) {
        work->player_on_curr = 1U;
    }
    WorldGen_Math_0158(figure, rider, &work->saved_pos);
    return 0;
}

s32 StageGondola_Step_0011(void *node) {
    GondolaPlatformActor *actor = node;
    GondolaWorkBlock *work = actor->work;

    if (work->hitbox_group != NULL) {
        Flags_SetHighBit16(work->hitbox_group);
        work->hitbox_group = NULL;
    }
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }
    WorldGen_Leaf_0125(node);
    return work->prev_destroy(node);
}

void *StageGondola_Leaf_0012(void *node) {
    GondolaScrollActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    GondolaStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->timer++;
    switch (slot->step) {
        case 0U:
            StageGondola_Math_0013(node);
            break;
        case 1U:
            StageGondola_Math_0014(node);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageGondola_Math_0013(void *node) {
    GondolaScrollActor *actor = node;
    GondolaFigure *figure = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *model_handle;
    GondolaScrollState *scroll_state;

    actor->figure = figure;
    if (figure == NULL) {
        return;
    }

    figure->segment_base = (s32)gWorkMem_0473;
    figure->render_flags |= 0x800U;
    figure->render_flags |= 0x100U;
    figure->render_flags |= 0x400U;
    figure->asset_offset = sWaterScrollDesc.model_asset;
    model_handle = StageGondola_AssetHandle(sWaterScrollDesc.model_asset);
    figure->col_data = WorldGen_Step_0104(model_handle, (s32)gWorkMem_0473, 1);
    StageGondola_SyncColors(figure);
    figure->alpha = 0x80U;
    WorldGen_Leaf_0036(node, figure);

    scroll_state = WorldGen_Step_0128(node, &sWaterScrollDesc, 3);
    if (scroll_state == NULL) {
        if (actor->figure != NULL) {
            CoreObj_Step_0117(actor->figure, 0U);
            actor->figure = NULL;
        }
        return;
    }

    actor->scroll_state = scroll_state;
    scroll_state->color_b = 0x99U;
    scroll_state->color_g = 0x99U;
    scroll_state->color_r = 0x99U;
    scroll_state->alpha_min = 0x80;
    scroll_state->alpha_max = 0xFF;

    figure->dlist_override = WorldGen_Math_0127(scroll_state);
    actor->flags |= 0x1000U;
    actor->col_handle = WorldGen_Step_0103(StageGondola_AssetHandle(figure->asset_offset), figure->segment_base);
    WorldGen_Step_0123(node);

    actor->prev_destroy = actor->destroy_cb;
    actor->destroy_cb = StageGondola_Step_0016;
    actor->flags |= 0x800U;
    actor->collision_cb = StageGondola_Math_0015;
    actor->scroll_speed = GONDOLA_SCROLL_STEP;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageGondola_Math_0014(void *node) {
    GondolaScrollActor *actor = node;
    GondolaFigure *figure = actor->figure;
    GondolaScrollState *scroll_state = actor->scroll_state;

    if (WorldGen_Step_0034(node, &actor->spawn_info->pos) != 0) {
        actor->destroy_cb(node);
        return;
    }

    StageGondola_SyncColors(figure);
    scroll_state->scroll_u -= actor->scroll_speed;
    scroll_state->scroll_v -= actor->scroll_speed;
    if ((f64)scroll_state->scroll_u < 0.0) {
        scroll_state->scroll_u += 64.0f;
    }
    if ((f64)scroll_state->scroll_v < 0.0) {
        scroll_state->scroll_v += 64.0f;
    }
    figure->dlist_override = WorldGen_Math_0127(scroll_state);
}

s32 StageGondola_Math_0015(void *node, void *target) {
    GondolaScrollActor *actor = node;
    GondolaFigure *figure = actor->figure;
    GondolaFigure *target_figure = target;
    f32 sin_val = (f32)sins((u16)figure->rot.y);
    f32 cos_val;

    target_figure->pos.x = (f32)((f64)target_figure->pos.x + (((f64)sin_val * GONDOLA_PUSH_HORIZ_SPEED) / 32768.0));
    target_figure->pos.y = (f32)((f64)target_figure->pos.y + GONDOLA_PUSH_VERT_SPEED);
    cos_val = (f32)coss((u16)figure->rot.y);
    target_figure->pos.z = (f32)((f64)target_figure->pos.z + (((f64)cos_val * GONDOLA_PUSH_HORIZ_SPEED) / 32768.0));
    return 0;
}

s32 StageGondola_Step_0016(void *node) {
    GondolaScrollActor *actor = node;

    WorldGen_Leaf_0125(node);
    return actor->prev_destroy(node);
}

void *StageGondola_Leaf_0017(void *node) {
    GondolaTrapActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    GondolaStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->timer++;
    switch (slot->step) {
        case 0U:
            StageGondola_Math_0018(node);
            break;
        case 1U:
            StageGondola_Step_0020(node);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageGondola_Math_0018(void *node) {
    GondolaTrapActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u32 model_addr;
    void *model_handle;

    actor->figure = figure;
    if (figure == NULL) {
        return;
    }

    figure->segment_base = (s32)gWorkMem_0473;
    figure->render_flags |= 0x800U;
    figure->render_flags |= 0x100U;
    model_addr = sTrapVariants[spawn->variant].model_asset;
    figure->asset_offset = model_addr;
    model_handle = StageGondola_AssetHandle(model_addr);
    figure->col_data = WorldGen_Step_0104(model_handle, (s32)gWorkMem_0473, 1);
    StageGondola_SyncColors(figure);
    WorldGen_Leaf_0036(node, figure);

    actor->flags |= 0x1000U;
    actor->col_handle = WorldGen_Step_0103(StageGondola_AssetHandle(figure->asset_offset), figure->segment_base);
    WorldGen_Step_0123(node);

    actor->fall_speed = 0.0f;
    actor->y_offset = GONDOLA_TRAP_TOP_OFFSET;
    actor->base_y = figure->pos.y;
    figure->pos.y = spawn->pos.y + GONDOLA_TRAP_TOP_OFFSET;

    if (StageGondola_Leaf_0019(node, figure) == 0) {
        if (actor->figure != NULL) {
            CoreObj_Step_0117(actor->figure, 0U);
            actor->figure = NULL;
        }
        return;
    }

    actor->prev_destroy = actor->destroy_cb;
    actor->destroy_cb = StageGondola_Step_0026;
    actor->hitbox->status_flags &= 0xFEFFU;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

s32 StageGondola_Leaf_0019(void *node, void *figure) {
    GondolaTrapActor *actor = node;
    u16 damage = StageGondola_ComputeDamage();
    GondolaTrapHitbox *hitbox = GfxVfx_Step_0012(figure, 1, 0x500);

    if (hitbox == NULL) {
        return 0;
    }

    actor->hitbox = hitbox;
    hitbox->flags = (u16)((hitbox->flags & 0xF9FFU) | 0x400U);
    hitbox->mode = 1U;
    hitbox->damage = damage;
    hitbox->rot_x = 0;
    hitbox->rot_y = 0;
    hitbox->rot_z = 0x4000;
    hitbox->param_a = 500.0f;
    hitbox->param_b = -5.0f;
    hitbox->param_c = 0.0f;
    hitbox->param_d = 25.0f;
    hitbox->param_e = 1000.0f;
    return 1;
}

void *StageGondola_Step_0020(void *node) {
    GondolaTrapActor *actor = node;
    GondolaFigure *figure = actor->figure;
    s16 depth;
    GondolaStateSlot *slot;

    if (WorldGen_Step_0034(node, &actor->spawn_info->pos) != 0) {
        actor->destroy_cb(node);
        return NULL;
    }

    StageGondola_SyncColors(figure);
    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    slot = &actor->state_stack[depth];
    slot->timer++;
    switch (slot->step) {
        case 0U:
            StageGondola_Leaf_0021(node);
            break;
        case 1U:
            StageGondola_Leaf_0022(node);
            break;
        case 2U:
            StageGondola_Leaf_0023(node);
            break;
        case 3U:
            StageGondola_Leaf_0024(node);
            break;
        case 4U:
            StageGondola_Leaf_0025(node);
            break;
        default:
            break;
    }
    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageGondola_Leaf_0021(void *node) {
    GondolaTrapActor *actor = node;
    GondolaFigure *figure = actor->figure;
    GondolaFigure *player_figure = StageGondola_LoadHandle(&gWorkMem_0460, sizeof(gWorkMem_0460));
    f32 dist_x = figure->pos.x - player_figure->pos.x;
    f32 dist_y = figure->pos.y - player_figure->pos.y;
    f32 dist_z = figure->pos.z - player_figure->pos.z;

    if (dist_x < 0.0f) {
        dist_x = -dist_x;
    }
    if (dist_y < 0.0f) {
        dist_y = -dist_y;
    }
    if (dist_z < 0.0f) {
        dist_z = -dist_z;
    }

    if ((dist_x <= 50.0f) && (dist_y <= 50.0f) && (dist_z <= 30.0f)) {
        actor->timer = (s32)sTrapVariants[actor->spawn_info->variant].wait_frames;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageGondola_Leaf_0022(void *node) {
    GondolaTrapActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = actor->figure;

    actor->timer--;
    if (actor->timer == 0) {
        actor->hitbox->status_flags |= 0x100U;
        actor->y_offset = GONDOLA_TRAP_TOP_OFFSET;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    } else {
        u32 jitter = (u32)CoreObj_Leaf_0102(10000);

        actor->y_offset = (f32)(((f64)(f32)jitter * GONDOLA_TRAP_SHAKE_SCALE) + 20.0);
    }

    figure->pos.y = spawn->pos.y + actor->y_offset;
}

s32 StageGondola_Leaf_0023(void *node) {
    GondolaTrapActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = actor->figure;

    if (actor->fall_speed < GONDOLA_TRAP_FALL_MAX) {
        actor->fall_speed += GONDOLA_TRAP_FALL_ACCEL;
    }
    actor->y_offset -= actor->fall_speed;

    if (actor->y_offset < GONDOLA_TRAP_BOT_OFFSET) {
        actor->hitbox->status_flags &= 0xFEFFU;
        if (gWorkMem_0494 == 0U) {
            Archive_Math_0176(0x27D, &figure->pos);
        }
        actor->timer = 0x3C;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }

    figure->pos.y = spawn->pos.y + actor->y_offset;
    return 0;
}

void StageGondola_Leaf_0024(void *node) {
    GondolaTrapActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = actor->figure;

    figure->pos.y = spawn->pos.y + GONDOLA_TRAP_BOT_OFFSET;
    actor->timer--;
    if (actor->timer == 0) {
        actor->y_offset = GONDOLA_TRAP_BOT_OFFSET;
        actor->fall_speed = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

s32 StageGondola_Leaf_0025(void *node) {
    GondolaTrapActor *actor = node;
    GondolaSpawnInfo *spawn = actor->spawn_info;
    GondolaFigure *figure = actor->figure;

    if (actor->fall_speed < GONDOLA_TRAP_RISE_MAX) {
        actor->fall_speed += GONDOLA_TRAP_RISE_ACCEL;
    }
    actor->y_offset += actor->fall_speed;

    if (actor->y_offset > GONDOLA_TRAP_TOP_OFFSET) {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }

    figure->pos.y = spawn->pos.y + actor->y_offset;
    return 0;
}

s32 StageGondola_Step_0026(void *node) {
    GondolaTrapActor *actor = node;

    if (actor->hitbox != NULL) {
        Flags_SetHighBit16(actor->hitbox);
        actor->hitbox = NULL;
    }
    WorldGen_Leaf_0125(node);
    return actor->prev_destroy(node);
}
