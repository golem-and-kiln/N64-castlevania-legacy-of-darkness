/* Carrie input command decoding, magic orb state machine, and beam targeting. */

#include "game_api.h"
#include "characters/char_carrie_alpha.h"
#include <string.h>

static s32 sCarrieAttackTrigger = 0;
static s32 sCarrieChargeTimer = 0;
static s16 sCarrieChargeStep = 0;
static s16 sCarrieSpinAngle = 0;
static f32 sCarrieBlend = 0.0f;
static f32 sCarrieAuraAlpha = 0.0f;
static s16 sCarrieHitFrames = 0;
static s16 sCarrieHoldFrames = 0;
static const f32 sCarrieScaleOne = 1.0f;
static CarrieVfxDesc *sCarrieVfxA = NULL;
static s32 sCarrieLockState = 0;
static u32 sCarrieAudioTableA[3] = {
    0x03F503F7U,
    0x040A03F5U,
    0x03230000U,
};
static const s32 sCarrieVfxParamTable[3] = {
    0x000001F4,
    0x00000384,
    0x00000514,
};
static s16 sCarriePitchA = 0;
static s16 sCarriePitchB = 0;
static s16 sCarrieChargeStepB = 0;
static CarrieVfxDesc *sCarrieVfxB = NULL;
static s32 sCarrieLockStateB = 0;

static void *carrie_ptr_from_s32(s32 handle) {
    void *ptr = NULL;
    size_t copy_len = sizeof(ptr) < sizeof(handle) ? sizeof(ptr) : sizeof(handle);

    memcpy(&ptr, &handle, copy_len);
    return ptr;
}

static s32 carrie_f32_bits(f32 val) {
    s32 bits = 0;

    memcpy(&bits, &val, sizeof(bits));
    return bits;
}

static void carrie_dispatch_root_state(u8 state_id, void *node) {
    switch (state_id) {
        case CARRIE_ROOT_PHASE_0:
            CharCarrie_Step_0023(node);
            break;
        case CARRIE_ROOT_PHASE_1:
            CharCarrie_Leaf_0038(node);
            break;
        case CARRIE_ROOT_PHASE_2:
            CharCarrie_Leaf_0047(node);
            break;
        case CARRIE_ROOT_PHASE_3:
            CharCarrie_Leaf_0057(node);
            break;
        default:
            break;
    }
}

static void carrie_dispatch_beam_state(u8 state_id, void *node) {
    switch (state_id) {
        case CARRIE_BEAM_PHASE_0:
            CharCarrie_Math_0024(node);
            break;
        case CARRIE_BEAM_PHASE_1:
            CharCarrie_Step_0025(node);
            break;
        case CARRIE_BEAM_PHASE_2:
            CharCarrie_Math_0026(node);
            break;
        case CARRIE_BEAM_PHASE_3:
            CharCarrie_Step_0027(node);
            break;
        case CARRIE_BEAM_PHASE_4:
            CharCarrie_Math_0034(node);
            break;
        default:
            break;
    }
}

static void carrie_dispatch_charge_state(u8 state_id, void *node) {
    switch (state_id) {
        case CARRIE_CHARGE_PHASE_0:
            CharCarrie_Math_0029(node);
            break;
        case CARRIE_CHARGE_PHASE_1:
            CharCarrie_Leaf_0030(node);
            break;
        case CARRIE_CHARGE_PHASE_2:
            CharCarrie_Step_0031(node);
            break;
        case CARRIE_CHARGE_PHASE_3:
            CharCarrie_Leaf_0032(node);
            break;
        case CARRIE_CHARGE_PHASE_4:
            CharCarrie_Leaf_0033(node);
            break;
        default:
            break;
    }
}

static void carrie_dispatch_alt_state(u8 state_id, void *node) {
    switch (state_id) {
        case CARRIE_ALT_PHASE_0:
            CharCarrie_Math_0039(node);
            break;
        case CARRIE_ALT_PHASE_1:
            CharCarrie_Step_0040(node);
            break;
        case CARRIE_ALT_PHASE_2:
            CharCarrie_Math_0041(node);
            break;
        case CARRIE_ALT_PHASE_3:
            CharCarrie_Math_0042(node);
            break;
        case CARRIE_ALT_PHASE_4:
            CharCarrie_Math_0043(node);
            break;
        default:
            break;
    }
}

