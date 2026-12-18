#ifndef ARCHIVE_AND_MEMORY_DELTA_H
#define ARCHIVE_AND_MEMORY_DELTA_H

#include "types/cvl_structs.h"

typedef struct ArchiveVec3f {
    f32 x;
    f32 y;
    f32 z;
} ArchiveVec3f;

typedef struct ArchiveMtx4f {
    f32 m[4][4];
} ArchiveMtx4f;

/* Two-light LookAt structure (32 bytes) */
typedef struct ArchiveLookAt {
    u8 col0[3];
    u8 pad0_03;
    u8 colc0[3];
    u8 pad0_07;
    s8 dir0[3];
    u8 pad0_0b[5];
    u8 col1[3];
    u8 pad1_13;
    u8 colc1[3];
    u8 pad1_17;
    s8 dir1[3];
    u8 pad1_1b[5];
} ArchiveLookAt;

/* Camera eye/target state referenced via the active camera pointer */
typedef struct ArchiveCameraData {
    u8 header_pad[0x68];
    f32 at_x;
    f32 at_y;
    f32 at_z;
    u8 mid_pad[0x34];
    f32 eye_x;
    s32 eye_y_bits;
    f32 eye_z;
} ArchiveCameraData;

/* Override camera target attached to game state */
typedef struct ArchiveCamOverrideTarget {
    u8 header_pad[0x50];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    u8 pad_5c[2];
    u16 yaw;
} ArchiveCamOverrideTarget;

/* Partial view of CvlGameState for camera override fields */
typedef struct ArchiveGameStateView {
    u8 header_pad[0x295C];
    s32 cam_override_active;
    ArchiveCamOverrideTarget *cam_override_target;
} ArchiveGameStateView;

/* Archive/render subsystem control block */
typedef struct ArchiveModuleState {
    u32 flags;
    u32 sub_state;
    u32 tick_count;
    u8 body_pad[0x34];
    s16 active_bgm_id;
    s16 pending_bgm_id;
    s16 bgm_timer;
    s16 pad_46;
    s32 bgm_mode;
} ArchiveModuleState;

/* 0x38-byte status table entry iterated during module reset */
typedef struct ArchiveStatusEntry {
    CvlStatusRecord status;
    u32 data[13];
} ArchiveStatusEntry;

STATIC_ASSERT(sizeof(ArchiveVec3f) == 12, "ArchiveVec3f size");
STATIC_ASSERT(sizeof(ArchiveMtx4f) == 64, "ArchiveMtx4f size");
STATIC_ASSERT(sizeof(ArchiveLookAt) == 32, "ArchiveLookAt size");
STATIC_ASSERT(sizeof(ArchiveStatusEntry) == 0x38, "ArchiveStatusEntry size");

#endif /* ARCHIVE_AND_MEMORY_DELTA_H */
