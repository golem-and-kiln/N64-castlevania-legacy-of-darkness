/* Dracula coffin lid/seal stage objects, destructible barrier effects, and cutscene triggers. */

#include "game_api.h"
#include "stages/stage_dracula_coffin_core.h"

static CoffinCutsceneState s_CoffinCutsceneState;

static void dispatch_coffin_state(s32 state_index, void *obj) {
    switch (state_index) {
        case COFFIN_STATE_COVER_INIT:
            StageDraculaCoffin_Math_0002(obj);
            break;
        case COFFIN_STATE_COVER_UPDATE:
            StageDraculaCoffin_Leaf_0003(obj);
            break;
        case COFFIN_STATE_COVER_DESTROY:
            StageDraculaCoffin_Leaf_0009(obj);
            break;
        case COFFIN_STATE_COVER_IDLE:
            StageDraculaCoffin_Leaf_0004(obj);
            break;
        case COFFIN_STATE_COVER_DROP:
            StageDraculaCoffin_Leaf_0005(obj);
            break;
        case COFFIN_STATE_COVER_WAIT:
            StageDraculaCoffin_Leaf_0006(obj);
            break;
        case COFFIN_STATE_COVER_SLIDE:
            StageDraculaCoffin_Leaf_0007(obj);
            break;
        case COFFIN_STATE_COVER_DONE: {
            s32 obj_bits = 0;

            memcpy(&obj_bits, &obj, sizeof(obj_bits) < sizeof(obj) ? sizeof(obj_bits) : sizeof(obj));
            StageDraculaCoffin_Leaf_0008(obj_bits);
            break;
        }
        case COFFIN_STATE_BARRIER_WAIT_FLAG:
            StageDraculaCoffin_Leaf_0012(obj);
            break;
        case COFFIN_STATE_BARRIER_INIT:
            StageDraculaCoffin_Math_0013(obj);
            break;
        case COFFIN_STATE_BARRIER_ARM:
            StageDraculaCoffin_Leaf_0014(obj);
            break;
        case COFFIN_STATE_BARRIER_HIT_CHECK:
            StageDraculaCoffin_Leaf_0015(obj);
            break;
        case COFFIN_STATE_BARRIER_FADE_OUT:
            StageDraculaCoffin_Leaf_0016(obj);
            break;
        default:
            break;
    }
}

static s16 read_workmem_s16(const u32 *word_ptr) {
    s16 value = 0;

    memcpy(&value, word_ptr, sizeof(value));
    return value;
}

static void *read_workmem_handle(const u32 *word_ptr) {
    void *handle = NULL;

    memcpy(&handle, word_ptr, sizeof(*word_ptr) < sizeof(handle) ? sizeof(*word_ptr) : sizeof(handle));
    return handle;
}

static void *seg_offset_to_ptr(u32 seg_offset) {
    void *ptr = NULL;

    memcpy(&ptr, &seg_offset, sizeof(seg_offset) < sizeof(ptr) ? sizeof(seg_offset) : sizeof(ptr));
    return ptr;
}

void *StageDraculaCoffin_Leaf_0001(void *obj) {
    CoffinCoverActor *actor = obj;

    actor->state_depth++;
    actor->state_stack[actor->state_depth].step_count++;
    dispatch_coffin_state(actor->state_stack[actor->state_depth].state_id, obj);
    actor->state_depth--;
    return NULL;
}

void *StageDraculaCoffin_Math_0002(void *obj) {
    CoffinCoverActor *actor = obj;
    CoffinModelNode *model;

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    if (model == NULL) {
        actor->callback(actor);
        return NULL;
    }

    WorldGen_Leaf_0036(actor, model);
    model->dlist_seg_addr = seg_offset_to_ptr(CVL_SEG06_OFF_007AF8);
    model->flags |= 0x800U;
    model->param_40 = gGameState.state_field_2B14;
    memcpy(model->color_18, &gGameState.state_field_2B0C, 4);
    memcpy(model->color_24, &gGameState.state_field_007C, 4);
    actor->flags |= 0x1000U;

    actor->col_result = WorldGen_Step_0103(model->dlist_seg_addr, model->param_40);
    model->col_data = WorldGen_Step_0104(model->dlist_seg_addr, model->param_40, 1);
    actor->phase_flag = 0;
    actor->base_y = model->pos.y;
    actor->base_z = model->pos.z;

    if (WorldGen_Step_0123(actor) != 0) {
        actor->callback(actor);
        return NULL;
    }

    actor->saved_callback = actor->callback;
    actor->callback = StageDraculaCoffin_Step_0010;
    WorldGen_Leaf_0039(actor);

    if ((CoreObj_Leaf_0106(gWorkMem_0431, 0x18D) != 0) || (read_workmem_s16(&gWorkMem_0435) == 3)) {
        model->pos.y = (f32)((f64)actor->base_y - 5.0);
        model->pos.z = (f32)((f64)actor->base_z + 20.0);
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 4);
    } else {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }

    actor->state_stack[actor->state_depth].step_count++;
    dispatch_coffin_state(actor->state_stack[actor->state_depth].state_id, actor);
    return NULL;
}

