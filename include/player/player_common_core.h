#ifndef PLAYER_COMMON_CORE_H
#define PLAYER_COMMON_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Callback signatures for player core state tables */
typedef void (*PlayerStateFunc)(void *node);
typedef void *(*PlayerNodeFunc)(void *node);
typedef void (*PlayerVoidFunc)(void);

/* Effect state values proven by PlayerCore_Math_0003 / Step_0007 */
enum PlayerEffectState {
    PLAYER_EFFECT_IDLE = 0,
    PLAYER_EFFECT_ACTIVE = 1
};

/* Unproven numeric IDs read from gWorkMem_0445 for stage/overlay dispatch */
enum PlayerDispatchId {
    PLAYER_DISPATCH_ID_07 = 7,
    PLAYER_DISPATCH_ID_08 = 8,
    PLAYER_DISPATCH_ID_16 = 16,
    PLAYER_DISPATCH_ID_17 = 17,
    PLAYER_DISPATCH_ID_20 = 20,
    PLAYER_DISPATCH_ID_23 = 23,
    PLAYER_DISPATCH_ID_25 = 25,
    PLAYER_DISPATCH_ID_30 = 30,
    PLAYER_DISPATCH_ID_31 = 31,
    PLAYER_DISPATCH_ID_32 = 32,
    PLAYER_DISPATCH_ID_33 = 33,
    PLAYER_DISPATCH_ID_34 = 34,
    PLAYER_DISPATCH_ID_40 = 40,
    PLAYER_DISPATCH_ID_41 = 41,
    PLAYER_DISPATCH_ID_42 = 42
};

/* Packed 4-byte cutscene parameter pair */
typedef struct PlayerCutsceneParams {
    u8 param_a;
    u8 param_b;
    u16 pad_02;
} PlayerCutsceneParams;

/* Header of target object referenced by player effect work */
typedef struct PlayerTargetHeader {
    u8 pad_00[6];
    u16 kind_id;
} PlayerTargetHeader;

/* Pair of candidate target indices for matching */
typedef struct PlayerPairEntry {
    u16 first;
    u16 second;
} PlayerPairEntry;

/* Packed pair of +/-1 direction sign multipliers */
typedef struct PlayerSignPair {
    s16 sign[2];
} PlayerSignPair;

/* Sprite velocity block returned by sprite helper */
typedef struct PlayerSpriteVel {
    u8 pad_00[8];
    Vec3f vel;
} PlayerSpriteVel;

/* Sprite entity state block */
typedef struct PlayerSpriteEntity {
    u8 pad_00[0x1C];
    union {
        u32 rgba;
        struct {
            u8 r;
            u8 g;
            u8 b;
            u8 a;
        } ch;
    } color;
    u8 pad_20[0x30];
    Vec3f pos;
} PlayerSpriteEntity;

/* Particle/VFX box descriptor */
typedef struct PlayerVfxNode {
    u16 flags_00;
    u16 kind;
    u16 pad_04;
    s16 scale_param;
    u16 pad_08;
    u16 render_flags;
    u8 pad_0C[0x42];
    s16 yaw_offset;
    s16 pitch_offset;
    s16 roll_offset;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 min_dist;
    f32 max_dist;
} PlayerVfxNode;

/* Player figure node layout used by player core effects */
typedef struct PlayerFigureNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    union {
        s32 word;
        struct {
            u8 b0;
            u8 b1;
            u8 b2;
            u8 alpha;
        } bytes;
    } attr_18;
    u8 pad_1C[0x0C];
    u16 anim_28;
    u16 anim_2A;
    u8 pad_2C[0x0C];
    u32 seg_38;
    u32 seg_3C;
    void *ext_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    s16 pad_5C;
    s16 angle_5E;
} PlayerFigureNode;

/* Effect context attached to player object */
typedef struct PlayerEffectContext {
    u32 pad_00;
    Vec3f pos;
    u32 pad_10;
    u16 angle_a;
    u16 angle_b;
    u16 pair_index;
} PlayerEffectContext;

/* Per-object effect work state */
typedef struct PlayerEffectWork {
    u8 pad_00[6];
    u16 kind_06;
    PlayerTargetHeader *target;
    u8 active;
    u8 pad_0D[3];
    u32 timer;
    u32 pad_14;
    s32 sound_handle;
    PlayerVfxNode *vfx;
    u8 matched_pair;
    u8 pad_21[3];
    void *particle_handle;
} PlayerEffectWork;

/* Player core object node */
typedef struct PlayerObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*callback)(void *node);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    PlayerFigureNode *fig;
    s16 state_index;
    s16 timer;
    void *figure_alt;
    u32 pad_30;
    void *work;
    void *sprite;
    void (*saved_callback)(void *node);
    u8 trigger_flag;
    u8 pad_41[0x2F];
    PlayerEffectContext *ctx;
} PlayerObj;

#endif /* PLAYER_COMMON_CORE_H */
