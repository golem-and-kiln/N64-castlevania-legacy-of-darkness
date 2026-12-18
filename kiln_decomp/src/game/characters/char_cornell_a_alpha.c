/* Cornell special attack input handling, beam state machine, and model kinematics. */

#include "game_api.h"
#include "characters/char_cornell_a_alpha.h"

#define PACK_U32(hi, lo) ((((hi) & 0xFFFFU) << 16) | ((lo) & 0xFFFFU))

static s16 sAlphaTimer = 0;
static s16 sAlphaBeamStep = 0;
static f32 sAlphaBeamRatio = 0.0f;
static CornellBeamVfx *sAlphaBeamVfx = NULL;
static CornellTrailObj *sAlphaTrailObj = NULL;
static s16 sCornellAngleOffset = 0;

static CornellBetaState sBetaState = { 0, 0, NULL, 0 };
static s32 sAlphaTriggerState = 0;

static const f32 sCornellFormScale[3] = { 1.0f, 1.0f, 1.0f };
static const f32 sCornellPhaseScale[3] = { 1.0f, 1.25f, 1.5f };
static const s32 sCornellBeamLength[10] = { 25, 36, 36, 36, 36, 36, 36, 34, 32, 30 };
static s32 sTransformZeroVec[1] = { 0 };

static u16 sAudioEntryList[6] = {
    0x03F5U, 0x03F7U, 0x040AU, 0x03F5U, 0x0323U, 0x0000U
};

static const u16 sFormVoiceIds[3] = {
    0x0000U, 0x030CU, 0x030DU
};

static u32 sCornellNodeInitData[31] = {
    0x00000062U, 0x060012C0U, 0x4000001EU, 0xFFB6FFD3U, 0x06001328U, 0xC000004BU, 0x00000000U, 0x06001330U,
    0xC0000294U, 0x00000000U, 0x06001390U, 0xC0000285U, 0x00000000U, 0x06001398U, 0xC0000294U, 0x00000000U,
    0x060013F8U, 0xC0000294U, 0x00000000U, 0x06001400U, 0xC0000294U, 0x00000000U, 0x06001460U, 0xC0000285U,
    0x00000000U, 0x06001468U, 0xC0000294U, 0x00000000U, 0x060014C0U, PACK_U32(0x8000U, 0x031DU), 0x00000000U
};

static const u32 sCornellFormDlists[3][10] = {
    {
        0x060012C0U, 0x00000000U, 0x06001330U, 0x00000000U, 0x06001398U,
        0x00000000U, 0x06001400U, 0x00000000U, 0x06001468U, 0x00000000U
    },
    {
        0x060014C8U, 0x00000000U, 0x060015F0U, 0x00000000U, 0x06001648U,
        0x00000000U, 0x060016A0U, 0x00000000U, 0x060016F8U, 0x06001738U
    },
    {
        0x06001810U, 0x060018C0U, 0x06001970U, 0x00000000U, 0x060019C8U,
        0x00000000U, 0x06001A20U, 0x00000000U, 0x06001A78U, 0x00000000U
    }
};

static u32 sAnimTableA[128] = {
    0xA984CE37U, 0x028150A3U, 0xFA82E790U, 0xFFFFC84CU, 0xFFC21884U, 0xF19767EDU, 0x4B080A84U, 0x4DC052ADU,
    0x46BBB21BU, 0x00000001U, 0x99FDD730U, 0x000000EEU, 0xF8832802U, 0x0240803DU, 0x00015017U, 0xFC3EE825U,
    0xF1BD10E4U, 0x0482612AU, 0x043BA0E2U, 0x00000001U, 0x8DC0AD1EU, 0x00000000U, 0x0000078EU, 0x000007ACU,
    0x000007B2U, 0x0000079FU, 0x000007B4U, 0x02BDB7BEU, 0xFF7FA006U, 0x00000001U, 0x747EF250U, 0x00000755U,
    0x003FB6ABU, 0x0000071CU, 0x00BF77E2U, 0x000007ADU, 0x01803FC5U, 0xFCBF605CU, 0xFF803088U, 0x10010001U,
    0x7E7E5128U, 0x000007A0U, 0x003FD747U, 0x000006ABU, 0x003FB71CU, 0x0000101CU, 0x00C027E4U, 0xFFFF9039U,
    0xFF800FE4U, 0x10020001U, PACK_U32(0x8040U, 0x0002U), 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x000007E4U,
    0x000006E4U, 0x000006ABU, 0x000006ABU, 0x00000001U, 0x80C00802U, 0x00000000U, 0x00000000U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x10060004U, 0x81C00802U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, 0x00000001U,
    0x85BE0121U, 0x04BF80BCU, 0x007FD861U, 0x0040205BU, 0x00000034U, 0x01013FBFU, 0x003FCFD5U, 0x007FD7D8U,
    0x0000001CU, 0x00000001U, 0x853D2A3FU, 0x05817163U, 0x00FFB0C1U, 0x008048B6U, 0x00000067U, 0x02026F7FU,
    0x003F9FA9U, 0x007F9FB1U, 0x00000039U, 0x00000001U, 0x893D7344U, 0x048329EAU, 0xFFC0910CU, 0xFCFF3101U,
    0xFDFF60BAU, 0x05C39F57U, 0xFFC0E762U, 0x007FD7A7U, 0x00000055U, 0x00000001U, 0x94FD2C1EU, 0x0384EA71U,
    0x013F3954U, 0xF6BDE117U, 0xF7FF20C7U, 0x0904CF21U, 0x0082F79CU, 0x0000079DU, 0x00000072U, 0x00000003U,
    0x8DBEA390U, 0x0A3FB39BU, 0x00000151U, 0x01C100EFU, 0x00000771U, 0x7540AEE6U, 0x7A025FE1U, 0x7FC2C891U
};