u16 CharCarrie_Step_0021(void *node_raw) {
    CarrieCommandNode *node = node_raw;
    CarrieOuterActor *outer = node->outer_34;
    CarrieActorState *actor = &outer->actor;
    void *input_raw = gWorkMem_0110;
    const CarrieInputState *input = input_raw;
    u16 result = 0;
    u16 flags;

    if (actor->flags_0C & 0x8880U) {
        return 0;
    }

    flags = actor->flags_0C & (u16)~0x3330U;
    actor->flags_0C = flags;

    if ((input->active != 0U) && (input->held & 0x4000U)) {
        actor->flags_0C = flags | 0x2000U;
    } else if (((input->active == 0U) || !(input->pressed & 0x4000U)) &&
               (input->alt_active != 0U) && (input->alt_held & 0x4000U)) {
        actor->flags_0C |= 0x1000U;
    }

    if ((input->active != 0U) && (input->held & 0x2U)) {
        actor->flags_0C |= 0x200U;
    } else if (((input->active == 0U) || !(input->pressed & 0x2U)) &&
               (input->alt_active != 0U) && (input->alt_held & 0x2U)) {
        actor->flags_0C |= 0x100U;
    }

    if ((input->active != 0U) && (input->held & 0x4U)) {
        actor->flags_0C |= 0x20U;
    } else if (((input->active == 0U) || !(input->pressed & 0x4U)) &&
               (input->alt_active != 0U) && (input->alt_held & 0x4U)) {
        actor->flags_0C |= 0x10U;
    }

    flags = actor->flags_0C;
    if (flags & 0x8U) {
        if (flags & 0x4000U) {
            flags &= 0xDFFFU;
            actor->flags_0C = flags;
        }
        if ((input->active != 0U) && (input->pressed & 0x2U)) {
            flags |= 0x200U;
            actor->flags_0C = flags;
        }
        if ((input->active != 0U) && (input->pressed & 0x4U)) {
            flags |= 0x20U;
            actor->flags_0C = flags;
        }
    }

    if (flags & 0x4U) {
        if (flags & 0x400U) {
            flags &= 0xFDFFU;
            actor->flags_0C = flags;
        }
    }

    if (flags & 0x2U) {
        if ((input->active != 0U) && (input->pressed & 0x2U)) {
            flags |= 0x200U;
            actor->flags_0C = flags;
        }
        if (flags & 0x40U) {
            flags &= 0xFFDFU;
            actor->flags_0C = flags;
        }
    }

    if (outer->flags_00 & 0x04000000U) {
        flags &= 0xDFFFU;
        actor->flags_0C = flags;
    }

    if (sCarrieChargeTimer <= 0) {
        flags &= 0xDFFFU;
        actor->flags_0C = flags;
    }

    if ((flags & 0x4000U) && (flags & 0x2000U)) {
        sCarrieAttackTrigger = 1;
        flags = actor->flags_0C;
    }

    if (flags & 0x20U) {
        if (gGameState.state_field_287E != 0) {
            void *cost_raw = gStaticData_0162;
            const CarrieItemCostRow *cost_table = cost_raw;
            s16 item_cost = cost_table[gGameState.state_field_2B58].cols[gGameState.state_field_287E];
            if (UiMenu_Leaf_0058(2, item_cost) < 0) {
                flags = actor->flags_0C;
                actor->flags_0C = flags & 0xFFDFU;
            }
        } else {
            actor->flags_0C = flags & 0xFFDFU;
        }
    }

    if (node->mode_09 == 1U) {
        flags = actor->flags_0C;
        if (flags & 0x2000U) {
            flags |= 0x8000U;
            actor->flags_0C = flags;
            return flags & 0x880U;
        }
        if (flags & 0x200U) {
            flags |= 0x800U;
            actor->flags_0C = flags;
            return flags & 0x880U;
        }
        if (flags & 0x20U) {
            flags |= 0x80U;
            actor->flags_0C = flags;
        }
        return flags & 0x880U;
    }

    if (node->mode_09 == 7U) {
        flags = actor->flags_0C;
        if (flags & 0x2000U) {
            actor->flags_0C = flags | 0x8000U;
        } else if (flags & 0x200U) {
            actor->flags_0C = flags | 0x800U;
        } else if (flags & 0x20U) {
            actor->flags_0C = flags | 0x80U;
        }
        return 0;
    }

    if (node->mode_09 == 9U) {
        flags = actor->flags_0C;
        if (node->sub_mode_0B == 2U) {
            if (flags & 0x200U) {
                flags |= 0x800U;
                actor->flags_0C = flags;
                return flags & 0x880U;
            }
            if (flags & 0x20U) {
                flags |= 0x80U;
                actor->flags_0C = flags;
                return flags & 0x880U;
            }
        } else if (node->sub_mode_0B == 6U) {
            if (flags & 0x200U) {
                flags |= 0x800U;
                actor->flags_0C = flags;
            }
        }
        return flags & 0x880U;
    }

    if (node->mode_09 == 0xAU) {
        flags = actor->flags_0C;
        if (flags & 0x2000U) {
            actor->flags_0C = flags | 0x8000U;
        } else if (flags & 0x200U) {
            actor->flags_0C = flags | 0x800U;
        } else if (flags & 0x20U) {
            actor->flags_0C = flags | 0x80U;
        }
        if (actor->flags_0E & 0x8000U) {
            result = actor->flags_0C & 0x8000U;
        }
        if (actor->flags_0E & 0x800U) {
            result |= actor->flags_0C & 0x800U;
        }
        if (actor->flags_0E & 0x80U) {
            result |= actor->flags_0C & 0x80U;
        }
        return result;
    }

    if (node->mode_09 == 4U) {
        flags = actor->flags_0C;
        if (flags & 0x200U) {
            actor->flags_0C = flags | 0x800U;
        }
    }

    return 0;
}

