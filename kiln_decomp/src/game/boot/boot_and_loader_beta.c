/* Boot loader state machine, subsystem lifecycle orchestration, and stage/overlay transition handlers. */
#include "game_api.h"
#include "boot/boot_and_loader_beta.h"

static BootAndLoaderBootGameStateView *Boot_GetGameState(void) {
    void *raw = &gGameState;
    BootAndLoaderBootGameStateView *state = raw;
    return state;
}

static BootTaskNode *Boot_TaskFromAddr(s32 task_addr) {
    BootTaskNode *task = NULL;
    memcpy(&task, &task_addr, sizeof(task_addr));
    return task;
}

static s32 Boot_PtrToAddr(void *ptr) {
    s32 addr = 0;
    memcpy(&addr, &ptr, sizeof(addr));
    return addr;
}

static void Boot_DispatchCurrentState(BootTaskNode *task, void *table_raw) {
    BootStateHandler *handlers = table_raw;
    s16 depth = task->state_depth;

    task->state_slots[depth].step += 1;
    handlers[task->state_slots[depth].state_id](task);
}

static void Boot_PushAndDispatchState(BootTaskNode *task, void *table_raw) {
    s16 depth = task->state_depth + 1;

    task->state_depth = depth;
    Boot_DispatchCurrentState(task, table_raw);
    task->state_depth -= 1;
}

static void Boot_SetDisplayFlagBit(void *slot_raw) {
    u16 **slot = slot_raw;
    **slot |= 0x8000U;
}

static void Boot_ClearDisplayFlagBit(void *slot_raw) {
    u16 **slot = slot_raw;
    **slot &= 0x7FFFU;
}

void Boot_Leaf_0051(s32 unused0, s32 unused1, s32 unused2, s32 unused3) {
    (void)unused0;
    (void)unused1;
    (void)unused2;
    (void)unused3;
}

void Boot_Leaf_0052(void) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    void *table_raw = gStaticData_0057;
    u16 *stage_rom_table = table_raw;
    u16 entry = stage_rom_table[state->stage_overlay_index];

    if (entry != 0U) {
        state->stage_rom_entry = entry;
        Archive_Step_0228(entry);
    }
}

void Boot_Step_0053(void) {
    Archive_Step_0045(gPiDmaQueue, 0xB2, &gWorkMem_0524, &gWorkMem_0484);
    Archive_Step_0035(0xB2);
}

void Boot_Leaf_0054(void *node) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;

    if (state->boot_ready_flag != 0) {
        state->boot_mode_req = 5;
        state->boot_mode_cur = state->boot_mode_req;
        CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    }
}

void Boot_Leaf_0055(void *node) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;

    Boot_PushAndDispatchState(task, gStaticData_0058);
    state->counter_2B20 += 1;
}

void Boot_Step_0056(s32 task_addr) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);

    CoreObj_Leaf_0010(gWorkMem_0447, gWorkMem_0486 - gWorkMem_0447);
    GfxVfx_Leaf_0007();
    Archive_Leaf_0011(-0x8000, 1, state->boot_fade_r, state->boot_fade_g, state->boot_fade_b);
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
}

void Boot_Step_0057(void *node) {
    BootTaskNode *task = node;
    void *queue_raw = &gPiDmaQueue;
    void **queue_slot = queue_raw;

    gWorkMem_0082 = Archive_Leaf_0041(*queue_slot, 0x800000);
    Boot_Step_0053();
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    Boot_DispatchCurrentState(task, gStaticData_0058);
}

void Boot_Leaf_0058(void *node) {
    BootTaskNode *task = node;
    void *slot_raw = gStaticData_1622;
    void **slot = slot_raw;

    if (*slot != NULL) {
        CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
        Boot_DispatchCurrentState(task, gStaticData_0058);
    }
}

void Boot_Step_0059(s32 task_addr) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    s32 idx;

    for (idx = 0; idx < 10; idx++) {
        state->subsystems[idx].node->callback(state->subsystems[idx].node);
    }
    for (idx = 0; idx < 10; idx++) {
        state->subsystems[idx].node = NULL;
    }
    CoreObj_Step_0075(task);
}

