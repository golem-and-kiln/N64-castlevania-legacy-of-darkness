/* Common player core helpers for environmental VFX, audio cues, and stage dispatch. */

#include <string.h>
#include "game_api.h"
#include "player/player_common_core.h"

void *PlayerCore_Leaf_0001(void *sprite) {
    void *raw_vel = UiSprite_Step_0162(sprite);
    PlayerSpriteVel *vel_state = raw_vel;
    Vec3f vec;

    UiSprite_Step_0160(sprite);
    vec.x = (f32)(vel_state->vel.x * 3.0);
    vec.y = (f32)(vel_state->vel.y * 3.0);
    vec.z = (f32)(vel_state->vel.z * 3.0);
    UiSprite_Math_0136(sprite, &vec, 0x4000);

    vec.x = kFloatConst_0134;
    vec.y = kFloatConst_0134;
    vec.z = kFloatConst_0134;
    UiSprite_Math_0138(sprite, &vec, 0x4000);
    return NULL;
}

s32 PlayerCore_Math_0002(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    void *work_arg = NULL;
    PlayerFigureNode *fig;
    PlayerVfxNode *vfx;
    f32 scale;
    void *raw_targets = &gStaticData_1599;
    PlayerFigureNode **targets = raw_targets;
    s32 i;

    memcpy(&work_arg, &gWorkMem_0319, sizeof(work_arg));
    fig = CoreObj_Math_0131(0x10, work_arg);
    self->fig = fig;
    if (fig == NULL) {
        self->callback(node);
        return 0;
    }

    WorldGen_Leaf_0036(node, fig);
    scale = 0.0f;
    if (gWorkMem_0432 & 0x10) {
        scale = (f32)GfxVfx_Leaf_0060(10.0f);
    } else if (gWorkMem_0432 & 0x20) {
        scale = (f32)GfxVfx_Leaf_0060(20.0f);
    } else if (gWorkMem_0432 & 0x40) {
        scale = (f32)GfxVfx_Leaf_0060(40.0f);
    }

    vfx = GfxVfx_Step_0012(fig, 1, 0x100);
    if (vfx == NULL) {
        self->callback(node);
        return 0;
    }

    work->vfx = vfx;
    vfx->render_flags &= 0xF9FF;
    vfx->render_flags |= 0x400;
    vfx->kind = 4;
    vfx->yaw_offset = 0x4000;
    vfx->pitch_offset = 0;
    vfx->roll_offset = 0;
    vfx->offset_x = 0.0f;
    vfx->scale_param = (s16)scale;
    vfx->offset_y = 0.0f;
    vfx->offset_z = 0.0f;
    vfx->max_dist = kFloatConst_0135;
    vfx->min_dist = 70.0f;

    i = 0;
    do {
        targets[i] = NULL;
        i = (i + 1) & 0xFFFF;
    } while (i < 5);

    return 0;
}

void *PlayerCore_Math_0003(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    void *raw_targets = &gStaticData_1599;
    PlayerFigureNode **targets = raw_targets;
    void *raw_pairs = &gStaticData_1600;
    const PlayerPairEntry *pairs = raw_pairs;
    PlayerFigureNode *player_fig = NULL;
    s32 in_range = 0;
    s32 idx = 0;

    switch (work->active) {
    case PLAYER_EFFECT_IDLE:
        PlayerCore_Step_0004(node);
        break;
    case PLAYER_EFFECT_ACTIVE:
        PlayerCore_Math_0005(node);
        break;
    }

    if (work->active == 1) {
        work->vfx->flags_00 |= 0x100;
    } else {
        work->vfx->flags_00 &= 0xFEFF;
    }

    do {
        if (idx != 2) {
            PlayerFigureNode *target = targets[idx];
            if (target == NULL) {
                void *found_raw = WorldGen_Step_0137(0x268, idx);
                if (found_raw != NULL) {
                    PlayerObj *found = found_raw;
                    targets[idx] = found->fig;
                }
            } else if (WorldGen_Math_0148(&ctx->pos, &target->pos) <= 90.0f) {
                const PlayerPairEntry *pair = &pairs[ctx->pair_index];
                in_range = 1;
                if (idx == pair->first || idx == pair->second) {
                    work->matched_pair = 1;
                } else {
                    work->matched_pair = 0;
                }
            }
        }
        idx = (idx + 1) & 0xFFFF;
    } while (idx < 5);

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    if (WorldGen_Math_0148(&ctx->pos, &player_fig->pos) > (kFloatConst_0270 * 0.6)) {
        in_range = 0;
    }

    if (in_range == 1) {
        work->active = 1;
    } else {
        work->active = 0;
    }

    return NULL;
}

