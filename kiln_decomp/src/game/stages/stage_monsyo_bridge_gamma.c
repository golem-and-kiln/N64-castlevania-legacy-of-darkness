/* Stage logic for the crest bridge lift, screen fade, time-of-day, and effect controllers. */

#include "game_api.h"
#include "stages/stage_monsyo_bridge_gamma.h"

static u64 sBridgeFadeFillDList320[15] = {
    0xE700000000000000ULL,
    0xE3000A0100000000ULL,
    0xD9C0F9FA00000000ULL,
    0xE200001C00504240ULL,
    0xFCFFFFFFFFFFF6FBULL,
    0xEE000000FFFFFFFFULL,
    0xE2001D0000000004ULL,
    0xE2001E0100000000ULL,
    0xE300180100000000ULL,
    0xE3001A0100000030ULL,
    0xF64FC3BC00000000ULL,
    0xE700000000000000ULL,
    0xD9FFFFFF00210005ULL,
    0xE2001D0000000000ULL,
    0xDF00000000000000ULL,
};

static u64 sBridgeFadeFillDListHiRes[15] = {
    0xE700000000000000ULL,
    0xE3000A0100000000ULL,
    0xD9C0F9FA00000000ULL,
    0xE200001C00504240ULL,
    0xFCFFFFFFFFFFF6FBULL,
    0xEE000000FFFFFFFFULL,
    0xE2001D0000000004ULL,
    0xE2001E0100000000ULL,
    0xE300180100000000ULL,
    0xE3001A0100000030ULL,
    0xF69FC77C00000000ULL,
    0xE700000000000000ULL,
    0xD9FFFFFF00210005ULL,
    0xE2001D0000000000ULL,
    0xDF00000000000000ULL,
};

static void stage_bridge_sync_figure_colors(StageMonsyoBridgeFigure *fig) {
    memcpy(fig->color, &gGameState.state_field_2B0C, sizeof(fig->color));
    memcpy(fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));
}

static void stage_bridge_spawn_splash_sprite(Vec3f *pos, f32 scale_val) {
    void *sprite = UiSprite_Step_0113(0x1E, 0x1E, pos, 0x20000000);

    if (sprite != NULL) {
        Vec3f sprite_scale;

        UiSprite_Step_0144(sprite, 0x574830FF, 0x800);
        UiSprite_Step_0144(sprite, 0x574830FF, 0x400);
        sprite_scale.x = scale_val;
        sprite_scale.y = scale_val;
        sprite_scale.z = scale_val;
        UiSprite_Math_0138(sprite, &sprite_scale, 0x8000);
        UiSprite_Step_0152(sprite, StageMonsyoBridge_Leaf_0096);
    }
}

void StageMonsyoBridge_Leaf_0076(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;
    StageMonsyoBridgeSpawnInfo *spawn = obj->spawn_info;

    stage_bridge_sync_figure_colors(fig);

    if ((WorldGen_Leaf_0134(0x20) != 0) && (spawn->state_id == 0)) {
        Archive_Math_0176(0x29E, &fig->pos);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    } else if ((WorldGen_Leaf_0134(0x40) != 0) && (spawn->state_id == 1)) {
        Archive_Math_0176(0x29E, &fig->pos);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
    }
}

void StageMonsyoBridge_Math_0077(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;
    StageMonsyoBridgeSpawnInfo *spawn = obj->spawn_info;
    Vec3f sprite_pos;
    f32 frame_rate;
    f32 scale_val;

    stage_bridge_sync_figure_colors(fig);

    fig->pos.y += obj->work.lift.speed;
    if (obj->work.lift.target_y < fig->pos.y) {
        fig->pos.y = obj->work.lift.target_y;
        fig->pos.x = spawn->x;
        fig->pos.z = spawn->z;
        obj->work.lift.tick_count = 0;
        Archive_Step_0184(0x829E);
        Archive_Math_0176(0x27D, &fig->pos);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
        return;
    }

    frame_rate = kFloatConst_0276;
    if ((f64)obj->work.lift.speed < (50.0 / (2.5 * (f64)frame_rate))) {
        obj->work.lift.speed = (f32)((f64)obj->work.lift.speed + (0.5 / (f64)frame_rate));
    }

    obj->work.lift.tick_count += 1;
    if ((obj->work.lift.tick_count % 6) == 0) {
        s32 angle_x = (CoreObj_Leaf_0102(0x10) << 12) & 0xFFFF;
        s32 angle_z;

        sprite_pos.x = (f32)((((f64)(sins(angle_x) / 32768.0f)) * 20.0) + (f64)fig->pos.x);
        if (fig->pos.y < 0.0f) {
            sprite_pos.y = fig->pos.y;
        } else {
            sprite_pos.y = 0.0f;
        }
        angle_z = (CoreObj_Leaf_0102(0x10) << 12) & 0xFFFF;
        sprite_pos.z = (f32)((((f64)(coss(angle_z) / 32768.0f)) * 20.0) + (f64)fig->pos.z);

        if (fig->pos.y < 0.0f) {
            scale_val = 0.800000012f;
        } else {
            scale_val = 0.400000006f;
        }
        stage_bridge_spawn_splash_sprite(&sprite_pos, scale_val);
    }
}

