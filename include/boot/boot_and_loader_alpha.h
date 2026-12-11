#ifndef BOOT_AND_LOADER_ALPHA_H
#define BOOT_AND_LOADER_ALPHA_H

#include "common.h"

typedef struct BootGfxCmd {
    u32 w0;
    u32 w1;
} BootGfxCmd;

typedef struct BootScTask {
    void *next;
    s32 state;
    u32 flags;
    s32 framebuffer;
    u32 task_type;
    u32 task_flags;
    void *ucode_boot;
    s32 ucode_boot_size;
    void *ucode;
    u32 ucode_size;
    void *ucode_data;
    u32 ucode_data_size;
    void *dram_stack;
    u32 dram_stack_size;
    void *output_buff;
    void *output_buff_size;
    void *data_ptr;
    s32 data_size;
    void *yield_data_ptr;
    u32 yield_data_size;
    void *msg_queue;
    s16 *msg;
} BootScTask;

typedef struct BootContStatus {
    u16 type;
    u8 status;
    u8 err_no;
} BootContStatus;

typedef struct BootContPad {
    u16 button;
    s8 stick_x;
    s8 stick_y;
    u8 err_no;
    u8 pad_05;
} BootContPad;

typedef struct BootControllerInput {
    s16 connected;
    u16 held;
    u16 pressed;
    s16 stick_x;
    s16 stick_y;
    u16 stick_dir_held;
    u16 stick_dir_pressed;
} BootControllerInput;

typedef struct BootInputSample {
    u16 held;
    u16 pressed;
    s16 stick_x;
    s16 stick_y;
} BootInputSample;

typedef struct BootLoadDesc {
    u32 id_and_flags;
    void *value;
} BootLoadDesc;

typedef struct BootIoMesg {
    u16 type;
    u8 pri;
    u8 status;
    void *ret_queue;
    void *dram_addr;
    void *dev_addr;
    u32 size;
} BootIoMesg;

typedef struct BootZStream {
    void *next_in;
    u32 avail_in;
    u32 total_in;
    void *next_out;
    u32 avail_out;
    u32 total_out;
    void *msg;
    void *state;
    void *zalloc;
    void *zfree;
    void *opaque;
    s32 data_type;
    u32 adler;
    u32 reserved;
} BootZStream;

typedef struct BootGameStateView {
    u8 pad_0000[0x14];
    void *dl_buffers[3];
    u8 pad_0020[0x4];
    s16 buf_count;
    s16 cur_dl_idx;
    u8 pad_0028[0x4];
    s16 next_task_slot;
    s16 cur_task_slot;
    s16 prev_task_slot;
    u8 pad_0032[0xA];
    s32 framebuffers[3];
    u8 pad_0048[0x4];
    s16 screen_width;
    u8 pad_004E[0x2];
    s16 scissor_left;
    s16 scissor_top;
    s16 scissor_right;
    s16 scissor_bottom;
    u8 pad_0058[0x20];
    s16 active_task_idx;
    u16 color_size_flags;
    u8 clear_r;
    u8 clear_g;
    u8 clear_b;
    u8 clear_a;
    u8 pad_0080[0x4B4];
    BootControllerInput controllers[4];
    u8 pending_load_count;
    u8 pad_056D[0x3];
    void *loaded_values[512];
    BootLoadDesc *pending_loads[8];
} BootGameStateView;

#endif /* BOOT_AND_LOADER_ALPHA_H */
