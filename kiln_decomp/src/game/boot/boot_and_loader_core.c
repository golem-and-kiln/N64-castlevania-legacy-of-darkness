/* Core system boot, frame loop, archive loading, and RSP/RDP task scheduler. */

#include "game_api.h"
#include "boot/boot_and_loader_core.h"

#define BOOT_BSS_CLEAR_SIZE       0x80350U
#define BOOT_ARCHIVE_ENTRY_LIMIT  0x1D9U
#define BOOT_ARCHIVE_HDR_BYTES    0x10U
#define BOOT_TASK_FLAG_SWAP_FB    0x40U
#define BOOT_MSG_VI_RETRACE       0x29AU
#define BOOT_MSG_SP_DONE          0x29BU
#define BOOT_MSG_DP_DONE          0x29CU
#define BOOT_MSG_PRENMI           0x29DU
#define BOOT_GAME_STATE_SIZE      0x2BD8U
#define BOOT_TV_TYPE_PAL          0U
#define BOOT_TV_TYPE_NTSC         1U
#define BOOT_TV_TYPE_MPAL         2U
#define BOOT_FB_SLOT_0            0
#define BOOT_FB_SLOT_1            1
#define BOOT_FB_SLOT_2            2

void entrypoint(void) {
    void *bss_raw = &gBootEntryHandle;
    u32 *bss = bss_raw;
    u32 remaining;

    for (remaining = BOOT_BSS_CLEAR_SIZE; remaining != 0U; remaining -= 8U) {
        bss[0] = 0U;
        bss[1] = 0U;
        bss += 2;
    }
    Boot_Step_0004();
}

s32 Boot_Leaf_0001(void) {
    void *timing_raw = gStaticData_0027;
    BootStageTimingState *timing = timing_raw;

    timing->current_val = timing->target_val;
    return 1;
}

void Boot_Step_0002(void) {
    u8 *null_base = NULL;
    void *flag_raw = &gStaticData_0046;
    u32 *prev_active = flag_raw;
    s32 active = 0;

    if (gWorkMem_0459 != 0U) {
        void *player_flags_raw = PlayerCore_Leaf_0130(&null_base[gWorkMem_0459]);
        u32 *player_flags = player_flags_raw;

        if ((player_flags != NULL) && ((*player_flags & 0x100000U) != 0U)) {
            active = 1;
        }
    }

    if ((active != 0) && (*prev_active == 0U)) {
        void *entry_raw = Archive_Leaf_0203();
        BootStatusEntry *entry = entry_raw;
        void *end_raw = &null_base[Archive_Leaf_0204()];
        BootStatusEntry *end = end_raw;

        while (entry != end) {
            if (StatusRecord_IsActiveBitSet(entry) != 0) {
                u16 kind = entry->kind_id;
                if ((kind == 0x106U) || (kind == 0x107U) || (kind == 0x213U)) {
                    Archive_Leaf_0191(entry, 1);
                }
            }
            entry++;
        }
    }

    *prev_active = (u32)active;
}

void Boot_Leaf_0003(s32 index, u32 page_mask, u32 entry_hi, s32 entry_lo0, s32 entry_lo1) {
    /* Hardware CP0 TLB mapping helper (tlbwi) using EntryHi/PageMask/EntryLo0/EntryLo1. */
    (void)index;
    (void)page_mask;
    (void)entry_hi;
    (void)entry_lo0;
    (void)entry_lo1;
}

void Boot_Step_0004(void) {
    u8 *null_base = NULL;
    u8 *thread_bytes = gWorkMem_0045;
    u32 thread_addr = (u32)(thread_bytes - null_base);
    BootSdkFn1P start_thread = __osSdkHelper_200;

    __osSdkHelper_041();
    osSetEventMesg(thread_addr, &null_base[1], Boot_Step_0005);
    start_thread(gWorkMem_0045);
}

