#ifndef CHAR_CORNELL_B_BETA_H
#define CHAR_CORNELL_B_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Phase indices for Cornell B state dispatchers */
typedef enum CornellBPhaseA {
    CORNELL_B_PHASE_A_0 = 0,
    CORNELL_B_PHASE_A_1 = 1,
    CORNELL_B_PHASE_A_2 = 2,
    CORNELL_B_PHASE_A_3 = 3,
    CORNELL_B_PHASE_A_4 = 4
} CornellBPhaseA;

typedef enum CornellBPhaseB {
    CORNELL_B_PHASE_B_0 = 0,
    CORNELL_B_PHASE_B_1 = 1,
    CORNELL_B_PHASE_B_2 = 2,
    CORNELL_B_PHASE_B_3 = 3
} CornellBPhaseB;

typedef enum CornellBPhaseC {
    CORNELL_B_PHASE_C_0 = 0,
    CORNELL_B_PHASE_C_1 = 1,
    CORNELL_B_PHASE_C_2 = 2,
    CORNELL_B_PHASE_C_3 = 3,
    CORNELL_B_PHASE_C_4 = 4,
    CORNELL_B_PHASE_C_5 = 5,
    CORNELL_B_PHASE_C_6 = 6,
    CORNELL_B_PHASE_C_7 = 7,
    CORNELL_B_PHASE_C_8 = 8,
    CORNELL_B_PHASE_C_9 = 9
} CornellBPhaseC;

/* Scene/model node layout used by Cornell B effects and player model tree */
typedef struct CornellBModelNode {
    u16 flags_lo;
    u16 flags_hi;
    u8 pad_04[0x0C];
    struct CornellBModelNode *next_sibling;
    struct CornellBModelNode *first_child;
    u8 pad_18[0x04];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_20[0x14];
    u32 palette_offset;
    u32 pad_38;
    u32 display_list;
    s32 draw_layer;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    u8 pad_60[0x08];
    Vec3f scale;
    u32 pad_74;
    Vec3f mtx_axis_x;
    u32 pad_84;
    Vec3f mtx_axis_y;
    u32 pad_94;
    Vec3f mtx_axis_z;
    u32 pad_A4;
    Vec3f mtx_trans;
} CornellBModelNode;

/* Weapon slot state entry inside CornellBPlayerWork */
typedef struct CornellBWeaponSlot {
    s32 index;
    u32 flags;
} CornellBWeaponSlot;

/* Player work structure for Cornell B action/animation/effect state */
typedef struct CornellBPlayerWork {
    u32 flags_00;
    u8 pad_04[0x08];
    u16 action_flags;
    u16 status_flags;
    u8 pad_10[0x124];
    u32 effect_flags;
    u8 pad_138[0x1C];
    u8 anim_data[0x24];
    u8 pad_178[0x150];
    u32 flags_2C8;
    CornellBWeaponSlot weapon_slots[4];
} CornellBPlayerWork;

/* Sub-effect descriptor returned by GfxVfx_Step_0012 */
typedef struct CornellBSubEffect {
    u16 flags_00;
    u8 pad_02[0x04];
    s16 param_06;
    u8 pad_08[0x02];
    u16 mode_flags;
    u8 pad_0C[0x54];
    f32 scale_factor;
} CornellBSubEffect;

/* Initialization parameters attached to CornellBObj */
typedef struct CornellBInitParams {
    u8 pad_00[0x0C];
    f32 duration_a;
    f32 duration_b;
    f32 param_14;
    u8 pad_18[0x0C];
    s16 param_24;
    s16 param_26;
} CornellBInitParams;

/* Timing parameters block allocated via CoreObj_Step_0066 */
typedef struct CornellBDescData {
    u16 active_frames;
    u16 fade_frames;
    u8 pad_04[0x14];
    f32 param_18;
    s16 param_1C;
    s16 param_1E;
} CornellBDescData;

/* Work buffer allocated via CoreObj_Step_0066 for Cornell B effect */
typedef struct CornellBWorkData {
    u8 pad_00[0x04];
    CornellBModelNode *player_model;
    CornellBModelNode *hand_node;
    s32 state_val_0C;
    s32 state_val_10;
    f32 scale;
    u16 frame_step;
    u16 pad_1A;
    u16 total_frames;
    u16 pad_1E;
    s16 pad_20;
    s16 timer_22;
    s16 timer_24;
    s16 limit_26;
    f32 progress_28;
    u32 pad_2C;
    Vec3f vec_30;
    u8 pad_3C[0x08];
    u8 alpha;
    u8 pad_45[0x03];
    Vec3f vec_array[5];
    s16 trail_param_84;
    s16 trail_param_86;
    s16 trail_param_88;
    u8 pad_8A[0x1A];
    s32 sound_handle;
    Vec3f pos_A8;
    u8 pad_B4[0x0C];
} CornellBWorkData;

/* Child object node created for Cornell B effect */
typedef struct CornellBChildObj {
    u8 pad_00[0x08];
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    Vec3f pos;
    f32 param_40;
    f32 param_44;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_4C[0x10];
    void *owner;
} CornellBChildObj;

/* Cornell B effect/attack controller object */
typedef struct CornellBObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    struct CornellBObj *parent;
    struct CornellBObj *first_child;
    struct CornellBObj *next_sibling;
    void *prev_sibling;
    CornellBModelNode *model;
    s16 state_index;
    s16 timer;
    CornellBChildObj *child;
    f32 pos_x;
    s32 timer_34;
    f32 pos_z;
    Vec3s rot;
    s16 rot_pad;
    f32 scale_x;
    f32 scale_y;
    CornellBSubEffect *sub_vfx;
    CornellBWorkData *work_data;
    CornellBDescData *desc_data;
    u8 pad_58[0x04];
    u32 action_flags;
    u8 pad_60[0x10];
    CornellBInitParams *init_params;
} CornellBObj;

/* DMA buffer descriptor carrying target pointer at offset 0x54 */
typedef struct CornellBDmaTarget {
    u8 pad_00[0x54];
    void *buffer_ptr;
} CornellBDmaTarget;

/* Controller/input work block for attack buffering */
typedef struct CornellBInputWork {
    u8 pad_00[0x04];
    u16 active;
    u16 pad_06;
    u16 buttons;
} CornellBInputWork;

#endif /* CHAR_CORNELL_B_BETA_H */
