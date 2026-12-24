/*
 * Crystal puzzle stage destructible crystal actors, item drops, shatter VFX,
 * and camera/distance visibility checks.
 */

#include "game_api.h"
#include "stages/stage_crystal_puzzle_beta.h"

/* Overlay-local parent figure slot used when instantiating crystal models. */
static void *sCrystalFigureParent = NULL;

/* Save-flag indices for standard stop crystals indexed by variant. */
static const u16 kCrystalStopFlagIds[6] = {
    0x01AFU, 0x01B0U, 0x01B1U, 0x01B2U, 0x01B3U, 0x01B4U,
};

/* Random item ID table sampled when a multi-drop crystal shatters. */
static const u16 kCrystalRandomDropIds[14] = {
    0x0002U, 0x0003U, 0x0007U, 0x0008U, 0x0009U, 0x000AU, 0x000BU,
    0x000DU, 0x000EU, 0x000FU, 0x0010U, 0x001BU, 0x001CU, 0x001DU,
};

/* Item-drop specifications for keyed crystals indexed by spawn variant. */
static const CrystalDropSpec kCrystalDropSpecs[9] = {
    { 0x0009U, 0x0003U, 0x000001A9, 0x4001U, 0U },
    { 0x0009U, 0x000FU, 0x000001AA, 0x4001U, 0U },
    { 0x0009U, 0x0003U, 0x000001AB, 0x4001U, 0U },
    { 0x0009U, 0x001BU, 0x000001AC, 0x4001U, 0U },
    { 0x0009U, 0x000CU, 0x000001AD, 0x4001U, 0U },
    { 0x0009U, 0x0002U, 0x000001A9, 0x4001U, 0U },
    { 0x0009U, 0x0002U, 0x000001AB, 0x4001U, 0U },
    { 0x0009U, 0x001CU, 0x000001AC, 0x4001U, 0U },
    { 0x0009U, 0x001DU, 0x000001AC, 0x4001U, 0U },
};

static StageCrystalPuzzleCrystalFigure *Crystal_GetPlayerFigure(void) {
    StageCrystalPuzzleCrystalFigure *player_fig = NULL;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(gWorkMem_0460));
    return player_fig;
}

static void Crystal_UpdateBobbingY(StageCrystalPuzzleCrystalFigure *fig, CrystalSpawnConfig *spawn_cfg, u16 *bob_phase) {
    u16 next_phase;
    f32 angle_f;
    u16 angle;

    next_phase = (u16)(*bob_phase + 1U);
    *bob_phase = next_phase;
    angle_f = (f32)next_phase * (7680.0f / kFloatConst_0276);
    angle = (u16)(u32)angle_f;
    fig->pos.y = ((((f32)sins(angle) / 32768.0f) * 2.0f) - 1.0f) + spawn_cfg->base_y;
}

static void Crystal_InitHitbox(CrystalHitbox *hitbox) {
    u16 cleared_flags = (u16)(hitbox->state_flags & 0xF9FFU);

    hitbox->state_flags = cleared_flags;
    hitbox->active_mode = 1U;
    hitbox->state_flags = (u16)(cleared_flags | 0x0400U);
    hitbox->kind = 1;
    hitbox->hp = 0x64;
    hitbox->y_offset = -125.0f;
    hitbox->radius = 30.0f;
    hitbox->height = 250.0f;
}