void Boot_Step_0005(void *arg) {
    u8 *null_base = NULL;
    u8 *thread_bytes = gWorkMem_0046;
    u32 thread_addr = (u32)(thread_bytes - null_base);
    BootSdkFn4IPPI setup_heap = __osSdkHelper_068;
    BootSdkFn1P start_thread = __osSdkHelper_200;
    BootSdkFn2I idle_loop = __osSdkHelper_136;
    (void)arg;

    setup_heap(0x96, gWorkMem_0047, gWorkMem_0048, 0xC8);
    osSetEventMesg(thread_addr, &null_base[5], Boot_Math_0006);
    start_thread(gWorkMem_0046);
    idle_loop(0, 0);
    while (1) {
    }
}

void Boot_Math_0006(void *arg) {
    u8 *null_base = NULL;
    void *gs_raw = &gGameState;
    BootGameState *gs = gs_raw;
    void *busy_raw = &gWorkMem_0060;
    u8 *render_busy = busy_raw;
    void *freeze_raw = &gStaticData_0047;
    u16 *freeze_state = freeze_raw;
    void *main_msgs_raw = gWorkMem_0050;
    void **main_msgs = main_msgs_raw;
    void *init_msgs_raw = gWorkMem_0051;
    void **init_msgs = init_msgs_raw;
    void *float_start_raw = &kFloatConst_0270;
    u8 *float_start = float_start_raw;
    u8 *float_end = gWorkMem_0378;
    void *s568_raw = &gStaticData_0568;
    f32 *prenmi_color = s568_raw;
    BootSchedClient sched_client;
    BootSdkFn1I init_pi_mgr = __osSdkHelper_160;
    BootSdkFn1I vi_black = __osSdkHelper_048;
    BootSdkFn1D vi_xscale = __osSdkHelper_201;
    BootSdkFn1D vi_yscale = __osSdkHelper_202;
    void *msg_raw = NULL;
    s32 i;
    (void)arg;

    Boot_Step_0047();
    osUnmapTLBAll();
    *render_busy = 0U;
    CoreObj_Leaf_0010(&gGameState, BOOT_GAME_STATE_SIZE);

    gs->hires_mode = 0;
    gs->display_lists[0] = gWorkMem_0390;
    gs->display_lists[1] = gWorkMem_0391;
    gs->display_lists[2] = gWorkMem_0536;
    gs->reserved_36 = 0;
    gs->reserved_38 = 0;
    gs->buffer_count = (gs->hires_mode != 0) ? 3 : 2;
    gs->target_fps = 30.0f;
    gs->current_fps = (gs->hires_mode != 0) ? 20.0f : 30.0f;
    gs->color_depth_flag = 2U;
    gs->alpha_limit = 0xFFU;
    gs->boot_mode_req = 1;
    gs->boot_mode_cur = 1;
    gs->fps_ratio = gs->current_fps / gs->target_fps;

    if (gs->hires_mode != 0) {
        gs->framebuffers[0] = gWorkMem_0537;
        gs->framebuffers[1] = gWorkMem_0538;
        gs->framebuffers[2] = gWorkMem_0539;
        gs->screen_w = 0x280;
        gs->screen_h = 0x1E0;
        gs->vi_x_offset = 0x18;
        gs->vi_y_offset = 0x10;
        gs->vi_x_end = 0x1D8;
        gs->vi_y_end = 0x160;
    } else {
        gs->framebuffers[0] = gWorkMem_0498;
        gs->framebuffers[1] = gWorkMem_0499;
        gs->framebuffers[2] = gWorkMem_0500;
        gs->screen_w = 0x140;
        gs->screen_h = 0xF0;
        gs->vi_x_offset = 0x0C;
        gs->vi_y_offset = 0x08;
        gs->vi_x_end = 0x134;
        gs->vi_y_end = 0xE8;
    }

    CoreObj_Leaf_0010(gs->framebuffers[0], (u32)(gs->screen_w * 6 * gs->screen_h));
    gs->video_sync_flag = 1;
    gs->fog_near = 0x3D4;
    gs->fog_far = 0x3E8;
    gs->init_slot_259e = 0;
    gs->fade_in_frames = 0x0F;
    gs->fade_out_frames = 0x0F;
    gs->player_hp = 0x2710;
    gs->player_max_hp = 0x2710;
    gs->subweapon_id = 0;
    gs->clear_word_2880 = 0U;
    for (i = 0; i < 64; i++) {
        gs->clear_bytes_2884[i] = 0U;
    }
    gs->global_flags = 0;

    Boot_Leaf_0027();
    osCreateMesgQueueInit(gWorkMem_0049, main_msgs, 1);
    osCreateMesgQueueInit(gMainTaskContext, init_msgs, 8);

    switch (gEngineSymbol_0003) {
    case BOOT_TV_TYPE_NTSC:
        Boot_Step_0012(gSchedulerContext, 0U, 1U);
        break;
    case BOOT_TV_TYPE_MPAL:
        Boot_Step_0012(gSchedulerContext, 0x1CU, 1U);
        break;
    case BOOT_TV_TYPE_PAL:
        Boot_Step_0012(gSchedulerContext, 0x2AU, 1U);
        while (1) {
        }
    default:
        while (1) {
        }
    }

    Boot_Step_0017(gSchedulerContext, &sched_client, gMainTaskContext);
    {
        u8 *cmdq_bytes = Boot_Leaf_0014(gSchedulerContext);
        gWorkMem_0054 = (u32)(cmdq_bytes - null_base);
    }
    init_pi_mgr(0x4A);
    Boot_Step_0032();
    CoreObj_Leaf_0010(&kFloatConst_0270, (u32)(float_end - float_start));
    Engine_DispatchWithGlobalTarget(&null_base[CVL_ROM_CORE_START], WorldGen_Leaf_0001, (s32)(CVL_ROM_CORE_END - CVL_ROM_CORE_START));
    Boot_Leaf_0045(gStaticData_0051);
    Boot_Leaf_0045(gStaticData_0052);
    Engine_DispatchWithGlobalTarget(&null_base[CVL_ROM_DATA2_START], gWorkMem_0501, (s32)(CVL_ROM_DATA2_END - CVL_ROM_DATA2_START));
    Sched_Step_0008();
    CoreObj_Step_0001(4);

    while (1) {
        s16 *msg;
        s16 msg_type;

        osRecvMesg(gMainTaskContext, &msg_raw, 1);
        msg = msg_raw;
        msg_type = *msg;
        if (msg_type == 1) {
            if (*freeze_state == 0U) {
                Boot_Step_0007();
            } else {
                vi_xscale(1.0);
                vi_yscale(1.0);
                vi_black(1);
                Boot_Math_0009();
            }
        } else if (msg_type == 2) {
            gs->frame_counter_20++;
            if (gs->reset_flag != 0) {
                gs->reset_flag = 0;
                vi_black(0);
                if (gs->hires_mode != 0) {
                    vi_xscale((f64)*prenmi_color);
                    vi_yscale(0.75);
                }
            }
        } else if ((msg_type == 3) && (*freeze_state == 0U)) {
            Audio_Step_0005(0xA);
            vi_xscale(1.0);
            vi_yscale(1.0);
            vi_black(1);
            *freeze_state = 1U;
        }
    }
}

