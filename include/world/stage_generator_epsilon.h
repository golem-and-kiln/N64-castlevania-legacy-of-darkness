#ifndef WORLD_STAGE_GENERATOR_EPSILON_H
#define WORLD_STAGE_GENERATOR_EPSILON_H

#include "common.h"

/* Single 64-bit RDP/RSP display list command word pair */
typedef struct WorldGenGfxCmd {
    u32 hi;
    u32 lo;
} WorldGenGfxCmd;

/* Per-frame display list buffer table allocated for a world texture layer */
typedef struct WorldGenDisplayListBlock {
    u32 header;
    WorldGenGfxCmd *slots[1];
} WorldGenDisplayListBlock;

/* Source descriptor used to initialize a world texture layer */
typedef struct WorldGenTexDesc {
    u32 display_list_addr;
    u32 reserved_04;
    u32 texture_addr;
    u32 tlut_addr;
    u8 reserved_10[16];
    u8 tile_mode[2];
    u8 tex_size_s;
    u8 tex_size_t;
    u8 tile_shift_s[2];
    u8 tile_shift_t[2];
} WorldGenTexDesc;

/* Runtime state for a dynamic world texture/combiner display list */
typedef struct WorldGenTexLayer {
    WorldGenDisplayListBlock *dl_block;
    u32 display_list_addr;
    u32 texture_addr;
    u32 tlut_addr;
    u8 tile_mode[2];
    u8 tex_size_s;
    u8 tex_size_t;
    u8 tile_shift_s[2];
    u8 tile_shift_t[2];
    f32 tile_uls[2];
    f32 tile_ult[2];
    u8 prim_r;
    u8 prim_g;
    u8 prim_b;
    u8 combine_type;
    s16 prim_alpha;
    s16 env_alpha;
} WorldGenTexLayer;

#endif /* WORLD_STAGE_GENERATOR_EPSILON_H */
