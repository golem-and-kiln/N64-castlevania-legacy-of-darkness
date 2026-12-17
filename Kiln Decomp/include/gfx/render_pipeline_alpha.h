#ifndef GFX_RENDER_PIPELINE_ALPHA_H
#define GFX_RENDER_PIPELINE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*AlphaStateFn)(void *);

typedef enum AlphaContactCode {
    ALPHA_CONTACT_CODE_NEG2 = -2, /* sets high bit on phys flags_00 and runs CoreMath_Step_0087 */
    ALPHA_CONTACT_CODE_NONE = -1, /* computes vel_x/vel_z from yaw_DE and pushes substate 5 */
    ALPHA_CONTACT_CODE_255 = 255  /* clears high bit on phys flags_00 and adds 0x8000 to figure rot.y */
} AlphaContactCode;

typedef enum AlphaTargetMode {
    ALPHA_TARGET_MODE_1 = 1, /* pushes substate 1 when target object is present */
    ALPHA_TARGET_MODE_2 = 2  /* pushes substate 0xA when target object is present */
} AlphaTargetMode;

typedef struct AlphaStateSlot {
    u8 counter;
    u8 step;
} AlphaStateSlot;

typedef struct AlphaFigureRef {
    u8 pad_00[0x50];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
} AlphaFigureRef;

typedef struct AlphaPhysicsBlock {
    u32 flags_00;
    u32 flags_04;
    u16 flags_08;
    u16 pad_0A;
    u32 pad_0C;
    s32 next_cmd_10;
    Vec3f pos;
    u8 pad_20[0x0C];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    u8 pad_38[0x18];
    u8 model_sub[0x88];
    s16 counter_D8;
    s16 counter_DA;
    s16 yaw_DC;
    s16 yaw_DE;
    s16 pad_E0;
    s16 contact_E2;
    u8 pad_E4[0x0C];
    s16 status_F0;
    s16 pad_F2;
    u8 pad_F4[0x60];
    u32 flags_154;
    u8 pad_158[0x1C];
    s16 anim_select_174;
    s16 pad_176;
    u8 pad_178[0x11C];
    f32 param_294;
    f32 param_298;
    f32 param_29C;
} AlphaPhysicsBlock;

typedef struct AlphaActorData {
    u32 flags_00;
    u32 pad_04;
    AlphaPhysicsBlock phys;
} AlphaActorData;

typedef struct AlphaEnemyObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    AlphaStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    AlphaFigureRef *figure;
    u8 pad_28[0x0C];
    AlphaActorData *actor;
    u8 pad_38[0x08];
    f32 target_pos_40;
    u8 pad_44[0x20];
    f32 target_pos_64;
} AlphaEnemyObj;

typedef struct AlphaCameraWork {
    u32 pad_00;
    u16 state_04;
    u16 pad_06;
    u16 flags_08;
    u8 pad_0A[0x18];
    s16 yaw_22;
    u8 pad_24[0x10];
    f32 weight_34;
} AlphaCameraWork;

#endif /* GFX_RENDER_PIPELINE_ALPHA_H */