void StageCrystalPuzzle_Math_0046(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    StageCrystalPuzzleCrystalFigure *fig = actor->figure;
    CrystalStopWork *work = actor->work_data;
    CrystalSpawnConfig *spawn_cfg = actor->spawn_cfg;
    CrystalHitbox *hitbox = work->hitbox;
    Vec3f *pos_ptr = &fig->pos;
    s16 idx;

    if (WorldGen_Step_0034(actor, pos_ptr) != 0) {
        actor->destroy_cb(actor);
        return;
    }

    if (StageCrystalPuzzle_Leaf_0038(Crystal_GetPlayerFigure(), fig, 120.0f) != 0) {
        GfxVfx_Step_0068(actor, 1);
        work->hitbox->flags = (u16)(work->hitbox->flags | 0x0800U);
    } else {
        GfxVfx_Step_0068(actor, 0);
        work->hitbox->flags = (u16)(work->hitbox->flags & 0xF7FFU);
    }

    if (hitbox->hit_flag != 0U) {
        hitbox->hp = (s16)(hitbox->hp - hitbox->damage);
        GfxVfx_Step_0051(hitbox);
        if (hitbox->hp <= 0) {
            Archive_Math_0176(0x228, pos_ptr);
            for (idx = 0; idx < 3; idx++) {
                Vec3f drop_pos;
                void *drop_raw;
                u32 drop_bits = 0U;
                f64 idx_scale = (f64)idx;
                f32 rand_x = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
                f32 rand_z;

                drop_pos.x = (f32)(((f64)rand_x * 0.0001 * 10.0 * idx_scale) + (f64)fig->pos.x);
                drop_pos.y = fig->pos.y;
                rand_z = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
                drop_pos.z = (f32)(((f64)rand_z * 0.0001 * 10.0 * idx_scale) + (f64)fig->pos.z);

                drop_raw = StageCrystalPuzzle_Leaf_0053();
                memcpy(&drop_bits, &drop_raw, sizeof(drop_bits));
                WorldMech_Math_0103(actor, &drop_pos, (u16)(drop_bits & 0xFFFFU), 0x4001U, 0);
            }
            Bitset_SetBit(&gWorkMem_0431, 0x1AE);
            CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
            return;
        }
    }

    Crystal_UpdateBobbingY(fig, spawn_cfg, &work->bob_phase);
}

