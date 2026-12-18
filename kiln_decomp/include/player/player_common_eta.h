#ifndef PLAYER_COMMON_ETA_H
#define PLAYER_COMMON_ETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*PlayerCamStateFn)(void *);

enum {
    CAM_TARGET_MODE_0 = 0,
    CAM_TARGET_MODE_1 = 1,
    CAM_TARGET_MODE_2 = 2,
    CAM_TARGET_MODE_3 = 3,
    CAM_TARGET_MODE_4 = 4,
    CAM_TARGET_MODE_5 = 5
};

enum {
    CAM_SUB_MODE_0  = 0,
    CAM_SUB_MODE_1  = 1,
    CAM_SUB_MODE_2  = 2,
    CAM_SUB_MODE_3  = 3,
    CAM_SUB_MODE_4  = 4,
    CAM_SUB_MODE_5  = 5,
    CAM_SUB_MODE_6  = 6,
    CAM_SUB_MODE_7  = 7,
    CAM_SUB_MODE_8  = 8,
    CAM_SUB_MODE_9  = 9,
    CAM_SUB_MODE_10 = 10,
    CAM_SUB_MODE_11 = 11,
    CAM_SUB_MODE_12 = 12,
    CAM_SUB_MODE_13 = 13,
    CAM_SUB_MODE_14 = 14,
    CAM_SUB_MODE_15 = 15,
    CAM_SUB_MODE_16 = 16,
    CAM_SUB_MODE_17 = 17,
    CAM_SUB_MODE_18 = 18,
    CAM_SUB_MODE_19 = 19,
    CAM_SUB_MODE_20 = 20
};

typedef struct PlayerCamStateSlot {
    u8 counter;
    u8 state;
} PlayerCamStateSlot;

typedef struct PlayerCamObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    PlayerCamStateSlot state_stack[3];
    s16 state_depth;
    u8 pad_10[0x24];
    void *data;
} PlayerCamObj;

typedef struct PlayerCamTargetData {
    s32 mode;
    Vec3f cur_pos;
    f32 height_offset;
    s32 lock_timer;
    f32 lerp_blend;
    Vec3f vel;
    u8 spring[0x54];
    f32 vertical_damping;
    f32 move_damping;
} PlayerCamTargetData;

typedef struct PlayerCamRailSegment {
    Vec3f start;
    Vec3f end;
    u32 pad_18;
    u32 pad_1C;
    u32 packed_params;
} PlayerCamRailSegment;

typedef struct PlayerCamIndexHandle {
    u32 pad_00;
    s32 index;
} PlayerCamIndexHandle;

typedef struct PlayerCamActor {
    u8 pad_00[0x50];
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
} PlayerCamActor;

typedef struct PlayerCamTargetProxy {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x20];
    PlayerCamActor *actor;
} PlayerCamTargetProxy;

typedef struct PlayerCamMainData {
    u32 pad_00;
    s32 mode;
    u8 pad_08[0x10];
    Vec3f pos;
    Vec3f look_at;
    u8 pad_30[0x6C];
    Vec3f spring;
    Vec3f target_pos;
    u8 pad_B4[0x24];
    f32 yaw;
    u8 pad_DC[0x14];
    Vec3f offset;
    u8 pad_FC[0x04];
    PlayerCamIndexHandle *rail_handle;
    PlayerCamRailSegment segments[32];
    PlayerCamTargetProxy *target_proxy;
} PlayerCamMainData;

typedef struct PlayerCamConfig {
    u8 pad_00[0x3C];
    f32 *fov_ptr;
    u8 pad_40[0x28];
    Vec3f reset_pos;
} PlayerCamConfig;

typedef struct PlayerAttractorEntry {
    u32 words[7];
} PlayerAttractorEntry;

typedef struct PlayerCamProfile {
    f32 dist[3];
    f32 height[3];
    f32 vertical_damping;
    f32 move_damping;
} PlayerCamProfile;

#endif /* PLAYER_COMMON_ETA_H */
