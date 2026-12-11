#ifndef PLAYER_COMMON_GAMMA_H
#define PLAYER_COMMON_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Camera sub-mode identifiers observed in player camera state transitions */
typedef enum PlayerCamSubMode {
    PLAYER_CAM_SUBMODE_01 = 0x01,
    PLAYER_CAM_SUBMODE_02 = 0x02,
    PLAYER_CAM_SUBMODE_03 = 0x03,
    PLAYER_CAM_SUBMODE_30 = 0x30,
    PLAYER_CAM_SUBMODE_31 = 0x31,
    PLAYER_CAM_SUBMODE_33 = 0x33
} PlayerCamSubMode;

/* Camera tracking and interpolation sub-state used during cutscene/orbit transitions */
typedef struct PlayerCamTrack {
    Vec3f eye;
    Vec3f look;
    s32 yaw;
    s32 unused_1C;
    s32 unused_20;
    s32 pitch;
    s32 yaw_offset;
    f32 blend;
} PlayerCamTrack;

/* Per-camera state block referenced from PlayerCamOwner->state */
typedef struct PlayerCamState {
    s32 mode;
    s32 sub_mode;
    u8 pad_08[8];
    void *target_obj;
    u8 pad_14[4];
    Vec3f eye_pos;
    Vec3f look_pos;
    u8 pad_30[16];
    f32 dist_min;
    f32 dist_max;
    Vec3f look_offset;
    f32 step_factor;
    f32 shake_amp;
    s32 shake_timer;
    u8 shake_mode;
    u8 pad_61[3];
    s32 shake_duration;
    PlayerCamTrack track;
    u8 flags;
    u8 pad_99[0x4C7];
    u8 toggle_active;
    u8 pad_561[0x20];
    u8 cutscene_done;
} PlayerCamState;

/* Camera controller object owning a PlayerCamState pointer at offset 0x34 */
typedef struct PlayerCamOwner {
    u8 pad_00[0x34];
    PlayerCamState *state;
} PlayerCamOwner;

/* Focused actor/player record referenced via gWorkMem_0460 */
typedef struct PlayerCamTargetActor {
    u8 pad_00[0x50];
    Vec3f pos;
    Vec3s rot;
    u8 pad_62[2];
} PlayerCamTargetActor;

#endif /* PLAYER_COMMON_GAMMA_H */