void Boot_Step_0007(void) {
    u8 *null_base = NULL;
    void *gs_raw = &gGameState;
    BootGameState *gs = gs_raw;
    void *busy_raw = &gWorkMem_0060;
    u8 *render_busy = busy_raw;

    gs->frame_count++;
    Boot_Step_0033();
    gs->frame_skip_counter--;
    if (gs->frame_skip_counter < 0) {
        if (Boot_Leaf_0023(gSchedulerContext) < (u32)(s32)gs->buffer_count) {
            gs->status_flags = 0x7FC00000U;
            gs->lag_frame_count++;
            gs->frame_skip_counter = gs->frame_skip_target;
        } else {
            gs->status_flags = 0x20000000U;
        }
    } else {
        gs->status_flags = 0x20000000U;
    }

    CoreObj_Step_0070(&null_base[gBootEntryHandle]);
    *render_busy = 1U;
    Boot_Step_0046();
    *render_busy = 0U;
    if (gs->frame_skip_target == gs->frame_skip_counter) {
        Boot_Leaf_0034();
    }
}

void Boot_Leaf_0008(void) {
    void *gs_raw = &gGameState;
    BootGameState *gs = gs_raw;
    void *dl_raw = gWorkMem_0059;
    void **dl_head = dl_raw;

    *dl_head = gs->display_lists[gs->dl_index];
}

