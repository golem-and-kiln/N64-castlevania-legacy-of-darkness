/* Lava blade and falling lava drop stage hazard actors and VFX helpers. */

#include "game_api.h"
#include "stages/stage_lava_blade_core.h"

#define LAVA_BLADE_SEG06_DRAWLIST_A 0x06016B80U
#define LAVA_BLADE_SEG06_DRAWLIST_B 0x06016D40U

static const StageLavaBladeConfig sLavaBladeConfigs[4] = {
    { LAVA_BLADE_SEG06_DRAWLIST_A, 0x0000U, 2170, 0, -150, 0U,  200U },
    { LAVA_BLADE_SEG06_DRAWLIST_A, 0x0000U, 2510, 0, -150, 0U,  200U },
    { LAVA_BLADE_SEG06_DRAWLIST_B, 0x0001U, 1935, 0,  527, 20U, 140U },
    { LAVA_BLADE_SEG06_DRAWLIST_B, 0x0001U, 1935, 0,   87, 0U,  200U },
};

static const StageLavaOffsetXZ sLavaSplashOffsets[4] = {
    {  16.0f,  16.0f },
    {  16.0f, -16.0f },
    { -16.0f,  16.0f },
    { -16.0f, -16.0f },
};

static const u8 sLavaDropFrameLimits[4] = {
    24U, 12U, 6U, 0U,
};

static void StageLavaBlade_DispatchMain(StageLavaBladeActor *actor, u8 state) {
    switch (state) {
        case 0U:
            StageLavaBlade_Math_0002(actor);
            break;
        case 1U:
            StageLavaBlade_Step_0003(actor);
            break;
        case 2U:
            StageLavaBlade_Leaf_0011(actor);
            break;
        default:
            break;
    }
}

static void StageLavaBlade_DispatchPhase(StageLavaBladeActor *actor, u8 state) {
    switch (state) {
        case 0U:
            StageLavaBlade_Leaf_0004(actor);
            break;
        case 1U:
            StageLavaBlade_Leaf_0005(actor);
            break;
        case 2U:
            StageLavaBlade_Leaf_0008(actor);
            break;
        case 3U:
            StageLavaBlade_Leaf_0009(actor);
            break;
        case 4U:
            StageLavaBlade_Leaf_0010(actor);
            break;
        default:
            break;
    }
}

static void StageLavaBlade_DispatchAltPhase(StageLavaBladeActor *actor, u8 state) {
    switch (state) {
        case 0U:
            StageLavaBlade_Leaf_0004(actor);
            break;
        case 1U:
            StageLavaBlade_Math_0006(actor);
            break;
        case 2U:
            StageLavaBlade_Leaf_0007(actor);
            break;
        case 3U:
            StageLavaBlade_Leaf_0008(actor);
            break;
        case 4U:
            StageLavaBlade_Leaf_0009(actor);
            break;
        case 5U:
            StageLavaBlade_Leaf_0010(actor);
            break;
        default:
            break;
    }
}

static void StageLavaBlade_DispatchDropMain(StageLavaDropActor *drop, u8 state) {
    switch (state) {
        case 0U:
            StageLavaBlade_Step_0020(drop);
            break;
        case 1U:
            StageLavaBlade_Step_0021(drop);
            break;
        default:
            break;
    }
}

static void StageLavaBlade_DispatchDropPhase(StageLavaDropActor *drop, u8 state) {
    switch (state) {
        case 0U:
            StageLavaBlade_Leaf_0022(drop);
            break;
        case 1U:
            StageLavaBlade_Leaf_0023(drop);
            break;
        case 2U:
            StageLavaBlade_Math_0024(drop);
            break;
        case 3U:
            StageLavaBlade_Math_0025(drop);
            break;
        case 4U:
            StageLavaBlade_Step_0026(drop);
            break;
        default:
            break;
    }
}

static StageLavaFigure *StageLavaBlade_GetPlayerFigure(void) {
    StageLavaFigure *player_fig = NULL;
    size_t copy_size = sizeof(gWorkMem_0460) < sizeof(player_fig) ? sizeof(gWorkMem_0460) : sizeof(player_fig);

    memcpy(&player_fig, &gWorkMem_0460, copy_size);
    return player_fig;
}

static void StageLavaBlade_SyncFigureState(StageLavaFigure *fig) {
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
}

void * StageLavaBlade_Leaf_0001(void *node) {
    StageLavaBladeActor *actor = node;
    s16 next_depth = (s16)(actor->state_depth + 1);
    StageLavaStateSlot *slot = &actor->state_slots[next_depth];

    actor->state_depth = next_depth;
    slot->timer++;
    StageLavaBlade_DispatchMain(actor, slot->state);
    actor->state_depth--;
    return NULL;
}

