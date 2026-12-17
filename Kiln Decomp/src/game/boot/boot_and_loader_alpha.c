/* Graphics task setup, RDP display-list helpers, controller polling, decompression, and PI DMA. */

#include "game_api.h"
#include "boot/boot_and_loader_alpha.h"

static BootGfxCmd *Boot_EmitGfx(u32 w0, u32 w1) {
    void *raw_head = &gWorkMem_0059;
    BootGfxCmd **head_ptr = raw_head;
    BootGfxCmd *cmd = *head_ptr;
    *head_ptr = cmd + 1;
    cmd->w0 = w0;
    cmd->w1 = w1;
    return cmd;
}

static void Boot_EmitScissor(const BootGameStateView *gs) {
    u32 scissor_w0 = 0xED000000U |
                     (((u32)(s32)(gs->scissor_left * 4.0f) & 0xFFFU) << 12) |
                     ((u32)(s32)(gs->scissor_top * 4.0f) & 0xFFFU);
    u32 scissor_w1 = (((u32)(s32)(gs->scissor_right * 4.0f) & 0xFFFU) << 12) |
                     ((u32)(s32)(gs->scissor_bottom * 4.0f) & 0xFFFU);
    Boot_EmitGfx(scissor_w0, scissor_w1);
}

static void Boot_EmitFillRect(const BootGameStateView *gs) {
    u32 rect_w0 = 0xF6000000U |
                  (((u32)gs->scissor_right & 0x3FFU) << 14) |
                  (((u32)gs->scissor_bottom & 0x3FFU) * 4U);
    u32 rect_w1 = (((u32)gs->scissor_left & 0x3FFU) << 14) |
                  (((u32)gs->scissor_top & 0x3FFU) * 4U);
    Boot_EmitGfx(rect_w0, rect_w1);
}

void Boot_Leaf_0026(s32 val_a, s32 val_b, s32 val_c, s32 val_d) {
    (void)val_a;
    (void)val_b;
    (void)val_c;
    (void)val_d;
}

void Boot_Leaf_0027(void) {
    void *raw_gs = &gGameState;
    void *raw_msgs = &gWorkMem_0052;
    void *raw_tasks = &gWorkMem_0053;
    BootGameStateView *gs = raw_gs;
    s16 *msgs = raw_msgs;
    BootScTask *tasks = raw_tasks;
    s32 i = 0;

    do {
        s32 fb = gs->framebuffers[i];
        s16 *msg = &msgs[i];
        BootScTask *task = &tasks[i];

        i = (i + 1) & 0xFF;
        *msg = 2;

        task->next = NULL;
        task->state = 0;
        task->flags = 0x40;
        task->task_type = 1;
        task->task_flags = 0;
        task->ucode_boot = &gStaticData_0001;
        task->ucode_boot_size = 0;
        task->ucode = &gStaticData_0002;
        task->ucode_size = 0x1000;
        task->ucode_data = &gStaticData_1369;
        task->ucode_data_size = 0x800;
        task->dram_stack = &gWorkMem_0063;
        task->dram_stack_size = 0x400;
        task->output_buff = &gWorkMem_0062;
        task->output_buff_size = NULL;
        task->data_ptr = NULL;
        task->data_size = 0;
        task->yield_data_ptr = &gWorkMem_0061;
        task->yield_data_size = 0xC00;
        task->msg_queue = &gMainTaskContext;
        task->msg = msg;
        task->framebuffer = fb;
    } while (i < 3);
}

