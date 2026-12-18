#ifndef ENEMY_AI_CORE_CORE_H
#define ENEMY_AI_CORE_CORE_H

#include "common.h"

/* Axis-aligned bounding box: bounds[0] = min, bounds[1] = max */
typedef struct EnemyAabb {
    f32 bounds[2][3];
} EnemyAabb;

/* BSP tree node for collision primitive acceleration */
typedef struct EnemyBspNode {
    s16 axis;
    s16 value;
    union {
        s16 *prim_indices;
        s16 children[2];
    } data;
} EnemyBspNode;

/* Map collision primitive (triangle or quad) */
typedef struct EnemyColPrim {
    f32 normal[3];
    f32 plane_d;
    s16 verts[4][3];
    s16 vert_count;
    u8 hit_slot;
    u8 surface_type;
    s16 min_y;
    s16 max_y;
    s16 min_x;
    s16 max_x;
    s16 min_z;
    s16 max_z;
    u8 pad_38[8];
} EnemyColPrim;

/* Map collider object transform */
typedef struct EnemyMapObject {
    s16 pos[3];
    s16 pad_06;
    s16 yaw;
} EnemyMapObject;

/* Collision raycast hit slot */
typedef struct EnemyHitSlot {
    f32 hit_pos[3];
    f32 hit_delta[3];
    f32 pad_18;
    f32 dist_sq;
    u8 pad_20[0x24];
    EnemyColPrim *prim;
    f32 prim_plane[4];
    void *obj_ref;
    s16 obj_yaw;
    s16 pad_5E;
    s16 valid;
    s16 pad_62;
} EnemyHitSlot;

/* Ray/segment collision trace context */
typedef struct EnemyTraceContext {
    EnemyMapObject *cur_object;
    s32 query_flags;
    void *cur_obj_ref;
    u8 pad_00C[8];
    f32 world_start[3];
    f32 world_delta[3];
    f32 world_end[3];
    f32 local_start[3];
    f32 local_delta[3];
    f32 local_end[3];
    f32 clip_min[3];
    f32 clip_max[3];
    u8 pad_074[0x30];
    f32 saved_world_start[3];
    f32 saved_local_start[3];
    u8 pad_0BC[0x7C];
    f32 world_bounds_min[3];
    f32 world_bounds_max[3];
    f32 local_bounds_min[3];
    f32 local_bounds_max[3];
    EnemyColPrim *prims;
    u8 pad_16C[0x78];
    f32 rot_mtx[3][3];
    f32 inv_rot_mtx[3][3];
    s32 hit_group0_flag;
    EnemyHitSlot hits_primary[6];
    s32 hit_group1_flag;
    EnemyHitSlot hits_secondary[6];
    void *user_data;
    s32 total_prim_tests;
    s32 tri_tests;
    s32 quad_tests;
} EnemyTraceContext;

#endif /* ENEMY_AI_CORE_CORE_H */
