/* Debug IS-Viewer64 console output, thread fault dump, framebuffer font, and profiler bars. */

#include <stdarg.h>
#include "game_api.h"
#include "input/controller_and_save_alpha.h"

static void InputSave_CallPutfld(PutfldCallbackFn out_fn, s32 ctx, const void *fmt, void *args) {
    s32 (*raw_fn)() = _Putfld;
    SdkPutfldFn fn = NULL;

    memcpy(&fn, &raw_fn, sizeof(fn));
    fn(out_fn, ctx, fmt, args);
}

/*
 * Variadic helper mirroring InputSave_Step_0025 for callers whose argument
 * counts differ from the 4-argument declaration in game_api.h.
 */
static void InputSave_FaultPrintf(const void *fmt, ...) {
    va_list args;

    va_start(args, fmt);
    InputSave_CallPutfld(InputSave_Step_0027, 0, fmt, args);
    va_end(args);

    va_start(args, fmt);
    InputSave_CallPutfld(InputSave_Step_0030, 0, fmt, args);
    va_end(args);
}

/*
 * 3-argument flag-printing helper implementing the full register-flag dump
 * logic used by InputSave_Step_0032 and InputSave_Leaf_0033.
 */
static void InputSave_PrintRegisterFlags(u32 reg_value, const void *label, const void *flag_table) {
    const FaultFlagEntry *entry = flag_table;
    s32 is_first = 1;

    InputSave_FaultPrintf(gStaticData_0598, label, reg_value);
    InputSave_FaultPrintf(gStaticData_0599);

    if (entry != NULL) {
        while (entry->mask != 0U) {
            if ((entry->mask & reg_value) == entry->value) {
                if (is_first != 0) {
                    is_first = 0;
                } else {
                    InputSave_FaultPrintf(gStaticData_0600);
                }
                InputSave_FaultPrintf(gStaticData_0601, entry->name);
            }
            entry++;
        }
    }

    InputSave_FaultPrintf(gStaticData_0602);
}

static void InputSave_WritePiWord(u32 addr, u32 value) {
    s32 (*raw_write)() = __osSdkHelper_172;
    SdkPiWriteIoFn write_fn = NULL;

    memcpy(&write_fn, &raw_write, sizeof(write_fn));
    write_fn(addr, value);
}

static void InputSave_FlushLineBuffer(const u8 *line_buf, s32 len) {
    s32 idx;

    InputSave_Leaf_0028((u8)((len - 1) & 0xFF));
    for (idx = 0; idx < len; idx++) {
        InputSave_Leaf_0028(line_buf[idx]);
    }
}

static void InputSave_StopProfileSlot(u32 start_lo, void *end_buf, void *out_ms_buf) {
    u32 now = (u32)__osSdkHelper_145();
    u32 elapsed = now - start_lo;
    f32 freq = 0.0f;
    f32 elapsed_ms;

    memcpy(end_buf, &now, sizeof(now));
    memcpy(&freq, &gStaticData_0077, sizeof(freq));
    elapsed_ms = (f32)((1000.0 * (f64)elapsed) / (f64)(u64)freq);
    memcpy(out_ms_buf, &elapsed_ms, sizeof(elapsed_ms));
}

/*
 * Helper for InputSave_Step_0042 / InputSave_Step_0036 that scans a flag table
 * and invokes the framebuffer line draw routine.
 */
static void InputSave_DrawFlagStub(const void *flag_table) {
    const FaultFlagEntry *entry = flag_table;
    u8 text_buf[0x30];

    if (entry != NULL) {
        while (entry->mask != 0U) {
            entry++;
        }
    }
    InputSave_Step_0038(0x20, 0x82, text_buf);
}

void InputSave_Step_0025(void *fmt, void *first_arg, s32 extra_a, s32 extra_b) {
    (void)extra_a;
    (void)extra_b;
    InputSave_CallPutfld(InputSave_Step_0027, 0, fmt, &first_arg);
    InputSave_CallPutfld(InputSave_Step_0030, 0, fmt, &first_arg);
}