static const u32 sAnimDataA[128] = {
    0x0000000AU, 0x00010000U, 0x0000A000U, 0x0A0000A0U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U,
    0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U,
    0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0xFFF6000AU, 0x00010000U, 0x000F3000U, 0xF3000F30U,
    0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U,
    0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U, 0x001ED001U, 0xED001ED0U,
    0xFFF6000AU, 0x00010000U, 0x00311003U, 0x11003110U, 0x00376003U, 0x76003760U, 0x00376003U, 0x76003760U,
    0x00376003U, 0x76003760U, 0x00376003U, 0x76003760U, 0x00376003U, 0x76003760U, 0x00376003U, 0x76003760U,
    0x00376003U, 0x76003760U, 0x00376003U, 0x76003760U, 0xFFF6000AU, 0x00010000U, 0x00356003U, 0x56003560U,
    0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U,
    0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U, 0x0039C003U, 0x9C0039C0U,
    0xFFF6000AU, 0x00010000U, 0x0039D003U, 0x9D0039D0U, 0x003C2003U, 0xC2003C20U, 0x003C2003U, 0xC2003C20U,
    0x003C2003U, 0xC2003C20U, 0x003C2003U, 0xC2003C20U, 0x003C2003U, 0xC2003C20U, 0x003C2003U, 0xC2003C20U,
    0x003C2003U, 0xC2003C20U, 0x003C2003U, 0xC2003C20U, 0xFFF60001U, 0x00010009U, 0xFFFF0001U, 0x00040009U,
    0xFFFF0001U, 0x00010009U, 0xFFFF0001U, 0x00010009U, 0xFFFF0001U, 0x00010009U, 0xFFFF0001U, 0x00010009U,
    0xFFFF0001U, 0x00030009U, 0xFFFF000AU, 0x40000000U, 0x0000A000U, 0x0A0000A0U, 0x00064000U, 0x64000640U,
    0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U
};

static u32 sAnimTableB[110] = {
    0xA984CE37U, 0x028150A3U, 0xFA82E790U, 0x003FA887U, 0x0201E124U, 0xDADAB696U, 0x4AC2A1A2U, 0x4ABAE9D2U,
    0x5136A105U, 0x00000001U, 0x99FDD730U, 0x000000EEU, 0xF8832802U, 0x02C05895U, 0x03810106U, 0x7AE0BC8AU,
    0xF1BD10E4U, 0x0482612AU, 0x043BA0E2U, 0x00000001U, 0x8DC0AD1DU, 0x00000000U, 0x0000078EU, 0x000007ACU,
    0x00000048U, PACK_U32(0x8020U, 0x04C8U), 0x000000C0U, 0xFE3DA85CU, 0xFF3FA83EU, 0x10030001U, 0x74BEF250U, 0x00000755U,
    0x003FB6ABU, 0x0000071CU, 0x00BF77E2U, PACK_U32(0x8020U, 0x03ADU), 0x01803FC5U, 0xFCBF605CU, 0xFF803088U, 0x00000001U,
    0x7E7E5127U, 0x000007A0U, 0x003FD747U, 0x000006ABU, 0x003FB71CU, PACK_U32(0x801FU, 0xF41CU), 0x00C027E4U, 0xFFFF9039U,
    0xFF800FE4U, 0x00000001U, PACK_U32(0x8040U, 0x0001U), 0x00000000U, 0x00000000U, 0x00000000U, 0x00000000U, PACK_U32(0x8020U, 0x03E4U),
    0x000006E4U, 0x000006ABU, 0x000006ABU, 0x10060001U, 0x80C00802U, 0x00000000U, 0x00000000U, 0x00000000U,
    0x00000000U, PACK_U32(0x8020U, 0x0400U), 0x00000000U, 0x00000000U, 0x00000000U, 0x00000004U, 0x81C00802U, 0x00000000U,
    0x00000000U, 0x00000000U, 0x00000000U, PACK_U32(0x8020U, 0x0400U), 0x00000000U, 0x00000000U, 0x00000000U, 0x10150002U,
    0x853D2A3FU, 0x00028939U, 0x000000ABU, 0x0000E08EU, 0x00000067U, PACK_U32(0x8020U, 0x037CU), 0x000007C7U, 0x000007CFU,
    0x00000039U, 0x00000002U, 0x94BD2C19U, 0x00051A73U, 0x00000155U, 0x0001C91CU, 0x000000CEU, PACK_U32(0x8020U, 0x02F8U),
    0x0000078EU, 0x0000079DU, 0x00000072U, 0x00000003U, 0x8D3E9381U, 0x0A3FB39BU, 0x00000151U, 0x01C100EFU,
    0x00000771U, PACK_U32(0x8020U, 0x035CU), 0x00000702U, 0x00000755U, 0x0000077EU, 0x40000000U
};