void *CharCarrie_Leaf_0022(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    s16 depth = obj->state_depth + 1;

    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    carrie_dispatch_root_state(obj->state_stack[(depth * 2) + 1], obj);
    obj->state_depth -= 1;
    return NULL;
}

s32 CharCarrie_Step_0023(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    s16 depth;

    if (obj->flags_02 & 0x1000U) {
        CarrieBeamFigure *fig = obj->beam_fig;
        CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);

        if (actor->state_flags_2C8 < 0) {
            CharCarrie_Math_0036(obj);
            return 0;
        }

        if (gGameState.state_field_2BC8 != 0) {
            if (sCarrieLockState == 0) {
                sCarrieLockState = gGameState.state_field_2BC8;
                sCarrieChargeStep = 0;
                fig->flags_00 |= 0x8000U;
                actor->flags_90 &= (u16)~0xC000U;
                actor->slots[actor->slot_index_98 & 1U].saved_14 = 0;
                sCarrieVfxA->flags_00 &= 0xFEFFU;
                CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
            }
            return 0;
        }

        if (sCarrieLockState != 0) {
            sCarrieLockState = 0;
        }
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    carrie_dispatch_beam_state(obj->state_stack[(depth * 2) + 1], obj);
    obj->state_depth -= 1;
    return 0;
}

