/* Carrie Fernandez homing energy orb, cloth/cape simulation, and charge aura effects. */

#include "game_api.h"
#include "characters/char_carrie_gamma.h"

static const u16 sCarrieImpactSoundIds[] = {
    0x0409,
    0x0409,
    0x0409,
    0x0000,
};

static Vec3f sCarrieHandOffset = { 52.0f, -5.0f, 0.0f };
static Vec3f sCarrieBurstScale = { 0.5f, 0.5f, 0.5f };
static Vec3f sCarrieChildScale = { 0.3f, 0.3f, 0.3f };

static u32 sCarrieOrbAnimFrames[] = {
    0x02120000U, 0x3F800000U,
    0x05030000U, 0x3F800000U,
    0x06080000U, 0x3F800000U,
    0x0B070000U, 0x3F800000U,
    0x02000000U, 0x3F800000U,
    0xFFFF0000U, 0x437F0000U,
};

static u32 sCarrieOrbDisplayData[] = {
    0x1213030CU, 0x080F0709U, 0x0010FFFFU, 0x00000003U, 0x00070008U, 0x00128000U,
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x05003000U, 0xF5500000U, 0x07098260U,
    0xE6000000U, 0x00000000U, 0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU, 0xFD100000U, 0x09006160U,
    0xE8000000U, 0x00000000U, 0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U, 0xDF000000U, 0x00000000U,
    0x06040200U, 0x000A0806U, 0x060A060CU, 0x00100E0CU, 0x06161412U, 0x00081A18U,
    0x061E181CU, 0x0016121CU, 0x06042014U, 0x00121420U, 0x06220E02U, 0x0000020EU,
    0x06042408U, 0x00240608U, 0x06040826U, 0x00081826U, 0x06100C06U, 0x001A1C18U,
    0x061E1C12U, 0x00220C0EU, 0xDF000000U, 0x00000000U,
};

static const CharCarrieEffectInit sCarrieEffectInitTemplate = {
    0x00010000U,
    20.0f,
    -30.0f,
    0.0f,
    { 3.5f, 3.5f, 3.5f },
    0,
    0,
    0x00008000U,
    &sCarrieOrbDisplayData[3],
};

static void *sCarrieGlowListA[] = {
    &sCarrieOrbDisplayData[6],
    NULL,
};

static void *sCarrieGlowListB[] = {
    &sCarrieOrbDisplayData[36],
    NULL,
};

static u32 sCarrieGlowFlags[] = {
    0x00000014U,
    0x000000FFU,
};

static const CharCarrieBoneRule sCarrieBoneRules[] = {
    { 0, 0, 0x00, 100.0f },
    { 0, 0, 0x03, 100.0f },
    { 0, 0, 0x07, 100.0f },
    { 0, 0, 0x08, 100.0f },
    { 0, 0, 0x12, 100.0f },
    { 1, 1, 0x00, -240.0f },
    { 1, 2, 0x00, -110.0f },
    { 0, 1, 0x03, 60.0f },
    { 0, 2, 0x03, 220.0f },
    { 1, 0, 0x03, 210.0f },
    { 0, 1, 0x07, 60.0f },
    { 1, 0, 0x07, 210.0f },
    { 1, 2, 0x07, -220.0f },
    { 0, 1, 0x08, 160.0f },
    { 1, 0, 0x08, 210.0f },
    { 0, 2, 0x12, 100.0f },
    { 1, 1, 0x12, -240.0f },
};

static void CharCarrie_DispatchOrbPhase(CharCarrieGammaCharCarrieObject *obj, u8 handler_idx) {
    switch (handler_idx) {
    case CARRIE_ORB_PHASE_INIT:
        CharCarrie_Math_0058(obj);
        break;
    case CARRIE_ORB_PHASE_HOMING:
        CharCarrie_Math_0059(obj);
        break;
    case CARRIE_ORB_PHASE_FINISH:
        CharCarrie_Leaf_0060(obj);
        break;
    }
}

