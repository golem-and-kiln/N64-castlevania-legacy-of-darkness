/* Cornell beast-form dual attack/effect state machines and target-tracking helpers. */
#include <string.h>
#include "game_api.h"
#include "characters/char_cornell_b_alpha.h"

static s32 sEntryIdxA = 0;
static s16 sEffectTimerA = 0;
static s16 sStepIndexA = 0;
static f32 sInterpA = 0.0f;
static s32 sActiveEffectHandleA = 0;

static const f32 sWorldColScaleTable[3][2] = {
    { 0.3f, 0.3f },
    { 0.6f, 0.6f },
    { 1.0f, 1.0f },
};

static u16 sAudioEntriesA[] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U,
};

static s16 sModelAngleA[2] = { 0, 0 };
static s16 sModelAngleB[2] = { 0, 0 };

static const s16 sTargetPresetTable[4] = {
    0x05DC, 0x0753, 0x08CA, 0,
};

static s16 sEffectTimerB = 0;
static s16 sStepIndexB = 0;
static f32 sInterpB = 0.0f;
static CornellVfxObj *sVfxHandleA = NULL;
static CornellVfxObj *sVfxHandleB = NULL;
static s32 sActiveEffectHandleB = 0;

static u16 sAudioEntriesB[] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U,
};

static void *read_s32_handle_ptr(s32 handle) {
    void *ptr = NULL;
    size_t n = sizeof(ptr) < sizeof(handle) ? sizeof(ptr) : sizeof(handle);
    memcpy(&ptr, &handle, n);
    return ptr;
}

static void *read_u32_handle_ptr(u32 handle) {
    void *ptr = NULL;
    size_t n = sizeof(ptr) < sizeof(handle) ? sizeof(ptr) : sizeof(handle);
    memcpy(&ptr, &handle, n);
    return ptr;
}

static s32 ptr_to_s32_bits(void *ptr) {
    s32 bits = 0;
    size_t n = sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr);
    memcpy(&bits, &ptr, n);
    return bits;
}

static void dispatch_main_state(u8 state_id, void *node) {
    switch (state_id) {
        case CORNELL_MAIN_SLOT_A:
            CharCornellB_Step_0023(node);
            break;
        case CORNELL_MAIN_SLOT_B:
            CharCornellB_Leaf_0035(node);
            break;
        case CORNELL_MAIN_SLOT_C:
            CharCornellB_Leaf_0044(node);
            break;
        default:
            break;
    }
}

static void dispatch_substate_a(u8 state_id, void *node) {
    switch (state_id) {
        case CORNELL_SUB_A_INIT:
            CharCornellB_Leaf_0024(node);
            break;
        case CORNELL_SUB_A_WAIT_READY:
            CharCornellB_Leaf_0025(node);
            break;
        case CORNELL_SUB_A_START:
            CharCornellB_Step_0026(node);
            break;
        case CORNELL_SUB_A_RAMP_UP:
            CharCornellB_Math_0027(node);
            break;
        case CORNELL_SUB_A_HOLD:
            CharCornellB_Math_0028(node);
            break;
        case CORNELL_SUB_A_RAMP_DOWN:
            CharCornellB_Math_0029(node);
            break;
        default:
            break;
    }
}

static void dispatch_substate_b(u8 state_id, void *node) {
    switch (state_id) {
        case CORNELL_SUB_B_INIT:
            CharCornellB_Math_0036(node);
            break;
        case CORNELL_SUB_B_START:
            CharCornellB_Step_0037(node);
            break;
        case CORNELL_SUB_B_RAMP_UP:
            CharCornellB_Math_0038(node);
            break;
        case CORNELL_SUB_B_HOLD:
            CharCornellB_Math_0039(node);
            break;
        case CORNELL_SUB_B_RAMP_DOWN:
            CharCornellB_Math_0040(node);
            break;
        default:
            break;
    }
}

static void init_fx_figure(CornellFxFigure *fig, u32 static_addr) {
    fig->render_id = 0xBEU;
    fig->seg_offset = CVL_SEG06_OFF_0030C0;
    fig->flags_02 |= 0x80U;
    fig->flags_02 |= 0x800U;
    fig->data_addr = static_addr;
    fig->flags_00 |= -0x8000;
    fig->handle_18 = -1;
    fig->flags_02 |= 0x400U;
    fig->color_1c = 0xD000FF;
}

