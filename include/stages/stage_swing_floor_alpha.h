#ifndef STAGE_SWING_FLOOR_ALPHA_H
#define STAGE_SWING_FLOOR_ALPHA_H

#include "common.h"

/* Swing floor / gear display-list configuration entry. */
typedef struct StageSwingFloorConfig {
    u32 dlist_addr;
    s16 swing_step;
    s16 reserved;
} StageSwingFloorConfig;

/* 22-byte per-area environment sound lookup entry. */
typedef struct StageSwingFloorAreaEntry {
    u16 sound_id;
    u8 reserved[20];
} StageSwingFloorAreaEntry;

STATIC_ASSERT(sizeof(StageSwingFloorConfig) == 8, "StageSwingFloorConfig size");
STATIC_ASSERT(sizeof(StageSwingFloorAreaEntry) == 0x16, "StageSwingFloorAreaEntry size");

/* Scene figure node allocated for swinging floor and gear subparts. */
typedef struct StageSwingFloorFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 primary_color;
    u8 pad_1C[0x08];
    u32 secondary_color;
    u8 pad_28[0x14];
    u32 dlist_addr;
    s32 work_mem;
    u8 pad_44[0x10];
    f32 sub_height;
    u8 pad_58[0x04];
    s16 swing_angle;
    u8 pad_5E[0x16];
    void *draw_obj;
} StageSwingFloorFigure;

/* Parent descriptor referenced by the swing floor object. */
typedef struct StageSwingFloorOwnerData {
    u32 header;
    u8 active_state[0x14];
    u16 variant;
} StageSwingFloorOwnerData;

/* Swinging floor / gear scene object node. */
typedef struct StageSwingFloorObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    StageSwingFloorFigure *fig;
    u8 pad_28[0x0C];
    const StageSwingFloorConfig *config;
    u8 is_activated;
    u8 pad_39[3];
    void (*prev_callback)(void *);
    u8 pad_40[0x24];
    s32 phase_timer;
    u8 pad_68[0x08];
    StageSwingFloorOwnerData *owner_data;
} StageSwingFloorObj;

/* Environment sound manager scene object node. */
typedef struct StageSwingFloorEnvObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    u16 sound_id;
} StageSwingFloorEnvObj;

#endif /* STAGE_SWING_FLOOR_ALPHA_H */
