#ifndef CHAR_CORNELL_A_GAMMA_H
#define CHAR_CORNELL_A_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Leading timing view overlaid on gGameState offsets 0x04 and 0x08 */
typedef struct CornellGammaGameStateTiming {
    s16 frame_flags;
    s16 pad_02;
    f32 time_num;
    f32 time_den;
} CornellGammaGameStateTiming;

/* 16-byte N64 vertex entry stored in the cloth/cloak vertex buffer */
typedef struct CornellVtxEntry {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 tc_u;
    s16 tc_v;
    u8 rgba[4];
} CornellVtxEntry;

/* Double-buffered vertex table referenced from CornellVfxCtrl.slot_table */
typedef struct CornellVfxSlotTable {
    u32 header;
    void *entries[2];
} CornellVfxSlotTable;

/* Cloth/cloak VFX controller referenced at offset 0x64 of CornellCloakObject */
typedef struct CornellVfxCtrl {
    s32 dl_addr;
    void *seg_params;
    void *index_list;
    u32 reserved_0c;
    CornellVfxSlotTable *slot_table;
    u8 pad_14[12];
    u8 anim_state[0x28];
    u16 flags;
} CornellVfxCtrl;

/* Scene-graph joint/model node traversed from CornellCloakObject.skeleton_root */
typedef struct CornellJointNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CornellJointNode *parent;
    void *owner_link;
    struct CornellJointNode *next_sibling;
    struct CornellJointNode *first_child;
    u8 pad_18[36];
    u32 vfx_handle;
    u8 pad_40[32];
    s16 angle;
    u8 pad_62[22];
    Vec3f transform_pos;
} CornellJointNode;

/* Cornell cloak/cape object layout extending the base object header */
typedef struct CornellCloakObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CornellCloakObject *parent;
    struct CornellCloakObject *first_child;
    struct CornellCloakObject *next_sibling;
    void *prev_sibling;
    CornellJointNode *skeleton_root;
    s16 state_index;
    s16 timer;
    void *figure;
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    void *extra_data;
    u32 cloak_words[4];
    CornellVfxCtrl *vfx_ctrl;
} CornellCloakObject;

/* Initialization parameters copied onto the stack for UiSprite_Leaf_0051 */
typedef struct CornellCapeInitParams {
    u32 flags;
    Vec3f offset;
    Vec3f scale;
    s16 angle_1c;
    s16 step_phase;
    void *ctrl_data;
    void (*step_fn)(void *);
} CornellCapeInitParams;

/* Stack buffer passed to UiSprite_Leaf_0058 / UiSprite_Leaf_0060 */
typedef struct CornellTrailVertex {
    f32 x;
    f32 y;
    f32 z;
    f32 w;
    f32 extra[4];
} CornellTrailVertex;

/* Cloak state-machine sub-step indices */
typedef enum CornellCloakSubState {
    CORNELL_CLOAK_SUBSTATE_SPRITE = 0,
    CORNELL_CLOAK_SUBSTATE_INIT = 1,
    CORNELL_CLOAK_SUBSTATE_TRANSFORM = 2,
    CORNELL_CLOAK_SUBSTATE_ATTACH = 3,
    CORNELL_CLOAK_SUBSTATE_DESTROY = 4
} CornellCloakSubState;

/* Vertex bias table entry for CharCornellA_Leaf_0078 */
typedef struct CornellVtxBias {
    s32 op;
    s32 axis;
    u16 vtx_idx;
    f32 value;
} CornellVtxBias;

#endif /* CHAR_CORNELL_A_GAMMA_H */
