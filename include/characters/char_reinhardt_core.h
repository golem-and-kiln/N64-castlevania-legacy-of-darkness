#ifndef CHAR_REINHARDT_CORE_H
#define CHAR_REINHARDT_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-slot motion/animation control state embedded in Reinhardt work blocks */
typedef struct ReinhardtMotionSlot {
    u32 header;
    u8 flags;
    u8 pad_05[11];
    u32 state_val;
    u8 pad_14[8];
} ReinhardtMotionSlot;

typedef struct ReinhardtMotionCtrl {
    u8 flags;
    u8 pad_01[3];
    ReinhardtMotionSlot slots[2];
    u8 pad_3C[8];
} ReinhardtMotionCtrl;

/* Sub-work block at +0x08 inside ReinhardtWork */
typedef struct ReinhardtSubWork {
    u32 flags;
    u32 frame_timer;
    u16 flags_08;
    u16 field_0A;
    u16 state_flags;
    u16 motion_flags;
    u32 pad_10;
    Vec3f pos;
    Vec3f pad_20;
    Vec3f vel;
    u32 pad_38;
    f32 move_accel;
    u8 pad_40[12];
    void *archive_handle;
    ReinhardtMotionCtrl motion_a;
    s16 motion_b_mode;
    u16 pad_96;
    ReinhardtMotionCtrl motion_b;
    u8 pad_DC[6];
    s16 next_action;
    u8 pad_E4[8];
    s16 timer_EC;
    s16 timer_EE;
    s16 timer_F0;
    s16 pad_F2;
    s16 timer_F4;
    s16 timer_F6;
    u8 pad_F8[0x17C];
    f32 param_274;
    f32 param_278;
    f32 param_27C;
    f32 param_280;
    f32 param_284;
    f32 param_288;
    f32 param_28C;
    f32 param_290;
    f32 param_294;
    f32 param_298;
    f32 param_29C;
    f32 param_2A0;
    f32 param_2A4;
    f32 param_2A8;
    f32 param_2AC;
    f32 param_2B0;
    f32 param_2B4;
    f32 param_2B8;
    f32 param_2BC;
    f32 param_2C0;
    f32 param_2C4;
} ReinhardtSubWork;

/* Main Reinhardt character work structure (0x2E0 bytes) */
typedef struct ReinhardtWork {
    u32 flags;
    void *vfx_group;
    ReinhardtSubWork sub;
} ReinhardtWork;

/* Scene hierarchy model node used by Reinhardt figure setup */
typedef struct ReinhardtModelNode {
    u16 flags;
    u16 part_flags;
    u32 pad_04;
    struct ReinhardtModelNode *parent;
    void *owner_link;
    struct ReinhardtModelNode *next_sibling;
    struct ReinhardtModelNode *first_child;
    u8 pad_18[28];
    u32 dlist_34;
    u32 seg_base_38;
    u32 dlist_3C;
    u32 material_40;
    u8 pad_44[12];
    Vec3f offset;
} ReinhardtModelNode;

/* Reinhardt actor object node */
typedef struct ReinhardtActor {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    struct ReinhardtActor *parent;
    struct ReinhardtActor *first_child;
    struct ReinhardtActor *next_sibling;
    void *prev_sibling;
    ReinhardtModelNode *figure;
    s16 state_index;
    s16 timer;
    void *figure_alt;
    u32 pos_x_bits;
    ReinhardtWork *work;
} ReinhardtActor;

/* VFX group/element descriptors used during Reinhardt effect initialization */
typedef struct ReinhardtVfxGroup {
    u8 pad_00[10];
    u16 flags_0A;
} ReinhardtVfxGroup;

typedef struct ReinhardtVfxNode {
    u16 flags_00;
    u16 mode_02;
    u16 pad_04;
    u16 param_06;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[10];
    s16 angle_16;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 size_24;
    f32 size_28;
} ReinhardtVfxNode;

/* Archive wrapper returned by Archive_Step_0080 */
typedef struct ReinhardtArchiveHandle {
    u8 pad_00[0x24];
    void *payload;
} ReinhardtArchiveHandle;

/* Model part and variant descriptors */
typedef struct ReinhardtModelPart {
    u32 dlist_offset;
    u16 flags;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
} ReinhardtModelPart;

typedef struct ReinhardtModelDesc {
    u32 material_id;
    ReinhardtModelPart parts[15];
} ReinhardtModelDesc;

/* DMA range pair for character archive sizing */
typedef struct ReinhardtDmaRange {
    u32 start_off;
    u32 end_off;
} ReinhardtDmaRange;

/* Overlay status block at gWorkMem_0110 */
typedef struct ReinhardtStatusMem {
    u16 pad_00[2];
    u16 active;
    u16 flags_06;
    u16 flags_08;
} ReinhardtStatusMem;

/* Per-variant display-list overrides applied after hierarchy traversal */
typedef struct ReinhardtVariantPatch {
    u32 root_dlist;
    u32 arm_a_dlist;
    u32 arm_b_dlist;
    u8 use_empty_root;
} ReinhardtVariantPatch;

#endif /* CHAR_REINHARDT_CORE_H */
