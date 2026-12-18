/* Audio scheduler initialization, DMA buffer cache, and RSP task dispatch. */
#include "game_api.h"
#include "boot/scheduler_and_tasks.h"

void Sched_Math_0001(void *config_raw, s32 priority, void *params_raw) {
    SchedAudioConfig *config = config_raw;
    SchedAudioParams *params = params_raw;
    void *dma_bufs_raw = gWorkMem_0217;
    SchedDmaBuffer *dma_bufs = dma_bufs_raw;
    void *audio_bufs_raw = gWorkMem_0207;
    void **audio_bufs = audio_bufs_raw;
    void *audio_tasks_raw = gWorkMem_0208;
    SchedAudioTask **audio_tasks = audio_tasks_raw;
    void *msg_buf_c90_raw = gWorkMem_0214;
    void **msg_buf_c90 = msg_buf_c90_raw;
    void *msg_buf_b78_raw = gWorkMem_0212;
    void **msg_buf_b78 = msg_buf_b78_raw;
    void *msg_buf_800_raw = gWorkMem_0225;
    void **msg_buf_800 = msg_buf_800_raw;
    f32 samples_f;
    u32 samples;
    s32 delay;
    s32 i;

    config->dmaproc = Sched_Leaf_0006;
    config->output_rate = __osSdkHelper_151(params->output_rate);

    delay = 0x10;
    do {
        delay -= 1;
    } while (delay != 0);

    samples_f = ((f32)params->fps * (f32)config->output_rate) / 60.0f;
    samples = samples_f;
    gWorkMem_0220 = samples;
    if ((f32)samples < samples_f) {
        samples += 1;
        gWorkMem_0220 = samples;
    }
    if (samples & 0xF) {
        samples = (samples & ~0xFU) + 0x10;
        gWorkMem_0220 = samples;
    }
    gWorkMem_0219 = samples - 0x10;
    gWorkMem_0221 = samples + 0x100;

    __osSdkHelper_005(&gWorkMem_0215, config);

    dma_bufs[0].prev = NULL;
    dma_bufs[0].next = NULL;
    for (i = 0; i < 0x31; i++) {
        void *next_raw = &dma_bufs[i + 1];
        void **next_arg = next_raw;

        __osEnqueueThread(next_arg, &dma_bufs[i]);
        dma_bufs[i].ptr = __osSdkHelper_188(0, 0, config->heap, 1, 0xA00);
    }
    dma_bufs[0x31].ptr = __osSdkHelper_188(0, 0, config->heap, 1, 0xA00);

    for (i = 0; i < 2; i++) {
        audio_bufs[i] = __osSdkHelper_188(0, 0, config->heap, 1, params->max_rsp_cmds * 8);
    }

    gWorkMem_0222 = params->max_rsp_cmds;
    for (i = 0; i < 3; i++) {
        SchedAudioTask *task = __osSdkHelper_188(0, 0, config->heap, 1, 0x68);

        audio_tasks[i] = task;
        task->msg_type = 2;
        task->self_task = task;
        task->cmd_list = __osSdkHelper_188(0, 0, config->heap, 1, gWorkMem_0221 * 4);
    }

    osCreateMesgQueueInit(&gWorkMem_0213, msg_buf_c90, 0x40);
    osCreateMesgQueueInit(&gWorkMem_0211, msg_buf_b78, 0x40);
    osCreateMesgQueueInit(&gWorkMem_0224, msg_buf_800, 0x40);
    {
        void (*orig_fn)(u32, void *, void *) = osSetEventMesg;
        void (*create_thread)(void *, s32, void (*)(s32), void *, void *, s32);

        memcpy(&create_thread, &orig_fn, sizeof(create_thread));
        create_thread(&gWorkMem_0210, 3, Sched_Step_0002, NULL, &gWorkMem_0216, priority);
    }
    __osSdkHelper_200(&gWorkMem_0210);
}

void Sched_Step_0002(s32 arg) {
    void *audio_tasks_raw = gWorkMem_0208;
    SchedAudioTask **audio_tasks = audio_tasks_raw;
    void *msg_raw;
    u32 client[3];
    s32 done = 0;
    void *prev_task = NULL;

    (void)arg;
    Boot_Step_0017(&gSchedulerContext, client, &gWorkMem_0211);
    gWorkMem_0206 = Boot_Leaf_0013(&gSchedulerContext);

    do {
        SchedClientMsg *msg;

        osSendMesg(&gWorkMem_0211, &msg_raw, 1);
        msg = msg_raw;
        switch (msg->msg_type) {
            case SCHED_MSG_IGNORE:
                break;
            case SCHED_MSG_PROCESS:
                if (Sched_Step_0003(audio_tasks[gStaticData_0450 % 3], prev_task) != 0) {
                    osSendMesg(&gWorkMem_0213, &msg_raw, 1);
                    msg = msg_raw;
                    Sched_Step_0004(msg->task);
                    prev_task = msg->task;
                }
                break;
            case SCHED_MSG_QUIT:
                done = 1;
                break;
        }
    } while (done == 0);

    __osSdkHelper_004(&gWorkMem_0215);
}

