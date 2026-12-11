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

typedef struct BootGameStateView {
    u8 pad_0000[0x80];
    s16 field_0080;
    s16 field_0082;
    u8 pad_0084[0x0C];
    u8 field_0090;
    u8 field_0091;
    u8 field_0092;
    u8 pad_0093[0x0B];
    s16 field_009E;
    u8 pad_00A0[0x2830];
    s16 stage_overlay_index;
    s16 field_28D2;
    u8 pad_28D4[0x30];
    s16 field_2904;
    u8 pad_2906[2];
    u32 flags_2908;
    BootSubsystemSlot subsystems[10];
    u8 pad_295C[0x1C4];
    s32 counter_2B20;
    u8 pad_2B24[0x24];
    s32 field_2B48;
    s16 field_2B4C;
    s16 field_2B4E;
    u8 pad_2B50[0x1C];
    u16 *ptr_2B6C;
    BootTaskNode *slot_2B70;
    u8 pad_2B74[0x44];
    s16 field_2BB8;
    s16 field_2BBA;
    u8 field_2BBC;
    u8 field_2BBD;
    u8 field_2BBE;
    u8 pad_2BBF;
    u16 field_2BC0;
    u16 field_2BC2;
    u8 pad_2BC4[4];
    s32 field_2BC8;
    s32 field_2BCC;
    u32 field_2BD0;
} BootGameStateView;

#endif /* BOOT_AND_LOADER_BETA_H */
