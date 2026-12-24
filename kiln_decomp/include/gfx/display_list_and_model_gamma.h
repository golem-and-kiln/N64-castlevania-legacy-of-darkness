#ifndef GFX_DISPLAY_LIST_AND_MODEL_GAMMA_H
#define GFX_DISPLAY_LIST_AND_MODEL_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte state entry in a model control node's state stack */
typedef struct DisplayListAndCvlModelStateSlot {
    u8 timer;
    u8 state_id;
} DisplayListAndCvlModelStateSlot;

typedef void (*CvlModelStateFn)(void *);

/* Extended model joint/figure node layout with world and attachment positions */
typedef struct CvlModelJointNode {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlModelJointNode *parent;
    void *owner_link;
    struct CvlModelJointNode *next_sibling;
    struct CvlModelJointNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos_50;
    u8 pad_5C[0x4C];
    Vec3f pos_A8;
} CvlModelJointNode;

/* Actor/model state block referenced at offset 0x34 of a model control node */
typedef struct CvlModelActorData {
    u32 flags;
    u32 state_kind;
    u32 status_flags;
    u8 pad_0C[6];
    u16 step_flags;
    u8 pad_14[8];
    Vec3f pos;
    u8 pad_28[0x30];
    u8 anim_flags;
    u8 pad_59[0x87];
    s16 counter_E0;
    u8 pad_E2[6];
    s16 anim_id;
    s16 frame_tag;
    u8 pad_EC[0x14];
    s16 step_mode;
    u8 pad_102[6];
    Vec3f target_pos;
    u8 pad_114[0x168];
    f32 scale_val;
} CvlModelActorData;

/* Model control node passed to model state handlers */
typedef struct CvlModelCtrlNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    DisplayListAndCvlModelStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlModelCtrlNode *parent;
    struct CvlModelCtrlNode *first_child;
    struct CvlModelCtrlNode *next_sibling;
    void *prev_sibling;
    CvlModelJointNode *figure_node;
    s16 state_index;
    s16 timer;
    void *figure;
    u32 pad_30;
    CvlModelActorData *actor_data;
} CvlModelCtrlNode;

/* Input status record at gWorkMem_0110 */
typedef struct CvlModelInputState {
    u32 pad_00;
    u16 active;
    u16 buttons;
} CvlModelInputState;

/* Shard view of global game state fields */
typedef struct CvlModelGameState {
    u8 pad_00[8];
    f32 frame_scale;
    s32 anim_speed_bits;
    u8 pad_10[0x2866];
    s16 char_id;
    s16 pad_2878;
    s16 timer_287A;
    u8 pad_287C[0xE4];
    CvlModelJointNode *joint_2960;
    u8 pad_2964[0x180];
    s16 first_person_cam_active;
    u8 pad_2AE6[0x86];
    CvlModelCtrlNode *player_node;
} CvlModelGameState;

/* Neutral step-mode identifiers for actor step dispatch (1..11) */
typedef enum CvlModelStepMode {
    CVL_MODEL_STEP_01 = 1,
    CVL_MODEL_STEP_02 = 2,
    CVL_MODEL_STEP_03 = 3,
    CVL_MODEL_STEP_04 = 4,
    CVL_MODEL_STEP_05 = 5,
    CVL_MODEL_STEP_06 = 6,
    CVL_MODEL_STEP_07 = 7,
    CVL_MODEL_STEP_08 = 8,
    CVL_MODEL_STEP_09 = 9,
    CVL_MODEL_STEP_10 = 10,
    CVL_MODEL_STEP_11 = 11
} CvlModelStepMode;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_GAMMA_H */
