#ifndef CHAR_CORNELL_B_EPSILON_H
#define CHAR_CORNELL_B_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CornellFormMode {
    CORNELL_FORM_MODE_0 = 0,
    CORNELL_FORM_MODE_1 = 1,
    CORNELL_FORM_MODE_2 = 2
} CornellFormMode;

typedef enum CornellTrailState {
    CORNELL_TRAIL_STATE_INIT = 0,
    CORNELL_TRAIL_STATE_SETUP = 1,
    CORNELL_TRAIL_STATE_WAIT_SCALE = 2,
    CORNELL_TRAIL_STATE_ACTIVE = 3,
    CORNELL_TRAIL_STATE_CLEANUP = 4
} CornellTrailState;

typedef void (*CornellActorCallback)(void *);

typedef union CornellColorWord {
    s32 word;
    struct {
        u8 r;
        u8 g;
        u8 b;
        u8 a;
    } rgba;
} CornellColorWord;

typedef struct CornellFlagTarget {
    u16 flags;
    u16 type_id;
    s16 reserved;
    s16 value;
} CornellFlagTarget;

typedef struct CharCornellBCornellModelNode {
    u16 kind_flags;
    u16 render_flags;
    u32 attr_flags;
    struct CharCornellBCornellModelNode *parent;
    void *owner_link;
    struct CharCornellBCornellModelNode *next_sibling;
    struct CharCornellBCornellModelNode *first_child;
    s32 color_primary;
    CornellColorWord color_secondary;
    u8 pad_20[0x14];
    u32 palette_offset;
    u32 pad_38;
    u32 dl_offset;
    s32 render_mode;
    u8 pad_44[0x0C];
    Vec3f pos_50;
    s16 pad_5C;
    s16 rand_angle;
    s16 joint_angle;
    s16 pad_62;
    s32 pad_64;
    Vec3f scale;
    s32 pad_74;
    s32 track_78;
    s16 sway_dir;
    s16 sway_timer;
    s16 sway_period;
    s16 sway_speed;
    s16 sway_scale;
} CharCornellBCornellModelNode;

typedef struct CornellModelRootHolder {
    u8 pad_00[0x14];
    CharCornellBCornellModelNode *root;
} CornellModelRootHolder;

typedef struct CornellExtraData {
    u8 pad_00[0x10];
    void (*destroy)(void *);
    u8 pad_14[0x2C];
    f32 value_40;
    f32 value_44;
    s32 value_48;
} CornellExtraData;

typedef struct CornellStateData {
    u8 pad_00[0x14];
    f32 scale_14;
    s16 value_18;
    s16 pad_1A;
    s16 value_1C;
    s16 value_1E;
    s16 pad_20;
    s16 value_22;
    s16 value_24;
    s16 form_id;
    f32 value_28;
    s16 value_2C;
    s16 value_2E;
    Vec3f vec_30;
    s16 value_3C;
    s16 value_3E;
    s32 pad_40;
    u8 value_44;
    u8 pad_45[2];
    u8 value_47;
    f32 slots_48[5][3];
    s16 value_84;
    s16 value_86;
    s16 value_88;
    s16 value_8A;
    s16 value_8C;
    s16 pad_8E;
    u8 pad_90[0x14];
    s32 archive_handle;
} CornellStateData;

typedef struct CornellRibbonJointList {
    s32 header;
    void *handles[4];
} CornellRibbonJointList;

typedef struct CornellRibbonCfg {
    u32 mode_flags;
    Vec3f offset;
    Vec3f scale;
    s16 pad_1C;
    s16 frame_step;
    u32 tail_flag;
    const u16 *joint_indices;
} CornellRibbonCfg;

typedef struct CornellRibbonJointTableA {
    u32 entries[4];
    u16 joints[8];
} CornellRibbonJointTableA;

typedef struct CornellRibbonJointTableB {
    u32 entries[3];
    u16 joints[6];
} CornellRibbonJointTableB;

typedef struct CornellRibbonCtx {
    void *gfx_ptr;
    const void *table_a;
    const void *table_b;
    s32 pad_0C;
    CornellRibbonJointList *joint_list;
    u8 pad_14[0x0C];
    u8 draw_state[0x28];
    u16 flags_48;
} CornellRibbonCtx;

typedef struct CharCornellBCornellActorNodeV2 {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    CornellModelRootHolder *figure;
    void *pad_28;
    CornellExtraData *extra_data;
    u8 pad_30[0x1C];
    CornellFlagTarget *flag_target;
    CornellStateData *state;
    void *pad_54;
    void *pad_58;
    u32 active_flags;
    void *pad_60;
    CornellRibbonCtx *ribbon_ctx;
} CharCornellBCornellActorNodeV2;

#endif /* CHAR_CORNELL_B_EPSILON_H */
