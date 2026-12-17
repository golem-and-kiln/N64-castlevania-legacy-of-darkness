/* Reinhardt whip, projectile, and effect state handlers. */
#include "game_api.h"
#include "characters/char_reinhardt_gamma.h"
#include <string.h>

static s32 sReinhardtEffectHandle = 0;
static s32 sReinhardtEffectStartFrame = 0;

static const f32 sReinhardtMotionBlendWeights[3] = {
    0.25f,
    0.35f,
    0.5f,
};

static const ReinhardtEffectEntry sReinhardtGlowEffectEntry = {
    0x000000BD,
    0x06004148U,
    0,
    { 0, 0, 0 },
};

static u32 sReinhardtAnimFramesA[14] = {
    0x09F75DD2U, 0x00000001U, 0x2C3B94FEU, 0x00000001U,
    0x3C422CFAU, 0x00000001U, 0x32396496U, 0x00000001U,
    0x06EEED97U, 0x00000001U, 0x2766E3DAU, 0x00000001U,
    0x2B99634DU, 0x40000000U,
};

static u32 sReinhardtAnimFramesB[14] = {
    0xD3F0D4ADU, 0x299B0001U, 0xBDBADA56U, 0xFD8C0001U,
    0xD17BDD59U, 0xCD4B0001U, 0xCA08EECEU, 0xFAF80001U,
    0xEB8D039AU, 0x0BC00001U, 0x063CFA7BU, 0xF6210001U,
    0xF2E4F7E5U, 0xE9BA4000U,
};

static const Vec3f sReinhardtGlowScale = { 0.07f, 0.07f, 0.07f };
static const Vec3f sReinhardtVfxStartScale = { 0.3f, 0.1f, 0.0f };
static const Vec3f sReinhardtVfxEndScale = { 0.05f, 0.1f, 0.05f };

static u32 reinhardt_low24(const void *ptr) {
    u32 addr = 0;

    memcpy(&addr, &ptr, sizeof(addr));
    return addr & 0x00FFFFFFU;
}

static s32 reinhardt_float_to_u32_clamped(f32 val) {
    if (val < 0.0f) {
        return -1;
    }
    return (s32)(u32)val;
}

static void reinhardt_dispatch_primary(ReinhardtOvlObj *obj) {
    ReinhardtStateSlot *slot = &obj->slots[obj->state_depth];

    slot->step++;
    switch (slot->state) {
        case REINHARDT_PRIMARY_STATE_0:
            CharReinhardt_Math_0053(obj);
            break;
        case REINHARDT_PRIMARY_STATE_1:
            CharReinhardt_Math_0054(obj);
            break;
        case REINHARDT_PRIMARY_STATE_2:
            CharReinhardt_Step_0055(obj);
            break;
        case REINHARDT_PRIMARY_STATE_3:
            CharReinhardt_Math_0056(obj);
            break;
    }
}

static void reinhardt_dispatch_secondary(ReinhardtOvlObj *obj) {
    ReinhardtStateSlot *slot = &obj->slots[obj->state_depth];

    slot->step++;
    switch (slot->state) {
        case REINHARDT_SEC_STATE_0:
            CharReinhardt_Leaf_0058(obj);
            break;
        case REINHARDT_SEC_STATE_1:
            CharReinhardt_Leaf_0059(obj);
            break;
        case REINHARDT_SEC_STATE_2:
            CharReinhardt_Step_0060(obj);
            break;
        case REINHARDT_SEC_STATE_3:
            CharReinhardt_Step_0061(obj);
            break;
        case REINHARDT_SEC_STATE_4:
            CharReinhardt_Leaf_0062(obj);
            break;
    }
}

