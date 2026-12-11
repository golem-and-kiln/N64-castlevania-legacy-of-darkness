#ifndef PLAYER_COMMON_EPSILON_H
#define PLAYER_COMMON_EPSILON_H

#include "types/cvl_math.h"

/* Yaw offset modes for horizontal unit-vector calculation. */
typedef enum PlayerEpsilonYawMode {
    PLAYER_YAW_OFFSET_NONE = 0,
    PLAYER_YAW_OFFSET_180 = 1,
    PLAYER_YAW_OFFSET_POS_90 = 2,
    PLAYER_YAW_OFFSET_NEG_90 = 3
} PlayerEpsilonYawMode;

/* Player state sub-record holding a signed halfword attribute. */
typedef struct PlayerEpsilonSubInfo {
    u32 words_00[7];
    s16 value_1c;
    s16 pad_1e;
} PlayerEpsilonSubInfo;

/* Player figure/actor transform state accessed by player query helpers. */
typedef struct PlayerEpsilonActor {
    u16 flags_hi;
    u16 flags_lo;
    u32 words_04[19];
    Vec3f pos;
    Vec3s rot;
} PlayerEpsilonActor;

/* Player object node linking to an actor transform and sub-info block. */
typedef struct PlayerEpsilonObject {
    u16 flags_hi;
    u16 flags_lo;
    u32 words_04[5];
    struct PlayerEpsilonObject *linked_obj;
    u32 words_1c[2];
    PlayerEpsilonActor *actor;
    u32 words_28[16];
    PlayerEpsilonSubInfo *sub_info;
} PlayerEpsilonObject;

#endif /* PLAYER_COMMON_EPSILON_H */
