#ifndef SCHEDULER_AND_TASKS_H
#define SCHEDULER_AND_TASKS_H

#include "common.h"

typedef struct SchedAudioConfig {
    s32 max_vvoices;
    s32 max_pvoices;
    s32 max_updates;
    s32 max_fxbusses;
    CvlDmaCallback (*dmaproc)(void);
    void *heap;
    s32 output_rate;
    u8 fx_type;
    u8 pad_1d[3];
    void *params;
} SchedAudioConfig;

typedef struct SchedAudioParams {
    s32 output_rate;
    u32 fps;
    s32 max_rsp_cmds;
} SchedAudioParams;

typedef struct SchedDmaBuffer {
    struct SchedDmaBuffer *next;
    struct SchedDmaBuffer *prev;
    u32 start_addr;
    u32 last_frame;
    void *ptr;
} SchedDmaBuffer;

typedef struct SchedDmaQueue {
    u8 initialized;
    u8 pad_01[3];
    SchedDmaBuffer *first_used;
    SchedDmaBuffer *first_free;
} SchedDmaQueue;

typedef struct SchedAudioTask {
    void *cmd_list;
    s16 cmd_count;
    s16 pad_06;
    void *sc_next;
    u32 sc_state;
    u32 sc_flags;
    void *sc_framebuffer;
    u32 type;
    u32 flags;
    void *ucode_boot;
    u32 ucode_boot_size;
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
    void *sc_msgQ;
    void *sc_msg;
    s16 msg_type;
    s16 pad_62;
    void *self_task;
} SchedAudioTask;

typedef struct SchedClientMsg {
    s16 msg_type;
    s16 pad_02;
    void *task;
} SchedClientMsg;

typedef struct SchedIoMesg {
    u32 words[6];
} SchedIoMesg;

enum {
    SCHED_MSG_PROCESS = 1,
    SCHED_MSG_IGNORE = 3,
    SCHED_MSG_QUIT = 32
};

#endif /* SCHEDULER_AND_TASKS_H */