void *StageDraculaCoffin_Leaf_0003(void *obj) {
    CoffinCoverActor *actor = obj;
    CoffinModelNode *model = actor->model;

    if (actor->phase_flag == -1) {
        actor->phase_flag = 0;
        model->pos.y = (f32)((f64)actor->base_y - 5.0);
        model->pos.z = (f32)((f64)actor->base_z + 20.0);
        CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 4);
    }

    memcpy(model->color_18, &gGameState.state_field_2B0C, 4);
    memcpy(model->color_24, &gGameState.state_field_007C, 4);

    actor->state_depth++;
    actor->state_stack[actor->state_depth].step_count++;
    dispatch_coffin_state(3 + actor->state_stack[actor->state_depth].state_id, actor);
    actor->state_depth--;
    return NULL;
}

void StageDraculaCoffin_Leaf_0004(void *obj) {
    CoffinCoverActor *actor = obj;

    if (actor->phase_flag == 2) {
        actor->phase_flag = 0;
        actor->offset = 0.0f;
        actor->velocity = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageDraculaCoffin_Leaf_0005(void *obj) {
    CoffinCoverActor *actor = obj;
    CoffinModelNode *model = actor->model;

    if ((f64)actor->velocity > -0.08) {
        actor->velocity = (f32)((f64)actor->velocity + -0.00266666666667);
    }

    actor->offset += actor->velocity;
    if ((f64)actor->offset < -5.0) {
        actor->velocity = 0.0f;
        actor->offset = 0.0f;
        model->pos.y = (f32)((f64)actor->base_y - 5.0);
        actor->timer = 9;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    model->pos.y = actor->base_y + actor->offset;
}

void StageDraculaCoffin_Leaf_0006(void *obj) {
    CoffinCoverActor *actor = obj;

    actor->timer--;
    if (actor->timer == 0) {
        actor->velocity = 0.0f;
        actor->offset = 0.0f;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }
}

void StageDraculaCoffin_Leaf_0007(void *obj) {
    CoffinCoverActor *actor = obj;
    CoffinModelNode *model = actor->model;

    if ((f64)actor->velocity < 0.193333333333) {
        actor->velocity = (f32)((f64)actor->velocity + 0.00644444444444);
    }

    actor->offset += actor->velocity;
    if ((f64)actor->offset > 20.0) {
        model->pos.z = (f32)((f64)actor->base_z + 20.0);
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return;
    }

    model->pos.z = actor->base_z + actor->offset;
}

void StageDraculaCoffin_Leaf_0008(s32 unused) {
    (void)unused;
}

void StageDraculaCoffin_Leaf_0009(void *obj) {
    CoffinCoverActor *actor = obj;

    actor->callback(actor);
}

s32 StageDraculaCoffin_Step_0010(void *obj) {
    CoffinCoverActor *actor = obj;

    WorldGen_Leaf_0125(actor);
    actor->saved_callback(actor);
    return 0;
}

void *StageDraculaCoffin_Leaf_0011(void *obj) {
    CoffinBarrierActor *actor = obj;

    actor->state_depth++;
    actor->state_stack[actor->state_depth].step_count++;
    dispatch_coffin_state(8 + actor->state_stack[actor->state_depth].state_id, actor);
    actor->state_depth--;
    return NULL;
}

void StageDraculaCoffin_Leaf_0012(void *obj) {
    CoffinBarrierActor *actor = obj;

    if (CoreObj_Step_0067(actor, 0, 0x10U, 0) == NULL) {
        actor->callback(actor);
        return;
    }

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

void StageDraculaCoffin_Math_0013(void *obj) {
    CoffinBarrierActor *actor = obj;
    CoffinBarrierWork *work = actor->work;
    CoffinModelNode *model;
    CoffinVfxNode *vfx;
    void *col_data;
    s16 stage_flag;

    stage_flag = read_workmem_s16(&gWorkMem_0435);
    if ((CoreObj_Leaf_0106(gWorkMem_0431, 0x198) != 0) || (stage_flag == 3)) {
        actor->callback(actor);
        return;
    }

    model = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    actor->model = model;
    WorldGen_Leaf_0036(actor, model);

    memcpy(&model->param_40, &gWorkMem_0473, sizeof(model->param_40));
    model->phys_addr = osVirtualToPhysical(gStaticData_1414);
    model->dlist_seg_addr = seg_offset_to_ptr(CVL_SEG06_OFF_007918);
    model->flags |= 0x900U;
    memcpy(model->color_18, &gGameState.state_field_2B0C, 4);
    memcpy(model->color_24, &gGameState.state_field_007C, 4);
    actor->flags |= 0x1800U;

    col_data = WorldGen_Step_0104(model->dlist_seg_addr, model->param_40, 1);
    model->col_data = col_data;
    actor->col_result = col_data;
    WorldGen_Step_0123(actor);

    vfx = GfxVfx_Step_0012(model, 1, 0x200);
    if (vfx != NULL) {
        work->vfx_node = vfx;
        vfx->hit_flags = (vfx->hit_flags & 0xF9FFU) | 0x400U;
        vfx->hit_state = 1;
        vfx->active = 1;
        vfx->param_4E = 0x4000;
        vfx->param_50 = 0x4000;
        vfx->hp = 0x3E8;
        vfx->bounds_54 = -250.0f;
        vfx->bounds_58 = -50.0f;
        vfx->bounds_60 = 80.0f;
        vfx->bounds_5C = 0.0f;
        vfx->bounds_64 = 500.0f;
    }

    work->saved_callback = actor->callback;
    actor->callback = StageDraculaCoffin_Step_0017;
    if (stage_flag == 2) {
        work->vfx_node->flags &= 0xFDFFU;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    } else {
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 3);
    }

    WorldGen_Leaf_0039(actor);
}

s32 StageDraculaCoffin_Leaf_0014(void *obj) {
    CoffinBarrierActor *actor = obj;
    CoffinBarrierWork *work = actor->work;

    if (read_workmem_s16(&gWorkMem_0481) == 0) {
        work->vfx_node->flags |= 0x200U;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        return 0;
    }

    work->vfx_node->flags &= 0xFDFFU;
    return 0;
}

void StageDraculaCoffin_Leaf_0015(void *obj) {
    CoffinBarrierActor *actor = obj;
    CoffinBarrierWork *work = actor->work;
    CoffinModelNode *model = actor->model;
    CoffinVfxNode *vfx = work->vfx_node;
    s32 i;

    if (vfx->hit_active == 0) {
        return;
    }

    vfx->hp -= vfx->damage;
    GfxVfx_Step_0051(vfx);
    if (vfx->hp > 0) {
        return;
    }

    work->vfx_node->flags &= 0xFDFFU;
    Archive_Math_0176(0x153U, &model->pos);

    for (i = 0; i < 10; i++) {
        Vec3f spawn_pos;
        void *sprite;

        spawn_pos.x = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 25.0) + (f64)model->pos.x);
        spawn_pos.y = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 10.0) + (f64)model->pos.y);
        spawn_pos.z = (f32)(((f64)(CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 10.0) + (f64)model->pos.z);

        sprite = UiSprite_Step_0113(0x1E, 0x1E, &spawn_pos, 0x20000000);
        if (sprite != NULL) {
            f32 scale_val = (f32)(((f64)(u32)CoreObj_Leaf_0102(0x2710) * 0.0001 * 0.5) + 0.3);
            Vec3f scale;

            scale.x = scale_val;
            scale.y = scale_val;
            scale.z = scale_val;
            UiSprite_Math_0138(sprite, &scale, 0x8000U);
            UiSprite_Step_0152(sprite, StageDraculaCoffin_Leaf_0018);
        }
    }

    model->phys_addr = osVirtualToPhysical(gStaticData_1415);
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
}

