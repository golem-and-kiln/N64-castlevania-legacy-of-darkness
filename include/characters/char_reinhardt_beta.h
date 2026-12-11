#ifndef CHAR_REINHARDT_BETA_H
#define CHAR_REINHARDT_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Forward declarations for Reinhardt beta-whip state structs */
typedef struct ReinhardtAttackObj ReinhardtAttackObj;
typedef struct ReinhardtRibbonCtrl ReinhardtRibbonCtrl;
typedef struct ReinhardtRigNode ReinhardtRigNode;

/* Whip / trail ribbon controller linked from attack object */
struct ReinhardtRibbonCtrl {
    u8 pad_00[0x18];
    ReinhardtRibbonCtrl *linked;
    u8 pad_1C[0x47];
    u8 alpha_63;
    u8 mode_64;
    u8 mode_65;
    u8 param_66;
    u8 param_67;
    u16 flags_68;
};

/* Scene/rig node with local transform, hierarchy links, and world position */
struct ReinhardtRigNode {
    u8 pad_00[0x10];
    ReinhardtRigNode *next_sibling;
    ReinhardtRigNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x46];
    Vec3f world_pos;
};

/* Projectile/whip trajectory work block (starts at sub_data + 0x08) */
typedef struct ReinhardtProjWork {
    u8 pad_00[0x08];
    s16 charge_level;
    s16 pad_0A;
    u32 target_ref_word0;
    u8 target_ref_tail[0x20];
    u8 pad_30[0x08];
    s16 timer_38;
    s16 timer_3A;
    Vec3f pos;
    Vec3f pos_48;
    Vec3f vel;
    Vec3f accel;
    u8 pad_6C[0x08];
    Vec3f pos_74;
    Vec3f pos_80;
    Vec3f pos_8C;
} ReinhardtProjWork;

/* Sub-weapon controller block allocated for projectile attack */
typedef struct ReinhardtSubWeaponData {
    u8 pad_00[0x08];
    ReinhardtProjWork work;
} ReinhardtSubWeaponData;

/* Sub-weapon header overlay matching offsets 0x0C and 0x0E of sub_data */
typedef struct ReinhardtSubWeaponHeader {
    u8 pad_00[0x0C];
    s16 slot_0C;
    s16 state_0E;
} ReinhardtSubWeaponHeader;

/* Attack/whip state object passed to Reinhardt state handlers */
struct ReinhardtAttackObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    ReinhardtRibbonCtrl *ribbon;
    void *prev_sibling;
    ReinhardtRigNode *whip_rig;
    ReinhardtAttackObj *active_whip;
    u8 pad_2C[0x08];
    ReinhardtSubWeaponData *sub_data;
    u8 pad_38[0x18];
    s32 slot_index;
};

/* Whip slot entry inside player state */
typedef struct ReinhardtWhipSlot {
    ReinhardtAttackObj *obj;
    u32 reserved;
} ReinhardtWhipSlot;

/* Player state block referenced via gGameState.state_field_2968 */
typedef struct ReinhardtPlayerState {
    u8 pad_00[0x0E];
    u16 flags_0E;
    u8 pad_10[0x1C];
    f32 vel_2C;
    u8 pad_30[0x04];
    f32 vel_34;
    u8 pad_38[0x23C];
    f32 height_274;
    u8 pad_278[0x50];
    s32 flags_2C8;
    s32 active_slot;
    s32 pad_2D0;
    ReinhardtWhipSlot whip_slots[2];
} ReinhardtPlayerState;

/* Shared character work-memory state referenced via gWorkMem_0462 */
typedef struct ReinhardtWorkState {
    u8 pad_00[0x0C];
    u16 flags_0C;
    u16 flags_0E;
    u8 pad_10[0x124];
    u32 flags_134;
    u8 pad_138[0x1C];
    u8 buf_154[0x24];
    u8 pad_178[0x0C];
    u32 flags_184;
    u8 pad_188[0x1C];
    u8 buf_1A4[0x24];
} ReinhardtWorkState;

/* Controller/input buffer layout at gWorkMem_0110 */
typedef struct ReinhardtInputState {
    u32 header;
    u16 active;
    u16 pad_06;
    u16 buttons;
    u16 pad_0A;
} ReinhardtInputState;

/* 4-column MP cost table row at gStaticData_0163 */
typedef s16 ReinhardtMpCostRow[4];

/* Primary aim/blend state IDs dispatched by CharReinhardt_Math_0037/0038 */
typedef enum ReinhardtPrimaryAimState {
    REINHARDT_AIM_PRIMARY_BLEND = 2,
    REINHARDT_AIM_PRIMARY_HOLD = 3,
    REINHARDT_AIM_PRIMARY_RETURN = 4
} ReinhardtPrimaryAimState;

/* Secondary aim/sub-weapon state IDs dispatched by CharReinhardt_Leaf_0042..Math_0047 */
typedef enum ReinhardtSecondaryAimState {
    REINHARDT_AIM_SECONDARY_ENTER = 0,
    REINHARDT_AIM_SECONDARY_START = 1,
    REINHARDT_AIM_SECONDARY_BLEND = 2,
    REINHARDT_AIM_SECONDARY_HOLD = 3,
    REINHARDT_AIM_SECONDARY_RETURN = 4
} ReinhardtSecondaryAimState;

/* Attack-spawn state IDs dispatched by CharReinhardt_Leaf_0052 */
typedef enum ReinhardtAttackSpawnState {
    REINHARDT_ATTACK_LAUNCH = 0
} ReinhardtAttackSpawnState;

#endif /* CHAR_REINHARDT_BETA_H */