void * CharReinhardt_Math_0054(void *node) {
    ReinhardtOvlObj *obj = node;
    ReinhardtExtraMotion *extra = obj->extra_data;
    ReinhardtFigData *fig = obj->figure;
    ReinhardtMotionData *motion;
    Vec3f *target_pos;
    Vec3f cur_pos;
    Vec3f delta;
    f32 rem_f;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 blend;
    f32 vx;
    f32 vy;
    f32 vz;
    f32 t;
    s16 rem;
    s16 total;
    s16 step_idx;
    s32 hit_res;

    if (CharReinhardt_Leaf_0084(obj->state_handle, 0x400000) != 0) {
        CoreObj_Leaf_0044(obj->slots, &obj->state_depth, 2);
        reinhardt_dispatch_primary(obj);
        return NULL;
    }

    motion = &extra->motion;
    target_pos = TransformNode_ResolveBuffer(&motion->target_node);
    rem = motion->remaining_steps;
    rem_f = (f32)rem;
    dx = target_pos->x - (motion->end_pos.x + (motion->vel.x * rem_f));
    dy = target_pos->y - ((motion->end_pos.y + (motion->vel.y * rem_f)) + (0.5 * motion->accel.y * (rem * rem)));
    dz = target_pos->z - (motion->end_pos.z + (motion->vel.z * rem_f));

    if (rem != 0) {
        if (__osSdkHelper_118((dx * dx) + (dz * dz)) < 5.0) {
            total = motion->total_steps;
            blend = sReinhardtMotionBlendWeights[motion->mode];
            if (total != 0) {
                f64 base_blend = blend;
                blend = (f32)(base_blend + (((1.0 - base_blend) * motion->remaining_steps) / total));
            }
            motion->end_pos.x += dx * blend;
            motion->end_pos.y += dy * blend;
            motion->end_pos.z += dz * blend;
        }
    }

    vx = motion->vel.x;
    vy = motion->vel.y;
    vz = motion->vel.z;
    motion->start_pos.x += vx;
    motion->start_pos.y += vy;
    motion->start_pos.z += vz;
    motion->end_pos.x += vx;
    motion->end_pos.y += vy;
    motion->end_pos.z += vz;
    motion->vel.x = motion->accel.x + vx;
    motion->vel.y = motion->accel.y + vy;
    motion->vel.z = motion->accel.z + vz;

    total = motion->total_steps;
    t = 1.0f;
    if (total != 0) {
        t = 1.0f - ((f32)motion->remaining_steps / (f32)total);
    }

    cur_pos.x = ((motion->end_pos.x - motion->start_pos.x) * t) + motion->start_pos.x;
    cur_pos.y = ((motion->end_pos.y - motion->start_pos.y) * t) + motion->start_pos.y;
    cur_pos.z = ((motion->end_pos.z - motion->start_pos.z) * t) + motion->start_pos.z;

    delta.x = cur_pos.x - fig->pos.x;
    delta.y = cur_pos.y - fig->pos.y;
    delta.z = cur_pos.z - fig->pos.z;
    fig->pos = cur_pos;

    step_idx = motion->step_counter;
    motion->step_counter = step_idx + 1;
    hit_res = GfxRender_Math_0088(obj, step_idx);
    if (hit_res < 0) {
        CoreObj_Leaf_0044(obj->slots, &obj->state_depth, 2);
        reinhardt_dispatch_primary(obj);
        return NULL;
    }

    if (hit_res != 0) {
        CoreObj_Math_0100(&delta, 1.0f);
        fig->pos.x = motion->hit_pos.x - delta.x;
        fig->pos.y = motion->hit_pos.y - delta.y;
        fig->pos.z = motion->hit_pos.z - delta.z;
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
        CharReinhardt_Math_0086(0, &fig->pos, &motion->vel, &motion->trail_info, 1.0f, motion->mode);
    }

    CoreMath_Math_0001(fig, 0, delta.x, delta.y, delta.z);
    CoreObj_Math_0089(&fig->matrix_data, &fig->pos, &fig->rot);
    if (motion->remaining_steps != 0) {
        motion->remaining_steps--;
    }
    return NULL;
}

