#ifndef CAMERA_CONTROLLER_GAMMA_H
#define CAMERA_CONTROLLER_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

/* Sub-target descriptor referenced at offset 0x100 of CameraControllerData */
typedef struct CameraSubTarget {
    u32 reserved_00;
    s32 index;
} CameraSubTarget;

/* Link record providing camera offset vector at +0x3C */
typedef struct CameraControllerLink {
    u8 pad_00[0x3C];
    Vec3f *offset_vec;
} CameraControllerLink;

/* Per-subtarget state slot (0x24 bytes) in CameraControllerData */
typedef struct CameraProbeSubEntry {
    u8 pad_00[0x1F];
    u8 state;
    u8 pad_20[4];
} CameraProbeSubEntry;

/* Camera controller state block attached at CameraActor->ctrl (+0x34) */
typedef struct CameraControllerGammaCameraControllerData {
    s32 mode;
    s32 state;
    u32 pad_08;
    CameraControllerLink *owner_link;
    u32 pad_10[2];
    Vec3f base_pos;
    u8 pad_24[0x24];
    Vec3f target_offset;
    u8 pad_54[0x44];
    u32 flags;
    Vec3f focus_pos;
    u8 pad_A8[0x58];
    CameraSubTarget *sub_target;
    CameraProbeSubEntry sub_entries[31];
    u8 pad_560[0xF];
    u8 status_flags;
    u8 pad_570[6];
    u8 turn_flags;
} CameraControllerGammaCameraControllerData;

/* Camera actor wrapper holding controller data at +0x34 */
typedef struct CameraActor {
    u8 pad_00[0x34];
    CameraControllerGammaCameraControllerData *ctrl;
} CameraActor;

/* Surface probe result group (0x34 bytes) stored in static camera tables */
typedef struct CameraProbeGroup {
    f32 ratios[3];
    u8 flags[3];
    u8 pad_0F[0x25];
} CameraProbeGroup;

/* Camera reset buffer block (0x30 bytes) */
typedef struct CameraResetBlock {
    f32 values[12];
} CameraResetBlock;

/* Single collision probe hit slot (0x60 bytes) from raycast queries */
typedef struct CameraProbeHitSlot {
    void *hit_obj_a;
    f32 pad_04;
    f32 dist;
    void *hit_obj_b;
    Vec3f normal;
    Vec3f hit_pos;
    f32 scale;
    Vec3f dir;
    Vec3f hit_point;
    u32 tail[3];
} CameraProbeHitSlot;

/* Raycast result buffer for multi-probe wall/surface checks (0x258 bytes) */
typedef struct CameraMultiRayResult {
    u32 flags[3];
    CameraProbeHitSlot slots[3];
    u32 pad_12C[75];
} CameraMultiRayResult;

/* Dual-probe collision result buffer for camera step checks */
typedef struct CameraStepRayResult {
    u32 flags;
    CameraProbeHitSlot primary;
    CameraProbeHitSlot secondary;
} CameraStepRayResult;

/* Work buffer entry holding player position at +0x50 */
typedef struct CameraWorkMemAnchor {
    u8 pad_00[0x50];
    Vec3f anchor_pos;
} CameraWorkMemAnchor;

/* Pointer wrapper for global link table entry */
typedef struct CameraLinkHolder {
    u8 pad_00[0x3C];
    Vec3f *offset_vec;
} CameraLinkHolder;

/* Camera controller state IDs that trigger collision recovery */
enum {
    CAM_CTRL_STATE_09 = 9,
    CAM_CTRL_STATE_10 = 10,
    CAM_CTRL_STATE_12 = 12,
    CAM_CTRL_STATE_13 = 13,
    CAM_CTRL_STATE_14 = 14,
    CAM_CTRL_STATE_15 = 15,
    CAM_CTRL_STATE_17 = 17,
    CAM_CTRL_STATE_19 = 19,
    CAM_CTRL_STATE_26 = 26,
    CAM_CTRL_STATE_27 = 27,
    CAM_CTRL_STATE_28 = 28,
    CAM_CTRL_STATE_29 = 29,
    CAM_CTRL_STATE_30 = 30,
    CAM_CTRL_STATE_31 = 31,
    CAM_CTRL_STATE_32 = 32,
    CAM_CTRL_STATE_33 = 33,
    CAM_CTRL_STATE_48 = 48,
    CAM_CTRL_STATE_49 = 49,
    CAM_CTRL_STATE_51 = 51
};

/* Sub-target state IDs evaluated under CAM_CTRL_STATE_51 */
enum {
    CAM_SUB_STATE_07 = 7,
    CAM_SUB_STATE_08 = 8,
    CAM_SUB_STATE_09 = 9,
    CAM_SUB_STATE_10 = 10,
    CAM_SUB_STATE_12 = 12,
    CAM_SUB_STATE_15 = 15
};

/* Surface/object kind IDs ignored by Camera_Step_0085 */
enum {
    CAM_COLLISION_SKIP_01BC = 0x1BC,
    CAM_COLLISION_SKIP_01BE = 0x1BE,
    CAM_COLLISION_SKIP_01BF = 0x1BF,
    CAM_COLLISION_SKIP_01C2 = 0x1C2,
    CAM_COLLISION_SKIP_01C4 = 0x1C4,
    CAM_COLLISION_SKIP_01C5 = 0x1C5,
    CAM_COLLISION_SKIP_01C7 = 0x1C7,
    CAM_COLLISION_SKIP_01C9 = 0x1C9,
    CAM_COLLISION_SKIP_01FE = 0x1FE,
    CAM_COLLISION_SKIP_0200 = 0x200,
    CAM_COLLISION_SKIP_0207 = 0x207,
    CAM_COLLISION_SKIP_0239 = 0x239,
    CAM_COLLISION_SKIP_0277 = 0x277
};

#endif /* CAMERA_CONTROLLER_GAMMA_H */
