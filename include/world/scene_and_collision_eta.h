#ifndef WORLD_SCENE_AND_COLLISION_ETA_H
#define WORLD_SCENE_AND_COLLISION_ETA_H

#include "common.h"
#include "types/cvl_math.h"

typedef struct WorldColColorPair {
    s32 primary;
    s32 secondary;
} WorldColColorPair;

typedef struct WorldColSpriteExtra {
    u8 pad_00[0x04];
    s16 step;
    u8 pad_06[0x06];
    void *target;
    Vec3f vel;
    u8 pad_1C[0x04];
    s16 kind;
    u8 rand_param;
    u8 color_index;
    Vec3f trail0;
    Vec3f trail1;
    Vec3f trail2;
} WorldColSpriteExtra;

typedef struct WorldColSpriteBody {
    u8 pad_00[0x1A];
    u8 color_a;
    u8 pad_1B[0x03];
    u8 color_b;
    u8 pad_1F[0x31];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f impact_scale;
} WorldColSpriteBody;

typedef struct WorldColSprite {
    u8 pad_00[0x0E];
    u16 age;
    u8 pad_10[0x0C];
    WorldColSpriteBody *body;
    u8 pad_20[0x3C];
    Vec3f scale;
} WorldColSprite;

typedef struct WorldColVfxContext {
    u8 pad_00[0x4A];
    u8 fade_flag;
    u8 stop_flag;
} WorldColVfxContext;

typedef struct WorldColEntity {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x4C];
    Vec3f pos;
    u8 pad_5C[0x4C];
    Vec3f alt_pos;
} WorldColEntity;

typedef struct WorldColRayResult {
    u32 flags;
    u8 pad_04[0x3C];
    Vec3f hit_pos;
    u8 pad_4C[0x13C];
} WorldColRayResult;

typedef struct WorldColSpriteSpawnCfg {
    u8 pad_00[0x02];
    s16 delay;
    s16 count;
    s16 scale_y;
    s16 scale_x;
    u16 flags;
    u8 pad_0C[0x54];
    f32 lifetime;
    u8 pad_64[0x38];
} WorldColSpriteSpawnCfg;

typedef struct WorldColNodeExtra {
    u8 pad_00[0x08];
    s32 flags;
    Vec3f pos;
    Vec3f vel;
    Vec3s rot;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2D[0x03];
    s32 param;
} WorldColNodeExtra;

typedef struct WorldColGfxCmd {
    u32 w0;
    u32 w1;
} WorldColGfxCmd;

typedef struct WorldColVtx {
    s16 ob[3];
    u16 flag;
    s16 tc[2];
    s8 n[3];
    u8 a;
} WorldColVtx;

typedef struct WorldColShardElem {
    Vec3s center;
    s16 pitch;
    s16 yaw;
    s16 speed;
    s16 pitch_vel;
    s16 yaw_vel;
    s16 vtx_dist[3];
    s16 vtx_dist_copy[3];
    s16 vtx_pitch[3];
    s16 vtx_yaw[3];
    u8 vtx_indices[3];
    u8 pad_2B;
} WorldColShardElem;

typedef struct WorldColVtxBufTable {
    u32 header;
    WorldColVtx *buffers[2];
} WorldColVtxBufTable;

typedef struct WorldColGameStateView {
    u8 pad_0000[0x570];
    u8 *segment_bases[16];
} WorldColGameStateView;

typedef struct WorldColChainNode {
    u8 pad_00[0x14];
    struct WorldColChainNode *parent;
    u8 pad_18[0x0C];
    struct WorldColChainNode *link;
    u8 pad_28[0x20];
    void *root_parent;
    void *owner;
} WorldColChainNode;

#endif /* WORLD_SCENE_AND_COLLISION_ETA_H */
