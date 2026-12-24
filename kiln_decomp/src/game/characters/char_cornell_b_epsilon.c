/* Cornell beast-form model appearance, cloak/ribbon trails, and aura VFX helpers. */

#include "game_api.h"
#include "characters/char_cornell_b_epsilon.h"

static const u32 sRibbonTableA1[16] = {
    0x00180000U, 0x3F800000U, 0x05040000U, 0x3F800000U,
    0x0A0B0000U, 0x3F800000U, 0x0C090000U, 0x3F800000U,
    0x1A070000U, 0x3F800000U, 0x06080000U, 0x3F800000U,
    0x02010000U, 0x3F800000U, 0xFFFF0000U, 0x437F0000U,
};

static const CornellRibbonJointTableA sRibbonTableA2 = {
    { 0x18190412U, 0x0B14090EU, 0x070D0810U, 0x0115FFFFU },
    { 1U, 4U, 7U, 8U, 9U, 11U, 24U, 0x8000U },
};

static u32 sDisplayListA1[30] = {
    0xE7000000U, 0x00000000U, 0xFD500000U, 0x06000800U, 0xF5500000U, 0x07098260U,
    0xE6000000U, 0x00000000U, 0xF3000000U, 0x073FF200U, 0xE7000000U, 0x00000000U,
    0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU, 0xFD100000U, 0x06003C60U,
    0xE8000000U, 0x00000000U, 0xF5000100U, 0x07000000U, 0xE6000000U, 0x00000000U,
    0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U, 0xDF000000U, 0x00000000U,
};

static u32 sDisplayListA2[30] = {
    0x06040200U, 0x000A0806U, 0x06100E0CU, 0x00161412U, 0x061C1A18U, 0x0020021EU,
    0x06262422U, 0x00282224U, 0x06281C22U, 0x00201E1AU, 0x06100C2AU, 0x000A1408U,
    0x062C062AU, 0x002C2A0CU, 0x06122E0EU, 0x00160814U, 0x06041E02U, 0x00260024U,
    0x06300002U, 0x00302400U, 0x06322A06U, 0x00320608U, 0x06340C0EU, 0x00361A1EU,
    0x0618221CU, 0x002E1214U, 0x06340E2EU, 0x0036181AU, 0xDF000000U, 0x00000000U,
};

static CornellRibbonCfg sRibbonCfgA = {
    0x00010000U,
    { 0.0f, 0.0f, 0.0f },
    { 4.0f, 4.0f, 4.0f },
    0,
    0,
    0x00008000U,
    sRibbonTableA2.joints,
};

static s8 sEffectGateA = 1;

static const u32 sRibbonTableB1[14] = {
    0x06030000U, 0x3F800000U, 0x06000000U, 0x3F800000U,
    0x03020000U, 0x3FC00000U, 0x00010000U, 0x3FC00000U,
    0x03000000U, 0x3727C5ACU, 0x02010000U, 0x3727C5ACU,
    0xFFFF0000U, 0x437F0000U,
};

static const CornellRibbonJointTableB sRibbonTableB2 = {
    { 0x06090304U, 0x00050207U, 0x0108FFFFU },
    { 3U, 0U, 2U, 1U, 0x8000U, 0U },
};

static u32 sDisplayListB1[32] = {
    0xE7000000U, 0x00000000U, 0xE200001CU, 0xC8113078U, 0xFD500000U, 0x06001C00U,
    0xF5500000U, 0x07098260U, 0xE6000000U, 0x00000000U, 0xF3000000U, 0x073FF200U,
    0xE7000000U, 0x00000000U, 0xF5400800U, 0x00098260U, 0xF2000000U, 0x000FC0FCU,
    0xFD100000U, 0x06003D00U, 0xE8000000U, 0x00000000U, 0xF5000100U, 0x07000000U,
    0xE6000000U, 0x00000000U, 0xF0000000U, 0x073FC000U, 0xE7000000U, 0x00000000U,
    0xDF000000U, 0x00000000U,
};

