/*
 * Science Wing stage interactive props: breakable item crates, burning debris
 * fragments, bobbing floating platforms, and smoke emitter initialization.
 */
#include "game_api.h"
#include "stages/stage_science_wing_core.h"

static StageScienceItemEntry sScienceCrateItems[15] = {
    { 0x0000U, 0x0002U, 0x015B, 0x0000U, 0x0000U },
    { 0x0000U, 0x001CU, 0x015A, 0x0000U, 0x0000U },
    { 0x0000U, 0x0002U, 0x0159, 0x0000U, 0x0000U },
    { 0x0000U, 0x0002U, 0x0158, 0x0000U, 0x0000U },
    { 0x0000U, 0x001BU, 0x0157, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0156, 0x0000U, 0x0000U },
    { 0x0000U, 0x0010U, 0x0155, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
    { 0x0000U, 0x0003U, 0x0000, 0x0000U, 0x0000U },
};

static StageScienceSmokeConfig sSmokeEmitterConfig = {
    CVL_SEG06_OFF_0172C8,
    CVL_SEG06_OFF_017300,
    CVL_SEG06_OFF_008500,
    CVL_SEG06_OFF_00C000,
    1.0f,
    -0.1f,
    0.05f,
    0.05f,
    0x00010606U,
    0x01000100U,
};

static void *seg06_offset_to_ptr(u32 seg_off) {
    void *ptr = NULL;
    memcpy(&ptr, &seg_off, sizeof(seg_off) < sizeof(ptr) ? sizeof(seg_off) : sizeof(ptr));
    return ptr;
}

static void *s32_to_ptr(s32 val) {
    void *ptr = NULL;
    memcpy(&ptr, &val, sizeof(val) < sizeof(ptr) ? sizeof(val) : sizeof(ptr));
    return ptr;
}

static StageScienceCallbackFn s32_fn_to_void_fn(StageScienceIntCallbackFn fn) {
    StageScienceCallbackFn res = NULL;
    memcpy(&res, &fn, sizeof(res));
    return res;
}

static void copy_gamestate_rgba(u8 dst[4]) {
    dst[0] = gGameState.state_field_2B0C;
    dst[1] = gGameState.state_field_2B0D;
    dst[2] = gGameState.state_field_2B0E;
    dst[3] = gGameState.pad_gs_2B0F[0];
}

static void copy_gamestate_light(u8 dst[4]) {
    dst[0] = gGameState.state_field_007C;
    dst[1] = gGameState.state_field_007D;
    dst[2] = gGameState.state_field_007E;
    dst[3] = gGameState.state_field_007F;
}

void * StageScienceWing_Leaf_0001(void *node) {
    StageScienceCrateObj *obj = node;
    u8 handler_id;

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case CRATE_STATE_INIT:
            StageScienceWing_Step_0002(obj);
            break;
        case CRATE_STATE_IDLE:
            StageScienceWing_Step_0003(obj);
            break;
        case CRATE_STATE_CHECK_HIT:
            StageScienceWing_Leaf_0004(obj);
            break;
        case CRATE_STATE_SHATTER:
            StageScienceWing_Math_0005(obj);
            break;
        case CRATE_STATE_FADE_OUT:
            StageScienceWing_Leaf_0006(obj);
            break;
        default:
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageScienceWing_Step_0002(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceActorRef *actor_ref = obj->actor_ref;
    StageScienceCrateWork *work;
    StageScienceModelNode *fig;
    void *seg_ptr;
    s32 phys_mtx;

    work = CoreObj_Step_0067(obj, 0, 0x18, 0);
    if (work == NULL) {
        obj->callback(obj);
        return;
    }
    work->entry = &sScienceCrateItems[actor_ref->spawn_id];
    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        return;
    }
    fig->work_buf = gWorkMem_0473;
    phys_mtx = osVirtualToPhysical(&gStaticData_1414);
    fig->flags |= 0x800U;
    fig->matrix_ptr = s32_to_ptr(phys_mtx);
    seg_ptr = seg06_offset_to_ptr(CVL_SEG06_OFF_016618);
    fig->dlist = seg_ptr;
    fig->flags |= 0x100U;
    fig->anim_handle = WorldGen_Step_0104(seg_ptr, fig->work_buf, 8);
    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);
    WorldGen_Leaf_0036(obj, fig);
    if (StageScienceWing_Leaf_0008(obj) == 0) {
        CoreObj_Step_0117(fig, 0);
        return;
    }
    work->saved_callback = obj->callback;
    obj->callback = s32_fn_to_void_fn(StageScienceWing_Leaf_0009);
    work->fade_alpha = 0xFFU;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void * StageScienceWing_Step_0003(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;
    StageScienceModelNode *fig = obj->figure;
    u8 handler_id;

    if (WorldGen_Step_0034(&fig->pos, fig) != 0) {
        obj->callback(obj);
        return NULL;
    }
    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);
    fig->color[3] = work->fade_alpha;

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case CRATE_SUBSTATE_CHECK_HIT:
            StageScienceWing_Leaf_0004(obj);
            break;
        case CRATE_SUBSTATE_SHATTER:
            StageScienceWing_Math_0005(obj);
            break;
        case CRATE_SUBSTATE_FADE_OUT:
            StageScienceWing_Leaf_0006(obj);
            break;
        default:
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageScienceWing_Leaf_0004(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;
    StageScienceVfxNode *vfx = work->vfx;
    StageScienceItemEntry *entry;

    if (vfx->triggered == 0) {
        return;
    }
    entry = work->entry;
    entry->flags &= 0xF0FFU;
    GfxVfx_Step_0051(entry);
    work->fade_alpha = 0xE0U;
    Archive_Step_0184(0x2F3);
    Archive_Math_0176(0x153, &obj->figure->pos);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageScienceWing_Math_0005(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;
    StageScienceModelNode *fig = obj->figure;
    StageScienceItemEntry *entry = work->entry;
    s32 should_spawn = 1;
    s32 flag_id = entry->flag_id;
    s32 idx;
    Vec3f pos;
    Vec3f vel;
    Vec3f sprite_scale;

    if (flag_id != 0) {
        if (CoreObj_Leaf_0106(&gWorkMem_0431, flag_id) != 0) {
            should_spawn = 0;
        }
    }
    if (should_spawn == 1) {
        WorldMech_Math_0103(obj, &fig->pos, entry->item_kind, entry->extra_param, entry->flag_id);
    }

    for (idx = 0; idx < 4; idx++) {
        void *debris = ObjectNode_CreateChild(s32_to_ptr(gGameState.state_field_2914), 0x21C);
        if (debris != NULL) {
            pos.x = fig->pos.x;
            pos.y = fig->pos.y + 8.0f;
            pos.z = fig->pos.z;
            vel.x = (f32)((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * (f64)0.8f);
            vel.y = (f32)((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * (f64)0.4f);
            vel.z = (f32)((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * (f64)0.8f);
            StageScienceWing_Leaf_0015(debris, &pos, &vel, 0x12);
        }
    }

    for (idx = 0; idx < 16; idx++) {
        const s16 signs[2] = { 1, -1 };
        u32 rand_x = (u16)CoreObj_Leaf_0102(0x2710);
        s32 sign_x = signs[CoreObj_Leaf_0102(2)];
        u32 rand_y;
        u32 rand_z;
        s32 sign_z;
        void *sprite;

        pos.x = (f32)(((f64)sign_x * ((2.0 * ((f64)rand_x * 0.0001)) + 1.0)) + (f64)fig->pos.x);
        rand_y = (u32)CoreObj_Leaf_0102(0x2710);
        pos.y = (f32)((((f64)rand_y * 0.0001) * 10.0) + 3.0 + (f64)fig->pos.y);
        rand_z = (u16)CoreObj_Leaf_0102(0x2710);
        sign_z = signs[CoreObj_Leaf_0102(2)];
        pos.z = (f32)(((f64)sign_z * ((2.0 * ((f64)rand_z * 0.0001)) + 1.0)) + (f64)fig->pos.z);

        sprite = UiSprite_Step_0114(0, 0x1E, 0x1E, &pos, 0, 0x20800000);
        if (sprite != NULL) {
            sprite_scale.x = 0.15f;
            sprite_scale.y = 0.15f;
            sprite_scale.z = 0.15f;
            UiSprite_Math_0138(sprite, &sprite_scale, 0x8000);
            UiSprite_Step_0144(sprite, 0xC08040FFU, 0x800);
            UiSprite_Step_0152(sprite, StageScienceWing_Leaf_0007);
        }
    }

    fig->matrix_ptr = s32_to_ptr(osVirtualToPhysical(&gStaticData_1415));
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void StageScienceWing_Leaf_0006(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;

    if (work->fade_alpha < 7U) {
        obj->callback(obj);
        return;
    }
    work->fade_alpha -= 7U;
}

void * StageScienceWing_Leaf_0007(void *node) {
    StageScienceVfxNode *sprite = UiSprite_Step_0160(node);

    sprite->pos.x = (f32)((f64)sprite->pos.x - 0.1);
    return NULL;
}

s32 StageScienceWing_Leaf_0008(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;
    StageScienceVfxNode *vfx = GfxVfx_Step_0012(obj->figure, 1, 0xA00);

    if (vfx == NULL) {
        return 0;
    }
    work->vfx = vfx;
    vfx->flags = (u16)((vfx->flags & 0xF9FFU) | 0x400U);
    vfx->flags = (u16)((vfx->flags & 0xFFFCU) | 3U);
    vfx->scale_rate = 0x14;
    vfx->active = 1;
    vfx->rot.x = 0;
    vfx->rot.y = 0;
    vfx->rot.z = 0;
    vfx->pos.x = 0.0f;
    vfx->pos.y = 0.0f;
    vfx->pos.z = 0.0f;
    vfx->height = 120.0f;
    vfx->radius = 50.0f;
    return 1;
}

s32 StageScienceWing_Leaf_0009(void *node) {
    StageScienceCrateObj *obj = node;
    StageScienceCrateWork *work = obj->work;

    if (work->vfx != NULL) {
        Flags_SetHighBit16(work->vfx);
    }
    work->saved_callback(obj);
    return 0;
}

static void dispatch_debris_state(StageScienceDebrisObj *obj) {
    u8 handler_id;

    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case DEBRIS_STATE_WAIT_ACTIVE:
            StageScienceWing_Leaf_0011(obj);
            break;
        case DEBRIS_STATE_INIT_FIG:
            StageScienceWing_Math_0012(obj);
            break;
        case DEBRIS_STATE_UPDATE:
            StageScienceWing_Leaf_0013(obj);
            break;
        default:
            break;
    }
}

void * StageScienceWing_Leaf_0010(void *node) {
    StageScienceDebrisObj *obj = node;

    obj->state_depth += 1;
    dispatch_debris_state(obj);
    obj->state_depth -= 1;
    return NULL;
}

void * StageScienceWing_Leaf_0011(void *node) {
    StageScienceDebrisObj *obj = node;

    if (obj->active == 1U) {
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
        dispatch_debris_state(obj);
    }
    return NULL;
}

void StageScienceWing_Math_0012(void *node) {
    StageScienceDebrisObj *obj = node;
    StageScienceModelNode *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    const s16 signs[2] = { 1, -1 };
    void *seg_ptr;
    u16 mag;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }
    seg_ptr = seg06_offset_to_ptr(CVL_SEG06_OFF_015BA0);
    fig->flags |= 0x800U;
    fig->dlist = seg_ptr;
    fig->flags |= 0x100U;
    fig->work_buf = gWorkMem_0473;
    fig->anim_handle = WorldGen_Step_0104(seg_ptr, gWorkMem_0473, 8);
    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);
    fig->pos = obj->init_pos;
    fig->rot.x = (s16)CoreObj_Leaf_0102(0xFFFF);
    fig->rot.y = (s16)CoreObj_Leaf_0102(0xFFFF);
    fig->rot.z = (s16)CoreObj_Leaf_0102(0xFFFF);

    mag = (u16)CoreObj_Leaf_0102(0x1000);
    obj->rot_vel.x = (s16)(signs[CoreObj_Leaf_0102(2)] * mag);
    mag = (u16)CoreObj_Leaf_0102(0x1000);
    obj->rot_vel.y = (s16)(signs[CoreObj_Leaf_0102(2)] * mag);
    mag = (u16)CoreObj_Leaf_0102(0x1000);
    obj->rot_vel.z = (s16)(signs[CoreObj_Leaf_0102(2)] * mag);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void * StageScienceWing_Leaf_0013(void *node) {
    StageScienceDebrisObj *obj = node;
    StageScienceModelNode *fig = obj->figure;
    u8 handler_id;

    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case DEBRIS_SUBSTATE_MOVE:
            StageScienceWing_Leaf_0014(obj);
            break;
        case DEBRIS_DISPATCH_SLOT_1:
            StageScienceWing_Step_0017(obj);
            break;
        case DEBRIS_DISPATCH_SLOT_2:
            StageScienceWing_Step_0018(obj);
            break;
        case DEBRIS_DISPATCH_SLOT_3:
            StageScienceWing_Step_0019(obj);
            break;
        case DEBRIS_DISPATCH_SLOT_4:
            StageScienceWing_Leaf_0020(obj);
            break;
        case DEBRIS_DISPATCH_SLOT_5:
            StageScienceWing_Math_0021(obj, 0.0f);
            break;
        default:
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageScienceWing_Leaf_0014(void *node) {
    StageScienceDebrisObj *obj = node;
    StageScienceModelNode *fig = obj->figure;

    if (obj->age >= (u32)obj->lifetime) {
        obj->callback(obj);
        return;
    }
    obj->age += 1U;
    fig->pos.x += obj->vel.x;
    fig->pos.y += obj->vel.y;
    fig->pos.z += obj->vel.z;
    fig->rot.x += obj->rot_vel.x;
    fig->rot.y += obj->rot_vel.y;
    fig->rot.z += obj->rot_vel.z;
}

void StageScienceWing_Leaf_0015(void *node, void *pos_ptr, void *vel_ptr, s32 lifetime) {
    StageScienceDebrisObj *obj = node;
    Vec3f *pos = pos_ptr;
    Vec3f *vel = vel_ptr;

    obj->init_pos = *pos;
    obj->vel = *vel;
    obj->lifetime = lifetime;
    obj->active = 1U;
}

void * StageScienceWing_Leaf_0016(void *node) {
    StageScienceFloatObj *obj = node;
    u8 handler_id;

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case FLOAT_STATE_FIND_TARGET:
            StageScienceWing_Step_0017(obj);
            break;
        case FLOAT_STATE_INIT:
            StageScienceWing_Step_0018(obj);
            break;
        case FLOAT_STATE_IDLE:
            StageScienceWing_Step_0019(obj);
            break;
        case FLOAT_STATE_WAIT_RISE:
            StageScienceWing_Leaf_0020(obj);
            break;
        case FLOAT_STATE_BOB:
            StageScienceWing_Math_0021(obj, 0.0f);
            break;
        default:
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageScienceWing_Step_0017(void *node) {
    StageScienceFloatObj *obj = node;
    StageScienceFloatObj *target = CoreObj_Step_0056(0x21E);

    if (target != NULL && target->figure != NULL) {
        obj->target_fig = target->figure;
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageScienceWing_Step_0018(void *node) {
    StageScienceFloatObj *obj = node;
    StageScienceModelNode *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    void *seg_ptr;

    obj->figure = fig;
    if (fig == NULL) {
        return;
    }
    seg_ptr = seg06_offset_to_ptr(CVL_SEG06_OFF_017770);
    fig->flags |= 0x800U;
    fig->dlist = seg_ptr;
    fig->flags |= 0x100U;
    fig->work_buf = gWorkMem_0473;
    fig->anim_handle = WorldGen_Step_0104(seg_ptr, gWorkMem_0473, 1);
    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);
    WorldGen_Leaf_0036(obj, fig);
    WorldGen_Step_0123(obj);
    obj->saved_callback = obj->callback;
    obj->callback = s32_fn_to_void_fn(StageScienceWing_Step_0024);
    obj->kind_id |= 0x1000U;
    obj->col_data = WorldGen_Step_0103(fig->dlist, fig->work_buf);
    obj->kind_id |= 0x800U;
    obj->col_callback = StageScienceWing_Step_0023;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}

void * StageScienceWing_Step_0019(void *node) {
    StageScienceFloatObj *obj = node;
    StageScienceModelNode *fig = obj->figure;
    u8 handler_id;
    u8 prev;

    if (WorldGen_Step_0034(&fig->pos, fig) != 0) {
        obj->callback(obj);
        return NULL;
    }
    copy_gamestate_rgba(fig->color);
    copy_gamestate_light(fig->light_color);
    WorldGen_Leaf_0159(fig, &obj->col_box);

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case FLOAT_SUBSTATE_WAIT_RISE:
            StageScienceWing_Leaf_0020(obj);
            break;
        case FLOAT_SUBSTATE_BOB:
            StageScienceWing_Math_0021(obj, 0.0f);
            break;
        default:
            break;
    }
    obj->state_depth -= 1;

    prev = obj->hit_cur;
    obj->hit_cur = 0;
    obj->hit_prev = prev;
    return NULL;
}

void StageScienceWing_Leaf_0020(void *node) {
    StageScienceFloatObj *obj = node;
    StageScienceModelNode *target_fig = obj->target_fig;
    StageScienceActorRef *actor_ref = obj->actor_ref;

    if (target_fig->type_id == 0U) {
        obj->callback(obj);
        return;
    }
    if ((actor_ref->pos.y + 4.0f) <= target_fig->pos.y) {
        CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
    }
}

void StageScienceWing_Math_0021(void *node, f32 unused_f) {
    StageScienceFloatObj *obj = node;
    StageScienceModelNode *fig = obj->figure;
    StageScienceModelNode *target_fig;
    f32 base_y;
    f32 sin_val;

    (void)unused_f;
    obj->step_y = 0.7f;
    if (obj->hit_cur == 1U) {
        f32 cur_y = obj->offset_y;
        if ((f64)cur_y < (f64)0.2f) {
            f32 diff = -1.8f - cur_y;
            f32 abs_diff = (-1.8f < cur_y) ? -diff : diff;
            obj->offset_y = (f32)((f64)cur_y - (((f64)obj->step_y * 0.5) * (f64)abs_diff));
        } else {
            obj->offset_y = cur_y - obj->step_y;
        }
        if (obj->offset_y <= -1.8f) {
            obj->offset_y = -1.8f;
        }
    } else {
        obj->offset_y += obj->step_y;
        if ((f64)obj->offset_y >= 0.0) {
            obj->offset_y = 0.0f;
        }
    }

    target_fig = obj->target_fig;
    if (target_fig->type_id == 0U) {
        obj->callback(obj);
        return;
    }
    base_y = (f32)((f64)target_fig->pos.y - 4.0);
    obj->bob_phase += 0x222U;
    sin_val = (f32)sins((u16)(obj->bob_phase & 0xFFFFU));
    fig->pos.y = ((sin_val / 32768.0f) * 0.8f) + (base_y + obj->offset_y);
    if (obj->hit_cur != obj->hit_prev) {
        StageScienceWing_Leaf_0022(obj);
        Archive_Math_0176(0x410, &fig->pos);
    }
}

void StageScienceWing_Leaf_0022(void *node) {
    StageScienceFloatObj *obj = node;
    StageScienceActorRef *actor_ref = obj->actor_ref;
    Vec3f pos;
    void *sprite;

    pos.x = actor_ref->pos.x;
    pos.y = (f32)((f64)obj->target_fig->pos.y + 1.0);
    pos.z = actor_ref->pos.z;
    sprite = UiSprite_Step_0114(0, 0x27, 0x27, &pos, 0, 0x20800000);
    if (sprite != NULL) {
        pos.x = 0.4f;
        pos.y = 0.4f;
        pos.z = 0.4f;
        UiSprite_Math_0138(sprite, &pos, 0x8000);
    }
}

s32 StageScienceWing_Step_0023(void *node, void *col_arg) {
    StageScienceFloatObj *obj = node;

    obj->hit_cur = 1U;
    WorldGen_Leaf_0157(obj->figure, col_arg, &obj->col_box);
    return 0;
}

s32 StageScienceWing_Step_0024(void *node) {
    StageScienceFloatObj *obj = node;

    WorldGen_Leaf_0125(obj);
    obj->saved_callback(obj);
    return 0;
}

void * StageScienceWing_Leaf_0025(void *node) {
    StageScienceSmokeObj *obj = node;
    u8 handler_id;

    obj->state_depth += 1;
    obj->state_stack[obj->state_depth].counter += 1;
    handler_id = obj->state_stack[obj->state_depth].handler_id;
    switch (handler_id) {
        case SMOKE_STATE_INIT:
            StageScienceWing_Step_0026(obj);
            break;
        case SMOKE_DISPATCH_SLOT_1:
            StageScienceWing_Step_0027(obj);
            break;
        case SMOKE_DISPATCH_SLOT_2:
            StageScienceWing_Leaf_0028(obj);
            break;
        case SMOKE_DISPATCH_SLOT_3:
            StageScienceWing_Leaf_0029(obj);
            break;
        case SMOKE_DISPATCH_SLOT_4:
            StageScienceWing_Leaf_0030(obj);
            break;
        case SMOKE_DISPATCH_SLOT_5: {
            s32 bits = 0;
            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            WorldDoor_Leaf_0004(bits);
            break;
        }
        default:
            break;
    }
    obj->state_depth -= 1;
    return NULL;
}

void StageScienceWing_Step_0026(void *node) {
    StageScienceSmokeObj *obj = node;
    StageScienceSmokeWork *work;
    StageScienceModelNode *fig;
    StageScienceSmokeEffect *effect;
    void *seg_ptr;
    s32 mtx;

    void *work_mem_ptr = NULL;

    work = CoreObj_Step_0067(obj, 0, 0x1C, 0);
    if (work == NULL) {
        obj->callback(obj);
        return;
    }
    memcpy(&work_mem_ptr, &gWorkMem_0320, sizeof(gWorkMem_0320) < sizeof(work_mem_ptr) ? sizeof(gWorkMem_0320) : sizeof(work_mem_ptr));
    fig = CoreObj_Math_0131(1, work_mem_ptr);
    obj->figure = fig;
    if (fig == NULL) {
        return;
    }
    seg_ptr = seg06_offset_to_ptr(sSmokeEmitterConfig.seg06_dlist_b);
    fig->type_id |= 0x200U;
    fig->work_buf = gWorkMem_0473;
    fig->flags |= 0x800U;
    fig->flags |= 0x100U;
    fig->dlist = seg_ptr;
    fig->anim_handle = WorldGen_Step_0104(seg_ptr, gWorkMem_0473, 1);
    effect = WorldGen_Step_0128(obj, &sSmokeEmitterConfig, 2);
    if (effect == NULL) {
        obj->callback(obj);
        return;
    }
    work->effect = effect;
    effect->color_r = 0x99U;
    effect->color_g = 0x99U;
    effect->color_b = 0x99U;
    effect->alpha_start = 0x80;
    effect->alpha_end = 0xFF;
    mtx = WorldGen_Math_0127(effect);
    fig->matrix_ptr = s32_to_ptr(mtx);
    WorldGen_Leaf_0036(obj, fig);
    WorldGen_Step_0123(obj);
    work->saved_callback = obj->callback;
    obj->callback = s32_fn_to_void_fn(StageScienceWing_Step_0032);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_stack[0], &obj->state_depth);
}
