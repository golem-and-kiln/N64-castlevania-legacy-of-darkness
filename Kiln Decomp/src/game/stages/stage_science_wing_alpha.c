/* Science Wing stage object state machines, flame/beam hazards, and glow animations. */

#include "game_api.h"
#include "stages/stage_science_wing_alpha.h"

static const f32 sOscillationRadii[2][2] = {
    { 16.0f, 8.0f },
    { 8.0f, 16.0f },
};

void * StageScienceWing_Step_0027(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig = node->figure;
    s16 depth;
    StageScienceStateEntry *entry;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->callback(node);
        return NULL;
    }

    depth = (s16)(node->state_depth + 1);
    node->state_depth = depth;
    entry = &node->state_stack[depth];
    entry->sub_state++;

    switch (entry->state) {
        case STAGE_SCIENCE_PHASE_RISE:
            StageScienceWing_Leaf_0028(node);
            break;
        case STAGE_SCIENCE_PHASE_WAIT:
            StageScienceWing_Leaf_0029(node);
            break;
        case STAGE_SCIENCE_PHASE_EXPAND:
            StageScienceWing_Leaf_0030(node);
            break;
        case STAGE_SCIENCE_PHASE_DOOR: {
            s32 node_bits = 0;

            memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
            WorldDoor_Leaf_0004(node_bits);
            break;
        }
        default:
            break;
    }

    node->state_depth = (s16)(node->state_depth - 1);
    StageScienceWing_Math_0031(node);
    return NULL;
}

void StageScienceWing_Leaf_0028(void *arg) {
    StageScienceNode *node = arg;

    if (node->anim_state == 6) {
        node->anim_state = 0;
        node->figure->pos.y = 2.0f;
        CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
    }
}

void StageScienceWing_Leaf_0029(void *arg) {
    StageScienceNode *node = arg;

    if (node->anim_state == 6) {
        node->anim_state = 0;
        CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
    }
}

void StageScienceWing_Leaf_0030(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig = node->figure;

    fig->pos.y += 0.0399999991f;
    if (fig->pos.y >= 11.0f) {
        fig->pos.y = 11.0f;
        CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
    }
}

s32 StageScienceWing_Math_0031(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig = node->figure;
    StageScienceGlowWork *glow = node->aux_data;
    StageScienceModelData *model = glow->model;
    s32 i;
    u16 pulse_angle;
    s32 result;

    for (i = 0; i < 2; i++) {
        f64 angle_d = ((f64)(u16)gGameState.state_field_052C * 200.0) + (f64)(i * 0x8000);
        u16 angle = (u16)(u32)angle_d;
        f32 rad_x = sOscillationRadii[i][0];
        f32 rad_y = sOscillationRadii[i][1];

        model->cos_vals[i] = rad_x + (((f32)coss(angle) / 32768.0f) * rad_x);
        model->sin_vals[i] = rad_y + (((f32)sins(angle) / 32768.0f) * rad_y);
    }

    model->color_r = gGameState.state_field_2B0C;
    model->color_g = gGameState.state_field_2B0D;
    model->env_alpha = 0xE0;
    model->color_b = gGameState.state_field_2B0E;

    pulse_angle = (u16)((u16)gGameState.state_field_052C * 0x2D8);
    model->alpha = (s16)(s32)((((f64)((f32)sins(pulse_angle) / 32768.0f)) + 1.0) * 128.0);

    result = WorldGen_Math_0127(model);
    fig->col_handle = result;
    return result;
}

s32 StageScienceWing_Step_0032(void *arg) {
    StageScienceNode *node = arg;
    StageScienceGlowWork *glow = node->aux_data;

    WorldGen_Leaf_0125(node);
    return glow->step_fn(node);
}