static u32 sDisplayListB2[8] = {
    0x06040200U, 0x00060400U, 0x060C0A08U, 0x000E080AU,
    0x06100E0AU, 0x00120600U, 0xDF000000U, 0x00000000U,
};

static CornellRibbonCfg sRibbonCfgB = {
    0x00010000U,
    { 20.0f, -10.0f, -170.0f },
    { 3.0f, 3.0f, 6.0f },
    0,
    0,
    0x00008000U,
    sRibbonTableB2.joints,
};

static s8 sEffectGateB = 1;

static const u32 sRibbonTableC1[14] = {
    0x06030000U, 0x3F800000U, 0x06020000U, 0x3F800000U,
    0x03000000U, 0x3F800000U, 0x02010000U, 0x3F800000U,
    0x03020000U, 0x3727C5ACU, 0x00010000U, 0x3727C5ACU,
    0xFFFF0000U, 0x437F0000U,
};

static const CornellRibbonJointTableB sRibbonTableC2 = {
    { 0x06090305U, 0x02040007U, 0x0108FFFFU },
    { 3U, 0U, 2U, 1U, 0x8000U, 0U },
};

static CornellRibbonCfg sRibbonCfgC = {
    0x00010000U,
    { 20.0f, -10.0f, 170.0f },
    { 3.0f, 3.0f, 6.0f },
    0,
    0,
    0x00008000U,
    sRibbonTableC2.joints,
};

static s8 sEffectGateC = 1;

static CharCornellBCornellModelNode *GetChildChainNode(CharCornellBCornellModelNode *root, s32 hops) {
    CharCornellBCornellModelNode *node = root->first_child;
    s32 i;

    for (i = 0; i < hops && node != NULL; i++) {
        node = node->next_sibling;
    }
    return node;
}

static f32 ReadGameStateFrameNumerator(void) {
    f32 value = 0.0f;
    memcpy(&value, &gGameState.state_field_0004, sizeof(value));
    return value;
}

static f32 ReadGameStateFrameDenominator(void) {
    f32 value = 0.0f;
    memcpy(&value, &gGameState.state_field_0008, sizeof(value));
    return value;
}

static void *U32ToPtrBits(u32 addr) {
    void *ptr = NULL;
    memcpy(&ptr, &addr, sizeof(addr) < sizeof(ptr) ? sizeof(addr) : sizeof(ptr));
    return ptr;
}

static s32 PtrToS32Bits(const void *ptr) {
    s32 bits = 0;
    memcpy(&bits, &ptr, sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr));
    return bits;
}

