/* Clock Tower stage lighting transition, projectile emitter, and turret actors. */

#include <string.h>

#include "game_api.h"
#include "stages/stage_clock_tower_alpha.h"

static void StageClockTower_DispatchLightMain(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Step_0026(actor_ptr);
        break;
    case 1U:
        StageClockTower_Leaf_0027(actor_ptr);
        break;
    case 2U:
        StageClockTower_Leaf_0031(actor_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchLightSub(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Math_0028(actor_ptr);
        break;
    case 1U:
        StageClockTower_Math_0029(actor_ptr);
        break;
    case 2U:
        StageClockTower_Leaf_0030(0);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchShooterMain(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Math_0034(actor_ptr);
        break;
    case 1U:
        StageClockTower_Leaf_0035(actor_ptr);
        break;
    case 2U:
        StageClockTower_Leaf_0037(actor_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchShooterSub(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Step_0036(actor_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchProjPhase(u8 phase, void *sprite_ptr) {
    switch (phase) {
    case 0U:
        StageClockTower_Leaf_0040(sprite_ptr);
        break;
    case 1U:
        StageClockTower_Math_0041(sprite_ptr);
        break;
    case 2U:
        StageClockTower_Leaf_0042(sprite_ptr);
        break;
    case 3U:
        StageClockTower_Leaf_0043(sprite_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchTurretMain(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Math_0045(actor_ptr);
        break;
    case 1U:
        StageClockTower_Leaf_0046(actor_ptr);
        break;
    case 2U:
        StageClockTower_Math_0047(actor_ptr);
        break;
    case 3U:
        StageClockTower_Leaf_0058(actor_ptr);
        break;
    case 4U:
        StageClockTower_Leaf_0059(actor_ptr);
        break;
    case 5U:
        StageClockTower_Step_0060(actor_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_DispatchTurretSub(u8 state_id, void *actor_ptr) {
    switch (state_id) {
    case 0U:
        StageClockTower_Leaf_0048(actor_ptr);
        break;
    case 1U:
        StageClockTower_Math_0049(actor_ptr);
        break;
    case 2U:
        StageClockTower_Math_0050(actor_ptr);
        break;
    case 3U:
        StageClockTower_Math_0051(actor_ptr);
        break;
    case 4U:
        StageClockTower_Math_0052(actor_ptr);
        break;
    case 5U:
        StageClockTower_Math_0053(actor_ptr);
        break;
    case 6U:
        StageClockTower_Math_0057(actor_ptr);
        break;
    case 7U:
        StageClockTower_Leaf_0054(actor_ptr);
        break;
    case 8U:
        StageClockTower_Step_0055(actor_ptr);
        break;
    case 9U:
        StageClockTower_Leaf_0056(actor_ptr);
        break;
    default:
        break;
    }
}

static void StageClockTower_CopyStageColors(ClockTowerModelNode *model) {
    memcpy(&model->color_2b0c, &gGameState.state_field_2B0C, sizeof(model->color_2b0c));
    memcpy(&model->color_007c, &gGameState.state_field_007C, sizeof(model->color_007c));
}

static ClockTowerModelNode *StageClockTower_GetPlayerWorkModel(void) {
    void *raw_ptr = NULL;
    size_t copy_size = sizeof(gWorkMem_0460) < sizeof(raw_ptr) ? sizeof(gWorkMem_0460) : sizeof(raw_ptr);

    memcpy(&raw_ptr, &gWorkMem_0460, copy_size);
    return raw_ptr;
}

static void *StageClockTower_SegOffsetPtr(u32 seg_offset) {
    void *seg_ptr = NULL;
    size_t copy_size = sizeof(seg_offset) < sizeof(seg_ptr) ? sizeof(seg_offset) : sizeof(seg_ptr);

    memcpy(&seg_ptr, &seg_offset, copy_size);
    return seg_ptr;
}

static void StageClockTower_SetFogColorWord(s32 color_word) {
    void *color_ptr = NULL;
    size_t copy_size = sizeof(color_word) < sizeof(color_ptr) ? sizeof(color_word) : sizeof(color_ptr);

    memcpy(&color_ptr, &color_word, copy_size);
    WorldGen_Leaf_0186(color_ptr);
}

void *StageClockTower_Leaf_0027(void *actor_ptr) {
    ClockTowerLightActor *actor = actor_ptr;
    ClockTowerStateSlot *slot;

    if (WorldGen_Step_0034(actor, &actor->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchLightMain(slot->state_id, actor);
        return NULL;
    }
    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x1DE) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchLightMain(slot->state_id, actor);
        return NULL;
    }

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchLightSub(slot->state_id, actor);
    actor->state_depth--;
    return NULL;
}

void StageClockTower_Math_0028(void *actor_ptr) {
    ClockTowerLightActor *actor = actor_ptr;
    f32 ratio = (f32)actor->fade_step / 15.0f;

    StageClockTower_SetFogColorWord(StageClockTower_Leaf_0032(0xFFEFB0FFU, 0xFF8070FFU, ratio));
    WorldGen_Leaf_0188(StageClockTower_Leaf_0032(0x5F6F2CFFU, 0x7A4A36FFU, ratio));
    WorldGen_Leaf_0189((s32)0x405050FFU, 0, 0x5A);
    WorldGen_Leaf_0190(StageClockTower_Leaf_0032(0x708060FFU, 0x908060FFU, ratio), 0, 0x10E);

    actor->fade_step++;
    if (actor->fade_step >= 16) {
        actor->fade_step = 0;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageClockTower_Math_0029(void *actor_ptr) {
    ClockTowerLightActor *actor = actor_ptr;
    f32 ratio = (f32)actor->fade_step / 15.0f;

    StageClockTower_SetFogColorWord(StageClockTower_Leaf_0032(0xFF8070FFU, 0xFFEFB0FFU, ratio));
    WorldGen_Leaf_0188(StageClockTower_Leaf_0032(0x7A4A36FFU, 0x5F6F2CFFU, ratio));
    WorldGen_Leaf_0189((s32)0x405050FFU, 0, 0x5A);
    WorldGen_Leaf_0190(StageClockTower_Leaf_0032(0x908060FFU, 0x708060FFU, ratio), 0, 0x10E);

    actor->fade_step++;
    if (actor->fade_step >= 16) {
        actor->fade_step = 0;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 0);
    }
}

void StageClockTower_Leaf_0030(s32 unused_param) {
    (void)unused_param;
}

void StageClockTower_Leaf_0031(void *actor_ptr) {
    ClockTowerLightActor *actor = actor_ptr;

    gWorkMem_0479 = 4;
    actor->destroy_cb(actor);
}

s32 StageClockTower_Leaf_0032(u32 start_rgba, u32 end_rgba, f32 ratio) {
    u8 channels[3];
    s32 shift = 24;
    s32 index;

    for (index = 0; index < 3; index++) {
        f32 start_ch = (f32)((start_rgba >> shift) & 0xFFU);
        f32 end_ch = (f32)((end_rgba >> shift) & 0xFFU);
        f32 blended = ((end_ch - start_ch) * ratio) + start_ch;

        if ((f64)blended < 0.0) {
            blended = 0.0f;
        } else if ((f64)blended > 255.0) {
            blended = 255.0f;
        }

        channels[index] = (u8)(u32)blended;
        shift -= 8;
    }

    return (s32)(((u32)channels[0] << 24) + ((u32)channels[1] << 16) + ((u32)channels[2] << 8) + 0xFFU);
}

void *StageClockTower_Leaf_0033(void *actor_ptr) {
    ClockTowerShooterActor *actor = actor_ptr;
    ClockTowerStateSlot *slot;

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchShooterMain(slot->state_id, actor);
    actor->state_depth--;
    return NULL;
}

void *StageClockTower_Math_0034(void *actor_ptr) {
    ClockTowerShooterActor *actor = actor_ptr;
    ClockTowerModelNode *primary;
    ClockTowerModelNode *secondary;
    ClockTowerStateSlot *slot;

    primary = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->primary_figure = primary;
    if (primary == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, primary);
    primary->display_list_seg = CVL_SEG06_OFF_022EA8;
    primary->flags_hi |= 0x900U;
    primary->dlist_bank = gGameState.state_field_2B14;
    StageClockTower_CopyStageColors(primary);
    primary->pos.y = (f32)((f64)primary->pos.y - 15.0);
    primary->extra_handle = WorldGen_Step_0104(StageClockTower_SegOffsetPtr(CVL_SEG06_OFF_022EA8), gGameState.state_field_2B14, 8);

    secondary = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    actor->secondary_figure = secondary;
    if (secondary == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, secondary);
    secondary->display_list_seg = CVL_SEG06_OFF_023DD8;
    secondary->flags_hi |= 0x900U;
    secondary->dlist_bank = gGameState.state_field_2B14;
    StageClockTower_CopyStageColors(secondary);
    secondary->pos.y = (f32)((f64)secondary->pos.y - 15.0);
    secondary->extra_handle = WorldGen_Step_0104(StageClockTower_SegOffsetPtr(CVL_SEG06_OFF_023DD8), gGameState.state_field_2B14, 8);

    actor->frame_counter = (s32)(u16)gGameState.state_field_052C;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchShooterMain(slot->state_id, actor);
    return NULL;
}

void *StageClockTower_Leaf_0035(void *actor_ptr) {
    ClockTowerShooterActor *actor = actor_ptr;
    ClockTowerModelNode *primary = actor->primary_figure;
    ClockTowerModelNode *secondary = actor->secondary_figure;
    ClockTowerStateSlot *slot;

    if (WorldGen_Step_0034(actor, &actor->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchShooterMain(slot->state_id, actor);
        return NULL;
    }

    StageClockTower_CopyStageColors(primary);
    StageClockTower_CopyStageColors(secondary);
    actor->frame_counter++;

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchShooterSub(slot->state_id, actor);
    actor->state_depth--;
    return NULL;
}

void StageClockTower_Step_0036(void *actor_ptr) {
    static const s16 kFireIntervals[3][3] = {
        { 108, 108, 96 },
        { 48, 72, 54 },
        { 24, 36, 30 },
    };
    ClockTowerShooterActor *actor = actor_ptr;
    u16 variant = actor->spawn_info->variant;
    s16 interval;

    switch (gWorkMem_0432 & 0x70U) {
    case 0x10U:
        interval = kFireIntervals[0][variant];
        break;
    case 0x40U:
        interval = kFireIntervals[2][variant];
        break;
    case 0x20U:
    default:
        interval = kFireIntervals[1][variant];
        break;
    }

    if ((actor->frame_counter % interval) == 0) {
        StageClockTower_Math_0038(actor);
    }
}

void StageClockTower_Leaf_0037(void *actor_ptr) {
    ClockTowerShooterActor *actor = actor_ptr;

    actor->destroy_cb(actor);
}

void StageClockTower_Math_0038(void *actor_ptr) {
    ClockTowerShooterActor *actor = actor_ptr;
    ClockTowerModelNode *primary = actor->primary_figure;
    ClockTowerProjConfig config;
    Vec3f spawn_pos;
    s16 damage_param = 0x5DC;
    void *sprite;

    if (primary->rot.y == 0x4000) {
        spawn_pos.x = (f32)((f64)primary->pos.x + 9.0);
    } else {
        spawn_pos.x = (f32)((f64)primary->pos.x - 9.0);
    }
    spawn_pos.y = primary->pos.y;
    spawn_pos.z = primary->pos.z;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        damage_param = 0x3E8;
    }
    if ((gWorkMem_0432 & 0x40U) != 0U) {
        damage_param = 0x7D0;
    }

    CoreObj_Leaf_0010(&config, sizeof(config));
    config.effect_id = 0x4004;
    config.flags = (u16)((((config.flags & 0xF9FFU) | 0x400U) & 0xFFFCU) | 3U);
    config.param_5C = 25.0f;
    config.damage_param = damage_param;
    config.param_60 = 15.0f;

    sprite = UiSprite_Step_0118(0, 0x2B, 0x2B, &spawn_pos, &config, 0x8000, 3, 0, 0x20000000);
    if (sprite != NULL) {
        Vec3s spawn_rot;
        Vec3f spawn_scale;
        ClockTowerProjData *proj;
        ClockTowerModelNode *player_model;

        spawn_rot.x = 0;
        spawn_rot.y = (s16)(primary->rot.y + 0x8000);
        spawn_rot.z = 0;
        spawn_scale.x = 0.0f;
        spawn_scale.y = 0.0f;
        spawn_scale.z = 0.0f;

        UiSprite_Step_0137(sprite, &spawn_rot, 0x8000);
        UiSprite_Math_0138(sprite, &spawn_scale, 0x8000);
        if (UiSprite_Step_0103(sprite) == 0) {
            UiSprite_Step_0154(sprite);
            return;
        }

        proj = UiSprite_Step_0162(sprite);
        if (primary->rot.y == 0x4000) {
            proj->vel_x = 4.0f;
        } else {
            proj->vel_x = -4.0f;
        }
        proj->pos = spawn_pos;
        proj->scale = 0.0f;

        player_model = StageClockTower_GetPlayerWorkModel();
        if ((f64)player_model->pos.y > 880.0) {
            StageClockTower_Leaf_0218(&primary->pos);
        }
        UiSprite_Step_0152(sprite, StageClockTower_Leaf_0039);
    }
}

void *StageClockTower_Leaf_0039(void *sprite_ptr) {
    ClockTowerProjSprite *sprite = sprite_ptr;

    UiSprite_Step_0162(sprite);
    StageClockTower_DispatchProjPhase(sprite->phase, sprite);
    return NULL;
}

void *StageClockTower_Leaf_0040(void *sprite_ptr) {
    ClockTowerProjSprite *sprite = sprite_ptr;
    ClockTowerProjData *proj = UiSprite_Step_0162(sprite);
    Vec3f scale_vec;

    proj->scale = (f32)((f64)proj->scale + 0.05);
    if ((f64)proj->scale >= 0.5) {
        proj->scale = 0.5f;
        sprite->phase++;
    }

    scale_vec.x = proj->scale;
    scale_vec.y = proj->scale;
    scale_vec.z = proj->scale;
    UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
    return NULL;
}

void *StageClockTower_Math_0041(void *sprite_ptr) {
    ClockTowerProjSprite *sprite = sprite_ptr;
    ClockTowerProjData *proj = UiSprite_Step_0162(sprite);
    ClockTowerColResult col_res;
    Vec3f pos;
    Vec3f step;

    pos = proj->pos;
    step.x = proj->vel_x;
    step.y = 0.0f;
    step.z = 0.0f;

    GfxRender_Math_0095(&pos, &step, 0x3F800000, (s32)0xBF800000U, &col_res);
    if ((col_res.flags & 0x8000U) != 0U) {
        sprite->phase++;
    }

    pos.x += proj->vel_x;
    UiSprite_Math_0136(sprite, &pos, 0x8000);
    proj->pos.x = pos.x;
    return NULL;
}

void *StageClockTower_Leaf_0042(void *sprite_ptr) {
    ClockTowerProjSprite *sprite = sprite_ptr;
    ClockTowerProjData *proj = UiSprite_Step_0162(sprite);
    Vec3f scale_vec;

    proj->scale = (f32)((f64)proj->scale + 0.05);
    if ((f64)proj->scale >= 0.9) {
        proj->scale = 0.899999976f;
        sprite->phase++;
    }

    scale_vec.x = proj->scale;
    scale_vec.y = proj->scale;
    scale_vec.z = (f32)(0.9 - (f64)proj->scale);
    UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
    return NULL;
}

u32 StageClockTower_Leaf_0043(void *sprite_ptr) {
    UiSprite_Step_0153(sprite_ptr);
    UiSprite_Step_0152(sprite_ptr, NULL);
    return 0U;
}

void *StageClockTower_Leaf_0044(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerStateSlot *slot;

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchTurretMain(slot->state_id, actor);
    actor->state_depth--;
    return NULL;
}

void *StageClockTower_Math_0045(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerSpawnInfo *spawn = actor->spawn_info;
    ClockTowerEnemyWork *work;
    ClockTowerModelNode *body;
    ClockTowerModelNode *head;
    ClockTowerModelNode *shadow;
    ClockTowerStateSlot *slot;

    work = CoreObj_Step_0067(actor, 0, 0x24, 0);
    if (work == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    if ((spawn->variant == 4U) && (CoreObj_Leaf_0106(&gWorkMem_0431, 0x1DD) != 0)) {
        actor->destroy_cb(actor);
        return NULL;
    }

    body = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->primary_figure = body;
    if (body == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, body);
    body->display_list_seg = CVL_SEG06_OFF_0270C8;
    body->flags_hi |= 0x900U;
    body->dlist_bank = gGameState.state_field_2B14;
    StageClockTower_CopyStageColors(body);
    body->extra_handle = WorldGen_Step_0104(StageClockTower_SegOffsetPtr(CVL_SEG06_OFF_0270C8), gGameState.state_field_2B14, 8);
    if (spawn->variant == 3U) {
        body->rot.y = -0x4000;
    }

    head = CoreObj_Math_0132(0x10, body);
    if (head == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }

    head->dlist_bank = gGameState.state_field_2B14;
    if (spawn->variant == 3U) {
        head->display_list_seg = CVL_SEG06_OFF_022958;
    } else {
        head->display_list_seg = CVL_SEG06_OFF_022BA8;
    }
    head->flags_hi |= 0x900U;
    StageClockTower_CopyStageColors(head);
    if (spawn->variant == 3U) {
        head->pos.y = 110.0f;
        head->pos.z = 50.0f;
    } else {
        head->pos.y = 110.0f;
        head->pos.z = 30.0f;
    }
    head->extra_handle = WorldGen_Step_0104(StageClockTower_SegOffsetPtr(head->display_list_seg), head->dlist_bank, 8);

    if (spawn->variant != 3U) {
        ClockTowerModelNode *emitter;
        ClockTowerModelNode *aux;

        emitter = CoreObj_Math_0132(0x1000, head);
        if (emitter == NULL) {
            actor->destroy_cb(actor);
            return NULL;
        }
        emitter->display_list_seg = 0U;
        emitter->dlist_bank = gGameState.state_field_2B14;
        emitter->pos.y = 10.0f;
        emitter->pos.z = 130.0f;

        aux = CoreObj_Math_0131(0x210, gWorkMem_0319[0]);
        actor->aux_figure = aux;
        if (aux == NULL) {
            actor->destroy_cb(actor);
            return NULL;
        }
        WorldGen_Leaf_0036(actor, aux);
        aux->display_list_seg = CVL_SEG06_OFF_023C30;
        aux->flags_hi |= 0x980U;
        aux->dlist_bank = gGameState.state_field_2B14;
        StageClockTower_CopyStageColors(aux);
        aux->pos.y = (f32)((f64)aux->pos.y + 6.0);
    }

    shadow = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    actor->secondary_figure = shadow;
    if (shadow == NULL) {
        actor->destroy_cb(actor);
        return NULL;
    }
    WorldGen_Leaf_0036(actor, shadow);
    shadow->display_list_seg = CVL_SEG06_OFF_023C98;
    shadow->flags_hi |= 0x900U;
    shadow->dlist_bank = gGameState.state_field_2B14;
    StageClockTower_CopyStageColors(shadow);
    shadow->extra_handle = WorldGen_Step_0104(StageClockTower_SegOffsetPtr(CVL_SEG06_OFF_023C98), gGameState.state_field_2B14, 8);

    work->work_state = 0;
    work->hurtbox_flags = NULL;
    work->timer = 0x3C;
    work->turn_speed = 0x111;
    work->attack_delay = 3;
    work->state_16 = 0;
    work->state_1E = 0;
    work->hit_flag = 0;
    work->prev_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageClockTower_Leaf_0066;

    if (StageClockTower_Leaf_0068(actor) == 0) {
        actor->destroy_cb(actor);
        return NULL;
    }
    if ((spawn->variant != 3U) && (StageClockTower_Leaf_0067(actor) == 0)) {
        actor->destroy_cb(actor);
        return NULL;
    }

    GfxVfx_Step_0068(actor, 0);
    actor->flags |= 0x1000U;
    WorldGen_Leaf_0039(actor);

    if (spawn->variant == 3U) {
        shadow->rot.y = -0x4000;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 5);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchTurretMain(slot->state_id, actor);
        return NULL;
    }

    body = actor->primary_figure;
    body->pos.y = (f32)((f64)spawn->pos.y - 10.0);
    actor->aux_figure->pos.y = (f32)((f64)body->pos.y + 6.0);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchTurretMain(slot->state_id, actor);
    return NULL;
}

void *StageClockTower_Leaf_0046(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerStateSlot *slot;
    void *player_raw;
    ClockTowerModelNode *player_model;

    if (actor->spawn_info->variant != 4U) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchTurretMain(slot->state_id, actor);
        return NULL;
    }

    player_raw = gGameState.state_field_2960;
    player_model = player_raw;
    if ((f64)player_model->pos.z < 260.0) {
        gGameState.state_field_2B38 = 1;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchTurretMain(slot->state_id, actor);
    }
    return NULL;
}

void *StageClockTower_Math_0047(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnInfo *spawn = actor->spawn_info;
    ClockTowerModelNode *body = actor->primary_figure;
    ClockTowerModelNode *aux = actor->aux_figure;
    ClockTowerStateSlot *slot;
    void *player_raw;
    ClockTowerModelNode *player_model;

    if (WorldGen_Step_0034(actor, &spawn->pos) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        slot = &actor->state_stack[actor->state_depth];
        slot->tick_count++;
        StageClockTower_DispatchTurretMain(slot->state_id, actor);
        return NULL;
    }

    GfxVfx_Step_0068(actor, 3);
    StageClockTower_Leaf_0069(actor);
    if ((work->status_flags & CVL_FLAG_HIGH_BIT32) != 0U) {
        work->timer = 0x1E;
        if (spawn->variant == 4U) {
            gGameState.state_field_2B38 = 0;
            Bitset_SetBit(&gWorkMem_0431, 0x1DD);
        }
        Archive_Math_0176(0x196, &body->pos);
        aux->flags_lo |= CVL_FLAG_HIGH_BIT16;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 4);
        return NULL;
    }

    StageClockTower_CopyStageColors(body);
    StageClockTower_CopyStageColors(body->first_child);

    player_raw = gGameState.state_field_2960;
    player_model = player_raw;
    if ((spawn->variant != 4U) && (((f64)player_model->pos.z < 130.0) || ((f64)player_model->pos.x > -20.0))) {
        GfxVfx_Step_0068(actor, 0);
        return NULL;
    }

    actor->state_depth++;
    slot = &actor->state_stack[actor->state_depth];
    slot->tick_count++;
    StageClockTower_DispatchTurretSub(slot->state_id, actor);
    actor->state_depth--;

    if (((u16)gGameState.state_field_052C % 2U) != 0U) {
        aux->flags_lo |= CVL_FLAG_HIGH_BIT16;
    } else {
        aux->flags_lo &= 0x7FFFU;
    }
    work->hit_flag = 0;
    aux->rot.y = body->rot.y;
    aux->pos.y = (f32)((f64)body->pos.y + 6.0);
    return NULL;
}

void StageClockTower_Leaf_0048(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerEnemyWork *work = actor->work;
    u16 *hitbox_flags = work->hitbox_flags;
    ClockTowerSpawnInfo *spawn = actor->spawn_info;
    ClockTowerModelNode *body = actor->primary_figure;
    ClockTowerModelNode *player_model;
    f32 dx;
    f32 dz;

    GfxVfx_Step_0068(actor, 0);
    *work->hurtbox_flags &= 0xF7FFU;
    body->pos.y = (f32)((f64)spawn->pos.y - 10.0);
    *hitbox_flags &= 0xFDFFU;

    player_model = StageClockTower_GetPlayerWorkModel();
    dx = player_model->pos.x - body->pos.x;
    dz = player_model->pos.z - body->pos.z;
    if ((f64)__osSdkHelper_118((dx * dx) + (dz * dz)) < 100.0) {
        *hitbox_flags |= 0x200U;
        Archive_Math_0176(0x36B, &body->pos);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageClockTower_Math_0049(void *actor_ptr) {
    ClockTowerTurretActor *actor = actor_ptr;
    ClockTowerEnemyWork *work = actor->work;
    ClockTowerSpawnInfo *spawn = actor->spawn_info;
    ClockTowerModelNode *body = actor->primary_figure;

    StageClockTower_Math_0070(actor);
    body->pos.y = (f32)((f64)body->pos.y + 0.333333333333);
    if (spawn->pos.y <= body->pos.y) {
        u32 rand_val;
        s16 target_yaw;

        body->pos.y = spawn->pos.y;
        rand_val = (u32)CoreObj_Leaf_0102(0x2710);
        work->attack_delay = (s16)((((f64)(f32)rand_val * 0.0001 * 3.0) + 3.0) * 30.0);
        target_yaw = StageClockTower_Math_0200(&body->pos);
        work->turn_speed = (s16)(StageClockTower_Leaf_0201(body->rot.y, target_yaw) * 0x111);
        work->timer = 0x1C2;
        Archive_Step_0184(0x836B);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}