void *StageCrystalPuzzle_Leaf_0047(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    s16 depth = (s16)(actor->state_depth + 1);
    StageCrystalPuzzleCrystalStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->counter = (u8)(slot->counter + 1U);

    switch (slot->step) {
        case CRYSTAL_STEP_ALLOC:
            StageCrystalPuzzle_Leaf_0048(actor);
            break;
        case CRYSTAL_STEP_INIT:
            StageCrystalPuzzle_Math_0049(actor);
            break;
        case CRYSTAL_STEP_UPDATE:
            StageCrystalPuzzle_Math_0050(actor);
            break;
        case CRYSTAL_STEP_SHATTER:
            StageCrystalPuzzle_Step_0051(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageCrystalPuzzle_Leaf_0048(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;

    if (CoreObj_Step_0067(actor, 0, 0x10, 0) == NULL) {
        actor->destroy_cb(actor);
        return;
    }

    actor->flags = (u16)(actor->flags | 0x1000U);
    CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
}

void StageCrystalPuzzle_Math_0049(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalStopWork *work = actor->work_data;
    u16 flag_id = kCrystalStopFlagIds[actor->spawn_cfg->variant_index];
    s32 is_destroyed = 0;
    StageCrystalPuzzleCrystalFigure *fig;
    CrystalHitbox *hitbox;

    if (flag_id != 0U) {
        is_destroyed = CoreObj_Leaf_0106(&gWorkMem_0431, flag_id);
    }
    if (is_destroyed != 0) {
        actor->destroy_cb(actor);
        return;
    }

    fig = CoreObj_Math_0131(0x10, sCrystalFigureParent);
    actor->figure = fig;
    WorldGen_Leaf_0036(actor, fig);

    fig->display_list = CVL_SEG06_OFF_00DD60;
    fig->flags = (u16)(fig->flags | 0x0D40U);
    fig->prim_color = 0xB0D0FFFFU;
    fig->asset_table = (s32)gWorkMem_0473;

    hitbox = GfxVfx_Step_0012(fig, 1, 0x200);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        Crystal_InitHitbox(hitbox);
    }

    work->bob_phase = (u16)CoreObj_Leaf_0102(0x7FFF);
    work->orig_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageCrystalPuzzle_Leaf_0052;
    GfxVfx_Step_0068(actor, 0);
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
}

s32 StageCrystalPuzzle_Math_0050(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalStopWork *work = actor->work_data;
    CrystalSpawnConfig *spawn_cfg = actor->spawn_cfg;
    StageCrystalPuzzleCrystalFigure *fig = actor->figure;
    CrystalHitbox *hitbox = work->hitbox;
    Vec3f *pos_ptr = &fig->pos;

    if (WorldGen_Step_0034(actor, pos_ptr) != 0) {
        actor->destroy_cb(actor);
        return 0;
    }

    if (StageCrystalPuzzle_Leaf_0038(Crystal_GetPlayerFigure(), fig, 120.0f) != 0) {
        GfxVfx_Step_0068(actor, 1);
        work->hitbox->flags = (u16)(work->hitbox->flags | 0x0800U);
    } else {
        GfxVfx_Step_0068(actor, 0);
        work->hitbox->flags = (u16)(work->hitbox->flags & 0xF7FFU);
    }

    if (hitbox->hit_flag != 0U) {
        hitbox->hp = (s16)(hitbox->hp - hitbox->damage);
        GfxVfx_Step_0051(hitbox);
        if (hitbox->hp <= 0) {
            Archive_Math_0176(0x228, pos_ptr);
            Bitset_SetBit(&gWorkMem_0431, kCrystalStopFlagIds[spawn_cfg->variant_index]);
            CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
            return 0;
        }
    }

    Crystal_UpdateBobbingY(fig, spawn_cfg, &work->bob_phase);
    return 0;
}

void StageCrystalPuzzle_Step_0051(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;

    StageCrystalPuzzle_Leaf_0060(actor->figure, (s32)0x70A0FFFFU, 0.0f);
    actor->destroy_cb(actor);
}

void StageCrystalPuzzle_Leaf_0052(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalStopWork *work = actor->work_data;

    GfxVfx_Step_0087(actor);
    Flags_SetHighBit16(work->hitbox);
    work->orig_destroy_cb(actor);
}

void *StageCrystalPuzzle_Leaf_0053(void) {
    s16 idx = (s16)(CoreObj_Leaf_0102(0) & 0x0D);
    u32 item_id = kCrystalRandomDropIds[idx];
    void *result = NULL;

    memcpy(&result, &item_id, sizeof(item_id));
    return result;
}

void *StageCrystalPuzzle_Leaf_0054(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    s16 depth = (s16)(actor->state_depth + 1);
    StageCrystalPuzzleCrystalStateSlot *slot = &actor->state_slots[depth];

    actor->state_depth = depth;
    slot->counter = (u8)(slot->counter + 1U);

    switch (slot->step) {
        case CRYSTAL_STEP_ALLOC:
            StageCrystalPuzzle_Leaf_0055(actor);
            break;
        case CRYSTAL_STEP_INIT:
            StageCrystalPuzzle_Math_0056(actor);
            break;
        case CRYSTAL_STEP_UPDATE:
            StageCrystalPuzzle_Math_0057(actor);
            break;
        case CRYSTAL_STEP_SHATTER:
            StageCrystalPuzzle_Step_0058(actor);
            break;
        default:
            break;
    }

    actor->state_depth = (s16)(actor->state_depth - 1);
    return NULL;
}

void StageCrystalPuzzle_Leaf_0055(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;

    if (CoreObj_Step_0067(actor, 0, 0x24, 0) == NULL) {
        actor->destroy_cb(actor);
        return;
    }

    actor->flags = (u16)(actor->flags | 0x1000U);
    CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
}

void StageCrystalPuzzle_Math_0056(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalDropWork *work = actor->work_data;
    const CrystalDropSpec *drop_spec = &kCrystalDropSpecs[actor->spawn_cfg->variant_index];
    CrystalDropState *drop_state;
    StageCrystalPuzzleCrystalFigure *fig;
    CrystalHitbox *hitbox;
    u32 prim_color = 0U;
    u32 env_color = 0U;

    drop_state = CoreObj_Step_0067(actor, 0, 0x18, 1);
    if (drop_state == NULL) {
        actor->destroy_cb(actor);
        return;
    }

    work->drop_state = drop_state;
    work->drop_count = 1;
    work->drop_spec = drop_spec;
    drop_state->drop_flags = 0U;
    drop_state->spawned_item = 0;

    fig = CoreObj_Math_0131(0x10, sCrystalFigureParent);
    actor->figure = fig;
    WorldGen_Leaf_0036(actor, fig);

    fig->display_list = CVL_SEG06_OFF_00DD60;
    fig->flags = (u16)(fig->flags | 0x0D40U);
    fig->asset_table = gGameState.state_field_2B14;
    memcpy(&prim_color, &gGameState.state_field_2B0C, sizeof(prim_color));
    memcpy(&env_color, &gGameState.state_field_007C, sizeof(env_color));
    fig->prim_color = prim_color;
    fig->env_color = env_color;

    hitbox = GfxVfx_Step_0012(fig, 1, 0x200);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        Crystal_InitHitbox(hitbox);
    }

    work->bob_phase = (u16)CoreObj_Leaf_0102(0x7FFF);
    work->orig_destroy_cb = actor->destroy_cb;
    actor->destroy_cb = StageCrystalPuzzle_Leaf_0059;
    GfxVfx_Step_0068(actor, 0);
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
}

void StageCrystalPuzzle_Math_0057(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalDropWork *work = actor->work_data;
    CrystalSpawnConfig *spawn_cfg = actor->spawn_cfg;
    StageCrystalPuzzleCrystalFigure *fig = actor->figure;
    const CrystalDropSpec *drop_spec = work->drop_spec;
    CrystalHitbox *hitbox = work->hitbox;
    Vec3f *pos_ptr = &fig->pos;
    u32 prim_color = 0U;
    u32 env_color = 0U;

    if (WorldGen_Step_0034(actor, pos_ptr) != 0) {
        actor->destroy_cb(actor);
        return;
    }

    if (StageCrystalPuzzle_Leaf_0038(Crystal_GetPlayerFigure(), fig, 120.0f) != 0) {
        GfxVfx_Step_0068(actor, 1);
        work->hitbox->flags = (u16)(work->hitbox->flags | 0x0800U);
    } else {
        GfxVfx_Step_0068(actor, 0);
        work->hitbox->flags = (u16)(work->hitbox->flags & 0xF7FFU);
    }

    memcpy(&prim_color, &gGameState.state_field_2B0C, sizeof(prim_color));
    memcpy(&env_color, &gGameState.state_field_007C, sizeof(env_color));
    fig->prim_color = prim_color;
    fig->env_color = env_color;

    if (hitbox->hit_flag != 0U) {
        hitbox->hp = (s16)(hitbox->hp - hitbox->damage);
        GfxVfx_Step_0051(hitbox);
        if (hitbox->hp <= 0) {
            s32 already_collected = 0;

            Archive_Math_0176(0x228, pos_ptr);
            if (drop_spec->flag_id != 0) {
                already_collected = CoreObj_Leaf_0106(&gWorkMem_0431, drop_spec->flag_id);
            }
            if ((already_collected == 0) && (drop_spec->item_id != 0U)) {
                Vec3f drop_pos;
                CrystalDropState *drop_state = work->drop_state;

                drop_pos.x = fig->pos.x;
                drop_pos.y = fig->pos.y + 1.0f;
                drop_pos.z = fig->pos.z;
                drop_state->spawned_item = WorldMech_Math_0103(
                    actor,
                    &drop_pos,
                    drop_spec->item_id,
                    drop_spec->spawn_flags,
                    drop_spec->flag_id
                );
                drop_state->spawn_y = fig->pos.y + 1.0f;
                drop_state->start_y = fig->pos.y;
            }
            CoreObj_Leaf_0039(&actor->state_slots, &actor->state_depth);
            return;
        }
    }

    Crystal_UpdateBobbingY(fig, spawn_cfg, &work->bob_phase);
}

void StageCrystalPuzzle_Step_0058(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    StageCrystalPuzzleCrystalFigure *fig = actor->figure;

    StageCrystalPuzzle_Leaf_0060(fig, (s32)fig->prim_color, 0.0f);
    actor->destroy_cb(actor);
}

void StageCrystalPuzzle_Leaf_0059(void *actor_ptr) {
    CrystalActor *actor = actor_ptr;
    CrystalDropWork *work = actor->work_data;

    GfxVfx_Step_0087(actor);
    Flags_SetHighBit16(work->hitbox);
    work->orig_destroy_cb(actor);
}

void StageCrystalPuzzle_Leaf_0060(void *fig_ptr, s32 shard_color, f32 y_offset) {
    StageCrystalPuzzleCrystalFigure *fig = fig_ptr;
    f64 y_offset_d = (f64)y_offset;
    s16 idx;

    for (idx = 0; idx < 8; idx++) {
        void *parent_node = NULL;
        StageCrystalPuzzleCrystalShardNode *shard;

        memcpy(&parent_node, &gGameState.state_field_2914, sizeof(gGameState.state_field_2914));
        shard = ObjectNode_CreateChild(parent_node, 0x23B);
        if (shard != NULL) {
            f32 rand_y = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
            f32 rand_x;
            f32 rand_z;
            f32 rand_vx;
            f32 rand_vz;
            u32 rand_sx;
            u32 rand_sy;
            s16 rand_rot_y;

            shard->pos.y = (f32)(((f64)rand_y * 0.0001 * 15.0) + (f64)fig->pos.y + 5.0 + y_offset_d);
            rand_x = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
            shard->pos.x = (f32)(((f64)rand_x * 0.0001 * 5.0) + (f64)fig->pos.x);
            rand_z = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
            shard->pos.z = (f32)(((f64)rand_z * 0.0001 * 5.0) + (f64)fig->pos.z);

            rand_vx = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
            shard->vel_x = (f32)((f64)rand_vx * 0.0001 * 1.5);
            rand_vz = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
            shard->launch_speed = 90.0f;
            shard->vel_z = (f32)((f64)rand_vz * 0.0001 * 1.5);

            rand_sx = (u32)CoreObj_Leaf_0102(0x2710);
            shard->scale_x = (f32)(((f64)(f32)rand_sx * 0.0001 * 0.08) + 0.01);
            rand_sy = (u32)CoreObj_Leaf_0102(0x2710);
            shard->scale_y = (f32)(((f64)(f32)rand_sy * 0.0001 * 0.08) + 0.01);

            shard->rot_x = (s16)CoreObj_Leaf_0102(0x7FFF);
            rand_rot_y = (s16)CoreObj_Leaf_0102(0x7FFF);
            shard->color = shard_color;
            shard->rot_y = (s16)(fig->rot.y - rand_rot_y);
        }
    }

    for (idx = 0; idx < 10; idx++) {
        Vec3f spawn_pos;
        f32 rand_y = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
        f32 rand_x;
        f32 rand_z;
        void *sprite;

        spawn_pos.y = (f32)(((f64)rand_y * 0.0001 * 15.0) + (f64)fig->pos.y + 5.0 + y_offset_d);
        rand_x = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
        spawn_pos.x = (f32)(((f64)rand_x * 0.0001 * 5.0) + (f64)fig->pos.x);
        rand_z = (f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710);
        spawn_pos.z = (f32)(((f64)rand_z * 0.0001 * 5.0) + (f64)fig->pos.z);

        sprite = UiSprite_Step_0113(0x15, 0x15, &spawn_pos, 0x20000000);
        if (sprite != NULL) {
            u32 red_rand = (u32)(CoreObj_Leaf_0102(0xFF) & 0xFFFF);
            u32 green_rand = (u32)(CoreObj_Leaf_0102(0xFF) & 0xFF);
            u32 rgba = ((red_rand + 0x80U) << 24) | ((green_rand + 0x80U) << 16) | 0xFF80U;
            u32 rand_scale;
            f32 scale_val;
            Vec3f scale;

            UiSprite_Step_0144(sprite, (s32)rgba, 0x800);
            UiSprite_Step_0144(sprite, -0x40, 0x400);
            UiSprite_Step_0109(sprite, 0x20000000, 0x40);
            UiSprite_Step_0139(sprite, -0x8000, 0x40);

            rand_scale = (u32)CoreObj_Leaf_0102(0x2710);
            scale_val = (f32)(((f64)(f32)rand_scale * 0.0001 * 0.1) + 0.01);
            scale.x = scale_val;
            scale.y = scale_val;
            scale.z = scale_val;
            UiSprite_Math_0138(sprite, &scale, 0x8000);
            UiSprite_Step_0152(sprite, StageCrystalPuzzle_Leaf_0062);
        }
    }

    for (idx = 0; idx < 2; idx++) {
        Vec3f spawn_pos;
        void *sprite;

        spawn_pos.y = fig->pos.y + y_offset;
        spawn_pos.x = fig->pos.x;
        spawn_pos.z = fig->pos.z;

        sprite = UiSprite_Step_0113(0x22, 0x22, &spawn_pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f scale;
            Vec3s rot;

            UiSprite_Step_0140(sprite, 0x60, 0x40);
            UiSprite_Step_0144(sprite, -1, 0x800);
            UiSprite_Step_0144(sprite, 0xF0, 0x400);

            scale.x = 0.00200000009f;
            scale.y = 0.00200000009f;
            scale.z = 0.00200000009f;
            UiSprite_Math_0138(sprite, &scale, 0x8000);

            rot.x = 0x4000;
            rot.y = 0x4000;
            rot.z = (s16)((idx << 14) + 0x2000);
            UiSprite_Step_0137(sprite, &rot, 0x8000);
            UiSprite_Step_0147(sprite, 0x0A);
            UiSprite_Step_0152(sprite, StageCrystalPuzzle_Leaf_0061);
        }
    }
}

s32 StageCrystalPuzzle_Leaf_0061(void *vfx_ptr) {
    CrystalVfxNode *vfx = vfx_ptr;
    StageCrystalPuzzleCrystalFigure *fig = vfx->figure;

    fig->scale.x = fig->scale.x * 1.29999995f;
    fig->scale.y = fig->scale.y * 1.29999995f;
    fig->rot.x = (s16)(fig->rot.x + 0x2000);
    fig->rot.y = (s16)(fig->rot.y - 0x2000);
    fig->scale.z = fig->scale.z * 1.29999995f;
    fig->rot.z = (s16)(fig->rot.z + 0x2000);
    return 0;
}

void *StageCrystalPuzzle_Leaf_0062(void *vfx_ptr) {
    CrystalVfxNode *vfx = vfx_ptr;
    StageCrystalPuzzleCrystalFigure *fig = vfx->figure;
    s16 y_dir = -1;
    f64 frame_scale;
    Vec3f vel;
    Vec3f scale;
    Vec3s rot_delta;

    if (0.04 < (f64)fig->scale.x) {
        y_dir = 1;
    }

    vel.x = (f32)((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 1.5);
    frame_scale = (f64)kFloatConst_0276;
    vel.y = (f32)(
        ((((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 5.0) + 10.0) *
         ((49.0 / frame_scale) / (frame_scale * 0.5))) *
        (f64)y_dir
    );
    vel.z = (f32)((f64)(f32)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 1.5);
    UiSprite_Math_0136(vfx, &vel, 0x4000);

    scale.x = 0.949999988f;
    scale.y = 0.949999988f;
    scale.z = 0.949999988f;
    UiSprite_Math_0138(vfx, &scale, 0x2000);

    if ((f64)fig->scale.x < 0.01) {
        UiSprite_Step_0154(vfx);
    }

    rot_delta.x = 0x4000;
    rot_delta.y = 0x4000;
    rot_delta.z = 0x4000;
    UiSprite_Step_0137(vfx, &rot_delta, 0x4000);
    return NULL;
}

s32 StageCrystalPuzzle_Leaf_0063(void *unused_ctx, void *target_ptr) {
    CrystalCameraActor *cam_actor = NULL;
    CrystalCameraData *cam_data;
    StageCrystalPuzzleCrystalFigure *target_fig = target_ptr;
    Vec3f cam_dir;
    Vec3f target_dir;
    s32 angle_raw;
    s32 in_view = 0;

    (void)unused_ctx;
    memcpy(&cam_actor, &gWorkMem_0490, sizeof(gWorkMem_0490));
    if ((cam_actor == NULL) || (target_fig == NULL)) {
        return 0;
    }

    cam_data = cam_actor->data;
    if (cam_data == NULL) {
        return 0;
    }

    Archive_Leaf_0096(&cam_dir, &cam_data->look_at, &cam_data->eye_pos);
    Archive_Leaf_0096(&target_dir, &target_fig->pos, &cam_data->eye_pos);
    cam_dir.y = 0.0f;
    target_dir.y = 0.0f;

    angle_raw = Archive_Math_0105(&target_dir, &cam_dir);
    if (((f32)(angle_raw * 360) / 65536.0f) < 30.0f) {
        f64 target_y = (f64)target_fig->pos.y;
        f64 cam_y = (f64)cam_data->eye_pos.y;

        if (((target_y - 50.0) < cam_y) && (cam_y < (target_y + 50.0))) {
            in_view = 1;
        }
    }

    return in_view;
}

void StageCrystalPuzzle_Step_0064(void *fig_ptr) {
    StageCrystalPuzzleCrystalFigure *fig = fig_ptr;
    StageCrystalPuzzleCrystalFigure *player_fig = Crystal_GetPlayerFigure();

    if (WorldGen_Math_0148(&fig->pos, &player_fig->pos) < 240.0f) {
        void *dl_ptr = NULL;

        memcpy(&dl_ptr, &fig->display_list, sizeof(fig->display_list));
        fig->world_col_handle = WorldGen_Step_0104(dl_ptr, fig->asset_table, 1);
        return;
    }
    fig->world_col_handle = NULL;
}
