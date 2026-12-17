#ifndef CAMERA_CONTROLLER_ALPHA_H
#define CAMERA_CONTROLLER_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CameraStepAction {
    CAM_STEP_ACTION_0 = 0,
    CAM_STEP_ACTION_1 = 1
} CameraStepAction;

typedef enum CameraZoneShape {
    CAM_ZONE_SHAPE_OBB = 0,
    CAM_ZONE_SHAPE_SPHERE = 1,
    CAM_ZONE_SHAPE_CYLINDER = 2,
    CAM_ZONE_SHAPE_BOX_XZ = 3,
    CAM_ZONE_SHAPE_CIRCLE_XZ = 4
} CameraZoneShape;

typedef enum CameraZoneCondition {
    CAM_ZONE_COND_1 = 1,
    CAM_ZONE_COND_2 = 2,
    CAM_ZONE_COND_3 = 3,
    CAM_ZONE_COND_4 = 4,
    CAM_ZONE_COND_5 = 5,
    CAM_ZONE_COND_6 = 6,
    CAM_ZONE_COND_7 = 7
} CameraZoneCondition;

typedef enum CameraSlotMode {
    CAM_SLOT_MODE_1 = 1,
    CAM_SLOT_MODE_2 = 2,
    CAM_SLOT_MODE_3 = 3,
    CAM_SLOT_MODE_4 = 4,
    CAM_SLOT_MODE_5 = 5,
    CAM_SLOT_MODE_6 = 6,
    CAM_SLOT_MODE_7 = 7,
    CAM_SLOT_MODE_8 = 8,
    CAM_SLOT_MODE_9 = 9,
    CAM_SLOT_MODE_10 = 10,
    CAM_SLOT_MODE_11 = 11,
    CAM_SLOT_MODE_12 = 12,
    CAM_SLOT_MODE_13 = 13,
    CAM_SLOT_MODE_14 = 14,
    CAM_SLOT_MODE_15 = 15,
    CAM_SLOT_MODE_16 = 16,
    CAM_SLOT_MODE_17 = 17,
    CAM_SLOT_MODE_18 = 18,
    CAM_SLOT_MODE_19 = 19,
    CAM_SLOT_MODE_20 = 20
} CameraSlotMode;

typedef struct CameraZoneDesc {
    u8 priority;
    u8 pad_01[3];
    s32 zone_id;
    u8 shape_type;
    u8 pad_09[3];
    Vec3f center;
    Vec3f extents;
    f32 yaw;
    s32 condition;
} CameraZoneDesc;

typedef struct CameraSlotCtrl {
    u8 active;
    u8 pad_01[3];
    f32 weight;
    s16 count;
    u8 pad_0a[2];
    s32 points_addr;
    u8 pad_10[8];
    f32 length;
} CameraSlotCtrl;

typedef struct CameraSlotVec {
    Vec3f pos_a;
    Vec3f pos_b;
    f32 pad_18;
} CameraSlotVec;

typedef struct CameraSlot {
    union {
        CameraSlotCtrl ctrl;
        CameraSlotVec vec;
    } data;
    u32 mode;
    s32 param;
} CameraSlot;

typedef struct CameraCmdVecs {
    Vec3f pos_a;
    Vec3f pos_b;
} CameraCmdVecs;

typedef struct CameraCmdEntry {
    u8 cmd_type;
    u8 blend_count;
    u8 pad_02[2];
    CameraCmdVecs *vecs;
    s32 param;
} CameraCmdEntry;

struct CameraObject;

typedef struct CameraState {
    s32 mode;
    s32 sub_mode;
    u8 pad_08[8];
    struct CameraObject *target;
    u8 pad_14[4];
    Vec3f vec_18;
    Vec3f vec_24;
    u8 pad_30[108];
    Vec3f rot_9c;
    Vec3f pos_a8;
    f32 look_dist;
    u8 pad_b8[12];
    f32 max_dist;
    u8 pad_c8[40];
    f32 saved_dist;
    u8 pad_f4[4];
    f32 saved_pitch;
    u8 pad_fc[4];
    CameraZoneDesc *active_zone;
    CameraSlot slots[31];
    u8 pad_560[14];
    s8 dist_mode;
    u8 pad_56f[5];
    u8 preset_group;
    u8 pad_575[15];
    s32 lock_target;
} CameraState;

typedef struct CameraObject {
    u8 pad_00[0x34];
    CameraState *state;
} CameraObject;

typedef struct CameraWork124 {
    u32 flags;
    u8 pad_04[12];
    void *primary_hit_ptr;
    u8 pad_14[88];
    f32 secondary_height_delta;
    s16 *secondary_hit_ptr;
    u8 pad_74[48];
    f32 probe_y;
} CameraWork124;

typedef struct CameraWork460 {
    u8 pad_00[0x50];
    Vec3f pos_50;
    u8 pad_5c[2];
    s16 angle_5e;
} CameraWork460;

typedef struct CameraWork462 {
    u8 pad_00[0xF8];
    s16 landing_state;
} CameraWork462;

typedef struct CameraTargetYaw {
    u8 pad_00[12];
    f32 yaw;
} CameraTargetYaw;

STATIC_ASSERT(sizeof(CameraZoneDesc) == 0x2C, "CameraZoneDesc must be 0x2C bytes");
STATIC_ASSERT(sizeof(CameraSlotCtrl) == 0x1C, "CameraSlotCtrl must be 0x1C bytes");
STATIC_ASSERT(sizeof(CameraSlotVec) == 0x1C, "CameraSlotVec must be 0x1C bytes");
STATIC_ASSERT(sizeof(CameraSlot) == 0x24, "CameraSlot must be 0x24 bytes");

#endif /* CAMERA_CONTROLLER_ALPHA_H */