void * CharReinhardt_Step_0055(void *node) {
    ReinhardtOvlObj *obj = node;

    CharReinhardt_Leaf_0082(obj->state_handle, 0x800000);
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    reinhardt_dispatch_primary(obj);
    return NULL;
}

void CharReinhardt_Math_0056(void *node) {
    ReinhardtOvlObj *obj = node;
    ReinhardtExtraMotion *extra = obj->extra_data;
    ReinhardtFigData *fig = obj->figure;

    if (CharReinhardt_Leaf_0084(obj->state_handle, 0x400000) == 0) {
        CoreMath_Math_0001(fig, 0, extra->motion.vel.x, extra->motion.vel.y, extra->motion.vel.z);
        CoreObj_Math_0089(&fig->matrix_data, &fig->pos, &fig->rot);
        return;
    }

    obj->figure = NULL;
    obj->state_handle = NULL;
    obj->callback(obj);
}

void * CharReinhardt_Leaf_0057(void *node) {
    ReinhardtOvlObj *obj = node;

    obj->state_depth++;
    reinhardt_dispatch_secondary(obj);
    obj->state_depth--;
    return NULL;
}

void * CharReinhardt_Leaf_0058(void *node) {
    ReinhardtOvlObj *obj = node;

    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    reinhardt_dispatch_secondary(obj);
    return NULL;
}

void * CharReinhardt_Leaf_0059(void *node) {
    ReinhardtOvlObj *obj = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;

    if ((gs->player_flags_2968->flags_00 & 0x01000000U) != 0) {
        sReinhardtEffectHandle = ActorCore_Math_0068(gs->player_ctx_295C);
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
        reinhardt_dispatch_secondary(obj);
    }
    return NULL;
}

void CharReinhardt_Step_0060(void *node) {
    ReinhardtOvlObj *obj = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;
    ReinhardtPlayerFlags *player_flags = gs->player_flags_2968;
    ReinhardtSpriteEntity *ent;
    void *effect_handle = NULL;

    if (sReinhardtEffectHandle != 0) {
        memcpy(&effect_handle, &sReinhardtEffectHandle, sizeof(sReinhardtEffectHandle) < sizeof(effect_handle) ? sizeof(sReinhardtEffectHandle) : sizeof(effect_handle));
        ent = UiSprite_Step_0162(effect_handle);
    } else {
        ent = NULL;
    }

    if (sReinhardtEffectHandle == 0 || (ent->slots[0].header_00.full & 1U) != 0) {
        if (gs->action_state_2876 == 4) {
            gs->slot_table_0570[CharReinhardt_Leaf_0009()] = 0;
            gs->action_state_2876 = 2;
            Archive_Math_0176(0x1A4, &gs->player_sub_2960->pos_50);
        } else {
            gs->action_state_2876 = 4;
            Archive_Math_0176(0x1A2, &gs->player_sub_2960->pos_50);
        }
        sReinhardtEffectStartFrame = gs->frame_counter;
        gs->player_sub_2960->flags_00 |= 0x8000U;
        player_flags->flags_00 |= 0x800000U;
        CharReinhardt_Step_0012(gs->player_ctx_295C);
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }
}

void CharReinhardt_Step_0061(void *node) {
    ReinhardtOvlObj *obj = node;
    void *wm_raw = &gWorkMem_0459;
    void *wm_ptr = NULL;
    ReinhardtWorkMem459 *wm;
    s32 slot;

    if ((s32)(gWorkMem_0396 - sReinhardtEffectStartFrame) >= 2) {
        memcpy(&wm_ptr, wm_raw, sizeof(gWorkMem_0459) < sizeof(wm_ptr) ? sizeof(gWorkMem_0459) : sizeof(wm_ptr));
        wm = wm_ptr;
        slot = CharReinhardt_Leaf_0009();
        Archive_Step_0045(gPiDmaQueue, slot, wm->dma_src_54, &gWorkMem_0465);
        Archive_Step_0035(slot);
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }
}

