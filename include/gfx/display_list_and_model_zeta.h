#ifndef GFX_DISPLAY_LIST_AND_MODEL_ZETA_H
#define GFX_DISPLAY_LIST_AND_MODEL_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Function pointer types for state machine dispatch and external helper signatures */
typedef void (*CvlZetaStatePushFn)(void *, void *, s16);
typedef void (*CvlZetaStateHandler1Fn)(void *);
typedef void (*CvlZetaStateHandler2Fn)(void *, void *);
typedef s32 (*CvlZetaPredicateFn)(void *);
typedef s16 (*CvlZetaAtan2sFn)(f32, f32);
typedef f32 (*CvlZetaSqrtfFn)(f32);
typedef void (*CvlZetaAnimStepFn)(void *, void *, void *, s32, f32);

/* Return descriptor from GfxModel_Leaf_0025 containing hit-scale threshold */
typedef struct CvlZetaScaleInfo {
    u8 header[0x24];
    f32 scale_threshold;
} CvlZetaScaleInfo;

typedef CvlZetaScaleInfo *(*CvlZetaGetScaleFn)(void *, s32);

/* Scene figure / transform node with extended world and local position fields */
typedef struct CvlZetaFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlZetaFigure *parent;
    void *owner_link;
    struct CvlZetaFigure *next_sibling;
    struct CvlZetaFigure *first_child;
    u8 transform_data[0x38];
    Vec3f base_pos;
    s16 rot_x;
    s16 rot_y;
    u8 extra_data[0x28];
    Vec3f local_pos;
    u8 pad_94[0x14];
    Vec3f world_pos;
} CvlZetaFigure;

/* Hitbox pair descriptor attached to model reaction metadata */
typedef struct CvlZetaHitbox {
    u16 flags;
    u8 pad_02[0x3E];
    Vec3f pos_1a;
    Vec3f pos_1b;
    u8 pad_58[0x18];
    Vec3f pos_3a;
    Vec3f pos_3b;
} CvlZetaHitbox;

/* Hit / collision reaction descriptor */
typedef struct CvlZetaModelDesc {
    u8 pad_00[0x20];
    CvlZetaHitbox *hitbox;
    Vec3f hit_pos;
    u8 pad_30[0x10];
    f32 hit_force;
    u8 pad_44[0x04];
    u16 flags_48;
    s16 param_4A;
    u32 flags_4C;
} CvlZetaModelDesc;

/* Nested combat/model runtime sub-state (starts at offset 0x08 of CvlZetaModelWork) */
typedef struct CvlZetaSubState {
    u32 flags_00;
    u32 flags_04;
    u16 flags_08;
    u16 flags_0A;
    s16 state_0C;
    u8 pad_0E[0x1E];
    f32 val_2C;
    f32 val_30;
    f32 val_34;
    u8 pad_38[0x18];
    u8 anim_block[0x90];
    s16 slot_index;
    u8 pad_E2[0x02];
    s16 timer_E4;
    u8 pad_E6[0x12];
    s16 mode_F8;
    u8 pad_FA[0x06];
    Vec3f hit_center;
    s16 hit_kind;
    s16 yaw_to_target;
    s32 damage_param;
    CvlZetaFigure *target_fig;
    f32 hit_ratio;
    Vec3f dir_vec;
} CvlZetaSubState;

/* Model reaction and animation work block (pointed to by CvlZetaObject.model_work) */
typedef struct CvlZetaModelWork {
    u32 flags_00;
    CvlZetaModelDesc *desc;
    CvlZetaSubState sub;
} CvlZetaModelWork;

/* Compact 2-byte state slot stored in object's 3-slot state stack */
typedef struct CvlZetaStateSlot {
    u8 sub_state;
    u8 handler_id;
} CvlZetaStateSlot;

/* Module/actor object header used by display-list and model state handlers */
typedef struct CvlZetaObject {
    s16 kind_id;
    u16 flags;
    u32 attributes;
    CvlZetaStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlZetaObject *parent;
    struct CvlZetaObject *first_child;
    struct CvlZetaObject *next_sibling;
    void *prev_sibling;
    CvlZetaFigure *figure_node;
    s16 state_index;
    s16 timer;
    void *figure_res;
    s32 extra_word;
    CvlZetaModelWork *model_work;
} CvlZetaObject;

/* Camera / analog input state block */
typedef struct CvlZetaControlState {
    u8 pad_00[0x22];
    s16 target_yaw;
    u8 pad_24[0x10];
    f32 input_strength;
    u8 pad_38[0x10];
    f32 stick_x;
    f32 stick_y;
} CvlZetaControlState;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_ZETA_H */
