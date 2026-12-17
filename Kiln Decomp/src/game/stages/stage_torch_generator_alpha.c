/* Stage torch generator actor movement, VFX spawning, and state-machine handlers. */

#include "game_api.h"
#include "stages/stage_torch_generator_alpha.h"
#include <string.h>

static const Vec3f sTorchResetPos = { 430.0f, -25.0f, 130.0f };
static const Vec3f sTorchTargetPos = { 430.0f, -397.0f, -607.0f };
static const u16 sTorchStateFlags[4] = { 0x0225U, 0x0226U, 0x0227U, 0x0228U };

s32 StageTorchGenerator_Math_0018(void *node) {
    TorchActor *actor = node;
    TorchWork *work = actor->work;
    TorchFigure *fig = actor->figure;
    f32 dx = sTorchTargetPos.x - fig->pos.x;
    f32 dy = sTorchTargetPos.y - fig->pos.y;
    f32 dz = sTorchTargetPos.z - fig->pos.z;
    f32 dist = __osSdkHelper_118((dz * dz) + ((dx * dx) + (dy * dy)));

    if (dist > 1.0) {
        f32 step_x = work->params.move_step;
        f32 step_y = work->params.move_step;
        f32 step_z = work->params.move_step;

        if (step_x < 0.0f) {
            step_x = -step_x;
        }
        dx = step_x * (dx / dist);

        if (step_y < 0.0f) {
            step_y = -step_y;
        }
        dy = step_y * (dy / dist);

        if (step_z < 0.0f) {
            step_z = -step_z;
        }
        dz = step_z * (dz / dist);

        fig->pos.x += dx;
        fig->pos.y += dy;
        fig->pos.z += dz;
        return 0;
    }

    fig->pos.x = sTorchResetPos.x;
    fig->pos.y = sTorchResetPos.y;
    fig->pos.z = sTorchResetPos.z;
    return 0;
}

void StageTorchGenerator_Leaf_0019(void *node) {
    TorchActor *actor = node;
    TorchFigure *fig = actor->figure;
    TorchWork *work = actor->work;
    s32 primary_chance = 0xC;
    s32 secondary_chance = 6;

    if (work->params.mode == 2) {
        primary_chance = (s32)(u32)(12.0 * 0.2);
        secondary_chance = (s32)(u32)(2.0 * 6.0);
    }

    if (CoreObj_Leaf_0102((u16)primary_chance) == 0) {
        s16 dir_sign[2] = { 1, -1 };
        u16 rand_pct = CoreObj_Leaf_0102(10000);
        s32 sign_idx = CoreObj_Leaf_0102(2);
        Vec3f spawn_pos;
        void *vfx;

        spawn_pos.x = ((f32)dir_sign[sign_idx] * ((f32)rand_pct * 0.0001 * 6.0)) + fig->pos.x;
        spawn_pos.y = fig->pos.y - 6.0;
        spawn_pos.z = fig->pos.z - 15.0;

        vfx = UiSprite_Step_0114(0, 0x1B, 0x1B, &spawn_pos, 0, 0x20000000);
        if (vfx != NULL) {
            Vec3f vfx_scale;

            vfx_scale.x = 0.0599999987f;
            vfx_scale.y = 0.100000001f;
            vfx_scale.z = 0.0599999987f;
            UiSprite_Math_0138(vfx, &vfx_scale, 0x8000);
            UiSprite_Step_0150(vfx, 1);
            UiSprite_Step_0144(vfx, -0x7FBF01, 0x800);
        }
    }

    if (CoreObj_Leaf_0102((u16)secondary_chance) == 0) {
        s16 dir_sign[2] = { 1, -1 };
        u16 rand_pct = CoreObj_Leaf_0102(10000);
        u16 sign_idx = CoreObj_Leaf_0102(2);
        Vec3f spawn_pos;
        void *vfx;

        spawn_pos.x = ((f32)dir_sign[sign_idx] * ((f32)rand_pct * 0.0001 * 5.0)) + fig->pos.x;
        spawn_pos.y = fig->pos.y;
        spawn_pos.z = fig->pos.z;

        vfx = UiSprite_Step_0114(0, 0x1E, 0x1E, &spawn_pos, 0, 0x20000000);
        if (vfx != NULL) {
            Vec3f vfx_scale;

            vfx_scale.x = 0.300000012f;
            vfx_scale.y = 0.300000012f;
            vfx_scale.z = 0.300000012f;
            UiSprite_Math_0138(vfx, &vfx_scale, 0x8000);
            UiSprite_Step_0144(vfx, -0x3F7FBF01, 0x800);
        }
    }
}

