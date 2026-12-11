#ifndef STAGES_STAGE_BELL_ALCOVE_H
#define STAGES_STAGE_BELL_ALCOVE_H

#include "common.h"

typedef enum StageBellAlcoveState {
    BELL_ALCOVE_STATE_INIT = 0,
    BELL_ALCOVE_STATE_SPIN = 1,
    BELL_ALCOVE_STATE_DESTROY = 2
} StageBellAlcoveState;

typedef struct StageBellAlcoveModel {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u8 fog_color_18[4];
    u8 pad_1C[8];
    u8 env_color_24[4];
    u8 pad_28[0x14];
    u32 dlist_addr;
    s32 env_param_40;
    u8 pad_44[0x18];
    s16 rot_x;
    u8 pad_5E[0x16];
    void *render_handle;
} StageBellAlcoveModel;

typedef struct StageBellAlcoveObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageBellAlcoveModel *model;
    u8 pad_28[0x0C];
    s32 spin_timer;
    s32 spin_speed;
    s32 target_spin_speed;
    u8 pad_40[0x30];
    s32 *stage_data;
} StageBellAlcoveObj;

#endif /* STAGES_STAGE_BELL_ALCOVE_H */