static void init_vfx_obj(CornellVfxObj *vfx) {
    u16 flags = vfx->flags_0a & 0xF9FFU;
    vfx->flags_0a = flags;
    flags &= 0x8FFFU;
    vfx->flags_0a = flags;
    vfx->flags_00 &= 0xFAFF;
    vfx->mode_02 = 2;
    vfx->timer_06 = 0x2BC;
    vfx->flags_0a = flags | 0x3000U;
    vfx->param_58 = -10.0f;
    vfx->param_60 = 50.0f;
}

static void set_fx_uniform_scale(CornellFxFigure *fig, f32 scale_val) {
    CornellFxFigure *child = fig->child;
    fig->scale.z = scale_val;
    fig->scale.y = scale_val;
    fig->scale.x = scale_val;
    child->scale.x = scale_val;
    child->scale.y = scale_val;
    child->scale.z = scale_val;
}

static s16 interp_actor_yaw_toward(CharCornellBCornellActorNode *actor, Vec3f *target_pos, f32 t) {
    f32 dx = target_pos->x - actor->pos.x;
    f32 dz = target_pos->z - actor->pos.z;
    s16 yaw = actor->yaw;
    s16 target_yaw = CoreObj_Math_0111(-dz, dx);
    s16 diff = (s16)(target_yaw - yaw);
    return (s16)(yaw + (s16)(diff * t));
}