s32 StageTorchGenerator_Leaf_0020(void *node) {
    TorchActor *actor = node;
    TorchWork *work = actor->work;
    s32 param = 0;
    TorchVfxAttachment *vfx;
    u16 flags_masked;

    if (gWorkMem_0432 & 0x10) {
        param = GfxVfx_Leaf_0060(10.0f);
    } else if (gWorkMem_0432 & 0x20) {
        param = GfxVfx_Leaf_0060(20.0f);
    } else if (gWorkMem_0432 & 0x40) {
        param = GfxVfx_Leaf_0060(40.0f);
    }

    vfx = GfxVfx_Step_0012(actor->figure, 1, 0x100);
    if (vfx == NULL) {
        return 0;
    }

    work->params.vfx = vfx;
    flags_masked = vfx->flags_0A & 0xF9FF;
    vfx->flags_0A = flags_masked;
    vfx->flags_0A = flags_masked | 0x400;
    vfx->param_06 = (s16)param;
    vfx->flags_02 = 0x2000;
    vfx->rot_x = 0;
    vfx->rot_y = 0;
    vfx->rot_z = 0x4000;
    vfx->scale_x = 100.0f;
    vfx->scale_y = 30.0f;
    vfx->scale_z = -50.0f;
    vfx->range_max = 200.0f;
    vfx->range_min = 50.0f;
    return 1;
}

s32 StageTorchGenerator_Step_0021(void *node, void *sender) {
    TorchActor *actor = node;
    TorchWork *work = actor->work;
    TorchFigure *fig = actor->figure;

    work->params.hit_active = 1;
    if (sender == &gWorkMem_0115) {
        work->params.hit_player = 1;
    }
    WorldGen_Leaf_0157(fig, sender, work->params.hitbox_cfg);
    return 0;
}

void StageTorchGenerator_Step_0022(void *node) {
    TorchActor *actor = node;
    TorchWork *work = actor->work;

    if (work->params.vfx != NULL) {
        Flags_SetHighBit16(work->params.vfx);
    }
    WorldGen_Leaf_0125(actor);
    if (Archive_Step_0220(work->params.archive_id) != 0) {
        Archive_Step_0211(work->params.archive_id);
        work->params.archive_id = 0;
    }
    actor->extra_60 = 0;
    actor->flags &= 0xF7FF;
    work->params.cleanup_fn(actor);
}

void * StageTorchGenerator_Leaf_0023(void *node) {
    TorchActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->state_slots[depth].step++;
    switch (actor->state_slots[depth].state) {
        case TORCH_ROOT_PHASE_0:
            StageTorchGenerator_Step_0024(actor);
            break;
        case TORCH_ROOT_PHASE_1:
            StageTorchGenerator_Leaf_0025(actor);
            break;
        case TORCH_ROOT_PHASE_2:
            StageTorchGenerator_Leaf_0026(actor);
            break;
    }
    actor->state_depth--;
    return actor;
}