void *CharCarrie_Math_0024(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    void *init_arg = NULL;
    u32 init_word = 0;
    CarrieBoneNode *player_root = NULL;
    CarrieBeamFigure *fig;
    CarrieVfxDesc *vfx;
    s16 depth;
    u16 flags_0A;

    memcpy(&init_word, gStaticData_1622, sizeof(init_word));
    memcpy(&init_arg, &init_word, sizeof(init_arg) < sizeof(init_word) ? sizeof(init_arg) : sizeof(init_word));

    fig = CoreObj_Math_0131(0x10, init_arg);
    obj->beam_fig = fig;
    fig->flags_02 |= 0x80U;
    fig->seg_offset_3C = CVL_SEG06_OFF_0009D0;
    fig->type_40 = 0x6B;
    fig->flags_00 |= 0x8000U;
    fig->flags_02 |= 0x8000U;
    fig->scale_68.z = 1.0f;
    fig->scale_68.y = 1.0f;
    fig->scale_68.x = 1.0f;

    memcpy(&player_root, &gWorkMem_0460, sizeof(player_root) < sizeof(gWorkMem_0460) ? sizeof(player_root) : sizeof(gWorkMem_0460));
    fig->parent_bone_0C = player_root->first_child_14->first_child_14->first_child_14->next_sibling_10->next_sibling_10->first_child_14->first_child_14;

    vfx = GfxVfx_Step_0012(fig, 2, 0x100);
    sCarrieVfxA = vfx;
    if (vfx == NULL) {
        obj->callback(obj);
        return NULL;
    }

    flags_0A = vfx->flags_0A & 0xF9FFU;
    vfx->flags_0A = flags_0A;
    flags_0A &= 0x8FFFU;
    vfx->flags_0A = flags_0A;
    vfx->flags_00 &= 0xFEFFU;
    vfx->mode_02 = 1;
    vfx->duration_06 = 0x1F4;
    vfx->flags_0A = flags_0A | 0x3000U;
    vfx->param_54 = 30.0f;
    vfx->param_60 = 35.0f;
    obj->flags_02 |= 0x1000U;

    CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    depth = obj->state_depth;
    obj->state_stack[depth * 2] += 1;
    carrie_dispatch_beam_state(obj->state_stack[(depth * 2) + 1], obj);
    return NULL;
}

void *CharCarrie_Step_0025(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieBeamFigure *fig = obj->beam_fig;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);

    sCarrieChargeTimer = 6;

    if (actor->flags_0C & 8U) {
        void *root_raw = gGameState.state_field_2960;
        CarrieBoneNode *player_root = root_raw;
        s16 depth;

        fig->flags_00 &= 0x7FFFU;
        sCarrieSpinAngle = 0;

        if (actor->flags_0E & 0x4000U) {
            fig->parent_bone_0C = player_root->first_child_14->first_child_14->first_child_14->next_sibling_10->first_child_14->first_child_14;
        } else {
            fig->parent_bone_0C = player_root->first_child_14->first_child_14->first_child_14->next_sibling_10->next_sibling_10->first_child_14->first_child_14;
        }

        if (actor->level_12A != gGameState.state_field_2B62) {
            actor->level_12A = gGameState.state_field_2B62;
            sCarrieVfxA->duration_06 = (s16)sCarrieVfxParamTable[actor->level_12A];
        }

        actor->state_flags_134 |= 0x20000000U;
        CoreObj_Leaf_0011(actor->work_buf_154, gWorkMem_0160, 0x24U);
        Audio_TriggerIndexedEntry(sCarrieAudioTableA, 0);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1;
        carrie_dispatch_beam_state(obj->state_stack[(depth * 2) + 1], obj);
    }

    return NULL;
}

s32 CharCarrie_Math_0026(void *node_raw) {
    CarrieActorState *actor = gWorkMem_0462;
    CarrieOrbNode *obj = node_raw;
    CarrieBeamFigure *fig = obj->beam_fig;
    void *target_raw = gWorkMem_0160;
    const CarrieTargetBuffer *target_buf = target_raw;
    f32 scale_y;
    f32 blend;

    CharCarrie_Step_0035(0);
    sCarrieChargeStep += 1;

    scale_y = (f32)(sCarrieChargeStep * 0.25);
    if (scale_y > 1.0) {
        scale_y = 1.0f;
    }
    fig->scale_68.y = scale_y * sCarrieScaleOne;

    blend = (f32)(sCarrieChargeStep / 5.0);
    if ((f64)blend > 1.0) {
        blend = 1.0f;
    }
    if ((f64)blend == 1.0) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    if ((actor->flags_0E & 0x1000U) && ((target_buf->flags_00 >> 29) != 0U) && !(actor->flags_0C & 0x4000U)) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(gWorkMem_0160);
        CarrieBoneNode *root = NULL;
        f32 dx;
        f32 dy;
        f32 dz;
        s16 target_yaw;
        s16 cur_yaw;
        s16 diff;

        memcpy(&root, &gWorkMem_0460, sizeof(root) < sizeof(gWorkMem_0460) ? sizeof(root) : sizeof(gWorkMem_0460));
        dx = target_pos->x - root->pos_50.x;
        dy = target_pos->y - root->pos_50.y;
        dz = target_pos->z - root->pos_50.z;
        (void)dy;
        target_yaw = CoreObj_Math_0111(-dz, dx);
        cur_yaw = root->yaw_5E;
        diff = (s16)(target_yaw - cur_yaw);
        root->yaw_5E = (s16)(cur_yaw + (s32)((f32)diff * blend));
    }

    sCarrieBlend = blend;
    CharCarrie_Math_0036(obj);
    return 0;
}

