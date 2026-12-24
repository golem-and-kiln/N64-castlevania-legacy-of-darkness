/*
 * Outer Wall stage interactive hazard barrier and sliding stone gate controllers,
 * including scrolling flame UV animation, trigger hitboxes, lighting transitions, and dust VFX.
 */
#include "game_api.h"
#include "stages/stage_outer_wall_beta.h"

#define OUTER_WALL_BARRIER_EVENT_FLAG    0x245
#define OUTER_WALL_GATE_LOWER_EVENT_FLAG 0x243
#define OUTER_WALL_EVENT_BIT_ACTIVATE_A  0x40000000U
#define OUTER_WALL_EVENT_BIT_ACTIVATE_B  0x00010000U
#define OUTER_WALL_EVENT_BIT_DEACTIVATE  0x00040000U

#define OUTER_WALL_COLOR_NORMAL_MAIN     0xCCCCCAFFU
#define OUTER_WALL_COLOR_FIRE_MAIN       0xFF9F4EFFU
#define OUTER_WALL_COLOR_FIRE_BRIGHT     0xFFC3ACFFU
#define OUTER_WALL_COLOR_NORMAL_SUB      0x101600FFU
#define OUTER_WALL_COLOR_FIRE_SUB        0x3D1600FFU
#define OUTER_WALL_COLOR_NORMAL_FOG      0x606060FFU
#define OUTER_WALL_COLOR_FIRE_FOG        0xFF2724FFU
#define OUTER_WALL_DUST_PARTICLE_COLOR   0x908050FFU

static u32 sOuterWallEventFlags = 0U;

static OuterWallEffectInit sBarrierEffectConfig = {
    0x06015218U,
    CVL_SEG06_OFF_015248,
    0x06005200U,
    0U,
    0.5f,
    -0.5f,
    0.0f,
    0.0f,
    0x00010606U,
    0U
};

static const OuterWallSpawnEntry sOuterWallSpawnTable[4] = {
    { { -230.0f,  80.0f,   560.0f }, 0x20B3U, 1U, 0U },
    { {  800.0f,  25.0f,   550.0f }, 0x20EFU, 2U, 0U },
    { {  260.0f, 380.0f, -1425.0f }, 0x20B3U, 4U, 0U },
    { { 1120.0f, 590.0f, -1470.0f }, 0x20B6U, 1U, 0U }
};