void StageTorchGenerator_Step_0024(void *node) {
    TorchActor *actor = node;

    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageTorchGenerator_Leaf_0025(void *node) {
    TorchActor *actor = node;
    TorchChildInfo *child = actor->child_info;
    s32 idx;

    for (idx = 0; idx < 4; idx++) {
        Bitset_ClearBit(&gWorkMem_0431, sTorchStateFlags[idx]);
    }
    Bitset_SetBit(&gWorkMem_0431, sTorchStateFlags[child->state_index]);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageTorchGenerator_Leaf_0026(void *node) {
    TorchActor *actor = node;

    actor->callback(actor);
}

void * StageTorchGenerator_Leaf_0027(void *node) {
    TorchActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->state_slots[depth].step++;
    switch (actor->state_slots[depth].state) {
        case TORCH_MAIN_PHASE_0:
            StageTorchGenerator_Step_0028(actor);
            break;
        case TORCH_MAIN_PHASE_1:
            StageTorchGenerator_Leaf_0029(actor);
            break;
        case TORCH_MAIN_PHASE_2:
            StageTorchGenerator_Leaf_0030(actor);
            break;
        case TORCH_MAIN_PHASE_3:
            StageTorchGenerator_Leaf_0036(actor);
            break;
    }
    actor->state_depth--;
    return actor;
}

void StageTorchGenerator_Step_0028(void *node) {
    TorchActor *actor = node;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0x299) != 0) {
        actor->callback(actor);
        return;
    }
    WorldGen_Leaf_0039(actor);
    CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
}

void StageTorchGenerator_Leaf_0029(void *node) {
    TorchActor *actor = node;

    if ((CoreObj_Leaf_0106(&gWorkMem_0431, 0x286) != 0) && (CoreObj_Leaf_0106(&gWorkMem_0431, 0x287) != 0)) {
        Bitset_SetBit(&gWorkMem_0431, 0x229);
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void * StageTorchGenerator_Leaf_0030(void *node) {
    TorchActor *actor = node;
    s16 depth = (s16)(actor->state_depth + 1);

    actor->state_depth = depth;
    actor->state_slots[depth].step++;
    switch (actor->state_slots[depth].state) {
        case TORCH_SUB_PHASE_0:
            StageTorchGenerator_Step_0031(actor);
            break;
        case TORCH_SUB_PHASE_1:
            StageTorchGenerator_Leaf_0032(actor);
            break;
        case TORCH_SUB_PHASE_2:
            StageTorchGenerator_Leaf_0033(actor);
            break;
        case TORCH_SUB_PHASE_3: {
            s32 actor_bits = 0;

            memcpy(&actor_bits, &actor, sizeof(actor_bits) < sizeof(actor) ? sizeof(actor_bits) : sizeof(actor));
            StageTorchGenerator_Step_0034(actor_bits);
            break;
        }
        case TORCH_SUB_PHASE_4:
            StageTorchGenerator_Leaf_0035(actor);
            break;
    }
    actor->state_depth--;
    return actor;
}

void StageTorchGenerator_Step_0031(void *node) {
    TorchActor *actor = node;

    if (WorldGen_Step_0024() == 0xA) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageTorchGenerator_Leaf_0032(void *node) {
    TorchActor *actor = node;

    if (gWorkMem_0481 != 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageTorchGenerator_Leaf_0033(void *node) {
    TorchActor *actor = node;

    if (gWorkMem_0481 == 0) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageTorchGenerator_Step_0034(s32 node_bits) {
    void *raw = NULL;
    TorchActor *actor;

    memcpy(&raw, &node_bits, sizeof(node_bits) < sizeof(raw) ? sizeof(node_bits) : sizeof(raw));
    actor = raw;

    if ((WorldGen_Step_0024() != 0xA) || (gWorkMem_0493 != 0x25)) {
        CoreObj_Leaf_0039(actor->state_slots, &actor->state_depth);
    }
}

void StageTorchGenerator_Leaf_0035(void *node) {
    TorchActor *actor = node;

    Bitset_ClearBit(&gWorkMem_0431, 0x229);
    actor->state_slots[actor->state_depth - 1].step = 0;
    CoreObj_Leaf_0037(actor->state_slots, &actor->state_depth);
}

void StageTorchGenerator_Leaf_0036(void *node) {
    TorchActor *actor = node;

    actor->callback(actor);
}