void CharReinhardt_Leaf_0062(void *node) {
    ReinhardtOvlObj *obj = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;
    ReinhardtPlayerFlags *player_flags = gs->player_flags_2968;
    ReinhardtSpriteEntity *ent;
    void *effect_handle = NULL;

    if (gs->active_flag_2AE0 != 0) {
        if (sReinhardtEffectHandle != 0) {
            memcpy(&effect_handle, &sReinhardtEffectHandle, sizeof(sReinhardtEffectHandle) < sizeof(effect_handle) ? sizeof(sReinhardtEffectHandle) : sizeof(effect_handle));
            ent = UiSprite_Step_0162(effect_handle);
            ent->slots[0].header_00.full |= 2U;
        }
        gs->player_sub_2960->flags_00 &= 0x7FFFU;
        player_flags->flags_00 &= 0xFF7FFFFFU;
        player_flags->flags_00 &= 0xFEFFFFFFU;
        CoreObj_Leaf_0044(obj->slots, &obj->state_depth, 1);
    }
}

s32 CharReinhardt_Leaf_0063(void) {
    u32 config_buf[10];
    void *src_raw = &gStaticData_0316;
    void *handle;
    void *ent;
    s32 result = 0;

    memcpy(config_buf, src_raw, sizeof(config_buf));
    config_buf[0] |= 0x100000U;
    config_buf[0] &= ~2U;
    handle = UiSprite_Step_0115(0, 0, 0, 0, config_buf, 0x20800000);
    if (handle != NULL) {
        ent = UiSprite_Step_0162(handle);
        UiSprite_Step_0152(handle, CharReinhardt_Leaf_0064);
        if (ent == NULL) {
            UiSprite_Step_0154(handle);
            return 0;
        }
    }
    memcpy(&result, &handle, sizeof(result) < sizeof(handle) ? sizeof(result) : sizeof(handle));
    return result;
}

void CharReinhardt_Leaf_0064(void *node) {
    ReinhardtSpriteObj *sprite = node;

    if (sprite->target_fig == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }

    switch (sprite->state) {
        case REINHARDT_GLOW_PHASE_0:
            CharReinhardt_Math_0065(sprite);
            break;
        case REINHARDT_GLOW_PHASE_1:
            CharReinhardt_Math_0066(sprite);
            break;
        case REINHARDT_GLOW_PHASE_2:
            CharReinhardt_Math_0067(sprite);
            break;
        case REINHARDT_GLOW_PHASE_3:
            CharReinhardt_Leaf_0068(sprite);
            break;
    }
}

