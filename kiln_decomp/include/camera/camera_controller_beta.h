#ifndef CAMERA_CONTROLLER_BETA_H
#define CAMERA_CONTROLLER_BETA_H

#include "common.h"
#include "types/cvl_math.h"

#define CAMERA_TRACK_MAX_COUNT 32
#define CAMERA_SPLINE_SAMPLES_PER_POINT 8

typedef struct CameraSpline {
    u32 reserved_00;
    f32 tension;
    s16 point_count;
    s16 reserved_0a;
    Vec3f *points;
} CameraSpline;

typedef struct CameraTrack {
    CameraSpline spline;
    s32 reserved_10;
    s32 reserved_14;
    f32 total_length;
    s32 reserved_1c;
    s32 reserved_20;
} CameraTrack;

typedef struct CameraControllerBetaCameraState {
    u8 pad_00[0x18];
    Vec3f pos;
    u8 pad_24[0x24];
    Vec3f vel;
    u8 pad_54[0xB0];
    CameraTrack tracks[CAMERA_TRACK_MAX_COUNT];
} CameraControllerBetaCameraState;

typedef struct CameraObj {
    u8 pad_00[0x34];
    CameraControllerBetaCameraState *state;
} CameraObj;

typedef struct CameraColSlot {
    u32 flags;
    void *surface_a;
    f32 reserved_08;
    f32 dist_y;
    void *surface_b;
    Vec3f normal;
    u8 pad_20[0x20];
    Vec3f hit_pos;
    u8 pad_4c[0x14];
} CameraColSlot;

typedef struct CameraColResult {
    CameraColSlot slots[4];
} CameraColResult;

#endif /* CAMERA_CONTROLLER_BETA_H */
