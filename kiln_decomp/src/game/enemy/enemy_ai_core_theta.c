/* Enemy AI core theta: script-driven enemy effect, sound, and particle controller. */

#include <string.h>
#include "game_api.h"
#include "enemy/enemy_ai_core_theta.h"

static const EnemyThetaScriptEntry sStage33ScriptTable[] = {
    { ENEMY_THETA_CMD_5, 0, 0x005A, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x00B4, 0, 0x03B3 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B3 },
    { ENEMY_THETA_CMD_5, 0, 0x00B4, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B3 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B3 },
};

static const EnemyThetaScriptEntry sStage34ScriptTable[] = {
    { ENEMY_THETA_CMD_5, 0, 0x005A, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B3 },
    { ENEMY_THETA_CMD_5, 0, 0x00B4, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x00B4, 0, 0x03B3 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B2 },
    { ENEMY_THETA_CMD_5, 0, 0x0000, 0, 0x03B3 },
};

static const EnemyThetaScriptEntry sStage37ScriptTable[] = {
    { ENEMY_THETA_CMD_4, 0, 0x0000, 0, 0x03AA },
    { ENEMY_THETA_CMD_4, 0, 0x0000, 0, 0x03AB },
    { ENEMY_THETA_CMD_4, 0, 0x0000, 0, 0x03AC },
    { ENEMY_THETA_CMD_4, 0, 0x0000, 0, 0x03AA },
    { ENEMY_THETA_CMD_4, 0, 0x0000, 0, 0x03AB },
};

static const EnemyThetaScriptEntry sStage40ScriptTable[] = {
    { ENEMY_THETA_CMD_2, 0, 0x0000, 0, 0x03AA },
    { ENEMY_THETA_CMD_3, 0, 0x0000, 0, 0x03AB },
    { ENEMY_THETA_CMD_2, 0, 0x00F0, 0, 0x03AC },
    { ENEMY_THETA_CMD_2, 0, 0x0000, 0, 0x03AA },
    { ENEMY_THETA_CMD_3, 0, 0x0000, 0, 0x03AB },
    { ENEMY_THETA_CMD_2, 0, 0x00F0, 0, 0x03AC },
};

static const EnemyThetaScriptEntry sStage41ScriptTable[] = {
    { ENEMY_THETA_CMD_2, 0, 0x00F0, 0, 0x03AA },
    { ENEMY_THETA_CMD_2, 0, 0x003C, 0, 0x03AB },
    { ENEMY_THETA_CMD_2, 0, 0x0078, 0, 0x03AC },
    { ENEMY_THETA_CMD_2, 0, 0x00B4, 0, 0x03AA },
    { ENEMY_THETA_CMD_2, 0, 0x0000, 0, 0x03AB },
};

void *EnemyCore_Leaf_0113(void *arg) {
    EnemyThetaObject *obj = arg;
    s16 depth = (s16)(obj->state_depth + 1);
    EnemyThetaStateSlot *slot = &obj->state_stack[depth];
    void *table_raw = gStaticData_1597;
    const EnemyThetaStepFn *step_table = table_raw;

    obj->state_depth = depth;
    slot->count++;
    step_table[slot->step_id](obj);
    obj->state_depth--;
    return NULL;
}

