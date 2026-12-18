/*
 * Graveyard stage effects: ambient mist particles, torch flames/lighting,
 * time-of-day skybox/archive switching, and child spark spawners.
 */
#include "game_api.h"
#include "stages/stage_graveyard.h"

#include <string.h>

static const GraveyardMistEmitter sGraveyardMistEmitters[3] = {
    { 24, -40, -260, 0x0000U },
    { -17, -40, -301, 0x5000U },
    { -7, 10, -260, 0xB000U },
};

static const GraveyardChildSpawnDesc sGraveyardChildSpawns[4] = {
    { -252, -30, -231, 2, 10, 5 },
    { 135, -56, -280, 3, 10, 5 },
    { 135, -50, -200, 4, 10, 5 },
    { 150, -50, -421, 5, 8, 8 },
};

void StageGraveyard_Math_0001(void *node) {
    GraveyardMistNode *obj = node;
    GraveyardSpawnInfo *spawn = obj->spawn_info;
    u16 frame_tick = 0;
    s32 i;

    if (obj->initialized == 0) {
        if (spawn != NULL) {
            WorldGen_Leaf_0039(obj);
        }
        obj->initialized = 1;
    }

    if (WorldGen_Step_0034(obj, &spawn->pos) != 0) {
        obj->callback(obj);
        return;
    }

    memcpy(&frame_tick, &gWorkMem_0421, sizeof(frame_tick));
    if ((frame_tick % 8) != 0) {
        return;
    }

    for (i = 0; i < 3; i++) {
        const GraveyardMistEmitter *emitter = &sGraveyardMistEmitters[i];
        s16 rand_sin_x = sins(0x4000U);
        s32 rand_dist_x = (s32)((u32)CoreObj_Leaf_0102(0x10) & 0xFFFFU);
        f32 dir_sin = (f32)sins(emitter->angle) / 32768.0f;
        Vec3f pos;
        s16 rand_sin_z;
        s32 rand_dist_z;
        f32 dir_cos;
        f32 offset_z;
        void *sprite;

        pos.x = dir_sin * ((f32)(rand_dist_x - 8) * ((f32)rand_sin_x / 32768.0f));

        rand_sin_z = sins(0x4000U);
        rand_dist_z = (s32)((u32)CoreObj_Leaf_0102(0x10) & 0xFFFFU);
        dir_cos = (f32)coss(emitter->angle) / 32768.0f;
        offset_z = dir_cos * ((f32)(rand_dist_z - 8) * ((f32)rand_sin_z / 32768.0f));

        pos.x += (f32)emitter->x;
        pos.y = (f32)emitter->y;
        pos.z = offset_z + (f32)emitter->z;

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f scale = { 2.0f, 2.0f, 2.0f };
            GraveyardSpriteUpdateFn update_fn = StageGraveyard_Leaf_0002;
            void *update_cb = NULL;

            UiSprite_Math_0138(sprite, &scale, 0x2000U);
            UiSprite_Step_0144(sprite, (s32)0xA0A0A0FFU, 0x800U);
            UiSprite_Step_0147(sprite, 0xFU);
            memcpy(&update_cb, &update_fn,
                   sizeof(update_cb) < sizeof(update_fn) ? sizeof(update_cb) : sizeof(update_fn));
            UiSprite_Step_0152(sprite, update_cb);
        }
    }
}

void *StageGraveyard_Leaf_0002(void *sprite) {
    s32 color = UiSprite_Step_0143(sprite, 0x800U);
    Vec3f scale;

    if ((color & 0xFF) != 0) {
        color -= 2;
    }
    UiSprite_Step_0144(sprite, color, 0x800U);

    scale.x = 1.00625002f;
    scale.y = 1.00625002f;
    scale.z = 1.00625002f;
    return UiSprite_Math_0138(sprite, &scale, 0x2000U);
}

