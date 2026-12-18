/*
 * Crest and drawbridge stage actors (second half): destructible crest wall,
 * floating bridge seal activation, sliding stone door, and rising platform init.
 */

#include "game_api.h"
#include "stages/stage_monsyo_bridge_beta.h"

#include <string.h>

static const f32 kCrestWallHitboxOffsetsY[3] = {
    -50.0f, 30.0f, 110.0f
};

static StageBridgeSfxRange sBridgeTriggerSfxRange = {
    100.0f, 1000.0f, 2.0f, 0.0f
};

static StageBridgeLightingParams sBridgeFlashLighting = {
    0xF8F8FFFFU,
    0x00000000U,
    0x9F9FFFFFU,
    0xF8F8FFFFU,
    0xF8F8FFFFU,
    0x00000000U,
    0x00000000U
};

static const StageBridgePoint3i kSlideDoorDustPoints[12] = {
    { -84,  -10,  -985 },
    { -109, -26,  -993 },
    { -140, -1041, 0   },
    { -160, -47,  -1002 },
    { -190, -56,  -1000 },
    { -194, -47,  -1041 },
    { -192, -39,  -1067 },
    { -190, -30,  -1091 },
    { -191, -22,  1109 },
    { -204, -17,  -1119 },
    { -226, -13,  -1138 },
    { -237, -13,  -1158 }
};

static void StageMonsyoBridge_SyncModelLighting(StageBridgeModel *model) {
    memcpy(&model->tint, &gGameState.state_field_2B0C, sizeof(model->tint));
    memcpy(&model->fog_color, &gGameState.state_field_007C, sizeof(model->fog_color));
}

static s32 StageMonsyoBridge_EncodeHandle(void *handle) {
    s32 bits = 0;
    size_t copy_len = sizeof(bits) < sizeof(handle) ? sizeof(bits) : sizeof(handle);

    memcpy(&bits, &handle, copy_len);
    return bits;
}

static void *StageMonsyoBridge_SegHandle(u32 seg_offset) {
    void *handle = NULL;
    size_t copy_len = sizeof(seg_offset) < sizeof(handle) ? sizeof(seg_offset) : sizeof(handle);

    memcpy(&handle, &seg_offset, copy_len);
    return handle;
}

static void *StageMonsyoBridge_FloatHandle(f32 val) {
    void *handle = NULL;
    size_t copy_len = sizeof(val) < sizeof(handle) ? sizeof(val) : sizeof(handle);

    memcpy(&handle, &val, copy_len);
    return handle;
}

