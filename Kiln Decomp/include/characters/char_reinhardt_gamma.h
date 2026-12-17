#ifndef CHAR_REINHARDT_GAMMA_H
#define CHAR_REINHARDT_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef s32 (*ReinhardtNodeIntCallback)(void *);

typedef enum ReinhardtPrimaryState {
    REINHARDT_PRIMARY_STATE_0 = 0,
    REINHARDT_PRIMARY_STATE_1 = 1,
    REINHARDT_PRIMARY_STATE_2 = 2,
    REINHARDT_PRIMARY_STATE_3 = 3
} ReinhardtPrimaryState;

typedef enum ReinhardtSecondaryState {
    REINHARDT_SEC_STATE_0 = 0,
    REINHARDT_SEC_STATE_1 = 1,
    REINHARDT_SEC_STATE_2 = 2,
    REINHARDT_SEC_STATE_3 = 3,
    REINHARDT_SEC_STATE_4 = 4
} ReinhardtSecondaryState;

typedef enum ReinhardtGlowPhase {
    REINHARDT_GLOW_PHASE_0 = 0,
    REINHARDT_GLOW_PHASE_1 = 1,
    REINHARDT_GLOW_PHASE_2 = 2,
    REINHARDT_GLOW_PHASE_3 = 3
} ReinhardtGlowPhase;

typedef enum ReinhardtVfxStateId {
    REINHARDT_VFX_STATE_0 = 0,
    REINHARDT_VFX_STATE_1 = 1,
    REINHARDT_VFX_STATE_2 = 2,
    REINHARDT_VFX_STATE_3 = 3,
    REINHARDT_VFX_STATE_4 = 4,
    REINHARDT_VFX_STATE_5 = 5
} ReinhardtVfxStateId;

typedef enum ReinhardtVfxMode {
    REINHARDT_VFX_MODE_1 = 1,
    REINHARDT_VFX_MODE_2 = 2,
    REINHARDT_VFX_MODE_3 = 3
} ReinhardtVfxMode;

typedef struct ReinhardtStateSlot {
    u8 step;
    u8 state;
} ReinhardtStateSlot;

typedef union ReinhardtColorWord {
    u32 full;
    struct {
        u8 c0;
        u8 c1;
        u8 c2;
        u8 c3;
    } bytes;
} ReinhardtColorWord;

typedef struct ReinhardtFigData {
    u16 flags_00;
    u16 flags_02;
    u8 pad_04[0x10];
    struct ReinhardtFigData *first_child;
    u32 color_primary;
    u32 color_secondary;
    ReinhardtColorWord color_20;
    ReinhardtColorWord color_24;
    u8 pad_28[0x0C];
    u32 seg_addr_34;
    u32 pad_38;
    u32 dlist_addr_3C;
    s32 model_id_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    s32 pad_64;
    Vec3f scale;
    u8 pad_74[0x04];
    u32 matrix_data;
} ReinhardtFigData;

typedef struct ReinhardtTreeNode {
    u8 pad_00[0x10];
    struct ReinhardtTreeNode *next_10;
    struct ReinhardtTreeNode *child_14;
} ReinhardtTreeNode;

typedef struct ReinhardtMotionData {
    u8 pad_00[0x08];
    s16 mode;
    s16 pad_0A;
    u32 target_node;
    u8 pad_10[0x28];
    s16 remaining_steps;
    s16 total_steps;
    Vec3f start_pos;
    Vec3f end_pos;
    Vec3f vel;
    Vec3f accel;
    u8 pad_6C[0x04];
    s16 step_counter;
    u8 pad_72[0x26];
    Vec3f hit_pos;
    u32 trail_info;
} ReinhardtMotionData;

typedef struct ReinhardtExtraMotion {
    u8 header_00[0x08];
    ReinhardtMotionData motion;
} ReinhardtExtraMotion;