void Boot_Math_0009(void) {
    u8 *null_base = NULL;
    void *gs_raw = &gGameState;
    BootGameState *gs = gs_raw;
    void *dl_raw = gWorkMem_0059;
    BootAndLoaderBootGfxCmd **dl_head = dl_raw;
    void *freeze_state_raw = &gStaticData_0047;
    u16 *freeze_state = freeze_state_raw;
    void *freeze_step_raw = &gStaticData_0048;
    u16 *freeze_step = freeze_step_raw;
    s16 pending = (s16)Boot_Leaf_0023(gSchedulerContext);
    u16 step = *freeze_step;

    if (((pending == 0) && (step == 0U)) || ((pending < 2) && (step != 0U) && (step < 0x11U))) {
        u32 fb_bytes = (u32)(gs->screen_w * gs->screen_h * 2);
        BootAndLoaderBootGfxCmd *cmd;
        u8 *cur_fb_bytes;
        s32 x_cur;
        s32 y_cur;

        if (step == 0U) {
            switch (Boot_Leaf_0015(gSchedulerContext)) {
            case BOOT_FB_SLOT_0:
                CoreObj_Leaf_0011(gs->framebuffers[2], gs->framebuffers[0], fb_bytes);
                CoreObj_Leaf_0011(gs->framebuffers[2], gs->framebuffers[1], fb_bytes);
                break;
            case BOOT_FB_SLOT_1:
                CoreObj_Leaf_0011(gs->framebuffers[0], gs->framebuffers[1], fb_bytes);
                CoreObj_Leaf_0011(gs->framebuffers[0], gs->framebuffers[2], fb_bytes);
                break;
            case BOOT_FB_SLOT_2:
                CoreObj_Leaf_0011(gs->framebuffers[1], gs->framebuffers[0], fb_bytes);
                CoreObj_Leaf_0011(gs->framebuffers[1], gs->framebuffers[2], fb_bytes);
                break;
            default:
                break;
            }
            step = *freeze_step;
        }

        *freeze_step = step + 1U;
        Boot_Leaf_0008();

        cmd = (*dl_head)++;
        cmd->w0 = 0xDB060000U;
        cmd->w1 = 0U;

        cmd = (*dl_head)++;
        cmd->w0 = 0xE3000A01U;
        cmd->w1 = 0x00300000U;

        cmd = (*dl_head)++;
        cmd->w0 = (((u32)gs->color_depth_flag & 3U) << 19) | 0xFF000000U | ((u32)(gs->screen_w - 1) & 0xFFFU);
        cur_fb_bytes = gs->framebuffers[Boot_Leaf_0015(gSchedulerContext)];
        cmd->w1 = (u32)(cur_fb_bytes - null_base) + CVL_KSEG0_START;

        cmd = (*dl_head)++;
        cmd->w0 = 0xED000000U;
        cmd->w1 = (((u32)(s32)((f32)(gs->screen_w - 1) * 4.0f) & 0xFFFU) << 12) |
                  ((u32)(s32)((f32)(gs->screen_h - 1) * 4.0f) & 0xFFFU);

        cmd = (*dl_head)++;
        cmd->w0 = 0xF7000000U;
        cmd->w1 = 0x00010001U;

        x_cur = 8;
        do {
            s32 half = (s32)*freeze_step / 2;
            s32 x0 = (s16)(x_cur - half);
            s32 x1 = (s16)(x_cur + half);

            if (x0 < 0) {
                x0 = 0;
            }
            if (x0 >= 0x140) {
                x0 = 0x13F;
            }
            if (x1 >= 0x140) {
                x1 = 0x13F;
            }
            cmd = (*dl_head)++;
            x_cur = (s16)(x_cur + 0x10);
            cmd->w1 = ((u32)(x0 & 0x3FF) << 14);
            cmd->w0 = ((u32)(x1 & 0x3FF) << 14) | 0xF60003BCU;
        } while (x_cur < 0x141);

        y_cur = 8;
        do {
            s32 half = (s32)*freeze_step / 2;
            s32 y0 = (s16)(y_cur - half);
            s32 y1 = (s16)(y_cur + half);

            if (y0 < 0) {
                y0 = 0;
            }
            if (y0 >= 0xF0) {
                y0 = 0xEF;
            }
            if (y1 >= 0xF0) {
                y1 = 0xEF;
            }
            cmd = (*dl_head)++;
            y_cur = (s16)(y_cur + 0x10);
            cmd->w1 = (u32)(y0 & 0x3FF) * 4U;
            cmd->w0 = ((u32)(y1 & 0x3FF) * 4U) | 0xF64FC000U;
        } while (y_cur < 0xF1);

        cmd = (*dl_head)++;
        cmd->w0 = 0xE7000000U;
        cmd->w1 = 0U;

        Boot_Step_0028();
        if (*freeze_step == 0x11U) {
            Audio_Step_0005(1);
        }
        if ((*freeze_state == 1U) && (*freeze_step >= 0x13U) && (__osSdkHelper_119() == 0)) {
            *freeze_state = 2U;
        }
    }
}