static const u32 sAnimDataB[112] = {
    0x0000000AU, 0x00010000U, 0x0000A000U, 0x0A0000A0U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U,
    0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U,
    0x00064000U, 0x64000640U, 0x00064000U, 0x64000640U, 0xFFF6000AU, 0x00010000U, 0x000D7000U, 0xD7000D70U,
    0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U,
    0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U, 0x001D0001U, 0xD0001D00U,
    0xFFF6000AU, 0x00010000U, 0x002AD002U, 0xAD002AD0U, 0x0033D003U, 0x3D0033D0U, 0x0033D003U, 0x3D0033D0U,
    0x0033D003U, 0x3D0033D0U, 0x0033D003U, 0x3D0033D0U, 0x0033D003U, 0x3D0033D0U, 0x0033D003U, 0x3D0033D0U,
    0x0033D003U, 0x3D0033D0U, 0x0033D003U, 0x3D0033D0U, 0xFFF6000AU, 0x00010000U, 0x00343003U, 0x43003430U,
    0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U,
    0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U, 0x00392003U, 0x92003920U,
    0xFFF60001U, 0x00010009U, 0xFFFF0001U, 0x00010009U, 0xFFFF0001U, 0x00040009U, 0xFFFF0001U, 0x00020009U,
    0xFFFF0001U, 0x00020009U, 0xFFFF0001U, 0x00030009U, 0xFFFF000AU, 0x40000000U, 0x0012F001U, 0x2F0012F0U,
    0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U,
    0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U, 0x00226002U, 0x26002260U
};

static s32 ptr_to_s32(void *ptr) {
    s32 bits = 0;
    memcpy(&bits, &ptr, sizeof(bits) < sizeof(ptr) ? sizeof(bits) : sizeof(ptr));
    return bits;
}

static void reset_hit_box_flags(CornellHitBox *box) {
    if (box == NULL) {
        return;
    }
    box->flags &= 0xF0ECU;
    box->active_a = 0;
    box->active_b = 0;
    box->flags |= 0x80U;
    box->flags &= 0x7FFFU;
    box->hit_cooldown_63 = 0;
    box->flags &= 0xFFBFU;
}

static void dispatch_alpha_state(CornellActorNode *actor, u8 state_idx) {
    switch (state_idx) {
    case CORNELL_ALPHA_STATE_INIT:
        CharCornellA_Math_0024(actor);
        break;
    case CORNELL_ALPHA_STATE_SETUP:
        CharCornellA_Math_0025(actor);
        break;
    case CORNELL_ALPHA_STATE_RAMP_UP:
        CharCornellA_Math_0026(actor);
        break;
    case CORNELL_ALPHA_STATE_HOLD:
        CharCornellA_Math_0027(actor);
        break;
    case CORNELL_ALPHA_STATE_RAMP_DOWN:
        CharCornellA_Math_0028(actor);
        break;
    default:
        break;
    }
}

static void dispatch_beta_state(CornellActorNode *actor, u8 state_idx) {
    switch (state_idx) {
    case CORNELL_BETA_STATE_0:
        CharCornellA_Math_0035(actor);
        break;
    case CORNELL_BETA_STATE_1:
        CharCornellA_Step_0036(actor);
        break;
    case CORNELL_BETA_STATE_2:
        CharCornellA_Math_0037(actor);
        break;
    case CORNELL_BETA_STATE_3:
        CharCornellA_Math_0038(actor);
        break;
    case CORNELL_BETA_STATE_4:
        CharCornellA_Math_0039(actor);
        break;
    default:
        break;
    }
}