static s32 outer_wall_f32_to_s32(f32 value) {
    s32 bits = 0;

    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void outer_wall_dispatch_barrier_sub(OuterWallBarrierObj *obj, u8 state) {
    switch (state) {
        case 0U:
            StageOuterWall_Leaf_0059(obj);
            break;
        case 1U:
            StageOuterWall_Step_0060(obj);
            break;
        case 2U:
            StageOuterWall_Math_0061(obj);
            break;
        case 3U:
            StageOuterWall_Step_0062(obj);
            break;
        case 4U:
            StageOuterWall_Math_0063(obj);
            break;
        default:
            break;
    }
}

static void *outer_wall_dispatch_barrier_main(OuterWallBarrierObj *obj, u8 state) {
    switch (state) {
        case 0U:
            return StageOuterWall_Step_0057(obj);
        case 1U:
            return StageOuterWall_Leaf_0058(obj);
        case 2U:
            StageOuterWall_Leaf_0064(obj);
            break;
        default:
            break;
    }
    return NULL;
}

static void *outer_wall_dispatch_gate_main(StageOuterWallOuterWallGateObj *obj, u8 state) {
    switch (state) {
        case 0U:
            return StageOuterWall_Math_0072(obj);
        case 1U:
            return StageOuterWall_Leaf_0073(obj);
        case 2U:
            StageOuterWall_Leaf_0077(obj);
            break;
        default:
            break;
    }
    return NULL;
}

static void outer_wall_dispatch_gate_sub(StageOuterWallOuterWallGateObj *obj, u8 state) {
    switch (state) {
        case 0U:
            StageOuterWall_Leaf_0074(obj);
            break;
        case 1U:
            StageOuterWall_Leaf_0075(obj);
            break;
        case 2U: {
            s32 obj_key = 0;
            size_t copy_len = sizeof(obj_key) < sizeof(obj) ? sizeof(obj_key) : sizeof(obj);

            memcpy(&obj_key, &obj, copy_len);
            StageOuterWall_Leaf_0076(obj_key);
            break;
        }
        default:
            break;
    }
}

static void outer_wall_refresh_linked_actor(OuterWallBarrierObj *obj) {
    if (obj->linked_actor != NULL) {
        s32 actor_key = 0;
        size_t copy_len = sizeof(actor_key) < sizeof(obj->linked_actor)
                              ? sizeof(actor_key)
                              : sizeof(obj->linked_actor);

        memcpy(&actor_key, &obj->linked_actor, copy_len);
        if (LookupTable_FindByKey(actor_key) == NULL ||
            (GfxVfx_Step_0069(obj->linked_actor) & 0x10) != 0) {
            obj->linked_actor = NULL;
        }
    }
}

void StageOuterWall_Leaf_0053(s32 unused) {
    (void)unused;
}

void StageOuterWall_Leaf_0054(void *node) {
    OuterWallBarrierObj *obj = node;

    obj->destroy_cb(obj);
}

s32 StageOuterWall_Step_0055(void *node) {
    OuterWallSimpleObj *obj = node;

    WorldGen_Leaf_0125(obj);
    return obj->orig_destroy_cb(obj);
}

void *StageOuterWall_Leaf_0056(void *node) {
    OuterWallBarrierObj *obj = node;
    StageOuterWallOuterWallStateSlot *slot;
    void *result;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    result = outer_wall_dispatch_barrier_main(obj, slot->state);
    obj->state_depth--;
    return result;
}

void *StageOuterWall_Step_0057(void *node) {
    OuterWallBarrierObj *obj = node;
    OuterWallEffectDesc *effect;
    StageOuterWallOuterWallFigure *fig;
    StageOuterWallOuterWallStateSlot *slot;
    u32 model_seg_off = CVL_SEG06_OFF_015248;
    s32 idx;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, OUTER_WALL_BARRIER_EVENT_FLAG) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    effect = WorldGen_Step_0128(obj, &sBarrierEffectConfig, 0);
    if (effect == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    obj->effect_desc = effect;
    effect->alpha = 0x80;
    effect->color_b = 0x99U;
    effect->color_g = 0x99U;
    effect->color_r = 0x99U;
    effect->mode = 3U;

    fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->model_asset = NULL;
    memcpy(&fig->model_asset, &model_seg_off,
           sizeof(model_seg_off) < sizeof(fig->model_asset) ? sizeof(model_seg_off) : sizeof(fig->model_asset));
    fig->render_flags |= 0x1000U;
    fig->asset_table = (s32)gWorkMem_0473;
    obj->kind_id |= 0x1000U;
    obj->model_anim = WorldGen_Step_0103(fig->model_asset, fig->asset_table);
    fig->material_data = WorldGen_Step_0104(fig->model_asset, fig->asset_table, 1);
    fig->flags |= CVL_FLAG_HIGH_BIT16;
    fig->effect_handle = WorldGen_Math_0127(effect);

    obj->alpha_phase = 0U;
    for (idx = 0; idx < 2; idx++) {
        obj->wave_timer_u[idx] = 0;
        obj->wave_timer_v[idx] = 0;
    }
    obj->linked_actor = NULL;
    obj->light_timer = 0;
    obj->light_phase = 0U;
    obj->trigger_group = NULL;
    obj->hit_sfx_cooldown = 0;

    if (WorldGen_Step_0123(obj) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    obj->orig_destroy_cb = obj->destroy_cb;
    obj->destroy_cb = StageOuterWall_Step_0067;

    if (StageOuterWall_Leaf_0066(obj) == 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    obj->trigger_group->flags &= 0xFEFFU;
    obj->trigger_group->flags &= 0xF7FFU;
    fig->material_data = WorldGen_Step_0104(fig->model_asset, fig->asset_table, 8);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);

    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    return outer_wall_dispatch_barrier_main(obj, slot->state);
}

void *StageOuterWall_Leaf_0058(void *node) {
    OuterWallBarrierObj *obj = node;
    StageOuterWallOuterWallStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->counter++;
        return outer_wall_dispatch_barrier_main(obj, slot->state);
    }

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    outer_wall_dispatch_barrier_sub(obj, slot->state);
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Leaf_0059(void *node) {
    OuterWallBarrierObj *obj = node;
    StageOuterWallOuterWallFigure *fig = obj->figure;

    if ((sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_ACTIVATE_A) != 0U &&
        (sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_ACTIVATE_B) != 0U) {
        fig->flags &= 0x7FFFU;
        fig->scale_y = 0.0f;
        fig->flags |= 0x1000U;
        Archive_Step_0184(0x1C2);
        Archive_Step_0184(0x381);
        Archive_Step_0184(0x380);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Step_0060(void *node) {
    OuterWallBarrierObj *obj = node;
    OuterWallLinkedActor *linked;

    linked = WorldGen_Step_0137(sOuterWallSpawnTable[2].actor_id, sOuterWallSpawnTable[2].param);
    obj->linked_actor = linked;
    if (linked != NULL && (linked->flags & 0x1000U) != 0U) {
        gWorkMem_0479 = 3U;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Math_0061(void *node) {
    OuterWallBarrierObj *obj = node;
    OuterWallSpawnInfo *spawn = obj->spawn_info;
    StageOuterWallOuterWallFigure *fig = obj->figure;

    fig->scale_y = (f32)((f64)fig->scale_y + 0.00266666666667);
    fig->pos.y = (f32)(((f64)spawn->pos.y - 29.0) + ((10.0 * (f64)fig->scale_y) * 29.0));

    outer_wall_refresh_linked_actor(obj);

    obj->trigger_group->flags |= 0x0100U;
    obj->trigger_group->flags |= 0x0800U;
    fig->material_data = WorldGen_Step_0104(fig->model_asset, fig->asset_table, 1);

    StageOuterWall_Math_0065(obj);
    StageOuterWall_Math_0068(obj, 0, 0, 0);
    StageOuterWall_Math_0069(obj);

    if ((f64)fig->scale_y >= 0.1) {
        fig->scale_y = 0.100000001f;
        fig->pos.y = spawn->pos.y;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Step_0062(void *node) {
    OuterWallBarrierObj *obj = node;

    outer_wall_refresh_linked_actor(obj);

    StageOuterWall_Math_0065(obj);
    StageOuterWall_Math_0068(obj, 0, 0, 0);
    StageOuterWall_Math_0069(obj);

    if ((sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_DEACTIVATE) != 0U) {
        Archive_Step_0184(0x8381);
        Archive_Step_0184(0x8380);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Math_0063(void *node) {
    OuterWallBarrierObj *obj = node;
    OuterWallSpawnInfo *spawn = obj->spawn_info;
    StageOuterWallOuterWallFigure *fig = obj->figure;

    outer_wall_refresh_linked_actor(obj);

    fig->scale_y = (f32)((f64)fig->scale_y - 0.00266666666667);
    fig->pos.y = (f32)(((f64)spawn->pos.y - 29.0) + ((10.0 * (f64)fig->scale_y) * 29.0));

    StageOuterWall_Math_0065(obj);
    StageOuterWall_Math_0068(obj, 0, 0, 0);
    StageOuterWall_Math_0069(obj);

    if ((f64)fig->scale_y <= 0.0) {
        fig->flags |= CVL_FLAG_HIGH_BIT16;
        obj->destroy_cb(obj);
    }
}

void StageOuterWall_Leaf_0064(void *node) {
    OuterWallBarrierObj *obj = node;

    obj->destroy_cb(obj);
}

s32 StageOuterWall_Math_0065(void *node) {
    OuterWallBarrierObj *obj = node;
    OuterWallEffectDesc *effect = obj->effect_desc;
    StageOuterWallOuterWallFigure *fig = obj->figure;
    f32 u_scale;
    f32 v_scale;
    s16 sin_val;
    s16 cos_val;
    f32 wave_sum;

    effect->color_r = gGameState.state_field_2B0C;
    effect->color_g = gGameState.state_field_2B0D;
    effect->color_b = gGameState.state_field_2B0E;

    u_scale = (f32)(1 << effect->shift_u);
    v_scale = (f32)(1 << effect->shift_v);

    obj->wave_timer_u[0]++;
    if (obj->wave_timer_u[0] >= 0x142) {
        obj->wave_timer_u[0] = 0;
    }
    obj->wave_timer_v[0]++;
    if (obj->wave_timer_v[0] >= 0xC6) {
        obj->wave_timer_v[0] = 0;
    }
    obj->wave_timer_u[1]++;
    if (obj->wave_timer_u[1] >= 0x56) {
        obj->wave_timer_u[1] = 0;
    }
    obj->wave_timer_v[1]++;
    if (obj->wave_timer_v[1] >= 0xDC) {
        obj->wave_timer_v[1] = 0;
    }

    sin_val = (s16)sins((u16)(obj->wave_timer_u[0] * 0xCC));
    cos_val = (s16)coss((u16)(obj->wave_timer_v[0] * 0x14C));
    wave_sum = ((f32)cos_val / 32768.0f) + ((f32)sin_val / 32768.0f);
    effect->scroll_u1 = (f32)((((f64)wave_sum + 2.0) * (f64)u_scale) * 0.2 * 0.25);

    sin_val = (s16)sins((u16)(obj->wave_timer_u[1] * 0x300));
    cos_val = (s16)coss((u16)(obj->wave_timer_v[1] * 0x12A));
    wave_sum = ((f32)cos_val / 32768.0f) + ((f32)sin_val / 32768.0f);
    effect->scroll_u2 = (f32)(((((f64)wave_sum + 2.0) + 4.0) * (f64)u_scale) * 0.2 * 0.25);

    effect->scroll_v1 = (f32)((f64)effect->scroll_v1 + (((f64)v_scale * 0.7) / 30.0));
    effect->scroll_v2 = effect->scroll_v2 + (v_scale / 30.0f);
    if (effect->scroll_v1 > v_scale) {
        effect->scroll_v1 -= v_scale;
    }
    if (effect->scroll_v2 > v_scale) {
        effect->scroll_v2 -= v_scale;
    }

    obj->alpha_phase = (obj->alpha_phase + 0x888U) & 0xFFFFU;
    effect->alpha = (s16)((s32)((f64)(f32)((f64)sins((u16)obj->alpha_phase) / 32768.0) * 32.0) + 0x80);

    fig->effect_handle = WorldGen_Math_0127(effect);
    return fig->effect_handle;
}

s32 StageOuterWall_Leaf_0066(void *node) {
    OuterWallBarrierObj *obj = node;
    StageOuterWallOuterWallFigure *fig = obj->figure;
    OuterWallTriggerGroup *group;
    s32 idx;

    group = GfxVfx_Step_0008(fig);
    if (group == NULL) {
        return 0;
    }

    obj->trigger_group = group;
    group->config_flags = (u16)((group->config_flags & 0xF9FFU) | 0x0400U);
    group->config_flags = (u16)((group->config_flags & 0xFFFCU) | 0x0003U);

    for (idx = 0; idx < 2; idx++) {
        OuterWallTriggerBox *box = GfxVfx_Step_0010(fig, 1);

        if (box == NULL) {
            return 0;
        }
        GfxVfx_Leaf_0014(group, box, 9);
        box->box_flags = 0x4004U;
        box->damage_param = 0x3E8;
        box->offset_y = -400.0f;
        box->radius = 30.0f;
        box->height = 800.0f;
    }

    return 1;
}

s32 StageOuterWall_Step_0067(void *node) {
    OuterWallBarrierObj *obj = node;

    if (obj->trigger_group != NULL) {
        Flags_SetHighBit16(obj->trigger_group);
    }
    WorldGen_Leaf_0125(obj);
    return obj->orig_destroy_cb(obj);
}

void StageOuterWall_Math_0068(void *node, s32 unused1, s32 unused2, s32 unused3) {
    OuterWallBarrierObj *obj = node;
    OuterWallSpawnInfo *spawn = obj->spawn_info;
    StageOuterWallOuterWallFigure *player_fig = NULL;
    OuterWallTriggerBox *box0;
    u16 angle;
    f32 octant_t;
    f32 abs_t;
    f64 radius_scale;
    size_t copy_len;

    (void)unused1;
    (void)unused2;
    (void)unused3;

    copy_len = sizeof(gWorkMem_0460) < sizeof(player_fig) ? sizeof(gWorkMem_0460) : sizeof(player_fig);
    memcpy(&player_fig, &gWorkMem_0460, copy_len);

    angle = (u16)CoreObj_Math_0112(player_fig->pos.z - spawn->pos.z, player_fig->pos.x - spawn->pos.x);
    octant_t = (f32)(((s32)(angle & 0x1FFFU)) - 0x1000) / 4096.0f;
    abs_t = (octant_t < 0.0f) ? -octant_t : octant_t;
    radius_scale = (f64)(f32)(((f64)abs_t * 0.08239220029) + 1.0);

    box0 = obj->trigger_group->first_box;
    box0->offset_x = (f32)(((f64)((f32)coss(angle) / 32768.0f) * 770.0) * radius_scale);
    box0->offset_z = (f32)(((f64)((f32)sins(angle) / 32768.0f) * 770.0) * radius_scale);

    obj->hit_sfx_cooldown--;
    if (obj->hit_sfx_cooldown < 0) {
        obj->hit_sfx_cooldown = 0;
    }

    if (obj->trigger_group->hit_active != 0 && obj->hit_sfx_cooldown <= 0) {
        OuterWallPlayerCtrl *player_ctrl = NULL;
        size_t ctrl_len = sizeof(gGameState.state_field_2964) < sizeof(player_ctrl)
                              ? sizeof(gGameState.state_field_2964)
                              : sizeof(player_ctrl);

        memcpy(&player_ctrl, &gGameState.state_field_2964, ctrl_len);
        if ((player_ctrl->status->flags & 4U) != 0U) {
            void *body_raw = gGameState.state_field_2960;
            StageOuterWallOuterWallFigure *player_body = body_raw;

            Archive_Math_0176(0x2CB, &player_body->pos);
            obj->hit_sfx_cooldown = 0x3C;
        }
    }

    if (obj->linked_actor != NULL && obj->linked_actor->figure != NULL) {
        StageOuterWallOuterWallFigure *linked_fig = obj->linked_actor->figure;
        OuterWallTriggerBox *box1 = box0->next;
        u16 linked_angle;
        f32 linked_t;
        f32 linked_abs_t;
        f64 linked_scale;

        linked_angle = (u16)CoreObj_Math_0112(linked_fig->pos.z - spawn->pos.z,
                                              linked_fig->pos.x - spawn->pos.x);
        linked_t = (f32)(((s32)(linked_angle & 0x1FFFU)) - 0x1000) / 4096.0f;
        linked_abs_t = (linked_t < 0.0f) ? -linked_t : linked_t;
        linked_scale = (f64)(f32)(((f64)linked_abs_t * 0.08239220029) + 1.0);

        box1->offset_x = (f32)(((f64)((f32)coss(linked_angle) / 32768.0f) * 770.0) * linked_scale);
        box1->offset_z = (f32)(((f64)((f32)sins(linked_angle) / 32768.0f) * 770.0) * linked_scale);
    }
}

s32 StageOuterWall_Math_0069(void *node) {
    OuterWallBarrierObj *obj = node;
    f32 blend_t = (f32)obj->light_timer / 30.0f;
    s32 main_color;
    s32 sub_color;
    s32 fog_color;
    void *main_color_arg = NULL;

    switch (obj->light_phase) {
        case 0U:
            main_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_NORMAL_MAIN, OUTER_WALL_COLOR_FIRE_MAIN, blend_t);
            sub_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_NORMAL_SUB, OUTER_WALL_COLOR_FIRE_SUB, blend_t);
            fog_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_NORMAL_FOG, OUTER_WALL_COLOR_FIRE_FOG, blend_t);
            memcpy(&main_color_arg, &main_color,
                   sizeof(main_color) < sizeof(main_color_arg) ? sizeof(main_color) : sizeof(main_color_arg));
            WorldGen_Leaf_0186(main_color_arg);
            WorldGen_Leaf_0187(sub_color);
            WorldGen_Leaf_0188(fog_color);
            obj->light_timer++;
            if (obj->light_timer >= 0x1F) {
                obj->light_timer = 0;
                obj->light_phase = 1U;
            }
            if ((sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_DEACTIVATE) != 0U) {
                obj->light_timer = 0;
                obj->light_phase = 3U;
            }
            break;

        case 1U:
            main_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_MAIN, OUTER_WALL_COLOR_FIRE_BRIGHT, blend_t);
            fog_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_FOG, 0xFF6060FFU, blend_t);
            memcpy(&main_color_arg, &main_color,
                   sizeof(main_color) < sizeof(main_color_arg) ? sizeof(main_color) : sizeof(main_color_arg));
            WorldGen_Leaf_0186(main_color_arg);
            WorldGen_Leaf_0188(fog_color);
            obj->light_timer++;
            if (obj->light_timer >= 0x1F) {
                obj->light_timer = 0;
                obj->light_phase = 2U;
            }
            if ((sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_DEACTIVATE) != 0U) {
                obj->light_timer = 0;
                obj->light_phase = 3U;
            }
            break;

        case 2U:
            main_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_BRIGHT, OUTER_WALL_COLOR_FIRE_MAIN, blend_t);
            fog_color = StageOuterWall_Leaf_0070(0xFF6060FFU, OUTER_WALL_COLOR_FIRE_FOG, blend_t);
            memcpy(&main_color_arg, &main_color,
                   sizeof(main_color) < sizeof(main_color_arg) ? sizeof(main_color) : sizeof(main_color_arg));
            WorldGen_Leaf_0186(main_color_arg);
            WorldGen_Leaf_0188(fog_color);
            obj->light_timer++;
            if (obj->light_timer >= 0x1F) {
                obj->light_timer = 0;
                obj->light_phase = 1U;
            }
            if ((sOuterWallEventFlags & OUTER_WALL_EVENT_BIT_DEACTIVATE) != 0U) {
                obj->light_timer = 0;
                obj->light_phase = 3U;
            }
            break;

        case 3U:
            main_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_MAIN, OUTER_WALL_COLOR_NORMAL_MAIN, blend_t);
            sub_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_SUB, OUTER_WALL_COLOR_NORMAL_SUB, blend_t);
            fog_color = StageOuterWall_Leaf_0070(OUTER_WALL_COLOR_FIRE_FOG, OUTER_WALL_COLOR_NORMAL_FOG, blend_t);
            memcpy(&main_color_arg, &main_color,
                   sizeof(main_color) < sizeof(main_color_arg) ? sizeof(main_color) : sizeof(main_color_arg));
            WorldGen_Leaf_0186(main_color_arg);
            WorldGen_Leaf_0187(sub_color);
            WorldGen_Leaf_0188(fog_color);
            obj->light_timer++;
            if (obj->light_timer >= 0x1F) {
                obj->light_timer = 0;
                obj->light_phase = 4U;
                gWorkMem_0479 = 4U;
            }
            break;

        case 4U:
        default:
            break;
    }

    return 0;
}

s32 StageOuterWall_Leaf_0070(u32 color_from, u32 color_to, f32 factor) {
    u8 channels[3];
    s32 shift = 24;
    s32 idx;

    for (idx = 0; idx < 3; idx++) {
        f32 c_from = (f32)((color_from >> shift) & 0xFFU);
        f32 c_to = (f32)((color_to >> shift) & 0xFFU);
        f32 blended = ((c_to - c_from) * factor) + c_from;

        if ((f64)blended < 0.0) {
            blended = 0.0f;
        } else if ((f64)blended > 255.0) {
            blended = 255.0f;
        }
        channels[idx] = (u8)(u32)blended;
        shift -= 8;
    }

    return (s32)(((u32)channels[0] << 24) | ((u32)channels[1] << 16) | ((u32)channels[2] << 8) | 0xFFU);
}

void *StageOuterWall_Leaf_0071(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;
    StageOuterWallOuterWallStateSlot *slot;
    void *result;

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    result = outer_wall_dispatch_gate_main(obj, slot->state);
    obj->state_depth--;
    return result;
}

void *StageOuterWall_Math_0072(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;
    OuterWallSpawnInfo *spawn = obj->spawn_info;
    StageOuterWallOuterWallFigure *fig;
    StageOuterWallOuterWallStateSlot *slot;

    obj->gate_variant = ((f64)spawn->pos.y < 200.0) ? 0U : 1U;

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_cb(obj);
        return NULL;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->asset_table = gGameState.state_field_2B14;
    {
        u32 model_seg_off = (obj->gate_variant == 0U) ? CVL_SEG06_OFF_018A28 : CVL_SEG06_OFF_018570;

        fig->model_asset = NULL;
        memcpy(&fig->model_asset, &model_seg_off,
               sizeof(model_seg_off) < sizeof(fig->model_asset) ? sizeof(model_seg_off) : sizeof(fig->model_asset));
    }
    fig->render_flags |= 0x0900U;
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));

    obj->kind_id |= 0x1000U;
    obj->model_anim = WorldGen_Step_0103(fig->model_asset, fig->asset_table);
    fig->material_data = WorldGen_Step_0104(fig->model_asset, fig->asset_table, 1);
    obj->kind_id |= 0x0800U;
    obj->collision_cb = StageOuterWall_Step_0078;
    obj->slide_delay = 0x5A;
    WorldGen_Leaf_0159(fig, &obj->col_state);

    if (WorldGen_Step_0123(obj) != 0) {
        obj->destroy_cb(obj);
        return NULL;
    }

    obj->orig_destroy_cb = obj->destroy_cb;
    obj->destroy_cb = StageOuterWall_Step_0080;
    WorldGen_Leaf_0039(obj);

    if (obj->gate_variant == 0U && CoreObj_Leaf_0106(&gWorkMem_0431, OUTER_WALL_GATE_LOWER_EVENT_FLAG) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        slot = &obj->state_stack[obj->state_depth];
        slot->counter++;
        return outer_wall_dispatch_gate_main(obj, slot->state);
    }

    if (obj->gate_variant == 1U && CoreObj_Leaf_0106(&gWorkMem_0431, OUTER_WALL_BARRIER_EVENT_FLAG) != 0) {
        fig->pos.x = (f32)((f64)spawn->pos.x - 60.0);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 2);
        slot = &obj->state_stack[obj->state_depth];
        slot->counter++;
        return outer_wall_dispatch_gate_main(obj, slot->state);
    }

    if (obj->gate_variant == 0U) {
        fig->pos.x = (f32)((f64)spawn->pos.x - 78.0);
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    return outer_wall_dispatch_gate_main(obj, slot->state);
}