void InputSave_Step_0026(void *fmt, void *first_arg, s32 extra_a, s32 extra_b) {
    (void)extra_a;
    (void)extra_b;
    InputSave_CallPutfld(InputSave_Step_0027, 0, fmt, &first_arg);
    InputSave_CallPutfld(InputSave_Step_0030, 0, fmt, &first_arg);
}

s32 InputSave_Step_0027(s32 unused_ctx, void *buf, s32 len) {
    const u8 *src = buf;
    s32 read_ptr;
    s32 write_ptr;
    s32 cur_write;
    s32 end_pos;

    (void)unused_ctx;

    /* Note: cvl_sdk.h maps this PI-read helper to osContInit(3 args); read KSEG1 PI directly. */
    if (N64_MMIO_REG(IS64_REG_MAGIC) != IS64_MAGIC_VALUE) {
        return 1;
    }

    read_ptr = (s32)N64_MMIO_REG(IS64_REG_READ_PTR);
    write_ptr = (s32)N64_MMIO_REG(IS64_REG_WRITE_PTR);
    end_pos = write_ptr + len;
    cur_write = write_ptr;

    if (end_pos >= IS64_RING_SIZE) {
        s32 wrapped_end = end_pos - IS64_RING_SIZE;

        if ((read_ptr < wrapped_end) || (write_ptr < read_ptr)) {
            return 1;
        }
    } else if ((write_ptr < read_ptr) && (read_ptr < end_pos)) {
        return 1;
    }

    while (len != 0) {
        u8 ch = *src;
        u32 word_addr = ((u32)cur_write & 0x0FFFFFFCU) + IS64_RING_BASE;

        if (ch != 0U) {
            u32 word_val = N64_MMIO_REG(word_addr);
            u32 shift = (3U - ((u32)cur_write & 3U)) * 8U;
            u32 updated = ((u32)ch << shift) | (word_val & ~(0xFFU << shift));

            InputSave_WritePiWord(word_addr, updated);
            cur_write++;
            if (cur_write >= IS64_RING_SIZE) {
                cur_write -= IS64_RING_SIZE;
            }
        }
        len--;
        src++;
    }

    InputSave_WritePiWord(IS64_REG_WRITE_PTR, (u32)cur_write);
    return 1;
}

void InputSave_Leaf_0028(u8 byte_val) {
    while ((N64_MMIO_REG(gStaticData_0069) & 3U) != 0U) {
    }
    while ((N64_MMIO_REG(gStaticData_0067) & 4U) == 0U) {
    }
    N64_MMIO_REG(gStaticData_0068) = (u32)byte_val;
}

void InputSave_Leaf_0029(void *dst) {
    u32 *out = dst;
    u32 word_idx;

    for (word_idx = 0; word_idx < 0x800U; word_idx += 4U) {
        out[0] = DBG_DUMP_WORD(word_idx + 0U);
        out[1] = DBG_DUMP_WORD(word_idx + 1U);
        out[2] = DBG_DUMP_WORD(word_idx + 2U);
        out[3] = DBG_DUMP_WORD(word_idx + 3U);
        out += 4;
    }
}

s32 InputSave_Step_0030(s32 unused_ctx, void *buf, s32 len) {
    const u8 *src = buf;
    u8 line_buf[0x90];
    s32 pos = 0;
    s32 idx;

    (void)unused_ctx;

    for (idx = 0; idx < len; idx++) {
        u8 ch = src[idx];

        if (ch == '\t') {
            s32 col;

            do {
                line_buf[pos++] = ' ';
                col = (s32)gStaticData_0070 + 1;
                gStaticData_0070 = (u32)col;
            } while ((col % 8) != 0);
        } else if (ch == '\n') {
            line_buf[pos++] = '\n';
            gStaticData_0070 = 0U;
        } else {
            line_buf[pos++] = ch;
            gStaticData_0070 = (u32)((s32)gStaticData_0070 + 1);
        }

        if ((ch == '\n') || (pos >= 0x65)) {
            InputSave_FlushLineBuffer(line_buf, pos);
            pos = 0;
        }
    }

    if (pos != 0) {
        InputSave_FlushLineBuffer(line_buf, pos);
    }

    return 1;
}