void PlayerCore_Step_0004(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }
}

void PlayerCore_Math_0005(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    void *raw_signs = &gStaticData_1601;
    const PlayerSignPair *signs = raw_signs;
    u32 next_timer;

    next_timer = work->timer + 1;
    work->timer = next_timer % 300U;
    if (work->timer == 0) {
        work->active = 0;
        return;
    }

    if ((work->timer % 3U) == 0) {
        Vec3f spawn_pos;
        void *sprite;

        spawn_pos = ctx->pos;
        sprite = UiSprite_Step_0113(6, 6, &spawn_pos, 0x20800000);
        if (sprite != NULL) {
            PlayerSpriteVel *vel_state = UiSprite_Step_0162(sprite);
            if (vel_state == NULL) {
                UiSprite_Step_0154(sprite);
            } else {
                u16 spread_yaw;
                u16 spread_pitch;
                u16 yaw;
                u16 pitch;
                s16 sin_yaw;
                s16 cos_yaw;
                Vec3f scale_vec;

                spread_yaw = (u16)CoreObj_Leaf_0102(0x200);
                yaw = (u16)(((s32)signs->sign[CoreObj_Leaf_0102(2)] * (s32)spread_yaw) + ctx->angle_a + 0x4000);
                spread_pitch = (u16)CoreObj_Leaf_0102(0x200);
                pitch = (u16)(((s32)signs->sign[CoreObj_Leaf_0102(2)] * (s32)spread_pitch) + ctx->angle_b);

                if (work->matched_pair == 1) {
                    yaw = (u16)(yaw - 0x1400);
                }
                work->vfx->yaw_offset = (s16)(yaw - ctx->angle_a);

                sin_yaw = (s16)sins(yaw);
                vel_state->vel.x = ((f32)sins(pitch) / 32768.0f) * ((f32)sin_yaw / 32768.0f);

                cos_yaw = (s16)coss(yaw);
                vel_state->vel.y = ((f32)coss(0) / 32768.0f) * ((f32)cos_yaw / 32768.0f);

                sin_yaw = (s16)sins(yaw);
                vel_state->vel.z = ((f32)coss(pitch) / 32768.0f) * ((f32)sin_yaw / 32768.0f);

                UiSprite_Step_0152(sprite, PlayerCore_Math_0006);
                UiSprite_Step_0140(sprite, 0x60, 0x80);

                scale_vec.x = kFloatConst_0136;
                scale_vec.y = kFloatConst_0136;
                scale_vec.z = kFloatConst_0136;
                UiSprite_Math_0138(sprite, &scale_vec, 0x8000);
                UiSprite_Step_0150(sprite, 0x1A);
                UiSprite_Step_0147(sprite, 8);
                UiSprite_Step_0145(sprite, 1);
                UiSprite_Step_0109(sprite, 0x10000000, 0x80);
            }
        }

        if (Archive_Step_0220(work->sound_handle) == 0) {
            work->sound_handle = Archive_Step_0209(work->target->kind_id, &ctx->pos);
            if (Archive_Step_0220(work->sound_handle) != 0) {
                Archive_Math_0214(work->sound_handle, 10.0f, 160.0f);
                Archive_Math_0215(work->sound_handle, 1.0f, 0.0f);
            }
        }
    }
}

void *PlayerCore_Math_0006(void *sprite) {
    PlayerSpriteVel *vel_state = UiSprite_Step_0162(sprite);
    PlayerSpriteEntity *ent = UiSprite_Step_0160(sprite);
    PlayerFigureNode *player_fig = NULL;
    PlayerFigureNode *target_fig = NULL;
    f32 total_dist;
    Vec3f vec;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    memcpy(&target_fig, &gStaticData_1622, sizeof(target_fig));

    total_dist = WorldGen_Math_0148(&player_fig->pos, &target_fig->pos);
    if ((f64)total_dist >= 20.0) {
        f64 dist_ratio = (f64)total_dist;
        if ((f64)WorldGen_Math_0148(&ent->pos, &target_fig->pos) <= (dist_ratio * 0.4)) {
            ent->color.ch.a = 0x50;
        } else if ((f64)WorldGen_Math_0148(&ent->pos, &target_fig->pos) <= (dist_ratio * 0.8)) {
            ent->color.ch.a = 0xA0;
        } else {
            ent->color.ch.a = 0xFF;
        }
        UiSprite_Step_0144(sprite, ent->color.rgba, 0x400);
    }

    vec.x = (f32)(vel_state->vel.x * 3.5);
    vec.y = (f32)(vel_state->vel.y * 3.5);
    vec.z = (f32)(vel_state->vel.z * 3.5);
    UiSprite_Math_0136(sprite, &vec, 0x4000);

    vec.x = kFloatConst_0137;
    vec.y = kFloatConst_0137;
    vec.z = kFloatConst_0137;
    UiSprite_Math_0138(sprite, &vec, 0x4000);
    return NULL;
}

