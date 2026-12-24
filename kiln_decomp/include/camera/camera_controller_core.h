#ifndef CAMERA_CONTROLLER_CORE_H
#define CAMERA_CONTROLLER_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Camera rig transform and clamping parameters (embedded at offset 0x9C). */
typedef struct CameraRig {
    Vec3f eye;
    Vec3f look_at;
    f32 look_dist_18;
    u8 pad_1c[8];
    f32 min_dist_24;
    f32 max_dist_28;
    u8 pad_2c[4];
    f32 pitch_30;
    u8 pad_34[20];
    f32 fov_48;
    f32 dist_4c;
} CameraRig;

/* Main camera controller work state (referenced from CameraObject->ctrl). */
typedef struct CameraControllerData {
    s32 flags_00;
    s32 mode_04;
    u8 pad_08[8];
    void *sub_obj_10;
    u8 pad_14[4];
    Vec3f eye_init_18;
    Vec3f look_init_24;
    u8 pad_30[24];
    Vec3f offset_48;
    u8 pad_54[68];
    u32 status_flags_98;
    CameraRig rig;
    u8 pad_ec[4];
    f32 saved_dist_f0;
    f32 saved_field_f4;
    f32 saved_pitch_f8;
    f32 saved_yaw_fc;
    u8 pad_100[0x460];
    u8 active_flag_560;
    u8 pad_561[3];
    s32 state_564;
    f32 saved_yaw_568;
    u8 pad_56c;
    u8 lock_flag_56d;
    s8 dist_mode_56e;
    u8 pad_56f;
    s32 timer_570;
    u8 preset_group_574;
    u8 sub_mode_575;
    u8 pad_576[2];
    f32 target_dist_578;
    f32 target_pitch_57c;
    u8 cutscene_lock;
    u8 snap_reset_flag;
} CameraControllerData;

/* Camera scene object header holding the controller state pointer at 0x34. */
typedef struct CameraControllerCoreCameraObject {
    u8 pad_00[0x34];
    CameraControllerData *ctrl;
} CameraControllerCoreCameraObject;

/* External FOV sync target referenced by gStaticData_1622. */
typedef struct CameraFovTarget {
    u8 pad_00[0x3C];
    f32 *fov_ptr;
} CameraFovTarget;

/* Stage camera preset entry in gStaticData_1647. */
typedef struct CameraPreset {
    f32 rig_param_00;
    f32 rig_param_04;
    f32 fov_08;
    u8 group_id;
} CameraPreset;

/* Per-group distance and pitch presets (3 zoom levels each). */
typedef struct CameraDistEntry {
    f32 header_00;
    f32 dist[3];
    f32 pitch[3];
} CameraDistEntry;

/* 14-byte controller button entry (gWorkMem_0423 held / gWorkMem_0424 pressed). */
typedef struct CameraPadEntry {
    u16 buttons;
    u16 pad_02[6];
} CameraPadEntry;

/* Input status block at gWorkMem_0110. */
typedef struct CameraInputBlock {
    u16 pad_00[2];
    u16 status_04;
    u16 flags_06;
} CameraInputBlock;

/* Mode state block pointed to by gWorkMem_0459. */
typedef struct CameraModeState {
    u8 pad_00[9];
    u8 mode_09;
} CameraModeState;

/* Actor/target transform block with position at 0x50 and yaw at 0x5E. */
typedef struct CameraTargetObj {
    u8 pad_00[0x50];
    Vec3f pos_50;
    u16 pad_5c;
    s16 yaw_5e;
} CameraTargetObj;

/* Lock-on sub-object holding a pointer to the locked target at 0x24. */
typedef struct CameraLockSubObj {
    u8 pad_00[0x24];
    CameraTargetObj *target_24;
} CameraLockSubObj;

/* Player state block referenced from gGameState.state_field_2968. */
typedef struct CameraPlayerState {
    u32 flags_00;
    u32 flags_04;
    u8 pad_08[0x1EC];
    u32 flags_1f4;
    u8 pad_1f8[4];
    CameraLockSubObj *sub_1fc;
    u8 pad_200[0x44];
    u32 flags_244;
} CameraPlayerState;

#endif /* CAMERA_CONTROLLER_CORE_H */