u16 CharCornellB_Step_0021(void *node) {
    CornellObjNode *obj = node;
    CharCornellBCornellPlayerWork *work = obj->player_work;
    CornellWorkSub *sub = &work->sub;
    void *raw_input = gWorkMem_0110;
    const CornellControllerInput *input = raw_input;
    u16 result = 0;
    u16 flags;

    if (sub->flags_0c & 0x8880U) {
        return 0;
    }

    flags = sub->flags_0c & (u16)~0x3330U;
    sub->flags_0c = flags;

    if ((input->port0_status != 0) && (input->port0_pressed & 0x4000U)) {
        sub->flags_0c = flags | 0x2000U;
    } else if (((input->port0_status == 0) || !(input->port0_held & 0x4000U)) &&
               (input->port1_status != 0) && (input->port1_pressed & 0x4000U)) {
        sub->flags_0c |= 0x1000U;
    }

    if ((input->port0_status != 0) && (input->port0_pressed & 0x0002U)) {
        sub->flags_0c |= 0x0200U;
    } else if (((input->port0_status == 0) || !(input->port0_held & 0x0002U)) &&
               (input->port1_status != 0) && (input->port1_pressed & 0x0002U)) {
        sub->flags_0c |= 0x0100U;
    }

    if ((input->port0_status != 0) && (input->port0_pressed & 0x0004U)) {
        sub->flags_0c |= 0x0020U;
    } else if (((input->port0_status == 0) || !(input->port0_held & 0x0004U)) &&
               (input->port1_status != 0) && (input->port1_pressed & 0x0004U)) {
        sub->flags_0c |= 0x0010U;
    }

    flags = sub->flags_0c;
    if (flags & 0x0008U) {
        if (flags & 0x4000U) {
            flags &= 0xEFFFU;
            sub->flags_0c = flags;
        }
        if ((input->port0_status != 0) && (input->port0_held & 0x0002U)) {
            flags |= 0x0200U;
            sub->flags_0c = flags;
        }
        if ((input->port0_status != 0) && (input->port0_held & 0x0004U)) {
            flags |= 0x0020U;
            sub->flags_0c = flags;
        }
    }

    if (flags & 0x0004U) {
        if (flags & 0x0400U) {
            flags &= 0xFDFFU;
            sub->flags_0c = flags;
        }
    }

    if (flags & 0x0002U) {
        if ((input->port0_status != 0) && (input->port0_held & 0x0002U)) {
            flags |= 0x0200U;
            sub->flags_0c = flags;
        }
        if (flags & 0x0040U) {
            flags &= 0xFFDFU;
            sub->flags_0c = flags;
        }
    }

    if (work->owner_flags & 0x04000000U) {
        flags &= 0xEFFFU;
        sub->flags_0c = flags;
    }

    if (!(sub->slots[sub->slot_index].flags & 0x40000000U)) {
        flags &= 0xEFFFU;
        sub->flags_0c = flags;
    }

    if (flags & 0x0020U) {
        s16 item_id = (s16)gWorkMem_0439;
        if (item_id != 0) {
            void *raw_tbl = gStaticData_0162;
            const s16 *menu_tbl = raw_tbl;
            if (UiMenu_Leaf_0058(2, menu_tbl[((s32)gWorkMem_0487 * 4) + item_id]) < 0) {
                flags = sub->flags_0c;
                sub->flags_0c = flags & 0xFFDFU;
            }
        } else {
            sub->flags_0c = flags & 0xFFDFU;
        }
    }

    switch (obj->state_slots[0].state_id) {
        case CORNELL_INPUT_MODE_1:
            flags = sub->flags_0c;
            if (flags & 0x1000U) {
                if ((s16)gWorkMem_0466 != 0) {
                    sub->slots[sub->slot_index].obj->flags |= 0x40000000U;
                } else {
                    sub->flags_0c = flags | 0x8000U;
                }
                return sub->flags_0c & 0x8880U;
            }
            if (flags & 0x0200U) {
                flags |= 0x0800U;
                sub->flags_0c = flags;
                return flags & 0x8880U;
            }
            if (flags & 0x0020U) {
                flags |= 0x0080U;
                sub->flags_0c = flags;
            }
            return flags & 0x8880U;

        case CORNELL_INPUT_MODE_7:
            flags = sub->flags_0c;
            if (flags & 0x1000U) {
                sub->flags_0c = flags | 0x8000U;
                return 0;
            }
            if (flags & 0x0200U) {
                sub->flags_0c = flags | 0x0800U;
            } else if (flags & 0x0020U) {
                sub->flags_0c = flags | 0x0080U;
            }
            return 0;

        case CORNELL_INPUT_MODE_9:
            flags = sub->flags_0c;
            if (obj->state_slots[1].state_id == 2) {
                if (flags & 0x0200U) {
                    flags |= 0x0800U;
                    sub->flags_0c = flags;
                    return flags & 0x8880U;
                }
                if (flags & 0x0020U) {
                    flags |= 0x0080U;
                    sub->flags_0c = flags;
                    return flags & 0x8880U;
                }
            } else if (obj->state_slots[1].state_id == 6) {
                if (flags & 0x0200U) {
                    flags |= 0x0800U;
                    sub->flags_0c = flags;
                }
            }
            return flags & 0x8880U;

        case CORNELL_INPUT_MODE_10:
            flags = sub->flags_0c;
            if ((flags & 0x1000U) && ((work->owner_flags & 9U) != 9U)) {
                sub->flags_0c = flags | 0x8000U;
            } else if (flags & 0x0200U) {
                sub->flags_0c = flags | 0x0800U;
            } else if ((flags & 0x0020U) && ((work->owner_flags & 9U) != 9U)) {
                sub->flags_0c = flags | 0x0080U;
            }
            {
                u16 mask = sub->flags_0e;
                if (mask & 0x8000U) {
                    result = sub->flags_0c & 0x8000U;
                }
                if (mask & 0x0800U) {
                    result |= sub->flags_0c & 0x0800U;
                }
                if (mask & 0x0080U) {
                    result |= sub->flags_0c & 0x0080U;
                }
            }
            return result;

        case CORNELL_INPUT_MODE_4:
            flags = sub->flags_0c;
            if (flags & 0x0200U) {
                sub->flags_0c = flags | 0x0800U;
            }
            return 0;

        default:
            return 0;
    }
}

void * CharCornellB_Leaf_0022(void *node) {
    CornellObjNode *obj = node;
    s16 depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].counter++;
    dispatch_main_state(obj->state_slots[depth].state_id, node);
    obj->state_depth--;
    return NULL;
}