s32 StageDraculaCoffin_Leaf_0016(void *obj) {
    CoffinBarrierActor *actor = obj;
    CoffinBarrierWork *work = actor->work;
    CoffinModelNode *model = actor->model;

    model->color_18[3] = (u8)(work->timer >> 8);
    model->pos.y = (f32)((f64)model->pos.y - 0.5);

    if (work->timer >= 0x3D) {
        if (gGameState.char_overlay_index == 2) {
            gGameState.state_field_2BC8 = 0x35;
            Bitset_SetBit(gWorkMem_0431, 0x18D);
        } else {
            gGameState.state_field_2BC8 = 0x33;
        }
        Bitset_SetBit(gWorkMem_0431, 0x198);
        actor->callback(actor);
    }

    work->timer++;
    return 0;
}

s32 StageDraculaCoffin_Step_0017(void *obj) {
    CoffinBarrierActor *actor = obj;
    CoffinBarrierWork *work = actor->work;

    if (work != NULL) {
        Flags_SetHighBit16(work->vfx_node);
    }

    WorldGen_Leaf_0125(actor);
    work->saved_callback(actor);
    return 0;
}

void *StageDraculaCoffin_Leaf_0018(void *sprite) {
    Vec3f velocity;

    velocity.x = 0.0f;
    velocity.y = -1.0f;
    velocity.z = 0.0f;
    return UiSprite_Math_0136(sprite, &velocity, 0x4000U);
}

void StageDraculaCoffin_Step_0019(s16 event_id) {
    void *player = read_workmem_handle(&gWorkMem_0490);

    PlayerCore_Leaf_0109(player);
    PlayerCore_Leaf_0088(player, 0x13);

    s_CoffinCutsceneState.state = 4;
    s_CoffinCutsceneState.target_id = 0x27;
    s_CoffinCutsceneState.param_18 = 0;
    s_CoffinCutsceneState.param_1C = 0;
    s_CoffinCutsceneState.event_id = event_id;
}

s32 StageDraculaCoffin_Step_0020(void) {
    return PlayerCore_Step_0110(read_workmem_handle(&gWorkMem_0490));
}