void StageMonsyoBridge_Math_0078(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;
    StageMonsyoBridgeSpawnInfo *spawn = obj->spawn_info;

    stage_bridge_sync_figure_colors(fig);

    obj->work.lift.tick_count += 1;
    if ((20.0f * kFloatConst_0276) < (f32)obj->work.lift.tick_count) {
        obj->work.lift.tick_count = 0;
        obj->work.lift.speed = 0.0f;
        obj->work.lift.target_y = (f32)((f64)fig->pos.y - 50.0);
        Archive_Math_0176(0x29E, &fig->pos);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        if (spawn->state_id == 0) {
            WorldGen_Leaf_0135(0x20);
        } else {
            WorldGen_Leaf_0135(0x40);
        }
        WorldGen_Leaf_0125(obj);
        obj->callback(obj);
    }
}

void StageMonsyoBridge_Math_0079(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;
    StageMonsyoBridgeSpawnInfo *spawn = obj->spawn_info;
    Vec3f sprite_pos;
    f32 frame_rate;

    stage_bridge_sync_figure_colors(fig);

    fig->pos.y -= obj->work.lift.speed;
    if (fig->pos.y < obj->work.lift.target_y) {
        fig->pos.y = obj->work.lift.target_y;
        obj->work.lift.tick_count = 0;
        obj->work.lift.speed = 0.0f;
        obj->work.lift.target_y = (f32)((f64)fig->pos.y + 50.0);
        if (spawn->state_id == 0) {
            WorldGen_Leaf_0135(0x20);
        } else {
            WorldGen_Leaf_0135(0x40);
        }
        Archive_Step_0184(0x829E);
        Archive_Math_0176(0x27D, &fig->pos);
        CoreObj_Leaf_0044(&obj->state_stack, &obj->state_depth, 1);
        return;
    }

    frame_rate = kFloatConst_0276;
    if ((f64)obj->work.lift.speed < (50.0 / (2.5 * (f64)frame_rate))) {
        obj->work.lift.speed = (f32)((f64)obj->work.lift.speed + (0.5 / (f64)frame_rate));
    }

    obj->work.lift.tick_count += 1;
    if ((obj->work.lift.tick_count % 6) == 0) {
        s32 angle_x = (CoreObj_Leaf_0102(0x10) << 12) & 0xFFFF;
        s32 angle_z;

        sprite_pos.x = (f32)((((f64)(sins(angle_x) / 32768.0f)) * 20.0) + (f64)fig->pos.x);
        sprite_pos.y = -20.0f;
        angle_z = (CoreObj_Leaf_0102(0x10) << 12) & 0xFFFF;
        sprite_pos.z = (f32)((((f64)(sins(angle_z) / 32768.0f)) * 20.0) + (f64)fig->pos.z);

        stage_bridge_spawn_splash_sprite(&sprite_pos, 0.800000012f);
    }
}

s32 StageMonsyoBridge_Step_0080(void *node) {
    StageMonsyoBridgeObject *obj = node;

    WorldGen_Leaf_0125(obj);
    return obj->work.saved_callback(obj);
}