void *CharCarrie_Step_0027(void *node_raw) {
    CarrieActorState *actor = gWorkMem_0462;
    CarrieOrbNode *obj = node_raw;

    CharCarrie_Step_0035(0);
    if (!(actor->flags_0C & 0x4000U)) {
        s16 depth;
        sCarrieChargeStep = 5;
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1;
        carrie_dispatch_beam_state(obj->state_stack[(depth * 2) + 1], obj);
        return NULL;
    }

    CharCarrie_Step_0028(obj);
    CharCarrie_Math_0036(obj);
    return NULL;
}

void *CharCarrie_Step_0028(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);
    u32 *state_flags_ptr = carrie_ptr_from_s32(gGameState.state_field_2964);
    CarrieCommandNode *cmd_node = carrie_ptr_from_s32(gGameState.state_field_295C);
    s16 depth;

    if ((*state_flags_ptr & CARRIE_STATE_BLOCK_MASK) || (cmd_node->mode_09 == 8U) || (cmd_node->mode_09 == 0xBU)) {
        actor->state_flags_134 &= ~0x20000000U;
        if (actor->slots[actor->slot_index_98 & 1U].flags_00 & 0x40U) {
            CoreMath_Step_0087(&actor->slot_index_98);
        }
        if (!(actor->flags_0C & 0x8000U)) {
            actor->flags_0C &= (u16)~0x4000U;
            actor->flags_90 &= (u16)~0x4000U;
        }
        return NULL;
    }

    if ((sCarrieAttackTrigger != 0) && (sCarrieChargeTimer != 0)) {
        s32 dt_bits = carrie_f32_bits(gGameState.state_field_000C);
        CarrieAnimSlot *slot;
        const u32 *anim_words;
        u32 word_val;

        sCarrieAttackTrigger = 0;

        if (InputSave_Step_0068(&actor->slot_index_98, gStaticData_0056, 0xA7, dt_bits) == NULL) {
            CarrieAnimSlot *cur_slot = &actor->slots[actor->slot_index_98 & 1U];
            s32 saved_14 = cur_slot->saved_14;
            s32 saved_18 = cur_slot->saved_18;
            CarrieAnimRet *anim_ret;

            if (cur_slot->flags_00 & 0x10U) {
                anim_ret = CoreMath_Step_0080(&actor->slot_index_98, cur_slot->param_08, cur_slot->anim_data_0C, gGameState.state_field_000C);
            } else {
                void *param_ptr = carrie_ptr_from_s32(cur_slot->param_08);
                anim_ret = CoreMath_Step_0079(&actor->slot_index_98, param_ptr, cur_slot->anim_data_0C, gGameState.state_field_000C);
            }
            anim_ret->saved_14 = saved_14;
            anim_ret->saved_18 = saved_18;
        }

        slot = &actor->slots[actor->slot_index_98 & 1U];
        anim_words = slot->anim_data_0C;
        slot->frame_idx_03 = 3;
        word_val = anim_words[(3U << 4) + slot->sub_idx_06 - 1U];
        slot->timer_05 = (u8)((((word_val & 0xFFU) * slot->speed_02) + 7U) >> 4);
        actor->slot_index_98 &= (u8)~2U;
        actor->state_flags_134 |= 0x20000000U;
        CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 0);
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    carrie_dispatch_charge_state(obj->state_stack[(depth * 2) + 1], obj);
    obj->state_depth -= 1;
    return NULL;
}