void CharReinhardt_Math_0065(void *node) {
    ReinhardtSpriteObj *sprite = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;
    ReinhardtFigData *target_fig = sprite->target_fig;
    ReinhardtSpriteEntity *ent;
    ReinhardtFigData *obj1;
    ReinhardtFigData *obj2;
    ReinhardtFigData *child;
    ReinhardtFigData *obj3;
    Vec3f scale_vec;
    ReinhardtTreeNode *branch;
    void *fig_raw;

    ent = UiSprite_Step_0162(sprite);
    scale_vec = sReinhardtGlowScale;
    UiSprite_Math_0138(sprite, &scale_vec, 0x8000);

    obj1 = CoreObj_Math_0132(0x1010, target_fig);
    if (obj1 == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }
    obj1->model_id_40 = 0xBD;

    obj2 = CoreObj_Math_0132(0x10, obj1);
    if (obj2 == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }
    obj2->model_id_40 = obj1->model_id_40;
    obj2->dlist_addr_3C = sReinhardtGlowEffectEntry.dlist_addr;
    obj2->pos.x = (f32)sReinhardtGlowEffectEntry.offset.x / 15.0f;
    obj2->pos.y = (f32)sReinhardtGlowEffectEntry.offset.y / 15.0f;
    obj2->pos.z = (f32)sReinhardtGlowEffectEntry.offset.z / 15.0f;

    child = obj1->first_child;
    obj1->flags_02 |= 0x80U;
    if (child == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }

    child->color_24.full = 0;
    child->color_primary = 0xEDF5E1FFU;
    child->color_secondary = 0x00BBB4FFU;
    child->color_24.bytes.c3 = 0xB0U;
    child->color_20.full = 0xFFU;
    child->flags_02 |= 0xF00U;
    child->seg_addr_34 = reinhardt_low24(&gStaticData_0306);

    {
        ReinhardtNodeIntCallback rot_cb = CharReinhardt_Leaf_0070;
        void *slots_ptr = ent->slots;
        void *frames_a_ptr = sReinhardtAnimFramesA;
        s32 rot_cb_bits = 0;
        s32 slots_bits = 0;
        s32 frames_a_bits = 0;

        memcpy(&rot_cb_bits, &rot_cb, sizeof(rot_cb_bits) < sizeof(rot_cb) ? sizeof(rot_cb_bits) : sizeof(rot_cb));
        memcpy(&slots_bits, &slots_ptr, sizeof(slots_bits) < sizeof(slots_ptr) ? sizeof(slots_bits) : sizeof(slots_ptr));
        memcpy(&frames_a_bits, &frames_a_ptr, sizeof(frames_a_bits) < sizeof(frames_a_ptr) ? sizeof(frames_a_bits) : sizeof(frames_a_ptr));
        CoreMath_Step_0055(ent->slots, 2, 8, rot_cb_bits, 0);
        CoreMath_Math_0085(slots_bits, sReinhardtAnimFramesB, frames_a_bits, NULL, 1.0f, CoreMath_Leaf_0066);
    }

    obj3 = CoreObj_Math_0132(0x10, child);
    if (obj3 == NULL) {
        UiSprite_Step_0154(sprite);
        return;
    }
    obj3->dlist_addr_3C = reinhardt_low24(&gStaticData_0305);

    branch = gs->player_sub_2960->branch_14->child_14->child_14->next_10->next_10->child_14->child_14;
    fig_raw = branch;
    ent->fig_44 = fig_raw;

    if ((gs->player_flags_2968->flags_0E & 0x400U) != 0) {
        ent->slots[ent->slots[0].header_00.bytes.c0 & 1U].flags_08 |= 0x10U;
        branch = gs->player_sub_2960->branch_14->child_14->child_14->next_10->child_14->child_14;
        fig_raw = branch;
        ent->fig_44 = fig_raw;
    }

    CoreMath_Math_0092(ent->slots, obj1);
    CharReinhardt_Math_0069(sprite);
    sprite->timer = 0;
    sprite->state++;
}

s32 CharReinhardt_Math_0066(void *node) {
    ReinhardtSpriteObj *sprite = node;
    ReinhardtFigData *sub = sprite->target_fig->first_child;
    ReinhardtSpriteEntity *ent = UiSprite_Step_0162(sprite);
    u16 cur_timer;
    s32 done;

    sprite->timer++;
    CoreMath_Math_0092(ent->slots, sub);
    CharReinhardt_Math_0069(sprite);

    cur_timer = sprite->timer;
    done = (kFloatConst_0276 * 0.166f) < (f32)cur_timer;
    sprite->timer = cur_timer + 1;
    if (done) {
        sprite->timer = 1;
        sprite->state++;
    }
    return 0;
}

void CharReinhardt_Math_0067(void *node) {
    ReinhardtSpriteObj *sprite = node;
    ReinhardtFigData *sub = sprite->target_fig->first_child;
    ReinhardtFigData *grandchild = sub->first_child;
    u16 cur_timer = sprite->timer;
    ReinhardtSpriteEntity *ent = UiSprite_Step_0162(sprite);
    f32 alpha_f;
    s32 alpha_val;

    alpha_f = 255.0f * (1.0f - ((f32)cur_timer / (kFloatConst_0276 * 0.133f)));
    alpha_val = reinhardt_float_to_u32_clamped(alpha_f);
    grandchild->color_20.bytes.c3 = (u8)alpha_val;
    if ((alpha_val & 0xFF) == 0) {
        grandchild->color_20.bytes.c3 = 2;
    }

    sprite->timer++;
    if (CoreMath_Math_0092(ent->slots, sub) == -1) {
        sprite->timer = 1;
        grandchild->seg_addr_34 = reinhardt_low24(&gStaticData_0307);
        grandchild->color_20.bytes.c3 = 2;
        sprite->state++;
    }
    CharReinhardt_Math_0069(sprite);
}

