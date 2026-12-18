/* Lava pit collapsing platform controller, proximity trigger, sinking physics, and flame VFX. */

#include "game_api.h"
#include "stages/stage_lava_pit.h"

static const LavaPitConfig sLavaPitConfigs[2] = {
    { 0x06014990U, 0x0000U, 1, 0, 209, 0U, 200U },
    { 0x06014990U, 0x0000U, -580, 0, 210, 0U, 200U },
};

static void StageLavaPit_DispatchMain(LavaPitObject *obj, u8 state) {
    switch (state) {
        case LAVA_PIT_STATE_INIT:
            StageLavaPit_Math_0002(obj);
            break;
        case LAVA_PIT_STATE_UPDATE:
            StageLavaPit_Step_0003(obj);
            break;
        case LAVA_PIT_STATE_CLEANUP:
            StageLavaPit_Leaf_0009(obj);
            break;
        case LAVA_PIT_STATE_IDLE_WAIT:
            StageLavaPit_Leaf_0004(obj);
            break;
        case LAVA_PIT_STATE_SINK_START:
            StageLavaPit_Leaf_0005(obj);
            break;
        case LAVA_PIT_STATE_DRIFT_FALL:
            StageLavaPit_Leaf_0006(obj);
            break;
        case LAVA_PIT_STATE_SUBMERGE:
            StageLavaPit_Leaf_0007(obj);
            break;
        case LAVA_PIT_STATE_RESET_WAIT:
            StageLavaPit_Leaf_0008(obj);
            break;
        default:
            break;
    }
}

void *StageLavaPit_Leaf_0001(void *arg) {
    LavaPitObject *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    u8 state;

    obj->state_depth = depth;
    obj->state_slots[depth].step++;
    state = obj->state_slots[depth].state;
    StageLavaPit_DispatchMain(obj, state);
    obj->state_depth = (s16)(obj->state_depth - 1);
    return NULL;
}

void *StageLavaPit_Math_0002(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitSpawnDesc *desc = obj->spawn_desc;
    LavaPitFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    const LavaPitConfig *cfg;
    s16 depth;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return NULL;
    }

    cfg = &sLavaPitConfigs[desc->config_index];
    obj->config = cfg;

    fig->flags |= 0x0020U;
    fig->flags |= 0x0040U;
    fig->flags |= 0x0800U;
    fig->flags |= 0x0100U;
    fig->segment_base = gGameState.state_field_2B14;
    fig->dlist_offset = cfg->dlist_offset;
    memcpy(&fig->matrix_ref, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->draw_ref, &gGameState.state_field_007C, sizeof(u32));

    WorldGen_Leaf_0036(obj, fig);

    obj->fall_accum = 0.0f;
    obj->state_flags = cfg->init_flags;
    obj->saved_callback = obj->callback;
    obj->callback = StageLavaPit_Leaf_0010;

    if (StageLavaPit_Leaf_0011(obj) == 0) {
        obj->callback(obj);
        return NULL;
    }

    obj->state_flags |= 0x1000U;
    if (obj->spawn_desc != NULL) {
        WorldGen_Leaf_0039(obj);
    }

    CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 1);
    depth = obj->state_depth;
    obj->state_slots[depth].step++;
    StageLavaPit_DispatchMain(obj, obj->state_slots[depth].state);
    return NULL;
}

void *StageLavaPit_Step_0003(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFigure *fig = obj->figure;
    Vec3f *fig_pos = &fig->pos;
    s16 depth;
    u16 flags;

    if (WorldGen_Step_0034(obj, fig_pos) != 0) {
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 2);
        depth = obj->state_depth;
        obj->state_slots[depth].step++;
        StageLavaPit_DispatchMain(obj, obj->state_slots[depth].state);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_slots[depth].step++;
    StageLavaPit_DispatchMain(obj, (u8)(obj->state_slots[depth].state + 3));
    obj->state_depth = (s16)(obj->state_depth - 1);

    memcpy(&fig->matrix_ref, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->draw_ref, &gGameState.state_field_007C, sizeof(u32));
    StageLavaPit_Leaf_0012(obj);

    flags = obj->state_flags;
    if ((flags & 0x0010U) != 0U) {
        if (StageLavaPit_Leaf_0014(obj) != 0) {
            obj->state_flags &= (u16)~0x0010U;
            return NULL;
        }
        obj->state_flags |= 0x0020U;
        obj->state_flags &= (u16)~0x0010U;
        obj->state_flags |= 0x0040U;
        return NULL;
    }

    if ((flags & 0x0020U) != 0U) {
        if (StageLavaPit_Leaf_0015(obj, fig_pos) == 0) {
            obj->state_flags &= (u16)~0x0020U;
            Archive_Math_0176(0x1A7U, fig_pos);
            Archive_Math_0176(0x2CBU, fig_pos);
            Archive_Math_0176(0x366U, fig_pos);
        }
    }

    return NULL;
}

