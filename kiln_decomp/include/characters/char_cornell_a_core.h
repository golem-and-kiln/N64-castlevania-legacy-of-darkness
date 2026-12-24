#ifndef CHAR_CORNELL_A_CORE_H
#define CHAR_CORNELL_A_CORE_H

#include "types/cvl_structs.h"

typedef void (*CornellNodeFn)(void *);
typedef u16 (*CornellCheckFn)(void *);
typedef void (*CornellInputStepFn)(s32);
typedef s32 (*CornellModelWalkFn)(void *, s32, void *);

/* VFX trail/ribbon attachment node created for Cornell's weapon effects */
typedef struct CornellVfxNode {
    u16 flags_00;
    s16 count_02;
    s16 pad_04;
    s16 param_06;
    u16 pad_08;
    u16 mode_flags;
    u8 pad_0C[10];
    s16 angle_16;
    Vec3f offset;
    f32 width_min;
    f32 width_max;
} CornellVfxNode;

/* Hierarchical 3D model / figure node (0x00..0x74) used by Cornell */
typedef struct CharCornellACornellModelNode {
    u16 type_flags;
    u16 vis_flags;
    u32 attr_flags;
    struct CharCornellACornellModelNode *parent;
    void *owner_link;
    struct CharCornellACornellModelNode *next_sibling;
    struct CharCornellACornellModelNode *first_child;
    void *matrix_ptr;
    void *draw_list;
    Vec3f base_pos;
    Vec3s base_rot;
    s16 rot_pad;
    u32 geom_offset;
    u32 seg_offset;
    u32 display_list;
    u32 model_id;
    u8 pad_44[12];
    Vec3f pos;
    u8 pad_5C[12];
    Vec3f scale;
} CharCornellACornellModelNode;

/* Packed part entry inside Cornell's model hierarchy definition */
typedef struct CornellModelPartEntry {
    u32 display_list;
    s16 flags;
    s16 offset_x;
    s16 offset_y;
    s16 offset_z;
} CornellModelPartEntry;

/* Model definition header + part table */
typedef struct CornellModelDef {
    u32 model_id;
    CornellModelPartEntry parts[18];
} CornellModelDef;

/* ROM/segment address range entry */
typedef struct CornellSegmentRange {
    u32 start_addr;
    u32 end_addr;
} CornellSegmentRange;

/* Hitbox / action parameter entry */
typedef struct CornellActionParam {
    u32 pad_00;
    u32 pad_04;
    f32 range_val;
} CornellActionParam;

/* Motion slot inside motion controller (0x1C bytes) */
typedef struct CornellMotionSlot {
    u8 pad_00[16];
    u32 state_word;
    u8 pad_14[8];
} CornellMotionSlot;

/* Motion/animation controller block (0x44 bytes) */
typedef struct CornellMotionCtrl {
    u8 flags;
    u8 pad_01[3];
    CornellMotionSlot slots[2];
    u8 pad_3C[8];
} CornellMotionCtrl;

/* Inner player work block pointed to by gWorkMem_0462 (at actor + 0x08) */
typedef struct CharCornellACornellPlayerWork {
    u32 status_flags;
    u32 flags_04;
    u16 state_flags_08;
    u16 state_flags_0A;
    u16 anim_flags;
    u16 combat_flags;
    u8 pad_10[4];
    Vec3f pos;
    u8 pad_20[12];
    Vec3f vel;
    u8 pad_38[4];
    f32 gravity;
    u8 pad_40[12];
    void *archive_handle;
    CornellMotionCtrl motion_ctrl_a;
    u16 motion_index;
    u16 pad_96;
    CornellMotionCtrl motion_ctrl_b;
    u8 pad_DC[6];
    s16 anim_next_id;
    u8 pad_E4[8];
    s16 timer_EC;
    s16 timer_EE;
    s16 timer_F0;
    u16 pad_F2;
    s16 timer_F4;
    s16 timer_F6;
    u8 pad_F8[380];
    f32 speed_274;
    f32 speed_278;
    f32 speed_27C;
    f32 speed_280;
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
} CharCornellACornellPlayerWork;

/* Outer actor work data pointed to by actor_obj->actor_data (0x34) */
typedef struct CornellActorWork {
    u32 action_flags;
    CornellVfxNode *vfx_root;
    CharCornellACornellPlayerWork player;
} CornellActorWork;

/* Archive entry header referenced during character asset setup */
typedef struct CornellArchiveEntry {
    u8 pad_00[36];
    void *model_data;
} CornellArchiveEntry;

/* Cornell character object node (0x00..0x38) */
typedef struct CornellActorObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CornellActorObject *parent;
    struct CornellActorObject *first_child;
    struct CornellActorObject *next_sibling;
    void *prev_sibling;
    CharCornellACornellModelNode *figure;
    u8 pad_28[12];
    CornellActorWork *actor_data;
} CornellActorObject;

#endif /* CHAR_CORNELL_A_CORE_H */
