/*
 * HUD and pause animation helpers: collision hit dispatch, timeline command
 * execution, banked segment lookup, and 20/30 fps keyframe scaling.
 */

#include "game_api.h"
#include "ui/hud_and_pause_beta.h"

void UiHud_Math_0049(s32 unused_flags, void *node, s16 hit_param) {
    UiHudActor *actor = node;
    UiHudCollisionInfo hit_info;
    s16 *selected = NULL;
    u32 flags;

    (void)unused_flags;

    GfxRender_Math_0090(actor->target_block, &hit_info);
    flags = hit_info.flags;

    if ((flags & 0x20000000U) != 0U && (flags & 0x08000000U) != 0U) {
        if ((flags & 0x00400000U) != 0U) {
            if (-hit_info.secondary_dist < hit_info.primary_dist) {
                selected = hit_info.secondary_ptr;
            } else {
                selected = hit_info.primary_ptr;
            }
        } else if ((flags & 0x00800000U) != 0U) {
            if ((flags & 0x00008000U) != 0U) {
                selected = hit_info.primary_ptr;
            } else if ((flags & 0x00000800U) != 0U) {
                selected = hit_info.secondary_ptr;
            }
        }
    }

    if (selected != NULL) {
        GfxRender_Step_0106(*selected, hit_param, actor->target_block);
    }
}

void UiHud_Math_0050(void *actor_ptr, void *entry_ptr, void *state_ctx, s32 unused_param) {
    UiHudActor *actor = actor_ptr;
    UiHudTimelineEntry *entry = entry_ptr;
    void *raw_tables = gStaticData_1687;
    const s16 *const *anim_tables = raw_tables;
    void *raw_hud_ptr = &gGameState.state_field_2968;
    UiHudActor *const *hud_slot = raw_hud_ptr;
    UiHudActor *hud_actor = *hud_slot;
    s8 anim_slot = entry->anim_slot;
    s32 anim_id = anim_tables[gGameState.char_overlay_index][anim_slot];
    f32 speed = gGameState.state_field_000C;
    s32 speed_bits = 0;
    s32 result;

    (void)unused_param;

    if (anim_slot != 7) {
        if (actor->use_rate_scale != 0) {
            speed = actor->anim_speed * gGameState.state_field_000C;
        }
        memcpy(&speed_bits, &speed, sizeof(speed_bits));
        InputSave_Step_0066(hud_actor->target_block, gStaticData_0056, anim_id, speed_bits);
    } else {
        memcpy(&speed_bits, &speed, sizeof(speed_bits));
        InputSave_Step_0073(hud_actor->target_block, gStaticData_0056, anim_id, speed_bits);
    }

    result = CoreMath_Math_0092(hud_actor->target_block, state_ctx);
    if (result == -2) {
        CoreMath_Step_0087(hud_actor->target_block);
    }

    if (result == 0xFE) {
        s8 cur_slot = entry->anim_slot;
        if (cur_slot == 3 || cur_slot == 4 || cur_slot == 5) {
            UiHud_Math_0048(result, state_ctx);
        }
    }
}

void UiHud_Math_0051(s32 unused_arg0, void *entry_ptr, void *state_ctx, s32 unused_arg3, f32 rate_scale) {
    UiHudTimelineEntry *entry = entry_ptr;
    void *raw_tables = gStaticData_1687;
    const s16 *const *anim_tables = raw_tables;
    void *raw_hud_ptr = &gGameState.state_field_2968;
    UiHudActor *const *hud_slot = raw_hud_ptr;
    UiHudActor *hud_actor = *hud_slot;
    void *raw_work_ptr = &gWorkMem_0462;
    UiHudActor *const *work_slot = raw_work_ptr;
    UiHudActor *work_actor = *work_slot;
    s32 anim_id = anim_tables[gGameState.char_overlay_index][entry->anim_slot];
    f32 speed = gGameState.state_field_000C * rate_scale;
    s32 speed_bits = 0;

    (void)unused_arg0;
    (void)unused_arg3;

    memcpy(&speed_bits, &speed, sizeof(speed_bits));
    InputSave_Step_0066(hud_actor->target_block, gStaticData_0056, anim_id, speed_bits);

    if (CoreMath_Math_0092(work_actor->target_block, state_ctx) == -2) {
        CoreMath_Step_0087(work_actor->target_block);
    }
}