void StageLavaPit_Leaf_0004(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFigure *fig = obj->figure;
    const LavaPitConfig *cfg = obj->config;
    LavaPitPlayerActor *player = NULL;
    Vec3f target_pos;
    f32 dist;

    obj->timer_counter++;
    if (obj->timer_counter < cfg->delay_frames) {
        return;
    }

    obj->timer_counter = 0;
    target_pos.x = (f32)cfg->target_x;
    target_pos.y = 0.0f;
    target_pos.z = (f32)cfg->target_z;

    memcpy(&player, &gWorkMem_0460, sizeof(gWorkMem_0460));
    dist = WorldGen_Math_0148(&target_pos, &player->pos);
    if ((f32)cfg->trigger_radius >= dist) {
        obj->timer_counter = 0;
        obj->state_flags &= (u16)~0x1000U;
        Archive_Math_0176(0x27DU, &fig->pos);
        Archive_Math_0176(0x36AU, &fig->pos);
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageLavaPit_Leaf_0005(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFigure *fig = obj->figure;

    fig->pos.y -= (f32)obj->timer_counter * 0.326666653f;
    if ((obj->state_flags & 0x0040U) == 0U) {
        if (fig->pos.y <= 30.0) {
            obj->state_flags |= 0x0010U;
        }
    }

    obj->timer_counter++;
    if (fig->pos.y <= 0.0) {
        obj->timer_counter = 0;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageLavaPit_Leaf_0006(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitSpawnDesc *desc = obj->spawn_desc;
    LavaPitFigure *fig = obj->figure;

    if ((obj->state_flags & 0x0001U) != 0U) {
        f32 decay;

        obj->fall_accum += 1.20000005f;
        decay = 6.0f - obj->fall_accum;
        if (decay > 0.0f) {
            fig->pos.x += decay * ((f32)sins(desc->yaw) / 32768.0f);
            fig->pos.z += decay * ((f32)coss(desc->yaw) / 32768.0f);
        }
    }

    fig->pos.y -= 0.5f;
    obj->timer_counter++;
    if (obj->timer_counter >= 0x18U) {
        obj->timer_counter = 0;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageLavaPit_Leaf_0007(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFigure *fig = obj->figure;

    fig->pos.y -= 0.5f;
    if (fig->pos.y <= -40.0) {
        obj->timer_counter = 0;
        CoreObj_Leaf_0039(obj->state_slots, &obj->state_depth);
    }
}

void StageLavaPit_Leaf_0008(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFigure *fig = obj->figure;

    obj->timer_counter++;
    if (fig->child_ptr == NULL) {
        Archive_Leaf_0097(&fig->pos, &obj->spawn_desc->pos);
        obj->timer_counter = 0;
        obj->fall_accum = 0.0f;
        obj->state_flags = obj->config->init_flags;
        obj->state_flags |= 0x1000U;
        obj->state_flags &= (u16)~0x0040U;
        CoreObj_Leaf_0044(obj->state_slots, &obj->state_depth, 0);
    }
}

s32 StageLavaPit_Leaf_0009(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFlameNode *flame = obj->flame;

    if (obj->next_sibling == NULL) {
        obj->callback(obj);
        return 0;
    }

    if (flame != NULL) {
        flame->destroy_flag = 1;
        obj->flame = NULL;
    }

    return 0;
}

void StageLavaPit_Leaf_0010(void *arg) {
    LavaPitObject *obj = arg;

    if (obj->effect != NULL) {
        Flags_SetHighBit16(obj->effect);
    }
    obj->saved_callback(obj);
}

s32 StageLavaPit_Leaf_0011(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitEffect *effect = GfxVfx_Step_0012(obj->figure, 0, 0);

    if (effect == NULL) {
        return 0;
    }

    obj->effect = effect;
    effect->mode_flags = (effect->mode_flags & (u16)~0x0003U) | 0x0003U;
    effect->mode_flags = (effect->mode_flags & (u16)~0x0600U) | 0x0400U;
    effect->kind = 2;
    effect->param_06 = 0x1B58;
    effect->rot.x = 0;
    effect->rot.y = 0;
    effect->rot.z = 0;
    effect->offset.x = 0.0f;
    effect->offset.y = 0.0f;
    effect->offset.z = 0.0f;
    effect->intensity = 222.0f;
    effect->scale = 1.0f;
    return 1;
}

s32 StageLavaPit_Leaf_0012(void *arg) {
    LavaPitObject *obj = arg;

    obj->effect->flags |= 0x0900;
    return 0;
}

void StageLavaPit_Leaf_0013(void) {
}

s32 StageLavaPit_Leaf_0014(void *arg) {
    LavaPitObject *obj = arg;
    LavaPitFlameNode *flame = CoreObj_Step_0054(obj, 0x2180);

    obj->flame = flame;
    if (flame == NULL) {
        return 1;
    }
    return 0;
}

s32 StageLavaPit_Leaf_0015(void *arg, void *pos_arg) {
    LavaPitObject *obj = arg;
    LavaPitFlameNode *flame = obj->flame;
    Vec3f *src_pos = pos_arg;

    if (flame == NULL) {
        return 1;
    }

    flame->pos_x = src_pos->x;
    flame->pos_y = 0.125f;
    flame->pos_z = src_pos->z;
    flame->lifetime = 2000.0f;
    return 0;
}
