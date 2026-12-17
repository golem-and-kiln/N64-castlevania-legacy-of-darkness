/*
 * Crest-bridge stage gimmick actors: breakable crest seal, sliding gates,
 * and the lowering drawbridge with associated collision and dust effects.
 */
#include "game_api.h"
#include "stages/stage_monsyo_bridge_core.h"

static const f32 kSealHitOffsetsY[5] = {
    -160.0f, -80.0f, 0.0f, 80.0f, 160.0f
};

static const MonsyoGateConfig kGateConfigs[4] = {
    { MONSYO_GATE_DL_MAIN, 290.0f,  1, 0, 0x2A },
    { MONSYO_GATE_DL_ALT,  290.0f,  1, 0, 0x28 },
    { MONSYO_GATE_DL_ALT,  235.0f, -1, 4, 0x04 },
    { MONSYO_GATE_DL_ALT,  235.0f, -1, 3, 0x04 }
};

static const Vec3f kGateCullPosPrimary = { -45.0f, 0.0f, -73.0f };
static const Vec3f kGateCullPosSecondary = { 46.0f, 0.0f, -42.0f };

static void *StageMonsyoBridge_DecodeDlist(u32 seg_offset) {
    void *dlist = NULL;
    memcpy(&dlist, &seg_offset, sizeof(seg_offset));
    return dlist;
}

