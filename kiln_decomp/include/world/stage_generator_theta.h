#ifndef STAGE_GENERATOR_THETA_H
#define STAGE_GENERATOR_THETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*StageGenCallback)(void *);

typedef struct StageGenStateSlot {
    u8 step;
    u8 func_id;
} StageGenStateSlot;

typedef struct StageGenOffset2D {
    s16 dx;
    s16 dy;
} StageGenOffset2D;

typedef struct StageGenVtx {
    s16 x;
    s16 y;
    s16 z;
    u16 flag;
    s16 s;
    s16 t;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageGenVtx;

typedef struct StageGenGfxCmd {
    u32 w0;
    u32 w1;
} StageGenGfxCmd;

typedef struct StageGenGfxPool {
    u32 header;
    void *buffers[2];
} StageGenGfxPool;

typedef struct StageGenWorkHeader {
    void *context_ptr;
    s32 work_param_04;
    s32 work_param_08;
    s32 param_0C;
    s32 param_10;
    s16 coord_x0;
    s16 coord_y0;
    s16 coord_x1;
    s16 coord_y1;
} StageGenWorkHeader;

typedef struct StageGenCam {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[6];
    s16 pitch;
    s16 yaw;
    u8 pad_66[0x42];
    Vec3f target_pos;
} StageGenCam;

typedef struct StageGenActor {
    u8 pad_00[0x50];
    Vec3f pos;
} StageGenActor;

typedef struct StageGenBounds {
    s32 max_x;
    s32 min_x;
    s32 max_y;
    s32 min_y;
    s32 max_z;
    s32 min_z;
} StageGenBounds;

typedef struct StageGeneratorThetaStageGenFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *first_child;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_1C[8];
    u8 fog_r;
    u8 fog_g;
    u8 fog_b;
    u8 fog_a;
    u8 pad_28[0x10];
    s32 matrix_phys;
    s32 dl_phys;
    s32 env_param;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[4];
    Vec3f scale;
    u8 pad_74[4];
    void *owner;
} StageGeneratorThetaStageGenFigure;

typedef struct StageGenParticle {
    s16 cur_x[2];
    s16 base_x[2];
    s16 cur_y[2];
    s16 vel_x[2];
    s16 vel_y[2];
    s16 angle[2];
    s32 active;
} StageGenParticle;

typedef struct StageGenWeatherObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageGenStateSlot states[3];
    s16 state_depth;
    StageGenCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageGeneratorThetaStageGenFigure *figure;
    s16 state_index;
    s16 timer;
    void *extra_obj;
    u32 reserved_30;
    StageGenParticle *particles;
    StageGenGfxPool *vtx_pool;
    StageGenGfxPool *dl_pool;
    f32 alpha;
    f32 fade_step;
    s32 fade_flag;
    s32 prev_yaw;
} StageGenWeatherObj;

typedef struct StageTileCellEntry {
    u32 dl_offset;
    u16 cell_04;
    u16 cell_06;
    u16 cell_08;
    u16 cell_0A;
} StageTileCellEntry;

typedef struct StageTileMapData {
    StageTileCellEntry *cells;
    s16 count_x;
    s16 count_y;
    s16 count_z;
    s16 pad_0A;
    Vec3f origin;
    Vec3f step;
} StageTileMapData;

typedef struct StageTileStageDesc {
    u32 words[4];
} StageTileStageDesc;

typedef struct StageTileGridDesc {
    StageTileMapData *map_data;
    void *asset_data;
    u8 mode;
    u8 pad_09[3];
} StageTileGridDesc;

typedef struct StageTileSlot {
    StageTileMapData *map_data;
    s16 grid_x;
    s16 grid_y;
    s16 grid_z;
    s16 slot_index;
    Vec3f world_pos;
    s16 active;
    u16 cell_04;
    u16 cell_06;
    u16 cell_08;
    u16 cell_0A;
    u16 pad_22;
    StageGeneratorThetaStageGenFigure *figure;
    void *child_obj;
    u8 tail_pad[0x28];
} StageTileSlot;

typedef struct StageGenTileObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageGenStateSlot states[3];
    s16 state_depth;
    StageGenCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    s32 work_param;
    s16 state_index;
    s16 timer;
    void *extra_obj;
    u32 reserved_30;
    StageTileStageDesc *stage_desc;
    StageTileGridDesc *grid_desc;
    s16 grid_w;
    s16 grid_h;
    s16 grid_d;
    s16 pad_42;
    Vec3f cell_size;
    u32 reserved_50[3];
    StageGenCallback saved_callback;
} StageGenTileObj;

typedef struct StageGenCounter {
    u8 pad_00[0x14];
    s32 active_count;
} StageGenCounter;

#endif /* STAGE_GENERATOR_THETA_H */
