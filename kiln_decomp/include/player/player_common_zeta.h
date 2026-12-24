#ifndef PLAYER_COMMON_ZETA_H
#define PLAYER_COMMON_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum PlayerPanelStep {
    PLAYER_PANEL_STEP_SHRINK = 0,
    PLAYER_PANEL_STEP_SET_ASSET = 1,
    PLAYER_PANEL_STEP_EXPAND = 2,
    PLAYER_PANEL_STEP_FINISH = 3
} PlayerPanelStep;

typedef enum PlayerCamZoneMode {
    PLAYER_CAM_ZONE_MODE_07 = 7,
    PLAYER_CAM_ZONE_MODE_08 = 8,
    PLAYER_CAM_ZONE_MODE_09 = 9,
    PLAYER_CAM_ZONE_MODE_10 = 10,
    PLAYER_CAM_ZONE_MODE_13 = 13,
    PLAYER_CAM_ZONE_MODE_14 = 14,
    PLAYER_CAM_ZONE_MODE_15 = 15,
    PLAYER_CAM_ZONE_MODE_17 = 17,
    PLAYER_CAM_ZONE_MODE_19 = 19,
    PLAYER_CAM_ZONE_MODE_20 = 20
} PlayerCamZoneMode;

/* Pair of surface/object collision probe hits returned by line/sphere checks */
typedef struct PlayerRayHitEntry {
    void *surface;
    void *object;
    f32 dist;
    Vec2f normal;
} PlayerRayHitEntry;

typedef struct PlayerRayHitPair {
    u32 flags;
    PlayerRayHitEntry primary;
    PlayerRayHitEntry secondary;
} PlayerRayHitPair;

/* Reticle/panel display node animated by PlayerCore_Step_0160..0172 */
typedef struct PlayerPanelNode {
    u16 kind_flags;
    u16 flags;
    u8 pad_04[0x14];
    s32 slot_id;
    u8 pad_1C[0x20];
    u32 asset_offset;
    u8 pad_40[0x10];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
    u32 pad_74;
    s32 step;
    s32 state;
    s32 target_index;
} PlayerPanelNode;

/* Camera zone entry and camera state referenced through cam_node->cam_state */
typedef struct PlayerCamTarget {
    u32 pad_00;
    s32 zone_index;
} PlayerCamTarget;

typedef struct PlayerCamZone {
    Vec3f origin;
    Vec3f target;
    u32 pad_18;
    s32 mode;
    u32 packed_params;
} PlayerCamZone;

typedef struct PlayerCommonZetaPlayerCamState {
    u8 pad_00[0x18];
    Vec3f eye;
    Vec3f look_at;
    u8 pad_30[0x6C];
    Vec3f rot;
    Vec3f offset;
    u8 pad_B4[0x3C];
    Vec3f extra_vec;
    u8 pad_FC[0x04];
    PlayerCamTarget *target;
    PlayerCamZone zones[8];
} PlayerCommonZetaPlayerCamState;

typedef struct PlayerCommonZetaPlayerCamNode {
    u8 pad_00[0x34];
    PlayerCommonZetaPlayerCamState *cam_state;
} PlayerCommonZetaPlayerCamNode;

/* Player actor transform fields read by camera tracking routines */
typedef struct PlayerTargetActor {
    u8 pad_00[0x50];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
} PlayerTargetActor;

#endif /* PLAYER_COMMON_ZETA_H */