s32 CharCornellB_Step_0023(void *node) {
    CornellObjNode *obj = node;
    s16 depth;

    if (obj->flags & 0x1000U) {
        CornellWorkSub *work_sub = read_s32_handle_ptr(gGameState.state_field_2968);
        s32 i;

        if (work_sub->lock_state < 0) {
            CharCornellB_Leaf_0034(node);
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sActiveEffectHandleA == 0) {
                sActiveEffectHandleA = gGameState.state_field_2BC8;
                sEffectTimerA = 0;
                CoreObj_Leaf_0047(&obj->state_slots[0], &obj->state_depth, 2);
            }
            for (i = 0; i < 2; i++) {
                CornellSlotTarget *target = work_sub->slots[i].obj;
                if (target->flags & 1U) {
                    target->flags |= 0x40000000U;
                }
            }
            return 0;
        }
        if (sActiveEffectHandleA != 0) {
            sActiveEffectHandleA = 0;
        }
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].counter++;
    dispatch_substate_a(obj->state_slots[depth].state_id, node);
    obj->state_depth--;
    return 0;
}

void * CharCornellB_Leaf_0024(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = read_s32_handle_ptr(gGameState.state_field_2968);
    s32 i;
    s16 depth;

    work_sub->slot_index = 0;
    for (i = 0; i < 2; i++) {
        s32 preset = gGameState.state_field_2B58;
        work_sub->slots[i].flags = 0;
        work_sub->slots[i].obj = WorldCol_Math_0094(
            0x128,
            sWorldColScaleTable[preset][0],
            sWorldColScaleTable[preset][1],
            0.23f,
            0x71C,
            0x5DC,
            0,
            0.0f,
            0.0f,
            0.0f,
            0,
            0,
            0,
            0
        );
    }

    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
    depth = obj->state_depth;
    obj->state_slots[depth].counter++;
    dispatch_substate_a(obj->state_slots[depth].state_id, node);
    return NULL;
}

void CharCornellB_Leaf_0025(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    s32 i;

    for (i = 0; i < 2; i++) {
        if (!(work_sub->slots[i].obj->flags_02 & 0x1000U)) {
            return;
        }
    }

    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
}

void * CharCornellB_Step_0026(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;

    if (work_sub->flags_0c & 8U) {
        CharCornellBCornellActorNode *actor = read_u32_handle_ptr(gWorkMem_0460);
        s16 depth;

        sStepIndexA = 0;
        if (((work_sub->entries[0].transform_data[0] >> 29) == 0U) &&
            ((work_sub->entries[2].transform_data[0] & 0xE0000000U) != 0U)) {
            sEntryIdxA = 2;
        } else {
            sEntryIdxA = 0;
        }

        work_sub->entries[sEntryIdxA].flags |= 0x40000000U;
        CoreObj_Leaf_0011(work_sub->entries[sEntryIdxA].transform_data, gWorkMem_0160, 0x24U);
        Archive_Math_0176(0x21CU, &actor->pos);
        Audio_TriggerIndexedEntry(sAudioEntriesA, 0);
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_a(obj->state_slots[depth].state_id, node);
        return NULL;
    }

    CharCornellB_Leaf_0034(node);
    return NULL;
}

s32 CharCornellB_Math_0027(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    void *raw_160 = gWorkMem_0160;
    const CornellTransformEntry *entry0 = raw_160;
    f32 interp;

    CharCornellB_Step_0030(ptr_to_s32_bits(node));
    sEffectTimerA += 1;
    interp = (f32)((f64)sEffectTimerA / 5.0);
    if ((f64)interp > 1.0) {
        interp = 1.0f;
    }
    if ((f64)interp == 1.0) {
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
    }

    if ((work_sub->flags_0e & 0x1000U) && ((entry0->flags >> 29) != 0U) && !(work_sub->flags_0c & 0x4000U)) {
        Vec3f *resolved = TransformNode_ResolveBuffer(gWorkMem_0160);
        CharCornellBCornellActorNode *actor = read_u32_handle_ptr(gWorkMem_0460);
        actor->yaw = interp_actor_yaw_toward(actor, resolved, interp);
    }

    sInterpA = interp;
    CharCornellB_Math_0031(node);
    return 0;
}

