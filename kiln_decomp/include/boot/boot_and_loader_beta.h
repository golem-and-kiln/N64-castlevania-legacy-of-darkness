#ifndef BOOT_AND_LOADER_BETA_H
#define BOOT_AND_LOADER_BETA_H

#include "common.h"

typedef void (*BootStateHandler)(void *);

typedef struct BootStateSlot {
    u8 step;
    u8 state_id;
} BootStateSlot;

typedef struct BootTaskNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    BootStateSlot state_slots[3];
    s16 state_depth;
    BootStateHandler callback;
    struct BootTaskNode *parent;
    struct BootTaskNode *first_child;
    struct BootTaskNode *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    f32 pos_x;
    s32 param_34;
} BootTaskNode;

typedef struct BootStageDesc {
    s16 stage_id;
    u8 pad_02[10];
} BootStageDesc;

typedef struct BootSubsystemSlot {
    BootTaskNode *node;
    s32 tick_count;
} BootSubsystemSlot;

typedef struct BootAndLoaderBootGameStateView {
    u8 pad_0000[0x80];
    s16 boot_mode_req;
    s16 boot_mode_cur;
    u8 pad_0084[0x0C];
    u8 boot_fade_r;
    u8 boot_fade_g;
    u8 boot_fade_b;
    u8 pad_0093[0x0B];
    s16 motion_pause_next;
    u8 pad_00A0[0x2830];
    s16 stage_overlay_index;
    s16 room_index;
    u8 pad_28D4[0x30];
    s16 stage_rom_entry;
    u8 pad_2906[2];
    u32 flags_2908;
    BootSubsystemSlot subsystems[10];
    u8 pad_295C[0x1C4];
    s32 counter_2B20;
    u8 pad_2B24[0x24];
    s32 boot_ready_flag;
    s16 prev_menu_mode;
    s16 menu_mode;
    u8 pad_2B50[0x1C];
    u16 *player_actor_ptr;
    BootTaskNode *slot_2B70;
    u8 pad_2B74[0x44];
    s16 next_stage_overlay_index;
    s16 next_room_index;
    u8 stage_fade_r;
    u8 stage_fade_g;
    u8 stage_fade_b;
    u8 pad_2BBF;
    u16 fade_out_frames;
    u16 fade_in_frames;
    u8 pad_2BC4[4];
    s32 cutscene_id;
    s32 next_cutscene_id;
    u32 cutscene_flags;
} BootAndLoaderBootGameStateView;

#endif /* BOOT_AND_LOADER_BETA_H */
