#ifndef CHAR_CORNELL_B_ALPHA_H
#define CHAR_CORNELL_B_ALPHA_H

#include "common.h"
#include "types/cvl_constants.h"
#include "types/cvl_math.h"

#define CORNELL_PLAYER_LOCK_MASK (CVL_FLAG_HIGH_BIT32 | 0x0003C000U)

typedef enum CornellMainSlot {
    CORNELL_MAIN_SLOT_A = 0,
    CORNELL_MAIN_SLOT_B = 1,
    CORNELL_MAIN_SLOT_C = 2
} CornellMainSlot;

typedef enum CornellSubPhaseA {
    CORNELL_SUB_A_INIT = 0,
    CORNELL_SUB_A_WAIT_READY = 1,
    CORNELL_SUB_A_START = 2,
    CORNELL_SUB_A_RAMP_UP = 3,
    CORNELL_SUB_A_HOLD = 4,
    CORNELL_SUB_A_RAMP_DOWN = 5
} CornellSubPhaseA;

typedef enum CornellSubPhaseB {
    CORNELL_SUB_B_INIT = 0,
    CORNELL_SUB_B_START = 1,
    CORNELL_SUB_B_RAMP_UP = 2,
    CORNELL_SUB_B_HOLD = 3,
    CORNELL_SUB_B_RAMP_DOWN = 4
} CornellSubPhaseB;

typedef enum CornellInputMode {
    CORNELL_INPUT_MODE_1 = 1,
    CORNELL_INPUT_MODE_4 = 4,
    CORNELL_INPUT_MODE_7 = 7,
    CORNELL_INPUT_MODE_9 = 9,
    CORNELL_INPUT_MODE_10 = 10
} CornellInputMode;

typedef struct CornellStateSlot {
    u8 counter;
    u8 state_id;
} CornellStateSlot;

typedef struct CornellControllerInput {
    u8 reserved_00[4];
    u16 port0_status;
    u16 port0_held;
    u16 port0_pressed;
    u8 reserved_0a[8];
    u16 port1_status;
    u16 port1_pressed;
} CornellControllerInput;

typedef struct CornellSlotTargetData {
    u32 reserved_00;
    s32 param_b;
    s32 param_a;
    Vec3f pos;
    u8 reserved_18[6];
    s16 kind_param;
} CornellSlotTargetData;

typedef struct CornellSlotTarget {
    u16 type_id;
    u16 flags_02;
    u8 reserved_04[0x50];
    CornellSlotTargetData *data;
    u32 reserved_58;
    u32 flags;
} CornellSlotTarget;

typedef struct CornellTransformEntry {
    u32 flags;
    u32 reserved_04;
    s32 val_08;
    s32 val_0c;
    u32 words[5];
} CornellTransformEntry;

typedef struct CornellWorkEntry {
    u32 flags;
    u32 reserved_04[7];
    u32 transform_data[9];
    u32 reserved_44[3];
} CornellWorkEntry;

typedef struct CornellSlotItem {
    u32 flags;
    CornellSlotTarget *obj;
} CornellSlotItem;

typedef struct CornellWorkSub {
    u8 reserved_000[0x0C];
    u16 flags_0c;
    u16 flags_0e;
    u8 reserved_010[0x11A];
    s16 target_preset_idx;
    u8 reserved_12c[8];
    CornellWorkEntry entries[3];
    u8 reserved_224[0x50];
    f32 height_scale;
    u8 reserved_278[0x50];
    s32 lock_state;
    s32 slot_index;
    CornellSlotItem slots[2];
} CornellWorkSub;

typedef struct CharCornellBCornellPlayerWork {
    u32 owner_flags;
    u32 reserved_04;
    CornellWorkSub sub;
} CharCornellBCornellPlayerWork;

typedef struct CornellTargetAnchor {
    u8 reserved_00[0x10];
    struct CornellTargetAnchor *alt;
    u8 reserved_14[0x94];
    Vec3f pos;
} CornellTargetAnchor;

typedef struct CornellTransformChain {
    u8 reserved_00[0x10];
    CornellTargetAnchor *anchor;
    struct CornellTransformChain *next;
} CornellTransformChain;

typedef struct CharCornellBCornellActorNode {
    u8 reserved_00[0x14];
    CornellTransformChain *chain;
    u8 reserved_18[0x38];
    Vec3f pos;
    s16 reserved_5c;
    s16 yaw;
} CharCornellBCornellActorNode;

typedef struct CornellFxFigure {
    s16 flags_00;
    u16 flags_02;
    u8 reserved_04[0x10];
    struct CornellFxFigure *child;
    s32 handle_18;
    s32 color_1c;
    u8 reserved_20[0x18];
    u32 data_addr;
    u32 seg_offset;
    u32 render_id;
    u8 reserved_44[0x24];
    Vec3f scale;
} CornellFxFigure;

typedef struct CornellVfxObj {
    s16 flags_00;
    s16 mode_02;
    s16 reserved_04;
    s16 timer_06;
    s16 reserved_08;
    u16 flags_0a;
    u8 reserved_0c[0x4C];
    f32 param_58;
    f32 reserved_5c;
    f32 param_60;
} CornellVfxObj;

typedef struct CornellObjNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CornellStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    CornellFxFigure *fx_figure;
    u8 reserved_28[0x0C];
    CharCornellBCornellPlayerWork *player_work;
} CornellObjNode;

#endif /* CHAR_CORNELL_B_ALPHA_H */