void *StageOuterWall_Leaf_0073(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;
    StageOuterWallOuterWallFigure *fig = obj->figure;
    StageOuterWallOuterWallStateSlot *slot;

    if (WorldGen_Step_0034(obj, &obj->spawn_info->pos) != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        slot = &obj->state_stack[obj->state_depth];
        slot->counter++;
        return outer_wall_dispatch_gate_main(obj, slot->state);
    }

    WorldGen_Leaf_0159(fig, &obj->col_state);
    memcpy(&fig->ambient_color, &gGameState.state_field_2B0C, sizeof(fig->ambient_color));
    memcpy(&fig->fog_color, &gGameState.state_field_007C, sizeof(fig->fog_color));

    obj->state_depth++;
    slot = &obj->state_stack[obj->state_depth];
    slot->counter++;
    outer_wall_dispatch_gate_sub(obj, slot->state);
    obj->state_depth--;
    return NULL;
}

void StageOuterWall_Leaf_0074(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;
    StageOuterWallOuterWallFigure *fig = obj->figure;

    if ((obj->gate_variant == 0U && CoreObj_Leaf_0106(&gWorkMem_0431, OUTER_WALL_GATE_LOWER_EVENT_FLAG) != 0) ||
        (obj->gate_variant == 1U && CoreObj_Leaf_0106(&gWorkMem_0431, OUTER_WALL_BARRIER_EVENT_FLAG) != 0)) {
        obj->slide_delay--;
        if (obj->slide_delay <= 0) {
            obj->slide_sfx_handle = Archive_Step_0209(0x29E, &fig->pos);
            if (Archive_Step_0220(obj->slide_sfx_handle) != 0) {
                Archive_Math_0214(obj->slide_sfx_handle,
                                  outer_wall_f32_to_s32(20.0f),
                                  outer_wall_f32_to_s32(200.0f));
                Archive_Math_0215(obj->slide_sfx_handle, outer_wall_f32_to_s32(15.0f), 0);
                Archive_Step_0212(obj->slide_sfx_handle, 0);
            }
            CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        }
    }
}