static s32 FloatToS32Bits(f32 value) {
    s32 bits = 0;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

static void StepEffectGate(s8 *gate_state) {
    if (gGameState.state_field_2878 == 0) {
        *gate_state = 0;
    } else if (gGameState.state_field_2878 == 1) {
        s16 trigger_val = 0;
        memcpy(&trigger_val, gGameState.state_field_2960, sizeof(trigger_val));
        if (*gate_state == 0) {
            if (trigger_val < 0) {
                *gate_state = 1;
            }
        } else if (*gate_state == 1) {
            if (trigger_val >= 0) {
                *gate_state = 2;
            }
        }
    }
}

static void RunTrailStateDispatch(
    CharCornellBCornellActorNodeV2 *actor,
    s8 *gate_state,
    CornellActorCallback fn_setup,
    CornellActorCallback fn_wait,
    CornellActorCallback fn_active
) {
    StepEffectGate(gate_state);
    if (*gate_state == 2) {
        s16 depth = (s16)(actor->state_depth + 1);
        u8 sub_state;

        actor->state_depth = depth;
        actor->state_stack[depth * 2] += 1U;
        sub_state = actor->state_stack[(depth * 2) + 1];
        switch (sub_state) {
        case CORNELL_TRAIL_STATE_INIT:
            UiSprite_Leaf_0078(actor);
            break;
        case CORNELL_TRAIL_STATE_SETUP:
            fn_setup(actor);
            break;
        case CORNELL_TRAIL_STATE_WAIT_SCALE:
            fn_wait(actor);
            break;
        case CORNELL_TRAIL_STATE_ACTIVE:
            fn_active(actor);
            break;
        case CORNELL_TRAIL_STATE_CLEANUP:
            Archive_Leaf_0014(PtrToS32Bits(actor));
            break;
        default:
            break;
        }
        actor->state_depth -= 1;
    }
}

static void SetupRibbonEffect(CharCornellBCornellActorNodeV2 *actor, const void *table_a, const void *table_b, u32 gfx_addr, s32 width, s32 height, CornellRibbonCfg *cfg) {
    CornellRibbonCtx *ctx = actor->ribbon_ctx;
    void *gfx_ptr = U32ToPtrBits(gfx_addr);
    f32 ratio;

    ctx->table_a = table_a;
    ctx->table_b = table_b;
    ctx->gfx_ptr = gfx_ptr;
    if (UiSprite_Step_0042(actor, ctx, gfx_ptr, width, height) == NULL) {
        actor->callback(actor);
        return;
    }
    ratio = ReadGameStateFrameNumerator() / ReadGameStateFrameDenominator();
    cfg->frame_step = (s16)(s32)(ratio * 2048.0f);
    UiSprite_Leaf_0051(ctx->draw_state, cfg);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

static void UpdateRibbonNode(CharCornellBCornellActorNodeV2 *actor, s32 child_hops, s32 sprite_id) {
    CornellRibbonCtx *ctx = actor->ribbon_ctx;
    CharCornellBCornellModelNode *node = GetChildChainNode(actor->figure->root, child_hops);
    Vec3f base_vec;
    Vec3f scale_vec;

    CoreObj_Math_0090(&node->track_78, &base_vec, &scale_vec);
    if (scale_vec.x != 0.0f && scale_vec.y != 0.0f && scale_vec.z != 0.0f) {
        UiSprite_Step_0066(ctx, sprite_id, node);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

static f32 ComputeClampedRibbonY(s16 angle, f32 *out_x_offset) {
    f32 sin_norm = (f32)sins((u16)angle) / 32768.0f;

    if (angle >= -0x32C7) {
        return (sin_norm * 280.0f) - 40.0f;
    }
    *out_x_offset = -10.0f;
    return (sin_norm * 340.0f) - 30.0f;
}

s32 CharCornellB_Leaf_0080(void *actor_ptr, s16 value) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellFlagTarget *target = actor->flag_target;

    if (target != NULL) {
        target->value = value;
    }
    return 0;
}

s16 CharCornellB_Leaf_0081(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellFlagTarget *target = actor->flag_target;

    if (target != NULL) {
        return target->value;
    }
    return 0;
}

s32 CharCornellB_Step_0082(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellModelRootHolder *figure = actor->figure;
    CornellStateData *state = actor->state;
    CharCornellBCornellModelNode *root = figure->root;
    CharCornellBCornellModelNode *node;
    CharCornellBCornellModelNode *node_a;
    CharCornellBCornellModelNode *node_b;
    u32 dl_offset;
    u32 count;
    void *static_raw = &gStaticData_0296;
    u32 static_offset = (u32)PtrToS32Bits(static_raw) & 0x00FFFFFFU;

    root->render_flags |= 0x60U;
    if (state->form_id != gGameState.state_field_2B62) {
        CharCornellB_Leaf_0084(actor, 0xC00, -0x1901, 0x55FF61FF);
        CharCornellB_Leaf_0085(actor, 0xC00, -0x1901, 0x55FF61FF);

        switch (gGameState.state_field_2B62) {
        default:
        case CORNELL_FORM_MODE_0:
            root->dl_offset = CVL_SEG06_OFF_0031E0;
            root->render_mode = 0xBE;
            node_a = GetChildChainNode(root, 6);
            node_a->palette_offset = 0U;
            node_a->dl_offset = 0U;
            node_a->render_mode = 0xB2;
            node_a->color_secondary.rgba.a = 0;

            node_b = GetChildChainNode(root, 7);
            node_b->palette_offset = 0U;
            node_b->dl_offset = 0U;
            node_b->render_mode = 0xB2;
            node_b->color_secondary.rgba.a = 0;

            dl_offset = CVL_SEG06_OFF_0031E0;
            count = 1U;
            for (node = root->first_child; node != NULL && count < 7U; node = node->next_sibling) {
                count += 1U;
                node->dl_offset = dl_offset;
                node->render_mode = 0xBE;
            }
            CharCornellB_Leaf_0084(actor, 0xC00, (s32)0xFFF2FFFFU, 0x1923E1FF);
            CharCornellB_Leaf_0085(actor, 0xC00, (s32)0xFFF2FFFFU, 0x1923E100);
            break;

        case CORNELL_FORM_MODE_1:
            root->dl_offset = CVL_SEG06_OFF_003150;
            root->render_mode = 0xBE;
            node_a = GetChildChainNode(root, 6);
            CharCornellB_Leaf_0083(actor, node_a);
            node_a->sway_dir = 0x1000;
            node_a->dl_offset = CVL_SEG06_OFF_03D708;
            node_a->palette_offset = static_offset;
            node_a->render_mode = 0xB2;
            node_a->color_secondary.rgba.a = 0;

            node_b = GetChildChainNode(root, 7);
            node_b->palette_offset = 0U;
            node_b->dl_offset = 0U;
            node_b->render_mode = 0xB2;
            node_b->color_secondary.rgba.a = 0;

            count = 1U;
            for (node = root->first_child; node != NULL && count < 7U; node = node->next_sibling) {
                count += 1U;
                node->dl_offset = CVL_SEG06_OFF_003150;
                node->render_mode = 0xBE;
            }
            CharCornellB_Leaf_0084(actor, 0xC00, (s32)0xE3FFE3FFU, (s32)0xAA00DEFFU);
            CharCornellB_Leaf_0085(actor, 0xC00, (s32)0xE3FFE3FFU, (s32)0xAA00DE00U);
            break;

        case CORNELL_FORM_MODE_2:
            root->dl_offset = CVL_SEG06_OFF_003150;
            root->render_mode = 0xBE;
            node_a = GetChildChainNode(root, 6);
            node_b = GetChildChainNode(root, 7);
            node_a->sway_dir = 0x1000;
            node_b->sway_dir = -0x1000;

            node = node_a;
            if (gGameState.state_field_2B62 != 0 && node != NULL) {
                count = 0U;
                while (node != NULL && count < (u32)(s32)gGameState.state_field_2B62) {
                    CharCornellB_Leaf_0083(actor, node);
                    node->dl_offset = CVL_SEG06_OFF_0030C0;
                    node->render_mode = 0xBE;
                    node->color_secondary.rgba.a = 0;
                    node->palette_offset = static_offset;
                    count += 1U;
                    node = node->next_sibling;
                }
            }

            count = 1U;
            for (node = root->first_child; node != NULL && count < 7U; node = node->next_sibling) {
                count += 1U;
                node->dl_offset = CVL_SEG06_OFF_003150;
                node->render_mode = 0xBE;
            }
            CharCornellB_Leaf_0084(actor, 0xC00, -0x1901, 0x55FF61FF);
            CharCornellB_Leaf_0085(actor, 0xC00, -0x1901, 0x55FF6100);
            break;
        }
        state->form_id = gGameState.state_field_2B62;
    }
    return 0;
}

void CharCornellB_Leaf_0083(void *actor_ptr, void *node_ptr) {
    CharCornellBCornellModelNode *node = node_ptr;
    s16 sway_dir = node->sway_dir;
    s32 rand_a = CoreObj_Leaf_0102(0x4E20);
    s32 timer_val;
    s32 rand_b;
    f32 phase;
    s32 angle;

    (void)actor_ptr;
    timer_val = (s32)((((f64)(f32)(rand_a - 0x2710) * 0.0001) * 30.0) + 150.0);
    node->sway_timer = (s16)timer_val;
    node->sway_period = (s16)timer_val;

    rand_b = CoreObj_Leaf_0102(0x4E20);
    node->sway_speed = (s16)(s32)((((f64)(f32)(rand_b - 0x2710) * 0.0001) * 256.0) + 12032.0);

    phase = 65536.0f * ((f32)node->sway_timer / (f32)node->sway_period);
    if (phase < 0.0f) {
        angle = -1;
    } else if (phase >= 2147483648.0f) {
        angle = (s32)((u32)(phase - 2147483648.0f) | 0x80000000U);
    } else {
        angle = (s32)phase;
    }
    (void)sins((u16)((u32)angle & 0xFFFFU));
    node->rand_angle = (s16)CoreObj_Leaf_0102(0);
    if (sway_dir > 0) {
        node->sway_scale = 0x1000;
    } else {
        node->sway_scale = 0x1000;
    }
}

s32 CharCornellB_Leaf_0084(void *actor_ptr, s32 mask_in, s32 color_a, s32 color_b) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    u32 mask = (u32)mask_in & 0xFFFFU;

    if (actor != NULL) {
        CornellModelRootHolder *figure = actor->figure;
        if (figure != NULL) {
            CharCornellBCornellModelNode *node = figure->root;
            s32 count = 0;

            while (node != NULL) {
                if (mask & 0x800U) {
                    node->color_primary = color_a;
                }
                count = (count + 1) & 0xFF;
                if (mask & 0x400U) {
                    node->color_secondary.word = color_b;
                }
                if (node->first_child != NULL) {
                    node = node->first_child;
                } else {
                    node = node->next_sibling;
                    if (node == NULL) {
                        break;
                    }
                }
                if (count >= 7) {
                    break;
                }
            }
        }
    }
    return 0;
}

s32 CharCornellB_Leaf_0085(void *actor_ptr, s32 mask_in, s32 color_a, s32 color_b) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    u32 mask = (u32)mask_in & 0xFFFFU;

    if (actor != NULL) {
        CornellModelRootHolder *figure = actor->figure;
        if (figure != NULL) {
            CharCornellBCornellModelNode *node = GetChildChainNode(figure->root, 6);
            s32 count = 0;

            while (node != NULL) {
                if (mask & 0x800U) {
                    node->color_primary = color_a;
                }
                count = (count + 1) & 0xFF;
                if (mask & 0x400U) {
                    node->color_secondary.word = color_b;
                }
                if (count >= 2) {
                    break;
                }
                node = node->next_sibling;
            }
        }
    }
    return 0;
}

void CharCornellB_Math_0086(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellStateData *state = actor->state;
    CornellExtraData *extra = actor->extra_data;
    CornellModelRootHolder *figure = actor->figure;
    CharCornellBCornellModelNode *root = figure->root;
    CharCornellBCornellModelNode *node;
    s32 i;
    s32 j;

    state->scale_14 = 0.00100000005f;
    root->scale.z = 0.00100000005f;
    root->scale.y = 0.00100000005f;
    root->scale.x = 0.00100000005f;
    root->kind_flags |= 0x8000U;
    state->form_id = 0x7FFF;

    CharCornellB_Step_0082(actor);

    root->pos_50.y = 0.0f;
    root->pos_50.z = 0.0f;
    root->pos_50.x = 1.0f;

    i = 1;
    node = root->first_child;
    do {
        i = (i + 1) & 0xFF;
        node->kind_flags |= 0x8000U;
        node->scale.z = 0.00100000005f;
        node->scale.y = 0.00100000005f;
        node->scale.x = 0.00100000005f;
        node = node->next_sibling;
    } while (i < 7);

    i = 0;
    node = GetChildChainNode(root, 6);
    do {
        i = (i + 1) & 0xFF;
        node->kind_flags |= 0x8000U;
        node->scale.z = 0.0799999982f;
        node->scale.y = 0.0799999982f;
        node->scale.x = 0.0799999982f;
        node->color_secondary.rgba.a = 0;
        node = node->next_sibling;
    } while (i < 2);

    state->value_22 = 0;
    state->value_2E = 0;
    state->value_1E = 0;
    state->vec_30.z = 0.0f;
    state->vec_30.y = 0.0f;
    state->vec_30.x = 0.0f;
    state->value_44 = 0U;
    state->value_24 = state->value_22;
    state->value_28 = 0.0f;
    state->value_2C = state->value_2E;

    for (i = 0; i < 5; i++) {
        for (j = 0; j < 3; j++) {
            state->slots_48[i][j] = 0.0f;
        }
    }

    state->value_8C = 0;
    state->value_86 = 0;
    state->value_84 = 0;
    state->value_8A = state->value_8C;
    actor->active_flags &= ~0xE0U;
    state->value_88 = 0;
    state->value_3C = 0;
    state->value_3E = 0;
    state->value_1C = 0;
    state->value_18 = 0;
    CharCornellB_Leaf_0079(actor);

    extra->value_48 = 0xFF;
    extra->value_40 = 0.0f;
    extra->value_44 = 0.0f;

    if (Archive_Step_0220(state->archive_handle) != 0) {
        Archive_Step_0211(state->archive_handle);
        state->archive_handle = 0;
    }

    state->value_47 = 0U;
    actor->active_flags = 0U;
    CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
}

void CharCornellB_Leaf_0087(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellStateData *state = actor->state;
    CornellExtraData *extra = actor->extra_data;

    if (Archive_Step_0220(state->archive_handle) != 0) {
        Archive_Step_0211(state->archive_handle);
        state->archive_handle = 0;
    }
    if (extra != NULL) {
        extra->destroy(extra);
    }
    Flags_SetHighBit16(actor->flag_target);
    actor->flag_target = NULL;
    CoreObj_Step_0075(actor);
}

void CharCornellB_Leaf_0088(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    actor->callback(actor);
}

void *CharCornellB_Leaf_0089(void *actor_ptr) {
    RunTrailStateDispatch(
        actor_ptr,
        &sEffectGateA,
        CharCornellB_Leaf_0090,
        CharCornellB_Math_0091,
        CharCornellB_Leaf_0092
    );
    return NULL;
}

void CharCornellB_Leaf_0090(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    u32 gfx_addr = (u32)gGameState.state_field_0700 + (CVL_SEG06_OFF_005840 & 0x00FFFFFFU);

    SetupRibbonEffect(actor, sRibbonTableA1, &sRibbonTableA2, gfx_addr, 0x1C0, 0x20, &sRibbonCfgA);
}

void CharCornellB_Math_0091(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;

    UpdateRibbonNode(actor, 3, 0xC);
}

void CharCornellB_Leaf_0092(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CharCornellBCornellModelNode *node = GetChildChainNode(actor->figure->root, 3);
    s16 depth;
    u8 sub_state;

    node->dl_offset = UiSprite_Step_0057(actor->ribbon_ctx, 0x1C, sDisplayListA1, sDisplayListA2);
    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_stack[depth * 2] += 1U;
    sub_state = actor->state_stack[(depth * 2) + 1];
    if (sub_state == 0U) {
        CharCornellB_Math_0093(actor);
    }
    actor->state_depth -= 1;
}

void CharCornellB_Math_0093(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellModelRootHolder *figure = actor->figure;
    CornellRibbonCtx *ctx = actor->ribbon_ctx;
    CharCornellBCornellModelNode *node = GetChildChainNode(figure->root, 3);
    f32 ratio = ReadGameStateFrameNumerator() / ReadGameStateFrameDenominator();
    u8 buf_f8[0x10];
    Vec3f vec_ec;
    u8 buf_88[0x64];
    u8 buf_48[0x40];

    UiSprite_Leaf_0052(
        ctx,
        FloatToS32Bits(4.0f),
        FloatToS32Bits(4.0f),
        FloatToS32Bits(4.0f),
        (s32)(ratio * 1024.0f)
    );
    UiSprite_Math_0050(ctx, node, 0xC, buf_88, buf_48, buf_f8);
    if ((ctx->flags_48 & 0x8000U) && (ctx->flags_48 & 0x1000U)) {
        UiSprite_Step_0039(ctx);
    } else {
        CharCornellB_Step_0094(actor, ctx, 0.2f, buf_f8, figure);
    }
    UiSprite_Step_0065(ctx, 0xC, &vec_ec, buf_88);
}

s32 CharCornellB_Step_0094(void *actor_ptr, void *ctx_ptr, f32 scale, void *out_buf, void *figure_ptr) {
    CornellRibbonCtx *ctx = ctx_ptr;

    UiSprite_Math_0063(ctx, ctx->draw_state, scale, out_buf);
    CharCornellB_Leaf_0095(actor_ptr);
    CharCornellB_Leaf_0096(figure_ptr, ctx);
    UiSprite_Step_0064(ctx);
    return 0;
}

void CharCornellB_Leaf_0095(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    void *item = actor->ribbon_ctx->joint_list->handles[gWorkMem_0400];

    UiSprite_Leaf_0091(0, 1, item, 7, 60.0f);
    UiSprite_Leaf_0091(0, 1, item, 9, 60.0f);
    UiSprite_Leaf_0091(1, 2, item, 7, -40.0f);
    UiSprite_Leaf_0091(1, 2, item, 8, -140.0f);
    UiSprite_Leaf_0091(0, 2, item, 9, 40.0f);
    UiSprite_Leaf_0091(0, 2, item, 0xB, 160.0f);
}

void CharCornellB_Leaf_0096(void *figure_ptr, void *ctx_ptr) {
    static const s32 kClampJoints[7] = { 0x18, 4, 0xB, 9, 7, 8, 1 };
    CornellModelRootHolder *figure = figure_ptr;
    CornellRibbonCtx *ctx = ctx_ptr;
    void *item = ctx->joint_list->handles[gWorkMem_0400];
    Vec3f joint_pos;
    f32 x_offset = 0.0f;
    f32 y_limit_a;
    f32 y_limit_b;
    s32 i;

    y_limit_a = ComputeClampedRibbonY(GetChildChainNode(figure->root, 1)->joint_angle, &x_offset);
    UiSprite_Leaf_0058(item, 4, &joint_pos);
    if (y_limit_a < joint_pos.y) {
        joint_pos.y = y_limit_a;
        joint_pos.x += x_offset;
        joint_pos.z = 200.0f;
        UiSprite_Leaf_0060(item, 4, &joint_pos);
    }

    y_limit_b = ComputeClampedRibbonY(GetChildChainNode(figure->root, 2)->joint_angle, &x_offset);
    UiSprite_Leaf_0058(item, 1, &joint_pos);
    if (y_limit_b < joint_pos.y) {
        joint_pos.y = y_limit_b;
        joint_pos.x += x_offset;
        joint_pos.z = -200.0f;
        UiSprite_Leaf_0060(item, 1, &joint_pos);
    }

    if (y_limit_b < y_limit_a) {
        y_limit_a = y_limit_b;
    }

    UiSprite_Leaf_0058(item, 0x18, &joint_pos);
    if (y_limit_a < joint_pos.y) {
        joint_pos.y = y_limit_a;
        joint_pos.x = (f32)((f64)joint_pos.x + ((f64)x_offset * 1.3));
        UiSprite_Leaf_0060(item, 0x18, &joint_pos);
    }

    for (i = 0; i < 7; i++) {
        UiSprite_Leaf_0058(item, kClampJoints[i], &joint_pos);
        if (joint_pos.x < 100.0f) {
            joint_pos.x = 100.0f;
            UiSprite_Leaf_0060(item, kClampJoints[i], &joint_pos);
        }
    }
}

void *CharCornellB_Leaf_0097(void *actor_ptr) {
    RunTrailStateDispatch(
        actor_ptr,
        &sEffectGateB,
        CharCornellB_Leaf_0098,
        CharCornellB_Math_0099,
        CharCornellB_Leaf_0100
    );
    return NULL;
}

void CharCornellB_Leaf_0098(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    u32 gfx_addr = (u32)gWorkMem_0428 + (CVL_SEG06_OFF_005A30 & 0x00FFFFFFU);

    SetupRibbonEffect(actor, sRibbonTableB1, &sRibbonTableB2, gfx_addr, 0xA0, 0x20, &sRibbonCfgB);
}

void CharCornellB_Math_0099(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;

    UpdateRibbonNode(actor, 4, 1);
}

void CharCornellB_Leaf_0100(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CharCornellBCornellModelNode *node = GetChildChainNode(actor->figure->root, 4);
    s16 depth;
    u8 sub_state;

    node->dl_offset = UiSprite_Step_0057(actor->ribbon_ctx, 0xA, sDisplayListB1, sDisplayListB2);
    depth = (s16)(actor->state_depth + 1);
    actor->state_depth = depth;
    actor->state_stack[depth * 2] += 1U;
    sub_state = actor->state_stack[(depth * 2) + 1];
    if (sub_state == 0U) {
        CharCornellB_Math_0101(actor);
    }
    actor->state_depth -= 1;
}

void CharCornellB_Math_0101(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    CornellModelRootHolder *figure = actor->figure;
    CornellRibbonCtx *ctx = actor->ribbon_ctx;
    CharCornellBCornellModelNode *node = GetChildChainNode(figure->root, 4);
    f32 ratio = ReadGameStateFrameNumerator() / ReadGameStateFrameDenominator();
    u8 buf_f8[0x10];
    Vec3f vec_ec;
    u8 buf_88[0x64];
    u8 buf_48[0x40];

    UiSprite_Leaf_0052(
        ctx,
        FloatToS32Bits(3.0f),
        FloatToS32Bits(3.0f),
        FloatToS32Bits(6.0f),
        (s32)(ratio * 640.0f)
    );
    UiSprite_Math_0050(ctx, node, 1, buf_88, buf_48, buf_f8);
    if ((ctx->flags_48 & 0x8000U) && (ctx->flags_48 & 0x1000U)) {
        UiSprite_Step_0039(ctx);
    } else {
        UiSprite_Math_0062(ctx, ctx->draw_state, 0.5f, buf_f8);
        CharCornellB_Leaf_0102(actor);
    }
    UiSprite_Step_0065(ctx, 1, &vec_ec, buf_88);
}

void CharCornellB_Leaf_0102(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    void *item = actor->ribbon_ctx->joint_list->handles[gWorkMem_0400];

    UiSprite_Leaf_0091(0, 2, item, 3, 160.0f);
    UiSprite_Leaf_0091(0, 2, item, 0, 160.0f);
    UiSprite_Leaf_0091(0, 2, item, 2, 160.0f);
    UiSprite_Leaf_0091(0, 2, item, 1, 160.0f);
}

void *CharCornellB_Leaf_0103(void *actor_ptr) {
    RunTrailStateDispatch(
        actor_ptr,
        &sEffectGateC,
        CharCornellB_Leaf_0104,
        CharCornellB_Math_0105,
        CharCornellB_Leaf_0106
    );
    return NULL;
}

void CharCornellB_Leaf_0104(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;
    u32 gfx_addr = (u32)gWorkMem_0428 + (CVL_SEG06_OFF_005AD0 & 0x00FFFFFFU);

    SetupRibbonEffect(actor, sRibbonTableC1, &sRibbonTableC2, gfx_addr, 0xA0, 0x20, &sRibbonCfgC);
}

void CharCornellB_Math_0105(void *actor_ptr) {
    CharCornellBCornellActorNodeV2 *actor = actor_ptr;

    UpdateRibbonNode(actor, 5, 1);
}