void * CharCornellB_Math_0028(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;

    CharCornellB_Step_0030(ptr_to_s32_bits(node));
    if (!(work_sub->flags_0c & 8U)) {
        s16 depth;
        sEffectTimerA = 5;
        work_sub->entries[sEntryIdxA].flags &= ~0x40000000U;
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_a(obj->state_slots[depth].state_id, node);
        return NULL;
    }

    sInterpA = 1.0f;
    CharCornellB_Math_0031(node);
    return NULL;
}

void * CharCornellB_Math_0029(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    s16 depth;
    f32 interp;

    CharCornellB_Step_0030(ptr_to_s32_bits(node));
    CharCornellB_Leaf_0034(node);

    if (work_sub->flags_0c & 8U) {
        depth = obj->state_depth;
        sEffectTimerA = (s16)((sEffectTimerA - obj->state_slots[depth].counter) + 1);
        CoreObj_Leaf_0044(&obj->state_slots[0], &obj->state_depth, 2);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_a(obj->state_slots[depth].state_id, node);
        return NULL;
    }

    depth = obj->state_depth;
    interp = (f32)(sEffectTimerA - obj->state_slots[depth].counter) / (f32)sEffectTimerA;
    if ((f64)interp < 0.0) {
        interp = 0.0f;
    }
    if ((f64)interp == 0.0) {
        sEffectTimerA = 0;
        CoreObj_Leaf_0044(&obj->state_slots[0], &obj->state_depth, 2);
    }

    sInterpA = interp;
    CharCornellB_Math_0031(node);
    return NULL;
}

void CharCornellB_Step_0030(s32 unused) {
    (void)unused;
    if (sStepIndexA < 7) {
        CornellWorkSub *work_sub = gWorkMem_0462;
        if (work_sub->entries[sEntryIdxA].flags & 0x40000000U) {
            CoreObj_Leaf_0011(work_sub->entries[sEntryIdxA].transform_data, gWorkMem_0160, 0x24U);
        }
    }
}

s32 CharCornellB_Math_0031(void *node) {
    CornellWorkSub *work_sub = gWorkMem_0462;
    Vec3f *resolved = TransformNode_ResolveBuffer(gWorkMem_0160);
    void *raw_160 = gWorkMem_0160;
    const CornellTransformEntry *entry0 = raw_160;
    CharCornellBCornellActorNode *actor = read_u32_handle_ptr(gWorkMem_0460);
    CornellTargetAnchor *anchor;
    Vec3f delta;

    if ((entry0->flags >> 29) != 0U) {
        void *raw_2960 = gGameState.state_field_2960;
        const CharCornellBCornellActorNode *cam_actor = raw_2960;

        delta.x = resolved->x - actor->pos.x;
        delta.y = resolved->y - actor->pos.y;
        delta.z = resolved->z - actor->pos.z;
        GfxModel_Math_0019(&delta, &delta, 0, 0x471C, -0x471C, sModelAngleA, sStepIndexA);
        delta.x += cam_actor->pos.x;
        delta.y += cam_actor->pos.y;
        delta.z += cam_actor->pos.z;
        GfxModel_Math_0021(read_s32_handle_ptr(gGameState.state_field_295C), &delta, sInterpA, &gGameState);
    }

    if (work_sub->flags_0e & 0x4000U) {
        anchor = actor->chain->next->next->anchor;
    } else {
        anchor = actor->chain->next->next->anchor->alt;
    }
    CoreMath_Step_0098(anchor);

    if (((entry0->flags >> 29) != 0U) && (sStepIndexA >= 6) && (sStepIndexA < 0x15)) {
        f32 alpha;
        if (sStepIndexA < 8) {
            alpha = (f32)(8 - sStepIndexA) / 3.0f;
        } else if (sStepIndexA < 0x10) {
            alpha = 1.0f;
        } else {
            alpha = (f32)(0x15 - sStepIndexA) / 6.0f;
        }
        delta.x = resolved->x - anchor->pos.x;
        delta.y = resolved->y - anchor->pos.y;
        delta.z = resolved->z - anchor->pos.z;
        GfxModel_Math_0019(&delta, &delta, sModelAngleA[0], 0x471C, -0x471C, sModelAngleB, sStepIndexA);
        GfxModel_Math_0022(read_u32_handle_ptr(gWorkMem_0459), &delta, alpha, -1);
    }

    if (sStepIndexA == 8) {
        s32 param_a;
        s32 param_b;
        CornellSlotTarget *slot_obj;
        CornellSlotTargetData *tdata;
        s32 next_idx;

        if (entry0->flags & 0x40000000U) {
            param_a = entry0->val_08;
            param_b = entry0->val_0c;
        } else {
            f32 off_x = (f32)(((f64)((f32)coss((u16)actor->yaw) / 32767.0f)) * 100.0);
            f32 off_y = (f32)((f64)work_sub->height_scale * 0.65);
            f32 off_z = (f32)((f64)(-((f32)sins((u16)actor->yaw) / 32767.0f)) * 100.0);
            param_a = 0;
            param_b = 0;
            delta.x = (off_x + actor->pos.x) - anchor->pos.x;
            delta.y = (off_y + actor->pos.y) - anchor->pos.y;
            delta.z = (off_z + actor->pos.z) - anchor->pos.z;
        }

        slot_obj = work_sub->slots[work_sub->slot_index].obj;
        tdata = slot_obj->data;
        slot_obj->flags |= 0x20000000U;
        tdata->pos.x = delta.x;
        tdata->pos.y = delta.y;
        tdata->param_b = param_b;
        tdata->param_a = param_a;
        tdata->pos.z = delta.z;

        next_idx = work_sub->slot_index + 1;
        work_sub->slot_index = (next_idx == 2) ? 0 : next_idx;
    }

    CharCornellB_Leaf_0032(node);
    return 0;
}