void PlayerCore_Step_0007(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;

    switch (work->active) {
    case PLAYER_EFFECT_IDLE:
        PlayerCore_Step_0008(node);
        break;
    case PLAYER_EFFECT_ACTIVE:
        PlayerCore_Step_0009(node);
        break;
    }
}

void PlayerCore_Step_0008(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    PlayerFigureNode *target_fig = NULL;

    if (Archive_Step_0220(work->sound_handle) != 0) {
        Archive_Step_0211(work->sound_handle);
        work->sound_handle = 0;
    }

    work->timer = (work->timer + 1U) % 180U;
    if (work->timer == 0) {
        memcpy(&target_fig, &gStaticData_1622, sizeof(target_fig));
        if (WorldGen_Math_0148(&ctx->pos, &target_fig->pos) > 140.0f) {
            work->active = 1;
        }
    }
}

void *PlayerCore_Step_0009(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    void *raw_table = &gStaticData_1602;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    self->state_depth++;
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    self->state_depth--;

    if (Archive_Step_0220(work->sound_handle) == 0) {
        work->sound_handle = Archive_Step_0209(work->target->kind_id, &ctx->pos);
        if (Archive_Step_0220(work->sound_handle) != 0) {
            Archive_Math_0214(work->sound_handle, 10.0f, 200.0f);
            Archive_Math_0215(work->sound_handle, 1.0f, 0.0f);
        }
    }
    return NULL;
}

void PlayerCore_Math_0010(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    Vec3f pos;
    Vec3f vel;
    void *actor;

    pos = ctx->pos;
    vel.x = (f32)sins(ctx->angle_b) / 32768.0f;
    vel.y = 0.0f;
    vel.z = (f32)coss(ctx->angle_b) / 32768.0f;

    actor = ActorCore_Leaf_0017(0x1E, &pos, &vel, 10.0f);
    if (actor != NULL) {
        Vec3f scale;

        work->particle_handle = actor;
        ActorCore_Leaf_0022(actor, 7.0f, 3.0f, 2.0f);

        scale.x = 3.0f;
        scale.y = 3.0f;
        scale.z = 3.0f;
        UiSprite_Math_0138(actor, &scale, 0x2000);
        UiSprite_Step_0144(actor, 0xADA06A80U, 0x800);
        UiSprite_Step_0144(actor, 0xADA06A80U, 0x400);
    }
    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
}

void PlayerCore_Step_0011(void *node) {
    PlayerObj *self = node;
    PlayerEffectWork *work = self->work;
    PlayerEffectContext *ctx = self->ctx;
    PlayerFigureNode *target_fig = NULL;
    s32 done = 0;

    work->timer = (work->timer + 1U) % 90U;
    if (work->timer == 0) {
        done = 1;
    }

    memcpy(&target_fig, &gStaticData_1622, sizeof(target_fig));
    if (WorldGen_Math_0148(&ctx->pos, &target_fig->pos) <= 140.0f) {
        done = 1;
    }

    if (done == 1) {
        if (work->particle_handle != NULL) {
            UiSprite_Step_0153(work->particle_handle);
            work->particle_handle = NULL;
        }
        work->active = 0;
        CoreObj_Leaf_0044(self->state_stack, &self->state_depth, 0);
    }
}

void *PlayerCore_Leaf_0012(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1607;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    self->state_depth++;
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    self->state_depth--;
    return NULL;
}