void InputSave_Step_0031(void *fmt, void *first_arg, s32 extra_a, s32 extra_b) {
    (void)extra_a;
    (void)extra_b;
    InputSave_CallPutfld(InputSave_Step_0030, 0, fmt, &first_arg);
}

void InputSave_Step_0032(void *thread_ptr) {
    const FaultThread *thread = thread_ptr;
    const FaultThreadContext *ctx = &thread->context;
    u32 stack_addr;
    s32 word_idx;

    InputSave_FaultPrintf(gStaticData_0570, thread->id);
    InputSave_FaultPrintf(gStaticData_0571, ctx->pc);
    InputSave_PrintRegisterFlags(ctx->cause, gStaticData_0572, gStaticData_0071);
    InputSave_PrintRegisterFlags(ctx->sr, gStaticData_0573, gStaticData_0072);
    InputSave_FaultPrintf(gStaticData_0574, ctx->badvaddr);

    InputSave_FaultPrintf(gStaticData_0575, ctx->at, ctx->v0, ctx->v1);
    InputSave_FaultPrintf(gStaticData_0576, ctx->a0, ctx->a1, ctx->a2);
    InputSave_FaultPrintf(gStaticData_0577, ctx->a3, ctx->t0, ctx->t1);
    InputSave_FaultPrintf(gStaticData_0578, ctx->t2, ctx->t3, ctx->t4);
    InputSave_FaultPrintf(gStaticData_0579, ctx->t5, ctx->t6, ctx->t7);
    InputSave_FaultPrintf(gStaticData_0580, ctx->s0, ctx->s1, ctx->s2);
    InputSave_FaultPrintf(gStaticData_0581, ctx->s3, ctx->s4, ctx->s5);
    InputSave_FaultPrintf(gStaticData_0582, ctx->s6, ctx->s7, ctx->t8);
    InputSave_FaultPrintf(gStaticData_0583, ctx->t9, ctx->gp, ctx->sp);
    InputSave_FaultPrintf(gStaticData_0584, ctx->s8, ctx->ra);

    InputSave_PrintRegisterFlags(ctx->fpcsr, gStaticData_0585, gStaticData_0073);

    InputSave_FaultPrintf(gStaticData_0586, ctx->fp[0], ctx->fp[1]);
    InputSave_FaultPrintf(gStaticData_0587, ctx->fp[2], ctx->fp[3]);
    InputSave_FaultPrintf(gStaticData_0588, ctx->fp[4], ctx->fp[5]);
    InputSave_FaultPrintf(gStaticData_0589, ctx->fp[6], ctx->fp[7]);
    InputSave_FaultPrintf(gStaticData_0590, ctx->fp[8], ctx->fp[9]);
    InputSave_FaultPrintf(gStaticData_0591, ctx->fp[10], ctx->fp[11]);
    InputSave_FaultPrintf(gStaticData_0592, ctx->fp[12], ctx->fp[13]);
    InputSave_FaultPrintf(gStaticData_0593, ctx->fp[14], ctx->fp[15]);

    InputSave_FaultPrintf(gStaticData_0594);

    stack_addr = (u32)ctx->sp;
    for (word_idx = 0; word_idx < 0x200; word_idx++) {
        if ((word_idx & 7) == 0) {
            InputSave_FaultPrintf(gStaticData_0595, stack_addr);
        }
        InputSave_FaultPrintf(gStaticData_0596, N64_MMIO_REG(stack_addr));
        stack_addr += 4U;
        if ((word_idx & 7) == 7) {
            InputSave_FaultPrintf(gStaticData_0597);
        }
    }
}

void InputSave_Leaf_0033(void *reg_ptr, void *label) {
    u32 reg_value = 0U;

    memcpy(&reg_value, &reg_ptr, sizeof(reg_value));
    InputSave_PrintRegisterFlags(reg_value, label, NULL);
}