s32 CharCornellB_Leaf_0032(void *node) {
    CornellWorkSub *work_sub = gWorkMem_0462;
    (void)node;
    if (work_sub->lock_state >= 0) {
        sStepIndexA += 1;
    }
    return 0;
}

s32 CharCornellB_Leaf_0033(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    s32 i;

    if (obj->flags & 0x1000U) {
        for (i = 0; i < 2; i++) {
            u32 out_flags = 0;
            CornellSlotTarget *target = work_sub->slots[i].obj;
            if (target->flags & 0x10000000U) {
                u32 tgt_flags = target->flags;
                out_flags = 0x80000000U;
                if (tgt_flags & 1U) {
                    out_flags = 0xC0000000U;
                }
                if (tgt_flags & 0x08000000U) {
                    out_flags |= 0x20000000U;
                }
                if (tgt_flags & 0x04000000U) {
                    out_flags |= 0x10000000U;
                }
                if (tgt_flags & 8U) {
                    out_flags |= 0x08000000U;
                }
                if (tgt_flags & 4U) {
                    out_flags |= 0x04000000U;
                }
            }
            work_sub->slots[i].flags = out_flags;
        }
    }
    return 0;
}

s32 CharCornellB_Leaf_0034(void *node) {
    CornellWorkSub *work_sub = read_s32_handle_ptr(gGameState.state_field_2968);
    u32 *gs_flags_ptr = read_s32_handle_ptr(gGameState.state_field_2964);
    void *raw_input = gWorkMem_0110;
    const CornellControllerInput *input = raw_input;
    u16 flags_0c = work_sub->flags_0c;
    (void)node;

    if (!(flags_0c & 0x8880U)) {
        s32 slot_idx = work_sub->slot_index;
        u32 slot_flags = work_sub->slots[slot_idx].flags;

        if ((s32)slot_flags >= 0) {
            if (!(*gs_flags_ptr & CORNELL_PLAYER_LOCK_MASK) && (input->port0_status != 0) &&
                (input->port0_held & 0x4000U) && (gGameState.state_field_2AEA == 0)) {
                if (work_sub->target_preset_idx != gGameState.state_field_2B62) {
                    CornellSlotTarget *tgt;
                    work_sub->target_preset_idx = gGameState.state_field_2B62;
                    tgt = work_sub->slots[work_sub->slot_index].obj;
                    if ((tgt != NULL) && (tgt->data != NULL)) {
                        tgt->data->kind_param = sTargetPresetTable[work_sub->target_preset_idx];
                    }
                }
                work_sub->slots[work_sub->slot_index].obj->flags |= 1U;
            }
        } else if ((slot_flags & 0x40000000U) &&
                   ((*gs_flags_ptr & CORNELL_PLAYER_LOCK_MASK) ||
                    ((gGameState.state_field_2AE4 == 0) &&
                     ((input->port0_status == 0) || !(input->port0_held & 0x4000U))) ||
                    (gGameState.state_field_2AEA != 0)) &&
                   !(flags_0c & 8U)) {
            work_sub->slots[slot_idx].obj->flags |= 0x40000000U;
        }
    }
    return 0;
}