void CharCarrie_Math_0029(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);

    if (actor->action_128 == 0xF8) {
        void *gs_raw = &gGameState;
        const CarrieGameStateTiming *gs_timing = gs_raw;
        CarrieOrbNode *child;

        actor->state_flags_134 &= ~0x20000000U;
        sCarrieHitFrames = (s16)(s32)(gs_timing->dt_08 * 1.0f);
        sCarrieChargeTimer -= 1;
        sCarrieVfxA->flags_00 |= 0x100U;

        child = ObjectNode_CreateChild(obj, 0x97);
        if (child != NULL) {
            child->state_stack[1] = 3;
        }
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void *CharCarrie_Leaf_0030(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);

    sCarrieVfxA->flags_00 &= 0xFEFFU;

    if (!(actor->flags_0C & 0x8000U) && (sCarrieChargeTimer == 0)) {
        s16 depth;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 3);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1;
        carrie_dispatch_charge_state(obj->state_stack[(depth * 2) + 1], obj);
        return NULL;
    }

    if ((f64)sCarrieAuraAlpha > 1.0) {
        sCarrieAuraAlpha = 1.0f;
    }

    sCarrieHitFrames -= 1;
    if (sCarrieHitFrames <= 0) {
        s32 dt_bits = carrie_f32_bits(gGameState.state_field_000C);

        if (actor->flags_0E & 0x4000U) {
            GfxModel_Step_0001(&actor->slot_index_98, gStaticData_0056, 0xA8, dt_bits);
        } else {
            InputSave_Step_0071(&actor->slot_index_98, gStaticData_0056, 0xA8, dt_bits);
        }

        sCarrieHoldFrames = (s16)(s32)(kFloatConst_0276 * 2.0f);
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }

    return NULL;
}

void CharCarrie_Step_0031(void *node_raw) {
    CarrieOrbNode *obj = node_raw;

    sCarrieHoldFrames -= 1;
    if (sCarrieHoldFrames <= 0) {
        CarrieActorState *actor = gWorkMem_0462;
        CoreMath_Step_0087(&actor->slot_index_98);
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
}

void CharCarrie_Leaf_0032(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);
    s32 dt_bits = carrie_f32_bits(gGameState.state_field_000C);
    void *result;

    sCarrieHitFrames = 0;

    if (actor->flags_0E & 0x4000U) {
        result = InputSave_Step_0076(&actor->slot_index_98, gStaticData_0056, 0xAA, dt_bits);
    } else {
        result = InputSave_Step_0069(&actor->slot_index_98, gStaticData_0056, 0xAA, dt_bits);
    }

    if (result != NULL) {
        CoreObj_Leaf_0039(obj->state_stack, &obj->state_depth);
    }
}

void CharCarrie_Leaf_0033(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);
    void *gs_raw = &gGameState;
    const CarrieGameStateTiming *gs_timing = gs_raw;
    u8 step = obj->state_stack[obj->state_depth * 2];

    if (step == 0x1AU) {
        void *root_raw = gGameState.state_field_2960;
        CarrieBoneNode *player_root = root_raw;
        Archive_Math_0176(0x2FAU, &player_root->pos_50);
        step = obj->state_stack[obj->state_depth * 2];
    }

    if (step == 0x26U) {
        sCarrieHitFrames = (s16)(s32)(gs_timing->dt_08 * 1.0f);
    }

    if (actor->action_128 == -2) {
        s32 dt_bits = carrie_f32_bits(gGameState.state_field_000C);
        CarrieAnimSlot *slot;
        const CarrieAnimKeyframe *frames;
        const u32 *anim_words;
        u8 idx;
        u32 word_val;

        sCarrieChargeTimer = 6;
        sCarrieHitFrames = (s16)(s32)(gs_timing->dt_08 * 1.0f);

        if (actor->flags_0E & 0x4000U) {
            slot = InputSave_Step_0075(&actor->slot_index_98, gStaticData_0056, 0xA7, dt_bits);
        } else {
            slot = InputSave_Step_0068(&actor->slot_index_98, gStaticData_0056, 0xA7, dt_bits);
        }

        idx = slot->frame_idx_03;
        frames = slot->anim_data_0C;
        while (!(frames[idx].flags & 0x40000000U)) {
            idx += 1U;
        }

        anim_words = slot->anim_data_0C;
        slot->flags_00 = 0x40U;
        slot->frame_idx_03 = idx;
        word_val = anim_words[((u32)idx << 4) + slot->sub_idx_06 - 1U];
        slot->timer_05 = (u8)((((word_val & 0xFFU) * slot->speed_02) + 7U) >> 4);
        actor->slot_index_98 &= (u8)~2U;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }
}