void * StageMonsyoBridge_Leaf_0081(void *node) {
    StageMonsyoBridgeObject *obj = node;
    s16 depth = obj->state_depth + 1;
    s32 slot_base;

    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] += 1;

    switch (obj->state_stack[slot_base + 1]) {
        case BRIDGE_FADE_ROOT_INIT:
            StageMonsyoBridge_Leaf_0082(obj);
            break;
        case BRIDGE_FADE_ROOT_RUN:
            StageMonsyoBridge_Leaf_0083(obj);
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageMonsyoBridge_Leaf_0082(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig;
    u64 *dlist;
    void *param_ptr = NULL;

    memcpy(&param_ptr, gStaticData_1624,
           sizeof(u32) < sizeof(param_ptr) ? sizeof(u32) : sizeof(param_ptr));
    fig = CoreObj_Math_0131(-0x7FFC, param_ptr);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    if (gWorkMem_0404 == 0x140) {
        dlist = sBridgeFadeFillDList320;
    } else {
        dlist = sBridgeFadeFillDListHiRes;
    }

    fig->dlist_phys = osVirtualToPhysical(dlist);
    fig->flags |= 0x800U;
    fig->pos.z = 50.0f;
    WorldGen_Leaf_0133(8);
    obj->work.saved_callback = obj->callback;
    obj->callback = StageMonsyoBridge_Leaf_0087;
    CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
}

void * StageMonsyoBridge_Leaf_0083(void *node) {
    StageMonsyoBridgeObject *obj = node;
    s16 depth = obj->state_depth + 1;
    s32 slot_base;

    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] += 1;

    switch (obj->state_stack[slot_base + 1]) {
        case BRIDGE_FADE_STEP_ARM:
            StageMonsyoBridge_Leaf_0084(obj);
            break;
        case BRIDGE_FADE_STEP_IN:
            StageMonsyoBridge_Leaf_0085(obj);
            break;
        case BRIDGE_FADE_STEP_OUT:
            StageMonsyoBridge_Leaf_0086(obj);
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageMonsyoBridge_Leaf_0084(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;

    if (WorldGen_Leaf_0134(0x10) != 0) {
        WorldGen_Leaf_0135(0x10);
        fig->type_id &= 0x7FFF;
        memset(fig->color, 0xFF, sizeof(fig->color));
        obj->work.fade_alpha = 0xBFFF;
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0085(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;

    if (WorldGen_Leaf_0134(0x10) != 0) {
        WorldGen_Leaf_0135(0x10);
        obj->work.fade_alpha = 0xBFFF;
        return;
    }

    obj->work.fade_alpha = (s32)((f64)obj->work.fade_alpha - (49151.0 / ((f64)kFloatConst_0276 * 0.25)));
    if (obj->work.fade_alpha < 0x3FFF) {
        obj->work.fade_alpha = 0xBFFF;
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
        return;
    }

    fig->color[3] = (u8)(obj->work.fade_alpha >> 8);
}

void StageMonsyoBridge_Leaf_0086(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->figure;

    if (WorldGen_Leaf_0134(0x10) != 0) {
        WorldGen_Leaf_0135(0x10);
        obj->work.fade_alpha = 0xBFFF;
        CoreObj_Leaf_0044(&obj->state_stack, &obj->state_depth, 1);
        return;
    }

    obj->work.fade_alpha = (s32)((f64)obj->work.fade_alpha - (49151.0 / ((f64)kFloatConst_0276 * 0.75)));
    if (obj->work.fade_alpha < 0) {
        obj->callback(obj);
        return;
    }

    fig->color[3] = (u8)(obj->work.fade_alpha >> 8);
}

s32 StageMonsyoBridge_Leaf_0087(void *node) {
    StageMonsyoBridgeObject *obj = node;

    WorldGen_Leaf_0135(0x18);
    return obj->work.saved_callback(obj);
}

void * StageMonsyoBridge_Leaf_0088(void *node) {
    StageMonsyoBridgeObject *obj = node;
    s16 depth;
    s32 slot_base;

    obj->work.time_of_day = (((((gGameState.state_field_285C * 7) + gGameState.state_field_285E + 1) & 1) * 0x278D00) +
                             (gGameState.state_field_2860 * 0x1A5E0) +
                             (gGameState.state_field_2862 * 0x708) +
                             (gGameState.state_field_2864 * 0x1E)) /
                            100;

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] += 1;

    switch (obj->state_stack[slot_base + 1]) {
        case BRIDGE_TOD_ROOT_INIT:
            StageMonsyoBridge_Step_0089(obj);
            break;
        case BRIDGE_TOD_ROOT_RUN:
            StageMonsyoBridge_Leaf_0090(obj);
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

s32 StageMonsyoBridge_Step_0089(void *node) {
    StageMonsyoBridgeObject *obj = node;
    s32 time_of_day;

    CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    time_of_day = obj->work.time_of_day;
    if (time_of_day < 0x14BE) {
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x133);
    } else if (time_of_day < 0x4B96) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(&obj->state_stack, &obj->state_depth, 1);
    } else if (time_of_day < 0x79FE) {
        gWorkMem_0480 = 1;
        Archive_Step_0184(0x134);
        CoreObj_Leaf_0047(&obj->state_stack, &obj->state_depth, 2);
    } else if (time_of_day < 0xB0D6) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x132);
        CoreObj_Leaf_0047(&obj->state_stack, &obj->state_depth, 3);
    } else {
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x133);
    }

    return WorldGen_Leaf_0039(obj);
}

void * StageMonsyoBridge_Leaf_0090(void *node) {
    StageMonsyoBridgeObject *obj = node;
    s16 depth = obj->state_depth + 1;
    s32 slot_base;

    obj->state_depth = depth;
    slot_base = depth * 2;
    obj->state_stack[slot_base] += 1;

    switch (obj->state_stack[slot_base + 1]) {
        case BRIDGE_TOD_STAGE_0:
            StageMonsyoBridge_Leaf_0091(obj);
            break;
        case BRIDGE_TOD_STAGE_1:
            StageMonsyoBridge_Leaf_0092(obj);
            break;
        case BRIDGE_TOD_STAGE_2:
            StageMonsyoBridge_Leaf_0093(obj);
            break;
        case BRIDGE_TOD_STAGE_3:
            StageMonsyoBridge_Leaf_0094(obj);
            break;
    }

    obj->state_depth -= 1;
    return NULL;
}

