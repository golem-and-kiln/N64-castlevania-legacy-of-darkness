#ifndef CORE_OBJECT_TREE_CORE_H
#define CORE_OBJECT_TREE_CORE_H

#include "common.h"

typedef struct CoreBootEntry {
    u16 kind_id;
    u16 flags;
    u16 reserved_04;
    u16 delay_frames;
    u8 state_idx;
    u8 load_phase;
    u8 state_tail[4];
    s16 state_depth;
    void (*callback)(s32);
    struct CoreBootEntry *parent;
    struct CoreBootEntry *first_child;
    struct CoreBootEntry *next_sibling;
    void *prev_sibling;
    s32 module_id;
    s16 state_index;
    s16 timer;
    void *figure;
    u8 payload[0x40];
} CoreBootEntry;

typedef enum CoreBootLoadPhase {
    CORE_BOOT_PHASE_INIT = 0,
    CORE_BOOT_PHASE_LOAD = 1
} CoreBootLoadPhase;

typedef void (*CoreModuleStepFn)(void *);

typedef struct CoreModuleDesc {
    s32 alt_flag_0;
    s32 alt_flag_1;
    void (*on_init)(void);
    CoreModuleStepFn on_step;
    u8 payload[0x40];
} CoreModuleDesc;

typedef struct CoreStagePreset {
    s16 boot_node_id;
    s16 init_mode;
    s16 scale_base;
    s16 init_arg;
    u32 reserved_08;
} CoreStagePreset;

typedef struct CoreHeapArena {
    u16 flags;
    u16 reserved_02;
    u32 size;
    void *base;
} CoreHeapArena;

typedef struct CoreHeapBlock {
    s16 status;
    u16 reserved_02;
    u32 size;
    void *current_buf;
    void *buffers[3];
} CoreHeapBlock;

typedef struct CoreRefNode {
    struct CoreRefNode *next;
    void *data;
} CoreRefNode;

typedef struct CoreDisplayState {
    s16 field_00;
    s16 field_02;
    f32 frame_divisor;
    f32 base_fps;
    f32 frame_rate;
    s32 field_10;
    void *gfx_buffers[3];
    s32 field_20;
    s16 buf_count;
    s16 gfx_buf_index;
    s16 pause_pending;
    s16 field_2A;
    s16 buf_index;
    s16 field_2E;
    s16 field_30;
    s16 field_32;
    s16 expansion_pak_flag;
    s16 video_init_pending;
    s16 video_initialized;
    s16 field_3A;
    void *framebuffers[3];
    s32 field_48;
    s16 screen_width;
    s16 screen_height;
    s16 viewport_x0;
    s16 viewport_y0;
    s16 viewport_x1;
    s16 viewport_y1;
    s16 field_58[4];
    s16 crop_x0[3];
    s16 crop_y0[3];
    s16 crop_x1[3];
    s16 crop_y1[3];
    s16 fallback_buf_index;
    s16 field_7A;
    u8 field_7C[4];
    s16 fade_mode;
    s16 fade_active;
    s16 music_mode_flag;
    s16 stage_music_flag;
    s16 field_88;
    s16 field_8A;
    s16 scheduler_sync_flag;
} CoreDisplayState;

typedef struct CoreViBufferEntry {
    u32 reserved_00[3];
    void *framebuffer;
    u32 reserved_10[18];
} CoreViBufferEntry;

typedef union CoreMemView {
    void *ptr;
    void **ptr_slot;
    u8 *bytes;
    u16 *uhalfs;
    s16 *halfs;
    u32 *uwords;
    s32 *words;
    CoreBootEntry *boot_entry;
    CoreModuleDesc *module_desc;
    CoreStagePreset *stage_preset;
    CoreHeapArena *heap_arena;
    CoreHeapBlock *heap_block;
    CoreRefNode *ref_node;
    CoreDisplayState *display_state;
    CoreViBufferEntry *vi_entry;
    CoreModuleStepFn *step_fn;
    u32 u32_val;
    s32 s32_val;
    size_t addr;
} CoreMemView;

typedef union CoreSdkFnView {
    s32 (*raw)();
    void (*fn_s32)(s32);
    void (*fn_u32)(u32);
    void (*fn_f32)(f32);
    void (*fn_ptr_s32)(void *, s32);
} CoreSdkFnView;

static inline CoreMemView Core_MemFromPtr(void *ptr) {
    CoreMemView view;
    view.ptr = ptr;
    return view;
}

static inline CoreMemView Core_MemFromU32(u32 value) {
    CoreMemView view;
    view.ptr = NULL;
    view.u32_val = value;
    return view;
}

static inline CoreMemView Core_MemFromAddr(size_t addr) {
    CoreMemView view;
    view.addr = addr;
    return view;
}

static inline CoreSdkFnView Core_SdkFn(s32 (*raw)()) {
    CoreSdkFnView view;
    view.raw = raw;
    return view;
}

#endif /* CORE_OBJECT_TREE_CORE_H */