typedef struct ReinhardtOvlObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    ReinhardtStateSlot slots[3];
    s16 state_depth;
    void (*callback)(void *);
    struct ReinhardtOvlObj *parent;
    struct ReinhardtOvlObj *first_child;
    struct ReinhardtOvlObj *next_sibling;
    void *prev_sibling;
    ReinhardtFigData *figure;
    void *state_handle;
    u8 pad_2C[0x08];
    void *extra_data;
} ReinhardtOvlObj;

typedef struct ReinhardtSpriteObj {
    u8 pad_00[0x0C];
    u16 timer;
    u16 elapsed;
    u8 pad_10[0x0C];
    ReinhardtFigData *target_fig;
    u8 pad_20[0x24];
    u32 clear_44;
    u8 pad_48[0x14];
    f32 scale_factor;
    u8 pad_60[0x14];
    u8 state;
    u8 pad_75[0x03];
} ReinhardtSpriteObj;

typedef struct ReinhardtSpriteAnimSlot {
    ReinhardtColorWord header_00;
    u8 pad_04[0x04];
    u8 flags_08;
    u8 pad_09[0x13];
} ReinhardtSpriteAnimSlot;

typedef struct ReinhardtSpriteEntity {
    u32 flags;
    ReinhardtSpriteAnimSlot slots[2];
    u8 pad_3C[0x08];
    ReinhardtFigData *fig_44;
    u8 pad_48[0x08];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x06];
    Vec3f scale;
} ReinhardtSpriteEntity;

typedef struct ReinhardtVfxSub {
    u16 flags_00;
    s16 kind_02;
    u16 pad_04;
    s16 damage;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[0x46];
    s16 angle_z;
    f32 offset_x;
    u8 pad_58[0x08];
    f32 half_width;
    f32 half_length;
} ReinhardtVfxSub;

typedef struct ReinhardtVfxChild {
    u16 flags_00;
    u16 pad_02;
    u8 pad_04[0x04];
    ReinhardtStateSlot slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x20];
    Vec3f pos;
    f32 param_40;
    f32 param_44;
    u32 color_48;
    u8 pad_4C[0x10];
    void *owner_5C;
} ReinhardtVfxChild;

typedef struct ReinhardtVfxState {
    u32 flags;
    ReinhardtVfxSub *sub;
    ReinhardtVfxChild *child_obj;
    u8 mode;
    u8 pad_0D[0x03];
    s16 damage;
    s16 rot_x;
    f32 timer_14;
    u32 pad_18;
    f32 duration;
    u8 pad_20[0x08];
    s16 step_counter_28;
    s16 pad_2A;
    f32 step_x;
    f32 step_y;
    f32 step_z;
    u8 pad_38[0x0C];
} ReinhardtVfxState;

typedef struct ReinhardtEffectEntry {
    u32 model_id;
    u32 dlist_addr;
    s16 pad_08;
    Vec3s offset;
} ReinhardtEffectEntry;

typedef struct ReinhardtPlayerSub {
    u16 flags_00;
    u8 pad_02[0x12];
    ReinhardtTreeNode *branch_14;
    u8 pad_18[0x38];
    Vec3f pos_50;
} ReinhardtPlayerSub;

typedef struct ReinhardtPlayerFlags {
    u32 flags_00;
    u8 pad_04[0x0A];
    u16 flags_0E;
} ReinhardtPlayerFlags;

typedef struct ReinhardtGameStateView {
    u8 pad_0000[0x0008];
    f32 frame_scale;
    u8 pad_000C[0x0014];
    s32 frame_counter;
    u8 pad_0024[0x054C];
    s32 slot_table_0570[64];
    u8 pad_0670[0x2206];
    s16 action_state_2876;
    u8 pad_2878[0x00E4];
    void *player_ctx_295C;
    ReinhardtPlayerSub *player_sub_2960;
    s32 pad_2964;
    ReinhardtPlayerFlags *player_flags_2968;
    u8 pad_296C[0x0174];
    s32 active_flag_2AE0;
} ReinhardtGameStateView;

typedef struct ReinhardtWorkMem459 {
    u8 pad_00[0x54];
    void *dma_src_54;
} ReinhardtWorkMem459;

#endif /* CHAR_REINHARDT_GAMMA_H */