void Boot_Leaf_0010(void) {
    u8 *null_base = NULL;
    void *dl_raw = gWorkMem_0059;
    BootAndLoaderBootGfxCmd **dl_head = dl_raw;
    BootAndLoaderBootGfxCmd *cmd = (*dl_head)++;
    void *target_raw = gStaticData_0049;
    u8 *target_bytes = target_raw;

    cmd->w0 = 0xDE000000U;
    cmd->w1 = (u32)(target_bytes - null_base);
}

void * Boot_Step_0011(u32 index, void *dst_raw) {
    u8 *null_base = NULL;
    u8 *dst = dst_raw;
    void *hdr_raw = kArchiveHeaderMagic;
    u8 *hdr_bytes = hdr_raw;
    void *rom_table_raw = &hdr_bytes[BOOT_ARCHIVE_HDR_BYTES];
    CvlOverlayRomRange *rom_table = rom_table_raw;
    void *ram_table_raw = gStaticData_0050;
    CvlOverlayRomRange *ram_table = ram_table_raw;
    u32 raw_start;
    u32 rom_start;
    u32 rom_end;
    u32 rom_size;
    u32 ram_size;

    if (index >= BOOT_ARCHIVE_ENTRY_LIMIT) {
        while (1) {
        }
    }
    if (index == 0U) {
        return NULL;
    }

    raw_start = rom_table[index - 1U].rom_start;
    rom_start = raw_start & 0x7FFFFFFFU;
    rom_end = rom_table[index - 1U].rom_end;
    rom_size = rom_end - rom_start;

    if (rom_size != 0U) {
        if ((raw_start & CVL_FLAG_HIGH_BIT32) == 0U) {
            Engine_DispatchWithGlobalTarget(&null_base[raw_start], dst_raw, (s32)(rom_end - raw_start));
        } else {
            s32 unpacked_size = (s32)(ram_table[index - 1U].rom_end - ram_table[index - 1U].rom_start);

            Boot_Step_0039(rom_start, dst_raw, (s32)rom_size);
            osInvalICache(dst_raw, unpacked_size);
            osInvalDCache(dst_raw, unpacked_size);
        }
    }

    ram_size = ram_table[index - 1U].rom_end - ram_table[index - 1U].rom_start;
    return &dst[ram_size];
}