void * CharCarrie_Math_0059(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieExtra *extra = obj->extra_data;
    CharCarrieOwnerState *owner = extra->owner;
    CharCarrieFigNode *fig = obj->player_fig;
    CharCarrieBoltState *bolt = &extra->bolt;
    Vec3f *target_pos = TransformNode_ResolveBuffer(&bolt->transform_node);
    s16 timer = bolt->step_timer;
    f32 timer_f = (f32)timer;
    f32 dx = target_pos->x - (bolt->end_pos.x + (bolt->vel.x * timer_f));
    f32 dz = target_pos->z - (bolt->end_pos.z + (bolt->vel.z * timer_f));
    f32 lerp_t;
    f32 delta_x;
    f32 delta_y;
    f32 delta_z;
    f32 cur_x;
    f32 cur_y;
    f32 cur_z;
    Vec3f step_delta;
    s32 step_iter;

    if ((timer != 0) && ((f64)__osSdkHelper_118((dx * dx) + (dz * dz)) < 10.0)) {
        s16 dur = bolt->duration;
        f32 blend = 0.5f;
        if (dur != 0) {
            blend = (f32)(0.5f + ((0.5 * (f64)bolt->step_timer) / (f64)dur));
        }
        bolt->end_pos.x += dx * blend;
        bolt->end_pos.z += dz * blend;
    }

    bolt->start_pos.x += bolt->vel.x;
    bolt->start_pos.y += bolt->vel.y;
    bolt->start_pos.z += bolt->vel.z;
    bolt->end_pos.x += bolt->vel.x;
    bolt->end_pos.y += bolt->vel.y;
    bolt->end_pos.z += bolt->vel.z;
    bolt->vel.y += bolt->gravity;

    lerp_t = 1.0f;
    if (bolt->duration != 0) {
        lerp_t = 1.0f - ((f32)bolt->step_timer / (f32)bolt->duration);
    }

    delta_x = (bolt->end_pos.x - bolt->start_pos.x) * lerp_t;
    delta_y = (bolt->end_pos.y - bolt->start_pos.y) * lerp_t;
    delta_z = (bolt->end_pos.z - bolt->start_pos.z) * lerp_t;

    cur_x = delta_x + bolt->start_pos.x;
    cur_y = delta_y + bolt->start_pos.y;
    cur_z = delta_z + bolt->start_pos.z;

    step_delta.x = cur_x - fig->pos.x;
    step_delta.y = cur_y - fig->pos.y;
    step_delta.z = cur_z - fig->pos.z;

    fig->pos.x = cur_x;
    fig->pos.y = cur_y;
    fig->pos.z = cur_z;

    for (step_iter = 0; step_iter < 3; step_iter++) {
        s16 col_idx = bolt->col_step_idx;
        s32 hit_res;

        bolt->col_step_idx = col_idx + 1;
        hit_res = GfxRender_Math_0088(obj, col_idx);
        if (hit_res < 0) {
            u8 handler_idx;

            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
            obj->state_stack[obj->state_depth * 2] += 1;
            handler_idx = obj->state_stack[(obj->state_depth * 2) + 1];
            CharCarrie_DispatchOrbPhase(obj, handler_idx);
            return NULL;
        }
        if (hit_res != 0) {
            s32 impact_mode = (bolt->impact_kind == 4) ? 2 : 0;
            u32 color_primary = 0xFF8000FFU;
            u32 color_secondary = CVL_FLAG_HIGH_BIT32 | 0xFFU;
            s32 color_primary_s = 0;
            s32 color_secondary_s = 0;

            CoreObj_Math_0100(&step_delta, 1.0f);
            fig->pos.x = bolt->hit_pos.x - step_delta.x;
            fig->pos.y = bolt->hit_pos.y - step_delta.y;
            fig->pos.z = bolt->hit_pos.z - step_delta.z;
            CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);

            memcpy(&color_primary_s, &color_primary, sizeof(color_primary_s));
            memcpy(&color_secondary_s, &color_secondary, sizeof(color_secondary_s));
            ActorCore_Math_0053(
                impact_mode,
                &fig->pos,
                &bolt->vel,
                &bolt->hit_normal,
                3.0f,
                1.0f,
                color_primary_s,
                color_secondary_s
            );
            Archive_Math_0176(sCarrieImpactSoundIds[bolt->sound_idx], &fig->pos);
        }
    }

    fig->scale.x *= 1.5f;
    fig->scale.y *= 1.5f;
    fig->scale.z *= 1.5f;
    CoreMath_Math_0001(fig, bolt->roll_angle, step_delta.x, step_delta.y, step_delta.z);
    bolt->roll_angle = (s16)((f64)bolt->roll_angle + (3.0 * (360.0 / (f64)kFloatConst_0276) * 182.044448853));

    if (owner->end_flag != 0) {
        u8 handler_idx;

        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 2);
        obj->state_stack[obj->state_depth * 2] += 1;
        handler_idx = obj->state_stack[(obj->state_depth * 2) + 1];
        CharCarrie_DispatchOrbPhase(obj, handler_idx);
        return NULL;
    }

    if (bolt->step_timer != 0) {
        bolt->step_timer -= 1;
    }
    return NULL;
}

