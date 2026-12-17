#ifndef GFX_DISPLAY_LIST_AND_MODEL_IOTA_H
#define GFX_DISPLAY_LIST_AND_MODEL_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct CvlSweepHitEntry {
    u8 pad_00[0x08];
    f32 offset_or_frac;
    s16 *surface_obj;
    Vec3f normal;
    u8 pad_1C[0x44];
} CvlSweepHitEntry;

typedef struct CvlSweepResult {
    s32 flags;
    CvlSweepHitEntry hits[2];
} CvlSweepResult;

typedef struct CvlClimbBody {
    u8 pad_00[0x14];
    Vec3f pos;
    u8 pad_20[0x10];
    f32 step_y;
    u8 pad_34[0x240];
    f32 height_scale;
    u8 pad_278[0x08];
    f32 radius;
} CvlClimbBody;

typedef struct CvlClimbHolder {
    u8 header[8];
    CvlClimbBody body;
} CvlClimbHolder;

typedef struct CvlClimbState {
    u8 pad_00[0x5E];
    s16 yaw;
} CvlClimbState;

typedef struct CvlClimbActor {
    u8 pad_00[0x24];
    CvlClimbState *state;
    u8 pad_28[0x0C];
    CvlClimbHolder *holder;
} CvlClimbActor;

typedef struct CvlLedgeInputState {
    u8 pad_00[0x04];
    u16 active;
    u16 flags;
    u8 pad_08[0x1A];
    s16 stick_angle;
    u8 pad_24[0x10];
    f32 stick_mag;
} CvlLedgeInputState;

typedef struct CvlLedgeCeilingState {
    u32 flags;
    u8 pad_04[0x08];
    f32 max_height;
} CvlLedgeCeilingState;

typedef struct CvlLedgeWaterState {
    u32 flags;
    u8 pad_04[0xA0];
    f32 surface_limit;
} CvlLedgeWaterState;

#endif /* GFX_DISPLAY_LIST_AND_MODEL_IOTA_H */
