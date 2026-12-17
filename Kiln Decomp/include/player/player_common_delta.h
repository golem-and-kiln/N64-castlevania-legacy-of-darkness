#ifndef PLAYER_COMMON_DELTA_H
#define PLAYER_COMMON_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct PlayerDeltaFrustum {
    f32 fov_angle;
    f32 aspect_or_pad;
    f32 near_dist;
    f32 far_dist;
} PlayerDeltaFrustum;

typedef struct PlayerDeltaOwner {
    u8 pad_00[0x3C];
    PlayerDeltaFrustum *frustum;
} PlayerDeltaOwner;

typedef struct PlayerDeltaState PlayerDeltaState;

typedef struct PlayerDeltaNode {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x30];
    PlayerDeltaState *data;
} PlayerDeltaNode;

struct PlayerDeltaState {
    s32 mode;
    s32 sub_mode;
    u8 pad_08[4];
    PlayerDeltaOwner *owner;
    PlayerDeltaNode *target_node;
    u8 pad_14[4];
    Vec3f prev_pos;
    Vec3f pos;
    u8 pad_30[0xD0];
    s32 cam_lock_val;
    u8 pad_104[0x45C];
    u8 lock_active;
    u8 pad_561[3];
    s32 saved_action;
    u8 pad_568[6];
    u8 saved_cam_mode;
    u8 pad_56F[1];
    s32 saved_action_570;
    u8 pad_574[1];
    u8 cam_delay_counter;
    u8 pad_576[0x0A];
    u8 cutscene_lock;
};

typedef struct PlayerDeltaCamera {
    u8 pad_00[0x50];
    Vec3f eye;
    u8 pad_5C[0x0C];
    Vec3f look_at;
} PlayerDeltaCamera;

typedef struct PlayerDeltaInputData {
    u8 pad_00[9];
    u8 active_flag;
} PlayerDeltaInputData;

typedef struct PlayerDeltaControllerEntry {
    u16 buttons;
    u16 pressed;
    s16 stick_x;
    s16 stick_y;
    u8 pad_08[6];
} PlayerDeltaControllerEntry;

#endif /* PLAYER_COMMON_DELTA_H */
