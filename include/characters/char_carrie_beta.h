#ifndef CHAR_CARRIE_BETA_H
#define CHAR_CARRIE_BETA_H

#include "common.h"
#include "types/cvl_math.h"

#define CARRIE_RGBA8(r, g, b, a) \
    ((s32)(((u32)(r) << 24) | ((u32)(g) << 16) | ((u32)(b) << 8) | (u32)(a)))

typedef enum CharCarrieChargePhase {
    CARRIE_CHARGE_INIT = 0,
    CARRIE_CHARGE_START = 1,
    CARRIE_CHARGE_RAMP = 2,
    CARRIE_CHARGE_HOLD = 3,
    CARRIE_CHARGE_DECAY = 4
} CharCarrieChargePhase;

typedef enum CharCarrieReleasePhase {
    CARRIE_RELEASE_INIT = 0,
    CARRIE_RELEASE_START = 1,
    CARRIE_RELEASE_RAMP = 2,
    CARRIE_RELEASE_HOLD = 3,
    CARRIE_RELEASE_DECAY = 4
} CharCarrieReleasePhase;

typedef enum CharCarrieMissilePhase {
    CARRIE_MISSILE_INIT = 0,
    CARRIE_MISSILE_UPDATE = 1,
    CARRIE_MISSILE_CLEANUP = 2
} CharCarrieMissilePhase;

typedef struct CharCarrieStateSlot {
    u8 step;
    u8 phase;
} CharCarrieStateSlot;

typedef struct CharCarrieSiblingCtrl {
    u8 pad_00[0x60];
    u8 blend_mode;
    u8 pad_61[2];
    u8 alpha_channel;
    u8 fade_a_mode;
    u8 fade_b_mode;
    u8 fade_a_rate;
    u8 fade_b_rate;
    u16 state_flags;
} CharCarrieSiblingCtrl;

typedef struct CharCarrieVfx {
    s16 flags_00;
    s16 active_flag;
    u8 pad_04[2];
    s16 duration;
    u8 pad_08[2];
    u16 render_flags;
    u8 pad_0C[0x4C];
    f32 offset_y;
    u8 pad_5C[4];
    f32 scale;
} CharCarrieVfx;

typedef struct CharCarrieFigure {
    s16 kind_flags;
    u16 flags;
    u8 pad_04[8];
    struct CharCarrieFigure *owner_node;
    struct CharCarrieFigure *alt_node;
    struct CharCarrieFigure *child_node;
    s32 node_id;
    u8 pad_1C[0x20];
    u32 dlist_addr;
    s32 priority;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 rot_x;
    s16 yaw;
    u8 pad_60[8];
    Vec3f scale;
    u8 pad_74[4];
    Vec3f attach_pos;
} CharCarrieFigure;

typedef struct CharCarrieTargetBlock {
    u32 flags;
    u8 data[0x20];
} CharCarrieTargetBlock;

typedef struct CharCarriePlayerSpeed {
    u8 pad_00[8];
    f32 proj_speed;
} CharCarriePlayerSpeed;

typedef struct CharCarriePlayer {
    u8 pad_00[0x0C];
    u16 input_flags;
    u16 action_flags;
    u8 pad_10[4];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 pad_20[0x0C];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
    f32 vel_pad;
    f32 gravity;
    u8 pad_40[0xF4];
    u32 status_a;
    u8 pad_138[0x18];
    CharCarriePlayerSpeed *speed_info;
    CharCarrieTargetBlock target_a;
    u8 pad_178[0x0C];
    u32 status_b;
    u8 pad_188[0x1C];
    CharCarrieTargetBlock target_b;
    u8 pad_1C8[0xAC];
    f32 aim_height;
    u8 pad_278[0x50];
    u32 lock_flags;
} CharCarriePlayer;

typedef struct CharCarrieInputState {
    u8 pad_00[4];
    u16 active;
    u8 pad_06[2];
    u16 pressed_buttons;
} CharCarrieInputState;

typedef struct CharCarrieMissileState {
    u8 pad_00[6];
    s16 kind;
    s16 slot_index;
    u8 pad_0A[2];
    CharCarrieTargetBlock target;
    u8 pad_30[8];
    s16 lifetime_a;
    s16 lifetime_b;
    Vec3f pos;
    Vec3f prev_pos;
    Vec3f vel;
    u8 pad_60[4];
    f32 gravity;
    u8 pad_68[0x0C];
    Vec3f trail_pos[3];
} CharCarrieMissileState;

typedef struct CharCarrieMissileWork {
    s32 header_00;
    CharCarrieVfx *vfx;
    CharCarrieMissileState state;
} CharCarrieMissileWork;

typedef struct CharCarrieObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    CharCarrieStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    CharCarrieSiblingCtrl *sibling_ctrl;
    void *prev_sibling;
    CharCarrieFigure *figure;
    u8 pad_28[0x0C];
    CharCarrieMissileWork *work;
} CharCarrieObject;

#endif /* CHAR_CARRIE_BETA_H */