u16 CharCornellA_Step_0021(void *node) {
    CornellInputNode *input_node = node;
    CornellInputFilter *filter = input_node->filter;
    CornellButtonSlot *slot = &filter->state;
    void *pad_raw = &gWorkMem_0110;
    const CornellPadState *pad = pad_raw;
    void *spell_raw = &gStaticData_0162;
    const s16 *spell_tbl = spell_raw;
    u16 flags;
    u16 mask;
    u16 result = 0;

    if (slot->flags & 0x8880U) {
        return 0;
    }

    flags = slot->flags & ~0x3330U;
    slot->flags = flags;

    if ((pad->active_a != 0) && (pad->pressed_a & 0x4000U)) {
        slot->flags = flags | 0x2000U;
    } else if (((pad->active_a == 0) || !(pad->held_a & 0x4000U)) && (pad->active_b != 0) && (pad->pressed_b & 0x4000U)) {
        slot->flags |= 0x1000U;
    }

    if ((pad->active_a != 0) && (pad->pressed_a & 0x0002U)) {
        slot->flags |= 0x0200U;
    } else if (((pad->active_a == 0) || !(pad->held_a & 0x0002U)) && (pad->active_b != 0) && (pad->pressed_b & 0x0002U)) {
        slot->flags |= 0x0100U;
    }

    if ((pad->active_a != 0) && (pad->pressed_a & 0x0004U)) {
        slot->flags |= 0x0020U;
    } else if (((pad->active_a == 0) || !(pad->held_a & 0x0004U)) && (pad->active_b != 0) && (pad->pressed_b & 0x0004U)) {
        slot->flags |= 0x0010U;
    }

    flags = slot->flags;
    if (flags & 0x0008U) {
        flags &= ~0x2000U;
        slot->flags = flags;
        if ((pad->active_a != 0) && (pad->held_a & 0x0002U)) {
            slot->flags = flags | 0x0200U;
        }
        if ((pad->active_a != 0) && (pad->held_a & 0x0004U)) {
            slot->flags |= 0x0020U;
        }
    }

    flags = slot->flags;
    if ((flags & 0x0004U) && (flags & 0x0400U)) {
        flags &= 0xFDFFU;
        slot->flags = flags;
    }

    if (flags & 0x0002U) {
        if ((pad->active_a != 0) && (pad->held_a & 0x0002U)) {
            flags |= 0x0200U;
            slot->flags = flags;
        }
        if (flags & 0x0040U) {
            flags &= 0xFFDFU;
            slot->flags = flags;
        }
    }

    if (filter->attr_flags & 0x04000000U) {
        flags &= 0xDFFFU;
        slot->flags = flags;
    }

    if (flags & 0x0020U) {
        if (gGameState.state_field_287E != 0) {
            s32 tbl_idx = (gGameState.state_field_2B58 * 4) + gGameState.state_field_287E;
            if (UiMenu_Leaf_0058(2, spell_tbl[tbl_idx]) < 0) {
                slot->flags &= 0xFFDFU;
            }
        } else {
            slot->flags = flags & 0xFFDFU;
        }
    }

    switch (input_node->mode) {
    case CORNELL_INPUT_MODE_1:
        flags = slot->flags;
        if (flags & 0x2000U) {
            flags |= 0x8000U;
            slot->flags = flags;
            return flags & 0x8880U;
        }
        if (flags & 0x0200U) {
            flags |= 0x0800U;
            slot->flags = flags;
            return flags & 0x8880U;
        }
        if (flags & 0x0020U) {
            flags |= 0x0080U;
            slot->flags = flags;
        }
        return flags & 0x8880U;

    case CORNELL_INPUT_MODE_7:
        flags = slot->flags;
        if (flags & 0x2000U) {
            slot->flags = flags | 0x8000U;
            return 0;
        }
        if (flags & 0x0200U) {
            slot->flags = flags | 0x0800U;
        } else if (flags & 0x0020U) {
            slot->flags = flags | 0x0080U;
        }
        return 0;

    case CORNELL_INPUT_MODE_9:
        flags = slot->flags;
        if (input_node->submode == 2) {
            if (flags & 0x0200U) {
                flags |= 0x0800U;
                slot->flags = flags;
                return flags & 0x8880U;
            }
            if (flags & 0x0020U) {
                flags |= 0x0080U;
                slot->flags = flags;
                return flags & 0x8880U;
            }
        } else if (input_node->submode == 6) {
            if (flags & 0x0200U) {
                flags |= 0x0800U;
                slot->flags = flags;
            }
        }
        return flags & 0x8880U;

    case CORNELL_INPUT_MODE_10:
        flags = slot->flags;
        if (flags & 0x2000U) {
            slot->flags = flags | 0x8000U;
        } else if (flags & 0x0200U) {
            slot->flags = flags | 0x0800U;
        } else if (flags & 0x0020U) {
            slot->flags = flags | 0x0080U;
        }
        mask = slot->mask;
        if (mask & 0x8000U) {
            result = slot->flags & 0x8000U;
        }
        if (mask & 0x0800U) {
            result |= (slot->flags & 0x0800U);
        }
        if (mask & 0x0080U) {
            result |= (slot->flags & 0x0080U);
        }
        return result;

    case CORNELL_INPUT_MODE_4:
        flags = slot->flags;
        if (flags & 0x0200U) {
            slot->flags = flags | 0x0800U;
        }
        return 0;

    default:
        return 0;
    }
}

void * CharCornellA_Leaf_0022(void *node) {
    CornellActorNode *actor = node;
    s16 depth = actor->state_depth + 1;
    u8 state_idx;

    actor->state_depth = depth;
    actor->state_stack[depth * 2] += 1;
    state_idx = actor->state_stack[(depth * 2) + 1];
    switch (state_idx) {
    case CORNELL_SUBSTEP_0:
        CharCornellA_Step_0023(actor);
        break;
    case CORNELL_SUBSTEP_1:
        CharCornellA_Leaf_0034(actor);
        break;
    case CORNELL_SUBSTEP_2:
        CharCornellA_Leaf_0043(actor);
        break;
    default:
        break;
    }
    actor->state_depth -= 1;
    return NULL;
}

s32 CharCornellA_Step_0023(void *node) {
    CornellActorNode *actor = node;
    s16 depth;
    u8 state_idx;

    if (actor->flags & 0x1000U) {
        CornellFigNode *fig = actor->figure;
        CornellPlayerWork *player_work = NULL;

        memcpy(&player_work, &gGameState.state_field_2968, sizeof(player_work));
        if (player_work->status_flags < 0) {
            CharCornellA_Math_0030(actor);
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sAlphaTriggerState == 0) {
                sAlphaTriggerState = gGameState.state_field_2BC8;
                sAlphaTimer = 0;
                fig->flags |= 0x8000U;
                sAlphaBeamVfx->flags &= 0xFAFFU;
                CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 1);
            }
            return 0;
        }
        if (sAlphaTriggerState != 0) {
            sAlphaTriggerState = 0;
        }
    }

    depth = actor->state_depth + 1;
    actor->state_depth = depth;
    actor->state_stack[depth * 2] += 1;
    state_idx = actor->state_stack[(depth * 2) + 1];
    dispatch_alpha_state(actor, state_idx);
    actor->state_depth -= 1;
    return 0;
}