void EnemyCore_Leaf_0114(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaActor *actor = obj->actor;
    EnemyThetaState *state = CoreObj_Step_0067(obj, 0, 0x28, 0);
    const EnemyThetaScriptEntry *script_table = NULL;
    void *mode_raw = &gWorkMem_0445;
    const s16 *mode_ptr = mode_raw;

    if (state == NULL) {
        obj->callback(obj);
        return;
    }

    switch (*mode_ptr) {
    case ENEMY_THETA_MODE_33:
        script_table = sStage33ScriptTable;
        break;
    case ENEMY_THETA_MODE_34:
        script_table = sStage34ScriptTable;
        break;
    case ENEMY_THETA_MODE_37:
        script_table = sStage37ScriptTable;
        break;
    case ENEMY_THETA_MODE_40:
        script_table = sStage40ScriptTable;
        break;
    case ENEMY_THETA_MODE_41:
        script_table = sStage41ScriptTable;
        break;
    default:
        break;
    }

    state->script = &script_table[actor->script_index];
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void EnemyCore_Step_0115(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;
    const EnemyThetaScriptEntry *script = state->script;

    switch (script->cmd) {
    case ENEMY_THETA_CMD_1:
    case ENEMY_THETA_CMD_5:
        if (script->delay == 0) {
            state->timer = 0;
        } else {
            void *rand_raw = &gWorkMem_0421;
            const u16 *rand_ptr = rand_raw;

            state->timer = (*rand_ptr) % script->delay;
        }
        break;
    case ENEMY_THETA_CMD_2:
    case ENEMY_THETA_CMD_3:
        EnemyCore_Math_0119(obj);
        break;
    case ENEMY_THETA_CMD_4:
        PlayerCore_Math_0002(obj);
        break;
    default:
        break;
    }

    state->saved_callback = obj->callback;
    obj->callback = EnemyCore_Step_0118;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void EnemyCore_Leaf_0116(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;

    if (state->timer == 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        return;
    }
    state->timer--;
}

void EnemyCore_Step_0117(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;

    if (WorldGen_Step_0034(obj, &obj->actor->pos) != 0) {
        obj->callback(obj);
        return;
    }

    switch (state->script->cmd) {
    case ENEMY_THETA_CMD_2:
    case ENEMY_THETA_CMD_3:
        EnemyCore_Step_0120(obj);
        break;
    case ENEMY_THETA_CMD_4:
        PlayerCore_Math_0003(obj);
        break;
    case ENEMY_THETA_CMD_5:
        PlayerCore_Step_0007(obj);
        break;
    default:
        break;
    }
}

void EnemyCore_Step_0118(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;

    if (state->effect != NULL) {
        Flags_SetHighBit16(state->effect);
    }
    if (Archive_Step_0220(state->sound_handle) != 0) {
        Archive_Step_0211(state->sound_handle);
        state->sound_handle = 0;
    }
    state->saved_callback(obj);
}

void EnemyCore_Math_0119(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;
    void *alloc_ptr = CoreObj_Math_0131(0x1000, gWorkMem_0319[0]);
    f32 angle = 0.0f;
    EnemyThetaEffect *effect;

    obj->alloc_ptr = alloc_ptr;
    if (alloc_ptr == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, alloc_ptr);

    if (gWorkMem_0432 & 0x10U) {
        angle = (f32)GfxVfx_Leaf_0060(10.0f);
    } else if (gWorkMem_0432 & 0x20U) {
        angle = (f32)GfxVfx_Leaf_0060(15.0f);
    } else if (gWorkMem_0432 & 0x40U) {
        angle = (f32)GfxVfx_Leaf_0060(20.0f);
    }

    effect = GfxVfx_Step_0012(alloc_ptr, 1, 0x100);
    if (effect == NULL) {
        obj->callback(obj);
        return;
    }

    state->effect = effect;
    effect->render_flags = (u16)((effect->render_flags & 0xF9FFU) | 0x400U);
    effect->kind = 4;
    effect->rot.x = 0x4000;
    effect->rot.y = 0;
    effect->rot.z = 0;
    effect->range = 50.0f;
    effect->angle = (s16)angle;
    effect->offset.x = 0.0f;
    effect->offset.y = 0.0f;
    effect->offset.z = 0.0f;
    effect->speed = 6.0f;
    state->timer = state->script->delay;
}

s32 EnemyCore_Step_0120(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;

    if (state->script->cmd == 3) {
        state->phase = 1;
    }

    if (state->phase == 0) {
        EnemyCore_Step_0121(obj);
    } else if (state->phase == 1) {
        EnemyCore_Math_0122(obj);
    }

    if (state->phase == 1) {
        state->effect->status_flags |= 0x100U;
    } else {
        state->effect->status_flags &= 0xFEFFU;
    }

    return 0;
}

void EnemyCore_Step_0121(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;

    if (Archive_Step_0220(state->sound_handle) != 0) {
        Archive_Step_0211(state->sound_handle);
        state->sound_handle = 0;
    }

    state->timer = (state->timer + 1U) % 240U;
    if (state->timer == 0U) {
        state->phase = 1;
    }
}

void EnemyCore_Math_0122(void *arg) {
    EnemyThetaObject *obj = arg;
    EnemyThetaState *state = obj->state;
    EnemyThetaActor *actor = obj->actor;

    state->timer = (state->timer + 1U) % 120U;
    if (state->timer == 0U) {
        state->phase = 0;
        return;
    }

    if ((state->timer % 3U) != 0U) {
        return;
    }

    {
        Vec3f spawn_pos;
        void *particle_obj;

        spawn_pos.x = actor->pos.x;
        spawn_pos.y = actor->pos.y;
        spawn_pos.z = actor->pos.z;
        particle_obj = UiSprite_Step_0113(6, 6, &spawn_pos, 0x20800000);
        if (particle_obj != NULL) {
            EnemyThetaParticleData *pdata = UiSprite_Step_0162(particle_obj);

            if (pdata == NULL) {
                UiSprite_Step_0154(particle_obj);
            } else {
                s16 signs[2];
                u16 rand_val;
                u16 yaw;
                u16 pitch;
                s16 sin_yaw;
                s16 sin_pitch;
                s16 cos_yaw;
                s16 cos_zero;
                s16 cos_pitch;
                Vec3f scale;

                memcpy(signs, &gStaticData_1598, sizeof(signs));

                rand_val = (u16)CoreObj_Leaf_0102(0x400);
                yaw = (u16)((signs[CoreObj_Leaf_0102(2)] * rand_val) + (u16)actor->yaw + 0x4000U);

                rand_val = (u16)CoreObj_Leaf_0102(0x400);
                pitch = (u16)((signs[CoreObj_Leaf_0102(2)] * rand_val) + (u16)actor->pitch);

                state->effect->rot.x = (s16)(yaw - (u16)actor->yaw);

                sin_yaw = sins(yaw);
                sin_pitch = sins(pitch);
                pdata->vel.x = ((f32)sin_pitch / 32768.0f) * ((f32)sin_yaw / 32768.0f);

                cos_yaw = coss(yaw);
                cos_zero = coss(0);
                pdata->vel.y = ((f32)cos_zero / 32768.0f) * ((f32)cos_yaw / 32768.0f);

                sin_yaw = sins(yaw);
                cos_pitch = coss(pitch);
                pdata->vel.z = ((f32)cos_pitch / 32768.0f) * ((f32)sin_yaw / 32768.0f);

                UiSprite_Step_0152(particle_obj, PlayerCore_Leaf_0001);
                UiSprite_Step_0140(particle_obj, 0x60, 0x80);

                scale.x = kFloatConst_0133;
                scale.y = kFloatConst_0133;
                scale.z = kFloatConst_0133;
                UiSprite_Math_0138(particle_obj, &scale, 0x8000);

                UiSprite_Step_0150(particle_obj, 0xC);
                UiSprite_Step_0147(particle_obj, 8);
                UiSprite_Step_0145(particle_obj, 2);
                UiSprite_Step_0109(particle_obj, 0x10000000, 0x80);
            }
        }
    }

    if (Archive_Step_0220(state->sound_handle) == 0) {
        state->sound_handle = Archive_Step_0209(state->script->sound_id, &actor->pos);
        if (Archive_Step_0220(state->sound_handle) != 0) {
            Archive_Math_0214(state->sound_handle, 10.0f, 160.0f);
            Archive_Math_0215(state->sound_handle, 1.0f, 0.0f);
        }
    }
}
