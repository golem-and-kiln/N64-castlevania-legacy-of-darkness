#ifndef BOOT_AND_LOADER_CORE_H
#define BOOT_AND_LOADER_CORE_H

#include "types/cvl_structs.h"

/* Stage timing pair in static data */
typedef struct BootStageTimingState {
    u8 reserved_00[0x40];
    u16 target_val;
    u16 current_val;
} BootStageTimingState;

/* Status record entry iterated during boot check (stride 0x38) */
typedef struct BootStatusEntry {
    u8 reserved_00[0x0C];
    u16 kind_id;
    u8 reserved_0E[0x2A];
} BootStatusEntry;

/* Scheduler client registration node */
typedef struct BootSchedClient {
    struct BootSchedClient *next;
    void *msg_queue;
} BootSchedClient;

/* Scheduler task wrapper (OSScTask-compatible layout) */
typedef struct BootSchedTask {
    struct BootSchedTask *next;
    u32 state;
    u32 flags;
    s32 framebuffer;
    u8 task_data[0x40];
    void *msg_queue;
    void *msg;
} BootSchedTask;

/* N64 VI mode entry (stride 0x50) */
typedef struct BootViModeEntry {
    u8 data[0x50];
} BootViModeEntry;

/* RDP/RSP 64-bit display list command pair */
typedef struct BootAndLoaderBootGfxCmd {
    u32 w0;
    u32 w1;
} BootAndLoaderBootGfxCmd;

typedef s32 (*BootSdkFn0)(void);
typedef s32 (*BootSdkFn1I)(s32);
typedef s32 (*BootSdkFn1P)(void *);
typedef s32 (*BootSdkFn1D)(f64);
typedef s32 (*BootSdkFn2I)(s32, s32);
typedef s32 (*BootSdkFn3IPP)(s32, void *, void *);
typedef s32 (*BootSdkFn3PPI)(void *, void *, s32);
typedef s32 (*BootSdkFn4IPPI)(s32, void *, void *, s32);

/* Scheduler context (OSSched-compatible layout) */
typedef struct BootSchedulerContext {
    s16 retrace_msg;
    s16 prenmi_msg;
    CvlMesgQueue gfx_queue;
    void *gfx_msgs[8];
    CvlMesgQueue cmd_queue;
    void *cmd_msgs[8];
    CvlMesgQueue audio_queue;
    void *audio_msgs[8];
    CvlMesgQueue int_queue;
    void *int_msgs[8];
    CvlMesgQueue rsp_queue;
    void *rsp_msgs[8];
    CvlMesgQueue rdp_queue;
    void *rdp_msgs[8];
    CvlMesgQueue gfx_yield_queue;
    void *gfx_yield_msgs[8];
    CvlMesgQueue audio_wait_queue;
    void *audio_wait_msgs[8];
    u8 reserved_1c4[4];
    u8 event_thread[0x1B0];
    u8 audio_thread[0x1B0];
    u8 gfx_thread[0x1B0];
    u8 audio_post_thread[0x1B0];
    BootSchedClient *clients;
    BootSchedTask *cur_gfx_task;
    BootSchedTask *cur_audio_task;
    BootSchedTask *pending_gfx_task;
    u32 cur_fb_index;
    u32 pending_swap_count;
    u32 first_gfx_flag;
    u32 first_audio_flag;
    u32 reserved_8a8;
    u32 reserved_8ac;
    u32 reserved_8b0;
    u32 reserved_8b4;
    u32 reserved_8b8;
    u32 reserved_8bc;
    u32 reserved_8c0;
    u32 reserved_8c4;
} BootSchedulerContext;

/* Master game state fields used by boot and display initialization */
typedef struct BootGameState {
    u32 frame_count;
    f32 target_fps;
    f32 current_fps;
    f32 fps_ratio;
    u32 status_flags;
    void *display_lists[3];
    s32 frame_counter_20;
    s16 buffer_count;
    s16 dl_index;
    u8 reserved_28[2];
    s16 reset_flag;
    u8 reserved_2c[8];
    s16 hires_mode;
    s16 reserved_36;
    s16 reserved_38;
    u8 reserved_3a[2];
    void *framebuffers[3];
    u8 reserved_48[4];
    s16 screen_w;
    s16 screen_h;
    s16 vi_x_offset;
    s16 vi_y_offset;
    s16 vi_x_end;
    s16 vi_y_end;
    u8 reserved_58[0x22];
    u16 color_depth_flag;
    u8 reserved_7c[3];
    u8 alpha_limit;
    s16 boot_mode_req;
    s16 boot_mode_cur;
    u8 reserved_84[2];
    s16 frame_skip_target;
    s16 frame_skip_counter;
    u8 reserved_8a[2];
    s16 video_sync_flag;
    u8 reserved_8e[10];
    s16 fog_near;
    s16 fog_far;
    u8 reserved_9c[0x490];
    u16 lag_frame_count;
    u8 reserved_52e[0x2070];
    s16 init_slot_259e;
    u8 reserved_25a0[0x2DA];
    s16 player_hp;
    s16 player_max_hp;
    s16 subweapon_id;
    u32 clear_word_2880;
    u8 clear_bytes_2884[64];
    s32 global_flags;
    u8 reserved_28c8[0x2F8];
    s16 fade_out_frames;
    s16 fade_in_frames;
} BootGameState;

#endif /* BOOT_AND_LOADER_CORE_H */