void StageOuterWall_Leaf_0075(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;
    OuterWallSpawnInfo *spawn = obj->spawn_info;
    StageOuterWallOuterWallFigure *fig = obj->figure;

    if (obj->gate_variant == 0U) {
        fig->pos.x = (f32)((f64)fig->pos.x + 0.666666666667);
    } else {
        fig->pos.x = (f32)((f64)fig->pos.x - 0.666666666667);
    }

    if (obj->gate_variant == 0U && (((u16)gWorkMem_0421 % 15U) == 1U)) {
        f32 scale_val = (f32)((((f64)(f32)CoreObj_Leaf_0102(0x2710) * 0.0001) * 0.5) + 1.2);
        Vec3f dust_scale;
        Vec3f dust_pos;
        s32 rand_offset;
        void *particle;

        dust_scale.x = scale_val;
        dust_scale.y = scale_val;
        dust_scale.z = scale_val;

        dust_pos.x = (f32)((f64)spawn->pos.x - 22.0);
        dust_pos.y = (f32)((f64)spawn->pos.y - 2.0);
        rand_offset = (s32)CoreObj_Leaf_0102(0x4E20) - 0x2710;
        dust_pos.z = (f32)((((f64)(f32)rand_offset * 0.0001) * 20.0) + (f64)spawn->pos.z);

        particle = UiSprite_Step_0113(0x1E, 0x1E, &dust_pos, 0x20000000);
        if (particle != NULL) {
            UiSprite_Math_0138(particle, &dust_scale, 0x2000);
            UiSprite_Step_0144(particle, OUTER_WALL_DUST_PARTICLE_COLOR, 0x800);
            UiSprite_Step_0152(particle, StageOuterWall_Leaf_0079);
        }
    }

    if ((obj->gate_variant == 0U && fig->pos.x >= spawn->pos.x) ||
        (obj->gate_variant == 1U && (f64)fig->pos.x <= ((f64)spawn->pos.x - 60.0))) {
        if (Archive_Step_0220(obj->slide_sfx_handle) != 0) {
            Archive_Step_0211(obj->slide_sfx_handle);
            obj->slide_sfx_handle = 0;
        }
        if (obj->gate_variant == 0U) {
            fig->pos.x = spawn->pos.x;
        } else {
            fig->pos.x = (f32)((f64)spawn->pos.x - 60.0);
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageOuterWall_Leaf_0076(s32 unused) {
    (void)unused;
}

void StageOuterWall_Leaf_0077(void *node) {
    StageOuterWallOuterWallGateObj *obj = node;

    obj->destroy_cb(obj);
}

s32 StageOuterWall_Step_0078(void *node, void *other) {
    StageOuterWallOuterWallGateObj *obj = node;

    return WorldGen_Leaf_0157(obj->figure, other, &obj->col_state);
}
