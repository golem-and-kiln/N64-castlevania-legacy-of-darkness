#ifndef ENEMY_AI_CORE_GAMMA_H
#define ENEMY_AI_CORE_GAMMA_H

#include "common.h"
#include "types/cvl_math.h"

#define ENEMY_COL_EPSILON 0.00100000005f

typedef struct EnemyColTransformInput {
    s16 origin[3];
    s16 pad_06;
    s16 yaw;
} EnemyColTransformInput;

typedef struct EnemyColWall {
    u8 header[0x10];
    s16 verts[4][3];
    s16 vertex_count;
    u8 pad_2A[0x0E];
    u8 tri_indices[2][4];
} EnemyColWall;

typedef struct EnemyColBounds {
    f32 bounds[2][3];
} EnemyColBounds;

typedef struct EnemyColCtx {
    void *target_obj;
    s32 sweep_flags;
    s32 active_slot;
    u8 pad_0C[8];
    f32 base_pos[3];
    f32 move_delta[3];
    f32 end_pos[3];
    f32 local_start[3];
    f32 local_delta[3];
    f32 local_end[3];
    u8 pad_5C[0x48];
    f32 prev_pos[3];
    u8 pad_B0[0xA0];
    f32 bbox_min[3];
    f32 bbox_max[3];
    u8 pad_168[4];
    f32 top_start[3];
    f32 top_end[3];
    f32 bot_start[3];
    f32 bot_end[3];
    f32 height_span;
    f32 top_offset;
    f32 bot_offset;
    f32 local_top_start[3];
    f32 local_top_end[3];
    f32 local_bot_start[3];
    f32 local_bot_end[3];
    u8 pad_1D8[0x0C];
    f32 mat_fwd[3][3];
    f32 mat_inv[3][3];
    s32 floor_hit_count;
    u8 pad_230[0x60];
    s16 floor_entry_count;
    u8 pad_292[0x1F6];
    s32 wall_hit_count;
    u8 pad_48C[0x60];
    s16 wall_entry_count;
    u8 pad_4EE[0x1FA];
    s32 state_a;
    s32 state_b;
    s32 state_c;
} EnemyColCtx;

#endif /* ENEMY_AI_CORE_GAMMA_H */
