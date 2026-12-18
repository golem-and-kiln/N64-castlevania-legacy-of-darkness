#ifndef CHAR_CORNELL_A_ALPHA_H
#define CHAR_CORNELL_A_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Dual-slot controller input state */
typedef struct CornellPadState {
    u16 pad_00;
    u16 pad_02;
    u16 active_a;
    u16 held_a;
    u16 pressed_a;
    u16 pad_0A;
    u16 pad_0C;
    u16 pad_0E;
    u16 pad_10;
    u16 active_b;
    u16 pressed_b;
} CornellPadState;

/* Button state flags sub-record at offset 0x08 of CornellInputFilter */
typedef struct CornellButtonSlot {
    u8 pad_00[12];
    u16 flags;
    u16 mask;
} CornellButtonSlot;

typedef struct CornellInputFilter {
    u32 attr_flags;
    u8 pad_04[4];
    CornellButtonSlot state;
} CornellInputFilter;

typedef struct CornellInputNode {
    u8 pad_00[9];
    u8 mode;
    u8 pad_0A;
    u8 submode;
    u8 pad_0C[40];
    CornellInputFilter *filter;
} CornellInputNode;

/* Extended scene graph figure node (0x00..0xB4) */
typedef struct CornellFigNode {
    u16 flags;
    u16 flags_hi;
    u32 attr_flags;
    struct CornellFigNode *parent;
    void *owner_link;
    struct CornellFigNode *next_sibling;
    struct CornellFigNode *first_child;
    s32 color_or_id;
    u32 rgba;
    u8 pad_20[16];
    struct CornellFigNode *attach_link;
    u32 dlist_seg_addr;
    u32 pad_38;
    u32 dlist_ptr;
    u8 pad_40[16];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[4];
    Vec3f scale;
    u8 pad_74[4];
    f32 mtx[12];
    Vec3f world_pos;
} CornellFigNode;

/* Attack / collision box attachment at offset 0x1C of CornellActorNode */
typedef struct CornellHitBox {
    u8 pad_00[96];
    u8 hit_mode_60;
    u8 pad_61[2];
    u8 hit_cooldown_63;
    u8 active_a;
    u8 active_b;
    u8 hit_val_a;
    u8 hit_val_b;
    u16 flags;
} CornellHitBox;

/* Actor node for Cornell special attack state machine */
typedef struct CornellActorNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CornellActorNode *parent;
    struct CornellActorNode *first_child;
    struct CornellActorNode *next_sibling;
    CornellHitBox *hit_box;
    s32 work_param;
    CornellFigNode *figure;
} CornellActorNode;

/* Animation slot inside CornellAnimState */
typedef struct CornellAnimSlot {
    u8 pad_00[16];
    u32 frame;
    const void *table;
    u8 pad_18[4];
} CornellAnimSlot;

typedef struct CornellAnimState {
    u8 active_slot;
    u8 pad_01[3];
    CornellAnimSlot slots[2];
} CornellAnimState;

/* Player work block pointed to by gWorkMem_0462 and gGameState.state_field_2968 */
typedef struct CornellPlayerWork {
    u8 pad_00[12];
    u16 flags_0C;
    u16 flags_0E;
    u8 pad_10[282];
    s16 form;
    u8 pad_12C[8];
    u32 attr_flags;
    u8 pad_138[28];
    u8 transform_buf[36];
    u8 pad_178[252];
    f32 height_offset;
    u8 pad_278[80];
    s32 status_flags;
    CornellAnimState anim_state;
} CornellPlayerWork;

/* Player entity root pointed to by gWorkMem_0460 */
typedef struct CornellPlayerObject {
    u8 pad_00[16];
    struct CornellPlayerObject *next_sibling;
    struct CornellPlayerObject *first_child;
    u8 pad_18[56];
    Vec3f pos;
    u16 pad_5C;
    s16 yaw;
    u8 pad_60[72];
    Vec3f world_pos;
} CornellPlayerObject;

/* Beam VFX descriptor returned by GfxVfx_Step_0012 */
typedef struct CornellBeamVfx {
    u16 flags;
    s16 kind;
    u16 pad_04;
    s16 scale_param;
    u16 pad_08;
    u16 mode_flags;
    u8 pad_0C[84];
    f32 width;
    u8 pad_64[12];
    Vec3f tip_pos;
    Vec3f mid_pos;
    Vec3f delta_pos;
    f32 max_len;
} CornellBeamVfx;

/* Trail object created by ObjectNode_CreateChild */
typedef struct CornellTrailObj {
    u16 flags;
    u8 pad_02[50];
    Vec3f pos;
    f32 param_40;
    f32 param_44;
    u32 color;
    u8 pad_4C[16];
    void *owner;
} CornellTrailObj;

/* Raycast result struct passed to GfxRender_Math_0095 */
typedef struct CornellRayHit {
    u32 flags;
    u32 pad_04;
    u32 pad_08;
    f32 hit_dist;
} CornellRayHit;

/* Input polling modes in CharCornellA_Step_0021 */
typedef enum CornellInputMode {
    CORNELL_INPUT_MODE_1 = 1,
    CORNELL_INPUT_MODE_4 = 4,
    CORNELL_INPUT_MODE_7 = 7,
    CORNELL_INPUT_MODE_9 = 9,
    CORNELL_INPUT_MODE_10 = 10
} CornellInputMode;

/* Sub-step dispatcher indices in CharCornellA_Leaf_0022 */
typedef enum CornellSubStepId {
    CORNELL_SUBSTEP_0 = 0,
    CORNELL_SUBSTEP_1 = 1,
    CORNELL_SUBSTEP_2 = 2
} CornellSubStepId;

/* Alpha beam state machine indices in CharCornellA_Step_0023 */
typedef enum CornellAlphaStateId {
    CORNELL_ALPHA_STATE_INIT = 0,
    CORNELL_ALPHA_STATE_SETUP = 1,
    CORNELL_ALPHA_STATE_RAMP_UP = 2,
    CORNELL_ALPHA_STATE_HOLD = 3,
    CORNELL_ALPHA_STATE_RAMP_DOWN = 4
} CornellAlphaStateId;

/* Beta sub-state indices in CharCornellA_Leaf_0034 */
typedef enum CornellBetaStateId {
    CORNELL_BETA_STATE_0 = 0,
    CORNELL_BETA_STATE_1 = 1,
    CORNELL_BETA_STATE_2 = 2,
    CORNELL_BETA_STATE_3 = 3,
    CORNELL_BETA_STATE_4 = 4
} CornellBetaStateId;

/* Form / upgrade tier values stored in CornellPlayerWork.form */
typedef enum CornellFormTier {
    CORNELL_FORM_0 = 0,
    CORNELL_FORM_1 = 1,
    CORNELL_FORM_2 = 2
} CornellFormTier;

/* Local state for beta sub-state dispatch in CharCornellA_Leaf_0034 */
typedef struct CornellBetaState {
    s16 timer;
    s16 pad_02;
    CornellBeamVfx *beam_vfx;
    s32 trigger_state;
} CornellBetaState;

#endif /* CHAR_CORNELL_A_ALPHA_H */