void Boot_Step_0012(void *sched_raw, u8 vi_mode, u8 retrace_count) {
    u8 *null_base = NULL;
    BootSchedulerContext *sched = sched_raw;
    void *vi_raw = gStaticData_0496;
    BootViModeEntry *vi_table = vi_raw;
    BootSdkFn1I create_vi_mgr = __osSdkHelper_185;
    BootSdkFn1P vi_set_mode = __osSdkHelper_058;
    BootSdkFn1I vi_black = __osSdkHelper_048;
    BootSdkFn3PPI vi_set_event = __osSdkHelper_161;
    BootSdkFn3IPP set_event_mesg = __osSdkHelper_117;
    BootSdkFn1P start_thread = __osSdkHelper_200;
    u32 evt_tid;
    u32 aud_tid;
    u32 gfx_tid;
    u32 post_tid;

    sched->cur_gfx_task = NULL;
    sched->cur_audio_task = NULL;
    sched->pending_gfx_task = NULL;
    sched->clients = NULL;
    sched->cur_fb_index = 0U;
    sched->pending_swap_count = 0U;
    sched->first_gfx_flag = 1U;
    sched->first_audio_flag = 1U;
    sched->retrace_msg = 1;
    sched->prenmi_msg = 3;
    sched->reserved_8a8 = 0U;
    sched->reserved_8ac = 0U;
    sched->reserved_8b0 = 0U;
    sched->reserved_8b4 = 0U;
    sched->reserved_8b8 = 0U;
    sched->reserved_8bc = 0U;
    sched->reserved_8c0 = 0U;
    sched->reserved_8c4 = 0U;

    osCreateMesgQueueInit(&sched->int_queue, sched->int_msgs, 8);
    osCreateMesgQueueInit(&sched->rsp_queue, sched->rsp_msgs, 8);
    osCreateMesgQueueInit(&sched->rdp_queue, sched->rdp_msgs, 8);
    osCreateMesgQueueInit(&sched->cmd_queue, sched->cmd_msgs, 8);
    osCreateMesgQueueInit(&sched->audio_queue, sched->audio_msgs, 8);
    osCreateMesgQueueInit(&sched->gfx_queue, sched->gfx_msgs, 8);
    osCreateMesgQueueInit(&sched->gfx_yield_queue, sched->gfx_yield_msgs, 8);
    osCreateMesgQueueInit(&sched->audio_wait_queue, sched->audio_wait_msgs, 8);

    create_vi_mgr(0xFE);
    vi_set_mode(&vi_table[vi_mode]);
    vi_black(1);
    vi_set_event(&sched->int_queue, &null_base[BOOT_MSG_VI_RETRACE], retrace_count);
    set_event_mesg(4, &sched->rsp_queue, &null_base[BOOT_MSG_SP_DONE]);
    set_event_mesg(9, &sched->rdp_queue, &null_base[BOOT_MSG_DP_DONE]);
    set_event_mesg(0xE, &sched->int_queue, &null_base[BOOT_MSG_PRENMI]);

    evt_tid = (u32)(sched->event_thread - null_base);
    osSetEventMesg(evt_tid, &null_base[0x13], Boot_Step_0016);
    start_thread(sched->event_thread);

    aud_tid = (u32)(sched->audio_thread - null_base);
    osSetEventMesg(aud_tid, &null_base[0x12], Boot_Step_0020);
    start_thread(sched->audio_thread);

    gfx_tid = (u32)(sched->gfx_thread - null_base);
    osSetEventMesg(gfx_tid, &null_base[0x11], Boot_Step_0021);
    start_thread(sched->gfx_thread);

    post_tid = (u32)(sched->audio_post_thread - null_base);
    osSetEventMesg(post_tid, &null_base[0x10], Boot_Step_0022);
    start_thread(sched->audio_post_thread);
}

