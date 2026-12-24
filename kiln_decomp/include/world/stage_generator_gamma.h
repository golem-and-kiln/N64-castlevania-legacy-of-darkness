#ifndef WORLD_STAGE_GENERATOR_GAMMA_H
#define WORLD_STAGE_GENERATOR_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*WorldGenStateFn)(void *);

typedef struct WorldGenSlot32 {
    u16 kind;
    u16 flags;
    u8 data[0x1C];
} WorldGenSlot32;

typedef struct WorldGenTimeRange {
    u8 header[0x14];
    u16 start;
    u16 end;
} WorldGenTimeRange;

typedef struct WorldGenActor {
    u8 reserved_00[0x50];
    Vec3f pos;
    u16 reserved_5c;
    u16 yaw;
} WorldGenActor;

typedef struct WorldGenPosView {
    u8 reserved_00[0x14];
    Vec3f pos;
} WorldGenPosView;

typedef struct WorldGenSpriteExtra {
    u32 flags;
    f32 timer;
} WorldGenSpriteExtra;

typedef struct WorldGenTriggerSubDesc {
    u8 reserved_00[0x0C];
    u32 flag_id;
} WorldGenTriggerSubDesc;

typedef struct WorldGenTriggerDesc {
    u8 reserved_00[0x14];
    WorldGenTriggerSubDesc *sub;
} WorldGenTriggerDesc;

typedef struct WorldGenTriggerObj {
    u8 reserved_00[0x24];
    void *actor;
    u8 reserved_28[0x0C];
    WorldGenTriggerDesc *desc;
} WorldGenTriggerObj;

typedef struct WorldGenStageAssetDesc {
    u32 rom_start;
    u32 rom_end;
    u16 archive_id;
    u8 extra_indices[2];
    u8 reserved_0c[4];
} WorldGenStageAssetDesc;

typedef struct WorldGenStageExtraDesc {
    u32 offset_info;
    u32 rom_start;
    u32 rom_end;
    u16 archive_id;
    u16 reserved_0e;
} WorldGenStageExtraDesc;

typedef struct WorldGenWorkState {
    void *heap_ptr;
    s32 total_size;
    u32 stage_bufs[3];
    s32 ready_flag_a;
    s32 ready_flag_b;
    u8 reserved_1c[8];
} WorldGenWorkState;

typedef struct WorldGenDmaReq {
    u32 archive_id;
    u32 dest;
} WorldGenDmaReq;

typedef struct StageGeneratorGammaWorldGenSpawnEntry {
    s16 kind;
    s16 pos_x;
    s16 pos_y;
    s16 pos_z;
    u16 yaw;
    s16 cam_x;
    s16 cam_y;
    s16 cam_z;
    s16 look_x;
    s16 look_y;
    s16 look_z;
} StageGeneratorGammaWorldGenSpawnEntry;

typedef struct WorldGenSlot84 {
    u8 reserved_00[0x28];
    s32 init_val_28;
    u8 reserved_2c[8];
    s32 init_val_34;
    s32 init_val_38;
    s32 init_val_3c;
    s32 init_val_40;
    s32 init_val_44;
    s32 init_val_48;
    s32 init_val_4c;
    s32 init_val_50;
} WorldGenSlot84;

typedef struct WorldGenEntry36 {
    u32 words[9];
} WorldGenEntry36;

typedef struct WorldGenGameStateView {
    u8 reserved_0000[0x0570];
    u32 archive_ptrs[128];
    u8 reserved_0770[0x2160];
    s16 stage_overlay_index;
    s16 spawn_index;
    u8 reserved_28D4[0x34];
    u32 status_flags;
    u8 reserved_290C[0x18];
    void *root_object;
    u8 reserved_2928[0x34];
    s32 player_ready;
    void *player_target;
    u8 reserved_2964[4];
    WorldGenPosView *spawn_pos_view;
    u8 reserved_296C[0x1A0];
    u32 fog_color;
    s32 load_complete;
    s32 active_archive_ids[3];
    u8 reserved_2B20[8];
    s32 stage_ready;
    WorldGenActor *player_actor;
    u8 reserved_2B30[0x3C];
    void *camera_ctx;
    void *player_ctrl;
} WorldGenGameStateView;

#endif /* WORLD_STAGE_GENERATOR_GAMMA_H */