void * StageLavaBlade_Math_0002(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaSpawnParams *params = actor->params;
    StageLavaFigure *fig;
    const StageLavaBladeConfig *cfg;
    StageLavaStateSlot *slot;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = fig;
    if (fig == NULL) {
        actor->callback(actor);
        return NULL;
    }

    cfg = &sLavaBladeConfigs[params->variant_id];
    actor->cfg = cfg;
    fig->flags |= 0x20U;
    fig->flags |= 0x40U;
    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->seg06_base = gGameState.state_field_2B14;
    fig->draw_list = NULL;
    memcpy(&fig->draw_list, &cfg->draw_list_offset, sizeof(cfg->draw_list_offset));
    StageLavaBlade_SyncFigureState(fig);
    WorldGen_Leaf_0036(actor, fig);

    actor->speed_decay = 0.0f;
    actor->blade_flags = cfg->initial_flags;
    actor->saved_callback = actor->callback;
    actor->callback = StageLavaBlade_Leaf_0012;
    if (StageLavaBlade_Leaf_0013(actor) == 0) {
        actor->callback(actor);
        return NULL;
    }

    actor->blade_flags |= 0x1000U;
    if (actor->params != NULL) {
        WorldGen_Leaf_0039(actor);
    }

    CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 1);
    slot = &actor->state_slots[actor->state_depth];
    slot->timer++;
    StageLavaBlade_DispatchMain(actor, slot->state);
    return NULL;
}

void * StageLavaBlade_Step_0003(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaFigure *fig = actor->figure;
    StageLavaStateSlot *slot;
    s16 next_depth;

    if (WorldGen_Step_0034(actor, &fig->pos) != 0) {
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 2);
        slot = &actor->state_slots[actor->state_depth];
        slot->timer++;
        StageLavaBlade_DispatchMain(actor, slot->state);
        return NULL;
    }

    next_depth = (s16)(actor->state_depth + 1);
    actor->state_depth = next_depth;
    slot = &actor->state_slots[next_depth];
    slot->timer++;
    if (actor->blade_flags & 1U) {
        StageLavaBlade_DispatchAltPhase(actor, slot->state);
    } else {
        StageLavaBlade_DispatchPhase(actor, slot->state);
    }
    actor->state_depth--;

    StageLavaBlade_SyncFigureState(fig);
    StageLavaBlade_Leaf_0014(actor);

    if (actor->blade_flags & 0x10U) {
        if (StageLavaBlade_Leaf_0016(actor) != 0) {
            actor->blade_flags &= 0xFFEFU;
        } else {
            actor->blade_flags |= 0x20U;
            actor->blade_flags &= 0xFFEFU;
            actor->blade_flags |= 0x40U;
        }
    } else if (actor->blade_flags & 0x20U) {
        if (StageLavaBlade_Leaf_0017(actor, &fig->pos) == 0) {
            actor->blade_flags &= 0xFFDFU;
            Archive_Math_0176(0x1A7U, &fig->pos);
            Archive_Math_0176(0x2CBU, &fig->pos);
            Archive_Math_0176(0x366U, &fig->pos);
        }
    }
    return NULL;
}

void StageLavaBlade_Leaf_0004(void *node) {
    StageLavaBladeActor *actor = node;
    const StageLavaBladeConfig *cfg = actor->cfg;
    u16 count = (u16)(actor->frame_counter + 1U);

    actor->frame_counter = count;
    if (count >= cfg->wait_frames) {
        Vec3f target_pos;
        Vec3f player_pos;
        StageLavaFigure *player_fig = StageLavaBlade_GetPlayerFigure();
        f32 dist;
        f32 threshold;

        actor->frame_counter = 0U;
        target_pos.x = (f32)cfg->target_x;
        target_pos.y = 0.0f;
        target_pos.z = (f32)cfg->target_z;
        player_pos.x = player_fig->pos.x;
        player_pos.y = 0.0f;
        player_pos.z = player_fig->pos.z;

        dist = WorldGen_Math_0148(&target_pos, &player_pos);
        threshold = (f32)cfg->trigger_radius;
        if (!(threshold < dist)) {
            actor->frame_counter = 0U;
            actor->blade_flags &= 0xEFFFU;
            CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
        }
    }
}