void * CharCornellA_Math_0024(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    CornellFigNode *fig;
    CornellFigNode *child_leaf;
    CornellFigNode *joint_nine;
    CornellAnimState *anim;
    CornellBeamVfx *vfx;
    CornellTrailObj *trail;
    void *static_arg_raw = &gStaticData_1622;
    void *static_arg = NULL;
    void *init_data_raw = sCornellNodeInitData;
    void *fn_save_raw = InputSave_Leaf_0054;
    void *rgba_raw;
    f32 work_394_f = 0.0f;
    s32 i;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    memcpy(&static_arg, static_arg_raw, sizeof(static_arg));
    fig = CoreObj_Math_0135(0x10, static_arg, init_data_raw);
    actor->figure = fig;
    fig->flags |= 0x8000U;
    fig->flags_hi |= 0x0080U;

    child_leaf = fig;
    for (i = 0; i < 10; i++) {
        child_leaf = child_leaf->first_child;
    }
    child_leaf->flags |= 0x0008U;
    child_leaf->flags_hi |= 0x0060U;

    fig->first_child->first_child->first_child->attach_link = fig->first_child;
    fig->color_or_id = -1;
    fig->rgba = CVL_FLAG_HIGH_BIT32 | 0x017700FFU;
    fig->flags_hi |= 0x0800U;
    fig->flags_hi |= 0x0400U;

    anim = &player_work->anim_state;
    CoreMath_Step_0055(anim, 0xA, 4, ptr_to_s32(fn_save_raw), 0);
    memcpy(&work_394_f, &gWorkMem_0394, sizeof(work_394_f));
    CoreMath_Step_0081(anim, 0, sAnimTableA, work_394_f, CoreMath_Step_0078);
    anim->slots[anim->active_slot & 1].table = sAnimDataA;

    vfx = GfxVfx_Step_0012(fig, 1, 0x500);
    sAlphaBeamVfx = vfx;
    if (vfx == NULL) {
        actor->callback(actor);
        return NULL;
    }

    vfx->mode_flags &= 0xF9FFU;
    vfx->mode_flags &= 0x8FFFU;
    vfx->flags &= 0xFAFFU;
    vfx->kind = 2;
    vfx->scale_param = 0x3E8;
    vfx->width = 10.0f;

    joint_nine = fig;
    for (i = 0; i < 9; i++) {
        joint_nine = joint_nine->first_child;
    }
    rgba_raw = &joint_nine->mtx[0];
    GfxVfx_Step_0221(-0x1E, 0, 0, 0x2D, 0, 0, (s32)0xFF407F00U, (s32)0xAF006118U, 1,
                     actor, ptr_to_s32(rgba_raw));

    reset_hit_box_flags(actor->hit_box);
    if (actor->hit_box != NULL) {
        actor->hit_box->hit_mode_60 = 4;
    }

    trail = ObjectNode_CreateChild(&gWorkMem_0458, 0x8C);
    sAlphaTrailObj = trail;
    if (trail != NULL) {
        trail->color = 0xFFFF40FFU;
        trail->owner = actor;
        trail->param_40 = 5.0f;
        trail->param_44 = 50.0f;
        trail->flags |= 0x8000U;
    }

    actor->flags |= 0x1000U;
    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    actor->state_stack[actor->state_depth * 2] += 1;
    dispatch_alpha_state(actor, actor->state_stack[(actor->state_depth * 2) + 1]);
    return NULL;
}

void * CharCornellA_Math_0025(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    CornellFigNode *fig;
    void *pflags_raw = NULL;
    const u32 *player_flags;
    void *pobj_raw = NULL;
    CornellPlayerObject *player_obj;
    CornellAnimState *anim;
    CornellHitBox *box;
    f32 scale_val;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    memcpy(&pflags_raw, &gGameState.state_field_2964, sizeof(pflags_raw));
    player_flags = pflags_raw;
    fig = actor->figure;

    if (!(player_work->flags_0C & 0x0008U)) {
        return NULL;
    }

    fig->flags &= 0x7FFFU;
    sAlphaBeamStep = 0;
    if (player_work->form != gGameState.state_field_2B62) {
        player_work->form = gGameState.state_field_2B62;
        CharCornellA_Leaf_0033(actor);
        sAlphaBeamVfx->scale_param = (s16)(sCornellPhaseScale[player_work->form] * 1000.0f);
    }

    scale_val = (f32)(sCornellFormScale[player_work->form] * 0.1);
    fig->scale.z = scale_val;
    fig->scale.y = scale_val;
    fig->scale.x = scale_val;
    player_work->attr_flags |= 0x40000000U;

    anim = &player_work->anim_state;
    if (*player_flags & 8U) {
        anim->slots[anim->active_slot & 1].frame = 0;
        CoreMath_Step_0081(anim, 0, sAnimTableB, gGameState.state_field_000C, CoreMath_Step_0078);
        anim->slots[anim->active_slot & 1].table = sAnimDataB;
    } else {
        anim->slots[anim->active_slot & 1].frame = 0;
        CoreMath_Step_0081(anim, 0, sAnimTableA, gGameState.state_field_000C, CoreMath_Step_0078);
        anim->slots[anim->active_slot & 1].table = sAnimDataA;
    }

    box = actor->hit_box;
    reset_hit_box_flags(box);
    if ((box != NULL) && !(box->flags & 0x0100U)) {
        box->active_a = 1;
        box->hit_val_a = 0x32;
        box->flags &= 0xFF7FU;
        box->flags |= 0x0010U;
    }
    if ((box != NULL) && !(box->flags & 0x0200U)) {
        box->active_b = 8;
        box->hit_val_b = 0x19;
        box->flags &= 0xFF7FU;
        box->flags |= 0x0018U;
    }

    if (box != NULL) {
        switch (player_work->form) {
        case CORNELL_FORM_0:
            GfxVfx_Leaf_0223(0xC8408C00U, 0x32004018U, box);
            break;
        case CORNELL_FORM_1:
            GfxVfx_Leaf_0223(0x9040C000U, 0xB8006018U, box);
            break;
        case CORNELL_FORM_2:
            GfxVfx_Leaf_0223(0xB040F800U, 0x30004018U, box);
            break;
        default:
            break;
        }
    }

    Audio_TriggerIndexedEntry(sAudioEntryList, 0);
    memcpy(&pobj_raw, &gWorkMem_0460, sizeof(pobj_raw));
    player_obj = pobj_raw;
    Archive_Math_0176(0x244, &player_obj->pos);
    if (player_work->form != 0) {
        Archive_Math_0176(sFormVoiceIds[player_work->form], &player_obj->pos);
    }

    CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    actor->state_stack[actor->state_depth * 2] += 1;
    dispatch_alpha_state(actor, actor->state_stack[(actor->state_depth * 2) + 1]);
    return NULL;
}

