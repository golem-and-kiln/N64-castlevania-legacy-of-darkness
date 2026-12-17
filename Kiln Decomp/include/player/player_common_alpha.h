#ifndef PLAYER_COMMON_ALPHA_H
#define PLAYER_COMMON_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Hierarchical state stack slot used by player controller nodes. */
typedef struct PlayerStateEntry {
    u8 step;
    u8 index;
} PlayerStateEntry;

/* Camera and spatial anchor figure block (offsets 0x00..0x73). */
typedef struct PlayerCameraFig {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x4C];
    Vec3f primary_pos;
    u8 pad_5C[0x0C];
    Vec3f secondary_pos;
} PlayerCameraFig;

/* Allocated player camera/movement work block (size 0x588). */
typedef struct PlayerWork {
    s32 active_flag;
    s32 target_mode;
    s32 current_mode;
    void *root_fig;
    void *target_obj;
    void *aux_handle;
    Vec3f eye_pos;
    Vec3f look_pos;
    Vec3f min_bounds;
    Vec3f max_bounds;
    Vec3f velocity;
    f32 speed_scale;
    u8 pad_58[0x40];
    u8 flags;
    u8 pad_99[0x4E8];
    u8 snap_flag;
    u8 pad_582[6];
} PlayerWork;

/* Player object node with state stack and camera work pointer. */
typedef struct PlayerObjectNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    PlayerStateEntry state_stack[3];
    s16 state_depth;
    void (*callback)(void *node);
    u8 pad_14[0x10];
    void *base_fig;
    u8 pad_28[0x0C];
    PlayerWork *work;
} PlayerObjectNode;

/* Stage hook selector values observed in PlayerCore_Leaf_0041. */
typedef enum PlayerStageHookMode {
    PLAYER_HOOK_MODE_00 = 0,
    PLAYER_HOOK_MODE_03 = 3,
    PLAYER_HOOK_MODE_04 = 4,
    PLAYER_HOOK_MODE_05 = 5,
    PLAYER_HOOK_MODE_06 = 6
} PlayerStageHookMode;

/* Stage/camera dispatch indices handled in PlayerCore_Step_0045. */
typedef enum PlayerStageDispatchId {
    PLAYER_STAGE_ID_00 = 0,
    PLAYER_STAGE_ID_01 = 1,
    PLAYER_STAGE_ID_02 = 2,
    PLAYER_STAGE_ID_03 = 3,
    PLAYER_STAGE_ID_08 = 8,
    PLAYER_STAGE_ID_09 = 9,
    PLAYER_STAGE_ID_10 = 10,
    PLAYER_STAGE_ID_11 = 11,
    PLAYER_STAGE_ID_12 = 12,
    PLAYER_STAGE_ID_13 = 13,
    PLAYER_STAGE_ID_16 = 16,
    PLAYER_STAGE_ID_17 = 17,
    PLAYER_STAGE_ID_18 = 18,
    PLAYER_STAGE_ID_19 = 19,
    PLAYER_STAGE_ID_20 = 20,
    PLAYER_STAGE_ID_21 = 21,
    PLAYER_STAGE_ID_22 = 22,
    PLAYER_STAGE_ID_23 = 23,
    PLAYER_STAGE_ID_24 = 24,
    PLAYER_STAGE_ID_25 = 25,
    PLAYER_STAGE_ID_26 = 26,
    PLAYER_STAGE_ID_27 = 27,
    PLAYER_STAGE_ID_28 = 28,
    PLAYER_STAGE_ID_29 = 29,
    PLAYER_STAGE_ID_30 = 30,
    PLAYER_STAGE_ID_31 = 31,
    PLAYER_STAGE_ID_32 = 32,
    PLAYER_STAGE_ID_33 = 33,
    PLAYER_STAGE_ID_34 = 34,
    PLAYER_STAGE_ID_48 = 48,
    PLAYER_STAGE_ID_49 = 49,
    PLAYER_STAGE_ID_50 = 50,
    PLAYER_STAGE_ID_51 = 51
} PlayerStageDispatchId;

#endif /* PLAYER_COMMON_ALPHA_H */