void Boot_Step_0028(void) {
    void *raw_gs = &gGameState;
    void *raw_tasks = &gWorkMem_0053;
    void *raw_head = &gWorkMem_0059;
    void *raw_ucode_start = &gStaticData_0001;
    void *raw_ucode_end = &gStaticData_0002;
    void *raw_out_buf = &gWorkMem_0062;
    BootGameStateView *gs = raw_gs;
    BootScTask *tasks = raw_tasks;
    BootGfxCmd **head_ptr = raw_head;
    u8 *ucode_start = raw_ucode_start;
    u8 *ucode_end = raw_ucode_end;
    u8 *out_buf = raw_out_buf;
    void *dl_start;
    BootGfxCmd *dl_start_cmd;
    BootScTask *task;
    void *sched_client = NULL;
    s32 task_idx;
    s16 next_slot;
    s16 prev_slot;

    Boot_EmitGfx(0xE9000000U, 0);
    Boot_EmitGfx(0xDF000000U, 0);
    osWritebackDCacheAll();

    dl_start = gs->dl_buffers[gs->cur_dl_idx];
    dl_start_cmd = dl_start;
    task = &tasks[Boot_Leaf_0015(&gSchedulerContext)];

    task->data_size = (s32)((*head_ptr - dl_start_cmd) * 8);
    task->ucode_boot_size = (s32)(ucode_end - ucode_start);
    task->output_buff = out_buf;
    task->output_buff_size = out_buf + 0x20000;
    task->flags = 0x40;
    task->data_ptr = dl_start;

    memcpy(&sched_client, &gWorkMem_0054, sizeof(gWorkMem_0054));
    Boot_Step_0024(&gSchedulerContext, sched_client, task);
    task_idx = Boot_Leaf_0015(&gSchedulerContext);

    next_slot = gs->next_task_slot;
    prev_slot = gs->cur_task_slot;
    gs->next_task_slot = next_slot + 1;
    gs->active_task_idx = (s16)task_idx;
    gs->cur_task_slot = next_slot;
    gs->prev_task_slot = prev_slot;

    if (gs->next_task_slot >= gs->buf_count) {
        gs->next_task_slot = 0;
    }
    gs->cur_dl_idx += 1;
    if (gs->cur_dl_idx >= gs->buf_count) {
        gs->cur_dl_idx = 0;
    }
}

void Boot_Math_0029(void) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    BootGfxCmd *color_img_cmd;
    s32 fb_idx;

    Boot_EmitGfx(0xE7000000U, 0);
    color_img_cmd = Boot_EmitGfx(
        0xFF000000U | (((u32)gs->color_size_flags & 3U) << 19) | ((u32)(gs->screen_width - 1) & 0xFFFU),
        0);
    fb_idx = Boot_Leaf_0015(&gSchedulerContext);
    color_img_cmd->w1 = (u32)gs->framebuffers[fb_idx] + CVL_KSEG0_START;
    Boot_EmitScissor(gs);
}

void Boot_Leaf_0030(void) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    u32 rgba5551;

    Boot_EmitGfx(0xE3000A01U, 0x00300000U);
    rgba5551 = (((u32)gs->clear_r << 8) & 0xF800U) |
               (((u32)gs->clear_g * 8U) & 0x07C0U) |
               (((u32)gs->clear_b >> 2) & 0x003EU) |
               ((u32)gs->clear_a & 1U);
    rgba5551 &= 0xFFFFU;
    Boot_EmitGfx(0xF7000000U, (rgba5551 << 16) | rgba5551);
    Boot_EmitFillRect(gs);
    Boot_EmitGfx(0xE7000000U, 0);
}

void Boot_Leaf_0031(void) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;

    Boot_EmitGfx(0xE7000000U, 0);
    Boot_EmitGfx(0xE3000A01U, 0x00300000U);
    Boot_EmitGfx(0xFF100000U | ((u32)(gs->screen_width - 1) & 0xFFFU), CVL_ROM_EXTRA_END);
    Boot_EmitGfx(0xFE000000U, CVL_ROM_EXTRA_END);
    Boot_EmitScissor(gs);
    Boot_EmitGfx(0xF7000000U, 0xFFFCFFFCU);
    Boot_EmitFillRect(gs);
    Boot_EmitGfx(0xE7000000U, 0);
}

void Boot_Step_0032(void) {
    void *raw_gs = &gGameState;
    void *raw_status = &gControllerState;
    void *raw_msg_buf = &gWorkMem_0065;
    BootGameStateView *gs = raw_gs;
    BootContStatus *status = raw_status;
    void **msg_buf = raw_msg_buf;
    u8 *null_base = NULL;
    CvlMesgQueue cont_mq;
    void *cont_msg;
    u8 connected_mask;
    s16 port;

    osCreateMesgQueueInit(&cont_mq, &cont_msg, 1);
    __osSdkHelper_117(5, &cont_mq, &null_base[1]);
    __osSdkHelper_028(&cont_mq, &connected_mask, status);
    osCreateMesgQueueInit(&gWorkMem_0064, msg_buf, 1);
    __osSdkHelper_117(5, &gWorkMem_0064, NULL);

    for (port = 0; port < 4; port++) {
        if ((connected_mask & (1U << port)) && !(status[port].err_no & 8U)) {
            gs->controllers[port].connected = 1;
        } else {
            gs->controllers[port].connected = 0;
        }
    }
}