void * StageScienceWing_Leaf_0033(void *arg) {
    StageScienceNode *node = arg;
    s16 depth = (s16)(node->state_depth + 1);
    StageScienceStateEntry *entry = &node->state_stack[depth];

    node->state_depth = depth;
    entry->sub_state++;

    switch (entry->state) {
        case STAGE_SCIENCE_GATE_INIT:
            StageScienceWing_Step_0034(node);
            break;
        case STAGE_SCIENCE_GATE_STEP:
            StageScienceWing_Step_0035(node);
            break;
        default:
            break;
    }

    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageScienceWing_Step_0034(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig;
    void *gs_raw = &gGameState;
    const StageScienceGameStateView *gs_view = gs_raw;
    void *seg_ptr = NULL;
    u32 seg_off = CVL_SEG06_OFF_016010;
    u16 flags;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    node->figure = fig;
    if (fig == NULL) {
        node->callback(node);
        return;
    }

    flags = (u16)(fig->flags | 0x800U);
    fig->flags = flags;
    fig->dlist_offset = CVL_SEG06_OFF_016010;
    fig->flags = (u16)(flags | 0x100U);
    fig->extra_param = gWorkMem_0473;

    memcpy(&seg_ptr, &seg_off, sizeof(seg_off) < sizeof(seg_ptr) ? sizeof(seg_off) : sizeof(seg_ptr));
    fig->anim_ctx = WorldGen_Step_0104(seg_ptr, (s32)gWorkMem_0473, 8);
    fig->ambient_color = gs_view->ambient_color;
    fig->fog_color = gs_view->fog_color;

    WorldGen_Leaf_0036(node, fig);
    fig->type_id = (u16)(fig->type_id | CVL_FLAG_HIGH_BIT16);
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void * StageScienceWing_Step_0035(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    const StageScienceGameStateView *gs_view = gs_raw;
    s16 depth;
    StageScienceStateEntry *entry;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->callback(node);
        return NULL;
    }

    fig->ambient_color = gs_view->ambient_color;
    fig->fog_color = gs_view->fog_color;

    depth = (s16)(node->state_depth + 1);
    node->state_depth = depth;
    entry = &node->state_stack[depth];
    entry->sub_state++;

    switch (entry->state) {
        case STAGE_SCIENCE_DOOR_WAIT:
            StageScienceWing_Leaf_0036(node);
            break;
        case STAGE_SCIENCE_DOOR_EXIT: {
            s32 node_bits = 0;

            memcpy(&node_bits, &node, sizeof(node_bits) < sizeof(node) ? sizeof(node_bits) : sizeof(node));
            WorldDoor_Leaf_0004(node_bits);
            break;
        }
        default:
            break;
    }

    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageScienceWing_Leaf_0036(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *fig = node->figure;

    if (node->anim_state == 6) {
        node->anim_state = 0;
        fig->type_id = (u16)(fig->type_id & 0x7FFFU);
        CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
    }
}

void * StageScienceWing_Leaf_0037(void *arg) {
    StageScienceNode *node = arg;
    s16 depth = (s16)(node->state_depth + 1);
    StageScienceStateEntry *entry = &node->state_stack[depth];

    node->state_depth = depth;
    entry->sub_state++;

    switch (entry->state) {
        case STAGE_SCIENCE_BEAM_INIT:
            StageScienceWing_Math_0038(node);
            break;
        case STAGE_SCIENCE_BEAM_STEP:
            StageScienceWing_Math_0039(node);
            break;
        default:
            break;
    }

    node->state_depth = (s16)(node->state_depth - 1);
    return NULL;
}

void StageScienceWing_Math_0038(void *arg) {
    StageScienceNode *node = arg;
    StageScienceBeamWork *beam = CoreObj_Step_0067(node, 0, 0x14U, 0);
    StageScienceFigure *fig;
    StageScienceFigure *child_fig;
    void *gs_raw = &gGameState;
    const StageScienceGameStateView *gs_view = gs_raw;
    u16 flags;

    if (beam == NULL) {
        node->callback(node);
        return;
    }

    fig = CoreObj_Math_0131(0x10, gWorkMem_0319[0]);
    node->figure = fig;
    if (fig == NULL) {
        return;
    }

    flags = (u16)(fig->flags | 0x800U);
    fig->flags = flags;
    flags = (u16)(flags | 0x100U);
    fig->flags = flags;
    fig->dlist_offset = CVL_SEG06_OFF_017048;
    fig->flags = (u16)(flags | 0x80U);
    fig->extra_param = (u32)gGameState.state_field_2B14;
    fig->ambient_color = gs_view->ambient_color;
    fig->fog_color = gs_view->fog_color;
    WorldGen_Leaf_0036(node, fig);

    child_fig = CoreObj_Math_0132(0x10, fig);
    if (child_fig == NULL) {
        CoreObj_Step_0117(node->figure, 0);
        return;
    }

    flags = (u16)(child_fig->flags | 0x800U);
    child_fig->flags = flags;
    flags = (u16)(flags | 0x100U);
    child_fig->flags = flags;
    child_fig->dlist_offset = CVL_SEG06_OFF_015E10;
    child_fig->flags = (u16)(flags | 0x80U);
    child_fig->extra_param = (u32)gGameState.state_field_2B14;
    child_fig->ambient_color = gs_view->ambient_color;
    child_fig->pos.y = (f32)((f64)child_fig->pos.y - 240.0);
    child_fig->fog_color = gs_view->fog_color;

    if (StageScienceWing_Leaf_0041(node) == 0) {
        CoreObj_Step_0117(node->figure, 0);
        return;
    }

    if (StageScienceWing_Leaf_0042(node) == 0) {
        CoreObj_Step_0117(node->figure, 0);
        Flags_SetHighBit16(beam->vfx_handle);
        return;
    }

    beam->orig_callback = node->callback;
    node->callback = StageScienceWing_Leaf_0043;
    WorldGen_Leaf_0039(node);
    CoreObj_Leaf_0039(&node->state_stack[0], &node->state_depth);
}

void StageScienceWing_Math_0039(void *arg) {
    StageScienceNode *node = arg;
    StageScienceBeamWork *beam = node->aux_data;
    StageScienceFigure *fig = node->figure;
    void *gs_raw = &gGameState;
    const StageScienceGameStateView *gs_view = gs_raw;
    u16 angle_sin;
    u16 angle_cos;
    f32 sin_norm;
    f32 cos_norm;
    s16 base_rot;
    u32 timer;

    if (WorldGen_Step_0034(node, &fig->pos) != 0) {
        node->callback(node);
        return;
    }

    fig->ambient_color = gs_view->ambient_color;
    fig->fog_color = gs_view->fog_color;

    angle_sin = (u16)(u32)((f32)beam->timer * 384.0f);
    sin_norm = (f32)sins(angle_sin) / 32768.0f;
    fig->rot_y = (s16)(s32)((sin_norm * sin_norm * 12288.0f) - 6144.0f);

    angle_cos = (u16)(u32)(((f32)beam->timer * 384.0f) - 6912.0f);
    cos_norm = (f32)coss(angle_cos) / 32768.0f;
    base_rot = (s16)(s32)((cos_norm * cos_norm * 12288.0f) - 6144.0f);
    fig->child->rot_y = (s16)(s32)((f64)base_rot * 0.6 * -1.0);

    timer = beam->timer + 1U;
    beam->timer = timer;
    if ((timer % 9U) == 0U) {
        Vec3f spawn_pos = fig->child->world_pos;
        void *sprite = UiSprite_Step_0113(0x12, 0x12, &spawn_pos, 0x20800000);

        if (sprite != NULL) {
            Vec3f vel;
            void *cb_ptr = NULL;
            StageScienceSpriteCb cb_fn = StageScienceWing_Leaf_0040;

            vel.x = 0.159999996f;
            vel.y = 0.159999996f;
            vel.z = 0.159999996f;
            UiSprite_Math_0138(sprite, &vel, 0x8000U);
            UiSprite_Step_0150(sprite, 0x1EU);
            memcpy(&cb_ptr, &cb_fn, sizeof(cb_ptr) < sizeof(cb_fn) ? sizeof(cb_ptr) : sizeof(cb_fn));
            UiSprite_Step_0152(sprite, cb_ptr);
        }
    }
}

void * StageScienceWing_Leaf_0040(void *arg) {
    StageScienceSpriteWork *sprite = UiSprite_Step_0160(arg);

    sprite->pos_y = (f32)((f64)sprite->pos_y - 0.2);
    return NULL;
}

s32 StageScienceWing_Leaf_0041(void *arg) {
    StageScienceNode *node = arg;
    StageScienceBeamWork *beam = node->aux_data;
    StageScienceVfxWork *vfx;
    u16 param_val = 0;

    if ((gWorkMem_0432 & 0x10U) != 0U) {
        param_val = (u16)GfxVfx_Leaf_0060(10.0f);
    } else if ((gWorkMem_0432 & 0x20U) != 0U) {
        param_val = (u16)GfxVfx_Leaf_0060(15.0f);
    } else if ((gWorkMem_0432 & 0x40U) != 0U) {
        param_val = (u16)GfxVfx_Leaf_0060(20.0f);
    }

    vfx = GfxVfx_Step_0012(node->figure->child, 0, 0x500);
    if (vfx == NULL) {
        return 0;
    }

    beam->vfx_handle = vfx;
    vfx->flags_0A = (u16)((vfx->flags_0A & 0xF9FFU) | 0x400U);
    vfx->flags_02 = 0x4000U;
    vfx->param_06 = param_val;
    vfx->rot_x = 0;
    vfx->rot_y = 0;
    vfx->rot_z = 0;
    vfx->pos.y = -60.0f;
    vfx->pos.x = 0.0f;
    vfx->pos.z = 0.0f;
    vfx->scale_60 = 60.0f;
    return 1;
}

s32 StageScienceWing_Leaf_0042(void *arg) {
    StageScienceNode *node = arg;
    StageScienceFigure *child = node->figure->child;
    Vec3f vec;
    s32 child_bits = 0;
    void *sprite;

    vec.x = 0.0f;
    vec.z = 0.0f;
    vec.y = -60.0f;

    memcpy(&child_bits, &child, sizeof(child_bits) < sizeof(child) ? sizeof(child_bits) : sizeof(child));
    sprite = UiSprite_Step_0114(child_bits, 6, 6, &vec, NULL, 0x20800000);
    if (sprite == NULL) {
        return 0;
    }

    vec.x = 2.0f;
    vec.y = 2.0f;
    vec.z = 2.0f;
    UiSprite_Math_0138(sprite, &vec, 0x8000U);
    UiSprite_Step_0151(sprite, 2, 0x40U);
    return 1;
}

s32 StageScienceWing_Leaf_0043(void *arg) {
    StageScienceNode *node = arg;
    StageScienceBeamWork *beam = node->aux_data;

    if (beam->vfx_handle != NULL) {
        Flags_SetHighBit16(beam->vfx_handle);
    }

    return beam->orig_callback(node);
}