void InputSave_Step_0034(s32 unused_arg) {
    void *msg = NULL;
    u8 *null_base = NULL;

    (void)unused_arg;

    __osSdkHelper_117(0xC, gWorkMem_0098, &null_base[0x10]);
    gWorkMem_0101 = 0U;

    for (;;) {
        void *fault_thread = NULL;
        s32 thread_addr;

        InputSave_FaultPrintf(gStaticData_0603);
        osSendMesg(gWorkMem_0098, &msg, 1);
        InputSave_FaultPrintf(gStaticData_0604);

        thread_addr = __osSdkHelper_189();
        gWorkMem_0100 = (u32)thread_addr;

        InputSave_FaultPrintf(gStaticData_0605);
        if (gWorkMem_0100 != 0U) {
            memcpy(&fault_thread, &gWorkMem_0100, sizeof(gWorkMem_0100));
            InputSave_Step_0032(fault_thread);
        }

        InputSave_FaultPrintf(gStaticData_0606);
        if (gWorkMem_0100 != 0U) {
            InputSave_FaultPrintf(gStaticData_0607);
            InputSave_Step_0036(fault_thread);
        }
    }
}

void InputSave_Step_0035(void) {
    void *msg_raw = gWorkMem_0099;
    void **msg_buf = msg_raw;

    osCreateMesgQueueInit(gWorkMem_0098, msg_buf, 1);
    /* Note: cvl_sdk.h declares osSetEventMesg(3 args) at the osCreateThread slot. */
    osSetEventMesg(5U, gWorkMem_0096, gWorkMem_0097);
    __osSdkHelper_200(gWorkMem_0096);
}

void InputSave_Step_0036(void *thread_ptr) {
    const FaultThread *thread = thread_ptr;
    u8 text_buf[0x30];
    s32 iter;

    (void)thread;

    for (iter = 0; iter < 0x2710; iter++) {
        InputSave_Step_0038(0x20, 0x64, text_buf);
        InputSave_Step_0038(0x20, 0x6E, text_buf);
        InputSave_Step_0038(0x20, 0x78, text_buf);
        InputSave_DrawFlagStub(gStaticData_0071);
    }
}

void InputSave_Leaf_0037(void) {
}

void InputSave_Step_0038(s32 x, s32 y, void *str) {
    const u8 *cursor = str;
    u8 ch = *cursor;

    while (ch != 0U) {
        cursor++;
        InputSave_Step_0039(x, y, (s32)ch);
        ch = *cursor;
        x += 8;
    }
}

void InputSave_Step_0039(s32 x, s32 y, s32 ch) {
    const void *pal_raw = gStaticData_0074;
    const u16 *palette = pal_raw;
    const u8 *glyph = InputSave_Leaf_0041(ch & 0xFF);
    s32 fb_addrs[3];
    s32 fb_idx;

    InputSave_Leaf_0040(x, y);

    fb_addrs[0] = gGameState.state_field_003C;
    fb_addrs[1] = gGameState.state_field_0040;
    fb_addrs[2] = gGameState.state_field_0044;

    for (fb_idx = 0; fb_idx < 3; fb_idx++) {
        const u8 *row_ptr = glyph;
        u32 row_addr = (u32)fb_addrs[fb_idx] + (u32)(x * 2) + (u32)(y * 0x280);
        s32 row;

        for (row = 0; row < 8; row++) {
            s32 byte_idx;

            for (byte_idx = 0; byte_idx < 4; byte_idx++) {
                u8 packed = row_ptr[byte_idx];
                u32 hi_nibble = (u32)(packed >> 4) & 0xFU;
                u32 lo_nibble = (u32)packed & 0xFU;
                u32 px_addr = row_addr + (u32)(byte_idx * 4);

                if (hi_nibble != 0U) {
                    u16 color = palette[hi_nibble];

                    N64_KSEG1_MEM(px_addr)[0] = (u8)(color >> 8);
                    N64_KSEG1_MEM(px_addr)[1] = (u8)(color & 0xFFU);
                }
                if (lo_nibble != 0U) {
                    u16 color = palette[lo_nibble];

                    N64_KSEG1_MEM(px_addr + 2U)[0] = (u8)(color >> 8);
                    N64_KSEG1_MEM(px_addr + 2U)[1] = (u8)(color & 0xFFU);
                }
            }
            row_ptr += 0x40;
            row_addr += 0x280U;
        }
    }
}

