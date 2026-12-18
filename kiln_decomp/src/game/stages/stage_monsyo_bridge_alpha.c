/*
 * Monsyo Bridge stage interactables: breakable props, rising gate/lift,
 * and destructible stone pillar state machines with VFX and item drops.
 */

#include <string.h>
#include "game_api.h"
#include "stages/stage_monsyo_bridge_alpha.h"

static const StageSpawnParams sBreakableEffectTemplate = {
    0x0000U,
    0,
    { 0.0f, 0.0f, 0.0f },
    0x0027U,
    0x0000U,
    3,
    0x0003U,
    0x0033U,
    0x0000U,
    0x00000000U
};

static const StageDropEntry sBreakableDropTable[9] = {
    { 0x0000U, 0x0014U, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x001CU, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x001BU, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x0010U, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x0015U, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x001DU, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x0007U, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x000EU, 0, 0x4001U, 0x0000U },
    { 0x0000U, 0x0008U, 0, 0x4001U, 0x0000U }
};

static void StageMonsyoBridge_SyncFigureColors(StageFigure *fig) {
    fig->prim_color.r = gGameState.state_field_2B0C;
    fig->prim_color.g = gGameState.state_field_2B0D;
    fig->prim_color.b = gGameState.state_field_2B0E;
    fig->prim_color.a = gGameState.pad_gs_2B0F[0];
    fig->env_color.r = gGameState.state_field_007C;
    fig->env_color.g = gGameState.state_field_007D;
    fig->env_color.b = gGameState.state_field_007E;
    fig->env_color.a = gGameState.state_field_007F;
}

static f32 StageMonsyoBridge_GetFrameRate(void) {
    f32 frame_rate = 0.0f;

    memcpy(&frame_rate, &gGameState.state_field_0008, sizeof(frame_rate));
    return frame_rate;
}

static void StageMonsyoBridge_SpawnDropEntry(
    StageBaseObj *obj,
    StageFigure *fig,
    StageBreakableWork *work,
    const StageDropEntry *entry,
    f32 radius
) {
    u16 angle;
    Vec3f drop_pos;

    if (entry->item_id == 0U) {
        return;
    }

    angle = (u16)(fig->rot.y - 0x4000);
    drop_pos.x = (((f32)coss(angle) / 32768.0f) * radius) + fig->pos.x;
    drop_pos.y = fig->pos.y;
    drop_pos.z = fig->pos.z - (((f32)sins(angle) / 32768.0f) * radius);
    WorldMech_Math_0103(obj, &drop_pos, entry->item_id, entry->item_flags, entry->item_param);
    work->spawned_child = NULL;
}

s32 StageMonsyoBridge_Step_0027(void *node) {
    StageCleanupObj *obj = node;

    WorldGen_Leaf_0125(obj);
    return obj->prev_destroy_fn(obj);
}

s32 StageMonsyoBridge_Leaf_0028(void *src_node, void *dst_node, s32 unused_a2, s32 unused_a3) {
    StageFigure *src = src_node;
    StageFigure *dst = dst_node;
    u16 angle = (u16)src->rot.x;
    f32 next_y;
    f32 next_z;
    s32 target_angle;

    (void)unused_a2;
    (void)unused_a3;

    next_y = (f32)((f64)src->pos.y - (((f64)(f32)sins(angle) / 32768.0) * 195.0));
    next_z = (f32)((((f64)(f32)coss(angle) / 32768.0) * 195.0) + (f64)src->pos.z);
    target_angle = CoreObj_Leaf_0110(
        (s32)((215.0 - (f64)next_y) * 65536.0),
        (s32)(((f64)next_z - (-1960.0)) * 65536.0)
    );
    dst->pos.x = src->pos.x;
    dst->rot.x = (s16)target_angle;
    dst->pos.z = next_z;
    dst->pos.y = next_y;
    return target_angle;
}

