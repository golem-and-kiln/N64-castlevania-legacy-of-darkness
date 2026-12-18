#ifndef ENEMY_AI_CORE_EPSILON_H
#define ENEMY_AI_CORE_EPSILON_H

#include "common.h"
#include "types/cvl_math.h"

/* Plane equation in world or local space */
typedef struct EnemyHitPlane {
    f32 a;
    f32 b;
    f32 c;
    f32 d;
} EnemyHitPlane;

/* Triangle edge vertex-index pair */
typedef struct EnemyTriEdge {
    s32 v0;
    s32 v1;
} EnemyTriEdge;

/* Collision polygon record (64 bytes) */
typedef struct EnemyCollisionPoly {
    Vec3f normal;
    f32 plane_d;
    Vec3s verts[4];
    s16 vert_count;
    u8 surface_type;
    u8 surface_flags;
    s16 min_y;
    s16 max_y;
    s16 min_x;
    s16 max_x;
    s16 min_z;
    s16 max_z;
    u8 tri0_indices[4];
    u8 tri1_indices[4];
} EnemyCollisionPoly;

/* Target object transform anchor attached to a collision query */
typedef struct EnemyCollisionTarget {
    Vec3s base_pos;
    s16 pad_06;
    s16 obj_id;
    s16 pad_0A;
} EnemyCollisionTarget;

/* Recorded cylinder-polygon contact entry (100 bytes) */
typedef struct EnemyCollisionHit {
    Vec3f world_pos;
    f32 reserved_0C[3];
    f32 dist;
    f32 reserved_1C;
    Vec3f world_normal;
    Vec3f local_normal;
    Vec3f local_pos;
    EnemyCollisionPoly *poly;
    Vec3f poly_normal;
    f32 poly_plane_d;
    void *owner;
    s16 obj_id;
    s16 is_edge_hit;
    s16 active;
    s16 pad_62;
} EnemyCollisionHit;

/* Cylinder collision query workspace */
typedef struct EnemyCollisionQuery {
    EnemyCollisionTarget *target;
    s32 query_mode;
    void *owner;
    u8 pad_0C[0xC8];
    Vec3f center;
    f32 radius;
    f32 radius_sq;
    Vec3f local_center;
    u8 pad_F4[0x10];
    Vec3f world_bounds[2];
    Vec3f local_bounds[2];
    f32 max_hit_dist;
    u8 pad_138[0x30];
    EnemyCollisionPoly *polys;
    u8 pad_16C[0x30];
    f32 height_range;
    f32 height_top;
    f32 height_bottom;
    u8 pad_1A8[0x3C];
    f32 xform[18];
    s32 primary_hit_count;
    EnemyCollisionHit primary_hits[2];
    u8 pad_2F8[0x190];
    s32 alt_hit_count;
    EnemyCollisionHit alt_hits[2];
    u8 pad_554[0x194];
    s32 tri_tests_total;
    s32 tri_tests_type3;
    s32 tri_tests_other;
} EnemyCollisionQuery;

#endif /* ENEMY_AI_CORE_EPSILON_H */
