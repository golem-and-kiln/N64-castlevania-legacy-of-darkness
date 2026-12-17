#ifndef GFX_DISPLAY_LIST_AND_MODEL_DELTA_H
#define GFX_DISPLAY_LIST_AND_MODEL_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte slot inside an object's state stack */
typedef struct CvlDeltaStateSlot {
    u8 step;
    u8 handler;
} CvlDeltaStateSlot;

/* Skeleton/display hierarchy node linked at object offset 0x24 */
typedef struct CvlDeltaFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    struct CvlDeltaFigure *parent;
    void *owner_link;
    struct CvlDeltaFigure *next_sibling;
    struct CvlDeltaFigure *first_child;
    void *matrix_ptr;
    void *draw_list;
    u8 pad_20[8];
    s16 limb_flag_a;
    s16 limb_flag_b;
    u8 pad_2C[36];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
} CvlDeltaFigure;

/* Actor kinematics and animation sub-block starting at actor offset 0x08 */
typedef struct CvlDeltaActorBody {
    u8 pad_00[10];
    u16 status_flags;
    u8 pad_0C[12];
    f32 pos_y;
    u8 pad_1C[16];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    u8 pad_38[4];
    f32 gravity;
    u8 pad_40[16];
    u8 anim_state[0x8E];
    s16 yaw;
    s16 anim_id;
    s16 sub_state;
    u8 pad_E4[10];
    s16 timer_ee;
    u8 pad_F0[8];
    s16 action_state;
    s16 pad_FA;
    f32 ground_y;
    u8 pad_100[12];
    s16 sub_action;
    s16 target_yaw;
    u8 pad_110[8];
    f32 move_speed;
    f32 move_dir_x;
    f32 move_dir_y;
    f32 move_dir_z;
    u8 pad_128[0x14C];
    f32 body_height;
} CvlDeltaActorBody;

/* Actor control container linked at object offset 0x34 */
typedef struct CvlDeltaActor {
    u32 flags;
    u32 reserved_04;
    CvlDeltaActorBody body;
} CvlDeltaActor;

/* Scene object node used by model-delta state handlers */
typedef struct CvlDeltaObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CvlDeltaStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    struct CvlDeltaObject *parent;
    struct CvlDeltaObject *first_child;
    struct CvlDeltaObject *next_sibling;
    void *prev_sibling;
    CvlDeltaFigure *figure;
    u8 pad_28[12];
    CvlDeltaActor *actor;
} CvlDeltaObject;

/* Mirror of gGameState fields used by this shard (including f32 dt at 0x08) */
typedef struct CvlDeltaGameState {
    u8 pad_0000[8];
    f32 frame_dt;
    u8 pad_000C[0x2854];
    s16 state_2860;
    u8 pad_2862[0x14];
    s16 char_index_2876;
    u8 pad_2878[2];
    s16 state_287A;
    u8 pad_287C[0x48];
    s32 global_flags_28C4;
    s16 state_28C8;
    s16 state_28CA;
    u8 pad_28CC[0x38];
    s16 state_2904;
    u8 pad_2906[0x5A];
    s32 player_fig_addr;
    u8 pad_2964[0x264];
    s32 state_2BC8;
    s32 state_2BCC;
    s32 state_2BD0;
} CvlDeltaGameState;

typedef void (*GfxModelDeltaHandler)(void *);
typedef void (*GfxModelPushStateFn)(void *, void *, s16);
typedef void *(*GfxModelAnimStepFn)(void *, void *, const void *, s16, f32);
typedef void (*GfxModelTurnStepFn)(void *, void *, s32);
/* Honest neutral enum for gWorkMem_0435 limb-visibility switch modes (0..3) */
typedef enum GfxDeltaLimbMode {
    GFX_DELTA_LIMB_MODE_0 = 0,
    GFX_DELTA_LIMB_MODE_1 = 1,
    GFX_DELTA_LIMB_MODE_2 = 2,
    GFX_DELTA_LIMB_MODE_3 = 3
} GfxDeltaLimbMode;

typedef s16 (*GfxModelPitchFn)(f32, f32);
typedef f32 (*GfxModelSqrtFn)(f32);

#endif /* GFX_DISPLAY_LIST_AND_MODEL_DELTA_H */