s32 CharCornellA_Math_0026(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    u32 work_160_word = 0;
    f32 ratio;
    f64 ratio_d;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    CharCornellA_Step_0029(0);

    sAlphaTimer += 1;
    ratio = (f32)((f64)sAlphaTimer / 5.0);
    ratio_d = (f64)ratio;
    if (ratio_d > 1.0) {
        ratio = 1.0f;
        ratio_d = 1.0;
    }
    if (ratio_d == 1.0) {
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
    }

    memcpy(&work_160_word, &gWorkMem_0160, sizeof(work_160_word));
    if ((player_work->flags_0E & 0x1000U) && ((work_160_word >> 29) != 0) && !(player_work->flags_0C & 0x4000U)) {
        Vec3f *target_pos = TransformNode_ResolveBuffer(&gWorkMem_0160);
        void *pobj_raw = NULL;
        CornellPlayerObject *player_obj;
        f32 dx;
        f32 dz;
        s16 cur_yaw;
        s16 target_yaw;
        s16 delta_yaw;

        memcpy(&pobj_raw, &gWorkMem_0460, sizeof(pobj_raw));
        player_obj = pobj_raw;
        dx = target_pos->x - player_obj->pos.x;
        dz = target_pos->z - player_obj->pos.z;
        cur_yaw = player_obj->yaw;
        target_yaw = CoreObj_Math_0111(-dz, dx);
        delta_yaw = (s16)(target_yaw - cur_yaw);
        player_obj->yaw = (s16)((f32)cur_yaw + ((f32)delta_yaw * ratio));
    }

    sAlphaBeamRatio = ratio;
    CharCornellA_Math_0030(actor);
    return 0;
}

void * CharCornellA_Math_0027(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    CharCornellA_Step_0029(0);

    if (!(player_work->flags_0C & 0x0008U)) {
        sAlphaTimer = 5;
        player_work->attr_flags &= 0xBFFFFFFFU;
        CoreObj_Leaf_0039(actor->state_stack, &actor->state_depth);
        actor->state_stack[actor->state_depth * 2] += 1;
        dispatch_alpha_state(actor, actor->state_stack[(actor->state_depth * 2) + 1]);
        return NULL;
    }

    sAlphaBeamRatio = 1.0f;
    CharCornellA_Math_0030(actor);
    return NULL;
}

void * CharCornellA_Math_0028(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    CornellFigNode *fig = actor->figure;
    f32 ratio;
    f64 ratio_d;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    CharCornellA_Step_0029(0);

    if (player_work->flags_0C & 0x0008U) {
        sAlphaTimer = (s16)((sAlphaTimer - actor->state_stack[actor->state_depth * 2]) + 1);
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
        actor->state_stack[actor->state_depth * 2] += 1;
        dispatch_alpha_state(actor, actor->state_stack[(actor->state_depth * 2) + 1]);
        return NULL;
    }

    ratio = (f32)(sAlphaTimer - actor->state_stack[actor->state_depth * 2]) / (f32)sAlphaTimer;
    ratio_d = (f64)ratio;
    if (ratio_d < 0.0) {
        ratio = 0.0f;
        ratio_d = 0.0;
    }
    if (ratio_d == 0.0) {
        fig->flags |= 0x8000U;
        sAlphaTimer = 0;
        reset_hit_box_flags(actor->hit_box);
        sAlphaBeamVfx->flags &= 0xFAFFU;
        CoreObj_Leaf_0044(actor->state_stack, &actor->state_depth, 1);
    }

    sAlphaBeamRatio = ratio;
    CharCornellA_Math_0030(actor);
    return NULL;
}

void CharCornellA_Step_0029(s32 unused) {
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    s16 step = sAlphaBeamStep;

    (void)unused;
    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;

    if ((step < 7) && (player_work->attr_flags & 0x40000000U)) {
        CoreObj_Leaf_0011(&player_work->transform_buf, &gWorkMem_0160, 0x24U);
    }
    if (step == 6) {
        GfxModel_Leaf_0018(&gWorkMem_0160);
    }
}