void *PlayerCore_Leaf_0013(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1607;
    const PlayerStateFunc *table = raw_table;
    void *work_data = NULL;
    s32 slot;

    switch (gWorkMem_0445) {
    case PLAYER_DISPATCH_ID_07:
        work_data = &gStaticData_1603;
        break;
    case PLAYER_DISPATCH_ID_08:
        work_data = &gStaticData_1604;
        break;
    case PLAYER_DISPATCH_ID_42:
        work_data = &gStaticData_1605;
        break;
    case PLAYER_DISPATCH_ID_25:
        work_data = &gStaticData_1606;
        break;
    }

    self->work = work_data;
    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    return NULL;
}

void PlayerCore_Step_0014(void *node) {
    PlayerObj *self = node;
    void *work_arg = NULL;
    PlayerFigureNode *fig;
    void *ext_ptr = NULL;
    s32 self_handle = 0;

    memcpy(&work_arg, &gWorkMem_0321, sizeof(work_arg));
    fig = CoreObj_Math_0131(0x210, work_arg);
    self->fig = fig;
    if (fig != NULL) {
        fig->flags |= 0x800;
        fig->seg_38 = CVL_SEG06_OFF_008BD8;
        fig->seg_3C = CVL_SEG06_OFF_005700 | 0x40000000U;
        fig->anim_28 = 0;
        fig->anim_2A = 2;
        fig->flags |= 0x80;
        fig->attr_18.word = -1;
        memcpy(&ext_ptr, &gWorkMem_0474, sizeof(ext_ptr));
        fig->ext_40 = ext_ptr;

        WorldGen_Leaf_0036(node, fig);
        self->saved_callback = self->callback;
        self->callback = PlayerCore_Leaf_0021;

        memcpy(&self_handle, &node, sizeof(self_handle));
        CharCarrie_Leaf_0074(self_handle, &fig->pos);
        WorldGen_Leaf_0039(node);
        CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    }
}

void PlayerCore_Math_0015(void *node) {
    PlayerObj *self = node;
    PlayerEffectContext *ctx = self->ctx;
    PlayerFigureNode *fig = self->fig;
    void *raw_table = &gStaticData_1608;
    const PlayerStateFunc *table = raw_table;
    s16 wave_angle;
    f32 bob;
    s32 slot;

    if (WorldGen_Step_0034(node, &ctx->pos) != 0) {
        self->callback(node);
        return;
    }

    fig->angle_5E += 0x444;
    fig->attr_18.bytes.alpha = (u8)((s32)(((f64)sins((u16)(fig->angle_5E * 2)) / 32768.0) * 64.0) + 0xBF);
    wave_angle = (s16)((gWorkMem_0421 << 9) & 0xFFFF);
    bob = (f32)sins((u16)wave_angle) / 32768.0f;
    fig->pos.y = (f32)((2.0 * (f64)bob) + ((f64)ctx->pos.y + 6.0));

    self->state_depth++;
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    self->state_depth--;
}

void *PlayerCore_Math_0016(void *node) {
    PlayerObj *self = node;
    PlayerEffectContext *ctx = self->ctx;
    PlayerFigureNode *player_fig = NULL;
    void *raw_table = &gStaticData_1608;
    const PlayerStateFunc *table = raw_table;
    f32 dx;
    f32 dy;
    f32 dz;

    memcpy(&player_fig, &gWorkMem_0460, sizeof(player_fig));
    dx = player_fig->pos.x - ctx->pos.x;
    dy = player_fig->pos.y - ctx->pos.y;
    dz = player_fig->pos.z - ctx->pos.z;

    if ((f64)__osSdkHelper_118((dx * dx) + (dz * dz)) <= 10.0) {
        if ((f64)dy >= 0.0 && (f64)dy < 40.0) {
            s32 slot;

            self->trigger_flag = 1;
            CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
            slot = self->state_depth * 2;
            self->state_stack[slot]++;
            table[self->state_stack[slot + 1]](node);
        }
    }
    return NULL;
}

void *PlayerCore_Step_0017(void *node) {
    PlayerObj *self = node;
    void *player_raw = NULL;
    PlayerObj *player;
    PlayerEffectWork *player_work;
    void *raw_table = &gStaticData_1608;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    gGameState.state_field_2908 |= 0x40;
    gGameState.state_field_2908 |= 0x8;
    gGameState.state_field_2908 |= 0x80;

    memcpy(&player_raw, &gGameState.state_field_2B6C, sizeof(player_raw));
    player = player_raw;
    player_work = player->work;
    if (player_work->kind_06 != 0x33) {
        PlayerCore_Leaf_0088(player_raw, 0);
        PlayerCore_Step_0105(player_raw);
    }

    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    return NULL;
}