void UiHud_Step_0052(void *actor_ptr, void *state_ctx, void *entries_ptr, void *target_ctx, s32 count) {
    UiHudActor *actor = actor_ptr;
    UiHudTimelineEntry *entries = entries_ptr;
    s32 work_param = (s32)gWorkMem_0461;
    u8 entry_count = (u8)count;
    s32 i;

    for (i = 0; i < (s32)entry_count; i++) {
        UiHudTimelineEntry *entry = &entries[i];
        u16 frame = actor->frame;

        if ((s32)frame < (s32)entry->start_frame || (s32)frame > (s32)entry->end_frame) {
            continue;
        }

        switch (entry->command) {
            case UI_HUD_CMD_0:
            case UI_HUD_CMD_1:
                UiHud_Math_0046((s32)frame, state_ctx, entry, target_ctx, 1);
                UiHud_Math_0050(actor, entry, state_ctx, work_param);
                break;
            case UI_HUD_CMD_8:
                UiHud_Leaf_0040(actor, (s32)frame, entry);
                break;
            case UI_HUD_CMD_12:
                UiHud_Math_0044(actor, state_ctx, entry, target_ctx, 1);
                UiHud_Math_0050(actor, entry, state_ctx, work_param);
                break;
            case UI_HUD_CMD_13:
                UiHud_Math_0045(actor, state_ctx, entry, target_ctx, 1);
                UiHud_Math_0050(actor, entry, state_ctx, work_param);
                break;
            default:
                break;
        }
    }
}

void UiHud_Step_0053(void *actor_ptr, void *state_ctx, void *entry_ptr, void *target_ctx) {
    UiHudActor *actor = actor_ptr;
    UiHudTimelineEntry *entry = entry_ptr;

    switch (entry->command) {
        case UI_HUD_CMD_0:
        case UI_HUD_CMD_1:
            UiHud_Math_0046((s32)actor->frame, state_ctx, entry, target_ctx, 1);
            break;
        case UI_HUD_CMD_4:
            UiHud_Math_0046((s32)actor->frame, state_ctx, entry, target_ctx, 0);
            break;
        case UI_HUD_CMD_10:
            UiHud_Math_0043((s32)actor->frame, state_ctx, entry, target_ctx, 1);
            break;
        case UI_HUD_CMD_11:
            UiHud_Step_0047(actor, state_ctx, entry, target_ctx, 0);
            break;
        case UI_HUD_CMD_12:
            UiHud_Math_0044(actor, state_ctx, entry, target_ctx, 1);
            break;
        case UI_HUD_CMD_13:
            UiHud_Math_0045(actor, state_ctx, entry, target_ctx, 1);
            break;
        default:
            break;
    }
}

void * UiHud_Leaf_0054(void *ctx, u32 seg_addr_a, u32 seg_addr_b, s32 bank_index, f32 weight) {
    void *raw_banks = gWorkMem_0426;
    u8 *const *banks = raw_banks;
    u8 *seg_base = banks[bank_index];

    return CoreMath_Step_0081(
        ctx,
        &seg_base[seg_addr_a & 0x00FFFFFFU],
        &seg_base[seg_addr_b & 0x00FFFFFFU],
        weight,
        CoreMath_Leaf_0066
    );
}

void * UiHud_Leaf_0055(void *entries_ptr, s16 count, s16 skip_adj) {
    UiHudTimelineEntry *entries = entries_ptr;
    s32 i;

    if ((s16)(s32)kFloatConst_0276 == 30 || count <= 0) {
        return entries;
    }

    for (i = 0; i < (s32)count; i++) {
        f32 scale = (i == 0 && (count & 1) != 0) ? kFloatConst_0268 : kFloatConst_0269;

        entries[i].start_frame = (s16)((f32)entries[i].start_frame * scale);
        entries[i].end_frame = (s16)((f32)entries[i].end_frame * scale);

        if (skip_adj == 0 && i > 0) {
            if (entries[i].start_frame == entries[i - 1].end_frame) {
                entries[i].start_frame += 1;
            }
        }
    }

    return entries;
}
