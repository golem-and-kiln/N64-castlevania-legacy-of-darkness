#ifndef STAGE_CRYSTAL_CAVERN_ALPHA_H
#define STAGE_CRYSTAL_CAVERN_ALPHA_H

#include "types/cvl_math.h"

typedef struct CrystalCavernSubData {
    u8 reserved_00[0x18];
    Vec3f primary_offset;
    Vec3f secondary_offset;
} CrystalCavernSubData;

typedef struct CrystalCavernController {
    u8 reserved_00[0x34];
    CrystalCavernSubData *sub_data;
} CrystalCavernController;

typedef struct CrystalCavernActor {
    u8 reserved_00[0x50];
    Vec3f pos;
} CrystalCavernActor;

typedef struct CrystalCavernCamState {
    u16 pitch_angle;
    s16 yaw_offset;
    f32 dist_divisor;
    f32 yaw_scale;
    s32 initialized;
    s16 smoothed_yaw;
    s16 pad_12;
    Vec3f cam_pos;
    Vec3f alt_pos;
} CrystalCavernCamState;

#endif /* STAGE_CRYSTAL_CAVERN_ALPHA_H */
