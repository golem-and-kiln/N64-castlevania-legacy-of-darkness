#ifndef GFX_EFFECTS_AND_PARTICLES_LAMBDA_H
#define GFX_EFFECTS_AND_PARTICLES_LAMBDA_H

#include "common.h"
#include "types/cvl_math.h"

/* Aim angle state slot indices */
#define GFX_AIM_PRI_YAW_OFF     0
#define GFX_AIM_PRI_PITCH_OFF   1
#define GFX_AIM_SEC_YAW_OFF     2
#define GFX_AIM_SEC_PITCH_OFF   3
#define GFX_AIM_PRI_YAW_BIAS    4
#define GFX_AIM_PRI_PITCH_BIAS  5
#define GFX_AIM_SEC_YAW_BIAS    6
#define GFX_AIM_SEC_PITCH_BIAS  7
#define GFX_AIM_RESERVED_BIAS   8
#define GFX_AIM_AUX_PITCH_COMP  9

typedef void (*GfxVfxStateHandler)(void *);

typedef struct GfxVfxJointNode {
    u16 kind_id;
    u16 flags;
    u32 attr_flags;
    struct GfxVfxJointNode *parent;
    void *owner_link;
    struct GfxVfxJointNode *next;
    u8 reserved_14[0x3C];
    f32 pos[3];
    s16 rot[3];
    s16 rot_pad;
    u8 reserved_64[0x44];
    Vec3f world_pos;
} GfxVfxJointNode;

typedef struct GfxVfxAimWork {
    Vec3f *target_pos;
    GfxVfxJointNode *base_joint;
    GfxVfxJointNode *primary_joint;
    GfxVfxJointNode *secondary_joint;
    GfxVfxJointNode *aux_joint_a;
    GfxVfxJointNode *aux_joint_b;
    u8 primary_yaw_axis;
    u8 primary_pitch_axis;
    u8 secondary_yaw_axis;
    u8 secondary_pitch_axis;
    u8 secondary_yaw_limit_deg;
    u8 primary_yaw_limit_deg;
    u8 secondary_pitch_limit_deg;
    u8 primary_pitch_limit_deg;
    s16 turn_rate;
    u16 reserved_22;
    u32 aim_flags;
    s32 last_joint_checksum;
    s16 angle_state[10];
} GfxVfxAimWork;

typedef struct GfxVfxAimObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    u8 reserved_24[0x10];
    GfxVfxAimWork aim;
} GfxVfxAimObject;

typedef union GfxVfxCmdArg {
    u32 word;
    void *addr;
} GfxVfxCmdArg;

typedef struct GfxVfxCmd {
    u32 w0;
    GfxVfxCmdArg w1;
} GfxVfxCmd;

typedef struct GfxVfxDlistTable {
    u32 header;
    GfxVfxCmd *ptrs[4];
} GfxVfxDlistTable;

typedef struct GfxVfxRibbonFigure {
    u16 flags_00;
    u16 flags_02;
    u8 reserved_04[0x30];
    u32 data_phys_addr;
    u8 reserved_38[0x50];
    GfxVfxDlistTable *dlist_table;
} GfxVfxRibbonFigure;

typedef struct GfxVfxRibbonWork {
    u8 reserved_00[0x1C];
    u32 vtx_alloc_size;
    u8 reserved_20[0x0C];
    u8 segment_count;
    u8 trail_length;
    u8 reserved_2E[3];
    s8 state_flag_31;
    u8 reserved_32;
    s8 state_flag_33;
    u16 render_flags;
} GfxVfxRibbonWork;

typedef struct GfxVfxRibbonObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    GfxVfxRibbonFigure *figure;
    u8 reserved_28[0x0C];
    GfxVfxRibbonWork work;
} GfxVfxRibbonObject;

#endif /* GFX_EFFECTS_AND_PARTICLES_LAMBDA_H */