void CharCarrie_Leaf_0060(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;

    Flags_SetHighBit16(obj->extra_data->owner);
    obj->callback(obj);
}

s32 CharCarrie_Math_0061(void *pos_out, void *world_out) {
    void *root_raw = gGameState.state_field_2960;
    CharCarrieHandNode *root = root_raw;
    CharCarriePlayerCtrl *ctrl = NULL;
    CharCarrieHandNode *hand;
    Vec3f *world_vec = world_out;

    memcpy(&ctrl, &gGameState.state_field_2968,
           sizeof(ctrl) < sizeof(gGameState.state_field_2968) ? sizeof(ctrl) : sizeof(gGameState.state_field_2968));

    if (ctrl->ctrl_flags & 0x4000U) {
        hand = root->first_child->first_child->first_child->next_sibling->first_child->first_child;
    } else {
        hand = root->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
    }

    CoreObj_Leaf_0080(&sCarrieHandOffset, &hand->world_pos, pos_out);
    *world_vec = hand->world_pos;
    return 0;
}

void * CharCarrie_Leaf_0062(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    s16 depth = obj->state_depth + 1;
    u8 handler_idx;

    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    handler_idx = obj->state_stack[(depth * 2) + 1];

    switch (handler_idx) {
    case CARRIE_SUB_FINISH:
        UiSprite_Leaf_0078(obj);
        break;
    case CARRIE_SUB_SPAWN_ORB:
        CharCarrie_Leaf_0063(obj);
        break;
    case CARRIE_SUB_CHECK_ORB:
        CharCarrie_Math_0064(obj);
        break;
    case CARRIE_SUB_CAPE_STEP:
        CharCarrie_Leaf_0065(obj);
        break;
    case CARRIE_SUB_RELEASE: {
        s32 arg_bits = 0;
        memcpy(&arg_bits, &obj, sizeof(arg_bits) < sizeof(obj) ? sizeof(arg_bits) : sizeof(obj));
        Archive_Leaf_0014(arg_bits);
        break;
    }
    }

    obj->state_depth -= 1;
    return NULL;
}

