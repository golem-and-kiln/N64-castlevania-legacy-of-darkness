#ifndef ENEMY_AI_CORE_ZETA_H
#define ENEMY_AI_CORE_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Input probe with world-space integer origin and heading angle for local collision transform */
typedef struct EnemyBoundsProbe {
    Vec3s origin;
    s16 pad_06;
    s16 angle;
    s16 pad_0A;
} EnemyBoundsProbe;

/* Dynamic collision query context updated by EnemyCore_Math_0061 */
typedef struct EnemyAiCoreEnemyColQueryCtx {
    void *probe;
    s32 pad_04;
    s32 query_param;
    u8 pad_0C[0xC8];
    Vec3f center_ref;
    f32 radius;
    f32 pad_E4;
    Vec3f local_pos;
    u8 pad_F4[0x28];
    Vec3f min_bounds;
    Vec3f max_bounds;
    u8 pad_134[0x6C];
    f32 height_top;
    f32 height_bottom;
    u8 pad_1A8[0x3C];
    f32 forward_mat[9];
    f32 inverse_mat[9];
} EnemyAiCoreEnemyColQueryCtx;

/* Stage collision data header relocated during initialization */
typedef struct EnemyColSceneHeader {
    s32 sector_count;
    u32 sectors_addr;
    u32 reserved_08;
    u32 data_0C_addr;
    u32 mesh_a_addr;
    u32 mesh_b_addr;
    u32 mesh_c_addr;
    u32 mesh_d_addr;
    s32 extra_count;
    u32 extra_meshes_addr;
    u32 bsp_a_addr;
    u32 bsp_b_addr;
    u32 bsp_c_addr;
    u32 bsp_d_addr;
    u32 extra_bsps_addr;
} EnemyColSceneHeader;

/* Sector entry containing three geometry group addresses and three BSP tree addresses */
typedef struct EnemyColSector {
    u32 group_addrs[3];
    u32 bsp_addrs[3];
    u8 pad_18[0x18];
} EnemyColSector;

/* Geometry group holding a face array address and count */
typedef struct EnemyColGroup {
    u8 pad_00[0x18];
    u32 faces_addr;
    s16 face_count;
    s16 pad_1E;
} EnemyColGroup;

/* Collision face descriptor (64 bytes) */
typedef struct EnemyColFace {
    u8 pad_00[0x28];
    s16 vert_count;
    u8 pad_2A[0x16];
} EnemyColFace;

/* Collision BSP node (8 bytes): leaf when kind == -1, internal branch otherwise */
typedef struct EnemyBspNode {
    s16 kind;
    s16 pad_02;
    union {
        struct {
            s16 left;
            s16 right;
        } branch;
        u32 leaf_addr;
    } payload;
} EnemyBspNode;

/* Mesh descriptor relocated with a matching BSP tree */
typedef struct EnemyColMesh {
    u32 flags_00;
    u32 faces_addr;
} EnemyColMesh;

STATIC_ASSERT(sizeof(EnemyColSector) == 0x30, "EnemyColSector must be 48 bytes");
STATIC_ASSERT(sizeof(EnemyColFace) == 0x40, "EnemyColFace must be 64 bytes");
STATIC_ASSERT(sizeof(EnemyBspNode) == 8, "EnemyBspNode must be 8 bytes");

#endif /* ENEMY_AI_CORE_ZETA_H */
