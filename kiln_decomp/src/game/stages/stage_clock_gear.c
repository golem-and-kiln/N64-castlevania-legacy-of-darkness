/* Clock Tower gears, wall spears, vertical moving platforms, and ambient sound controller. */

#include <string.h>
#include "game_api.h"
#include "stages/stage_clock_gear.h"

static const StageClockGearSpec sClockGearSpecs[11] = {
    { 0x0601B8A0U, 2, 0,  72, 1, { 0, 0, 0 } },
    { 0x0601B8A0U, 2, 0, -36, 1, { 0, 0, 0 } },
    { 0x0601B8A0U, 2, 0, -36, 1, { 0, 0, 0 } },
    { 0x0601B8A0U, 2, 0,  72, 1, { 0, 0, 0 } },
    { 0x0601B398U, 2, 0, -36, 1, { 0, 0, 0 } },
    { 0x0601B398U, 2, 0,  36, 1, { 0, 0, 0 } },
    { 0x0601BC78U, 2, 0,  36, 1, { 0, 0, 0 } },
    { 0x0601BF18U, 1, 0,  36, 1, { 0, 0, 0 } },
    { 0x0601BF18U, 1, 0, -36, 1, { 0, 0, 0 } },
    { 0x0601B638U, 1, 0,  36, 1, { 0, 0, 0 } },
    { 0x0601B638U, 1, 0, -36, 1, { 0, 0, 0 } },
};

static void *StageClockGear_SegAddrToPtr(u32 seg_addr) {
    void *ptr = NULL;

    memcpy(&ptr, &seg_addr, sizeof(seg_addr) < sizeof(ptr) ? sizeof(seg_addr) : sizeof(ptr));
    return ptr;
}

static void StageClockGear_ApplyEnvColors(StageClockGearFigure *fig) {
    memcpy(&fig->env_color_primary, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->env_color_secondary, &gGameState.state_field_007C, sizeof(u32));
}

static void StageClockGear_DispatchGearState(StageClockGearNode *gear, u8 state) {
    switch (state) {
    case STAGE_CLOCK_STATE_INIT:
        StageClockGear_Math_0002(gear);
        break;
    case STAGE_CLOCK_STATE_UPDATE:
        StageClockGear_Math_0003(gear);
        break;
    }
}

void *StageClockGear_Leaf_0001(void *node) {
    StageClockGearNode *gear = node;
    s16 depth = (s16)(gear->state_depth + 1);
    s32 slot = depth * 2;

    gear->state_depth = depth;
    gear->state_stack[slot]++;
    StageClockGear_DispatchGearState(gear, gear->state_stack[slot + 1]);
    gear->state_depth--;
    return NULL;
}

void *StageClockGear_Math_0002(void *node) {
    StageClockGearNode *gear = node;
    const StageClockGearSpec *spec = &sClockGearSpecs[gear->params->gear_index];
    StageClockGearFigure *fig;
    s32 slot;

    gear->spec = spec;
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    gear->figure = fig;
    if (fig == NULL) {
        gear->destroy_cb(gear);
        return NULL;
    }

    fig->anim_bank = (s32)gWorkMem_0473;
    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->model_data = StageClockGear_SegAddrToPtr(spec->model_seg_addr);
    if (spec->has_collider == 1) {
        fig->draw_list = WorldGen_Step_0104(fig->model_data, fig->anim_bank, 1);
    } else {
        fig->draw_list = WorldGen_Step_0104(fig->model_data, fig->anim_bank, 8);
    }

    StageClockGear_ApplyEnvColors(fig);
    WorldGen_Leaf_0036(gear, fig);

    if (spec->has_collider == 1) {
        gear->kind_id |= 0x1000U;
        gear->collider = WorldGen_Step_0103(fig->model_data, fig->anim_bank);
        WorldGen_Step_0123(gear);
        gear->kind_id |= 0x800U;
        switch (spec->move_axis) {
        case STAGE_CLOCK_AXIS_Y:
            gear->collider_cb = StageClockGear_Step_0004;
            break;
        case STAGE_CLOCK_AXIS_Z:
            gear->collider_cb = StageClockGear_Step_0005;
            break;
        }
    }

    gear->saved_destroy_cb = gear->destroy_cb;
    gear->destroy_cb = StageClockGear_Step_0006;

    if (gWorkMem_0432 & 0x10U) {
        gear->speed_scale = 0.800000012f;
    } else if (gWorkMem_0432 & 0x20U) {
        gear->speed_scale = 1.0f;
    } else if (gWorkMem_0432 & 0x40U) {
        gear->speed_scale = 1.39999998f;
    }

    WorldGen_Leaf_0039(gear);
    CoreObj_Leaf_0039(&gear->state_stack[0], &gear->state_depth);
    slot = gear->state_depth * 2;
    gear->state_stack[slot]++;
    StageClockGear_DispatchGearState(gear, gear->state_stack[slot + 1]);
    return NULL;
}