void Boot_Step_0033(void) {
    void *raw_pads = &gWorkMem_0070;
    void *raw_ctrl = &gWorkMem_0422;
    BootContPad *pads = raw_pads;
    BootControllerInput *ctrl = raw_ctrl;
    s16 port;

    __osSdkHelper_031(&gWorkMem_0064);
    osSendMesg(&gWorkMem_0064, NULL, 1);
    __osSdkHelper_032(&gWorkMem_0070);

    for (port = 0; port < 4; port++) {
        u16 buttons = pads[port].button;
        u16 dir = 0;
        s16 sx;
        s16 sy;

        ctrl[port].pressed |= (u16)((ctrl[port].held ^ buttons) & buttons);
        ctrl[port].held = buttons;
        ctrl[port].stick_x = pads[port].stick_x;
        ctrl[port].stick_y = pads[port].stick_y;

        sx = ctrl[port].stick_x;
        if (sx < -40) {
            dir = 0x200;
        }
        if (sx >= 41) {
            dir |= 0x100;
        }
        sy = ctrl[port].stick_y;
        if (sy >= 41) {
            dir |= 0x800;
        }
        if (sy < -40) {
            dir |= 0x400;
        }

        ctrl[port].stick_dir_pressed = (u16)((ctrl[port].stick_dir_held ^ dir) & dir);
        ctrl[port].stick_dir_held = dir;
    }
}

void Boot_Leaf_0034(void) {
    void *raw_ctrl = &gWorkMem_0422;
    void *raw_end = &gWorkMem_0425;
    BootControllerInput *ctrl = raw_ctrl;
    BootControllerInput *end = raw_end;

    do {
        ctrl->pressed = 0;
        ctrl++;
    } while (ctrl < end);
}

void Boot_Leaf_0035(void *cursor_ptr) {
    s32 *cursor = cursor_ptr;
    *cursor = 0;
}

s32 Boot_Leaf_0036(s32 buf_addr, s32 max_frames, void *index_ptr, s32 port) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    s32 *frame_idx = index_ptr;
    BootInputSample *samples = NULL;
    s32 idx;

    /* buf_addr is a caller-provided pointer passed as s32 in the ABI */
    memcpy(&samples, &buf_addr, sizeof(buf_addr));

    idx = *frame_idx;
    if (idx >= max_frames) {
        *frame_idx = 0;
        idx = 0;
    }

    samples[idx].held = gs->controllers[port].held;
    samples[idx].pressed = gs->controllers[port].pressed;
    samples[idx].stick_x = gs->controllers[port].stick_x;
    samples[idx].stick_y = gs->controllers[port].stick_y;

    if (max_frames == (idx + 1)) {
        return -1;
    }
    return 0;
}

s32 Boot_Leaf_0037(s32 buf_addr, s32 max_frames, void *index_ptr, s32 port) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    s32 *frame_idx = index_ptr;
    BootInputSample *samples = NULL;
    s32 idx;

    memcpy(&samples, &buf_addr, sizeof(buf_addr));

    idx = *frame_idx;
    if (idx >= max_frames) {
        *frame_idx = 0;
        idx = 0;
    }

    gs->controllers[port].held = samples[idx].held;
    gs->controllers[port].pressed = samples[idx].pressed;
    gs->controllers[port].stick_x = samples[idx].stick_x;
    gs->controllers[port].stick_y = samples[idx].stick_y;

    if (max_frames == (idx + 1)) {
        return -1;
    }
    return 0;
}

void Boot_Leaf_0038(void) {
    void *raw_buf = &gWorkMem_0078;
    void *raw_end = &gWorkMem_0079;
    u32 *cur = raw_buf;
    u32 *end = raw_end;

    do {
        cur[0] = 0;
        cur[1] = 0;
        cur[2] = 0;
        cur[3] = 0;
        cur[4] = 0;
        cur[5] = 0;
        cur[6] = 0;
        cur[7] = 0;
        cur += 8;
    } while (cur != end);
}

static u32 Boot_ReadU32BE(u8 **src_ptr) {
    u8 *src = *src_ptr;
    u32 val = (u32)src[0] << 24;
    src = Boot_Step_0040(src);
    val += (u32)src[0] << 16;
    src = Boot_Step_0040(src);
    val += (u32)src[0] << 8;
    src = Boot_Step_0040(src);
    val += (u32)src[0];
    src = Boot_Step_0040(src);
    *src_ptr = src;
    return val;
}