void *StageGraveyard_Leaf_0003(void *node) {
    GraveyardTorchNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    GraveyardStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter++;

    switch (slot->step) {
        case GRAVEYARD_STEP_INIT:
            StageGraveyard_Math_0004(obj);
            break;
        case GRAVEYARD_STEP_UPDATE:
            StageGraveyard_Leaf_0005(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

void StageGraveyard_Math_0004(void *node) {
    GraveyardTorchNode *obj = node;
    GraveyardSpawnInfo *spawn = obj->spawn_info;
    void *fire_sprite;
    s32 light_bits;
    void *light_handle = NULL;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x68) != 0) {
        obj->callback(obj);
        return;
    }

    fire_sprite = UiSprite_Step_0113(0x15, 0x15, &spawn->pos, 0x20000000);
    obj->fire_sprite = fire_sprite;
    if (fire_sprite != NULL) {
        Vec3f scale = { 4.0f, 4.0f, 4.0f };

        UiSprite_Math_0138(fire_sprite, &scale, 0x2000U);
        UiSprite_Step_0142(fire_sprite, 0x5A, 0, 8);
    }

    light_bits = ActorCore_Math_0059(NULL, &spawn->pos, 2.0f);
    memcpy(&light_handle, &light_bits,
           sizeof(light_handle) < sizeof(light_bits) ? sizeof(light_handle) : sizeof(light_bits));
    obj->light_handle = light_handle;
    if (light_handle != NULL) {
        GraveyardLightState *light = UiSprite_Step_0162(light_handle);

        light->scale = 0.800000012f;
        light = UiSprite_Step_0162(light_handle);
        light->flags |= 2U;
    }

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageGraveyard_Leaf_0005(void *node) {
    GraveyardTorchNode *obj = node;
    GraveyardSpawnInfo *spawn = obj->spawn_info;
    void *raw_target = gStaticData_1622;
    GraveyardTargetHolder *target_holder = raw_target;
    GraveyardTargetPos *target = target_holder->target;
    void *fire_sprite = obj->fire_sprite;
    void *light_handle = obj->light_handle;
    u16 angle;
    Vec3f sprite_pos;

    if (fire_sprite == NULL) {
        fire_sprite = UiSprite_Step_0113(0x15, 0x15, &spawn->pos, 0x20000000);
        obj->fire_sprite = fire_sprite;
        if (fire_sprite == NULL) {
            return;
        }
        {
            Vec3f scale = { 4.0f, 4.0f, 4.0f };

            UiSprite_Math_0138(fire_sprite, &scale, 0x2000U);
            UiSprite_Step_0142(fire_sprite, 0x5A, 0, 8);
        }
    }

    if (light_handle == NULL) {
        s32 light_bits = ActorCore_Math_0059(NULL, &spawn->pos, 2.0f);

        memcpy(&light_handle, &light_bits,
               sizeof(light_handle) < sizeof(light_bits) ? sizeof(light_handle) : sizeof(light_bits));
        obj->light_handle = light_handle;
        if (light_handle != NULL) {
            GraveyardLightState *light = UiSprite_Step_0162(light_handle);

            light->scale = 1.0f;
            light = UiSprite_Step_0162(light_handle);
            light->flags |= 2U;
        }
    }

    if (WorldGen_Step_0034(obj, &spawn->pos) != 0) {
        UiSprite_Step_0153(fire_sprite);
        UiSprite_Step_0154(light_handle);
        obj->callback(obj);
        return;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x68) != 0) {
        UiSprite_Step_0153(fire_sprite);
        UiSprite_Step_0154(light_handle);
        obj->callback(obj);
        return;
    }

    if (light_handle != NULL) {
        void *cam_raw = NULL;
        GraveyardCameraState *cam;
        GraveyardLightState *light;

        memcpy(&cam_raw, &gWorkMem_0460,
               sizeof(cam_raw) < sizeof(gWorkMem_0460) ? sizeof(cam_raw) : sizeof(gWorkMem_0460));
        cam = cam_raw;
        light = UiSprite_Step_0162(light_handle);
        if (cam->pos_y > -7.0f) {
            light->flags |= 2U;
        } else {
            light->flags &= ~2U;
        }
    }

    angle = (u16)CoreObj_Math_0112(target->x - spawn->pos.x, target->z - spawn->pos.z);
    sprite_pos.x = (((f32)sins(angle) / 32768.0f) * 8.0f) + spawn->pos.x;
    sprite_pos.y = spawn->pos.y;
    sprite_pos.z = (((f32)coss(angle) / 32768.0f) * 8.0f) + spawn->pos.z;
    UiSprite_Math_0136(fire_sprite, &sprite_pos, 0x8000U);

    if ((obj->state_stack[obj->state_depth].counter % 4) == 0) {
        s32 angle_offset = CoreObj_Leaf_0102(0x2000);
        u16 ember_angle = (u16)((s32)angle + angle_offset - 0x1000);
        s32 rand_height_raw = CoreObj_Leaf_0102(0x50);
        f32 rand_height = (rand_height_raw < 0)
            ? ((f32)rand_height_raw + 4294967296.0f)
            : (f32)rand_height_raw;
        Vec3f ember_pos;
        void *ember_sprite;

        ember_pos.x = (((f32)sins(ember_angle) / 32768.0f) * 10.0f) + spawn->pos.x;
        ember_pos.y = ((rand_height / 10.0f) + spawn->pos.y) - 13.0f;
        ember_pos.z = (((f32)coss(ember_angle) / 32768.0f) * 10.0f) + spawn->pos.z;

        ember_sprite = UiSprite_Step_0113(0x14, 0x14, &ember_pos, 0x20000000);
        if (ember_sprite != NULL) {
            Vec3f ember_scale = { 0.5f, 0.5f, 0.5f };

            UiSprite_Math_0138(ember_sprite, &ember_scale, 0x2000U);
            UiSprite_Step_0150(ember_sprite, 0x10U);
        }
    }
}

void *StageGraveyard_Leaf_0006(void *node) {
    GraveyardSkyNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    GraveyardStateSlot *slot;

    obj->time_of_day = (((((gGameState.state_field_285C * 7) + gGameState.state_field_285E + 1) & 1) * 0x278D00) +
                        (gGameState.state_field_2860 * 0x1A5E0) +
                        (gGameState.state_field_2862 * 0x708) +
                        (gGameState.state_field_2864 * 0x1E)) /
                       100;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter++;

    switch (slot->step) {
        case GRAVEYARD_STEP_INIT:
            StageGraveyard_Step_0007(obj);
            break;
        case GRAVEYARD_STEP_UPDATE:
            StageGraveyard_Leaf_0008(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

s32 StageGraveyard_Step_0007(void *node) {
    GraveyardSkyNode *obj = node;
    s32 time_of_day;

    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    time_of_day = obj->time_of_day;

    if (time_of_day < 0x14BE) {
        gWorkMem_0480 = 2U;
        Archive_Step_0184(0x133);
    } else if (time_of_day < 0x4B96) {
        gWorkMem_0480 = 0U;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 1);
    } else if (time_of_day < 0x79FE) {
        gWorkMem_0480 = 1U;
        Archive_Step_0184(0x134);
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 2);
    } else if (time_of_day < 0xB0D6) {
        gWorkMem_0480 = 0U;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(&obj->state_stack[0], &obj->state_depth, 3);
    } else {
        gWorkMem_0480 = 2U;
        Archive_Step_0184(0x133);
    }

    return WorldGen_Leaf_0039(obj);
}

void *StageGraveyard_Leaf_0008(void *node) {
    GraveyardSkyNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    GraveyardStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter++;

    switch (slot->step) {
        case GRAVEYARD_SKY_DAWN_WAIT:
            StageGraveyard_Step_0009(obj);
            break;
        case GRAVEYARD_SKY_DAY_WAIT:
            StageGraveyard_Step_0010(obj);
            break;
        case GRAVEYARD_SKY_DUSK_WAIT:
            StageGraveyard_Step_0011(obj);
            break;
        case GRAVEYARD_SKY_NIGHT_WAIT:
            StageGraveyard_Step_0012(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

void StageGraveyard_Step_0009(void *node) {
    GraveyardSkyNode *obj = node;
    s32 time_of_day;

    if (obj->wait_timer < 0x78) {
        obj->wait_timer++;
        return;
    }

    if (Archive_Step_0136(0x133U) == 0) {
        Archive_Step_0184(0x133);
    }

    time_of_day = obj->time_of_day;
    if ((time_of_day < 0xB0D6) && (time_of_day >= 0x14BF)) {
        obj->wait_timer = 0;
        gWorkMem_0480 = 0U;
        Archive_Step_0184(0x3E9);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageGraveyard_Step_0010(void *node) {
    GraveyardSkyNode *obj = node;

    if (obj->wait_timer < 0x78) {
        obj->wait_timer++;
        return;
    }

    if (Archive_Step_0136(0x132U) == 0) {
        Archive_Step_0184(0x132);
    }

    if (obj->time_of_day >= 0x4B97) {
        obj->wait_timer = 0;
        gWorkMem_0480 = 1U;
        Archive_Step_0184(0x3E7);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageGraveyard_Step_0011(void *node) {
    GraveyardSkyNode *obj = node;

    if (obj->wait_timer < 0x78) {
        obj->wait_timer++;
        return;
    }

    if (Archive_Step_0136(0x134U) == 0) {
        Archive_Step_0184(0x134);
    }

    if (obj->time_of_day >= 0x79FF) {
        obj->wait_timer = 0;
        gWorkMem_0480 = 0U;
        Archive_Step_0184(0x3EA);
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageGraveyard_Step_0012(void *node) {
    GraveyardSkyNode *obj = node;

    if (obj->wait_timer < 0x78) {
        obj->wait_timer++;
        return;
    }

    if (Archive_Step_0136(0x132U) == 0) {
        Archive_Step_0184(0x132);
    }

    if (obj->time_of_day >= 0xB0D7) {
        obj->wait_timer = 0;
        gWorkMem_0480 = 2U;
        Archive_Step_0184(0x3E6);
        CoreObj_Leaf_0044(&obj->state_stack[0], &obj->state_depth, 0);
    }
}

void *StageGraveyard_Leaf_0013(void *node) {
    GraveyardSpawnerNode *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    GraveyardStateSlot *slot;

    obj->state_depth = depth;
    slot = &obj->state_stack[depth];
    slot->counter++;

    switch (slot->step) {
        case GRAVEYARD_STEP_INIT:
            StageGraveyard_Math_0014(obj);
            break;
        case GRAVEYARD_STEP_UPDATE:
            StageGraveyard_Step_0015(obj);
            break;
        default:
            break;
    }

    obj->state_depth--;
    return NULL;
}

void StageGraveyard_Math_0014(void *node) {
    GraveyardSpawnerNode *obj = node;
    GraveyardSpawnInfo *spawn = obj->spawn_info;
    void *buf;
    s32 buf_bits = 0;
    Vec3f offset = { 0.0f, 12.0f, 5.0f };
    void *sprite;
    GraveyardSpawnerNode *child;
    u32 variant_idx;
    const GraveyardChildSpawnDesc *desc;

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x69) != 0) {
        obj->callback(obj);
        return;
    }

    buf = CoreObj_Math_0131(0x1000, gWorkMem_0319[0]);
    obj->alloc_buf = buf;
    if (buf == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, buf);

    memcpy(&buf_bits, &buf,
           sizeof(buf_bits) < sizeof(buf) ? sizeof(buf_bits) : sizeof(buf));
    sprite = UiSprite_Step_0114(buf_bits, 0x15, 0x15, &offset, NULL, 0x20000000);
    obj->spark_sprite = sprite;
    if (sprite != NULL) {
        Vec3f scale = { 0.100000001f, 0.100000001f, 0.100000001f };
        s16 param_a = (s16)((CoreObj_Leaf_0102(0xF) * 4) + 0x1E);
        s16 param_b = (s16)((CoreObj_Leaf_0102(0xF) * 6) + 0x3C);

        UiSprite_Math_0138(sprite, &scale, 0x2000U);
        UiSprite_Step_0142(sprite, param_a, param_b, 0x20);
        UiSprite_Step_0151(sprite, 2, 0x40U);
    }

    child = ObjectNode_CreateChild(obj, 0x2018);
    if (child == NULL) {
        obj->callback(obj);
        return;
    }

    variant_idx = ((u32)spawn->variant_id - 1U) & 0xFFFFU;
    if (variant_idx >= 4U) {
        obj->callback(obj);
        return;
    }

    desc = &sGraveyardChildSpawns[variant_idx];
    obj->child_spawn.pos.x = (f32)desc->x;
    obj->child_spawn.pos.y = (f32)desc->y;
    obj->child_spawn.pos.z = (f32)desc->z;
    obj->child_spawn.actor_id = 0x2018U;
    obj->child_spawn.variant_id = desc->variant_id;
    obj->child_spawn.param_14 = desc->param_a;
    obj->child_spawn.param_16 = desc->param_b;
    child->spawn_info = &obj->child_spawn;

    if (obj->spawn_info != NULL) {
        WorldGen_Leaf_0039(obj);
    }
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageGraveyard_Step_0015(void *node) {
    GraveyardSpawnerNode *obj = node;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        if (obj->spark_sprite != NULL) {
            UiSprite_Step_0153(obj->spark_sprite);
        }
        obj->callback(obj);
        return;
    }

    if (CoreObj_Leaf_0106(gWorkMem_0431, 0x69) != 0) {
        if (obj->spark_sprite != NULL) {
            UiSprite_Step_0153(obj->spark_sprite);
        }
        obj->callback(obj);
    }
}