void StageLavaBlade_Leaf_0005(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaFigure *fig = actor->figure;

    fig->pos.y -= (f32)actor->frame_counter * 0.326666653f;
    if (!(actor->blade_flags & 0x40U) && ((f64)fig->pos.y <= 30.0)) {
        actor->blade_flags |= 0x10U;
    }
    if (actor->frame_counter == 1U) {
        Archive_Math_0176(0x27DU, &fig->pos);
        Archive_Math_0176(0x36AU, &fig->pos);
    }
    actor->frame_counter++;
    if (!((f64)fig->pos.y > 0.0)) {
        actor->frame_counter = 0U;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageLavaBlade_Math_0006(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaSpawnParams *params = actor->params;
    StageLavaFigure *fig = actor->figure;
    f32 speed;

    actor->speed_decay += 0.200000003f;
    speed = 6.0f - actor->speed_decay;
    fig->pos.x += speed * ((f32)sins(params->angle) / 32768.0f);
    fig->pos.z += speed * ((f32)coss(params->angle) / 32768.0f);
    actor->frame_counter++;
    if (actor->frame_counter >= 6U) {
        StageLavaBlade_Leaf_0018(actor);
        Archive_Math_0176(0x27DU, &fig->pos);
        Archive_Math_0176(0x36AU, &fig->pos);
        actor->frame_counter = 0U;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageLavaBlade_Leaf_0007(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaSpawnParams *params = actor->params;
    StageLavaFigure *fig = actor->figure;
    f32 accel;
    f32 speed;

    fig->pos.y -= (f32)actor->frame_counter * 0.326666653f;
    accel = (fig->pos.y > 30.0f) ? 0.0400000028f : 0.200000003f;
    actor->speed_decay += accel;
    speed = 6.0f - actor->speed_decay;
    fig->pos.x += speed * ((f32)sins(params->angle) / 32768.0f);
    fig->pos.z += speed * ((f32)coss(params->angle) / 32768.0f);

    if (!(actor->blade_flags & 0x40U) && ((f64)fig->pos.y <= 30.0)) {
        actor->blade_flags |= 0x10U;
    }
    actor->frame_counter++;
    if (!((f64)fig->pos.y > 0.0)) {
        actor->frame_counter = 0U;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageLavaBlade_Leaf_0008(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaSpawnParams *params = actor->params;
    StageLavaFigure *fig = actor->figure;

    if (actor->blade_flags & 1U) {
        f32 speed;

        actor->speed_decay += 1.20000005f;
        speed = 6.0f - actor->speed_decay;
        if (speed > 0.0f) {
            fig->pos.x += speed * ((f32)sins(params->angle) / 32768.0f);
            fig->pos.z += speed * ((f32)coss(params->angle) / 32768.0f);
        }
    }
    fig->pos.y -= 0.5f;
    actor->frame_counter++;
    if (actor->frame_counter >= 0x18U) {
        actor->frame_counter = 0U;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageLavaBlade_Leaf_0009(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaFigure *fig = actor->figure;

    fig->pos.y -= 0.5f;
    if (!((f64)fig->pos.y > -40.0)) {
        actor->frame_counter = 0U;
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageLavaBlade_Leaf_0010(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaFigure *fig = actor->figure;

    actor->frame_counter++;
    if (fig->owner_link == NULL) {
        Archive_Leaf_0097(&fig->pos, &actor->params->spawn_pos);
        actor->frame_counter = 0U;
        actor->speed_decay = 0.0f;
        actor->blade_flags = actor->cfg->initial_flags;
        actor->blade_flags |= 0x1000U;
        actor->blade_flags &= 0xFFBFU;
        CoreObj_Leaf_0044(&actor->state_slots[0], &actor->state_depth, 0);
    }
}

s32 StageLavaBlade_Leaf_0011(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaLightBlock *light = actor->light_block;

    if (actor->next_sibling == NULL) {
        actor->callback(actor);
        return 0;
    }
    if (light != NULL) {
        light->done_flag = 1;
        actor->light_block = NULL;
    }
    return 0;
}

void StageLavaBlade_Leaf_0012(void *node) {
    StageLavaBladeActor *actor = node;

    if (actor->vfx != NULL) {
        Flags_SetHighBit16(actor->vfx);
    }
    actor->saved_callback(actor);
}

s32 StageLavaBlade_Leaf_0013(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaVfx *vfx = GfxVfx_Step_0012(actor->figure, 0, 0);

    if (vfx == NULL) {
        return 0;
    }
    actor->vfx = vfx;
    vfx->render_flags &= 0xFFFCU;
    vfx->render_flags |= 3U;
    vfx->render_flags &= 0xF9FFU;
    vfx->render_flags |= 0x400U;
    vfx->kind = 2U;
    vfx->param = 0x1B58U;
    vfx->rot_x = 0;
    vfx->rot_y = 0;
    vfx->rot_z = 0;
    vfx->pos_x = 0.0f;
    vfx->pos_y = 0.0f;
    vfx->pos_z = 0.0f;
    vfx->size = 222.0f;
    vfx->scale = 1.0f;
    return 1;
}

s32 StageLavaBlade_Leaf_0014(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaVfx *vfx = actor->vfx;

    vfx->flags |= 0x900;
    return 0;
}

void StageLavaBlade_Leaf_0015(void) {
}

s32 StageLavaBlade_Leaf_0016(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaLightBlock *light = CoreObj_Step_0054(actor, 0x2180);

    actor->light_block = light;
    if (light == NULL) {
        return 1;
    }
    return 0;
}

s32 StageLavaBlade_Leaf_0017(void *node, void *pos_ptr) {
    StageLavaBladeActor *actor = node;
    StageLavaLightBlock *light = actor->light_block;
    const Vec3f *pos = pos_ptr;

    if (light == NULL) {
        return 1;
    }
    light->pos_x = pos->x;
    light->pos_y = 0.125f;
    light->pos_z = pos->z;
    light->range = 2000.0f;
    return 0;
}

void StageLavaBlade_Leaf_0018(void *node) {
    StageLavaBladeActor *actor = node;
    StageLavaFigure *fig = actor->figure;
    u32 rgba_packed = 0xA0A0A0FFU;
    s32 color_word = 0;
    s32 i;

    memcpy(&color_word, &rgba_packed, sizeof(color_word));
    for (i = 0; i < 8; i++) {
        u16 angle = (u16)(CoreObj_Leaf_0102(0x8000) * 2);
        Vec3f pos;
        void *sprite;

        pos.x = fig->pos.x;
        pos.y = (f32)(((f64)((f32)coss(angle) / 32768.0f) * 30.0) + (f64)fig->pos.y);
        pos.z = (f32)(((f64)((f32)sins(angle) / 32768.0f) * 30.0) + (f64)fig->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f scale = { 4.0f, 4.0f, 4.0f };

            UiSprite_Math_0138(sprite, &scale, 0x2000U);
            UiSprite_Step_0144(sprite, color_word, 0x800U);
            UiSprite_Step_0147(sprite, 0x1EU);
        }
    }
}

void * StageLavaBlade_Leaf_0019(void *node) {
    StageLavaDropActor *drop = node;
    s16 next_depth = (s16)(drop->state_depth + 1);
    StageLavaStateSlot *slot = &drop->state_slots[next_depth];

    drop->state_depth = next_depth;
    slot->timer++;
    StageLavaBlade_DispatchDropMain(drop, slot->state);
    drop->state_depth--;
    return NULL;
}

void * StageLavaBlade_Step_0020(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig;
    StageLavaStateSlot *slot;
    u32 draw_list_off = CVL_SEG06_OFF_017BA0;
    u32 ovl_flags = 0;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    drop->figure = fig;
    if (fig == NULL) {
        drop->callback(drop);
        return NULL;
    }

    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->draw_list = NULL;
    memcpy(&fig->draw_list, &draw_list_off, sizeof(draw_list_off));
    fig->seg06_base = gGameState.state_field_2B14;
    StageLavaBlade_SyncFigureState(fig);
    WorldGen_Leaf_0036(drop, fig);

    memcpy(&ovl_flags, gStageOvlData_024, sizeof(ovl_flags));
    if (ovl_flags & 0x20U) {
        drop->size_tier = 1U;
    } else if (ovl_flags & 0x40U) {
        drop->size_tier = 2U;
    } else {
        drop->size_tier = 0U;
    }

    drop->kind_flags |= 0x1000;
    drop->model_handle = WorldGen_Step_0103(fig->draw_list, fig->seg06_base);
    fig->anim_state = WorldGen_Step_0104(fig->draw_list, fig->seg06_base, 1);
    WorldGen_Step_0123(drop);

    if (drop->params != NULL) {
        WorldGen_Leaf_0039(drop);
    }

    CoreObj_Leaf_0044(&drop->state_slots[0], &drop->state_depth, 1);
    slot = &drop->state_slots[drop->state_depth];
    slot->timer++;
    StageLavaBlade_DispatchDropMain(drop, slot->state);
    return NULL;
}

void * StageLavaBlade_Step_0021(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig = drop->figure;
    s16 next_depth;
    StageLavaStateSlot *slot;

    if (WorldGen_Step_0034(drop, &fig->pos) != 0) {
        WorldGen_Leaf_0125(drop);
        drop->callback(drop);
        return NULL;
    }

    next_depth = (s16)(drop->state_depth + 1);
    drop->state_depth = next_depth;
    slot = &drop->state_slots[next_depth];
    slot->timer++;
    StageLavaBlade_DispatchDropPhase(drop, slot->state);
    drop->state_depth--;

    StageLavaBlade_SyncFigureState(fig);
    return NULL;
}

void StageLavaBlade_Leaf_0022(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig = drop->figure;
    StageLavaFigure *player_fig = StageLavaBlade_GetPlayerFigure();
    f64 fig_x = (f64)fig->pos.x;
    f64 player_x = (f64)player_fig->pos.x;
    f64 fig_z;
    f64 player_z;
    u32 rgba_packed = 0xA0A0A0FFU;
    s32 color_word = 0;
    s32 i;

    if ((player_x < (fig_x - 16.0)) || ((fig_x + 16.0) < player_x)) {
        return;
    }
    fig_z = (f64)fig->pos.z;
    player_z = (f64)player_fig->pos.z;
    if ((player_z < (fig_z - 16.0)) || ((fig_z + 16.0) < player_z)) {
        return;
    }

    memcpy(&color_word, &rgba_packed, sizeof(color_word));
    for (i = 0; i < 4; i++) {
        Vec3f pos;
        void *sprite;

        pos.x = sLavaSplashOffsets[i].x + fig->pos.x;
        pos.y = fig->pos.y;
        pos.z = sLavaSplashOffsets[i].z + fig->pos.z;

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f scale = { 3.0f, 3.0f, 3.0f };

            UiSprite_Math_0138(sprite, &scale, 0x2000U);
            UiSprite_Step_0144(sprite, color_word, 0x800U);
        }
    }

    drop->step_timer = 0U;
    Archive_Math_0176(0x185U, &fig->pos);
    CoreObj_Leaf_0039(&drop->state_slots[0], &drop->state_depth);
}

void StageLavaBlade_Leaf_0023(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig = drop->figure;

    fig->pos.y = (f32)((f64)fig->pos.y - 0.125);
    drop->step_timer++;
    if (drop->step_timer >= sLavaDropFrameLimits[drop->size_tier]) {
        drop->step_timer = 0U;
        CoreObj_Leaf_0039(&drop->state_slots[0], &drop->state_depth);
    }
}

void StageLavaBlade_Math_0024(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig = drop->figure;
    f32 fall_step;
    Vec3f ray_origin;
    Vec3f ray_dir;
    StageLavaRayHit ray_hit;

    if (drop->step_timer >= 0xCU) {
        drop->kind_flags &= (s16)0xEFFF;
        fig->anim_state = WorldGen_Step_0104(fig->draw_list, fig->seg06_base, 8);
        fig->rot.z += 0x80;
        fig->rot.x += 0x20;
    }

    fall_step = (f32)drop->step_timer * 0.49000001f;
    ray_origin.x = fig->pos.x;
    ray_origin.y = (f32)((f64)fig->pos.y - 0.5);
    ray_origin.z = fig->pos.z;
    ray_dir.x = 0.0f;
    ray_dir.y = -fall_step;
    ray_dir.z = 0.0f;

    GfxRender_Math_0093(&ray_origin, &ray_dir, &ray_hit);
    if (ray_hit.hit_flags & 0x10000000U) {
        fig->pos.x = ray_hit.hit_pos.x;
        fig->pos.y = ray_hit.hit_pos.y;
        fig->pos.z = ray_hit.hit_pos.z;
        drop->step_timer = 0U;
        drop->ground_y = fig->pos.y;
        CoreObj_Leaf_0039(&drop->state_slots[0], &drop->state_depth);
        return;
    }

    fig->pos.y -= fall_step;
    drop->step_timer++;
}

void StageLavaBlade_Math_0025(void *node) {
    StageLavaDropActor *drop = node;
    StageLavaFigure *fig = drop->figure;

    fig->pos.y = (f32)((f64)fig->pos.y - 0.125);
    drop->step_timer++;
    if ((drop->step_timer % 4U) == 0U) {
        StageLavaBlade_Leaf_0027(drop);
    }
    if (!((f64)drop->step_timer < 60.0)) {
        CoreObj_Leaf_0039(&drop->state_slots[0], &drop->state_depth);
    }
}

s32 StageLavaBlade_Step_0026(void *node) {
    StageLavaDropActor *drop = node;

    WorldGen_Leaf_0125(drop);
    drop->callback(drop);
    return 0;
}