void *CharCarrie_Math_0034(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = gWorkMem_0462;
    CarrieBeamFigure *fig = obj->beam_fig;
    f32 blend;

    CharCarrie_Step_0035(0);

    if (actor->flags_0C & 8U) {
        s16 depth;
        sCarrieChargeStep = (s16)((sCarrieChargeStep - obj->state_stack[obj->state_depth * 2]) + 1);
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
        depth = obj->state_depth;
        obj->state_stack[depth * 2] += 1;
        carrie_dispatch_beam_state(obj->state_stack[(depth * 2) + 1], obj);
        return NULL;
    }

    blend = (f32)(sCarrieChargeStep - obj->state_stack[obj->state_depth * 2]) / (f32)sCarrieChargeStep;
    if ((f64)blend < 0.0) {
        blend = 0.0f;
    }
    if ((f64)blend == 0.0) {
        fig->flags_00 |= 0x8000U;
        sCarrieChargeStep = 0;
        CoreObj_Leaf_0044(obj->state_stack, &obj->state_depth, 1);
    }

    fig->scale_68.y = blend * sCarrieScaleOne;
    sCarrieBlend = blend;
    CharCarrie_Math_0036(obj);
    return NULL;
}

void CharCarrie_Step_0035(s32 unused) {
    CarrieActorState *actor = gWorkMem_0462;
    (void)unused;
    CoreObj_Leaf_0011(actor->work_buf_154, gWorkMem_0160, 0x24U);
}