s32 CharReinhardt_Leaf_0068(void *node) {
    ReinhardtSpriteObj *sprite = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;
    ReinhardtFigData *grandchild = sprite->target_fig->first_child->first_child;
    f32 alpha_f;
    s32 alpha_val;
    u16 cur_timer;
    s32 done;

    UiSprite_Step_0162(sprite);
    alpha_f = 255.0f * ((f32)sprite->timer / (gs->frame_scale * 0.2f));
    alpha_val = reinhardt_float_to_u32_clamped(alpha_f);
    grandchild->color_20.bytes.c3 = (u8)alpha_val;

    cur_timer = sprite->timer;
    done = (gs->frame_scale * 0.2f) <= (f32)cur_timer;
    sprite->timer = cur_timer + 1;
    if (done) {
        UiSprite_Step_0154(sprite);
    }
    return 0;
}

void CharReinhardt_Math_0069(void *node) {
    ReinhardtSpriteObj *sprite = node;
    ReinhardtFigData *target_fig = sprite->target_fig;
    ReinhardtSpriteEntity *ent = UiSprite_Step_0162(sprite);
    Vec3f pos;
    Vec3s rot;
    Vec3f scale;

    if (ent != NULL) {
        CoreMath_Step_0098(ent->fig_44);
        CoreObj_Math_0088(&ent->fig_44->matrix_data, &pos, &rot, &scale);
        target_fig->pos = pos;
        target_fig->rot = rot;
        target_fig->scale = scale;
    }
}

s32 CharReinhardt_Leaf_0070(void *node) {
    ReinhardtFigData *fig = node;
    ReinhardtFigData *sub = fig->first_child;

    sub->rot.x = (s16)(-sub->rot.x);
    sub->rot.y = (s16)(-sub->rot.y);
    return 0;
}

void CharReinhardt_Math_0071(void *node) {
    ReinhardtSpriteObj *sprite = node;
    ReinhardtSpriteObj *effect;
    ReinhardtFigData *ent;
    ReinhardtFigData *child;
    f32 frames_f;
    s32 target_fig_bits = 0;

    memcpy(&target_fig_bits, &sprite->target_fig, sizeof(target_fig_bits) < sizeof(sprite->target_fig) ? sizeof(target_fig_bits) : sizeof(sprite->target_fig));
    effect = UiSprite_Step_0114(target_fig_bits, 0x22, 0, 0, 0, 0x20000000);
    if (effect != NULL) {
        ent = UiSprite_Step_0160(effect);
        if (ent != NULL) {
            ent->rot.y = 0x4000;
            child = CoreObj_Math_0132(0x10, ent);
            if (child != NULL) {
                child->dlist_addr_3C = reinhardt_low24(&gStaticData_0305);
            }
            UiSprite_Step_0144(effect, 0x8677BEFFU, 0x800);
            UiSprite_Step_0144(effect, 0xFDFFC9FFU, 0x400);
            ent->seg_addr_34 = reinhardt_low24(&gStaticData_0304);
            ent->flags_00 |= 0x200U;
            ent->flags_02 |= 0x1300U;
            ent->color_24.full = 0xFFU;
            ent->color_20.full = 1U;
            frames_f = (0.35f * kFloatConst_0276) + 1.0f;
            effect->timer = (u16)reinhardt_float_to_u32_clamped(frames_f);
            effect->scale_factor = 1.4f;
            CharReinhardt_Leaf_0072(effect);
            UiSprite_Step_0152(effect, CharReinhardt_Leaf_0072);
        }
    }
    sprite->clear_44 = 0;
}