void *StageMonsyoBridge_Leaf_0029(void *node) {
    StageBaseObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    void *result = NULL;

    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_BREAKABLE_STATE_ALLOC:
            StageMonsyoBridge_Leaf_0030(obj);
            break;
        case STAGE_BREAKABLE_STATE_INIT:
            StageMonsyoBridge_Math_0031(obj);
            break;
        case STAGE_BREAKABLE_STATE_UPDATE:
            result = StageMonsyoBridge_Leaf_0032(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return result;
}

void StageMonsyoBridge_Leaf_0030(void *node) {
    StageBaseObj *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x1C, 0) == NULL) {
        obj->destroy_fn(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void StageMonsyoBridge_Math_0031(void *node) {
    StageBaseObj *obj = node;
    StageBreakableWork *work = obj->work;
    StageFigure *fig;
    StageHitbox *hitbox;
    void *dl_ptr = NULL;
    void *col_handle;

    work->child_params = CoreObj_Step_0067(obj, 0, 0x20, 2);
    if (work->child_params == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->dl_addr = CVL_SEG06_OFF_0350D8;
    fig->seg_base = gWorkMem_0473;
    fig->phys_mat_addr = osVirtualToPhysical(&gStaticData_1414);
    fig->render_flags |= 0x0900U;
    StageMonsyoBridge_SyncFigureColors(fig);
    obj->flags |= 0x1000U;

    memcpy(&dl_ptr, &fig->dl_addr, sizeof(fig->dl_addr) < sizeof(dl_ptr) ? sizeof(fig->dl_addr) : sizeof(dl_ptr));
    col_handle = WorldGen_Step_0104(dl_ptr, (s32)fig->seg_base, 1);
    fig->collision_handle = col_handle;
    obj->collision_handle = col_handle;
    WorldGen_Step_0123(obj);

    hitbox = GfxVfx_Step_0012(fig, 1, 0x200);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        hitbox->attr_flags = (u16)((hitbox->attr_flags & 0xF9FFU) | 0x0400U);
        hitbox->hit_type = 1;
        hitbox->active = 1;
        hitbox->yaw_offset = 0x4000;
        hitbox->max_hp = 1000;
        hitbox->bounds_min_x = 10.0f;
        hitbox->bounds_min_y = -60.0f;
        hitbox->bounds_max_x = 30.0f;
        hitbox->bounds_offset_y = 0.0f;
        hitbox->bounds_max_z = 240.0f;
    }

    work->prev_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageMonsyoBridge_Step_0037;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void *StageMonsyoBridge_Leaf_0032(void *node) {
    StageBaseObj *obj = node;
    s16 depth;

    if (WorldGen_Step_0034(obj, &obj->figure->pos) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_BREAKABLE_SUB_WAIT_HIT:
            StageMonsyoBridge_Math_0033(obj);
            break;
        case STAGE_BREAKABLE_SUB_FADE_FALL:
            StageMonsyoBridge_Math_0035(obj);
            break;
        case STAGE_BREAKABLE_SUB_DONE:
            StageMonsyoBridge_Leaf_0036(0);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Math_0033(void *node) {
    StageBaseObj *obj = node;
    StageFigure *fig = obj->figure;
    StageBreakableWork *work = obj->work;
    StageSpawnParams *params = obj->spawn_params;
    StageHitbox *hitbox = work->hitbox;
    s32 i;
    s32 should_drop;

    StageMonsyoBridge_SyncFigureColors(fig);
    if (hitbox->hit_flag == 0) {
        return;
    }

    Archive_Math_0176(0x145, &fig->pos);
    GfxVfx_Step_0051(hitbox);
    work->fade_alpha = 0xFFFF;
    work->hitbox->flags &= 0xF9FFU;

    for (i = 0; i < 8; i++) {
        f32 offset_side = (f32)((((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 3.0) - 2.0);
        f32 offset_fwd = (f32)((((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 12.0) + 3.5);
        f32 sin_yaw = (f32)((f64)(f32)sins((u16)fig->rot.y) / 32768.0);
        f32 cos_yaw = (f32)((f64)(f32)coss((u16)fig->rot.y) / 32768.0);
        Vec3f vfx_pos;
        void *vfx;

        vfx_pos.x = fig->pos.x + (offset_side * cos_yaw) + (offset_fwd * sin_yaw);
        vfx_pos.y = fig->pos.y;
        vfx_pos.z = (fig->pos.z - (offset_side * sin_yaw)) + (offset_fwd * cos_yaw);
        vfx = UiSprite_Step_0113(0x1A, 0x1A, &vfx_pos, 0x20000000);
        if (vfx != NULL) {
            u32 rand_val = (u32)CoreObj_Leaf_0102(0x7FFF);
            f32 scale_val = (f32)(((f64)(f32)((f64)rand_val / 65536.0) * 0.1) + 0.1);
            Vec3f vfx_scale;

            vfx_scale.x = scale_val;
            vfx_scale.y = scale_val;
            vfx_scale.z = scale_val;
            UiSprite_Math_0138(vfx, &vfx_scale, 0x8000);
            UiSprite_Step_0152(vfx, StageMonsyoBridge_Leaf_0097);
        }
    }

    fig->phys_mat_addr = osVirtualToPhysical(&gStaticData_1415);

    should_drop = 0;
    if ((CoreObj_Leaf_0102(5) == 0) && (StageMonsyoBridge_Leaf_0034(obj, 0) == 0)) {
        should_drop = 1;
    } else if (
        (params->variant == 0U) &&
        ((gWorkMem_0432 & 0x40U) == 0U) &&
        (StageMonsyoBridge_Leaf_0034(obj, 0) == 0)
    ) {
        should_drop = 1;
    }

    if (should_drop != 0) {
        if ((params->variant == 0U) && ((gWorkMem_0432 & 0x10U) != 0U)) {
            for (i = 0; i < 2; i++) {
                s32 drop_idx = CoreObj_Leaf_0102(0) & 7;
                StageMonsyoBridge_SpawnDropEntry(
                    obj, fig, work, &sBreakableDropTable[drop_idx], (f32)(i * 5)
                );
            }
            StageMonsyoBridge_SpawnDropEntry(obj, fig, work, &sBreakableDropTable[8], 10.0f);
        } else if ((params->variant == 0U) && ((gWorkMem_0432 & 0x20U) != 0U)) {
            for (i = 0; i < 2; i++) {
                s32 drop_idx = CoreObj_Leaf_0102(0) & 7;
                StageMonsyoBridge_SpawnDropEntry(
                    obj, fig, work, &sBreakableDropTable[drop_idx], (f32)(i * 5)
                );
            }
            StageMonsyoBridge_SpawnDropEntry(obj, fig, work, &sBreakableDropTable[6], 10.0f);
        } else {
            for (i = 0; i < 3; i++) {
                s32 drop_idx = CoreObj_Leaf_0102(0) & 7;
                StageMonsyoBridge_SpawnDropEntry(
                    obj, fig, work, &sBreakableDropTable[drop_idx], (f32)(i * 5)
                );
            }
        }
        StageMonsyoBridge_Leaf_0034(obj, 1);
    } else {
        void *parent_node = NULL;
        StageBaseObj *spawned;

        memcpy(&parent_node, &gWorkMem_0455, sizeof(gWorkMem_0455) < sizeof(parent_node) ? sizeof(gWorkMem_0455) : sizeof(parent_node));
        spawned = ObjectNode_CreateChild(parent_node, 0x20E4);
        work->spawned_child = spawned;
        if (spawned != NULL) {
            StageSpawnParams *child_params = CoreObj_Step_0067(spawned, 0, 0x20, 0xF);
            if (child_params == NULL) {
                spawned->destroy_fn(spawned);
            } else {
                child_params->variant = 0x10U;
                child_params->pos.x = (f32)(((f64)((f32)sins(params->rot_y) / 32768.0f) * 8.5) + (f64)fig->pos.x);
                child_params->pos.y = (f32)((f64)fig->pos.y - 10.0);
                child_params->rot_x = 0;
                child_params->pos.z = (f32)(((f64)((f32)coss(params->rot_y) / 32768.0f) * 8.5) + (f64)fig->pos.z);
                child_params->flags = 0;
                child_params->rot_y = (u16)(params->rot_y + 0x4000U);
                spawned->spawn_params = child_params;
            }
        }
    }

    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

s32 StageMonsyoBridge_Leaf_0034(void *node, s32 op) {
    StageBaseObj *obj = node;
    StageSpawnParams *params = obj->spawn_params;
    s16 op_mode = (s16)op;
    s32 bit_index;
    s32 bit_val;

    switch (params->variant) {
        case STAGE_BREAKABLE_VARIANT_0:
            bit_index = 0x10;
            break;
        case STAGE_BREAKABLE_VARIANT_1:
            bit_index = 0x11;
            break;
        case STAGE_BREAKABLE_VARIANT_2:
            bit_index = 0x12;
            break;
        case STAGE_BREAKABLE_VARIANT_3:
            bit_index = 0x13;
            break;
        case STAGE_BREAKABLE_VARIANT_4:
            bit_index = 0x14;
            break;
        default:
            bit_index = 0x10;
            break;
    }

    if (op_mode == 1) {
        Bitset_SetBit(&gWorkMem_0431, bit_index);
        return 1;
    }
    if (op_mode == 2) {
        Bitset_ClearBit(&gWorkMem_0431, bit_index);
        return 1;
    }

    bit_val = 0;
    if (bit_index != 0) {
        bit_val = CoreObj_Leaf_0106(&gWorkMem_0431, bit_index);
    }
    return (bit_val != 0) ? 1 : 0;
}

void StageMonsyoBridge_Math_0035(void *node) {
    StageBaseObj *obj = node;
    StageBreakableWork *work = obj->work;
    StageSpawnParams *params = obj->spawn_params;
    StageFigure *fig = obj->figure;
    f32 frame_rate = StageMonsyoBridge_GetFrameRate();
    s32 next_alpha;

    next_alpha = (s32)((f32)work->fade_alpha - (65535.0f / (frame_rate * 1.0f)));
    work->fade_alpha = next_alpha;
    if (next_alpha < 0) {
        StageBaseObj *effect_obj;

        fig->flags |= CVL_FLAG_HIGH_BIT16;
        WorldGen_Leaf_0125(obj);
        effect_obj = ObjectNode_CreateChild(obj, 0x27);
        if (effect_obj != NULL) {
            *work->child_params = sBreakableEffectTemplate;
            work->child_params->pos = params->pos;
            effect_obj->spawn_params = work->child_params;
        }
        if (work->spawned_child != NULL) {
            GfxVfx_Step_0071();
        }
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        return;
    }

    {
        f64 rate_d = (f64)frame_rate;

        work->fall_speed = (f32)((f64)work->fall_speed + ((10.0 / rate_d) / rate_d));
        fig->pos.y -= work->fall_speed;
        fig->prim_color.a = (u8)(work->fade_alpha >> 8);
    }
}

void StageMonsyoBridge_Leaf_0036(s32 unused) {
    (void)unused;
}

s32 StageMonsyoBridge_Step_0037(void *node) {
    StageBaseObj *obj = node;
    StageBreakableWork *work = obj->work;

    Flags_SetHighBit16(work->hitbox);
    WorldGen_Leaf_0125(obj);
    return work->prev_destroy_fn(obj);
}

void *StageMonsyoBridge_Leaf_0038(void *node) {
    StageLiftObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);

    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_LIFT_STATE_INIT:
            StageMonsyoBridge_Math_0039(obj);
            break;
        case STAGE_LIFT_STATE_IDLE:
            StageMonsyoBridge_Leaf_0040(obj);
            break;
        case STAGE_LIFT_STATE_RISE:
            StageMonsyoBridge_Leaf_0041(obj);
            break;
        case STAGE_LIFT_STATE_ACTIVE:
            StageMonsyoBridge_Leaf_0042(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Math_0039(void *node) {
    StageLiftObj *obj = node;
    StageFigure *fig = CoreObj_Math_0131(1, gWorkMem_0319);

    WorldGen_Leaf_0036(obj, fig);
    fig->dl_addr = CVL_SEG06_OFF_02CD20;
    fig->render_flags |= 0x0900U;
    fig->seg_base = (u32)gGameState.state_field_2B14;
    StageMonsyoBridge_SyncFigureColors(fig);

    obj->lift_state = 1;
    obj->figure = fig;
    obj->rise_speed = 0.0f;
    obj->target_y = (f32)((f64)fig->pos.y + 50.0);
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void StageMonsyoBridge_Leaf_0040(void *node) {
    StageLiftObj *obj = node;
    StageFigure *fig = obj->figure;

    StageMonsyoBridge_SyncFigureColors(fig);
    if ((obj->lift_state == 2) || (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15) != 0)) {
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
    }
}

void StageMonsyoBridge_Leaf_0041(void *node) {
    StageLiftObj *obj = node;
    StageFigure *fig = obj->figure;
    f64 rate_d;
    f64 cur_speed;

    StageMonsyoBridge_SyncFigureColors(fig);
    fig->pos.y += obj->rise_speed;
    if ((obj->target_y < fig->pos.y) || (CoreObj_Leaf_0106(&gWorkMem_0431, 0x15) != 0)) {
        fig->pos.y = obj->target_y;
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        return;
    }

    rate_d = (f64)StageMonsyoBridge_GetFrameRate();
    cur_speed = (f64)obj->rise_speed;
    if (cur_speed < (50.0 / (2.5 * rate_d))) {
        obj->rise_speed = (f32)(cur_speed + (0.5 / rate_d));
    }
}

void StageMonsyoBridge_Leaf_0042(void *node) {
    StageLiftObj *obj = node;
    StageFigure *fig = obj->figure;

    StageMonsyoBridge_SyncFigureColors(fig);
    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_fn(obj);
    }
}

void *StageMonsyoBridge_Leaf_0043(void *node) {
    StageBaseObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    void *result = NULL;

    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_PILLAR_STATE_ALLOC:
            StageMonsyoBridge_Leaf_0044(obj);
            break;
        case STAGE_PILLAR_STATE_INIT:
            StageMonsyoBridge_Math_0045(obj);
            break;
        case STAGE_PILLAR_STATE_UPDATE:
            result = StageMonsyoBridge_Leaf_0046(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return result;
}

void StageMonsyoBridge_Leaf_0044(void *node) {
    StageBaseObj *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x18, 0) == NULL) {
        obj->destroy_fn(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void StageMonsyoBridge_Math_0045(void *node) {
    StageBaseObj *obj = node;
    StagePillarWork *work = obj->work;
    StageFigure *fig;
    StageHitbox *hitbox;
    void *dl_ptr = NULL;
    void *col_handle;

    if (CoreObj_Leaf_0106(&gWorkMem_0431, 0xF) != 0) {
        obj->destroy_fn(obj);
        return;
    }

    fig = CoreObj_Math_0131(1, gWorkMem_0319);
    obj->figure = fig;
    if (fig == NULL) {
        obj->destroy_fn(obj);
        return;
    }

    WorldGen_Leaf_0036(obj, fig);
    fig->dl_addr = CVL_SEG06_OFF_02DB20;
    fig->seg_base = gWorkMem_0473;
    fig->phys_mat_addr = osVirtualToPhysical(&gStaticData_1414);
    fig->render_flags |= 0x0900U;
    StageMonsyoBridge_SyncFigureColors(fig);
    obj->flags |= 0x1000U;

    memcpy(&dl_ptr, &fig->dl_addr, sizeof(fig->dl_addr) < sizeof(dl_ptr) ? sizeof(fig->dl_addr) : sizeof(dl_ptr));
    col_handle = WorldGen_Step_0104(dl_ptr, (s32)fig->seg_base, 8);
    fig->collision_handle = col_handle;
    obj->collision_handle = col_handle;

    hitbox = GfxVfx_Step_0012(fig, 1, 0x200);
    if (hitbox != NULL) {
        work->hitbox = hitbox;
        hitbox->attr_flags = (u16)((hitbox->attr_flags & 0xF9FFU) | 0x0400U);
        hitbox->hit_type = 1;
        hitbox->active = 1;
        hitbox->yaw_offset = 0;
        hitbox->max_hp = 1000;
        hitbox->bounds_min_x = -10.0f;
        hitbox->bounds_min_y = 10.0f;
        hitbox->bounds_max_x = 80.0f;
        hitbox->bounds_offset_y = 0.0f;
        hitbox->bounds_max_z = 300.0f;
    }

    work->prev_destroy_fn = obj->destroy_fn;
    obj->destroy_fn = StageMonsyoBridge_Leaf_0050;
    WorldGen_Leaf_0039(obj);
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void *StageMonsyoBridge_Leaf_0046(void *node) {
    StageBaseObj *obj = node;
    StageFigure *fig = obj->figure;
    s16 depth;

    if (WorldGen_Step_0034(obj, &fig->pos) != 0) {
        obj->destroy_fn(obj);
        return NULL;
    }

    StageMonsyoBridge_SyncFigureColors(fig);
    depth = (s16)(obj->state_depth + 1);
    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_PILLAR_SUB_WAIT_HIT:
            StageMonsyoBridge_Leaf_0047(obj);
            break;
        case STAGE_PILLAR_SUB_FADE_FALL:
            StageMonsyoBridge_Leaf_0048(obj);
            break;
        case STAGE_PILLAR_SUB_DONE:
            StageMonsyoBridge_Leaf_0049(0);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return NULL;
}

void StageMonsyoBridge_Leaf_0047(void *node) {
    StageBaseObj *obj = node;
    StagePillarWork *work = obj->work;
    StageFigure *fig = obj->figure;
    StageHitbox *hitbox = work->hitbox;
    s32 i;

    if (hitbox->hit_flag == 0) {
        return;
    }

    Archive_Math_0176(0x145, &fig->pos);
    GfxVfx_Step_0051(hitbox);
    work->fade_alpha = 0xFFFF;
    work->hitbox->flags &= 0xF9FFU;

    for (i = 0; i < 10; i++) {
        Vec3f vfx_pos;
        u32 rand_y;
        void *vfx;

        vfx_pos.x = (f32)((((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 10.0) + (f64)fig->pos.x);
        rand_y = (u32)CoreObj_Leaf_0102(10000);
        vfx_pos.y = (f32)((2.0 * ((f64)(f32)rand_y * 0.0001)) + ((f64)fig->pos.y + 20.0));
        vfx_pos.z = (f32)((((f64)(f32)(CoreObj_Leaf_0102(20000) - 10000) * 0.0001) * 10.0) + (f64)fig->pos.z);
        vfx = UiSprite_Step_0113(0x1E, 0x1E, &vfx_pos, 0x20000000);
        if (vfx != NULL) {
            u32 rand_scale = (u32)CoreObj_Leaf_0102(10000);
            f32 scale_val = (f32)((((f64)(f32)rand_scale * 0.0001) * 0.5) + 0.1);
            Vec3f vfx_scale;

            vfx_scale.x = scale_val;
            vfx_scale.y = scale_val;
            vfx_scale.z = scale_val;
            UiSprite_Math_0138(vfx, &vfx_scale, 0x8000);
            UiSprite_Step_0152(vfx, StageMonsyoBridge_Leaf_0096);
        }
    }

    fig->phys_mat_addr = osVirtualToPhysical(&gStaticData_1415);
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void StageMonsyoBridge_Leaf_0048(void *node) {
    StageBaseObj *obj = node;
    StagePillarWork *work = obj->work;
    StageFigure *fig = obj->figure;
    f32 frame_rate = StageMonsyoBridge_GetFrameRate();
    s32 next_alpha;

    next_alpha = (s32)((f32)work->fade_alpha - (65535.0f / (frame_rate * 1.0f)));
    work->fade_alpha = next_alpha;
    if (next_alpha < 0) {
        fig->flags |= CVL_FLAG_HIGH_BIT16;
        Bitset_SetBit(&gWorkMem_0431, 0xF);
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        return;
    }

    {
        f64 rate_d = (f64)frame_rate;

        work->fall_speed = (f32)((f64)work->fall_speed + ((10.0 / rate_d) / rate_d));
        fig->pos.y -= work->fall_speed;
        fig->prim_color.a = (u8)(work->fade_alpha >> 8);
    }
}

void StageMonsyoBridge_Leaf_0049(s32 unused) {
    (void)unused;
}

s32 StageMonsyoBridge_Leaf_0050(void *node) {
    StageBaseObj *obj = node;
    StagePillarWork *work = obj->work;

    Flags_SetHighBit16(work->hitbox);
    return work->prev_destroy_fn(obj);
}

void *StageMonsyoBridge_Leaf_0051(void *node) {
    StageBaseObj *obj = node;
    s16 depth = (s16)(obj->state_depth + 1);
    void *result = NULL;

    obj->state_depth = depth;
    obj->state_slots[depth].frame++;
    switch (obj->state_slots[depth].state) {
        case STAGE_BRIDGE_PART_STATE_ALLOC:
            StageMonsyoBridge_Leaf_0052(obj);
            break;
        case STAGE_BRIDGE_PART_STATE_INIT:
            StageMonsyoBridge_Math_0053(obj);
            break;
        case STAGE_BRIDGE_PART_STATE_UPDATE:
            result = StageMonsyoBridge_Leaf_0054(obj);
            break;
        default:
            break;
    }
    obj->state_depth--;
    return result;
}

void StageMonsyoBridge_Leaf_0052(void *node) {
    StageBaseObj *obj = node;

    if (CoreObj_Step_0067(obj, 0, 0x14, 0) == NULL) {
        obj->destroy_fn(obj);
        return;
    }
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}
