/*
 * Stage 37 rail-trolley generator, minecart motion, collision, hitbox,
 * spark/smoke VFX, and reversible rail-lift controller logic.
 */

#include "game_api.h"
#include "stages/stage_torch_generator_core.h"

static const Vec3f kTrolleyStartPos = { -248.5f, 220.0f, 770.0f };
static const Vec3f kTrolleyTargetPos = { -248.5f, -76.0f, 171.0f };
static const Vec3f kLiftForwardTarget = { 430.0f, -25.0f, 130.0f };
static const Vec3f kLiftWrapPos = { 430.0f, -397.0f, -607.0f };

static const u32 kTrolleySoundIds[2] = { 0x037BU, 0x037CU };
static const u32 kLiftSoundIds[2] = { 0x037BU, 0x037CU };
static const s16 kSignChoices[2] = { 1, -1 };

static void StageTorch_ComputeBurstPos(const Vec3f *origin, Vec3f *out_pos) {
    u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
    s16 sign_x = kSignChoices[CoreObj_Leaf_0102(2)];
    u16 rand_y;
    u16 rand_z;
    s16 sign_z;

    out_pos->x = (f32)(((f64)sign_x * (((f64)(f32)rand_x * 0.0001) * 18.0)) + (f64)origin->x);
    rand_y = (u16)CoreObj_Leaf_0102(10000);
    out_pos->y = (f32)((((f64)(f32)rand_y * 0.0001) * 30.0) + (f64)origin->y);
    rand_z = (u16)CoreObj_Leaf_0102(10000);
    sign_z = kSignChoices[CoreObj_Leaf_0102(2)];
    out_pos->z = (f32)(((f64)sign_z * (((f64)(f32)rand_z * 0.0001) * 18.0)) + (f64)origin->z);
}

void *StageTorchGenerator_Leaf_0001(void *node) {
    StageTorchGeneratorActor *gen = node;
    s16 depth = (s16)(gen->state_depth + 1);

    gen->state_depth = depth;
    gen->state_slots[depth].tick++;
    switch (gen->state_slots[depth].state) {
        case STAGE_TORCH_GEN_STATE_INIT:
            StageTorchGenerator_Step_0002(gen);
            break;
        case STAGE_TORCH_GEN_STATE_RUN:
            StageTorchGenerator_Step_0003(gen);
            break;
        default:
            break;
    }
    gen->state_depth--;
    return NULL;
}

void StageTorchGenerator_Step_0002(void *node) {
    StageTorchGeneratorActor *gen = node;
    u32 difficulty_bits = (u32)gGameState.state_field_2858;

    if ((difficulty_bits & 0x10U) != 0U) {
        gen->spawn_interval = 0x10EU;
    } else if ((difficulty_bits & 0x20U) != 0U) {
        gen->spawn_interval = 0xD2U;
    } else if ((difficulty_bits & 0x40U) != 0U) {
        gen->spawn_interval = 0xB4U;
    }

    gen->spawn_timer = (u32)((s32)(u16)gGameState.state_field_052C % (s32)gen->spawn_interval);
    WorldGen_Leaf_0039(gen);
    CoreObj_Leaf_0039(&gen->state_slots[0], &gen->state_depth);
}

void StageTorchGenerator_Step_0003(void *node) {
    StageTorchGeneratorActor *gen = node;

    if (WorldGen_Step_0034(gen, &gen->spawn_data->pos) != 0) {
        gen->destroy(gen);
        return;
    }

    gen->spawn_timer %= (u32)gen->spawn_interval;
    if (gen->spawn_timer == 0U) {
        void *parent = NULL;
        StageTorchTrolleyActor *child;

        memcpy(&parent, &gWorkMem_0449,
               sizeof(gWorkMem_0449) < sizeof(parent) ? sizeof(gWorkMem_0449) : sizeof(parent));
        child = ObjectNode_CreateChild(parent, 0x267);
        if (child != NULL) {
            StageTorchSpawnData *spawn = CoreObj_Step_0067(child, 0, 0x20, 0xF);

            if ((spawn != NULL) && (gen->room_set != NULL)) {
                spawn->flags |= 0x2000U;
                spawn->variant_id = gen->spawn_index;
                gen->spawn_index++;
                child->room_set = gen->room_set;
            }
        }
    }
    gen->spawn_timer++;
}