void *StageMonsyoBridge_Leaf_0001(void *node) {
    MonsyoSealActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    MonsyoStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_SEAL_STATE_ALLOC_WORK:
            StageMonsyoBridge_Leaf_0002(actor);
            break;
        case MONSYO_SEAL_STATE_INIT:
            StageMonsyoBridge_Math_0003(actor);
            break;
        case MONSYO_SEAL_STATE_ACTIVE:
            StageMonsyoBridge_Leaf_0004(actor);
            break;
        case MONSYO_SEAL_STATE_SHAKE:
            StageMonsyoBridge_Leaf_0006(actor);
            break;
        case MONSYO_SEAL_STATE_SHATTER:
            StageMonsyoBridge_Leaf_0007(actor);
            break;
        case MONSYO_SEAL_STATE_CLEANUP:
            StageMonsyoBridge_Leaf_0008(actor);
            break;
        default:
            break;
    }

    actor->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Leaf_0002(void *node) {
    MonsyoSealActor *actor = node;

    if (CoreObj_Step_0067(actor, 0, 0x1CU, 0) == NULL) {
        actor->destroy_cb(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageMonsyoBridge_Math_0003(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoSealWork *work = actor->work;
    MonsyoFigure *figure;
    MonsyoHitGroup *hit_group;
    void *dlist_ptr;
    void *collision;
    f32 hit_offsets[5];
    s32 index;

    hit_offsets[0] = kSealHitOffsetsY[0];
    hit_offsets[1] = kSealHitOffsetsY[1];
    hit_offsets[2] = kSealHitOffsetsY[2];
    hit_offsets[3] = kSealHitOffsetsY[3];
    hit_offsets[4] = kSealHitOffsetsY[4];

    if (CoreObj_Leaf_0106(gWorkMem_0431, 2) != 0) {
        WorldGen_Leaf_0133(1);
        actor->destroy_cb(actor);
        return;
    }

    figure = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    actor->figure = figure;
    WorldGen_Leaf_0036(actor, figure);

    dlist_ptr = StageMonsyoBridge_DecodeDlist(CVL_SEG06_OFF_02CF78);
    figure->dlist = dlist_ptr;
    figure->draw_flags |= 0x980U;
    figure->prim_rgba[0] = 0x99U;
    figure->prim_rgba[1] = 0x99U;
    figure->prim_rgba[2] = 0x99U;
    figure->prim_rgba[3] = 0xFFU;
    figure->segment_base = gGameState.state_field_2B14;
    memcpy(&figure->env_color, &gGameState.state_field_007C, sizeof(figure->env_color));

    collision = WorldGen_Step_0104(dlist_ptr, gGameState.state_field_2B14, 8);
    figure->collision_handle = collision;
    actor->collision_handle = collision;

    work->base_x = figure->pos.x;
    work->base_y = figure->pos.y;
    work->prev_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageMonsyoBridge_Leaf_0009;

    hit_group = GfxVfx_Step_0008(figure);
    if (hit_group != NULL) {
        u16 state_flags;

        work->hit_group = hit_group;
        state_flags = (u16)((hit_group->state_flags & 0xF9FFU) | 0x200U);
        state_flags = (u16)((state_flags & 0xFFFCU) | 3U);
        hit_group->hit_layer = 1U;
        hit_group->state_flags = state_flags;
        hit_group->group_type = 2;
        hit_group->active_flag = 1;
        hit_group->hp = 0xBB8;

        for (index = 0; index < 5; index++) {
            MonsyoHitBox *hit_box = GfxVfx_Step_0010(figure, 1);
            GfxVfx_Leaf_0014(hit_group, hit_box, 2);
            hit_box->rot_x = 0;
            hit_box->rot_y = 0;
            hit_box->rot_z = 0x4000;
            hit_box->offset_x = 200.0f;
            hit_box->offset_y = hit_offsets[index];
            hit_box->offset_z = 25.0f;
            hit_box->half_width = 50.0f;
            hit_box->half_height = 400.0f;
            hit_box->hp = 0xBB8;
        }
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void *StageMonsyoBridge_Leaf_0004(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoFigure *figure = actor->figure;
    MonsyoSealWork *work = actor->work;
    MonsyoHitGroup *hit_group;
    s16 depth;
    MonsyoStateSlot *slot;

    if (WorldGen_Step_0034(actor, &figure->pos) != 0) {
        actor->destroy_cb(actor);
        return NULL;
    }

    hit_group = work->hit_group;
    figure->env_color = gWorkMem_0410;

    if (hit_group->hit_event != 0) {
        GfxVfx_Step_0051(hit_group);
        hit_group->hp = (s16)(hit_group->hp - hit_group->damage_taken);
        if (hit_group->hp <= 0) {
            Archive_Step_0184(0x96);
            work->alpha_fade = 0xFFFF;
            CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, MONSYO_SEAL_STATE_SHATTER);
            return NULL;
        }
        work->shake_timer = (s32)kFloatConst_0276;
    }

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_stack[depth];
    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_SEAL_SUB_IDLE:
            StageMonsyoBridge_Leaf_0005(actor);
            break;
        case MONSYO_SEAL_SUB_SHAKE:
            StageMonsyoBridge_Leaf_0006(actor);
            break;
        default:
            break;
    }

    actor->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Leaf_0005(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoSealWork *work = actor->work;
    MonsyoHitGroup *hit_group = work->hit_group;

    if (hit_group->hit_event != 0 && hit_group->hp > 0) {
        work->shake_timer = (s32)kFloatConst_0276;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0006(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoFigure *figure = actor->figure;
    MonsyoSealWork *work = actor->work;
    s32 remaining;
    f32 amplitude;
    s32 rand_x;
    s32 rand_y;

    memcpy(&figure->env_color, &gGameState.state_field_007C, sizeof(figure->env_color));
    remaining = work->shake_timer - 1;
    work->shake_timer = remaining;

    if (remaining < 0) {
        figure->pos.x = work->base_x;
        figure->pos.y = work->base_y;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, MONSYO_SEAL_SUB_IDLE);
        return;
    }

    amplitude = (f32)(((f64)((f32)remaining / kFloatConst_0276)) * 0.5);
    rand_x = CoreObj_Leaf_0102(0x4E20) - 0x2710;
    figure->pos.x = (f32)(((f64)(f32)rand_x * 0.0001 * (f64)amplitude) + (f64)work->base_x);
    rand_y = CoreObj_Leaf_0102(0x4E20) - 0x2710;
    figure->pos.y = (f32)(((f64)(f32)rand_y * 0.0001 * (f64)amplitude) + (f64)work->base_y);
}

void StageMonsyoBridge_Leaf_0007(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoFigure *figure = actor->figure;
    MonsyoSealWork *work = actor->work;
    s32 fade;

    memcpy(&figure->env_color, &gGameState.state_field_007C, sizeof(figure->env_color));
    fade = (s32)((f32)work->alpha_fade - (65535.0f / (kFloatConst_0276 * 3.0f)));
    work->alpha_fade = fade;

    if (fade < 0) {
        figure->flags |= CVL_FLAG_HIGH_BIT16;
        if ((gGameState.state_field_2908 & 0x40) == 0) {
            void *doors[2];
            s32 index;

            Bitset_SetBit(gWorkMem_0431, 2);
            Bitset_SetBit(gWorkMem_0431, 0x2B4);

            for (index = 0; index < 2; index++) {
                void *door = WorldGen_Step_0137(0x1B9, index);
                doors[index] = door;
                if (door != NULL) {
                    WorldDoor_Leaf_0171(door);
                }
            }

            WorldGen_Leaf_0133(1);
            Flags_SetHighBit16(work->hit_group);

            if (doors[0] == NULL) {
                actor->destroy_cb(actor);
                return;
            }
            CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        }
    } else {
        Vec3f fx_pos;
        void *fx;
        s32 rand_x;
        s32 rand_y;
        s32 rand_z;

        fx_pos.x = (f32)((f64)figure->pos.x - 10.0);
        rand_y = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        fx_pos.y = (f32)(((f64)(f32)rand_y * 0.0001 * 20.0) + (f64)figure->pos.y);
        rand_z = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        fx_pos.z = (f32)(((f64)(f32)rand_z * 0.0001 * 20.0) + (f64)figure->pos.z);

        fx = UiSprite_Step_0113(0x1A, 0x1A, &fx_pos, 0x20000000);
        if (fx != NULL) {
            u32 rand_scale = (u32)CoreObj_Leaf_0102(0x7FFF);
            f32 scale_val = (f32)(((f64)(f32)((f64)rand_scale / 65536.0) * 0.5) + 0.1);
            Vec3f fx_scale;

            fx_scale.x = scale_val;
            fx_scale.y = scale_val;
            fx_scale.z = scale_val;
            UiSprite_Math_0138(fx, &fx_scale, CVL_FLAG_HIGH_BIT16);
        }

        rand_x = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        figure->pos.x = (f32)(((f64)(f32)rand_x * 0.0001 * 0.5) + (f64)work->base_x);
        rand_y = CoreObj_Leaf_0102(0x4E20) - 0x2710;
        figure->pos.y = (f32)(((f64)(f32)rand_y * 0.0001 * 0.5) + (f64)work->base_y);
        figure->prim_rgba[3] = (u8)((work->alpha_fade & 0xFF00) >> 8);
    }
}

s32 StageMonsyoBridge_Leaf_0008(void *node) {
    MonsyoSealActor *actor = node;

    WorldGen_Leaf_0133(2);
    return actor->destroy_cb(actor);
}

s32 StageMonsyoBridge_Leaf_0009(void *node) {
    MonsyoSealActor *actor = node;
    MonsyoSealWork *work = actor->work;

    Flags_SetHighBit16(work->hit_group);
    return work->prev_destroy_cb(actor);
}

void *StageMonsyoBridge_Leaf_0010(void *node) {
    MonsyoGateActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    MonsyoStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_GATE_STATE_ALLOC_WORK:
            StageMonsyoBridge_Leaf_0011(actor);
            break;
        case MONSYO_GATE_STATE_INIT:
            StageMonsyoBridge_Math_0012(actor);
            break;
        case MONSYO_GATE_STATE_ACTIVE:
            StageMonsyoBridge_Leaf_0013(actor);
            break;
        default:
            break;
    }

    actor->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Leaf_0011(void *node) {
    MonsyoGateActor *actor = node;

    if (CoreObj_Step_0067(actor, 0, 0x4CU, 0) == NULL) {
        actor->destroy_cb(actor);
        return;
    }
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageMonsyoBridge_Math_0012(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoGateWork *work = actor->work;
    MonsyoSpawnInfo *spawn_info = actor->spawn_info;
    const MonsyoGateConfig *cfg = &kGateConfigs[spawn_info->variant];
    MonsyoFigure *figure;
    void *collision;
    s32 triggered;

    figure = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->figure = figure;
    if (figure == NULL) {
        return;
    }

    WorldGen_Leaf_0036(actor, figure);
    figure->segment_base = gGameState.state_field_2B14;
    figure->draw_flags |= 0x980U;
    figure->dlist = StageMonsyoBridge_DecodeDlist(cfg->dlist_seg);
    memcpy(figure->prim_rgba, &gGameState.state_field_2B0C, sizeof(figure->prim_rgba));
    memcpy(&figure->env_color, &gGameState.state_field_007C, sizeof(figure->env_color));
    actor->flags |= 0x1800U;

    collision = WorldGen_Step_0104(figure->dlist, figure->segment_base, 1);
    figure->collision_handle = collision;
    actor->collision_handle = collision;
    actor->contact_cb = StageMonsyoBridge_Leaf_0019;
    WorldGen_Step_0123(actor);

    work->origin.x = figure->pos.x;
    work->origin.y = figure->pos.y;
    work->origin.z = figure->pos.z;
    work->current_dist = 0.0f;
    work->move_speed = 0.0f;
    work->target_dist = cfg->travel_dist;
    work->move_dir = cfg->move_dir;
    work->prev_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageMonsyoBridge_Step_0018;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);

    triggered = 0;
    if (cfg->trigger_bit != 0) {
        triggered = CoreObj_Leaf_0106(gWorkMem_0431, cfg->trigger_bit);
    }

    if (triggered != 0) {
        u16 variant = spawn_info->variant;

        figure->pos.y += cfg->travel_dist * (f32)cfg->move_dir;
        if (variant == 2U || variant == 3U) {
            WorldGen_Leaf_0133(0x80);
        }
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, MONSYO_GATE_SUB_DONE);
        return;
    }

    if (spawn_info->variant == 1U) {
        work->current_dist = work->target_dist;
        figure->pos.y = work->origin.y + work->target_dist;
        WorldGen_Leaf_0135(4);
    }

    WorldGen_Leaf_0159(figure, &work->bounds);
}

void *StageMonsyoBridge_Leaf_0013(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoGateWork *work = actor->work;
    MonsyoFigure *figure = actor->figure;
    Vec3f check_primary = kGateCullPosPrimary;
    Vec3f check_secondary = kGateCullPosSecondary;
    u16 variant = actor->spawn_info->variant;
    s16 depth;
    MonsyoStateSlot *slot;

    if (variant == 2U || variant == 3U) {
        if (WorldGen_Step_0034(actor, &check_primary) != 0 &&
            WorldGen_Step_0034(actor, &check_secondary) != 0) {
            actor->destroy_cb(actor);
            return NULL;
        }
    } else if (WorldGen_Step_0034(actor, &figure->pos) != 0) {
        actor->destroy_cb(actor);
        return NULL;
    }

    WorldGen_Leaf_0159(figure, &work->bounds);

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_stack[depth];
    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_GATE_SUB_WAIT:
            StageMonsyoBridge_Leaf_0014(actor);
            break;
        case MONSYO_GATE_SUB_RUMBLE:
            StageMonsyoBridge_Math_0015(actor);
            break;
        case MONSYO_GATE_SUB_MOVE:
            StageMonsyoBridge_Leaf_0016(actor);
            break;
        case MONSYO_GATE_SUB_DONE:
            StageMonsyoBridge_Leaf_0017(0);
            break;
        default:
            break;
    }

    actor->state_depth--;
    memcpy(figure->prim_rgba, &gGameState.state_field_2B0C, sizeof(figure->prim_rgba));
    memcpy(&figure->env_color, &gGameState.state_field_007C, sizeof(figure->env_color));
    work->contact_flag = 0;
    return NULL;
}

void StageMonsyoBridge_Leaf_0014(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoSpawnInfo *spawn_info = actor->spawn_info;
    MonsyoGateWork *work = actor->work;
    MonsyoFigure *figure = actor->figure;
    const MonsyoGateConfig *cfg = &kGateConfigs[spawn_info->variant];
    s32 triggered = 0;

    if (cfg->trigger_bit != 0) {
        triggered = CoreObj_Leaf_0106(gWorkMem_0431, cfg->trigger_bit);
    }

    if (triggered != 0) {
        work->shake_timer = (s16)(cfg->delay_sec * 30);
        work->current_dist = 0.0f;

        if ((spawn_info->variant & 2U) == 0U) {
            s32 sfx = Archive_Step_0209(0x29EU, &figure->pos);
            work->sfx_handle = sfx;
            if (Archive_Step_0220(sfx) != 0) {
                Archive_Math_0214(work->sfx_handle, 20.0f, 500.0f);
                Archive_Math_0215(work->sfx_handle, 2.0f, 0.0f);
            }
        } else {
            work->sfx_handle = 0;
        }

        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    if (spawn_info->variant == 1U && WorldGen_Leaf_0134(4) != 0) {
        work->current_dist = 0.0f;
        figure->pos.y = work->origin.y;
    }
}

void StageMonsyoBridge_Math_0015(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoGateWork *work = actor->work;
    MonsyoFigure *figure = actor->figure;
    u32 rand_x;
    u32 rand_z;

    if (Archive_Step_0220(work->sfx_handle) != 0) {
        Archive_Step_0218(work->sfx_handle, &figure->pos);
    }

    rand_x = (u32)CoreObj_Leaf_0102(0x2710);
    figure->pos.x = (f32)((((f64)(f32)rand_x * 0.0001 * 0.5) + (f64)work->origin.x) - 0.25);
    rand_z = (u32)CoreObj_Leaf_0102(0x2710);
    figure->pos.z = (f32)((((f64)(f32)rand_z * 0.0001 * 0.5) + (f64)work->origin.z) - 0.25);

    work->shake_timer--;
    if (work->shake_timer < 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0016(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoSpawnInfo *spawn_info = actor->spawn_info;
    MonsyoGateWork *work = actor->work;
    MonsyoFigure *figure = actor->figure;
    u32 rand_x;
    u32 rand_z;
    f64 max_speed;

    if (Archive_Step_0220(work->sfx_handle) != 0) {
        Archive_Step_0218(work->sfx_handle, &figure->pos);
    }

    rand_x = (u32)CoreObj_Leaf_0102(0x2710);
    figure->pos.x = (f32)((((f64)(f32)rand_x * 0.0001 * 0.5) + (f64)work->origin.x) - 0.25);
    rand_z = (u32)CoreObj_Leaf_0102(0x2710);
    figure->pos.z = (f32)((((f64)(f32)rand_z * 0.0001 * 0.5) + (f64)work->origin.z) - 0.25);

    max_speed = 250.0 / (f64)(kFloatConst_0276 * 10.0f);
    if ((f64)work->move_speed < max_speed) {
        work->move_speed = (f32)((f64)work->move_speed + (max_speed / (f64)(kFloatConst_0276 * 3.0f)));
    }

    work->current_dist += work->move_speed;
    if ((f64)work->move_dir > 0.0) {
        work->current_dist += work->move_speed;
    }

    if (work->target_dist < work->current_dist) {
        if (Archive_Step_0220(work->sfx_handle) != 0) {
            Archive_Step_0211(work->sfx_handle);
            work->sfx_handle = 0;
            Archive_Math_0175(0x29EU, 0.0f, 0.0f);
        }

        Archive_Math_0176(0x27DU, &figure->pos);
        actor->flags &= 0xF7FFU;
        work->current_dist = work->target_dist;
        figure->pos.x = work->origin.x;
        figure->pos.y = work->origin.y + (work->current_dist * (f32)work->move_dir);
        figure->pos.z = work->origin.z;
        WorldGen_Leaf_0159(figure, &work->bounds);

        if (spawn_info->variant == 2U) {
            WorldGen_Leaf_0133(0x80);
        }
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    figure->pos.y = work->origin.y + (work->current_dist * (f32)work->move_dir);
}

void StageMonsyoBridge_Leaf_0017(s32 unused) {
    (void)unused;
}

void StageMonsyoBridge_Step_0018(void *node) {
    MonsyoGateActor *actor = node;
    MonsyoGateWork *work = actor->work;

    WorldGen_Leaf_0125(actor);
    if (Archive_Step_0220(work->sfx_handle) != 0) {
        Archive_Step_0211(work->sfx_handle);
    }
    work->prev_destroy_cb(actor);
}

s32 StageMonsyoBridge_Leaf_0019(void *node, void *contact_data) {
    MonsyoGateActor *actor = node;
    MonsyoGateWork *work = actor->work;

    work->contact_flag = 1;
    return WorldGen_Leaf_0157(actor->figure, contact_data, &work->bounds);
}

void *StageMonsyoBridge_Leaf_0020(void *node) {
    MonsyoBridgeActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    MonsyoStateSlot *slot = &actor->state_stack[depth];

    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_BRIDGE_STATE_INIT:
            StageMonsyoBridge_Step_0021(actor);
            break;
        case MONSYO_BRIDGE_STATE_ACTIVE:
            StageMonsyoBridge_Step_0022(actor);
            break;
        default:
            break;
    }

    actor->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Step_0021(void *node) {
    MonsyoBridgeActor *actor = node;
    MonsyoFigure *main_fig;
    MonsyoFigure *sub_fig;
    void *dlist_main;
    void *dlist_sub;

    main_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->main_figure = main_fig;
    WorldGen_Leaf_0036(actor, main_fig);

    dlist_main = StageMonsyoBridge_DecodeDlist(CVL_SEG06_OFF_02E358);
    main_fig->dlist = dlist_main;
    main_fig->rot.x = -0x4000;
    main_fig->draw_flags |= 0x80U;
    main_fig->segment_base = (s32)gWorkMem_0473;
    actor->collision_handle = WorldGen_Step_0104(dlist_main, (s32)gWorkMem_0473, 1);
    main_fig->collision_handle = WorldGen_Step_0104(main_fig->dlist, main_fig->segment_base, 8);
    WorldGen_Step_0123(actor);

    sub_fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->sub_figure = sub_fig;
    dlist_sub = StageMonsyoBridge_DecodeDlist(CVL_SEG06_OFF_02C930);
    sub_fig->dlist = dlist_sub;
    sub_fig->draw_flags |= 0x80U;
    sub_fig->segment_base = (s32)gWorkMem_0473;
    sub_fig->collision_handle = WorldGen_Step_0104(dlist_sub, main_fig->segment_base, 8);

    StageMonsyoBridge_Leaf_0028(main_fig, sub_fig, 0, 0);

    actor->fx_timer = 0;
    actor->pitch_speed = 0;
    actor->pitch_accum = 0;
    actor->trigger_state = 4;
    actor->prev_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageMonsyoBridge_Step_0027;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void *StageMonsyoBridge_Step_0022(void *node) {
    MonsyoBridgeActor *actor = node;
    MonsyoFigure *sub_fig = actor->sub_figure;
    MonsyoFigure *main_fig = actor->main_figure;
    s16 depth;
    MonsyoStateSlot *slot;

    if (WorldGen_Step_0034(actor, &main_fig->pos) != 0) {
        actor->destroy_cb(actor);
        return NULL;
    }

    StageMonsyoBridge_Leaf_0028(main_fig, sub_fig, 0, 0);

    depth = (s16)(actor->state_depth + 1);
    slot = &actor->state_stack[depth];
    actor->state_depth = depth;
    slot->step_count++;

    switch (slot->state_id) {
        case MONSYO_BRIDGE_SUB_WAIT:
            StageMonsyoBridge_Leaf_0023(actor);
            break;
        case MONSYO_BRIDGE_SUB_LOWER:
            StageMonsyoBridge_Leaf_0024(actor);
            break;
        case MONSYO_BRIDGE_SUB_DUST:
            StageMonsyoBridge_Leaf_0025(actor);
            break;
        case MONSYO_BRIDGE_SUB_DONE:
            StageMonsyoBridge_Leaf_0026(0);
            break;
        default:
            break;
    }

    actor->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Leaf_0023(void *node) {
    MonsyoBridgeActor *actor = node;

    if (actor->trigger_state == 2 || CoreObj_Leaf_0106(gWorkMem_0431, 0x15) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0024(void *node) {
    MonsyoBridgeActor *actor = node;
    MonsyoFigure *main_fig = actor->main_figure;
    s32 next_pitch = actor->pitch_accum + actor->pitch_speed;

    actor->pitch_accum = next_pitch;

    if (next_pitch >= 0x400001 || CoreObj_Leaf_0106(gWorkMem_0431, 0x15) != 0) {
        actor->pitch_accum = 0x400000;
        actor->fx_timer = 0;
        actor->flags |= 0x1000U;
        main_fig->collision_handle = WorldGen_Step_0104(main_fig->dlist, main_fig->segment_base, 1);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    } else {
        f32 cur_speed = (f32)actor->pitch_speed;
        f32 max_speed = 4194304.0f / (10.0f * kFloatConst_0276);

        if (cur_speed < max_speed) {
            actor->pitch_speed = (s32)(cur_speed + (max_speed / (kFloatConst_0276 * 5.0f)));
        }
    }

    main_fig->rot.x = (s16)((actor->pitch_accum >> 8) + 0xC000);
    actor->fx_timer++;

    if ((actor->fx_timer & 0xF) == 0) {
        s32 side;

        for (side = 0; side < 2; side++) {
            Vec3f fx_pos;
            void *fx;

            fx_pos.x = (side != 0) ? 60.0f : -80.0f;
            fx_pos.y = 205.0f;
            fx_pos.z = -1940.0f;

            fx = UiSprite_Step_0113(0x1E, 0x1E, &fx_pos, 0x20000000);
            if (fx != NULL) {
                u32 rand_val = (u32)CoreObj_Leaf_0102(0x2710);
                f32 scale_val = (f32)(((f64)(f32)rand_val * 0.0001 * 0.5) + 0.5);
                Vec3f fx_scale;

                fx_scale.x = scale_val;
                fx_scale.y = scale_val;
                fx_scale.z = scale_val;
                UiSprite_Math_0138(fx, &fx_scale, CVL_FLAG_HIGH_BIT16);
            }
        }
    }
}

void StageMonsyoBridge_Leaf_0025(void *node) {
    MonsyoBridgeActor *actor = node;
    s32 frame_count = actor->fx_timer + 1;
    s32 index;

    actor->fx_timer = frame_count;

    if ((kFloatConst_0276 / 3.0f) < (f32)frame_count ||
        CoreObj_Leaf_0106(gWorkMem_0431, 0x15) != 0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    for (index = 0; index < 4; index++) {
        Vec3f fx_pos;
        void *fx;
        u32 rand_x = (u32)CoreObj_Leaf_0102(0x2710);
        u32 rand_z;

        fx_pos.x = (f32)(((f64)(f32)rand_x * 0.0001 * 120.0) - 60.0);
        fx_pos.y = 2.0f;
        rand_z = (u32)CoreObj_Leaf_0102(0x2710);
        fx_pos.z = (f32)((((f64)(f32)rand_z * 0.0001 * 20.0) - 1700.0) - 10.0);

        fx = UiSprite_Step_0113(0x1E, 0x1E, &fx_pos, 0x20000000);
        if (fx != NULL) {
            u32 rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
            f32 scale_val = (f32)(((f64)(f32)rand_scale * 0.0001 * 0.5) + 0.1);
            Vec3f fx_scale;

            fx_scale.x = scale_val;
            fx_scale.y = scale_val;
            fx_scale.z = scale_val;
            UiSprite_Math_0138(fx, &fx_scale, CVL_FLAG_HIGH_BIT16);
            UiSprite_Step_0144(fx, 0x574830FF, 0x800U);
        }
    }
}

void StageMonsyoBridge_Leaf_0026(s32 unused) {
    (void)unused;
}
