#ifndef PLAYER_COMMON_BETA_H
#define PLAYER_COMMON_BETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Camera orbit and shake working state embedded inside PlayerCamCtrl at +0x68 */
typedef struct PlayerCamWork {
    Vec3f pos;
    Vec3f look_pos;
    s32 base_yaw;
    s32 pitch_target;
    s32 yaw_target;
    s32 pitch_cur;
    s32 yaw_cur;
    f32 scale;
} PlayerCamWork;

/* Camera / player view controller state pointed to by PlayerCamNode.ctrl */
typedef struct PlayerCamCtrl {
    s32 mode;
    s32 sub_mode;
    u8 pad_08[8];
    void *target_obj;
    void *figure;
    Vec3f pos;
    Vec3f target_pos;
    f32 height_offset;
    f32 min_dist;
    f32 max_dist;
    u8 pad_3C[4];
    f32 base_min_dist;
    f32 target_max_dist;
    Vec3f vel;
    f32 blend_alpha;
    f32 shake_amp;
    s32 shake_duration;
    u8 shake_mask;
    u8 pad_61[3];
    s32 shake_timer;
    PlayerCamWork cam;
    u32 state_flags;
} PlayerCamCtrl;

/* Scene node wrapper whose +0x34 slot points to PlayerCamCtrl */
typedef struct PlayerCamNode {
    u8 pad_00[0x34];
    PlayerCamCtrl *ctrl;
} PlayerCamNode;

/* Target camera position block referenced by gStaticData_1622 */
typedef struct PlayerShakeTarget {
    u8 pad_00[0x50];
    Vec3f pos_primary;
    u8 pad_5C[0x0C];
    Vec3f pos_secondary;
} PlayerShakeTarget;

/* Sub-state view referenced by gGameState.state_field_2960 */
typedef struct PlayerGameSubState {
    u8 pad_00[0x5E];
    s16 cam_yaw;
} PlayerGameSubState;

/* Single raycast hit output for GfxVfx_Math_0002 / GfxVfx_Math_0003 */
typedef struct PlayerRayHit {
    s32 status;
    void *surface_a;
    void *surface_b;
    Vec3f pos;
} PlayerRayHit;

/* Individual wall collision hit entry inside PlayerWallProbe */
typedef struct PlayerWallHit {
    void *surface_a;
    void *surface_b;
    f32 dist;
    f32 dir_x;
    f32 dir_z;
} PlayerWallHit;

/* Dual wall collision probe output for GfxVfx_Math_0006 */
typedef struct PlayerWallProbe {
    s32 status;
    PlayerWallHit hits[2];
} PlayerWallProbe;

/* Camera controller mode values (PlayerCamCtrl.mode) */
typedef enum PlayerCamMode {
    CAM_MODE_02 = 2,
    CAM_MODE_03 = 3,
    CAM_MODE_04 = 4,
    CAM_MODE_05 = 5,
    CAM_MODE_06 = 6,
    CAM_MODE_07 = 7,
    CAM_MODE_08 = 8,
    CAM_MODE_09 = 9,
    CAM_MODE_10 = 10
} PlayerCamMode;

/* Camera controller sub-mode values (PlayerCamCtrl.sub_mode) */
typedef enum PlayerCamSubMode {
    CAM_SUBMODE_01 = 1,
    CAM_SUBMODE_02 = 2,
    CAM_SUBMODE_03 = 3,
    CAM_SUBMODE_08 = 8,
    CAM_SUBMODE_24 = 24,
    CAM_SUBMODE_33 = 33,
    CAM_SUBMODE_48 = 48,
    CAM_SUBMODE_49 = 49,
    CAM_SUBMODE_51 = 51
} PlayerCamSubMode;

/* Shake waveform phase indices */
typedef enum PlayerShakeQuad {
    SHAKE_QUAD_0 = 0,
    SHAKE_QUAD_1 = 1,
    SHAKE_QUAD_2 = 2,
    SHAKE_QUAD_3 = 3
} PlayerShakeQuad;

typedef enum PlayerShakeOct {
    SHAKE_OCT_0 = 0,
    SHAKE_OCT_1 = 1,
    SHAKE_OCT_2 = 2,
    SHAKE_OCT_3 = 3,
    SHAKE_OCT_4 = 4,
    SHAKE_OCT_5 = 5,
    SHAKE_OCT_6 = 6,
    SHAKE_OCT_7 = 7
} PlayerShakeOct;

typedef enum PlayerShakeAxis {
    SHAKE_AXIS_0 = 0,
    SHAKE_AXIS_1 = 1,
    SHAKE_AXIS_2 = 2
} PlayerShakeAxis;

STATIC_ASSERT(sizeof(PlayerCamWork) == 0x30, "PlayerCamWork size");

#endif /* PLAYER_COMMON_BETA_H */