s32 StageClockGear_Math_0003(void *node) {
    StageClockGearNode *gear = node;
    StageClockGearFigure *fig = gear->figure;
    const StageClockGearSpec *spec;

    if (WorldGen_Step_0034(gear, &fig->pos) != 0) {
        gear->destroy_cb(gear);
        return 0;
    }

    StageClockGear_ApplyEnvColors(fig);
    WorldGen_Leaf_0160(fig, &gear->work_vec);
    spec = gear->spec;
    switch (spec->move_axis) {
    case STAGE_CLOCK_AXIS_Y:
        fig->rot.y = (s16)((f32)fig->rot.y + ((f32)spec->speed_step * gear->speed_scale));
        break;
    case STAGE_CLOCK_AXIS_Z:
        fig->rot.z = (s16)((f32)fig->rot.z + ((f32)spec->speed_step * gear->speed_scale));
        break;
    }
    return 0;
}

s32 StageClockGear_Step_0004(void *node, void *context) {
    StageClockGearNode *gear = node;

    WorldGen_Math_0158(gear->figure, context, &gear->work_vec);
    return 0;
}

s32 StageClockGear_Step_0005(void *node, void *context) {
    StageClockGearNode *gear = node;

    WorldGen_Math_0162(gear->figure, context, &gear->work_vec);
    return 0;
}

void StageClockGear_Step_0006(void *node) {
    StageClockGearNode *gear = node;

    if (gear->spec->has_collider == 1) {
        WorldGen_Leaf_0125(gear);
    }
    gear->kind_id &= 0xF7FFU;
    gear->saved_destroy_cb(gear);
}

void *StageClockGear_Leaf_0007(void *node) {
    StageClockSpearNode *spear = node;
    s16 depth = (s16)(spear->state_depth + 1);
    s32 slot = depth * 2;

    spear->state_depth = depth;
    spear->state_stack[slot]++;
    switch (spear->state_stack[slot + 1]) {
    case STAGE_CLOCK_STATE_INIT:
        StageClockGear_Step_0008(spear);
        break;
    case STAGE_CLOCK_STATE_UPDATE:
        StageClockGear_Step_0009(spear);
        break;
    }
    spear->state_depth--;
    return NULL;
}

void StageClockGear_Step_0008(void *node) {
    StageClockSpearNode *spear = node;
    StageClockGearFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);

    spear->figure = fig;
    if (fig == NULL) {
        spear->destroy_cb(spear);
        return;
    }

    fig->flags |= 0x800U;
    fig->model_data = StageClockGear_SegAddrToPtr(CVL_SEG06_OFF_01AFD8);
    fig->flags |= 0x100U;
    fig->anim_bank = (s32)gWorkMem_0473;
    fig->draw_list = WorldGen_Step_0104(fig->model_data, fig->anim_bank, 8);
    StageClockGear_ApplyEnvColors(fig);
    WorldGen_Leaf_0036(spear, fig);
    if (StageClockGear_Leaf_0010(spear) != 0) {
        spear->destroy_cb(spear);
        return;
    }

    spear->saved_destroy_cb = spear->destroy_cb;
    spear->destroy_cb = StageClockGear_Leaf_0011;
    WorldGen_Leaf_0039(spear);
    CoreObj_Leaf_0039(&spear->state_stack[0], &spear->state_depth);
}

void StageClockGear_Step_0009(void *node) {
    StageClockSpearNode *spear = node;
    StageClockGearFigure *fig = spear->figure;

    if (WorldGen_Step_0034(spear, &fig->pos) != 0) {
        spear->destroy_cb(spear);
        return;
    }
    StageClockGear_ApplyEnvColors(fig);
}