s32 CharCornellA_Math_0030(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    void *pobj_raw = NULL;
    CornellPlayerObject *player_obj;
    CornellFigNode *fig = actor->figure;
    Vec3f *target_pos;
    CornellPlayerObject *bone;
    CornellFigNode *fig_child;
    u32 work_160_word = 0;
    Vec3f aim_vec;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 step;
    s16 angle_delta;
    f64 angle_d;
    f32 beam_scale;
    s32 i;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    memcpy(&pobj_raw, &gWorkMem_0460, sizeof(pobj_raw));
    player_obj = pobj_raw;
    target_pos = TransformNode_ResolveBuffer(&gWorkMem_0160);
    memcpy(&work_160_word, &gWorkMem_0160, sizeof(work_160_word));

    if ((work_160_word >> 29) != 0) {
        Vec3f cam_pos;
        Vec3f *cam_target_ptr = NULL;

        aim_vec.x = target_pos->x - player_obj->pos.x;
        aim_vec.y = target_pos->y - player_obj->pos.y;
        aim_vec.z = target_pos->z - player_obj->pos.z;
        GfxModel_Math_0019(&aim_vec, &aim_vec, 0, 0x471C, -0x471C, sTransformZeroVec, sAlphaBeamStep);

        memcpy(&cam_pos, gGameState.state_field_2960 + 0x50, sizeof(cam_pos));
        aim_vec.x += cam_pos.x;
        aim_vec.y += cam_pos.y;
        aim_vec.z += cam_pos.z;
        memcpy(&cam_target_ptr, &gGameState.state_field_295C, sizeof(cam_target_ptr));
        GfxModel_Math_0021(cam_target_ptr, &aim_vec, sAlphaBeamRatio, &gGameState);
    }

    if (player_work->status_flags >= 0) {
        CoreMath_Math_0092(&player_work->anim_state, fig);
    }

    if (player_work->flags_0E & 0x4000U) {
        bone = player_obj->first_child->first_child->first_child->next_sibling->first_child->first_child;
    } else {
        bone = player_obj->first_child->first_child->first_child->next_sibling->next_sibling->first_child->first_child;
    }
    CoreMath_Step_0098(bone);

    fig->pos.x = bone->world_pos.x;
    fig->pos.y = bone->world_pos.y;
    fig->pos.z = bone->world_pos.z;

    if ((work_160_word >> 29) != 0) {
        dx = target_pos->x - fig->pos.x;
        dy = target_pos->y - fig->pos.y;
        dz = target_pos->z - fig->pos.z;
    } else {
        dx = (f32)(((f32)coss(player_obj->yaw) / 32767.0f) * 100.0 + player_obj->pos.x) - fig->pos.x;
        dy = (f32)((f64)player_work->height_offset * 0.5 + player_obj->pos.y) - fig->pos.y;
        dz = (f32)(-((f32)sins(player_obj->yaw) / 32767.0f) * 100.0 + player_obj->pos.z) - fig->pos.z;
    }

    step = sAlphaBeamStep;
    angle_delta = (s16)(CoreObj_Math_0111(-dz, dx) - player_obj->yaw);
    if (step == 0) {
        sCornellAngleOffset = 0;
    }

    if ((sCornellAngleOffset != 0) || ((f64)angle_delta < -16384.000396728516) || ((f64)angle_delta > 16384.000396728516)) {
        f32 horiz_dist = __osSdkHelper_118((dz * dz) + (dx * dx));
        s16 clamped_angle;
        u16 yaw_sum;

        if (sCornellAngleOffset != 0) {
            clamped_angle = sCornellAngleOffset;
        } else {
            clamped_angle = (angle_delta < 0) ? -0x4000 : 0x4000;
            sCornellAngleOffset = clamped_angle;
        }
        yaw_sum = (u16)(player_obj->yaw + clamped_angle);
        dx = ((f32)coss(yaw_sum) / 32767.0f) * horiz_dist;
        dz = -((f32)sins(yaw_sum) / 32767.0f) * horiz_dist;
        angle_d = (f64)clamped_angle;
    } else {
        angle_d = (f64)angle_delta;
    }

    beam_scale = (f32)((f64)sCornellFormScale[player_work->form] * 0.1);
    if ((step >= 5) && (step < 0xF)) {
        f32 ray_len = (f32)sCornellBeamLength[step - 5];
        Vec3f ray_dir;
        CornellRayHit hit_res;
        f32 pos_tol = 0.1f;
        f32 neg_tol = -0.1f;
        s32 pos_tol_bits = 0;
        s32 neg_tol_bits = 0;

        ray_dir.x = dx;
        ray_dir.y = dy;
        ray_dir.z = dz;
        CoreObj_Math_0100(&ray_dir, ray_len);
        memcpy(&pos_tol_bits, &pos_tol, sizeof(pos_tol_bits));
        memcpy(&neg_tol_bits, &neg_tol, sizeof(neg_tol_bits));
        GfxRender_Math_0095(&fig->pos, &ray_dir, pos_tol_bits, neg_tol_bits, &hit_res);
        if (hit_res.flags & 0x10000000U) {
            fig->scale.x = beam_scale * (hit_res.hit_dist / ray_len);
        }
    }

    CoreMath_Math_0001(fig, (s16)(angle_d * 0.5), dx, dy, dz);
    CoreObj_Math_0089(&fig->mtx[0], &fig->pos, &fig->rot);

    fig_child = fig;
    for (i = 0; i < 9; i++) {
        fig_child = fig_child->first_child;
    }
    CoreMath_Step_0098(fig_child);

    if ((sAlphaTrailObj != NULL) && (player_work->form == 2)) {
        CornellFigNode *bone5 = fig;
        for (i = 0; i < 5; i++) {
            bone5 = bone5->first_child;
        }
        sAlphaTrailObj->pos.x = bone5->world_pos.x;
        sAlphaTrailObj->pos.y = bone5->world_pos.y;
        sAlphaTrailObj->pos.z = bone5->world_pos.z;
        if (sAlphaBeamStep == 2) {
            sAlphaTrailObj->flags &= 0x7FFFU;
        }
        if (sAlphaBeamStep == 0xF) {
            sAlphaTrailObj->flags |= 0x8000U;
        }
    }

    CharCornellA_Leaf_0031(actor);
    return 0;
}