s32 InputSave_Leaf_0040(s32 x, s32 y) {
    s32 fb_addrs[3];

    fb_addrs[0] = gGameState.state_field_003C;
    fb_addrs[1] = gGameState.state_field_0040;
    fb_addrs[2] = gGameState.state_field_0044;

    return fb_addrs[gGameState.state_field_0078] + (x * 2) + (y * 0x280);
}

void * InputSave_Leaf_0041(s32 ch) {
    const void *coords_raw = gStaticData_0075;
    const FontGlyphCoord *coords = coords_raw;
    s32 code = ch & 0xFF;
    s32 col = (s32)coords[code - 0x30].x / 256;
    s32 row = (s32)coords[code - 0x30].y / 256;

    if (code == 0x20) {
        col = 0x0E;
        row = 3;
    }

    return gWorkMem_0522 + (col * 4) + (row << 9);
}

void InputSave_Step_0042(void *flag_table) {
    InputSave_DrawFlagStub(flag_table);
}

void InputSave_Math_0043(void *mq_ptr) {
    CvlMesgQueue *mq = mq_ptr;
    u32 start_count;
    s32 delta;
    f64 cycles;
    f64 tick_rate;

    if (mq->valid_count >= mq->msg_count) {
        osSendMesg(mq, NULL, 1);
    }

    osSendMesg(mq, NULL, 1);
    start_count = osGetCount();
    osSendMesg(mq, NULL, 1);
    delta = (s32)(osGetCount() - start_count);

    tick_rate = (gEngineSymbol_0003 == 0U) ? 50.0 : 60.0;
    cycles = (f64)delta;
    if (delta < 0) {
        cycles += 4294967296.0;
    }

    InputSave_Leaf_0044((f32)(tick_rate * cycles));
}

void InputSave_Leaf_0044(f32 freq) {
    memcpy(&gStaticData_0077, &freq, sizeof(freq));
}

void InputSave_Math_0045(s32 mode) {
    u32 now;

    switch (mode) {
        case INPUT_SAVE_PROF_SLOT0_START:
            now = (u32)__osSdkHelper_145();
            gWorkMem_0102 = now;
            gWorkMem_0103 = now;
            break;
        case INPUT_SAVE_PROF_SLOT0_STOP:
            InputSave_StopProfileSlot(gWorkMem_0103, gWorkMem_0104, gWorkMem_0108);
            break;
        case INPUT_SAVE_PROF_SLOT1_START:
            now = (u32)__osSdkHelper_145();
            gWorkMem_0105 = now;
            gWorkMem_0106 = now;
            break;
        case INPUT_SAVE_PROF_SLOT1_STOP:
            InputSave_StopProfileSlot(gWorkMem_0106, gWorkMem_0107, gWorkMem_0109);
            break;
        default:
            break;
    }
}

void InputSave_Math_0046(void *dl_cursor_ptr) {
    DisplayCmd **dl = dl_cursor_ptr;
    DisplayCmd *cmd;
    s32 frame_div = (s32)gStaticData_0076;
    f32 step_x = (f32)(240 / frame_div);
    f32 cpu_ms = 0.0f;
    f32 rsp_ms = 0.0f;
    f32 cpu_ratio;
    f32 rsp_ratio;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE7000000U;
    cmd->w1 = 0U;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE3000A01U;
    cmd->w1 = 0x00300000U;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xD9FFFFFEU;
    cmd->w1 = 0U;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE200001CU;
    cmd->w1 = 0x0F0A4000U;

    memcpy(&cpu_ms, gWorkMem_0108, sizeof(cpu_ms));
    memcpy(&rsp_ms, gWorkMem_0109, sizeof(rsp_ms));
    cpu_ratio = (f32)((f64)cpu_ms / (16.67 * (f64)frame_div));
    rsp_ratio = (f32)((f64)rsp_ms / (16.67 * (f64)frame_div));

    InputSave_Leaf_0048(dl_cursor_ptr, 0x03C103C1, cpu_ratio, 0);
    InputSave_Leaf_0048(dl_cursor_ptr, 0x001F001F, rsp_ratio, 4);
    InputSave_Leaf_0047(dl_cursor_ptr, step_x);

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE7000000U;
    cmd->w1 = 0U;
}