s32 StageClockGear_Leaf_0010(void *node) {
    StageClockSpearNode *spear = node;
    u16 speed_param = 0;
    StageClockSpearVfx *vfx;

    if (gWorkMem_0432 & 0x10U) {
        speed_param = (u16)GfxVfx_Leaf_0060(10.0f);
    } else if (gWorkMem_0432 & 0x20U) {
        speed_param = (u16)GfxVfx_Leaf_0060(15.0f);
    } else if (gWorkMem_0432 & 0x40U) {
        speed_param = (u16)GfxVfx_Leaf_0060(20.0f);
    }

    vfx = GfxVfx_Step_0012(spear->figure, 1, 0x500);
    if (vfx == NULL) {
        if (spear->vfx_desc != NULL) {
            Flags_SetHighBit16(spear->vfx_desc);
        }
        return 1;
    }

    spear->vfx_desc = vfx;
    vfx->speed_param = speed_param;
    vfx->active_flag = 1;
    vfx->flags = (u16)((vfx->flags & 0xF9FFU) | 0x400U);
    vfx->angle_x = 0;
    vfx->angle_y = 0;
    vfx->angle_z = 0;
    vfx->bounds_min_x = -30.0f;
    vfx->bounds_min_y = -100.0f;
    vfx->bounds_min_z = 0.0f;
    vfx->bounds_max_x = 80.0f;
    vfx->bounds_max_y = 180.0f;
    return 0;
}

void StageClockGear_Leaf_0011(void *node) {
    StageClockSpearNode *spear = node;

    if (spear->vfx_desc != NULL) {
        Flags_SetHighBit16(spear->vfx_desc);
    }
    spear->saved_destroy_cb(spear);
}

void *StageClockGear_Leaf_0012(void *node) {
    StageClockPlatformNode *platform = node;
    s16 depth = (s16)(platform->state_depth + 1);
    s32 slot = depth * 2;

    platform->state_depth = depth;
    platform->state_stack[slot]++;
    switch (platform->state_stack[slot + 1]) {
    case STAGE_CLOCK_STATE_INIT:
        StageClockGear_Step_0013(platform);
        break;
    case STAGE_CLOCK_STATE_UPDATE:
        StageClockGear_Math_0014(platform);
        break;
    }
    platform->state_depth--;
    return NULL;
}

void StageClockGear_Step_0013(void *node) {
    StageClockPlatformNode *platform = node;
    StageClockGearFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);

    platform->figure = fig;
    if (fig == NULL) {
        platform->destroy_cb(platform);
        return;
    }

    fig->flags |= 0x800U;
    fig->model_data = StageClockGear_SegAddrToPtr(CVL_SEG06_OFF_01B270);
    fig->flags |= 0x100U;
    fig->anim_bank = (s32)gWorkMem_0473;
    fig->draw_list = WorldGen_Step_0104(fig->model_data, fig->anim_bank, 1);
    StageClockGear_ApplyEnvColors(fig);
    WorldGen_Leaf_0036(platform, fig);
    WorldGen_Step_0123(platform);
    platform->kind_id |= 0x1000U;
    platform->collider = WorldGen_Step_0103(fig->model_data, fig->anim_bank);
    platform->kind_id |= 0x800U;
    platform->collider_cb = StageClockGear_Step_0018;
    platform->saved_destroy_cb = platform->destroy_cb;
    platform->destroy_cb = StageClockGear_Step_0019;
    WorldGen_Leaf_0039(platform);
    CoreObj_Leaf_0039(&platform->state_stack[0], &platform->state_depth);
}

void *StageClockGear_Math_0014(void *node) {
    StageClockPlatformNode *platform = node;
    StageClockGearParams *params = platform->params;
    StageClockGearFigure *fig = platform->figure;
    s16 depth;
    s32 slot;

    if (WorldGen_Step_0034(platform, &fig->pos) != 0) {
        platform->destroy_cb(platform);
        return NULL;
    }

    StageClockGear_ApplyEnvColors(fig);
    WorldGen_Leaf_0159(fig, &platform->work_vec);
    depth = (s16)(platform->state_depth + 1);
    slot = depth * 2;
    platform->state_depth = depth;
    platform->state_stack[slot]++;
    switch (platform->state_stack[slot + 1]) {
    case STAGE_CLOCK_PLATFORM_PHASE_WAIT_TOP:
        StageClockGear_Leaf_0015(platform);
        break;
    case STAGE_CLOCK_PLATFORM_PHASE_LOWER:
        StageClockGear_Leaf_0016(platform);
        break;
    case STAGE_CLOCK_PLATFORM_PHASE_WAIT_BOTTOM:
        StageClockGear_Leaf_0015(platform);
        break;
    case STAGE_CLOCK_PLATFORM_PHASE_RAISE:
        StageClockGear_Leaf_0017(platform);
        break;
    }
    platform->state_depth--;
    fig->pos.y = params->base_y - platform->offset_y;
    return NULL;
}