static s32 StageMonsyoBridge_FloatBits(f32 val) {
    s32 bits = 0;

    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

void StageMonsyoBridge_Math_0053(void *node) {
    StageCrestWallActor *actor = node;
    StageCrestWallWork *work = actor->work;
    StageBridgeModel *model;
    StageBridgeHitbox *hitbox;
    StageBridgeHitboxVolume *volume;
    f32 offsets_y[3];
    void *collision;
    s32 idx;
    u16 mode_flags;

    offsets_y[0] = kCrestWallHitboxOffsetsY[0];
    offsets_y[1] = kCrestWallHitboxOffsetsY[1];
    offsets_y[2] = kCrestWallHitboxOffsetsY[2];

    if (WorldGen_Leaf_0134(0x100) != 0) {
        actor->cleanup_fn(actor);
        return;
    }

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    actor->main_model = model;
    if (model == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    WorldGen_Leaf_0036(actor, model);
    model->display_list_addr = CVL_SEG06_OFF_0349B8;
    model->segment_base = gGameState.state_field_2B14;
    model->tex_phys_addr = osVirtualToPhysical(&gStaticData_1414);
    model->flags |= 0x0900U;
    StageMonsyoBridge_SyncModelLighting(model);
    actor->flags |= 0x1000U;

    collision = WorldGen_Step_0104(StageMonsyoBridge_SegHandle(model->display_list_addr), model->segment_base, 1);
    model->collision = collision;
    actor->collision = collision;
    WorldGen_Step_0123(actor);

    hitbox = GfxVfx_Step_0008(model);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        mode_flags = hitbox->mode_flags;
        mode_flags = (u16)((mode_flags & 0xF9FFU) | 0x0200U);
        mode_flags = (u16)((mode_flags & 0xFFFCU) | 0x0003U);
        hitbox->active_flag = 1;
        hitbox->mode_flags = mode_flags;
        hitbox->kind = 2;
        hitbox->layer = 1;
        hitbox->health = 1000;

        for (idx = 0; idx < 3; idx++) {
            volume = GfxVfx_Step_0010(model, 1);
            GfxVfx_Leaf_0014(hitbox, volume, 2);
            volume->volume_flags = 0x4000U;
            volume->offset.x = 0.0f;
            volume->offset.y = offsets_y[idx];
            volume->offset.z = -250.0f;
            volume->half_width = 50.0f;
            volume->half_depth = 500.0f;
            volume->health = 1000;
        }
    }

    work->prev_cleanup = actor->cleanup_fn;
    actor->cleanup_fn = StageMonsyoBridge_Step_0057;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void *StageMonsyoBridge_Leaf_0054(void *node) {
    StageCrestWallActor *actor = node;
    StageBridgeModel *model = actor->main_model;
    s16 depth;
    u8 step;

    if (WorldGen_Step_0034(actor, &model->pos) != 0) {
        actor->cleanup_fn(actor);
        return NULL;
    }

    StageMonsyoBridge_SyncModelLighting(model);

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].ticks++;
    step = actor->state_slots[depth].step;

    switch (step) {
        case STAGE_CREST_WALL_WAIT_HIT:
            StageMonsyoBridge_Leaf_0055(actor);
            break;
        case STAGE_CREST_WALL_FADE_FALL:
            StageMonsyoBridge_Leaf_0056(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageMonsyoBridge_Leaf_0055(void *node) {
    StageCrestWallActor *actor = node;
    StageCrestWallWork *work = actor->work;
    StageBridgeModel *model = actor->main_model;
    StageBridgeHitbox *hitbox = work->hitbox;
    Vec3f spawn_pos;
    Vec3f scale_vec;
    void *sprite;
    f32 scale_val;
    u32 rand_u;
    s32 rand_s;
    s32 idx;

    if (hitbox->hit_flag == 0) {
        return;
    }

    WorldGen_Leaf_0133(0x100);
    Archive_Math_0176(0x127, &model->pos);
    GfxVfx_Step_0051(hitbox);
    work->fade_alpha = 0xFFFF;
    work->hitbox->flags &= 0xF9FFU;

    for (idx = 0; idx < 5; idx++) {
        spawn_pos.x = (f32)((f64)model->pos.x + 10.0);
        rand_u = (u32)CoreObj_Leaf_0102(10000);
        spawn_pos.y = (f32)(((f64)(f32)rand_u * 0.0001 * 15.0) + (f64)model->pos.y);
        rand_s = CoreObj_Leaf_0102(20000) - 10000;
        spawn_pos.z = (f32)(((f64)(f32)rand_s * 0.0001 * 30.0) + (f64)model->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
        if (sprite != NULL) {
            rand_u = (u32)CoreObj_Leaf_0102(10000);
            scale_val = (f32)(((f64)(f32)rand_u * 0.0001 * 0.5) + 0.3);
            scale_vec.x = scale_val;
            scale_vec.y = scale_val;
            scale_vec.z = scale_val;
            UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
            UiSprite_Step_0152(sprite, StageMonsyoBridge_Leaf_0096);
        }
    }

    model->tex_phys_addr = osVirtualToPhysical(&gStaticData_1415);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageMonsyoBridge_Leaf_0056(void *node) {
    StageCrestWallActor *actor = node;
    StageCrestWallWork *work = actor->work;
    StageBridgeModel *model = actor->main_model;
    f32 frame_rate = kFloatConst_0276;
    f64 frame_rate_d;
    s32 next_alpha;

    next_alpha = (s32)((f32)work->fade_alpha - (65535.0f / (frame_rate * 1.0f)));
    work->fade_alpha = next_alpha;
    if (next_alpha < 0) {
        model->type_flags |= CVL_FLAG_HIGH_BIT16;
        actor->cleanup_fn(actor);
        return;
    }

    frame_rate_d = (f64)kFloatConst_0276;
    work->fall_speed = (f32)((f64)work->fall_speed + ((10.0 / frame_rate_d) / frame_rate_d));
    model->pos.y -= work->fall_speed;
    model->tint.a = (u8)(work->fade_alpha >> 8);
}

s32 StageMonsyoBridge_Step_0057(void *node) {
    StageCrestWallActor *actor = node;
    StageCrestWallWork *work = actor->work;

    Flags_SetHighBit16(work->hitbox);
    WorldGen_Leaf_0125(actor);
    return work->prev_cleanup(actor);
}

void *StageMonsyoBridge_Leaf_0058(void *node) {
    StageBridgeSealActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    u8 step;

    actor->state_depth = depth;
    actor->state_slots[depth].ticks++;
    step = actor->state_slots[depth].step;

    switch (step) {
        case STAGE_BRIDGE_SEAL_ALLOC_WORK:
            StageMonsyoBridge_Leaf_0059(actor);
            break;
        case STAGE_BRIDGE_SEAL_INIT:
            StageMonsyoBridge_Math_0060(actor);
            break;
        case STAGE_BRIDGE_SEAL_RUN:
            StageMonsyoBridge_Step_0061(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageMonsyoBridge_Leaf_0059(void *node) {
    StageBridgeSealActor *actor = node;

    if (CoreObj_Step_0067(actor, 0, 0x54, 0) == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageMonsyoBridge_Math_0060(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeSpawnParam *param = actor->spawn_param;
    StageBridgeModel *main_model;
    StageBridgeModel *anim_model;
    StageBridgeModel *chain_model;
    StageBridgeModel *seal_model;
    StageBridgeHitbox *hitbox;
    void *sprite_handle;
    void *anim_track_a;
    void *anim_track_b;
    void *collision;
    u16 variant;
    u16 mode_flags;

    main_model = CoreObj_Math_0131(1, gWorkMem_0319);
    actor->main_model = main_model;
    if (main_model == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    WorldGen_Leaf_0036(actor, main_model);
    main_model->display_list_addr = CVL_SEG06_OFF_035338 | 0x40000000U;
    main_model->flags |= 0x0980U;
    main_model->segment_base = gGameState.state_field_2B14;

    variant = param->variant;
    if (variant == 2) {
        main_model->rot.y = 0x4000;
    } else if (variant == 1) {
        main_model->rot.y = -0x7800;
    } else {
        main_model->rot.y = 0x7800;
    }

    StageMonsyoBridge_SyncModelLighting(main_model);
    actor->flags |= 0x1000U;

    collision = WorldGen_Step_0104(StageMonsyoBridge_SegHandle(CVL_SEG06_OFF_035238), main_model->segment_base, 1);
    main_model->collision = collision;
    actor->collision = collision;
    WorldGen_Step_0123(actor);

    anim_model = CoreObj_Math_0131(0x10, gWorkMem_0319);
    actor->anim_model = anim_model;
    if (anim_model == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    work->anim_model = anim_model;
    anim_model->flags |= 0x0080U;
    anim_model->pos = main_model->pos;
    anim_model->rot = main_model->rot;

    chain_model = CoreObj_Math_0132(0x10, work->anim_model);
    work->chain_model = chain_model;
    if (chain_model == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    chain_model->display_list_addr = CVL_SEG06_OFF_02DB10 | 0x40000000U;
    chain_model->flags |= 0x0980U;
    chain_model->segment_base = gGameState.state_field_2B14;
    StageMonsyoBridge_SyncModelLighting(chain_model);

    seal_model = CoreObj_Math_0132(0x10, main_model);
    actor->seal_model = seal_model;
    if (seal_model == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    seal_model->type_flags |= CVL_FLAG_HIGH_BIT16;
    seal_model->display_list_addr = CVL_SEG06_OFF_02DFE8;
    seal_model->flags |= 0x0940U;
    seal_model->segment_base = gGameState.state_field_2B14;
    StageMonsyoBridge_SyncModelLighting(seal_model);

    sprite_handle = UiSprite_Step_0113(0, 0, &main_model->pos, 0x20000000);
    work->sprite_handle = sprite_handle;
    if (sprite_handle == NULL) {
        actor->cleanup_fn(actor);
        return;
    }

    anim_track_a = WorldGen_Leaf_0139(StageMonsyoBridge_SegHandle(CVL_SEG06_OFF_043F70), gWorkMem_0473);
    anim_track_b = WorldGen_Leaf_0139(StageMonsyoBridge_SegHandle(CVL_SEG06_OFF_043F00), gWorkMem_0473);
    CoreMath_Step_0043(&work->anim, 2, 0);
    CoreMath_Step_0049(
        &work->anim,
        StageMonsyoBridge_EncodeHandle(anim_track_a),
        anim_track_b,
        StageMonsyoBridge_FloatHandle(1.0f)
    );
    CoreMath_Step_0170(StageMonsyoBridge_EncodeHandle(&work->anim));
    CoreMath_Step_0139(&work->anim, work->anim_model->joint_data);

    hitbox = GfxVfx_Step_0012(chain_model, 1, 0x0D00);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        mode_flags = hitbox->mode_flags;
        mode_flags = (u16)((mode_flags & 0xF9FFU) | 0x0400U);
        mode_flags = (u16)((mode_flags & 0xFFFCU) | 0x0003U);
        hitbox->mode_flags = mode_flags;
        hitbox->angle_x = 0;
        hitbox->angle_y = 0;
        hitbox->angle_z = 0;
        hitbox->center.y = 200.0f;
        hitbox->center.x = 0.0f;
        hitbox->center.z = 0.0f;
        hitbox->radius = 75.0f;
        hitbox->kind = 0x4002U;
        hitbox->length = 1700.0f;
        hitbox->power = GfxVfx_Leaf_0060(10.0f);
        hitbox->health = 1000;
        hitbox->flags &= 0xFEFFU;
        work->prev_cleanup = actor->cleanup_fn;
        actor->cleanup_fn = StageMonsyoBridge_Step_0067;
    }

    work->fade_alpha = 0xFF;
    seal_model->tint.a = (u8)work->fade_alpha;
    work->state_flag = 0;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void *StageMonsyoBridge_Step_0061(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *main_model = actor->main_model;
    StageBridgeModel *chain_model = work->chain_model;
    s16 depth;
    u8 step;

    StageMonsyoBridge_SyncModelLighting(main_model);
    StageMonsyoBridge_SyncModelLighting(chain_model);

    if (work->sprite_handle != NULL) {
        if (PoolObject_ValidateActive(work->sprite_handle) == 0) {
            work->sprite_handle = NULL;
        }
    }

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].ticks++;
    step = actor->state_slots[depth].step;

    switch (step) {
        case STAGE_BRIDGE_SEAL_SUB_WAIT_TRIGGER:
            StageMonsyoBridge_Math_0062(actor);
            break;
        case STAGE_BRIDGE_SEAL_SUB_DELAY:
            StageMonsyoBridge_Leaf_0063(actor);
            break;
        case STAGE_BRIDGE_SEAL_SUB_CHARGE:
            StageMonsyoBridge_Leaf_0064(actor);
            break;
        case STAGE_BRIDGE_SEAL_SUB_ANIMATE:
            StageMonsyoBridge_Math_0065(actor);
            break;
        case STAGE_BRIDGE_SEAL_SUB_HOLD:
            StageMonsyoBridge_Leaf_0066(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageMonsyoBridge_Math_0062(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *main_model = actor->main_model;
    s32 volume;
    s32 pan;

    if (WorldGen_Step_0034(actor, &main_model->pos) != 0) {
        actor->cleanup_fn(actor);
        return;
    }

    if (gGameState.state_field_2B34 == 2 &&
        StageMonsyoBridge_Leaf_0104(actor->main_model, gGameState.state_field_2960, 200.0f) != 0) {
        Archive_Math_0171(
            &volume,
            &pan,
            StageMonsyoBridge_EncodeHandle(&main_model->pos),
            &sBridgeTriggerSfxRange
        );
        Archive_Math_0175(0x140, volume, pan);
        work->delay_timer = (s16)(s32)(kFloatConst_0276 / 2.0f);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0063(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *seal_model = actor->seal_model;

    work->delay_timer = (s16)(work->delay_timer - 1);
    if (work->delay_timer < 0) {
        if (WorldGen_Leaf_0134(8) == 0) {
            CoreObj_Step_0054(actor, 0x1E5);
        }
        WorldGen_Leaf_0133(0x10);
        seal_model->type_flags &= 0x7FFFU;
        work->step_timer = 8;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0064(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *main_model = actor->main_model;
    StageBridgeModel *seal_model = actor->seal_model;
    StageBridgeModel *chain_model = work->chain_model;
    StageBridgeParticleExtra *extra;
    Vec3f zero_pos;
    Vec3f zero_scale;
    void *particle;
    f32 life_f;
    u16 life_frames;

    if (work->step_timer == 0) {
        WorldGen_Leaf_0175();
        work->hitbox->flags |= 0x0100U;
        chain_model->render_mode_a = 1;
        chain_model->render_mode_b = 1;
        main_model->render_mode_a = 1;
        main_model->render_mode_b = 1;
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        return;
    }

    work->step_timer = (s16)(work->step_timer - 1);
    zero_pos.x = 0.0f;
    zero_pos.y = 0.0f;
    zero_pos.z = 0.0f;

    if (work->sprite_handle != NULL) {
        particle = UiSprite_Step_0114(0, 0x13, 0x13, &zero_pos, work->sprite_handle, 0x20800000);
        if (particle != NULL) {
            zero_scale.x = 0.0f;
            zero_scale.y = 0.0f;
            zero_scale.z = 0.0f;
            UiSprite_Math_0138(particle, &zero_scale, 0x8000);
            UiSprite_Step_0144(particle, 0xA08000BFU, 0x800);
            UiSprite_Step_0144(particle, 0xA00000BFU, 0x400);

            life_f = kFloatConst_0276 * 5.0f;
            if (life_f < 0.0f) {
                life_frames = 0xFFFFU;
            } else {
                life_frames = (u16)(u32)life_f;
            }
            UiSprite_Step_0148(particle, life_frames);

            extra = UiSprite_Step_0162(particle);
            if (extra != NULL) {
                extra->ref_handle = gWorkMem_0456;
                extra->state_val = 0;
                extra->target_model = chain_model;
                extra->offset.x = (f32)((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001 * 75.0);
                extra->offset.y = (f32)((((f64)(f32)(work->step_timer + 1) * 1700.0) / 8.0) + 200.0);
                extra->offset.z = (f32)((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001 * 75.0);
                UiSprite_Step_0152(particle, StageMonsyoBridge_Leaf_0098);
            } else {
                UiSprite_Step_0154(particle);
            }
        }
    }

    if ((work->step_timer & 1) != 0) {
        seal_model->display_list_addr = CVL_SEG06_OFF_02E0E8;
        sBridgeFlashLighting.override_color = gWorkMem_0410;
        WorldGen_Leaf_0173(&sBridgeFlashLighting, 1.0f);
    } else {
        seal_model->display_list_addr = CVL_SEG06_OFF_02DFE8;
        WorldGen_Leaf_0175();
    }
}

void StageMonsyoBridge_Math_0065(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *seal_model = actor->seal_model;
    StageBridgeModel *anim_model = work->anim_model;
    Vec3f sfx_pos;
    s16 next_alpha;

    if ((f64)work->fade_alpha > 0.0) {
        next_alpha = (s16)(work->fade_alpha - (s32)(255.0 / ((f64)kFloatConst_0276 * 0.1)));
        work->fade_alpha = next_alpha;
        if ((f64)next_alpha < 0.0) {
            seal_model->type_flags |= CVL_FLAG_HIGH_BIT16;
        } else {
            seal_model->tint.a = (u8)next_alpha;
        }
    }

    CoreMath_Step_0170(StageMonsyoBridge_EncodeHandle(&work->anim));
    CoreMath_Step_0139(&work->anim, work->anim_model->joint_data);

    if (CoreMath_Step_0039(&work->anim) == 8) {
        sfx_pos.x = (f32)((((f64)(f32)coss((u16)anim_model->rot.y) * 90.0) / 32768.0) + (f64)anim_model->pos.x);
        sfx_pos.y = anim_model->pos.y;
        sfx_pos.z = (f32)((f64)anim_model->pos.z - (((f64)(f32)sins((u16)anim_model->rot.y) * 90.0) / 32768.0));
        Archive_Math_0176(0x161, &sfx_pos);
    }

    if ((work->anim.flags & 0xE0U) != 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

s32 StageMonsyoBridge_Leaf_0066(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;
    StageBridgeModel *main_model = actor->main_model;

    if (WorldGen_Step_0034(actor, &main_model->pos) != 0) {
        actor->cleanup_fn(actor);
        return 0;
    }

    work->step_timer = (s16)(work->step_timer + 1);
    if ((f32)work->step_timer > (kFloatConst_0276 * 6.0f)) {
        work->hitbox->flags &= 0xFEFFU;
    }
    return 0;
}

void StageMonsyoBridge_Step_0067(void *node) {
    StageBridgeSealActor *actor = node;
    StageBridgeSealWork *work = actor->work;

    if (work->hitbox != NULL) {
        Flags_SetHighBit16(work->hitbox);
    }
    if (work->sprite_handle != NULL) {
        UiSprite_Step_0154(work->sprite_handle);
        work->sprite_handle = NULL;
    }
    WorldGen_Leaf_0125(actor);
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
    }
    work->prev_cleanup(actor);
}

void *StageMonsyoBridge_Leaf_0068(void *node) {
    StageSlideDoorActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    u8 step;

    actor->state_depth = depth;
    actor->state_slots[depth].ticks++;
    step = actor->state_slots[depth].step;

    switch (step) {
        case STAGE_SLIDE_DOOR_INIT:
            StageMonsyoBridge_Math_0069(actor);
            break;
        case STAGE_SLIDE_DOOR_WAIT_FLAG:
            StageMonsyoBridge_Leaf_0070(actor);
            break;
        case STAGE_SLIDE_DOOR_SLIDE:
            StageMonsyoBridge_Math_0071(actor);
            break;
        case STAGE_SLIDE_DOOR_IDLE:
            StageMonsyoBridge_Leaf_0072(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageMonsyoBridge_Math_0069(void *node) {
    StageSlideDoorActor *actor = node;
    StageBridgeModel *model;
    void *collision;

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    WorldGen_Leaf_0036(actor, model);
    model->display_list_addr = CVL_SEG06_OFF_035540;
    model->flags |= 0x0900U;
    model->segment_base = gGameState.state_field_2B14;
    StageMonsyoBridge_SyncModelLighting(model);
    actor->flags |= 0x1000U;

    collision = WorldGen_Step_0104(StageMonsyoBridge_SegHandle(model->display_list_addr), model->segment_base, 1);
    model->collision = collision;
    actor->collision = collision;
    WorldGen_Step_0123(actor);

    actor->main_model = model;
    actor->dust_timer = 0;
    actor->slide_speed = 0.0f;
    actor->target_x = (f32)((f64)model->pos.x + 20.0);
    actor->prev_cleanup = actor->cleanup_fn;
    actor->cleanup_fn = StageMonsyoBridge_Step_0073;
    WorldGen_Leaf_0039(actor);

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x29) != 0) {
        model->pos.x = -190.0f;
        model->pos.z = -1017.0f;
        CoreObj_Leaf_0044(actor->state_slots, &actor->state_depth, STAGE_SLIDE_DOOR_IDLE);
        return;
    }

    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageMonsyoBridge_Leaf_0070(void *node) {
    StageSlideDoorActor *actor = node;
    StageBridgeModel *model = actor->main_model;
    s32 handle;

    StageMonsyoBridge_SyncModelLighting(model);
    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x29) != 0) {
        handle = Archive_Step_0209(0x29E, &model->pos);
        actor->sound_handle = handle;
        if (Archive_Step_0220(handle) != 0) {
            Archive_Math_0214(actor->sound_handle, StageMonsyoBridge_FloatBits(20.0f), StageMonsyoBridge_FloatBits(400.0f));
            Archive_Math_0215(actor->sound_handle, StageMonsyoBridge_FloatBits(2.0f), 0);
        }
        Archive_Step_0184(0x126);
        Archive_Step_0184(0x127);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageMonsyoBridge_Math_0071(void *node) {
    StageSlideDoorActor *actor = node;
    StageBridgeModel *model = actor->main_model;
    Vec3f spawn_pos;
    Vec3f scale_vec;
    void *sprite;
    f64 frame_rate;
    f32 scale_val;
    u32 rand_u;
    s32 rand_s;
    s32 idx;

    StageMonsyoBridge_SyncModelLighting(model);
    model->pos.x += actor->slide_speed;
    model->pos.z -= actor->slide_speed;

    if (model->pos.x > actor->target_x) {
        model->pos.x = actor->target_x;
        if (Archive_Step_0220(actor->sound_handle) != 0) {
            Archive_Step_0211(actor->sound_handle);
            actor->sound_handle = 0;
            Archive_Math_0175(0x29E, 0, 0);
        }
        Archive_Math_0176(0x27D, &model->pos);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
        return;
    }

    frame_rate = (f64)kFloatConst_0276;
    if ((f64)actor->slide_speed < (20.0 / (2.5 * frame_rate))) {
        actor->slide_speed = (f32)((f64)actor->slide_speed + (0.5 / frame_rate));
    }

    actor->dust_timer = (s16)(actor->dust_timer + 1);
    if ((actor->dust_timer % 10) == 0) {
        for (idx = 0; idx < 12; idx++) {
            rand_u = (u32)CoreObj_Leaf_0102(10000);
            spawn_pos.x = (f32)(((f64)(f32)rand_u * 0.0001 * 5.0) + (f64)kSlideDoorDustPoints[idx].x);
            rand_s = CoreObj_Leaf_0102(20000) - 10000;
            spawn_pos.y = (f32)(((f64)(f32)rand_s * 0.0001 * 10.0) + (f64)kSlideDoorDustPoints[idx].y);
            rand_u = (u32)CoreObj_Leaf_0102(10000);
            spawn_pos.z = (f32)((f64)kSlideDoorDustPoints[idx].z - ((f64)(f32)rand_u * 0.0001 * 5.0));

            sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
            if (sprite != NULL) {
                rand_u = (u32)CoreObj_Leaf_0102(10000);
                scale_val = (f32)(((f64)(f32)rand_u * 0.0001 * 0.5) + 0.3);
                scale_vec.x = scale_val;
                scale_vec.y = scale_val;
                scale_vec.z = scale_val;
                UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
                UiSprite_Step_0152(sprite, StageMonsyoBridge_Leaf_0096);
            }
        }
    }

    if (Archive_Step_0220(actor->sound_handle) != 0) {
        Archive_Step_0218(actor->sound_handle, &model->pos);
    }
}

void StageMonsyoBridge_Leaf_0072(void *node) {
    StageSlideDoorActor *actor = node;
    StageBridgeModel *model = actor->main_model;

    StageMonsyoBridge_SyncModelLighting(model);
    if (WorldGen_Step_0034(actor, &actor->spawn_param->pos) != 0) {
        actor->cleanup_fn(actor);
    }
}

s32 StageMonsyoBridge_Step_0073(void *node) {
    StageSlideDoorActor *actor = node;

    WorldGen_Leaf_0125(actor);
    return actor->prev_cleanup(actor);
}

void *StageMonsyoBridge_Leaf_0074(void *node) {
    StageDrawbridgeActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);
    u8 step;

    actor->state_depth = depth;
    actor->state_slots[depth].ticks++;
    step = actor->state_slots[depth].step;

    switch (step) {
        case STAGE_DRAWBRIDGE_STEP_INIT:
            StageMonsyoBridge_Math_0075(actor);
            break;
        case STAGE_DRAWBRIDGE_STEP_1:
            StageMonsyoBridge_Leaf_0076(actor);
            break;
        case STAGE_DRAWBRIDGE_STEP_2:
            StageMonsyoBridge_Math_0077(actor);
            break;
        case STAGE_DRAWBRIDGE_STEP_3:
            StageMonsyoBridge_Math_0078(actor);
            break;
        case STAGE_DRAWBRIDGE_STEP_4:
            StageMonsyoBridge_Math_0079(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageMonsyoBridge_Math_0075(void *node) {
    StageDrawbridgeActor *actor = node;
    StageBridgeSpawnParam *param = actor->spawn_param;
    StageBridgeModel *model;
    void *collision;

    model = CoreObj_Math_0131(1, gWorkMem_0319);
    WorldGen_Leaf_0036(actor, model);
    model->display_list_addr = CVL_SEG06_OFF_0346F0;
    model->flags |= 0x0900U;
    model->segment_base = gGameState.state_field_2B14;
    StageMonsyoBridge_SyncModelLighting(model);
    actor->flags |= 0x1000U;

    collision = WorldGen_Step_0104(StageMonsyoBridge_SegHandle(model->display_list_addr), model->segment_base, 1);
    model->collision = collision;
    actor->collision = collision;
    WorldGen_Step_0123(actor);

    actor->main_model = model;
    if (param->variant == 1) {
        actor->rise_speed = 0.0f;
    } else {
        actor->rise_speed = 0.1f;
    }

    actor->rise_timer = 0;
    actor->target_y = (f32)((f64)model->pos.y + 50.0);
    actor->prev_cleanup = actor->cleanup_fn;
    actor->cleanup_fn = StageMonsyoBridge_Step_0080;
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}
