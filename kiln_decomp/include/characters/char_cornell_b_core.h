#ifndef CHAR_CORNELL_B_CORE_H
#define CHAR_CORNELL_B_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*CornellNodeFn)(void *);
typedef u16 (*CornellCheckFn)(void *);
typedef void (*CornellAnimFn)(s32);
typedef s32 (*CornellPoseCb)(void *, s32, void *);

/* Hierarchical object state slot */
typedef struct CharCornellBCornellStateSlot {
    u8 counter;
    u8 state;
} CharCornellBCornellStateSlot;

/* Scene/actor object node layout used by Cornell B core */
typedef struct CornellObjectNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CharCornellBCornellStateSlot state_slots[3];
    s16 state_depth;
    CornellNodeFn destroy_cb;
    void *links[4];
    struct CornellFigure *figure;
    u8 pad_28[12];
    struct CornellWork *work;
} CornellObjectNode;

/* Hierarchical figure/bone node layout */
typedef struct CornellFigure {
    s16 flags0;
    u16 flags2;
    u32 attr;
    struct CornellFigure *parent;
    void *owner;
    struct CornellFigure *next_sibling;
    struct CornellFigure *first_child;
    u8 pad_18[0x1C];
    u32 seg_offset;
    u32 phys_addr;
    u32 dlist_addr;
    s32 model_id;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} CornellFigure;

/* Animation channel descriptor */
typedef struct CharCornellBCornellAnimSlot {
    u8 flags;
    u8 pad_01[19];
    s32 active;
    s32 pad_18;
} CharCornellBCornellAnimSlot;

/* Cornell actor state block (embedded at +0x08 in CornellWork) */
typedef struct CornellActor {
    u32 flags0;
    void *vfx_ptr_04;
    u16 flags_08;
    u16 flags_0A;
    u16 flags_0C;
    u16 flags_0E;
    u32 pad_10;
    Vec3f pos;
    u8 pad_20[12];
    Vec3f vel;
    s32 pad_38;
    f32 gravity;
    u8 pad_40[12];
    void *archive_handle;
    CharCornellBCornellAnimSlot anim_slots[2];
    u8 pad_88[12];
    s16 anim_mode;
    s16 pad_96;
    CharCornellBCornellAnimSlot sub_anim;
    u8 pad_B4[0x2E];
    s16 anim_status;
    u8 pad_E4[8];
    s16 timer_EC;
    s16 timer_EE;
    s16 timer_F0;
    s16 pad_F2;
    s16 timer_F4;
    s16 timer_F6;
    u8 pad_F8[0x17C];
    f32 stat_274;
    f32 stat_278;
    f32 stat_27C;
    f32 stat_280;
    f32 stat_284;
    f32 stat_288;
    f32 stat_28C;
    f32 stat_290;
    f32 stat_294;
    f32 stat_298;
    f32 stat_29C;
    f32 stat_2A0;
    f32 stat_2A4;
    f32 stat_2A8;
    f32 stat_2AC;
    f32 stat_2B0;
    f32 stat_2B4;
    f32 stat_2B8;
    f32 stat_2BC;
    f32 stat_2C0;
    f32 stat_2C4;
} CornellActor;

/* Root actor work allocation */
typedef struct CornellWork {
    u32 flags0;
    void *vfx_handle;
    CornellActor actor;
} CornellWork;

/* VFX attachment node */
typedef struct CharCornellBCornellVfxNode {
    s16 flags_00;
    s16 hit_type;
    s16 pad_04;
    s16 damage;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[10];
    s16 angle_z;
    f32 offset_x;
    f32 offset_y;
    f32 pad_20;
    f32 size_a;
    f32 size_b;
} CharCornellBCornellVfxNode;

/* Archive handle header */
typedef struct CornellArchiveHandle {
    u8 pad_00[0x24];
    void *model_root;
} CornellArchiveHandle;

/* Collision descriptor flags */
typedef struct CornellColFlags {
    u32 pad_00;
    u32 flags;
} CornellColFlags;

/* Sub-state flags header */
typedef struct CornellSubFlags {
    u32 pad_00;
    u16 active;
    u16 mode_flags;
} CornellSubFlags;

/* Frame delta header of gGameState */
typedef struct CornellGameStateHead {
    u32 pad_00[2];
    f32 frame_scale;
} CornellGameStateHead;

/* Segment range descriptor */
typedef struct CornellSegRange {
    u32 start;
    u32 end;
} CornellSegRange;

/* Limb display-list and offset descriptor */
typedef struct CornellPoseEntry {
    u32 dlist;
    s16 flags;
    s16 x;
    s16 y;
    s16 z;
} CornellPoseEntry;

typedef struct CornellModelDesc0 {
    s32 model_id;
    CornellPoseEntry entries[23];
} CornellModelDesc0;

typedef struct CornellModelDesc1 {
    s32 model_id;
    CornellPoseEntry entries[18];
} CornellModelDesc1;

#endif /* CHAR_CORNELL_B_CORE_H */