void CharCarrie_Leaf_0063(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieSpriteCtx *sprite_ctx = obj->sprite_ctx;
    void *gs_raw = &gGameState;
    const CharCarrieGameStateHead *gs_head = gs_raw;
    CharCarrieEffectInit effect_cfg = sCarrieEffectInitTemplate;
    s32 base_addr;
    void *base_ptr = NULL;

    effect_cfg.life_ticks = (s16)((gs_head->frame_time_num / gs_head->frame_time_den) * 2048.0f);
    sprite_ctx->anim_table = sCarrieOrbAnimFrames;
    sprite_ctx->geom_table = sCarrieOrbDisplayData;
    base_addr = gGameState.state_field_0718 + (s32)(CVL_SEG06_OFF_007B70 & 0xFFFFFFU);
    sprite_ctx->base_addr = base_addr;

    memcpy(&base_ptr, &base_addr, sizeof(base_addr));
    if (UiSprite_Step_0042(obj, sprite_ctx, base_ptr, 0x140, 0x20) == NULL) {
        obj->callback(obj);
        return;
    }

    UiSprite_Leaf_0051(sprite_ctx->sub_context, &effect_cfg);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void CharCarrie_Math_0064(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieHandNode *root = obj->player_fig;
    CharCarrieHandNode *target = root->first_child->first_child->next_sibling->next_sibling->next_sibling;
    void *sprite_ctx = obj->sprite_ctx;
    Vec3f mat_out;
    Vec3f scale_out;

    CoreObj_Math_0090(&target->world_pos, &mat_out, &scale_out);
    if ((scale_out.x != 0.0f) && (scale_out.y != 0.0f) && (scale_out.z != 0.0f)) {
        UiSprite_Step_0066(sprite_ctx, 2, target);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCarrie_Leaf_0065(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieFigNode *root = obj->player_fig;
    CharCarrieFigNode *target = root->first_child->first_child->next_sibling->next_sibling->next_sibling;
    s16 depth;
    u8 handler_idx;

    target->dlist_addr = UiSprite_Leaf_0081(obj->sprite_ctx, sCarrieGlowListA, sCarrieGlowListB, sCarrieGlowFlags);
    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    handler_idx = obj->state_stack[(depth * 2) + 1];
    if (handler_idx == 0) {
        CharCarrie_Step_0066(obj);
    }
    obj->state_depth -= 1;
}

void CharCarrie_Step_0066(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieSpriteCtx *sprite_ctx = obj->sprite_ctx;
    CharCarrieFigNode *root = obj->player_fig;
    CharCarrieFigNode *target = root->first_child->first_child->next_sibling->next_sibling->next_sibling;
    CvlMtx4f mtx_a;
    CvlMtx4f mtx_b;
    Vec3f vec_c;

    UiSprite_Step_0048(&mtx_a, &mtx_b, target);
    if ((sprite_ctx->state_flags & 0x8000U) && (sprite_ctx->state_flags & 0x1000U)) {
        UiSprite_Leaf_0083(sprite_ctx);
    } else {
        UiSprite_Leaf_0084(sprite_ctx, target, 2, &mtx_a, &mtx_b, &vec_c);
        UiSprite_Leaf_0085(sprite_ctx, 1.0f / 3.0f, &vec_c);
        CharCarrie_Leaf_0067(obj);
        UiSprite_Leaf_0088(sprite_ctx);
        CharCarrie_Leaf_0068(obj);
        UiSprite_Leaf_0086(sprite_ctx);
        UiSprite_Leaf_0043(sprite_ctx);
    }
    UiSprite_Leaf_0089(sprite_ctx, 2, &mtx_a);
}

s32 CharCarrie_Leaf_0067(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieSpriteCtx *sprite_ctx = obj->sprite_ctx;
    void *gs_raw = &gGameState;
    const CharCarrieGameStateHead *gs_head = gs_raw;
    s16 ticks = (s16)((gs_head->frame_time_num / gs_head->frame_time_den) * 1024.0f);

    UiSprite_Leaf_0052(sprite_ctx, 3.5f, 3.5f, 3.5f, ticks);
    UiSprite_Leaf_0087(sprite_ctx, sprite_ctx->sub_context);
    return 0;
}

s32 CharCarrie_Leaf_0068(void *node) {
    CharCarrieGammaCharCarrieObject *obj = node;
    CharCarrieSpriteCtx *sprite_ctx = obj->sprite_ctx;
    void *slot_raw = &gWorkMem_0400;
    const s16 *slot_ptr = slot_raw;
    s16 slot_idx = slot_ptr[0];
    CharCarrieBoneParam *bones = sprite_ctx->bone_entries[slot_idx + 1];
    CharCarrieFigNode *root = obj->player_fig;
    CharCarrieFigNode *cape_a;
    CharCarrieFigNode *cape_b;
    size_t i;
    f32 cos_val;
    f32 sin_val;
    f32 y_limit;

    for (i = 0; i < sizeof(sCarrieBoneRules) / sizeof(sCarrieBoneRules[0]); i++) {
        UiSprite_Leaf_0091(
            sCarrieBoneRules[i].mode,
            sCarrieBoneRules[i].axis,
            bones,
            sCarrieBoneRules[i].bone_idx,
            sCarrieBoneRules[i].value
        );
    }

    bones = sprite_ctx->bone_entries[slot_ptr[0] + 1];
    cape_a = root->first_child->first_child->next_sibling;
    cos_val = ((f32)coss((u16)cape_a->rot.x) / 32768.0f) * 220.0f;
    sin_val = ((f32)sins((u16)cape_a->rot.x) / 32768.0f) * 220.0f;
    if (cape_a->rot.x >= -0x445B) {
        sin_val += -100.0f;
        y_limit = 140.0f;
    } else {
        y_limit = 250.0f;
    }
    (void)sin_val;

    if ((cape_a->rot.x < 0) && (cos_val < (f32)bones[18].x_limit)) {
        bones[18].x_limit = (s16)cos_val;
        bones[18].y_limit = (s16)y_limit;
    }

    cape_b = cape_a->next_sibling;
    cos_val = ((f32)coss((u16)cape_b->rot.x) / 32768.0f) * 220.0f;
    sin_val = ((f32)sins((u16)cape_b->rot.x) / 32768.0f) * 220.0f;
    if (cape_b->rot.x >= -0x445B) {
        sin_val += -100.0f;
        y_limit = -140.0f;
    } else {
        y_limit = -250.0f;
    }
    (void)sin_val;

    if ((cape_b->rot.x < 0) && (cos_val < (f32)bones[0].x_limit)) {
        bones[0].x_limit = (s16)cos_val;
        bones[0].y_limit = (s16)y_limit;
    }

    return 0;
}

void CharCarrie_Step_0069(s16 mode) {
    Vec3f aura_scale = sCarrieBurstScale;
    Vec3f spawn_pos;
    Vec3f hand_world;
    void *sprite;
    CharCarrieFigNode *fig;

    switch (mode) {
    case CARRIE_CHARGE_START:
        CharCarrie_Math_0061(&spawn_pos, &hand_world);
        sprite = UiSprite_Step_0113(0, 0x52, &spawn_pos, 0x20000000);
        UiSprite_Math_0138(sprite, &aura_scale, 0x2000);
        fig = UiSprite_Step_0160(sprite);
        if (fig != NULL) {
            fig->charge_level = 1;
        }
        break;
    case CARRIE_CHARGE_MID:
        fig = UiSprite_Step_0160(UiSprite_Step_0113(0, 0x53, NULL, 0x20000000));
        if (fig != NULL) {
            fig->charge_level = 2;
        }
        break;
    case CARRIE_CHARGE_MAX:
        fig = UiSprite_Step_0160(UiSprite_Step_0113(0, 0x53, NULL, 0x20000000));
        if (fig != NULL) {
            fig->charge_level = 4;
        }
        break;
    }
}

void CharCarrie_Math_0070(void *sprite_obj) {
    CharCarrieEffectCtrl *ctrl = sprite_obj;
    CharCarrieFigNode *fig = ctrl->fig;
    Vec3f *target_pos = NULL;
    Vec3f unused_world;

    if (ctrl->state_counter == 1) {
        CharCarrieHitboxObj *hitbox;

        fig->model_id = 0xBF;
        fig->dlist_addr = CVL_SEG06_OFF_001180;
        UiSprite_Leaf_0125(fig, 0x20000200);
        hitbox = ObjectNode_CreateChild(gWorkMem_0458, 0x8C);
        ctrl->child_obj = hitbox;
        if (hitbox != NULL) {
            hitbox->state_depth = 0;
            CoreObj_Leaf_0039(hitbox->state_stack, &hitbox->state_depth);
            hitbox->radius = 10.0f;
            hitbox->height = 10.0f + 50.0f;
            target_pos = &hitbox->target_pos;
            if (0.100000001f != fig->scale.x) {
                hitbox->radius = 0.0f;
                hitbox->height = hitbox->height / 3.0f;
            }
            if (fig != NULL) {
                hitbox->owner_handle = fig->owner_id;
            } else {
                hitbox->owner_handle = -1;
            }
            ctrl->flags |= 0x10U;
        }
    }

    CharCarrie_Math_0061(&fig->pos, &unused_world);
    if (target_pos != NULL) {
        *target_pos = fig->pos;
    }
}

s32 CharCarrie_Math_0071(void *sprite_obj) {
    CharCarrieEffectCtrl *ctrl = sprite_obj;
    CharCarrieFigNode *fig = ctrl->fig;
    CharCarrieFigNode *child_fig = NULL;
    Vec3f scale_vec = { 0.0f, 0.0f, 0.0f };
    Vec3f aim_pos;

    if (fig->model_id != 0xBF) {
        void *static_raw = &gStaticData_0331;
        const u16 *static_u16 = static_raw;
        u16 burst_dur = (u16)((static_u16[0] * 3U) & 0xFFFFU);
        void *flash_sprite;
        CharCarrieEffectCtrl *burst_ctrl;

        switch (fig->charge_level) {
        case CARRIE_CHARGE_POWER_MID:
            scale_vec.x = 1.0f;
            scale_vec.y = 1.0f;
            scale_vec.z = 1.0f;
            break;
        case CARRIE_CHARGE_POWER_MAX:
            scale_vec.x = 2.0f;
            scale_vec.y = 2.0f;
            scale_vec.z = 2.0f;
            break;
        }

        fig->model_id = 0xBF;
        fig->dlist_addr = CVL_SEG06_OFF_001210;
        UiSprite_Leaf_0125(fig, 0x20000200);
        CharCarrie_Math_0061(&fig->pos, &aim_pos);
        UiSprite_Math_0138(ctrl, &scale_vec, 0x2000);

        flash_sprite = UiSprite_Step_0114(0, 0, 0x52, &fig->pos, NULL, 0x20000000);
        UiSprite_Step_0148(flash_sprite, burst_dur);

        burst_ctrl = UiSprite_Step_0114(0, 0, 0, &fig->pos, NULL, 0x20000000);
        if (burst_ctrl != NULL) {
            Vec3f child_scale = sCarrieChildScale;
            CharCarrieStepFn burst_fn = CharCarrie_Math_0072;
            void *burst_fn_ptr = NULL;

            (void)child_scale;
            child_fig = burst_ctrl->fig;
            UiSprite_Step_0144(burst_ctrl, fig->draw_list_id, 0x800);
            UiSprite_Step_0144(burst_ctrl, fig->owner_id, 0x400);
            memcpy(&burst_fn_ptr, &burst_fn,
                   sizeof(burst_fn_ptr) < sizeof(burst_fn) ? sizeof(burst_fn_ptr) : sizeof(burst_fn));
            UiSprite_Step_0152(burst_ctrl, burst_fn_ptr);
            child_fig->charge_level = fig->charge_level;
        }
    }

    CharCarrie_Math_0061(&aim_pos, &scale_vec);
    Archive_Math_0094(&scale_vec, &scale_vec, 1.0f);
    CoreMath_Math_0003(fig, 0, scale_vec.x, scale_vec.y, scale_vec.z);
    if (child_fig != NULL) {
        child_fig->target_dir = scale_vec;
    }
    return 0;
}

void CharCarrie_Math_0072(void *sprite_obj) {
    CharCarrieEffectCtrl *ctrl = sprite_obj;
    CharCarrieFigNode *fig = ctrl->fig;
    f64 inv_scale = 0.0001;
    s16 charge_level = fig->charge_level;
    s16 angle = (s16)((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * inv_scale * 32768.0);
    s32 group_count = 0;
    f32 particle_scale = 0.0f;
    f32 life_base = 0.0f;
    s32 group;

    switch (charge_level) {
    case CARRIE_CHARGE_POWER_MID:
        group_count = 1;
        particle_scale = 0.266666681f;
        life_base = 4.0f;
        break;
    case CARRIE_CHARGE_POWER_MAX:
        group_count = 2;
        particle_scale = 0.400000006f;
        life_base = 8.0f;
        break;
    }

    if (group_count != 0) {
        f32 life_rand_range = 0.200000003f;
        f32 life_min_factor = 0.300000012f;

        for (group = 0; group < group_count; group++) {
            Vec3f axis_vec;
            CvlMtx4f mtx_group;
            s32 idx;

            Archive_Leaf_0097(&axis_vec, &fig->target_dir);
            if (group == 0) {
                axis_vec.y += 0.0500000007f;
            } else if (group == 1) {
                axis_vec.y += 0.25f;
            }
            Archive_Leaf_0096(&axis_vec, &axis_vec, &fig->target_dir);
            __osSdkHelper_034(&mtx_group, (f32)angle, axis_vec.x, axis_vec.y, axis_vec.z);

            for (idx = 0; idx < 3; idx++) {
                CvlMtx4f mtx_spin;
                CharCarrieParticleNode *particle;

                __osSdkHelper_034(&mtx_spin, (f32)angle, fig->target_dir.x, fig->target_dir.y, fig->target_dir.z);
                angle = (s16)(angle + 0x5555);
                particle = CoreObj_Math_0131(0x10, fig);
                fig->particles[group][idx] = particle;

                if (particle != NULL) {
                    void *tex_ptr = gStaticData_0296;
                    u32 tex_addr = 0;
                    Vec3f offset_vel;

                    particle->model_id = 0xB2;
                    memcpy(&tex_addr, &tex_ptr,
                           sizeof(tex_addr) < sizeof(tex_ptr) ? sizeof(tex_addr) : sizeof(tex_ptr));
                    particle->tex_data = tex_addr & 0xFFFFFFU;
                    particle->node_flags |= 0x200;
                    particle->attr_flags |= 0x1C60U;

                    Archive_Leaf_0097(&particle->pos, &fig->pos);
                    Archive_Leaf_0097(&particle->vel, &fig->target_dir);
                    CoreMath_Leaf_0099(&mtx_group, &mtx_spin, &mtx_spin);
                    Archive_Leaf_0110(&offset_vel, &axis_vec, &mtx_spin);
                    Archive_Leaf_0095(&particle->vel, &fig->target_dir, &offset_vel);

                    if (group == 0) {
                        f64 half_speed = (f64)(life_base * 0.5f);
                        u32 rand_life;
                        u32 rand_speed;

                        particle->color_a.r = 0x80;
                        particle->color_a.g = (u8)(0x80 + (idx * 0x30));
                        particle->color_a.b = 0x00;
                        particle->color_a.a = 0xFF;
                        particle->dlist_addr = CVL_SEG06_OFF_03E2A0;
                        particle->color_b.r = 0x80;
                        particle->color_b.g = 0x00;
                        particle->color_b.b = 0x00;
                        particle->color_b.a = 0xFF;

                        particle->scale.x *= particle_scale;
                        particle->scale.y = particle->scale.x;
                        particle->scale.z = particle->scale.x;

                        rand_life = (u32)CoreObj_Leaf_0102(0x2710);
                        particle->lifetime = (s16)(
                            ((f64)rand_life * inv_scale * (f64)(kFloatConst_0276 * life_rand_range)) +
                            (f64)(kFloatConst_0276 * life_min_factor)
                        );
                        rand_speed = (u32)CoreObj_Leaf_0102(0x2710);
                        Archive_Math_0094(
                            &particle->vel,
                            &particle->vel,
                            (f32)(((f64)rand_speed * inv_scale * half_speed) + half_speed)
                        );
                    } else if (group == 1) {
                        u32 rand_life;
                        u32 rand_speed;
                        f64 base_dur;

                        particle->dlist_addr = CVL_SEG06_OFF_03D4F8 | 0x40000000U;
                        particle->scale.x *= 0.5f;
                        particle->scale.y = particle->scale.x;
                        particle->scale.z = particle->scale.x;
                        particle->color_a.r = 0x99;
                        particle->color_a.g = 0x99;
                        particle->color_a.b = 0x99;
                        particle->color_a.a = 0xFF;
                        particle->color_b.r = 0x66;
                        particle->color_b.g = 0x66;
                        particle->color_b.b = 0x66;
                        particle->color_b.a = 0xFF;

                        rand_life = (u32)CoreObj_Leaf_0102(0x2710);
                        base_dur = (f64)(kFloatConst_0276 * life_min_factor);
                        particle->lifetime = (s16)(((f64)rand_life * inv_scale * base_dur) + base_dur);
                        rand_speed = (u32)CoreObj_Leaf_0102(0x2710);
                        Archive_Math_0094(
                            &particle->vel,
                            &particle->vel,
                            (f32)(((f64)rand_speed * inv_scale * 2.5) + 2.5)
                        );
                    }
                }
            }
        }
    }

    CharCarrie_Math_0073(ctrl);
    ctrl->step_fn = CharCarrie_Math_0073;
}

void CharCarrie_Math_0073(void *sprite_obj) {
    CharCarrieEffectCtrl *ctrl = sprite_obj;
    CharCarrieFigNode *fig = ctrl->fig;
    s32 all_finished = 1;
    s32 group;

    for (group = 0; group < 2; group++) {
        s32 idx;

        for (idx = 0; idx < 3; idx++) {
            CharCarrieParticleNode *particle = fig->particles[group][idx];

            if (particle != NULL) {
                all_finished = 0;
                Archive_Math_0094(&particle->vel, &particle->vel, Archive_Math_0093(&particle->vel) * 0.600000024f);
                particle->pos.x += particle->vel.x;
                particle->pos.y += particle->vel.y;
                particle->pos.z += particle->vel.z;
                particle->scale.x *= 1.04999995f;
                particle->scale.y = particle->scale.x;
                particle->scale.z = particle->scale.x;

                if (group == 0) {
                    f32 alpha_f = (1.0f - ((f32)(ctrl->state_counter - 1) / (f32)particle->lifetime)) * 255.0f;
                    s32 alpha_i = (s32)alpha_f;

                    if (alpha_i < 0) {
                        alpha_i = -1;
                    }
                    particle->color_b.a = (u8)alpha_i;
                } else if (group == 1) {
                    if (particle->delay_timer >= 6) {
                        u16 fade_step = particle->fade_timer;
                        f32 alpha_f = (1.0f - ((f32)fade_step / (f32)particle->lifetime)) * 255.0f;
                        s32 alpha_i = (s32)alpha_f;

                        if (alpha_i < 0) {
                            alpha_i = -1;
                        }
                        particle->color_b.a = (u8)alpha_i;
                        particle->fade_timer = fade_step + 1;
                    } else {
                        particle->delay_timer += 1;
                    }
                }

                if (particle->color_b.a == 0) {
                    CoreObj_Step_0117(particle, 0);
                    fig->particles[group][idx] = NULL;
                }
            }
        }
    }

    if (all_finished != 0) {
        UiSprite_Step_0154(ctrl);
    }
}

void * CharCarrie_Leaf_0074(s32 owner_param, void *pos_ptr) {
    void *sprite = UiSprite_Step_0113(1, 1, pos_ptr, 0x20000000);
    CharCarrieStepFn update_fn = CharCarrie_Leaf_0075;
    void *update_fn_ptr = NULL;

    if (sprite == NULL) {
        return NULL;
    }

    memcpy(&update_fn_ptr, &update_fn,
           sizeof(update_fn_ptr) < sizeof(update_fn) ? sizeof(update_fn_ptr) : sizeof(update_fn));
    UiSprite_Step_0152(sprite, update_fn_ptr);
    UiSprite_Step_0151(sprite, 2, 0x40);
    UiSprite_Step_0156(sprite, owner_param);
    return sprite;
}

void CharCarrie_Leaf_0075(void *node) {
    CharCarrieEffectCtrl *ctrl = node;

    if (ctrl->fig == NULL) {
        UiSprite_Step_0154(ctrl);
        return;
    }

    switch (ctrl->sub_mode) {
    case CARRIE_EFFECT_MODE_PRIMARY:
        CharCarrie_Math_0076(ctrl);
        break;
    case CARRIE_EFFECT_MODE_SECONDARY:
        CharCarrie_Math_0077(ctrl);
        break;
    }
}