void CharReinhardt_Leaf_0072(void *node) {
    ReinhardtSpriteObj *effect = node;
    ReinhardtFigData *ent = UiSprite_Step_0160(effect);
    u16 dur = effect->timer;
    u16 elapsed = effect->elapsed;
    f32 ratio;
    f32 scale_val;
    f32 alpha_f;
    u16 angle1;
    u16 angle2;

    if (dur < elapsed) {
        UiSprite_Step_0154(effect);
        return;
    }

    ratio = (f32)elapsed / (f32)dur;
    if (ratio > 1.0f) {
        ratio = 1.0f;
    }

    ent->pos.x -= ratio * 10.0f;
    angle1 = (u16)reinhardt_float_to_u32_clamped(16384.0f * ratio);
    scale_val = ((f32)sins(angle1) / 32768.0f) * effect->scale_factor;
    ent->scale.x = scale_val;
    ent->scale.y = scale_val;
    ent->scale.z = scale_val;
    ent->color_20.bytes.c3 = (u8)reinhardt_float_to_u32_clamped(136.0f * ratio);

    angle2 = (u16)reinhardt_float_to_u32_clamped((14336.0f * ratio) + 2048.0f);
    alpha_f = (1.0f - ((f32)sins(angle2) / 32768.0f)) * 255.0f;
    ent->color_24.bytes.c3 = (u8)reinhardt_float_to_u32_clamped(alpha_f);
}

void * CharReinhardt_Leaf_0073(void *node) {
    ReinhardtOvlObj *obj = node;
    ReinhardtStateSlot *slot;

    obj->state_depth++;
    slot = &obj->slots[obj->state_depth];
    slot->step++;
    switch (slot->state) {
        case REINHARDT_VFX_STATE_0:
            CharReinhardt_Math_0074(obj);
            break;
        case REINHARDT_VFX_STATE_1:
            CharReinhardt_Leaf_0075(obj);
            break;
        case REINHARDT_VFX_STATE_2:
            CharReinhardt_Leaf_0076(obj);
            break;
        case REINHARDT_VFX_STATE_3:
            CharReinhardt_Leaf_0077(obj);
            break;
        case REINHARDT_VFX_STATE_4:
            CharReinhardt_Leaf_0078(obj);
            break;
        case REINHARDT_VFX_STATE_5:
            CharReinhardt_Leaf_0079(obj);
            break;
    }
    obj->state_depth--;
    return NULL;
}

void CharReinhardt_Math_0074(void *node) {
    ReinhardtOvlObj *obj = node;
    void *static_1623_raw = &gStaticData_1623;
    ReinhardtVfxState *vfx;
    ReinhardtFigData *fig;
    ReinhardtVfxChild *child_obj;
    ReinhardtVfxSub *sub;
    void *work_458 = NULL;
    void *parent_model = NULL;
    u16 attr_flags;

    vfx = CoreObj_Step_0067(obj, 0, 0x44, 0);
    if (vfx == NULL) {
        obj->callback(obj);
        return;
    }

    memcpy(&parent_model, static_1623_raw, sizeof(u32));
    fig = CoreObj_Math_0131(0x210, parent_model);
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }
    obj->figure = fig;

    memcpy(&work_458, &gWorkMem_0458, sizeof(gWorkMem_0458));
    child_obj = ObjectNode_CreateChild(work_458, 0x8C);
    vfx->child_obj = child_obj;
    if (child_obj == NULL) {
        obj->callback(obj);
        return;
    }

    child_obj->state_depth = 0;
    CoreObj_Leaf_0039(child_obj->slots, &child_obj->state_depth);
    child_obj->color_48 = 0;
    child_obj->owner_5C = obj;
    child_obj->param_40 = 0.0f;
    child_obj->param_44 = 0.0f;

    sub = GfxVfx_Step_0012(fig, 1, 0x900);
    if (sub == NULL) {
        vfx->child_obj->callback(vfx->child_obj);
        obj->callback(obj);
        return;
    }

    vfx->sub = sub;
    sub->kind_02 = 1;
    attr_flags = (u16)((sub->flags_0A & 0xFFFCU) | 3U);
    attr_flags &= 0xF9FFU;
    attr_flags &= 0x8FFFU;
    sub->angle_z = -0x4000;
    sub->flags_0A = (u16)(attr_flags | 0x3000U);
    sub->half_width = 60.0f;
    sub->damage = vfx->damage;
    sub->half_length = 130.0f;
    sub->offset_x = -40.0f;

    obj->callback = CharReinhardt_Leaf_0080;
    fig->flags_00 |= 0x8000U;
    fig->flags_02 |= 0x1C80U;
    fig->model_id_40 = 0xBD;
    fig->dlist_addr_3C = CVL_SEG06_OFF_003E00;
    fig->seg_addr_34 = reinhardt_low24(&gStaticData_0296);

    vfx->flags = 0x02000000U;
    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}