void * Boot_Leaf_0013(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;

    return &sched->gfx_queue;
}

void * Boot_Leaf_0014(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;

    return &sched->cmd_queue;
}

s32 Boot_Leaf_0015(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;

    return (s32)sched->cur_fb_index;
}

void Boot_Step_0016(void *sched_raw) {
    u8 *null_base = NULL;
    BootSchedulerContext *sched = sched_raw;
    void *freeze_raw = &gStaticData_0047;
    u16 *freeze_state = freeze_raw;
    BootSdkFn1D vi_xscale = __osSdkHelper_201;
    BootSdkFn1D vi_yscale = __osSdkHelper_202;
    BootSdkFn1I vi_black = __osSdkHelper_048;
    void *msg = NULL;

    while (1) {
        osRecvMesg(&sched->int_queue, &msg, 1);
        if (msg == &null_base[BOOT_MSG_VI_RETRACE]) {
            Boot_Step_0019(sched, &sched->retrace_msg);
        } else if (msg == &null_base[BOOT_MSG_PRENMI]) {
            Audio_Step_0005(0xA);
            vi_xscale(1.0);
            vi_yscale(1.0);
            vi_black(1);
            *freeze_state = 1U;
            Boot_Step_0019(sched, &sched->prenmi_msg);
        }
    }
}

void Boot_Step_0017(void *sched_raw, void *client_raw, void *queue_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSchedClient *client = client_raw;
    u32 sr = __osGetSR();

    (void)sr;
    client->msg_queue = queue_raw;
    client->next = sched->clients;
    sched->clients = client;
    __osGetSR();
}

void Boot_Step_0018(void *sched_raw, void *client_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSchedClient *target = client_raw;
    BootSchedClient *cur = sched->clients;
    BootSchedClient *prev = NULL;
    u32 sr = __osGetSR();

    (void)sr;
    while (cur != NULL) {
        if (cur == target) {
            if (prev != NULL) {
                prev->next = target->next;
            } else {
                sched->clients = target->next;
            }
            break;
        }
        prev = cur;
        cur = cur->next;
    }
    __osGetSR();
}

void Boot_Step_0019(void *sched_raw, void *msg) {
    BootSchedulerContext *sched = sched_raw;
    BootSchedClient *client = sched->clients;

    while (client != NULL) {
        osSendMesg(client->msg_queue, msg, 0);
        client = client->next;
    }
}

void Boot_Step_0020(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSdkFn1P task_yielded = __osSdkHelper_143;
    void *msg = NULL;
    void *task_msg = NULL;
    s32 yield_state = 0;

    while (1) {
        BootSchedTask *audio_task;
        BootSchedTask *gfx_task;

        osRecvMesg(&sched->gfx_queue, &task_msg, 1);
        audio_task = task_msg;
        osWritebackDCacheAll();
        gfx_task = sched->cur_gfx_task;
        if (gfx_task != NULL) {
            __osSdkHelper_050();
            osRecvMesg(&sched->rsp_queue, &msg, 1);
            yield_state = 2;
            if (task_yielded(gfx_task->task_data) != 0) {
                yield_state = 1;
            }
        }

        sched->cur_audio_task = audio_task;
        osSpTaskStartGo(audio_task->task_data);
        osSpTaskYield();
        osRecvMesg(&sched->rsp_queue, &msg, 1);
        sched->cur_audio_task = NULL;

        if (sched->pending_gfx_task != NULL) {
            osSendMesg(&sched->gfx_yield_queue, &msg, 1);
        }

        if (yield_state == 1) {
            osSpTaskStartGo(gfx_task->task_data);
            osSpTaskYield();
        } else if (yield_state == 2) {
            osSendMesg(&sched->rsp_queue, &msg, 1);
        }

        yield_state = 0;
        osSendMesg(audio_task->msg_queue, audio_task->msg, 1);
    }
}