void InputSave_Leaf_0047(void *dl_cursor_ptr, f32 step_x) {
    DisplayCmd **dl = dl_cursor_ptr;
    DisplayCmd *cmd;
    s32 frame_div = (s32)gStaticData_0076;
    s32 tick_idx;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE7000000U;
    cmd->w1 = 0U;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xF7000000U;
    cmd->w1 = 0x00010001U;

    if (frame_div >= 0) {
        s32 step_int = (s32)step_x;

        for (tick_idx = 0; tick_idx <= frame_div; tick_idx++) {
            u32 x_pos = (u32)(((step_int * tick_idx) + 0x28) & 0x3FF) << 14;

            cmd = *dl;
            *dl = cmd + 1;
            cmd->w0 = x_pos | 0xF6000370U;
            cmd->w1 = x_pos | 0x00000348U;
        }
    }
}

void InputSave_Leaf_0048(void *dl_cursor_ptr, s32 color, f32 ratio, s32 y_offset) {
    DisplayCmd **dl = dl_cursor_ptr;
    DisplayCmd *cmd;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xE7000000U;
    cmd->w1 = 0U;

    if ((f64)ratio < 1.0) {
        f32 end_x_f = (240.0f * ratio) + 40.0f;
        u32 end_x = 0xFFFFFFFFU;

        cmd = *dl;
        *dl = cmd + 1;
        cmd->w0 = 0xF7000000U;
        cmd->w1 = (u32)color;

        if ((end_x_f >= 0.0f) && (end_x_f < 4294967296.0f)) {
            end_x = (u32)end_x_f;
        }

        cmd = *dl;
        *dl = cmd + 1;
        cmd->w0 = ((end_x & 0x3FFU) << 14) | 0xF6000000U | (((u32)(y_offset + 0xD8) & 0x3FFU) << 2);
        cmd->w1 = (((u32)(y_offset + 0xD2) & 0x3FFU) << 2) | 0x000A0000U;
        return;
    }

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = 0xF7000000U;
    cmd->w1 = 0x78017801U;

    cmd = *dl;
    *dl = cmd + 1;
    cmd->w0 = (((u32)(y_offset + 0xD8) & 0x3FFU) << 2) | 0xF6460000U;
    cmd->w1 = (((u32)(y_offset + 0xD2) & 0x3FFU) << 2) | 0x000A0000U;
}

void InputSave_Leaf_0049(void *node_ptr) {
    CvlObjectNode *node = node_ptr;

    node->figure = CoreObj_Step_0067(node, 0, 0xF4U, 1);
    CoreObj_Leaf_0039(node->state_stack, &node->state_depth);
}

void InputSave_Step_0050(void *node_ptr) {
    CvlObjectNode *node = node_ptr;
    InputSaveWatchList *list = node->figure;
    s32 list_handle = 0;
    s32 idx;

    memcpy(&list_handle, &list, sizeof(list_handle));
    if (InputSave_Leaf_0052(list_handle) == 0) {
        return;
    }

    for (idx = 0; idx < list->count; idx++) {
        InputSaveWatchEntry *entry = &list->entries[idx];
        CvlObjectNode *target = entry->target;
        s32 target_handle = 0;

        memcpy(&target_handle, &target, sizeof(target_handle));
        if (InputSave_Leaf_0052(target_handle) != 0) {
            const u32 *lookup = LookupTable_FindByKey(target_handle);

            if (lookup == NULL) {
                entry->miss_count++;
            } else if ((*lookup & 0x10U) != 0U) {
                InputSave_Leaf_0051(target, NULL, 1);
            }

            if ((entry->miss_count >= 0x28U) || ((target->flags & 0x8000U) != 0U)) {
                InputSave_Leaf_0051(target, NULL, 2);
            }
        } else {
            s32 shift_idx;

            for (shift_idx = idx; shift_idx + 1 < list->count; shift_idx++) {
                list->entries[shift_idx] = list->entries[shift_idx + 1];
            }
            list->count--;
            if (list->count < 0) {
                list->count = 0;
            }
            idx--;
        }
    }
}
