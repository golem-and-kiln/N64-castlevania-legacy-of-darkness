/*
 * Crystal puzzle stage controller: manages crystal platform/pillar setup,
 * pulsing glow color interpolation, hit detection, and puzzle state transitions.
 */

#include "game_api.h"
#include "stages/stage_crystal_puzzle_core.h"

static void *sCrystalHandles[2] = { NULL, NULL };

static const CrystalPartDesc sCrystalGroup0Parts[2] = {
    { 0x0600F618U, 0x0000, 0 },
    { 0x0600E080U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup1Parts[2] = {
    { 0x0600F7F0U, 0x00FF, 0 },
    { 0x0600E190U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup2Parts[2] = {
    { 0x0600FA68U, 0x00FF, 0 },
    { 0x0600E268U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup3Parts[2] = {
    { 0x0600FC30U, 0x00FF, 0 },
    { 0x0600E368U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup4Parts[2] = {
    { 0x0600FEB0U, 0x00FF, 0 },
    { 0x0600E440U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup5Parts[2] = {
    { 0x06010128U, 0x00FF, 0 },
    { 0x0600E560U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup6Parts[2] = {
    { 0x06010428U, 0x00FF, 0 },
    { 0x0600E660U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup7Parts[2] = {
    { 0x06010540U, 0x00FF, 0 },
    { 0x0600E7E8U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup8Parts[2] = {
    { 0x06010838U, 0x00FF, 0 },
    { 0x0600E890U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup9Parts[2] = {
    { 0x06010880U, 0x00FF, 0 },
    { 0x0600EC38U, 0x00FF, 0 },
};
static const CrystalPartDesc sCrystalGroup10Parts[2] = {
    { 0x06010AC8U, 0x00FF, 0 },
    { 0x0600EDC8U, 0x00FF, 0 },
};

static const CrystalGroupDesc sCrystalGroups[11] = {
    { sCrystalGroup0Parts, 2 },
    { sCrystalGroup1Parts, 2 },
    { sCrystalGroup2Parts, 2 },
    { sCrystalGroup3Parts, 2 },
    { sCrystalGroup4Parts, 2 },
    { sCrystalGroup5Parts, 2 },
    { sCrystalGroup6Parts, 2 },
    { sCrystalGroup7Parts, 2 },
    { sCrystalGroup8Parts, 2 },
    { sCrystalGroup9Parts, 2 },
    { sCrystalGroup10Parts, 2 },
};

static const u32 sCrystalAltParts[4] = {
    0x06010E68U,
    0x0600E190U,
    0x0600DBE8U,
    0x0600EA18U,
};

static const u32 sFadeChannelMasks[3] = {
    0xBFFFFFFFU,
    0xFFBFFFFFU,
    0xFFFFBFFFU,
};

static const f32 sFadeBasis[3] = {
    127.0f,
    0.0f,
    0.0f,
};

static s32 sCrystalCycleFrames[16] = { 0 };

static const s32 sCrystalOffsetSecNormal[15] = {
    3, 4, 3, 8, 7, 6, 7, 4, 8, 8, 3, 3, 4, 3, 10,
};

static const s32 sCrystalPhaseCountNormal[15] = {
    0, 0, 0, 8, 7, 6, 7, 4, 1, 0, 0, 0, 1, 0, 10,
};

static const s32 sCrystalOnSecNormal[15] = {
    8, 8, 8, 8, 8, 8, 8, 8, 18, 20, 10, 10, 8, 8, 8,
};

static const s32 sCrystalOffsetSecAlt[15] = {
    2, 3, 2, 2, 1, 0, 4, 2, 6, 4, 3, 3, 2, 2, 6,
};

static const s32 sCrystalPhaseCountAlt[15] = {
    0, 0, 0, 0, 0, 0, 4, 2, 0, 0, 0, 0, 0, 0, 6,
};

static const s32 sCrystalOnSecAlt[15] = {
    4, 4, 4, 4, 4, 4, 6, 6, 10, 12, 8, 10, 6, 6, 6,
};

static const Vec3f sCrystalPositions[18] = {
    { 710.0f, 230.0f, 460.0f },
    { 768.0f, 230.0f, 426.0f },
    { 769.0f, 230.0f, 355.0f },
    { 710.0f, 230.0f, 320.0f },
    { 652.0f, 230.0f, 355.0f },
    { 653.0f, 230.0f, 426.0f },
    { 922.0f, 290.0f, 375.0f },
    { 921.0f, 290.0f, 306.0f },
    { 980.0f, 290.0f, 270.0f },
    { 1039.0f, 290.0f, 306.0f },
    { 1038.0f, 290.0f, 375.0f },
    { 980.0f, 290.0f, 410.0f },
    { 477.0f, 600.0f, -279.0f },
    { 482.0f, 600.0f, -207.0f },
    { 417.0f, 600.0f, -167.0f },
    { 354.0f, 600.0f, -202.0f },
    { 357.0f, 600.0f, -277.0f },
    { 417.0f, 600.0f, -315.0f },
};

static f32 read_game_state_step_scale(void) {
    u32 raw_bits;
    f32 result = 0.0f;
    u16 hi = (u16)gGameState.state_field_0008;
    u16 lo = (u16)gGameState.state_field_000A;

    raw_bits = ((u32)hi << 16) | (u32)lo;
    memcpy(&result, &raw_bits, sizeof(result));
    return result;
}

static void copy_game_state_color(CrystalRgba *dst) {
    dst->ch[0] = gGameState.state_field_2B0C;
    dst->ch[1] = gGameState.state_field_2B0D;
    dst->ch[2] = gGameState.state_field_2B0E;
    dst->ch[3] = gGameState.pad_gs_2B0F[0];
}

static u32 read_game_state_render_mode(void) {
    return ((u32)gGameState.state_field_007C << 24) |
           ((u32)gGameState.state_field_007D << 16) |
           ((u32)gGameState.state_field_007E << 8) |
           (u32)gGameState.state_field_007F;
}

void * StageCrystalPuzzle_Leaf_0001(void *node) {
    CrystalPuzzleObject *obj = node;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_PULSE_INIT:
        StageCrystalPuzzle_Math_0002(node);
        break;
    case CRYSTAL_PULSE_UPDATE:
        StageCrystalPuzzle_Leaf_0003(0);
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCrystalPuzzle_Math_0002(void *node) {
    CrystalPuzzleObject *obj = node;

    kFloatConst_0001 = 0.5f;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void StageCrystalPuzzle_Leaf_0003(s32 unused) {
    (void)unused;
    kFloatConst_0001 = (f32)(((sins((s32)(((u32)gWorkMem_0421 << 8) & 0xFFFFU)) / 32768.0f) + 1.0) / 2.0);
}

void * StageCrystalPuzzle_Leaf_0004(void *node) {
    CrystalPuzzleObject *obj = node;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_FADE_ALLOC:
        StageCrystalPuzzle_Leaf_0005(node);
        break;
    case CRYSTAL_FADE_INIT:
        StageCrystalPuzzle_Math_0006(node);
        break;
    case CRYSTAL_FADE_UPDATE:
        StageCrystalPuzzle_Math_0007(node);
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCrystalPuzzle_Leaf_0005(void *node) {
    CrystalPuzzleObject *obj = node;

    if (CoreObj_Step_0067(node, 0, 0x38, 0) == NULL) {
        obj->callback(node);
        return;
    }
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void StageCrystalPuzzle_Math_0006(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalFadeBlock *block = obj->extra.fade_block;
    CrystalFadeState *fade = &block->fade;
    void *init_arg = NULL;
    f32 step_scale;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        void *slot = CoreObj_Step_0125();
        obj->models[1 + i] = slot;
        sCrystalHandles[i] = slot;
    }

    memcpy(&init_arg, gStaticData_1622, sizeof(u32) < sizeof(init_arg) ? sizeof(u32) : sizeof(init_arg));
    CoreObj_Leaf_0127(sCrystalHandles[0], init_arg);

    init_arg = NULL;
    memcpy(&init_arg, gStaticData_1623, sizeof(u32) < sizeof(init_arg) ? sizeof(u32) : sizeof(init_arg));
    CoreObj_Leaf_0127(sCrystalHandles[1], init_arg);

    fade->color = 0xA0A0A0FFU;
    Archive_Leaf_0071(sCrystalHandles[0], (s32)0xA0A0A0FFU);
    Archive_Leaf_0071(sCrystalHandles[1], (s32)fade->color);

    step_scale = read_game_state_step_scale();
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            s32 packed;
            s8 id;

            fade->phase[j].val = 0;
            fade->step[j] = (s32)(65536.0f / (step_scale * 2.0f * (f32)(j + 1)));
            fade->mask[j] = sFadeChannelMasks[j];
            packed = StageCrystalPuzzle_Math_0008(fade, j);
            id = Archive_Leaf_0073(sCrystalHandles[i], (s32)fade->mask[j], (u8)packed);
            if (i == 0) {
                fade->ids[j] = (u8)id;
            } else if (j == 0) {
                fade->extra_id = (u8)id;
            } else {
                fade->phase[0].bytes[j - 1] = (u8)id;
            }
        }
    }

    WorldGen_Leaf_0039(node);
    fade->timer = (s32)read_game_state_step_scale();
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void StageCrystalPuzzle_Math_0007(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalFadeBlock *block = obj->extra.fade_block;
    CrystalFadeState *fade = &block->fade;
    s32 packed_colors[3];
    s32 i;
    s32 j;

    for (j = 0; j < 3; j++) {
        fade->phase[j].val += fade->step[j];
        packed_colors[j] = StageCrystalPuzzle_Math_0008(fade, j);
    }

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 3; j++) {
            Archive_Leaf_0072(sCrystalHandles[i], (s32)fade->ids[j], (s32)fade->mask[j], (u8)packed_colors[j]);
        }
    }

    if (fade->timer < 0) {
        fade->timer = (s32)kFloatConst_0276;
    }
}

s32 StageCrystalPuzzle_Math_0008(void *fade_ptr, s32 channel) {
    CrystalFadeState *fade = fade_ptr;
    Vec3s rot = { 0, 0, 0 };
    f32 mtx[4][4];
    s32 c0;
    s32 c1;
    s32 c2;

    switch (channel) {
    case CRYSTAL_CH_AXIS_X:
        rot.x = (s16)fade->phase[0].val;
        break;
    case CRYSTAL_CH_AXIS_Y:
        rot.y = (s16)fade->phase[1].val;
        break;
    case CRYSTAL_CH_AXIS_XY:
        rot.x = (s16)fade->phase[2].val;
        rot.y = rot.x;
        break;
    }

    CoreObj_Math_0083(mtx, &rot);

    c0 = (s32)((mtx[0][2] * sFadeBasis[2]) + ((mtx[0][0] * sFadeBasis[0]) + (mtx[0][1] * sFadeBasis[1])));
    c1 = (s32)((mtx[1][2] * sFadeBasis[2]) + ((mtx[1][0] * sFadeBasis[0]) + (mtx[1][1] * sFadeBasis[1])));
    c2 = (s32)((mtx[2][2] * sFadeBasis[2]) + ((mtx[2][0] * sFadeBasis[0]) + (mtx[2][1] * sFadeBasis[1])));

    return (s32)(((u32)c0 << 24) | (((u32)c1 & 0xFFU) << 16) | (((u32)c2 & 0xFFU) << 8));
}

void * StageCrystalPuzzle_Leaf_0009(void *node) {
    CrystalPuzzleObject *obj = node;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_PROP_INIT:
        StageCrystalPuzzle_Math_0010(node);
        break;
    case CRYSTAL_PROP_UPDATE:
        StageCrystalPuzzle_Leaf_0011(node);
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCrystalPuzzle_Math_0010(void *node) {
    CrystalPuzzleObject *obj = node;
    const CrystalGroupDesc *desc = &sCrystalGroups[obj->spawn_info->index];
    const CrystalPartDesc *part = desc->parts;
    s16 i;

    for (i = 0; i < desc->count; i++) {
        CrystalModel *model;
        void *dl_ptr = NULL;
        u32 resolved_dl;

        if ((i + 1) != desc->count) {
            model = CoreObj_Math_0131(0x201, sCrystalHandles[0]);
        } else {
            model = CoreObj_Math_0131(0x210, sCrystalHandles[1]);
        }

        model->seg_base = gGameState.state_field_2B14;

        if (part->mode != 0xFF) {
            u32 *resolved_ptr;
            u32 raw_dl = part->dl_offset | 0x40000000U;

            model->dl_offset = raw_dl;
            model->part_mode = part->mode;
            memcpy(&dl_ptr, &raw_dl, sizeof(raw_dl) < sizeof(dl_ptr) ? sizeof(raw_dl) : sizeof(dl_ptr));
            resolved_ptr = WorldGen_Leaf_0139(dl_ptr, model->seg_base);
            resolved_dl = *resolved_ptr;
        } else {
            resolved_dl = part->dl_offset;
            model->dl_offset = resolved_dl;
        }

        dl_ptr = NULL;
        memcpy(&dl_ptr, &resolved_dl, sizeof(resolved_dl) < sizeof(dl_ptr) ? sizeof(resolved_dl) : sizeof(dl_ptr));

        if (i == 0) {
            obj->models[0] = model;
            obj->flags |= 0x1800U;
            obj->col_handle = WorldGen_Step_0103(dl_ptr, model->seg_base);
            model->col_handle = WorldGen_Step_0104(dl_ptr, model->seg_base, 1);
            WorldGen_Step_0123(node);
        } else {
            obj->models[i] = model;
            model->col_handle = WorldGen_Step_0104(dl_ptr, model->seg_base, 8);
            model->flags_02 |= 0x80U;
        }

        model->flags_02 |= 0xD00U;
        copy_game_state_color(&model->color_18);
        model->color_18.ch[3] = 0xC0U;
        model->color_1C.rgba = 0x999999FFU;
        model->render_mode = read_game_state_render_mode();
        WorldGen_Leaf_0036(node, model);
        model->pos.y += (f32)part->y_offset;
        part++;
    }

    obj->extra.data.timer = CoreObj_Leaf_0102(0x7FFF);
    obj->extra.data.saved_callback = obj->callback;
    obj->callback = StageCrystalPuzzle_Step_0013;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void StageCrystalPuzzle_Leaf_0011(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalModel *primary = obj->models[0];
    CrystalSpawnInfo *info = obj->spawn_info;
    s32 count;
    s16 i;

    if (WorldGen_Step_0034(node, &primary->pos) != 0) {
        obj->callback(node);
        return;
    }

    WorldGen_Leaf_0159(primary, &obj->extra.data.hit_pos);
    count = sCrystalGroups[info->index].count;
    for (i = 0; i < count; i++) {
        CrystalModel *model = obj->models[i];

        copy_game_state_color(&model->color_18);
        model->color_18.ch[3] = 0xC0U;
        model->render_mode = read_game_state_render_mode();
    }
}

void StageCrystalPuzzle_Leaf_0012(void) {
}

s32 StageCrystalPuzzle_Step_0013(void *node) {
    CrystalPuzzleObject *obj = node;

    WorldGen_Leaf_0125(node);
    return obj->extra.data.saved_callback(node);
}

void * StageCrystalPuzzle_Leaf_0014(void *node) {
    CrystalPuzzleObject *obj = node;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_TIMED_INIT:
        StageCrystalPuzzle_Math_0015(node);
        break;
    case CRYSTAL_TIMED_WAIT:
        StageCrystalPuzzle_Leaf_0016(node);
        break;
    case CRYSTAL_TIMED_CYCLE:
        StageCrystalPuzzle_Leaf_0017(node);
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCrystalPuzzle_Math_0015(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalSpawnInfo *spawn_info = obj->spawn_info;
    s32 flag40;
    f32 step_scale;
    f32 fade_rate;
    s32 total;
    s32 phase;
    u16 idx;
    s16 i;

    for (i = 0; i < 2; i++) {
        CrystalModel *model;
        void *dl_ptr = NULL;

        if (i != 1) {
            model = CoreObj_Math_0131(0x201, sCrystalHandles[0]);
        } else {
            model = CoreObj_Math_0131(0x210, sCrystalHandles[1]);
        }

        model->seg_base = gGameState.state_field_2B14;
        model->flags_02 |= 0xD00U;
        model->dl_offset = sCrystalAltParts[i];
        copy_game_state_color(&model->color_18);
        model->color_18.rgba = 0x9999997FU;
        model->color_1C.rgba = 0x9999998FU;
        model->render_mode = read_game_state_render_mode();
        WorldGen_Leaf_0036(node, model);

        memcpy(&dl_ptr, &model->dl_offset, sizeof(model->dl_offset) < sizeof(dl_ptr) ? sizeof(model->dl_offset) : sizeof(dl_ptr));

        if (i == 0) {
            void *col;

            obj->models[0] = model;
            obj->flags |= 0x1800U;
            obj->hit_callback = StageCrystalPuzzle_Step_0022;
            col = WorldGen_Step_0104(dl_ptr, model->seg_base, 1);
            model->col_handle = col;
            obj->col_handle = col;
            WorldGen_Step_0123(node);
            obj->flags &= (u16)~0x1000U;
            model->col_handle = NULL;
        } else {
            obj->models[i] = model;
            model->col_handle = WorldGen_Step_0104(dl_ptr, model->seg_base, 8);
            model->flags_02 |= 0x80U;
        }
    }

    flag40 = gGameState.state_field_2858 & 0x40;
    idx = spawn_info->index;
    if (flag40 != 0) {
        sCrystalCycleFrames[idx] = sCrystalOnSecAlt[idx] * 30;
    } else {
        sCrystalCycleFrames[idx] = sCrystalOnSecNormal[idx] * 30;
    }

    step_scale = read_game_state_step_scale();
    fade_rate = 960.0f / step_scale;
    total = (s32)((f32)sCrystalCycleFrames[idx] + (((255.0f / fade_rate) * 2.0f) + 60.0f));
    if (flag40 != 0) {
        phase = ((s32)((f32)sCrystalPhaseCountAlt[idx] * (240.0f + ((256.0f / fade_rate) * 2.0f))) +
                 (sCrystalOffsetSecAlt[idx] * 30) +
                 (s32)(u16)gGameState.state_field_052C) % total;
    } else {
        phase = ((s32)((f32)sCrystalPhaseCountNormal[idx] * (300.0f + ((256.0f / fade_rate) * 2.0f))) +
                 (sCrystalOffsetSecNormal[idx] * 30) +
                 (s32)(u16)gGameState.state_field_052C) % total;
    }

    obj->extra.data.timer = (s16)(-(total - phase));
    obj->extra.data.alt_timer = CoreObj_Leaf_0102(0x7FFF);
    obj->extra.data.glow_level = 0;
    obj->extra.data.hit_flag = 0;
    obj->extra.data.saved_callback = obj->callback;
    obj->callback = StageCrystalPuzzle_Step_0023;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void StageCrystalPuzzle_Leaf_0016(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalModel *primary = obj->models[0];
    s16 i;

    if (WorldGen_Step_0034(node, &primary->pos) != 0) {
        obj->callback(node);
        return;
    }

    WorldGen_Leaf_0159(primary, &obj->extra.data.hit_pos);
    obj->extra.data.timer++;
    if (obj->extra.data.timer >= 0) {
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        void *dl_ptr = NULL;

        primary->flags_00 &= 0x7FFFU;
        obj->flags |= 0x1000U;
        memcpy(&dl_ptr, &primary->dl_offset, sizeof(primary->dl_offset) < sizeof(dl_ptr) ? sizeof(primary->dl_offset) : sizeof(dl_ptr));
        primary->col_handle = WorldGen_Step_0104(dl_ptr, primary->seg_base, 1);
        obj->extra.data.glow_level = 0xFF;
    }

    for (i = 0; i < 2; i++) {
        CrystalModel *model = obj->models[i];

        model->color_18.ch[3] = (u8)obj->extra.data.glow_level;
        model->color_1C.ch[3] = (u8)obj->extra.data.glow_level;
    }
}

void * StageCrystalPuzzle_Leaf_0017(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalModel *primary = obj->models[0];
    s16 depth;
    s16 i;

    if (WorldGen_Step_0034(node, &primary->pos) != 0) {
        obj->callback(node);
        return NULL;
    }

    WorldGen_Leaf_0159(primary, &obj->extra.data.hit_pos);
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_GLOW_DELAY:
        StageCrystalPuzzle_Leaf_0018(node);
        break;
    case CRYSTAL_GLOW_FADE_IN:
        StageCrystalPuzzle_Leaf_0019(node);
        break;
    case CRYSTAL_GLOW_HOLD:
        StageCrystalPuzzle_Step_0020(node);
        break;
    case CRYSTAL_GLOW_FADE_OUT:
        StageCrystalPuzzle_Leaf_0021(node);
        break;
    }
    obj->state_depth--;

    for (i = 0; i < 2; i++) {
        CrystalModel *model = obj->models[i];

        model->color_18.ch[3] = (u8)obj->extra.data.glow_level;
        model->color_1C.ch[3] = (u8)obj->extra.data.glow_level;
    }

    obj->extra.data.hit_flag = 0;
    return NULL;
}

void StageCrystalPuzzle_Leaf_0018(void *node) {
    CrystalPuzzleObject *obj = node;

    obj->extra.data.timer++;
    obj->extra.data.timer %= 60;
    if (obj->extra.data.timer == 0) {
        obj->models[0]->color_18.rgba = 0x99999900U;
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }
}

void StageCrystalPuzzle_Leaf_0019(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalModel *primary = obj->models[0];

    obj->extra.data.glow_level = (s16)((f32)obj->extra.data.glow_level + (960.0f / kFloatConst_0276));
    primary->flags_00 &= 0x7FFFU;
    if (obj->extra.data.glow_level >= 0x61) {
        void *dl_ptr = NULL;

        obj->flags |= 0x1000U;
        memcpy(&dl_ptr, &primary->dl_offset, sizeof(primary->dl_offset) < sizeof(dl_ptr) ? sizeof(primary->dl_offset) : sizeof(dl_ptr));
        primary->col_handle = WorldGen_Step_0104(dl_ptr, primary->seg_base, 1);
    }

    if (obj->extra.data.glow_level >= 0xFF) {
        obj->extra.data.glow_level = 0xFF;
        obj->extra.data.fade_step_1 = (s16)(primary->color_18.ch[1] / 90);
        obj->extra.data.fade_step_2 = (s16)(primary->color_18.ch[2] / 90);
        if ((gWorkMem_0432 & 0x10U) == 0U) {
            CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
        }
    }
}

void StageCrystalPuzzle_Step_0020(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalSpawnInfo *info = obj->spawn_info;
    CrystalModel *primary = obj->models[0];

    if (obj->extra.data.timer >= (sCrystalCycleFrames[info->index] - 90)) {
        if (primary->color_18.ch[1] >= obj->extra.data.fade_step_1) {
            primary->color_18.ch[1] -= (u8)obj->extra.data.fade_step_1;
        }
        if (primary->color_18.ch[2] >= obj->extra.data.fade_step_2) {
            primary->color_18.ch[2] -= (u8)obj->extra.data.fade_step_2;
        }
    }

    StageCrystalPuzzle_Step_0064(primary);
    obj->extra.data.timer++;
    obj->extra.data.timer = (s16)(obj->extra.data.timer % sCrystalCycleFrames[info->index]);
    if (obj->extra.data.timer == 0) {
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }
}

s32 StageCrystalPuzzle_Leaf_0021(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalModel *primary = obj->models[0];

    obj->extra.data.glow_level = (s16)((f32)obj->extra.data.glow_level - (960.0f / kFloatConst_0276));
    primary->flags_00 &= 0x7FFFU;
    if (obj->extra.data.glow_level < 0x60) {
        obj->flags &= 0xEFFFU;
        primary->col_handle = NULL;
    }

    if (obj->extra.data.glow_level <= 0) {
        obj->extra.data.glow_level = 0;
        primary->flags_00 |= 0x8000U;
        CoreObj_Leaf_0044(obj->slots, &obj->state_depth, 0);
    }
    return 0;
}

s32 StageCrystalPuzzle_Step_0022(void *node, void *hit_ctx) {
    CrystalPuzzleObject *obj = node;

    obj->extra.data.hit_flag = 1;
    return WorldGen_Leaf_0157(obj->models[0], hit_ctx, &obj->extra.data.hit_pos);
}

s32 StageCrystalPuzzle_Step_0023(void *node) {
    CrystalPuzzleObject *obj = node;

    WorldGen_Leaf_0125(node);
    return obj->extra.data.saved_callback(node);
}

void * StageCrystalPuzzle_Leaf_0024(void *node) {
    CrystalPuzzleObject *obj = node;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->slots[depth].counter++;
    switch (obj->slots[depth].state) {
    case CRYSTAL_NODE_INIT:
        StageCrystalPuzzle_Math_0025(node);
        break;
    case CRYSTAL_NODE_UPDATE:
        StageCrystalPuzzle_Math_0026(node);
        break;
    }
    obj->state_depth--;
    return NULL;
}

void StageCrystalPuzzle_Math_0025(void *node) {
    CrystalPuzzleObject *obj = node;
    CrystalSpawnInfo *info = obj->spawn_info;
    CrystalModel *model = CoreObj_Math_0131(0x201, sCrystalHandles[0]);
    void *dl_ptr = NULL;
    void *col;
    f32 y_offset = 0.0f;
    s32 flag10;

    model->dl_offset = CVL_SEG06_OFF_011228;
    memcpy(&model->seg_base, &gWorkMem_0473, sizeof(model->seg_base) < sizeof(gWorkMem_0473) ? sizeof(model->seg_base) : sizeof(gWorkMem_0473));

    obj->models[0] = model;
    obj->flags |= 0x1800U;
    obj->hit_callback = StageCrystalPuzzle_Step_0027;

    memcpy(&dl_ptr, &model->dl_offset, sizeof(model->dl_offset) < sizeof(dl_ptr) ? sizeof(model->dl_offset) : sizeof(dl_ptr));
    col = WorldGen_Step_0104(dl_ptr, model->seg_base, 1);
    model->col_handle = col;
    obj->col_handle = col;
    WorldGen_Step_0123(node);

    model->flags_02 |= 0xD00U;
    copy_game_state_color(&model->color_18);
    model->color_18.ch[3] = 0x80U;
    model->color_1C.rgba = 0x99999980U;
    model->render_mode = read_game_state_render_mode();

    flag10 = gGameState.state_field_2858 & 0x10;
    if ((flag10 != 0) && (info->index < 6)) {
        y_offset = 10.0f;
    } else if ((flag10 != 0) && (info->index < 0xC)) {
        y_offset = -5.0f;
    } else if (flag10 != 0) {
        y_offset = -10.0f;
    }

    model->pos.x = sCrystalPositions[info->index].x;
    model->pos.y = sCrystalPositions[info->index].y + y_offset;
    model->pos.z = sCrystalPositions[info->index].z;

    obj->extra.data.timer = CoreObj_Leaf_0102(0x7FFF);
    obj->extra.data.saved_callback = obj->callback;
    obj->callback = StageCrystalPuzzle_Step_0028;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}
