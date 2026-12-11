#ifndef STAGE_SAW_BOSS_GAMMA_H
#define STAGE_SAW_BOSS_GAMMA_H

#include "types/cvl_math.h"

/* Camera eye/look-at vectors owned by the camera actor. */
typedef struct SawBossCameraState {
    u8 pad_00[0x18];
    Vec3f eye_pos;
    Vec3f look_pos;
} SawBossCameraState;

/* Wrapper passed to the saw-boss camera update callback. */
typedef struct SawBossCameraArg {
    u8 pad_00[0x34];
    SawBossCameraState *state;
} SawBossCameraArg;

/* Scene-graph figure node used by boss, player, and secondary entities. */
typedef struct SawBossFigureNode {
    u8 pad_00[0x10];
    struct SawBossFigureNode *next_sibling;
    struct SawBossFigureNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[0x46];
    Vec3f world_pos;
} SawBossFigureNode;

/* Saw-boss actor header accessed by the stage camera controller. */
typedef struct SawBossObject {
    s16 kind_id;
    u8 pad_02[0x07];
    u8 phase;
    u8 pad_0A[0x1A];
    SawBossFigureNode *figure;
    u8 pad_28[0x0C];
    u32 *flags_ptr;
} SawBossObject;

/* Player target height offset struct referenced from gGameState. */
typedef struct SawBossTargetOffsetInfo {
    u8 pad_000[0x274];
    f32 height_offset;
} SawBossTargetOffsetInfo;

/* Controller input block mapped over gWorkMem_0110. */
typedef struct SawBossInputState {
    u8 pad_00[0x04];
    u16 active;
    u16 buttons;
} SawBossInputState;

/* Overlay-local camera state block for the saw-boss arena. */
typedef struct SawBossCamContext {
    SawBossObject *boss_obj;
    s16 boss_kind;
    s16 timer;
    Vec3f offset;
    Vec3f arena_center;
    f32 min_cam_y;
    f32 fall_y_threshold;
    s32 mode;
    Vec3f mode2_anchor;
    Vec3f default_up_offset;
} SawBossCamContext;

#endif /* STAGE_SAW_BOSS_GAMMA_H */