s32 Sched_Step_0003(void *task_raw, void *prev_task_raw) {
    SchedAudioTask *task = task_raw;
    SchedAudioTask *prev_task = prev_task_raw;
    void *audio_bufs_raw = gWorkMem_0207;
    void **audio_bufs = audio_bufs_raw;
    void *mq_raw = gWorkMem_0206;
    u32 cmd_list_phys;
    u32 ai_len;
    u32 min_samples;
    s32 cmd_len;
    u8 *buf_start;
    u8 *buf_end;

    Sched_Step_0007();
    cmd_list_phys = osVirtualToPhysical(task->cmd_list);
    if (prev_task != NULL) {
        __osSdkHelper_206(prev_task->cmd_list, prev_task->cmd_count * 4);
    }

    ai_len = __osSdkHelper_171();
    task->cmd_count = ((gWorkMem_0220 - (ai_len >> 2)) + 0x100) & 0xFFF0;
    min_samples = gWorkMem_0219;
    if ((u32)task->cmd_count < min_samples) {
        task->cmd_count = min_samples;
    }

    buf_start = audio_bufs[gStaticData_0452];
    buf_end = __osSdkHelper_080(buf_start, &cmd_len, cmd_list_phys, task->cmd_count);
    if (cmd_len == 0) {
        return 0;
    }

    task->sc_next = NULL;
    task->sc_msgQ = &gWorkMem_0213;
    task->sc_msg = &task->msg_type;
    task->data_ptr = buf_start;
    task->data_size = ((buf_end - buf_start) >> 3) * 8;
    task->type = 2;
    task->ucode_boot = gStaticData_0001;
    task->ucode_boot_size = gStaticData_0002 - gStaticData_0001;
    task->flags = 0;
    task->ucode = gStaticData_0003;
    task->ucode_data = gStaticData_1370;
    task->ucode_data_size = 0x800;
    task->yield_data_ptr = NULL;
    task->yield_data_size = 0;

    osRecvMesg(mq_raw, &task->sc_next, 1);
    gStaticData_0452 ^= 1;
    return 1;
}

void Sched_Step_0004(void *task_raw) {
    u32 ai_len;

    (void)task_raw;
    ai_len = __osSdkHelper_171();
    if ((ai_len >> 2) == 0 && gStaticData_0453 == 0) {
        gStaticData_0453 = 0;
    }
}

s32 Sched_Step_0005(u32 dev_addr, s32 len, s32 unused) {
    void *dma_queue_raw = gWorkMem_0216;
    SchedDmaQueue *dma_queue = dma_queue_raw;
    void *io_msgs_raw = gWorkMem_0223;
    SchedIoMesg *io_msgs = io_msgs_raw;
    SchedDmaBuffer *cur;
    SchedDmaBuffer *prev_buf = NULL;
    SchedDmaBuffer *buf;
    u32 buf_start;
    s32 odd_offset;
    u32 aligned_addr;
    u8 *buf_mem;
    u32 io_idx;

    (void)unused;
    cur = dma_queue->first_used;
    while (cur != NULL) {
        buf_start = cur->start_addr;
        if (dev_addr < buf_start) {
            break;
        }
        prev_buf = cur;
        if ((s32)(dev_addr + len) <= (s32)(buf_start + 0xA00)) {
            u8 *hit_mem = cur->ptr;

            cur->last_frame = gStaticData_0450;
            return osVirtualToPhysical(&hit_mem[dev_addr - buf_start]);
        }
        cur = cur->next;
    }

    buf = dma_queue->first_free;
    dma_queue->first_free = buf->next;
    {
        void *buf_raw = buf;
        void **buf_arg = buf_raw;

        __osDequeueThread(buf_arg, prev_buf);
    }

    if (prev_buf != NULL) {
        void *buf_raw = buf;
        void **buf_arg = buf_raw;

        __osEnqueueThread(buf_arg, prev_buf);
    } else {
        SchedDmaBuffer *old_head = dma_queue->first_used;

        dma_queue->first_used = buf;
        if (old_head != NULL) {
            buf->next = old_head;
            buf->prev = NULL;
            old_head->prev = buf;
        } else {
            buf->next = NULL;
            buf->prev = NULL;
        }
    }

    odd_offset = dev_addr & 1;
    buf_mem = buf->ptr;
    aligned_addr = dev_addr - odd_offset;
    buf->start_addr = aligned_addr;
    buf->last_frame = gStaticData_0450;
    io_idx = gStaticData_0451;
    gStaticData_0451 = io_idx + 1;
    __osSdkHelper_077(&io_msgs[io_idx], 0, 0, aligned_addr, buf_mem, 0xA00, &gWorkMem_0224);
    return osVirtualToPhysical(buf_mem) + odd_offset;
}