void *StageTorchGenerator_Leaf_0004(void *node) {
    StageTorchTrolleyActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->state_slots[depth].tick++;
    switch (actor->state_slots[depth].state) {
        case STAGE_TORCH_TROLLEY_STATE_INIT:
            StageTorchGenerator_Math_0005(actor);
            break;
        case STAGE_TORCH_TROLLEY_STATE_UPDATE:
            (void)StageTorchGenerator_Math_0006(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;
    return NULL;
}

void StageTorchGenerator_Math_0005(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchSpawnData *spawn = actor->spawn_data;
    StageTorchTrolleyWork *work;
    StageTorchModel *model;
    void *dlist_ptr = NULL;
    u32 dlist_seg = CVL_SEG06_OFF_021068;
    u32 sound_id;

    work = CoreObj_Step_0067(actor, 0, 0x34, 0);
    if (work == NULL) {
        actor->destroy(actor);
        return;
    }

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy(actor);
        return;
    }

    memcpy(&dlist_ptr, &dlist_seg,
           sizeof(dlist_seg) < sizeof(dlist_ptr) ? sizeof(dlist_seg) : sizeof(dlist_ptr));
    model->flags |= 0x800U;
    model->dlist = dlist_ptr;
    model->flags |= 0x100U;
    model->asset_id = gGameState.state_field_2B14;
    model->mesh_handle = WorldGen_Step_0104(dlist_ptr, gGameState.state_field_2B14, 1);
    memcpy(&model->color_18, &gGameState.state_field_2B0C, sizeof(model->color_18));
    memcpy(&model->color_24, &gGameState.state_field_007C, sizeof(model->color_24));
    model->pos = kTrolleyStartPos;

    actor->flags |= 0x1000U;
    actor->col_mesh = WorldGen_Step_0103(model->dlist, model->asset_id);
    WorldGen_Step_0123(actor);
    actor->flags |= 0x800U;
    actor->collide_cb = StageTorchGenerator_Step_0011;
    WorldGen_Leaf_0159(model, &work->prev_pos);

    if (StageTorchGenerator_Leaf_0010(actor) == 0) {
        actor->destroy(actor);
        return;
    }

    work->orig_destroy = actor->destroy;
    actor->destroy = StageTorchGenerator_Step_0012;

    sound_id = kTrolleySoundIds[spawn->variant_id & 1U];
    if (Archive_Step_0220(work->sound_handle) == 0) {
        work->sound_handle = Archive_Step_0209((u16)sound_id, &model->pos);
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Math_0214(work->sound_handle, 10.0f, 300.0f);
            Archive_Math_0215(work->sound_handle, 2.0f, 0.0f);
            Archive_Step_0213(work->sound_handle, 1);
        }
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void *StageTorchGenerator_Math_0006(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchTrolleyWork *work = actor->work;
    StageTorchModel *model = actor->model;
    u32 *player_flags_ptr = NULL;
    s16 depth;
    u8 touch_any;
    u8 touch_player;

    if (WorldGen_Step_0034(actor, &model->pos) != 0) {
        actor->destroy(actor);
        return NULL;
    }

    memcpy(&model->color_18, &gGameState.state_field_2B0C, sizeof(model->color_18));
    memcpy(&model->color_24, &gGameState.state_field_007C, sizeof(model->color_24));
    WorldGen_Leaf_0159(model, &work->prev_pos);

    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_slots[depth].tick++;
    switch (actor->state_slots[depth].state) {
        case STAGE_TORCH_TROLLEY_SUB_MOVE:
            StageTorchGenerator_Math_0007(actor);
            break;
        case STAGE_TORCH_TROLLEY_SUB_BURN:
            StageTorchGenerator_Math_0008(actor);
            break;
        case STAGE_TORCH_TROLLEY_SUB_EXPLODE:
            StageTorchGenerator_Leaf_0009(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;

    memcpy(&player_flags_ptr, &gGameState.state_field_2964,
           sizeof(gGameState.state_field_2964) < sizeof(player_flags_ptr)
               ? sizeof(gGameState.state_field_2964)
               : sizeof(player_flags_ptr));
    if ((work->touch_player == 1U) && ((work->prev_player_flags & 0x2800U) == 0U) &&
        ((*player_flags_ptr & 0x2800U) != 0U)) {
        StageTorchPlayerCarrier *carrier = NULL;

        memcpy(&carrier, &gGameState.state_field_2968,
               sizeof(gGameState.state_field_2968) < sizeof(carrier)
                   ? sizeof(gGameState.state_field_2968)
                   : sizeof(carrier));
        carrier->pos.x += model->pos.x - work->prev_pos.x;
        carrier->pos.y += model->pos.y - work->prev_pos.y;
        carrier->pos.z += model->pos.z - work->prev_pos.z;
    }

    if (work->hitbox->hit_triggered != 0U) {
        s16 sign = kSignChoices[CoreObj_Leaf_0102(2)];

        gGameState.state_field_2AEC = (s16)((sign << 12) + 0x4000);
        gWorkMem_0469 = work->hitbox->damage;
        gGameState.state_field_2AF0 = 4.0f;
        gGameState.state_field_2AF4 = 2.0f;
    }

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &model->pos);
    }

    memcpy(&player_flags_ptr, &gGameState.state_field_2964,
           sizeof(gGameState.state_field_2964) < sizeof(player_flags_ptr)
               ? sizeof(gGameState.state_field_2964)
               : sizeof(player_flags_ptr));
    touch_any = work->touch_any;
    touch_player = work->touch_player;
    work->touch_any = 0U;
    work->touch_player = 0U;
    work->prev_touch_any = touch_any;
    work->prev_touch_player = touch_player;
    work->prev_player_flags = (u16)(*player_flags_ptr);
    return NULL;
}

void StageTorchGenerator_Math_0007(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchModel *model = actor->model;
    StageTorchTrolleyWork *work = actor->work;
    Vec3f delta;
    f32 dist;

    delta.x = kTrolleyTargetPos.x - model->pos.x;
    delta.y = kTrolleyTargetPos.y - model->pos.y;
    delta.z = kTrolleyTargetPos.z - model->pos.z;
    dist = __osSdkHelper_118((delta.z * delta.z) + ((delta.x * delta.x) + (delta.y * delta.y)));

    if ((f64)dist > 1.0) {
        s32 is_visible = 0;

        model->pos.x += (delta.x / dist) * work->move_speed;
        model->pos.y += (delta.y / dist) * work->move_speed;
        model->pos.z += (delta.z / dist) * work->move_speed;
        work->move_speed = 2.0f;

        if (WorldGen_Leaf_0011(&model->pos) == 0) {
            is_visible = 1;
        }

        if ((CoreObj_Leaf_0102(12) == 0) && (is_visible == 1)) {
            u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
            s16 sign_x = kSignChoices[CoreObj_Leaf_0102(2)];
            Vec3f fx_vec;
            void *fx;

            fx_vec.x = (f32)(((f64)sign_x * (3.0 + (((f64)(f32)rand_x * 0.0001) * 4.0))) +
                             (f64)model->pos.x);
            fx_vec.y = (f32)((f64)model->pos.y - 7.0);
            fx_vec.z = (f32)((f64)model->pos.z - 16.0);
            fx = UiSprite_Step_0114(0, 0x1B, 0x1B, &fx_vec, 0, 0x20000000);
            if (fx != NULL) {
                fx_vec.x = 0.0599999987f;
                fx_vec.y = 0.100000001f;
                fx_vec.z = 0.0599999987f;
                UiSprite_Math_0138(fx, &fx_vec, 0x8000);
                UiSprite_Step_0150(fx, 1);
                UiSprite_Step_0144(fx, (s32)0xFF8040FFU, 0x800);
            }
        }

        if ((CoreObj_Leaf_0102(6) == 0) && (is_visible == 1)) {
            u16 rand_x = (u16)CoreObj_Leaf_0102(10000);
            s16 sign_x = kSignChoices[CoreObj_Leaf_0102(2)];
            Vec3f fx_vec;
            void *fx;

            fx_vec.x = (f32)(((f64)sign_x * (((f64)(f32)rand_x * 0.0001) * 6.0)) +
                             (f64)model->pos.x);
            fx_vec.y = model->pos.y;
            fx_vec.z = model->pos.z;
            fx = UiSprite_Step_0114(0, 0x1E, 0x1E, &fx_vec, 0, 0x20000000);
            if (fx != NULL) {
                fx_vec.x = 0.300000012f;
                fx_vec.y = 0.300000012f;
                fx_vec.z = 0.300000012f;
                UiSprite_Math_0138(fx, &fx_vec, 0x8000);
                UiSprite_Step_0144(fx, (s32)0xC08040FFU, 0x800);
            }
        }
    } else {
        StageTorchHitbox *hitbox = work->hitbox;

        model->pos = kTrolleyTargetPos;
        hitbox->hit_type = 4U;
        hitbox->flags = (u16)((hitbox->flags & 0xF9FFU) | 0x400U);
        hitbox->angle_x = 0x4000;
        hitbox->angle_y = 0;
        hitbox->angle_z = 0;
        hitbox->offset_x = 0.0f;
        hitbox->offset_y = 80.0f;
        hitbox->offset_z = -300.0f;
        hitbox->half_length = 560.0f;
        hitbox->half_width = 200.0f;
        hitbox->damage = (s16)(2.0 * (f64)hitbox->damage);

        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Step_0211(work->sound_handle);
            work->sound_handle = 0;
        }
        Archive_Math_0176(0x196, &model->pos);
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageTorchGenerator_Math_0008(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchTrolleyWork *work = actor->work;
    StageTorchModel *model = actor->model;
    s32 is_visible = 0;
    s32 frame_parity;

    if (WorldGen_Leaf_0011(&model->pos) == 0) {
        is_visible = 1;
    }

    frame_parity = (s32)((u16)gWorkMem_0421) % 2;
    if ((frame_parity == 0) && (is_visible == 1)) {
        Vec3f fx_vec;
        void *fx;

        StageTorch_ComputeBurstPos(&model->pos, &fx_vec);
        fx = UiSprite_Step_0114(0, 0x1A, 0x1A, &fx_vec, 0, 0x20000000);
        if (fx != NULL) {
            fx_vec.x = 0.300000012f;
            fx_vec.y = 0.300000012f;
            fx_vec.z = 0.300000012f;
            UiSprite_Math_0138(fx, &fx_vec, 0x8000);
            UiSprite_Step_0109(fx, 0x10000000, 0x80);
        }
        frame_parity = (s32)((u16)gWorkMem_0421) % 2;
    }

    if ((frame_parity == 1) && (is_visible == 1)) {
        Vec3f fx_vec;
        void *fx;

        StageTorch_ComputeBurstPos(&model->pos, &fx_vec);
        fx = UiSprite_Step_0114(0, 0x1E, 0x1E, &fx_vec, 0, 0x20000000);
        if (fx != NULL) {
            fx_vec.x = 0.400000006f;
            fx_vec.y = 0.400000006f;
            fx_vec.z = 0.400000006f;
            UiSprite_Math_0138(fx, &fx_vec, 0x8000);
            UiSprite_Step_0144(fx, 0x404040FF, 0x800);
        }
        frame_parity = (s32)((u16)gWorkMem_0421) % 2;
    }

    if (frame_parity == 0) {
        model->rot.x = (s16)CoreObj_Leaf_0102(0x100);
        model->rot.y = (s16)CoreObj_Leaf_0102(0x100);
        model->rot.z = (s16)CoreObj_Leaf_0102(0x100);
    }

    work->wait_timer = (work->wait_timer + 1U) % 36U;
    if (work->wait_timer == 0U) {
        CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
    }
}

void StageTorchGenerator_Leaf_0009(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchModel *model = actor->model;
    u32 idx;

    for (idx = 0U; idx < 3U; idx++) {
        Vec3f fx_vec;
        void *fx;

        StageTorch_ComputeBurstPos(&model->pos, &fx_vec);
        fx = UiSprite_Step_0114(0, 0x1A, 0x1A, &fx_vec, 0, 0x20000000);
        if (fx != NULL) {
            fx_vec.x = 0.300000012f;
            fx_vec.y = 0.300000012f;
            fx_vec.z = 0.300000012f;
            UiSprite_Math_0138(fx, &fx_vec, 0x8000);
            UiSprite_Step_0109(fx, 0x10000000, 0x80);
        }
    }

    for (idx = 0U; idx < 3U; idx++) {
        Vec3f fx_vec;
        void *fx;

        StageTorch_ComputeBurstPos(&model->pos, &fx_vec);
        fx = UiSprite_Step_0114(0, 0x1E, 0x1E, &fx_vec, 0, 0x20000000);
        if (fx != NULL) {
            fx_vec.x = 0.400000006f;
            fx_vec.y = 0.400000006f;
            fx_vec.z = 0.400000006f;
            UiSprite_Math_0138(fx, &fx_vec, 0x8000);
            UiSprite_Step_0144(fx, 0x404040FF, 0x800);
        }
    }

    actor->destroy(actor);
}

s32 StageTorchGenerator_Leaf_0010(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchTrolleyWork *work = actor->work;
    StageTorchHitbox *hitbox;
    s32 damage = 0;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        damage = GfxVfx_Leaf_0060(10.0f);
    } else if ((gWorkMem_0432 & 0x20U) != 0U) {
        damage = GfxVfx_Leaf_0060(20.0f);
    } else if ((gWorkMem_0432 & 0x40U) != 0U) {
        damage = GfxVfx_Leaf_0060(40.0f);
    }

    hitbox = GfxVfx_Step_0012(actor->model, 1, 0x100);
    if (hitbox == NULL) {
        return 0;
    }

    work->hitbox = hitbox;
    hitbox->flags = (u16)((hitbox->flags & 0xF9FFU) | 0x400U);
    hitbox->damage = (s16)damage;
    hitbox->hit_type = 0x2000U;
    hitbox->angle_x = 0;
    hitbox->angle_y = 0;
    hitbox->angle_z = 0x4000;
    hitbox->offset_x = 120.0f;
    hitbox->offset_y = 30.0f;
    hitbox->offset_z = -160.0f;
    hitbox->half_length = 240.0f;
    hitbox->half_width = 80.0f;
    return 1;
}

s32 StageTorchGenerator_Step_0011(void *node, void *other) {
    StageTorchTrolleyActor *actor = node;
    StageTorchTrolleyWork *work = actor->work;
    void *player_tag = &gWorkMem_0115;

    work->touch_any = 1U;
    if (other == player_tag) {
        work->touch_player = 1U;
    }
    WorldGen_Leaf_0157(actor->model, other, &work->prev_pos);
    return 0;
}

void StageTorchGenerator_Step_0012(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchTrolleyWork *work = actor->work;

    if (work->hitbox != NULL) {
        Flags_SetHighBit16(work->hitbox);
    }
    WorldGen_Leaf_0125(actor);
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }
    actor->collide_cb = NULL;
    actor->flags &= 0xF7FFU;
    work->orig_destroy(actor);
}

void StageTorchGenerator_Leaf_0013(s32 unused_param) {
    (void)unused_param;
}

void *StageTorchGenerator_Leaf_0014(void *node) {
    StageTorchTrolleyActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->state_slots[depth].tick++;
    switch (actor->state_slots[depth].state) {
        case STAGE_TORCH_LIFT_STATE_INIT:
            StageTorchGenerator_Step_0015(actor);
            break;
        case STAGE_TORCH_LIFT_STATE_UPDATE:
            StageTorchGenerator_Math_0016(actor);
            break;
        default:
            break;
    }
    actor->state_depth--;
    return NULL;
}

void StageTorchGenerator_Step_0015(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchSpawnData *spawn = actor->spawn_data;
    StageTorchLiftWork *work;
    StageTorchModel *model;
    void *dlist_ptr = NULL;
    u32 dlist_seg = CVL_SEG06_OFF_01CA28;
    u32 sound_id;

    work = CoreObj_Step_0067(actor, 0, 0x38, 0);
    if (work == NULL) {
        actor->destroy(actor);
        return;
    }

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->destroy(actor);
        return;
    }

    memcpy(&dlist_ptr, &dlist_seg,
           sizeof(dlist_seg) < sizeof(dlist_ptr) ? sizeof(dlist_seg) : sizeof(dlist_ptr));
    model->flags |= 0x800U;
    model->dlist = dlist_ptr;
    model->flags |= 0x100U;
    model->asset_id = (s32)gWorkMem_0473;
    model->mesh_handle = WorldGen_Step_0104(dlist_ptr, (s32)gWorkMem_0473, 1);
    memcpy(&model->color_18, &gGameState.state_field_2B0C, sizeof(model->color_18));
    memcpy(&model->color_24, &gGameState.state_field_007C, sizeof(model->color_24));
    WorldGen_Leaf_0036(actor, model);

    actor->flags |= 0x1000U;
    actor->col_mesh = WorldGen_Step_0103(model->dlist, model->asset_id);
    WorldGen_Step_0123(actor);
    actor->flags |= 0x800U;
    actor->collide_cb = StageTorchGenerator_Step_0021;

    if (StageTorchGenerator_Leaf_0020(actor) == 0) {
        actor->destroy(actor);
        return;
    }

    work->orig_destroy = actor->destroy;
    actor->destroy = StageTorchGenerator_Step_0022;
    WorldGen_Leaf_0159(model, &work->prev_pos);

    sound_id = kLiftSoundIds[spawn->variant_id & 1U];
    work->sound_handle = Archive_Step_0209((u16)sound_id, &model->pos);
    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Math_0214(work->sound_handle, 10.0f, 300.0f);
        Archive_Math_0215(work->sound_handle, 2.0f, 0.0f);
        Archive_Step_0213(work->sound_handle, 1);
    }

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots[0], &actor->state_depth);
}