static s32 Boot_DecompressPlane(u8 **src_ptr, u8 **dst_ptr, u32 block_end, u16 stride) {
    u8 *src = *src_ptr;
    u8 *dst = *dst_ptr;

    while ((u32)gWorkMem_0072 < block_end) {
        u8 cmd = *src;
        src = Boot_Step_0040(src);
        if (cmd < 0x80U) {
            u16 offset = (u16)((((u32)cmd << 8) + *src) & 0x3FFU);
            u16 count = (u16)((cmd >> 2) + 2);
            u8 *back = dst - ((u32)offset * (u32)stride);
            src = Boot_Step_0040(src);
            while (count != 0) {
                *dst = *back;
                dst += stride;
                back += stride;
                count--;
            }
        } else if (cmd < 0xA0U) {
            u16 count = (u16)(cmd & 0x1FU);
            while (count != 0) {
                *dst = *src;
                dst += stride;
                src = Boot_Step_0040(src);
                count--;
            }
        } else if (cmd < 0xC0U) {
            return -1;
        } else {
            u8 fill_byte;
            u16 count;
            if (cmd < 0xE0U) {
                count = (u16)((cmd & 0x1FU) + 2);
                fill_byte = *src;
                src = Boot_Step_0040(src);
            } else {
                fill_byte = 0;
                if (cmd < 0xFFU) {
                    count = (u16)((cmd & 0x1FU) + 2);
                } else {
                    count = (u16)(*src + 2);
                    src = Boot_Step_0040(src);
                }
            }
            while (count != 0) {
                *dst = fill_byte;
                dst += stride;
                count--;
            }
        }
    }

    *src_ptr = src;
    *dst_ptr = dst;
    return 0;
}

void *Boot_Step_0039(u32 rom_start, void *dst_buf, s32 size) {
    void *raw_buf = &gWorkMem_0078;
    void *raw_stream_rem = &gWorkMem_0074;
    void *raw_plane_idx = &gWorkMem_0076;
    u8 *src = raw_buf;
    s32 *stream_rem = raw_stream_rem;
    u16 *plane_idx = raw_plane_idx;
    u8 *dst = dst_buf;

    gWorkMem_0072 = rom_start;
    gWorkMem_0071 = rom_start;
    *stream_rem = size;
    gWorkMem_0073 = size;
    *stream_rem = size - 1;

    Boot_Step_0041();

    while (*stream_rem > 0) {
        u32 header = Boot_ReadU32BE(&src);
        u32 plane_bits;
        u32 block_end;

        if ((header & CVL_FLAG_HIGH_BIT32) && (gWorkMem_0060 != 0)) {
            return Boot_Step_0042(rom_start, dst, size);
        }

        plane_bits = header & 0xF0000000U;
        block_end = (u32)gWorkMem_0072 + header - 4U;

        if (plane_bits == 0) {
            if (Boot_DecompressPlane(&src, &dst, block_end, 1) != 0) {
                return NULL;
            }
        } else {
            u16 plane_count = (u16)((plane_bits >> 28) + 1U);
            u16 plane;
            u8 *plane_start = dst;

            *plane_idx = 0;
            gWorkMem_0077 = plane_count;

            for (plane = 0; plane < gWorkMem_0077; plane++) {
                *plane_idx = plane;
                if (plane != 0) {
                    header = Boot_ReadU32BE(&src);
                    block_end = (u32)gWorkMem_0072 + header - 4U;
                    dst = plane_start;
                }
                if (Boot_DecompressPlane(&src, &dst, block_end, gWorkMem_0077) != 0) {
                    return NULL;
                }
                plane_start++;
            }
        }

        while ((block_end & 0xFU) != 0) {
            block_end++;
            src = Boot_Step_0040(src);
        }

        if ((*stream_rem != -1) && (gWorkMem_0060 == 0)) {
            return NULL;
        }
    }

    return dst;
}

void *Boot_Step_0040(void *cur_ptr) {
    void *raw_stream_rem = &gWorkMem_0074;
    s32 *stream_rem = raw_stream_rem;
    u8 *cur = cur_ptr;
    s32 rem = gWorkMem_0075 - 1;

    gWorkMem_0072 += 1;
    gWorkMem_0075 = rem;
    *stream_rem -= 1;

    if (rem != 0) {
        return cur + 1;
    }

    Boot_Step_0041();
    return &gWorkMem_0078;
}

void Boot_Step_0041(void) {
    s32 rem = gWorkMem_0073 - 0x1800;
    s32 read_len = 0x1800;

    gWorkMem_0075 = 0x1800;
    gWorkMem_0073 = rem;

    if (rem < 0) {
        read_len = ((rem + 1) & ~1) + 0x1800;
        gWorkMem_0075 = read_len;
        gWorkMem_0073 = 0;
    }

    if (read_len > 0) {
        void *rom_addr = NULL;
        memcpy(&rom_addr, &gWorkMem_0071, sizeof(gWorkMem_0071));
        Engine_DispatchWithGlobalTarget(rom_addr, &gWorkMem_0078, read_len);
        read_len = gWorkMem_0075;
    }

    gWorkMem_0071 += read_len;
}