s32 CharCornellB_Leaf_0035(void *node) {
    CornellObjNode *obj = node;
    s16 depth;

    if (obj->flags & 0x1000U) {
        CornellFxFigure *fig = obj->fx_figure;
        CornellWorkSub *work_sub = read_s32_handle_ptr(gGameState.state_field_2968);

        if (work_sub->lock_state < 0) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sActiveEffectHandleB == 0) {
                sActiveEffectHandleB = gGameState.state_field_2BC8;
                sEffectTimerB = 0;
                fig->flags_00 |= -0x8000;
                fig->child->flags_00 |= -0x8000;
                sVfxHandleA->flags_00 &= 0xFAFF;
                sVfxHandleB->flags_00 &= 0xFAFF;
                CoreObj_Leaf_0047(&obj->state_slots[0], &obj->state_depth, 1);
            }
            return 0;
        }
        if (sActiveEffectHandleB != 0) {
            sActiveEffectHandleB = 0;
        }
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_slots[depth].counter++;
    dispatch_substate_b(obj->state_slots[depth].state_id, node);
    obj->state_depth--;
    return 0;
}

void * CharCornellB_Math_0036(void *node) {
    CornellObjNode *obj = node;
    void *parent_fig = NULL;
    void *static_ptr = gStaticData_0296;
    u32 static_addr = 0;
    CornellFxFigure *fig_a;
    CornellFxFigure *fig_b;
    CornellVfxObj *vfx_a;
    CornellVfxObj *vfx_b;
    s16 depth;
    size_t ptr_copy_sz = sizeof(parent_fig) < 4U ? sizeof(parent_fig) : 4U;
    size_t addr_copy_sz = sizeof(static_addr) < sizeof(static_ptr) ? sizeof(static_addr) : sizeof(static_ptr);

    memcpy(&parent_fig, gStaticData_1622, ptr_copy_sz);
    fig_a = CoreObj_Math_0131(0x210, parent_fig);
    obj->fx_figure = fig_a;

    memcpy(&static_addr, &static_ptr, addr_copy_sz);
    static_addr &= 0xFFFFFFU;

    init_fx_figure(fig_a, static_addr);
    vfx_a = GfxVfx_Step_0012(fig_a, 2, 0x500);
    sVfxHandleA = vfx_a;
    if (vfx_a == NULL) {
        obj->callback(node);
        return NULL;
    }
    init_vfx_obj(vfx_a);

    fig_b = CoreObj_Math_0131(0x210, fig_a);
    init_fx_figure(fig_b, static_addr);
    vfx_b = GfxVfx_Step_0012(fig_b, 2, 0x500);
    sVfxHandleB = vfx_b;
    if (vfx_b == NULL) {
        obj->callback(node);
        return NULL;
    }
    init_vfx_obj(vfx_b);

    obj->flags |= 0x1000U;
    CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
    depth = obj->state_depth;
    obj->state_slots[depth].counter++;
    dispatch_substate_b(obj->state_slots[depth].state_id, node);
    return NULL;
}

void * CharCornellB_Step_0037(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    CornellFxFigure *fig = obj->fx_figure;

    if (work_sub->flags_0c & 4U) {
        CharCornellBCornellActorNode *actor = read_u32_handle_ptr(gWorkMem_0460);
        s16 depth;

        fig->flags_00 &= 0x7FFF;
        if (!(work_sub->slots[work_sub->slot_index].flags & 0x40000000U)) {
            fig->child->flags_00 &= 0x7FFF;
        }
        sStepIndexB = 0;
        work_sub->entries[1].flags |= 0x40000000U;
        CoreObj_Leaf_0011(work_sub->entries[1].transform_data, gWorkMem_0162, 0x24U);
        Archive_Math_0176(0x219U, &actor->pos);
        Audio_TriggerIndexedEntry(sAudioEntriesB, 0);
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_b(obj->state_slots[depth].state_id, node);
    }
    return NULL;
}