void Boot_Step_0060(void *node) {
    static const s32 kSlotObjIds[10] = {
        0x16, 6, 8, 9, 0xA, 6, 0x106, 0xA2, 0x185, 6
    };
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;
    void *stage_raw = gStaticData_0007;
    BootStageDesc *stage_table = stage_raw;
    BootStateHandler teardown_fn = NULL;
    void (*teardown_src)(s32) = Boot_Step_0059;
    s32 idx;

    state->cutscene_id = state->next_cutscene_id;
    if ((state->next_cutscene_id != 0) && ((state->cutscene_flags & 0x10U) != 0U)) {
        state->cutscene_flags &= 0x10U;
    } else {
        state->cutscene_flags = 0U;
    }

    for (idx = 0; idx < 10; idx++) {
        void *created_raw = CoreObj_Step_0054(NULL, kSlotObjIds[idx]);
        BootTaskNode *created = created_raw;

        state->subsystems[idx].node = created;
        if (idx == 6) {
            created->param_34 = stage_table[state->next_stage_overlay_index].stage_id;
        }
    }

    state->slot_2B70 = CoreObj_Step_0054(NULL, 0x89);
    memcpy(&teardown_fn, &teardown_src, sizeof(teardown_fn));
    task->callback = teardown_fn;

    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    Boot_DispatchCurrentState(task, gStaticData_0058);
}

void Boot_Leaf_0061(void *node) {
    BootTaskNode *task = node;
    Boot_PushAndDispatchState(task, gStaticData_0059);
}

void Boot_Leaf_0062(void *node) {
    BootTaskNode *task = node;

    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    Boot_DispatchCurrentState(task, gStaticData_0059);
}

void Boot_Step_0063(s32 task_addr) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    u32 flags;
    s32 idx;

    for (idx = 0; idx < 9; idx++) {
        CoreObj_Step_0071(state->subsystems[idx].node);
        state->subsystems[idx].tick_count += 1;
    }
    CoreObj_Step_0071(state->slot_2B70);

    flags = state->flags_2908;
    if (((flags & 0x10000000U) != 0U) &&
        ((state->cutscene_id == 0) || ((state->cutscene_flags & 0x10U) == 0U)) &&
        ((flags & 0x20000000U) != 0U)) {
        void *queue_raw = &gPiDmaQueue;
        void **queue_slot = queue_raw;

        Archive_Leaf_0041(*queue_slot, gWorkMem_0082);
        state->flags_2908 |= 0x08000000U;
        Archive_Leaf_0011(0x4000, state->fade_in_frames, state->stage_fade_r, state->stage_fade_g, state->stage_fade_b);
        CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    }
}

void Boot_Step_0064(void *node) {
    static const u32 kSubsysDisableMasks[7] = {
        0x80U, 0x40U, 0x20U, 0x10U, 0x08U, 0x04U, 0x02U
    };
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;
    s32 idx;

    state->motion_pause_next = 0;
    GfxVfx_Leaf_0016();

    if ((state->flags_2908 & 0x100U) == 0U) {
        CoreObj_Step_0071(state->subsystems[0].node);
        state->subsystems[0].tick_count += 1;
    }

    if ((state->flags_2908 & 0x200U) == 0U) {
        for (idx = 0; idx < 7; idx++) {
            if ((state->flags_2908 & kSubsysDisableMasks[idx]) == 0U) {
                CoreObj_Step_0071(state->subsystems[idx + 1].node);
                state->subsystems[idx + 1].tick_count += 1;
                if (idx == 0) {
                    WorldMech_Step_0165();
                }
            }
        }
    }

    if ((state->flags_2908 & 0x01U) == 0U) {
        CoreObj_Step_0071(state->subsystems[8].node);
        state->subsystems[8].tick_count += 1;
    }

    CoreObj_Step_0071(state->slot_2B70);

    if ((state->menu_mode != state->prev_menu_mode) && ((state->flags_2908 & 0x4000U) == 0U)) {
        Archive_Step_0184(0x8348);
        if (state->menu_mode == 0xA) {
            CoreObj_Leaf_0044(task->state_slots, &task->state_depth, 9);
            return;
        }
        CoreObj_Leaf_0044(task->state_slots, &task->state_depth, 7);
        Boot_DispatchCurrentState(task, gStaticData_0059);
        return;
    }

    if ((state->next_stage_overlay_index != state->stage_overlay_index) || (state->next_room_index != state->room_index)) {
        Archive_Leaf_0011(-0x8000, state->fade_out_frames, state->stage_fade_r, state->stage_fade_g, state->stage_fade_b);
        CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    }
}