void StageClockGear_Leaf_0015(void *node) {
    StageClockPlatformNode *platform = node;

    platform->wait_timer++;
    platform->wait_timer %= 30U;
    if (platform->wait_timer == 0) {
        CoreObj_Leaf_0039(&platform->state_stack[0], &platform->state_depth);
    }
}

void StageClockGear_Leaf_0016(void *node) {
    StageClockPlatformNode *platform = node;

    platform->offset_y += 0.400000006f;
    if (platform->offset_y >= 30.0f) {
        platform->offset_y = 30.0f;
        CoreObj_Leaf_0039(&platform->state_stack[0], &platform->state_depth);
    }
}

void StageClockGear_Leaf_0017(void *node) {
    StageClockPlatformNode *platform = node;

    platform->offset_y -= 0.400000006f;
    if (platform->offset_y <= 0.0f) {
        platform->offset_y = 0.0f;
        CoreObj_Leaf_0044(&platform->state_stack[0], &platform->state_depth, 0);
    }
}

s32 StageClockGear_Step_0018(void *node, void *context) {
    StageClockPlatformNode *platform = node;

    WorldGen_Leaf_0157(platform->figure, context, &platform->work_vec);
    return 0;
}

s32 StageClockGear_Step_0019(void *node) {
    StageClockPlatformNode *platform = node;

    WorldGen_Leaf_0125(platform);
    platform->saved_destroy_cb(platform);
    return 0;
}

void *StageClockGear_Leaf_0020(void *node) {
    StageClockEnvSndNode *env = node;
    s16 depth = (s16)(env->state_depth + 1);
    s32 slot = depth * 2;

    env->state_depth = depth;
    env->state_stack[slot]++;
    switch (env->state_stack[slot + 1]) {
    case STAGE_CLOCK_STATE_INIT:
        StageClockGear_Step_0021(env);
        break;
    case STAGE_CLOCK_STATE_UPDATE:
        StageClockGear_Step_0022(env);
        break;
    case STAGE_CLOCK_ENVSND_STATE_MONITOR:
        StageClockGear_Step_0023(env);
        break;
    }
    env->state_depth--;
    return NULL;
}

void StageClockGear_Step_0021(void *node) {
    StageClockEnvSndNode *env = node;
    void *raw = gStaticData_1420;
    const StageClockRoomEnvEntry *const *stage_tables = raw;
    const StageClockRoomEnvEntry *room_entries = stage_tables[gGameState.stage_overlay_index];
    u16 sound_id = room_entries[gGameState.state_field_28D2].sound_id;

    StageClockGear_Step_0024(sound_id);
    env->sound_id = sound_id;
    CoreObj_Leaf_0039(&env->state_stack[0], &env->state_depth);
}

void StageClockGear_Step_0022(void *node) {
    StageClockEnvSndNode *env = node;
    u32 flags_word = 0;

    memcpy(&flags_word, gWorkMem_0447, sizeof(flags_word));
    if (flags_word & 0x10000000U) {
        env->sound_id = WorldGen_Step_0024();
        CoreObj_Leaf_0039(&env->state_stack[0], &env->state_depth);
    }
}

void StageClockGear_Step_0023(void *node) {
    StageClockEnvSndNode *env = node;
    u16 sound_id = WorldGen_Step_0024();

    if (env->sound_id != sound_id) {
        StageClockGear_Step_0024(sound_id);
        env->sound_id = sound_id;
    }
}

void StageClockGear_Step_0024(u16 sound_id) {
    if ((sound_id == 0) || (sound_id == 2)) {
        if (Archive_Step_0136(0x188U) == 0) {
            Archive_Step_0184(0x188);
        }
        Archive_Step_0184(0x3EC);
        return;
    }
    if (Archive_Step_0136(0x188U) == 0) {
        Archive_Step_0184(0x188);
    }
    Archive_Step_0184(0x3ED);
}

s32 StageClockGear_Leaf_0025(s32 unused) {
    s16 state = 0;

    (void)unused;
    memcpy(&state, &gWorkMem_0446, sizeof(state));
    if (state == 3) {
        return 0;
    }
    return 1;
}