void StageMonsyoBridge_Leaf_0091(void *node) {
    StageMonsyoBridgeObject *obj = node;

    if ((obj->work.time_of_day < 0xB0D6) && (obj->work.time_of_day >= 0x14BF)) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x3E9);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0092(void *node) {
    StageMonsyoBridgeObject *obj = node;

    if (obj->work.time_of_day >= 0x4B97) {
        gWorkMem_0480 = 1;
        Archive_Step_0184(0x3E7);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0093(void *node) {
    StageMonsyoBridgeObject *obj = node;

    if (obj->work.time_of_day >= 0x79FF) {
        gWorkMem_0480 = 0;
        Archive_Step_0184(0x3EA);
        CoreObj_Leaf_0039(&obj->state_stack, &obj->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0094(void *node) {
    StageMonsyoBridgeObject *obj = node;

    if (obj->work.time_of_day >= 0xB0D7) {
        gWorkMem_0480 = 2;
        Archive_Step_0184(0x3E6);
        CoreObj_Leaf_0044(&obj->state_stack, &obj->state_depth, 0);
    }
}

void StageMonsyoBridge_Leaf_0095(void) {
}

void * StageMonsyoBridge_Leaf_0096(void *node) {
    Vec3f accel;

    accel.x = 0.0f;
    accel.y = -1.0f;
    accel.z = 0.0f;
    UiSprite_Math_0136(node, &accel, 0x4000);
    return NULL;
}

void * StageMonsyoBridge_Leaf_0097(void *node) {
    Vec3f accel;

    accel.x = 0.0f;
    accel.y = 0.300000012f;
    accel.z = 0.0f;
    UiSprite_Math_0136(node, &accel, 0x4000);
    return NULL;
}

void StageMonsyoBridge_Leaf_0098(void *node) {
    StageMonsyoBridgeObject *obj = node;
    StageMonsyoBridgeFigure *fig = obj->next_sibling;
    StageMonsyoBridgeEffectState *effect = UiSprite_Step_0162(node);

    if (effect != NULL) {
        Vec3f out_pos;
        f32 scale_val;
        s32 arg_bits = 0;

        switch (effect->state) {
            case BRIDGE_EFFECT_STATE_INIT:
                StageMonsyoBridge_Leaf_0099(obj);
                break;
            case BRIDGE_EFFECT_STATE_GROW:
                StageMonsyoBridge_Leaf_0100(obj);
                break;
            case BRIDGE_EFFECT_STATE_HOLD:
                StageMonsyoBridge_Leaf_0101(obj);
                break;
            case BRIDGE_EFFECT_STATE_3:
                StageMonsyoBridge_Leaf_0102(obj);
                break;
            case BRIDGE_EFFECT_STATE_4:
                memcpy(&arg_bits, &obj, sizeof(arg_bits) < sizeof(obj) ? sizeof(arg_bits) : sizeof(obj));
                StageMonsyoBridge_Leaf_0103(arg_bits);
                break;
        }

        CoreObj_Leaf_0080(&effect->offset, &effect->target->anchor_pos, &out_pos);
        fig->scale.x = (f32)(2.0 * (f64)effect->scale);
        scale_val = effect->scale;
        fig->scale.z = scale_val;
        fig->scale.y = scale_val;
        fig->pos = out_pos;
    }
}

void StageMonsyoBridge_Leaf_0099(void *node) {
    StageMonsyoBridgeEffectState *effect = UiSprite_Step_0162(node);
    u32 rand_val;

    effect->scale = 0.0f;
    rand_val = (u32)CoreObj_Leaf_0102(0x2710);
    effect->state += 1;
    effect->target_scale = (f32)(((f64)(f32)rand_val * 0.0001 * 0.5) + 0.1);
}

void StageMonsyoBridge_Leaf_0100(void *node) {
    StageMonsyoBridgeEffectState *effect = UiSprite_Step_0162(node);
    f32 target = effect->target_scale;
    f32 cur = effect->scale;

    if (target < cur) {
        effect->scale = target;
        effect->state += 1;
        effect->timer = (s16)(kFloatConst_0276 * 5.0f);
        return;
    }

    effect->scale = (f32)((f64)cur + (1.0 / ((f64)kFloatConst_0276 * 3.0)));
}

void StageMonsyoBridge_Leaf_0101(void *node) {
    StageMonsyoBridgeEffectState *effect = UiSprite_Step_0162(node);

    effect->timer -= 1;
    if (effect->timer < 0) {
        effect->state += 1;
    }
}
