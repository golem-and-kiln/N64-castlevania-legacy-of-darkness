#ifndef CVL_CHAR_REINHARDT_ALPHA_H
#define CVL_CHAR_REINHARDT_ALPHA_H

#include "common.h"

/* Main action state indices (table at overlay start) */
typedef enum CvlReinhardtMainState {
    CHAR_REINHARDT_MAIN_0 = 0,
    CHAR_REINHARDT_MAIN_1 = 1,
    CHAR_REINHARDT_MAIN_2 = 2,
    CHAR_REINHARDT_MAIN_3 = 3,
    CHAR_REINHARDT_MAIN_4 = 4,
    CHAR_REINHARDT_MAIN_5 = 5,
    CHAR_REINHARDT_MAIN_6 = 6,
    CHAR_REINHARDT_MAIN_7 = 7,
    CHAR_REINHARDT_MAIN_8 = 8,
    CHAR_REINHARDT_MAIN_9 = 9,
    CHAR_REINHARDT_MAIN_10 = 10
} CvlReinhardtMainState;

/* Secondary dispatch indices used by CharReinhardt_Leaf_0022 */
typedef enum CvlReinhardtAltState {
    CHAR_REINHARDT_ALT_0 = 0,
    CHAR_REINHARDT_ALT_1 = 1,
    CHAR_REINHARDT_ALT_2 = 2,
    CHAR_REINHARDT_ALT_3 = 3
} CvlReinhardtAltState;

/* Alpha substate indices used by CharReinhardt_Step_0023 */
typedef enum CvlReinhardtAlphaSubState {
    CHAR_REINHARDT_ALPHA_SUB_0 = 0,
    CHAR_REINHARDT_ALPHA_SUB_1 = 1,
    CHAR_REINHARDT_ALPHA_SUB_2 = 2,
    CHAR_REINHARDT_ALPHA_SUB_3 = 3,
    CHAR_REINHARDT_ALPHA_SUB_4 = 4,
    CHAR_REINHARDT_ALPHA_SUB_5 = 5
} CvlReinhardtAlphaSubState;

/* Beta substate indices used by CharReinhardt_Leaf_0033 */
typedef enum CvlReinhardtBetaSubState {
    CHAR_REINHARDT_BETA_SUB_0 = 0,
    CHAR_REINHARDT_BETA_SUB_1 = 1,
    CHAR_REINHARDT_BETA_SUB_2 = 2,
    CHAR_REINHARDT_BETA_SUB_3 = 3,
    CHAR_REINHARDT_BETA_SUB_4 = 4
} CvlReinhardtBetaSubState;

/* Whip upgrade tier values synced from gGameState.state_field_2B62 */
typedef enum CvlReinhardtWhipLevel {
    CHAR_REINHARDT_WHIP_LEVEL_0 = 0,
    CHAR_REINHARDT_WHIP_LEVEL_1 = 1,
    CHAR_REINHARDT_WHIP_LEVEL_2 = 2
} CvlReinhardtWhipLevel;

/* Dual-controller input snapshot shared by player action handlers */
typedef struct CvlReinhardtInputState {
    u8 header_pad[4];
    u16 active;
    u16 held;
    u16 pressed;
    u8 mid_pad[8];
    u16 alt_active;
    u16 alt_pressed;
} CvlReinhardtInputState;

/* Double-buffered animation slot inside Reinhardt's control block */
typedef struct CvlReinhardtAnimSlot {
    u8 header_flags;
    u8 pad_01[7];
    u8 state_flags;
    u8 pad_09[11];
    u32 frame_data;
    u8 pad_18[4];
} CvlReinhardtAnimSlot;

/* Reinhardt control block pointed to by CvlReinhardtNode::control (0x34) */
typedef struct CvlReinhardtControl {
    u32 anim_flags;
    u32 pad_04;
    u32 sub_flags;
    u8 pad_0c[8];
    u16 ctrl_flags;
    u16 prev_ctrl_flags;
    u8 pad_18[0x40];
    CvlReinhardtAnimSlot anim_slots[2];
    u8 pad_90[0x5A];
    s16 action_id;
} CvlReinhardtControl;

/* Whip trail/ribbon state node linked from CvlReinhardtNode::trail (0x1C) */
typedef struct CvlReinhardtTrailNode {
    u8 header_pad[0x18];
    struct CvlReinhardtTrailNode *next;
    u8 body_pad[0x44];
    u8 mode;
    u8 pad_61[2];
    u8 timer;
    u8 step_a;
    u8 step_b;
    u8 limit_a;
    u8 limit_b;
    u16 flags;
    u16 pad_6a;
} CvlReinhardtTrailNode;

/* Whip VFX descriptor allocated via GfxVfx_Step_0012 */
typedef struct CvlReinhardtVfx {
    s16 flags;
    s16 state;
    s16 pad_04;
    s16 duration;
    u16 pad_08;
    u16 attr_flags;
    u8 pad_0c[0x10];
    u32 extra_word;
    u8 pad_20[0x34];
    f32 radius_inner;
    u8 pad_58[8];
    f32 radius_outer;
} CvlReinhardtVfx;

/* Hierarchical skeleton bone node referenced by gWorkMem_0460 / state_field_2960 */
typedef struct CvlReinhardtBone {
    u8 header_pad[0x10];
    struct CvlReinhardtBone *next_sibling;
    struct CvlReinhardtBone *first_child;
    u8 mid_pad[0x38];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 tail_pad[0x14];
    u8 attach_point[4];
} CvlReinhardtBone;

/* Reinhardt action object node passed to alpha/beta whip handlers */
typedef struct CvlReinhardtNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlReinhardtNode *parent;
    void *first_child;
    CvlReinhardtTrailNode *trail;
    void *prev_sibling;
    void *work_param;
    s16 state_index;
    s16 timer;
    void *figure;
    f32 pos_x;
    CvlReinhardtControl *control;
} CvlReinhardtNode;

/* Player actor state referenced by gWorkMem_0462 / state_field_2968 */
typedef struct CvlReinhardtPlayer {
    u8 pad_00[0x0C];
    u16 status_flags;
    u16 action_flags;
    u8 pad_10[0x11A];
    s16 whip_level;
    u8 pad_12c[8];
    u32 special_flags;
    u8 pad_138[0x1C];
    u8 transform_buf_a[0x24];
    u8 pad_178[0x0C];
    u32 alt_special_flags;
    u8 pad_188[0x1C];
    u8 transform_buf_b[0x24];
    u8 pad_1c8[0x100];
    u32 combat_flags;
    s32 whip_state;
    s32 whip_substate;
    CvlReinhardtNode *whip_node;
} CvlReinhardtPlayer;

#endif /* CVL_CHAR_REINHARDT_ALPHA_H */