void *Boot_Step_0042(u32 rom_start, void *dst_buf, s32 size) {
    BootZStream stream;
    u32 rom_pos = rom_start + 4U;
    u32 limit = ((u32)size & 0x7FFFFFFFU) - 4U;

    stream.zalloc = NULL;
    stream.zfree = NULL;
    stream.opaque = NULL;
    stream.next_in = &gWorkMem_0078;
    stream.next_out = dst_buf;
    stream.avail_out = 0xFFFFFFFFU;
    stream.avail_in = 0;

    if (zlib_inflateInit_(&stream, &gStaticData_0569, (s32)sizeof(BootZStream)) != 0) {
        return NULL;
    }

    while (stream.total_in < limit) {
        u32 chunk = stream.avail_in;
        s32 status;

        if (chunk == 0) {
            u32 remaining = limit - stream.total_in;
            void *rom_ptr = NULL;
            chunk = 0x1800U;
            if (remaining < 0x1800U) {
                chunk = remaining;
                if (remaining == 0) {
                    break;
                }
            }
            memcpy(&rom_ptr, &rom_pos, sizeof(rom_pos));
            Engine_DispatchWithGlobalTarget(rom_ptr, &gWorkMem_0078, (s32)chunk);
            stream.next_in = &gWorkMem_0078;
        }

        rom_pos += chunk;
        stream.avail_in = chunk;
        status = zlib_inflate(&stream, 0);
        if (status == 1) {
            break;
        }
        if (status != 0) {
            return NULL;
        }
    }

    if (zlib_inflateEnd(&stream) != 0) {
        return NULL;
    }

    return stream.next_out;
}

void Boot_Step_0043(void) {
    CoreObj_Leaf_0022(NULL);
}

void *Boot_Step_0044(s32 count, s32 elem_size) {
    u32 total = (u32)count * (u32)elem_size;
    u32 raw_addr = CoreObj_Step_0018(5, total);
    void *block = NULL;

    memcpy(&block, &raw_addr, sizeof(raw_addr));
    if (block != NULL) {
        CoreObj_Leaf_0010(block, total);
    } else {
        volatile s32 *trap = NULL;
        *trap = 0;
    }

    return block;
}

s32 Boot_Leaf_0045(void *desc_ptr) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    BootLoadDesc *desc = desc_ptr;
    u8 idx = gs->pending_load_count;
    s32 ret_val = 0;

    gs->pending_load_count = (u8)(idx + 1U);
    gs->pending_loads[idx] = desc;
    memcpy(&ret_val, &desc->value, sizeof(ret_val));
    return ret_val;
}

void Boot_Step_0046(void) {
    void *raw_gs = &gGameState;
    BootGameStateView *gs = raw_gs;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (gs->pending_loads[i] != NULL) {
            BootLoadDesc *entry = gs->pending_loads[i];
            u32 is_last;
            do {
                u32 id = entry->id_and_flags & 0x0FFFFFFFU;
                is_last = entry->id_and_flags & 0x40000000U;
                Bitset_SetBit(&gWorkMem_0419, (s32)id);
                gs->loaded_values[id] = entry->value;
                Boot_Step_0011(id, entry->value);
                entry++;
            } while (is_last == 0);
            gs->pending_loads[i] = NULL;
        }
    }

    gs->pending_load_count = 0;
}

void Boot_Step_0047(void) {
    gWorkMem_0081 = __osEPiRawWriteIo();
}

void Boot_Step_0048(s32 pi_handle, s32 direction, void *dram_addr, void *dev_addr, s32 size) {
    void *raw_msg = &gWorkMem_0080;
    BootIoMesg *msg = raw_msg;

    if (direction == 0) {
        osInvalICache(dram_addr, size);
        osWritebackDCache(dram_addr, size);
        osInvalDCache(dram_addr, size);
    } else {
        osInvalICache(dram_addr, size);
    }

    msg->pri = 0;
    msg->ret_queue = &gWorkMem_0049;
    msg->dram_addr = dram_addr;
    msg->dev_addr = dev_addr;
    msg->size = (u32)size;

    __osSdkHelper_125(pi_handle, msg, direction);
    osSendMesg(&gWorkMem_0049, NULL, 1);
}

void Engine_DispatchWithGlobalTarget(void *rom_addr, void *dram_addr, s32 size) {
    Boot_Step_0048(gWorkMem_0081, 0, dram_addr, rom_addr, size);
}

void Boot_Step_0049(void *mtx, f32 r, f32 p, f32 y) {
    __osSdkHelper_190(mtx, r, p, y);
}

void Boot_Step_0050(void) {
    __osSdkHelper_078();
}