CvlDmaCallback Sched_Leaf_0006(void) {
    void *dma_queue_raw = gWorkMem_0216;
    SchedDmaQueue *dma_queue = dma_queue_raw;
    void *dma_bufs_raw = gWorkMem_0217;
    SchedDmaBuffer *dma_bufs = dma_bufs_raw;

    if (dma_queue->initialized == 0) {
        dma_queue->first_used = NULL;
        dma_queue->first_free = dma_bufs;
        dma_queue->initialized = 1;
    }
    return Sched_Step_0005;
}

void Sched_Step_0007(void) {
    void *dma_queue_raw = gWorkMem_0216;
    SchedDmaQueue *dma_queue = dma_queue_raw;
    void *msg;
    u32 i;
    SchedDmaBuffer *cur;
    SchedDmaBuffer *next;

    for (i = 0; i < gStaticData_0451; i++) {
        osSendMesg(&gWorkMem_0224, &msg, 0);
    }

    cur = dma_queue->first_used;
    while (cur != NULL) {
        next = cur->next;
        if (cur->last_frame + 5 < gStaticData_0450) {
            void *cur_raw = cur;
            void **cur_arg = cur_raw;

            if (cur == dma_queue->first_used) {
                dma_queue->first_used = next;
            }
            __osDequeueThread(cur_arg, NULL);
            if (dma_queue->first_free != NULL) {
                __osEnqueueThread(cur_arg, dma_queue->first_free);
            } else {
                dma_queue->first_free = cur;
                cur->next = NULL;
                cur->prev = NULL;
            }
        }
        cur = next;
    }

    gStaticData_0451 = 0;
    gStaticData_0450 += 1;
}

void Sched_Step_0008(void) {
    void *rom_starts_raw = gStaticData_0454;
    u32 *rom_starts = rom_starts_raw;
    void *rom_ends_raw = gStaticData_0455;
    u32 *rom_ends = rom_ends_raw;
    void *bank_ptrs_raw = gWorkMem_0228;
    void **bank_ptrs = bank_ptrs_raw;
    void *bank_meta_raw = gStaticData_0456;
    u32 *bank_meta = bank_meta_raw;
    SchedAudioConfig config;
    SchedAudioParams params;
    s32 delay;
    s32 offset;
    s32 i;

    for (delay = 0; delay != 0x100000; delay += 4) {
    }

    __osSdkHelper_126(&gWorkMem_0227, &gWorkMem_0230, 0x40000);

    offset = 0;
    for (i = 0; i < 3; i++) {
        u32 rom_start = rom_starts[i];
        u8 *null_base = NULL;
        void *rom_addr = &null_base[rom_start];
        u8 *dst = &gWorkMem_0504[offset];
        s32 size = rom_ends[i] - rom_start;
        s32 j;

        bank_ptrs[i] = dst;
        for (j = 0; j < size; j++) {
            dst[j] = 0;
        }
        Engine_DispatchWithGlobalTarget(rom_addr, bank_ptrs[i], size);
        offset += size;
    }

    for (i = 0; i < 3; i++) {
        __osSdkHelper_037(bank_ptrs[i], bank_meta[i]);
    }

    config.max_vvoices = 0x14;
    config.max_pvoices = 0x14;
    config.max_updates = 0xA0;
    config.dmaproc = NULL;
    config.heap = gWorkMem_0227;
    config.output_rate = 0;
    config.fx_type = 6;
    config.params = gStaticData_0459;

    params.output_rate = 0xAC44;
    params.fps = 1;
    params.max_rsp_cmds = 0x1000;

    Sched_Math_0001(&config, 0xC, &params);
    Audio_Step_0001(gWorkMem_0226);

    for (delay = 0; delay != 0x100000; delay += 4) {
    }
}