void *PlayerCore_Leaf_0018(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1608;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    if (gWorkMem_0445 == 0x19) {
        Archive_Step_0184(0x81ED);
    } else if (gWorkMem_0445 == 0x2A) {
        Archive_Step_0184(0x81BF);
    }
    Archive_Step_0184(0x19B);

    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    return NULL;
}

void PlayerCore_Leaf_0019(void *node) {
    PlayerObj *self = node;
    const PlayerCutsceneParams *params = self->work;

    gGameState.state_field_2BC2 = 0x12;
    gGameState.state_field_2BC0 = 0x2D;
    gGameState.state_field_2BBC = 0xFF;
    gGameState.state_field_2BBD = 0xFF;
    gGameState.state_field_2BBE = 0xFF;
    gGameState.state_field_2BB8 = params->param_a;
    gGameState.state_field_2BBA = params->param_b;
    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
}

void PlayerCore_Leaf_0020(void *node) {
    PlayerObj *self = node;

    if (Archive_Leaf_0012() != 0) {
        Archive_Step_0184(0xA);
        CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    }
}

void PlayerCore_Leaf_0021(void *node) {
    PlayerObj *self = node;

    if (self->sprite != NULL) {
        UiSprite_Step_0154(self->sprite);
    }
    self->saved_callback(node);
}

void *PlayerCore_Leaf_0022(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1610;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    self->state_depth++;
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    self->state_depth--;
    return NULL;
}

void *PlayerCore_Leaf_0023(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1610;
    const PlayerStateFunc *table = raw_table;
    PlayerNodeFunc handler_fn = NULL;
    void *ovl_ptr = NULL;
    s32 slot;

    switch (gWorkMem_0445) {
    case PLAYER_DISPATCH_ID_16:
        handler_fn = PlayerCore_Leaf_0025;
        break;
    case PLAYER_DISPATCH_ID_17:
        handler_fn = PlayerCore_Leaf_0027;
        break;
    case PLAYER_DISPATCH_ID_20:
        ovl_ptr = &gStageOvlData_019;
        break;
    case PLAYER_DISPATCH_ID_23:
        ovl_ptr = &gStageOvlData_012;
        break;
    case PLAYER_DISPATCH_ID_25:
        handler_fn = PlayerCore_Leaf_0029;
        break;
    case PLAYER_DISPATCH_ID_30:
    case PLAYER_DISPATCH_ID_31:
    case PLAYER_DISPATCH_ID_32:
        handler_fn = PlayerCore_Leaf_0032;
        break;
    case PLAYER_DISPATCH_ID_33:
        handler_fn = PlayerCore_Leaf_0034;
        break;
    case PLAYER_DISPATCH_ID_34:
        handler_fn = PlayerCore_Leaf_0036;
        break;
    case PLAYER_DISPATCH_ID_40:
        handler_fn = PlayerCore_Leaf_0038;
        break;
    case PLAYER_DISPATCH_ID_41:
        ovl_ptr = &gStageOvlData_024;
        break;
    case PLAYER_DISPATCH_ID_42:
        ovl_ptr = &gStageOvlData_051;
        break;
    default:
        memcpy(&gStaticData_1609, &ovl_ptr, sizeof(gStaticData_1609));
        self->callback(node);
        return NULL;
    }

    if (handler_fn != NULL) {
        memcpy(&gStaticData_1609, &handler_fn, sizeof(gStaticData_1609));
    } else {
        memcpy(&gStaticData_1609, &ovl_ptr, sizeof(gStaticData_1609));
    }
    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    return NULL;
}

void PlayerCore_Leaf_0024(void) {
    PlayerVoidFunc fn = NULL;

    memcpy(&fn, &gStaticData_1609, sizeof(fn));
    fn();
}

void *PlayerCore_Leaf_0025(void *node) {
    PlayerObj *self = node;
    void *raw_table = &gStaticData_1611;
    const PlayerStateFunc *table = raw_table;
    s32 slot;

    self->state_depth++;
    slot = self->state_depth * 2;
    self->state_stack[slot]++;
    table[self->state_stack[slot + 1]](node);
    self->state_depth--;
    return NULL;
}

void PlayerCore_Leaf_0026(void *node) {
    PlayerObj *self = node;

    Archive_Step_0184(0x407);
    CoreObj_Leaf_0039(self->state_stack, &self->state_depth);
}