s32 CharCornellB_Math_0038(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    CornellFxFigure *fig = obj->fx_figure;
    void *raw_162 = gWorkMem_0162;
    const CornellTransformEntry *entry0 = raw_162;
    f32 scale_t;
    f32 interp_t;

    CharCornellB_Step_0041(ptr_to_s32_bits(node));
    sEffectTimerB += 1;

    scale_t = (f32)((f64)sEffectTimerB * 0.25);
    if ((f64)scale_t > 1.0) {
        scale_t = 1.0f;
    }
    set_fx_uniform_scale(fig, scale_t * 0.05f);

    interp_t = (f32)((f64)sEffectTimerB / 5.0);
    if ((f64)interp_t > 1.0) {
        interp_t = 1.0f;
    }
    if ((f64)interp_t == 1.0) {
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
    }

    if ((work_sub->flags_0e & 0x0100U) && ((entry0->flags >> 29) != 0U) && !(work_sub->flags_0c & 0x0400U)) {
        Vec3f *resolved = TransformNode_ResolveBuffer(gWorkMem_0162);
        CharCornellBCornellActorNode *actor = read_u32_handle_ptr(gWorkMem_0460);
        actor->yaw = interp_actor_yaw_toward(actor, resolved, interp_t);
    }

    sInterpB = interp_t;
    (void)sInterpB; /* Read by CharCornellB_Math_0042 in sibling translation unit. */
    CharCornellB_Math_0042(node);
    return 0;
}

void * CharCornellB_Math_0039(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;

    CharCornellB_Step_0041(ptr_to_s32_bits(node));
    if (!(work_sub->flags_0c & 4U)) {
        s16 depth;
        sEffectTimerB = 5;
        work_sub->entries[1].flags &= ~0x40000000U;
        CoreObj_Leaf_0039(&obj->state_slots[0], &obj->state_depth);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_b(obj->state_slots[depth].state_id, node);
        return NULL;
    }

    sInterpB = 1.0f;
    CharCornellB_Math_0042(node);
    return NULL;
}

void * CharCornellB_Math_0040(void *node) {
    CornellObjNode *obj = node;
    CornellWorkSub *work_sub = gWorkMem_0462;
    CornellFxFigure *fig = obj->fx_figure;
    s16 depth;
    f32 interp_t;

    CharCornellB_Step_0041(ptr_to_s32_bits(node));
    if (work_sub->flags_0c & 4U) {
        depth = obj->state_depth;
        sEffectTimerB = (s16)((sEffectTimerB - obj->state_slots[depth].counter) + 1);
        CoreObj_Leaf_0044(&obj->state_slots[0], &obj->state_depth, 1);
        depth = obj->state_depth;
        obj->state_slots[depth].counter++;
        dispatch_substate_b(obj->state_slots[depth].state_id, node);
        return NULL;
    }

    depth = obj->state_depth;
    interp_t = (f32)(sEffectTimerB - obj->state_slots[depth].counter) / (f32)sEffectTimerB;
    if ((f64)interp_t < 0.0) {
        interp_t = 0.0f;
    }
    if ((f64)interp_t == 0.0) {
        fig->flags_00 |= -0x8000;
        fig->child->flags_00 |= -0x8000;
        sEffectTimerB = 0;
        sVfxHandleA->flags_00 &= 0xFAFF;
        sVfxHandleB->flags_00 &= 0xFAFF;
        CoreObj_Leaf_0044(&obj->state_slots[0], &obj->state_depth, 1);
    }

    sInterpB = interp_t;
    set_fx_uniform_scale(fig, interp_t * 0.05f);
    CharCornellB_Math_0042(node);
    return NULL;
}

void CharCornellB_Step_0041(s32 unused) {
    (void)unused;
    if (sStepIndexB < 7) {
        CornellWorkSub *work_sub = gWorkMem_0462;
        if (work_sub->entries[1].flags & 0x40000000U) {
            CoreObj_Leaf_0011(work_sub->entries[1].transform_data, gWorkMem_0162, 0x24U);
        }
    }
}
