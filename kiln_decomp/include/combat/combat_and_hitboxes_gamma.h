#ifndef COMBAT_AND_HITBOXES_GAMMA_H
#define COMBAT_AND_HITBOXES_GAMMA_H

#include "common.h"

typedef void (*CombatStateHandler)(void *);

typedef enum CombatTargetSlotId {
    COMBAT_TARGET_SLOT_0 = 0,
    COMBAT_TARGET_SLOT_1 = 1,
    COMBAT_TARGET_SLOT_2 = 2
} CombatTargetSlotId;

typedef enum CombatFadePhase {
    COMBAT_FADE_PHASE_0 = 0, /* Shrinks vtx[4]/[5].x toward 0 and adjusts y */
    COMBAT_FADE_PHASE_1 = 1, /* Ramps vtx[4]/[5].r up toward 0xFF */
    COMBAT_FADE_PHASE_2 = 2  /* Ramps vtx[4]/[5].r down toward 0 */
} CombatFadePhase;

typedef enum CombatMenuMode {
    COMBAT_MENU_MODE_9  = 9,  /* Requests pending flag bit 0x01 */
    COMBAT_MENU_MODE_10 = 10, /* Requests pending flag bit 0x40 and child flag 0x40 */
    COMBAT_MENU_MODE_14 = 14  /* Requests pending flag bit 0x20 and child flag 0x40 */
} CombatMenuMode;

typedef struct CombatVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} CombatVtx;

typedef struct CombatGfx {
    u32 w0;
    u32 w1;
} CombatGfx;

typedef struct CombatDlSlots {
    u32 header;
    CombatGfx *bufs[4];
} CombatDlSlots;

typedef struct CombatTargetEntry {
    u8 pad_00[0x0C];
    s16 target_flag;
} CombatTargetEntry;

typedef struct CombatTargetCtrl {
    u8 pad_00[0x06];
    u16 max_slots;
    u8 pad_08[0x04];
    s32 delta_x;
    s32 delta_y;
    u8 pad_14[0x0C];
    u32 flags;
    u8 entry_count;
    u8 pad_25[0x06];
    u8 selected_slot;
    u8 pad_2C[0x08];
    s32 result_val;
    u8 pad_38[0x10];
    void *slots[3];
    u8 pad_54[0x0C];
    u8 slot_modes[3];
    u8 pad_63;
    u8 slot_params[3];
    u8 pad_67[0x03];
    u8 slot_indices[3];
    u8 pad_6D[0x10];
    u8 default_mark;
    u8 pad_7E[0x11];
    u8 param_a;
    u8 param_b;
} CombatTargetCtrl;

typedef struct CombatTargetActor {
    u8 pad_00[0x38];
    CombatTargetCtrl *ctrl;
    CombatTargetEntry *entries;
    u8 pad_40[0x1C];
    void *target_0;
    void *target_1;
    void *target_2;
} CombatTargetActor;

typedef struct CombatEffectFig {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u32 draw_mode;
    u8 pad_1C[0x20];
    u32 phys_addr;
    u8 pad_40[0x10];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 pad_5C[0x02];
    s16 rot_y;
    s16 param_60;
    u8 pad_62[0x06];
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
} CombatEffectFig;

typedef struct CombatEffectCtrl {
    u8 flags;
    u8 width;
    u8 phase;
    u8 pad_03;
    s16 rate;
    s16 alpha_max;
    u16 alpha;
    s16 timer_0A;
    CombatDlSlots *dl_slots;
} CombatEffectCtrl;

typedef struct CombatEffectNode {
    u8 pad_00[0x08];
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    CombatEffectFig *fig;
    u8 pad_28[0x10];
    CombatVtx *vtx_buf;
    u8 pad_3C[0x04];
    CombatEffectCtrl *ctrl;
    s32 init_flags;
    f32 pos_x;
    f32 pos_y;
    f32 scale_x;
    f32 scale_y;
    s32 rate;
    s32 fade_step_a;
    u8 pad_60[0x04];
    s32 hide_flag;
    s32 fig_param;
    s32 fade_step_b;
} CombatEffectNode;

typedef struct CombatPauseChildObj {
    u8 pad_00[0x6C];
    s32 active_flag;
    u8 *status_flags;
} CombatPauseChildObj;

typedef struct CombatPauseCtrlNode {
    u8 pad_00[0x08];
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[0x40];
    s32 timer_50;
    u8 pad_54[0x04];
    s32 saved_flag_7C;
    CombatPauseChildObj *child;
    u8 *child_status;
    s32 menu_mode;
    u8 pad_68[0x04];
    u32 state_flags;
    u32 pending_flags;
} CombatPauseCtrlNode;

typedef struct CombatBootEntry {
    u8 pad_00[0x24];
    s32 mode;
} CombatBootEntry;

typedef struct CombatState295C {
    u8 pad_00[0x09];
    u8 state_09;
} CombatState295C;

typedef struct CombatGameStateHead {
    u8 pad_00[0x08];
    f32 float_08;
    u8 pad_0C[0x70];
    s32 fog_color;
} CombatGameStateHead;

#endif /* COMBAT_AND_HITBOXES_GAMMA_H */