void CharReinhardt_Leaf_0075(void *node) {
    ReinhardtOvlObj *obj = node;
    ReinhardtVfxState *vfx = obj->extra_data;
    u32 flags = vfx->flags & 0xFF3FFFFFU;

    vfx->flags = flags;
    if ((flags & 0x08000000U) == 0 && (flags & 0x01000000U) != 0) {
        CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
    }
}

void CharReinhardt_Leaf_0076(void *node) {
    ReinhardtOvlObj *obj = node;
    void *gs_raw = &gGameState;
    ReinhardtGameStateView *gs = gs_raw;
    ReinhardtVfxState *vfx = obj->extra_data;
    ReinhardtFigData *fig = obj->figure;
    ReinhardtVfxChild *child_obj = vfx->child_obj;
    ReinhardtVfxSub *sub = vfx->sub;
    Vec3f start_scale = sReinhardtVfxStartScale;
    Vec3f end_scale = sReinhardtVfxEndScale;
    f32 step_count;

    vfx->flags &= 0xFEFFFFFFU;
    vfx->flags &= 0xFDFFFFFFU;
    vfx->flags &= 0xFBFFFFFFU;

    switch (vfx->mode) {
        case REINHARDT_VFX_MODE_1:
            fig->color_primary = 0xD9FFD7FFU;
            fig->color_secondary = 0x0052FFFFU;
            break;
        case REINHARDT_VFX_MODE_2:
            fig->color_primary = 0xFFF7DEFFU;
            fig->color_secondary = 0xBB64D4FFU;
            break;
        case REINHARDT_VFX_MODE_3:
            fig->color_primary = 0xE3FFCFFFU;
            fig->color_secondary = 0xFF1E39FFU;
            break;
    }

    child_obj->flags_00 &= 0x7FFFU;
    child_obj->param_40 = 10.0f;
    child_obj->color_48 = fig->color_secondary;
    child_obj->param_44 = 10.0f + 50.0f;
    child_obj->pos = fig->pos;
    fig->scale = start_scale;

    step_count = (f32)(u32)reinhardt_float_to_u32_clamped(gs->frame_scale * vfx->duration);
    vfx->step_x = (end_scale.x - fig->scale.x) / step_count;
    vfx->step_y = (end_scale.y - fig->scale.y) / step_count;
    vfx->step_z = (end_scale.z - fig->scale.z) / step_count;

    vfx->timer_14 = 0.0f;
    fig->rot.x = vfx->rot_x;
    vfx->step_counter_28 = 0;
    fig->flags_00 &= 0x7FFFU;
    sub->flags_00 |= 0x900U;
    sub->damage = vfx->damage;
    CoreObj_Leaf_0039(obj->slots, &obj->state_depth);
}
