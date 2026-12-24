/* Villa mirror room props: rose vase, reflection/mirror states, and shatter shards. */

#include "game_api.h"
#include "stages/stage_villa_mirror_core.h"

static const VillaMirrorModelEntry sVillaMirrorModels[2] = {
    { 0x06027620U, 0, 1, 0x0900U },
    { 0x06028DD8U, 0, 0, 0x0980U },
};

static void StageVillaMirror_SyncFigureColors(StageVillaMirrorVillaMirrorFigure *fig) {
    memcpy(&fig->color_18, &gGameState.state_field_2B0C, sizeof(u32));
    memcpy(&fig->color_24, &gGameState.state_field_007C, sizeof(u32));
}

static void *StageVillaMirror_SegHandle(u32 seg_addr) {
    void *handle = NULL;

    memcpy(&handle, &seg_addr, sizeof(seg_addr) < sizeof(handle) ? sizeof(seg_addr) : sizeof(handle));
    return handle;
}

void * StageVillaMirror_Leaf_0001(void *arg) {
    VillaMirrorObject *obj = arg;
    s16 depth = obj->state_depth + 1;
    u8 *slot = &obj->state_stack[depth * 2];

    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_ROSE_ROOT_INIT:
            StageVillaMirror_Math_0002(obj);
            break;
        case VILLA_ROSE_ROOT_UPDATE:
            StageVillaMirror_Leaf_0003(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageVillaMirror_Math_0002(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig;

    if ((CoreObj_Leaf_0106(gWorkMem_0431, 0x7B) != 0) || (gGameState.char_overlay_index == 2)) {
        obj->callback(obj);
        return;
    }

    fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    obj->figure = fig;
    WorldGen_Leaf_0036(obj, fig);

    fig->dl_offset = CVL_SEG06_OFF_003BB8;
    fig->flags2 |= 0x980U;
    fig->param_40 = gGameState.state_field_2B18;
    StageVillaMirror_SyncFigureColors(fig);

    obj->payload.rose.state = 0;
    obj->payload.rose.step_accum = 0;
    obj->payload.rose.step_vel = 0;
    obj->payload.rose.base_y = fig->pos.y;
    obj->payload.rose.vel.x = 0.0f;
    obj->payload.rose.vel.y = 0.0f;
    obj->payload.rose.vel.z = 0.0f;
    obj->phase = 0;

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageVillaMirror_Leaf_0003(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
    } else {
        s16 depth = obj->state_depth + 1;
        u8 *slot = &obj->state_stack[depth * 2];

        obj->state_depth = depth;
        slot[0]++;
        switch (slot[1]) {
            case VILLA_ROSE_PHASE_WAIT:
                StageVillaMirror_Leaf_0004(obj);
                break;
            case VILLA_ROSE_PHASE_TIPPING:
                StageVillaMirror_Leaf_0005(obj);
                break;
            case VILLA_ROSE_PHASE_FALLING:
                StageVillaMirror_Leaf_0006(obj);
                break;
            case VILLA_ROSE_PHASE_SETTLED:
                StageVillaMirror_Leaf_0007(obj);
                break;
            default:
                break;
        }
        obj->state_depth--;
    }

    if (obj->phase == -1) {
        fig->rot_z = 0x3A00;
        fig->pos.x = 38.0f;
        fig->pos.y = 90.0f;
        fig->pos.z = -74.0f;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 3);
    }
    return NULL;
}

void StageVillaMirror_Leaf_0004(void *arg) {
    VillaMirrorObject *obj = arg;

    if (obj->phase != 0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageVillaMirror_Leaf_0005(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;
    s32 angle = obj->payload.rose.step_accum >> 8;
    s32 vel;
    s32 accum;

    fig->rot_z = (s16)angle;
    fig->pos.y = (f32)(((1.0 - (coss((u16)(angle & 0xFFFF)) / 32768.0)) * 5.0) + obj->payload.rose.base_y);

    vel = obj->payload.rose.step_vel;
    if (vel < 0x111111) {
        vel += 0x136;
        obj->payload.rose.step_vel = vel;
    }

    accum = obj->payload.rose.step_accum + vel;
    obj->payload.rose.step_accum = accum;
    if (accum >= 0x280001) {
        obj->payload.rose.vel.z = 0.0f;
        obj->payload.rose.vel.y = 0.0f;
        obj->payload.rose.vel.x = 0.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void StageVillaMirror_Leaf_0006(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;
    s32 accum = obj->payload.rose.step_accum + obj->payload.rose.step_vel;

    obj->payload.rose.step_accum = accum;
    fig->rot_z = (s16)(accum >> 8);

    if ((f64)obj->payload.rose.vel.y < 0.666666666667) {
        obj->payload.rose.vel.x = (f32)(obj->payload.rose.vel.x + 0.00666666666667);
        obj->payload.rose.vel.y = (f32)(obj->payload.rose.vel.y + 0.025);
        obj->payload.rose.vel.z = (f32)(obj->payload.rose.vel.z + 0.00666666666667);
    }

    fig->pos.x -= obj->payload.rose.vel.x;
    fig->pos.y -= obj->payload.rose.vel.y;
    fig->pos.z -= obj->payload.rose.vel.z;

    if ((f64)fig->pos.y < 90.0) {
        fig->pos.y = 90.0f;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

s32 StageVillaMirror_Leaf_0007(void *arg) {
    VillaMirrorObject *obj = arg;

    obj->figure->rot_z = 0x3A00;
    return 0;
}

void * StageVillaMirror_Leaf_0008(void *arg) {
    VillaMirrorObject *obj = arg;
    s16 depth = obj->state_depth + 1;
    u8 *slot = &obj->state_stack[depth * 2];

    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_PROP_INIT:
            StageVillaMirror_Step_0009(obj);
            break;
        case VILLA_PROP_IDLE: {
            s32 bits = 0;

            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            StageVillaMirror_Leaf_0010(bits);
            break;
        }
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

s32 StageVillaMirror_Step_0009(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    u32 dl = CVL_SEG06_OFF_025528 | 0x40000000U;
    void **model_header;

    obj->figure = fig;
    WorldGen_Leaf_0036(obj, fig);

    fig->dl_offset = dl;
    fig->param_40 = gGameState.state_field_2B14;
    model_header = WorldGen_Leaf_0139(StageVillaMirror_SegHandle(dl), fig->param_40);

    if (gGameState.char_overlay_index == 2) {
        fig->state_28 = 0;
        fig->state_2A = 0;
    } else {
        fig->state_28 = 0;
        fig->state_2A = 1;
    }

    fig->flags2 |= 0x940U;
    StageVillaMirror_SyncFigureColors(fig);
    fig->anim_handle = WorldGen_Step_0104(model_header[0], fig->param_40, 8);

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    return WorldGen_Leaf_0039(obj);
}

void StageVillaMirror_Leaf_0010(s32 unused) {
    (void)unused;
}

void * StageVillaMirror_Leaf_0011(void *arg) {
    VillaMirrorObject *obj = arg;
    s16 depth = obj->state_depth + 1;
    u8 *slot = &obj->state_stack[depth * 2];

    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_DOOR_INIT:
            StageVillaMirror_Step_0012(obj);
            break;
        case VILLA_DOOR_SHOW:
            StageVillaMirror_Leaf_0013(obj);
            break;
        case VILLA_DOOR_UPDATE:
            StageVillaMirror_Leaf_0014(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageVillaMirror_Step_0012(void *arg) {
    VillaMirrorObject *obj = arg;
    VillaMirrorStageDesc *desc = obj->stage_desc;
    StageVillaMirrorVillaMirrorFigure *fig;
    u16 model_idx;
    const VillaMirrorModelEntry *entry;
    void *anim;
    VillaMirrorCallback prev_cb;
    VillaMirrorStepCallback step_cb;

    if (WorldGen_Leaf_0134(1) != 0) {
        obj->callback(obj);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319[0]);
    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->param_40 = gGameState.state_field_2B14;

    model_idx = desc->model_index;
    entry = &sVillaMirrorModels[model_idx];
    fig->state_28 = entry->state_28;
    fig->state_2A = entry->state_2A;
    fig->flags2 |= (u16)entry->flags;
    StageVillaMirror_SyncFigureColors(fig);
    obj->kind_flags |= 0x1000U;

    if (model_idx == 0) {
        u32 dl = sVillaMirrorModels[0].dl_offset | 0x40000000U;
        void **model_header;

        fig->dl_offset = dl;
        model_header = WorldGen_Leaf_0139(StageVillaMirror_SegHandle(dl), fig->param_40);
        anim = WorldGen_Step_0104(model_header[0], fig->param_40, 1);
    } else {
        u32 dl = entry->dl_offset;

        fig->dl_offset = dl;
        anim = WorldGen_Step_0104(StageVillaMirror_SegHandle(dl), fig->param_40, 1);
    }
    fig->anim_handle = anim;
    obj->anim_handle = anim;

    WorldGen_Step_0123(obj);
    prev_cb = obj->callback;
    obj->phase = 5;
    step_cb = StageVillaMirror_Step_0015;
    memcpy(&obj->callback, &step_cb, sizeof(obj->callback));
    obj->payload.saved_callback = prev_cb;

    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Leaf_0013(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;

    fig->flags |= 0x2000U;
    CoreMath_Step_0098(fig);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Leaf_0014(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;

    StageVillaMirror_SyncFigureColors(fig);
    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->callback(obj);
        return;
    }
    if (WorldGen_Leaf_0134(1) != 0) {
        obj->callback(obj);
    }
}

s32 StageVillaMirror_Step_0015(void *arg) {
    VillaMirrorObject *obj = arg;

    WorldGen_Leaf_0125(obj);
    obj->payload.saved_callback(obj);
    return 0;
}

void * StageVillaMirror_Leaf_0016(void *arg) {
    VillaMirrorObject *obj = arg;
    s16 depth = obj->state_depth + 1;
    u8 *slot = &obj->state_stack[depth * 2];

    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_MIRROR_ROOT_ALLOC:
            StageVillaMirror_Leaf_0017(obj);
            break;
        case VILLA_MIRROR_ROOT_INIT:
            StageVillaMirror_Math_0018(obj);
            break;
        case VILLA_MIRROR_ROOT_UPDATE:
            StageVillaMirror_Leaf_0019(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageVillaMirror_Leaf_0017(void *arg) {
    VillaMirrorObject *obj = arg;

    if (CoreObj_Step_0067(obj, 0, 0xC, 0) == NULL) {
        obj->callback(obj);
        return;
    }
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Math_0018(void *arg) {
    VillaMirrorObject *obj = arg;
    VillaMirrorEffectWork *effect = obj->payload.effect;
    StageVillaMirrorVillaMirrorFigure *fig = CoreObj_Math_0131(0x201, gWorkMem_0319[0]);
    void *anim;
    VillaMirrorVfxGroup *vfx;

    obj->figure = fig;
    WorldGen_Leaf_0036(obj, fig);

    fig->dl_offset = CVL_SEG06_OFF_029280;
    fig->flags2 |= 0x900U;
    fig->param_40 = gGameState.state_field_2B14;
    StageVillaMirror_SyncFigureColors(fig);
    obj->kind_flags |= 0x1000U;

    anim = WorldGen_Step_0104(StageVillaMirror_SegHandle(fig->dl_offset), fig->param_40, 8);
    fig->anim_handle = anim;
    obj->anim_handle = anim;

    vfx = GfxVfx_Step_0008(fig);
    if (vfx != NULL) {
        VillaMirrorStepCallback cb = StageVillaMirror_Leaf_0023;
        s32 idx;
        u16 masked_flags;

        effect->saved_callback = obj->callback;
        memcpy(&obj->callback, &cb, sizeof(obj->callback));
        effect->vfx_group = vfx;

        masked_flags = vfx->flags & 0xF9FFU;
        vfx->flags = masked_flags;
        vfx->mode = 1;
        vfx->flags = masked_flags | 0x400U;
        vfx->state = 1;
        vfx->scale_factor = 0x3E8;

        for (idx = 0; idx < 3; idx++) {
            VillaMirrorVfxBox *box = GfxVfx_Step_0010(fig, 1);

            GfxVfx_Leaf_0014(vfx, box, 2);
            box->rot_x = 0;
            box->rot_y = 0;
            box->rot_z = 0;
            box->offset_y = 0.0f;
            box->offset_z = 0.0f;
            box->half_w = 46.0f;
            box->half_h = 400.0f;
            box->scale_factor = 0x3E8;
            box->offset_x = (f32)((idx - 1) * 92.0);
        }
    }

    WorldGen_Leaf_0135(2);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void * StageVillaMirror_Leaf_0019(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;
    s16 depth;
    u8 *slot;

    StageVillaMirror_SyncFigureColors(fig);
    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        WorldGen_Leaf_0135(2);
        obj->callback(obj);
        return NULL;
    }

    depth = obj->state_depth + 1;
    slot = &obj->state_stack[depth * 2];
    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_MIRROR_ACTIVE_SHOW:
            StageVillaMirror_Leaf_0020(obj);
            break;
        case VILLA_MIRROR_ACTIVE_SHATTER:
            StageVillaMirror_Leaf_0021(obj);
            break;
        case VILLA_MIRROR_ACTIVE_IDLE: {
            s32 bits = 0;

            memcpy(&bits, &obj, sizeof(bits) < sizeof(obj) ? sizeof(bits) : sizeof(obj));
            StageVillaMirror_Leaf_0022(bits);
            break;
        }
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageVillaMirror_Leaf_0020(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;

    fig->flags |= 0x2000U;
    StageVillaMirror_SyncFigureColors(fig);
    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Leaf_0021(void *arg) {
    VillaMirrorObject *obj = arg;
    VillaMirrorStageDesc *desc = obj->stage_desc;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;
    VillaMirrorVfxGroup *vfx = obj->payload.effect->vfx_group;
    VillaMirrorShardData fallback_shard;
    VillaMirrorShardData *shard_data = &fallback_shard;
    s32 idx;

    if (vfx->active == 0) {
        return;
    }

    fallback_shard.pos.x = 0.0f;
    fallback_shard.pos.y = 0.0f;
    fallback_shard.pos.z = 0.0f;
    fallback_shard.scale_x = 0.0f;
    fallback_shard.scale_z = 0.0f;

    Archive_Math_0176(0x228U, &fig->pos);
    WorldGen_Leaf_0133(2);
    GfxVfx_Step_0051(vfx);

    fig->dl_offset = CVL_SEG06_OFF_02A7A0;
    fig->anim_handle = WorldGen_Step_0104(StageVillaMirror_SegHandle(CVL_SEG06_OFF_02A7A0), fig->param_40, 8);
    fig->flags &= 0xFDFFU;

    for (idx = 0; idx < 10; idx++) {
        VillaMirrorObject *shard = ObjectNode_CreateChild(obj, 0x1F8);
        Vec3f sprite_pos;
        void *sprite;

        if (shard != NULL) {
            s32 rand_x;
            s32 rand_z;
            f64 norm_x;
            f64 norm_z;

            shard_data = &shard->payload.shard;
            shard_data->pos.y = (f32)((f64)fig->pos.y + (((f32)idx / 10.0f) * 40.0));

            if (desc->model_index != 0) {
                shard_data->pos.x = (f32)((f64)fig->pos.x - 3.0);
                shard_data->pos.z = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 28.0) + fig->pos.z);
                shard_data->vel.z = 0.0f;
                shard_data->vel.x = 0.1f;
                shard_data->base_y = 90.0f;
            } else {
                shard_data->pos.x = (f32)(((CoreObj_Leaf_0102(0x4E20) - 0x2710) * 0.0001 * 28.0) + fig->pos.x);
                shard_data->vel.x = 0.0f;
                shard_data->pos.z = (f32)((f64)fig->pos.z - 3.0);
                shard_data->vel.z = 0.1f;
                shard_data->base_y = 100.0f;
            }

            rand_x = CoreObj_Leaf_0102(0x7FFF);
            norm_x = (rand_x < 0) ? ((f64)rand_x + 4294967296.0) : (f64)rand_x;
            shard_data->scale_x = (f32)(((norm_x / 65536.0) * 0.1) + 0.05);

            rand_z = CoreObj_Leaf_0102(0x7FFF);
            norm_z = (rand_z < 0) ? ((f64)rand_z + 4294967296.0) : (f64)rand_z;
            shard_data->scale_z = (f32)(((norm_z / 65536.0) * 0.1) + 0.05);

            shard_data->rot_x = (u16)(CoreObj_Leaf_0102(0x7FFF) & 0xC000);
            shard_data->rot_y = (s16)(fig->rot_y - 0x4000);
        }

        sprite_pos = shard_data->pos;
        sprite = UiSprite_Step_0113(0x1E, 0x1E, &sprite_pos, 0x20000000);
        if (sprite != NULL) {
            Vec3f sprite_scale;

            sprite_scale.x = (f32)(2.0 * shard_data->scale_x);
            sprite_scale.y = (f32)(2.0 * shard_data->scale_z);
            sprite_scale.z = 1.0f;
            UiSprite_Math_0138(sprite, &sprite_scale, 0x8000U);
        }
    }

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Leaf_0022(s32 unused) {
    (void)unused;
}

s32 StageVillaMirror_Leaf_0023(void *arg) {
    VillaMirrorObject *obj = arg;
    VillaMirrorEffectWork *effect = obj->payload.effect;

    Flags_SetHighBit16(effect->vfx_group);
    effect->saved_callback(obj);
    return 0;
}

void * StageVillaMirror_Leaf_0024(void *arg) {
    VillaMirrorObject *obj = arg;
    s16 depth = obj->state_depth + 1;
    u8 *slot = &obj->state_stack[depth * 2];

    obj->state_depth = depth;
    slot[0]++;
    switch (slot[1]) {
        case VILLA_SHARD_INIT:
            StageVillaMirror_Leaf_0025(obj);
            break;
        case VILLA_SHARD_FALL:
            StageVillaMirror_Leaf_0026(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageVillaMirror_Leaf_0025(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = CoreObj_Math_0131(0x210, gWorkMem_0319[0]);
    VillaMirrorShardData *shard_data;

    obj->figure = fig;
    if (fig == NULL) {
        obj->callback(obj);
        return;
    }

    fig->dl_offset = CVL_SEG06_OFF_025878;
    fig->flags2 |= 0x900U;
    memcpy(&fig->param_40, &gWorkMem_0473, sizeof(fig->param_40));

    shard_data = &obj->payload.shard;
    fig->pos.x = shard_data->pos.x;
    fig->pos.y = shard_data->pos.y;
    fig->pos.z = shard_data->pos.z;
    fig->rot_x = shard_data->rot_x;
    fig->rot_z = 0;
    fig->rot_y = shard_data->rot_y;
    fig->scale_x = shard_data->scale_x;
    fig->scale_z = shard_data->scale_z;
    shard_data->vel.y = 0.0f;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
}

void StageVillaMirror_Leaf_0026(void *arg) {
    VillaMirrorObject *obj = arg;
    StageVillaMirrorVillaMirrorFigure *fig = obj->figure;
    VillaMirrorShardData *shard_data = &obj->payload.shard;

    StageVillaMirror_SyncFigureColors(fig);

    if ((f64)shard_data->vel.y < 3.26666666667) {
        shard_data->vel.y = (f32)(shard_data->vel.y + 0.217777777778);
    }

    fig->pos.x -= shard_data->vel.x;
    fig->pos.z -= shard_data->vel.z;
    fig->pos.y -= shard_data->vel.y;

    if (fig->pos.y < shard_data->base_y) {
        void *sprite = UiSprite_Step_0113(0x1E, 0x1E, &fig->pos, 0x20000000);

        if (sprite != NULL) {
            Vec3f sprite_scale;

            sprite_scale.x = (f32)(2.0 * shard_data->scale_x);
            sprite_scale.y = (f32)(2.0 * shard_data->scale_z);
            sprite_scale.z = 1.0f;
            UiSprite_Math_0138(sprite, &sprite_scale, 0x8000U);
        }
        obj->callback(obj);
    }
}
