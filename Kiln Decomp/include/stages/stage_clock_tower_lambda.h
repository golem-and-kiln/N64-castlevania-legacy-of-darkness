#ifndef STAGE_CLOCK_TOWER_LAMBDA_H
#define STAGE_CLOCK_TOWER_LAMBDA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct ClockTowerTransformBlock {
    u8 reserved_00[0x18];
    Vec3f base_pos;
} ClockTowerTransformBlock;

typedef struct ClockTowerCamHost {
    u8 reserved_00[0x34];
    ClockTowerTransformBlock *xform;
} ClockTowerCamHost;

typedef struct ClockTowerEntitySpatial {
    u8 reserved_00[0x50];
    Vec3f pos;
} ClockTowerEntitySpatial;

typedef struct ClockTowerTargetState {
    u8 reserved_00[0x42];
    s16 active_flag;
} ClockTowerTargetState;

typedef struct ClockTowerTargetExtra {
    u8 reserved_00[0x08];
    ClockTowerTargetState state;
} ClockTowerTargetExtra;

typedef struct ClockTowerTargetObject {
    u8 reserved_00[0x24];
    ClockTowerEntitySpatial *spatial;
    u8 reserved_28[0x0C];
    ClockTowerTargetExtra *extra;
} ClockTowerTargetObject;

typedef struct ClockTowerGateState {
    u8 reserved_00[0x14];
    s16 trigger_cutscene;
    s16 trigger_zoom;
} ClockTowerGateState;

typedef struct ClockTowerGateObject {
    u8 reserved_00[0x34];
    ClockTowerGateState state;
} ClockTowerGateObject;

typedef struct ClockTowerPlayer {
    u8 reserved_00[0x50];
    Vec3f pos;
    u8 reserved_5c[0x02];
    u16 yaw;
} ClockTowerPlayer;

typedef struct ClockTowerCamRef {
    u8 reserved_00[0x14];
    Vec3f synced_pos;
    u8 reserved_20[0x0C];
    f32 heading_x;
    u8 reserved_30[0x04];
    f32 heading_z;
} ClockTowerCamRef;

typedef enum ClockTowerCamMode {
    CT_CAM_ORBIT_DEFAULT = 0,
    CT_CAM_CUTSCENE_START = 1,
    CT_CAM_ENTRY_LEDGE = 2,
    CT_CAM_INNER_CLOSE = 3,
    CT_CAM_CUTSCENE_HOLD = 4,
    CT_CAM_GATE_ORBIT = 5,
    CT_CAM_TARGET_FOCUS = 6,
    CT_CAM_GATE_ZOOM = 7
} ClockTowerCamMode;

typedef struct ClockTowerStageCamState {
    s16 mode;
    s16 timer;
    s16 target_idx;
    s16 side;
    s16 side_timer;
    s16 unused_0a;
    ClockTowerTargetObject *targets[6];
    ClockTowerGateObject *gate_obj;
    ClockTowerTargetState *target_states[6];
    ClockTowerGateState *gate_state;
} ClockTowerStageCamState;

#endif /* STAGE_CLOCK_TOWER_LAMBDA_H */