s32 CharCarrie_Math_0036(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);
    Vec3f *target_pos;
    void *target_raw = gWorkMem_0160;
    const CarrieTargetBuffer *target_buf = target_raw;
    void *root_raw = gGameState.state_field_2960;
    const CarrieBoneNode *player_root = root_raw;
    void *vfx_node = carrie_ptr_from_s32(gGameState.state_field_295C);
    u32 active_mask;
    Vec3f delta;
    CarrieBoneNode *arm_node;
    CarrieBoneNode *hand_node;
    Vec3f hand_vec;
    Vec3f delta_vec;

    target_pos = TransformNode_ResolveBuffer(gWorkMem_0160);
    active_mask = target_buf->flags_00 & 0xE0000000U;

    if (active_mask == 0U) {
        target_pos->x = actor->radius_150->reach_08 * ((f32)coss((u16)player_root->yaw_5E) / 32767.0f);
        target_pos->y = (f32)(actor->height_274 * 0.5);
        target_pos->z = actor->radius_150->reach_08 * -((f32)sins((u16)player_root->yaw_5E) / 32767.0f);
        target_pos->x += player_root->pos_50.x;
        target_pos->y += player_root->pos_50.y;
        target_pos->z += player_root->pos_50.z;
        active_mask = target_buf->flags_00 & 0xE0000000U;
    }

    if (active_mask != 0U) {
        if (actor->state_flags_134 & 0x20000000U) {
            sCarrieBlend = (f32)((f64)sCarrieBlend + 0.2);
            if ((f64)sCarrieBlend > 1.0) {
                sCarrieBlend = 1.0f;
            }
        } else {
            sCarrieBlend = (f32)((f64)sCarrieBlend - 0.2);
            if ((f64)sCarrieBlend < 0.0) {
                sCarrieBlend = 0.0f;
            }
        }

        delta.x = target_pos->x - player_root->pos_50.x;
        delta.y = target_pos->y - player_root->pos_50.y;
        delta.z = target_pos->z - player_root->pos_50.z;
        GfxModel_Math_0019(&delta, &delta, 0, 0x471C, -0x471C, &sCarriePitchA, sCarrieSpinAngle);
        delta.x += player_root->pos_50.x;
        delta.y += player_root->pos_50.y;
        delta.z += player_root->pos_50.z;
        GfxModel_Math_0021(vfx_node, &delta, sCarrieBlend, NULL);
    } else {
        sCarrieBlend = (f32)((f64)sCarrieBlend - 0.2);
        if ((f64)sCarrieBlend < 0.0) {
            sCarrieBlend = 0.0f;
        }
    }

    if (actor->flags_0E & 0x4000U) {
        arm_node = player_root->first_child_14->first_child_14->first_child_14->next_sibling_10;
    } else {
        arm_node = player_root->first_child_14->first_child_14->first_child_14->next_sibling_10->next_sibling_10;
    }
    CoreMath_Step_0098(arm_node);

    if (sCarrieHitFrames != 0) {
        sCarrieAuraAlpha = (f32)((f64)sCarrieAuraAlpha + 0.25);
        if ((f64)sCarrieAuraAlpha > 1.0) {
            sCarrieAuraAlpha = 1.0f;
        }
    } else {
        if (sCarrieBlend != 0.0f) {
            sCarrieAuraAlpha = (f32)((f64)sCarrieAuraAlpha + 0.25);
            if ((f64)sCarrieAuraAlpha > 1.0) {
                sCarrieAuraAlpha = 1.0f;
            }
        }
        if ((f64)sCarrieBlend < 0.75) {
            sCarrieAuraAlpha = (f32)((f64)sCarrieAuraAlpha - 0.2);
            if ((f64)sCarrieAuraAlpha < 0.0) {
                sCarrieAuraAlpha = 0.0f;
            }
        }
    }

    delta.x = target_pos->x - arm_node->world_pos_A8.x;
    delta.y = target_pos->y - arm_node->world_pos_A8.y;
    delta.z = target_pos->z - arm_node->world_pos_A8.z;
    GfxModel_Math_0019(&delta, &delta, sCarriePitchA, 0x471C, -0x471C, &sCarriePitchB, sCarrieSpinAngle);
    GfxModel_Math_0022(vfx_node, &delta, sCarrieAuraAlpha, -1);

    hand_node = arm_node->first_child_14->first_child_14;
    CoreMath_Step_0098(hand_node);

    hand_vec = hand_node->vec_78;
    CoreObj_Math_0100(&hand_vec, 1.0f);

    delta_vec.x = target_pos->x - hand_node->world_pos_A8.x;
    delta_vec.y = target_pos->y - hand_node->world_pos_A8.y;
    delta_vec.z = target_pos->z - hand_node->world_pos_A8.z;
    CoreObj_Math_0100(&delta_vec, 1.0f);

    CharCarrie_Leaf_0037(obj);
    return 0;
}

s32 CharCarrie_Leaf_0037(void *node_raw) {
    CarrieActorState *actor = gWorkMem_0462;
    (void)node_raw;

    if (actor->state_flags_2C8 >= 0) {
        sCarrieSpinAngle += 1;
    }
    return 0;
}

s32 CharCarrie_Leaf_0038(void *node_raw) {
    CarrieOrbNode *obj = node_raw;
    s16 depth;

    if (obj->flags_02 & 0x1000U) {
        CarrieBeamFigure *fig = obj->beam_fig;
        CarrieActorState *actor = carrie_ptr_from_s32(gGameState.state_field_2968);

        if (actor->state_flags_2C8 < 0) {
            return 0;
        }

        if (gGameState.state_field_2BC8 != 0) {
            if (sCarrieLockStateB == 0) {
                sCarrieLockStateB = gGameState.state_field_2BC8;
                sCarrieChargeStepB = 0;
                (void)sCarrieChargeStepB;
                fig->flags_00 |= 0x8000U;
                sCarrieVfxB->flags_00 &= 0xFAFFU;
                CoreObj_Leaf_0047(obj->state_stack, &obj->state_depth, 1);
            }
            return 0;
        }

        if (sCarrieLockStateB != 0) {
            sCarrieLockStateB = 0;
        }
    }

    depth = obj->state_depth + 1;
    obj->state_depth = depth;
    obj->state_stack[depth * 2] += 1;
    carrie_dispatch_alt_state(obj->state_stack[(depth * 2) + 1], obj);
    obj->state_depth -= 1;
    return 0;
}