void Boot_Step_0021(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSdkFn1I vi_black = __osSdkHelper_048;
    void *msg = NULL;
    void *task_msg = NULL;
    BootSchedClient client;

    while (1) {
        BootSchedTask *gfx_task;

        osRecvMesg(&sched->cmd_queue, &task_msg, 1);
        gfx_task = task_msg;

        if ((__osSdkHelper_208() == gfx_task->framebuffer) || (__osSdkHelper_045() == gfx_task->framebuffer)) {
            do {
                Boot_Step_0017(sched, &client, &sched->gfx_yield_queue);
                osRecvMesg(&sched->gfx_yield_queue, &msg, 1);
                Boot_Step_0018(sched, &client);
            } while ((__osSdkHelper_208() == gfx_task->framebuffer) || (__osSdkHelper_045() == gfx_task->framebuffer));
        }

        if (sched->cur_audio_task != NULL) {
            sched->pending_gfx_task = gfx_task;
            osRecvMesg(&sched->gfx_yield_queue, &msg, 1);
            sched->pending_gfx_task = NULL;
        }

        sched->cur_gfx_task = gfx_task;
        osSpTaskStartGo(gfx_task->task_data);
        osSpTaskYield();
        osRecvMesg(&sched->rsp_queue, &msg, 1);
        sched->cur_gfx_task = NULL;
        osRecvMesg(&sched->rdp_queue, &msg, 1);

        if (sched->first_gfx_flag != 0U) {
            vi_black(0);
            sched->first_gfx_flag = 0U;
        }

        if ((gfx_task->flags & BOOT_TASK_FLAG_SWAP_FB) != 0U) {
            osSendMesg(&sched->audio_queue, gfx_task, 1);
            sched->pending_swap_count--;
        }

        osSendMesg(gfx_task->msg_queue, gfx_task->msg, 1);
    }
}

void Boot_Step_0022(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSdkFn1I vi_swap = __osSdkHelper_138;
    void *msg = NULL;
    void *task_msg = NULL;
    BootSchedClient client;

    while (1) {
        BootSchedTask *task;

        osRecvMesg(&sched->audio_queue, &task_msg, 1);
        task = task_msg;

        if (sched->first_audio_flag == 0U) {
            s32 cur_fb = __osSdkHelper_208();

            if (__osSdkHelper_045() != cur_fb) {
                do {
                    Boot_Step_0017(sched, &client, &sched->audio_wait_queue);
                    osRecvMesg(&sched->audio_wait_queue, &msg, 1);
                    Boot_Step_0018(sched, &client);
                    cur_fb = __osSdkHelper_208();
                } while (__osSdkHelper_045() != cur_fb);
            }
        } else {
            sched->first_audio_flag = 0U;
        }

        vi_swap(task->framebuffer);
    }
}

u32 Boot_Leaf_0023(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;

    return sched->pending_swap_count;
}

void Boot_Step_0024(void *sched_raw, void *cmd_queue, void *task_raw) {
    BootSchedulerContext *sched = sched_raw;
    BootSchedTask *task = task_raw;

    if ((task->flags & BOOT_TASK_FLAG_SWAP_FB) != 0U) {
        u32 next_fb = sched->cur_fb_index + 1U;
        u32 sr;

        sched->cur_fb_index = next_fb;
        if (next_fb >= 3U) {
            sched->cur_fb_index = 0U;
        }

        sr = __osGetSR();
        (void)sr;
        sched->pending_swap_count++;
        __osGetSR();
    }

    osSendMesg(cmd_queue, task_raw, 1);
}

void Boot_Leaf_0025(void *sched_raw) {
    BootSchedulerContext *sched = sched_raw;

    sched->pending_swap_count += 2U;
}