s32 CharCornellA_Leaf_0031(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    CornellFigNode *fig = actor->figure;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;

    if (sAlphaBeamStep == 2) {
        sAlphaBeamVfx->flags |= 0x0500U;
    }
    if (sAlphaBeamStep == 0xE) {
        sAlphaBeamVfx->flags &= 0xFAFFU;
    }

    if (sAlphaBeamVfx->flags & 0x0100U) {
        CornellFigNode *bone10 = fig;
        f32 dx;
        f32 dy;
        f32 dz;
        f32 half_dist;
        s32 i;

        for (i = 0; i < 10; i++) {
            bone10 = bone10->first_child;
        }
        sAlphaBeamVfx->max_len = (f32)((f64)fig->scale.z * 25.0);
        dx = (f32)((bone10->world_pos.x - fig->world_pos.x) * 1.3);
        dy = (f32)((bone10->world_pos.y - fig->world_pos.y) * 1.3);
        dz = (f32)((bone10->world_pos.z - fig->world_pos.z) * 1.3);
        half_dist = (f32)((f64)__osSdkHelper_118((dx * dx) + (dy * dy) + (dz * dz)) * 0.5);

        if (sAlphaBeamVfx->max_len < half_dist) {
            f64 t = (f64)(sAlphaBeamVfx->max_len / half_dist);
            f32 t_rem = (f32)(1.0 - t);
            f32 t_half = (f32)(t * 0.5);

            sAlphaBeamVfx->delta_pos.x = dx * t_rem;
            sAlphaBeamVfx->mid_pos.x = fig->world_pos.x + (dx * t_half);
            sAlphaBeamVfx->tip_pos.x = sAlphaBeamVfx->delta_pos.x + sAlphaBeamVfx->mid_pos.x;

            sAlphaBeamVfx->delta_pos.y = dy * t_rem;
            sAlphaBeamVfx->mid_pos.y = fig->world_pos.y + (dy * t_half);
            sAlphaBeamVfx->tip_pos.y = sAlphaBeamVfx->delta_pos.y + sAlphaBeamVfx->mid_pos.y;

            sAlphaBeamVfx->delta_pos.z = dz * t_rem;
            sAlphaBeamVfx->mid_pos.z = fig->world_pos.z + (dz * t_half);
            sAlphaBeamVfx->tip_pos.z = sAlphaBeamVfx->delta_pos.z + sAlphaBeamVfx->mid_pos.z;

            sAlphaBeamVfx->flags |= 0x0060U;
        }
    }

    if (player_work->status_flags >= 0) {
        sAlphaBeamStep += 1;
    }
    return 0;
}

void CharCornellA_Leaf_0032(void *fig_ptr, s32 unused, void *cursor_ptr) {
    CornellFigNode *fig = fig_ptr;
    const u32 **cursor = cursor_ptr;

    (void)unused;
    fig->dlist_ptr = **cursor;
    *cursor += 1;
}

s32 CharCornellA_Leaf_0033(void *node) {
    CornellActorNode *actor = node;
    void *pw_raw = NULL;
    CornellPlayerWork *player_work;
    CornellFigNode *fig = actor->figure;
    const u32 *cursor;
    void (*cb_fn)(void *, s32, void *) = CharCornellA_Leaf_0032;
    void *cb_raw = NULL;
    void *cur_raw = &cursor;

    memcpy(&pw_raw, &gWorkMem_0462, sizeof(pw_raw));
    player_work = pw_raw;
    cursor = sCornellFormDlists[player_work->form];
    memcpy(&cb_raw, &cb_fn, sizeof(cb_raw) < sizeof(cb_fn) ? sizeof(cb_raw) : sizeof(cb_fn));

    CoreObj_Leaf_0115(fig->first_child, cb_raw, 0, ptr_to_s32(cur_raw));
    if (player_work->form == 2) {
        fig->flags |= 0x0200U;
        fig->first_child->first_child->first_child->dlist_seg_addr = CVL_SEG06_OFF_001920;
    } else {
        fig->flags &= 0xFDFFU;
        fig->first_child->first_child->first_child->dlist_seg_addr = 0;
    }
    return 0;
}

s32 CharCornellA_Leaf_0034(void *node) {
    CornellActorNode *actor = node;
    s16 depth;
    u8 state_idx;

    if (actor->flags & 0x1000U) {
        CornellFigNode *fig = actor->figure;
        CornellPlayerWork *player_work = NULL;

        memcpy(&player_work, &gGameState.state_field_2968, sizeof(player_work));
        if (player_work->status_flags < 0) {
            return 0;
        }
        if (gGameState.state_field_2BC8 != 0) {
            if (sBetaState.trigger_state == 0) {
                sBetaState.trigger_state = gGameState.state_field_2BC8;
                sBetaState.timer = 0;
                fig->flags |= 0x8000U;
                sBetaState.beam_vfx->flags &= 0xFAFFU;
                CoreObj_Leaf_0047(actor->state_stack, &actor->state_depth, 1);
            }
            return 0;
        }
        if (sBetaState.trigger_state != 0) {
            sBetaState.trigger_state = 0;
        }
    }

    depth = actor->state_depth + 1;
    actor->state_depth = depth;
    actor->state_stack[depth * 2] += 1;
    state_idx = actor->state_stack[(depth * 2) + 1];
    dispatch_beta_state(actor, state_idx);
    actor->state_depth -= 1;
    return 0;
}