void Boot_Step_0065(s32 task_addr) {
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);

    CoreObj_Leaf_0002(3);
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
}

void Boot_Leaf_0066(s32 task_addr) {
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    void *flag_raw = &gWorkMem_0413;
    s16 *flag = flag_raw;

    *flag = 1;
    Archive_Leaf_0011(-0x8000, 9, 0, 0, 0);
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
}

void Boot_Leaf_0067(void *node) {
    u8 *flag_slots[5] = {
        gStaticData_1622, gStaticData_1623, gStaticData_1621, gStaticData_1620, gStaticData_1624
    };
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;
    s32 idx;

    *state->player_actor_ptr |= 0x8000U;
    for (idx = 0; idx < 5; idx++) {
        Boot_SetDisplayFlagBit(flag_slots[idx]);
    }
    state->motion_pause_next = 0;
    if (task->state_depth > 0) {
        task->state_slots[task->state_depth - 1].step = 0;
    }
    CoreObj_Leaf_0037(task->state_slots, &task->state_depth);
}

void Boot_Leaf_0068(s32 task_addr) {
    u8 *flag_slots[5] = {
        gStaticData_1622, gStaticData_1623, gStaticData_1621, gStaticData_1620, gStaticData_1624
    };
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    s32 idx;

    Boot_ClearDisplayFlagBit(&gWorkMem_0490);
    for (idx = 0; idx < 5; idx++) {
        Boot_ClearDisplayFlagBit(flag_slots[idx]);
    }
    Archive_Leaf_0011(0x4000, 0xF, 0, 0, 0);
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
}

void Boot_Leaf_0069(s32 task_addr) {
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    void *flag_raw = &gWorkMem_0413;
    s16 *flag = flag_raw;

    *flag = 0;
    CoreObj_Leaf_0044(task->state_slots, &task->state_depth, 3);
}

void Boot_Leaf_0070(void *node) {
    BootTaskNode *task = node;
    Boot_PushAndDispatchState(task, gStaticData_0060);
}

void Boot_Step_0071(void *node) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;

    state->flags_2908 |= 0x200U;
    CoreObj_Leaf_0012(6, gWorkMem_0524, gWorkMem_0525 - gWorkMem_0524, 0x4000);
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
    Boot_DispatchCurrentState(task, gStaticData_0060);
}

void Boot_Step_0072(void *node) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = node;
    void *slot_raw = &gWorkMem_0457;
    void **slot_obj = slot_raw;

    CoreObj_Step_0071(*slot_obj);
    if ((state->flags_2908 & 0x04000000U) != 0U) {
        if (state->menu_mode != 0xA) {
            Archive_Leaf_0011(0x4000, 0xF, 0, 0, 0);
        }
        CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
        Boot_DispatchCurrentState(task, gStaticData_0060);
    }
}

void Boot_Step_0073(s32 task_addr) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);
    void *slot_raw = &gWorkMem_0457;
    void **slot_obj = slot_raw;

    CoreObj_Step_0071(*slot_obj);
    if (state->menu_mode == state->prev_menu_mode) {
        CoreObj_Leaf_0044(task->state_slots, &task->state_depth, 3);
    }
}

void Boot_Step_0074(s32 task_addr) {
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);

    CoreObj_Leaf_0013(6);
    Boot_Step_0053();
    CoreObj_Leaf_0039(task->state_slots, &task->state_depth);
}

void Boot_Leaf_0075(s32 task_addr) {
    BootAndLoaderBootGameStateView *state = Boot_GetGameState();
    BootTaskNode *task = Boot_TaskFromAddr(task_addr);

    state->flags_2908 &= ~0x04000000U;
    state->flags_2908 &= ~0x00000200U;
    CoreObj_Leaf_0046(Boot_PtrToAddr(task->state_slots), &task->state_depth, 4);
    CoreObj_Leaf_0044(task->state_slots, &task->state_depth, 0xA);
}

void Boot_Leaf_0076(void *node) {
    BootTaskNode *task = node;
    Boot_PushAndDispatchState(task, gStaticData_0061);
}