void StageTorchGenerator_Math_0016(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchLiftWork *work = actor->work;
    StageTorchModel *model = actor->model;
    s32 is_visible = 0;
    u32 *flags_ptr = NULL;
    u8 touch_any;
    u8 touch_player;

    if (WorldGen_Step_0034(actor, &model->pos) != 0) {
        actor->destroy(actor);
        return;
    }

    memcpy(&model->color_18, &gGameState.state_field_2B0C, sizeof(model->color_18));
    memcpy(&model->color_24, &gGameState.state_field_007C, sizeof(model->color_24));
    WorldGen_Leaf_0159(model, &work->prev_pos);

    if (WorldGen_Leaf_0011(&model->pos) == 0) {
        is_visible = 1;
    }

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x224) != 0) {
        if (work->velocity < 0.600000024f) {
            work->velocity += 0.00999999978f;
            if ((f64)work->velocity < 0.0) {
                work->move_state = 2;
            } else {
                work->move_state = 3;
            }
        } else {
            work->velocity = 0.600000024f;
            work->move_state = 0;
        }
    } else {
        if (-0.800000012f < work->velocity) {
            work->velocity -= 0.00999999978f;
            if ((f64)work->velocity > 0.0) {
                work->move_state = 2;
            } else {
                work->move_state = 3;
            }
        } else {
            work->velocity = -0.800000012f;
            work->move_state = 1;
        }
    }

    if ((f64)work->velocity > 0.0) {
        (void)StageTorchGenerator_Math_0017(actor);
    } else {
        (void)StageTorchGenerator_Math_0018(actor);
    }

    if (is_visible == 1) {
        StageTorchGenerator_Leaf_0019(actor);
    }

    if ((work->touch_player == 1U) && ((work->prev_player_flags & 0x2000U) == 0U)) {
        u32 *player_flags_ptr = NULL;

        memcpy(&player_flags_ptr, &gGameState.state_field_2964,
               sizeof(gGameState.state_field_2964) < sizeof(player_flags_ptr)
                   ? sizeof(gGameState.state_field_2964)
                   : sizeof(player_flags_ptr));
        if ((*player_flags_ptr & 0x2000U) != 0U) {
            StageTorchPlayerCarrier *carrier = NULL;

            memcpy(&carrier, &gGameState.state_field_2968,
                   sizeof(gGameState.state_field_2968) < sizeof(carrier)
                       ? sizeof(gGameState.state_field_2968)
                       : sizeof(carrier));
            carrier->pos.x += model->pos.x - work->prev_pos.x;
            carrier->pos.y += model->pos.y - work->prev_pos.y;
            carrier->pos.z += model->pos.z - work->prev_pos.z;
        }
    }

    if (work->hitbox->hit_triggered != 0U) {
        s16 sign = kSignChoices[CoreObj_Leaf_0102(2)];

        gGameState.state_field_2AEC = (s16)((sign << 13) + 0x4000);
        gWorkMem_0469 = work->hitbox->damage;
        gGameState.state_field_2AF0 = 1.60000002f;
        gGameState.state_field_2AF4 = 1.60000002f;
    }

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0218(work->sound_handle, &model->pos);
    }

    memcpy(&flags_ptr, &gWorkMem_0461,
           sizeof(gWorkMem_0461) < sizeof(flags_ptr) ? sizeof(gWorkMem_0461) : sizeof(flags_ptr));
    touch_any = work->touch_any;
    touch_player = work->touch_player;
    work->touch_any = 0U;
    work->touch_player = 0U;
    work->prev_touch_any = touch_any;
    work->prev_touch_player = touch_player;
    work->prev_player_flags = (u16)(*flags_ptr);
}

s32 StageTorchGenerator_Math_0017(void *node) {
    StageTorchTrolleyActor *actor = node;
    StageTorchLiftWork *work = actor->work;
    StageTorchModel *model = actor->model;
    Vec3f delta;
    f32 dist;

    delta.x = kLiftForwardTarget.x - model->pos.x;
    delta.y = kLiftForwardTarget.y - model->pos.y;
    delta.z = kLiftForwardTarget.z - model->pos.z;
    dist = __osSdkHelper_118((delta.z * delta.z) + ((delta.x * delta.x) + (delta.y * delta.y)));

    if ((f64)dist > 1.0) {
        f32 speed = (work->velocity < 0.0f) ? -work->velocity : work->velocity;

        model->pos.x += speed * (delta.x / dist);
        model->pos.y += speed * (delta.y / dist);
        model->pos.z += speed * (delta.z / dist);
        return 0;
    }

    model->pos = kLiftWrapPos;
    return 0;
}
