#ifndef ENEMY_AI_CORE_ALPHA_H
#define ENEMY_AI_CORE_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Transform and mesh-index anchor used for collision queries (0x28 bytes) */
typedef struct EnemyColAnchor {
    s16 pos[3];         /* 0x00 */
    Vec3s rot;          /* 0x06 */
    f32 bounds_min_x;   /* 0x0C */
    f32 bounds_min_y;   /* 0x10 */
    f32 bounds_min_z;   /* 0x14 */
    f32 bounds_max_x;   /* 0x18 */
    f32 bounds_max_y;   /* 0x1C */
    f32 bounds_max_z;   /* 0x20 */
    s16 group_id;       /* 0x24 */
    s16 flag;           /* 0x26 */
} EnemyColAnchor;

/* Collision triangle / quad surface primitive (0x40 bytes) */
typedef struct EnemyColTri {
    f32 plane[4];       /* 0x00 */
    s16 v0[3];          /* 0x10 */
    s16 v1[3];          /* 0x16 */
    s16 v2[3];          /* 0x1C */
    s16 v3[3];          /* 0x22 */
    s16 vertex_count;   /* 0x28 */
    u8 side_flag;       /* 0x2A */
    u8 surface_flag;    /* 0x2B */
    u8 pad_2C[4];       /* 0x2C */
    s16 min_x;          /* 0x30 */
    s16 max_x;          /* 0x32 */
    s16 min_z;          /* 0x34 */
    s16 max_z;          /* 0x36 */
    u8 pad_38[8];       /* 0x38 */
} EnemyColTri;

/* Triangle array descriptor for a collision mesh layer */
typedef struct EnemyColTriGroup {
    u8 pad_00[24];      /* 0x00 */
    EnemyColTri *tris;  /* 0x18 */
    s16 visited_bytes;  /* 0x1C */
    s16 pad_1E;         /* 0x1E */
} EnemyColTriGroup;

/* Pair of collision layers and bounding box for a mesh group (0x30 bytes) */
typedef struct EnemyColMeshGroup {
    EnemyColTriGroup *layer0_group; /* 0x00 */
    s32 pad_04;                     /* 0x04 */
    EnemyColTriGroup *layer1_group; /* 0x08 */
    void *layer0_bsp;               /* 0x0C */
    s32 pad_10;                     /* 0x10 */
    void *layer1_bsp;               /* 0x14 */
    Vec3f bounds_min;               /* 0x18 */
    Vec3f bounds_max;               /* 0x24 */
} EnemyColMeshGroup;

/* Collision override block for rotated model parts */
typedef struct EnemyColOverrideBlock {
    u8 pad_00[108];                 /* 0x00 */
    EnemyColMeshGroup mesh_group;   /* 0x6C */
    EnemyColAnchor anchor;          /* 0x9C */
} EnemyColOverrideBlock;

/* Mapping entry from active object index to its override block (0x08 bytes) */
typedef struct EnemyColEntryPair {
    s32 obj_index;                  /* 0x00 */
    EnemyColOverrideBlock *block;   /* 0x04 */
} EnemyColEntryPair;

/* Single collision contact record (0x64 bytes) */
typedef struct EnemyColHit {
    f32 hit_pos[3];     /* 0x00 */
    f32 normal[3];      /* 0x0C */
    f32 dist;           /* 0x18 */
    u8 pad_1C[40];      /* 0x1C */
    EnemyColTri *tri;   /* 0x44 */
    u8 tri_plane[16];   /* 0x48 */
    s32 query_flag;     /* 0x58 */
    s16 rot_y;          /* 0x5C */
    s16 pad_5E;         /* 0x5E */
    s16 valid;          /* 0x60 */
    s16 pad_62;         /* 0x62 */
} EnemyColHit;

/* Active collision query context */
typedef struct EnemyColQueryCtx {
    EnemyColAnchor *anchor;         /* 0x00 */
    EnemyColMeshGroup *mesh_groups; /* 0x04 */
    s32 query_flag;                 /* 0x08 */
    void *cur_object;               /* 0x0C */
    s32 cur_object_index;           /* 0x10 */
    f32 query_pos[3];               /* 0x14 */
    u8 pad_20[60];                  /* 0x20 */
    f32 box_min[3];                 /* 0x5C */
    f32 box_max[3];                 /* 0x68 */
    f32 local_pos[3];               /* 0x74 */
    u8 pad_80[232];                 /* 0x80 */
    EnemyColTri *cur_tris;          /* 0x168 */
    u8 pad_16C[120];                /* 0x16C */
    f32 rot_mtx[9];                 /* 0x1E4 */
    f32 inv_rot_mtx[9];             /* 0x208 */
    s32 primary_hit_count;          /* 0x22C */
    EnemyColHit hits_a[6];          /* 0x230 */
    s32 alt_hit_count;              /* 0x488 */
    EnemyColHit hits_b[6];          /* 0x48C */
    s32 layer_mask;                 /* 0x6E4 */
    s32 tri_tests_total;            /* 0x6E8 */
    s32 tri_tests_type3;            /* 0x6EC */
    s32 tri_tests_other;            /* 0x6F0 */
} EnemyColQueryCtx;

/* Spatial BSP node used for both mesh-group and triangle queries (0x08 bytes) */
typedef struct EnemyColBspNode {
    s16 axis;
    s16 count_or_split;
    union {
        s16 *indices;
        struct {
            s16 left;
            s16 right;
        } children;
    } payload;
} EnemyColBspNode;

/* Spatial quad/k-d tree container for static collision meshes */
typedef struct EnemyColQuadTree {
    s32 visited_bytes;          /* 0x00 */
    EnemyColAnchor *anchors;    /* 0x04 */
    Vec3f bounds_min;           /* 0x08 */
    Vec3f bounds_max;           /* 0x14 */
} EnemyColQuadTree;

/* 4-byte mesh ID lookup entry */
typedef struct EnemyColIdEntry {
    u16 reserved;   /* 0x00 */
    u16 group_id;   /* 0x02 */
} EnemyColIdEntry;

/* Global world collision descriptor */
typedef struct EnemyColWorld {
    s32 pad_00;                     /* 0x00 */
    s32 mesh_groups;                /* 0x04 */
    s32 pad_08;                     /* 0x08 */
    EnemyColIdEntry *id_map;        /* 0x0C */
    EnemyColQuadTree *trees[4];     /* 0x10 */
    s32 extra_count;                /* 0x20 */
    EnemyColQuadTree **extra_trees; /* 0x24 */
    s32 tree_params[4];             /* 0x28 */
    s32 *extra_params;              /* 0x38 */
} EnemyColWorld;

/* Scene model collision data reference */
typedef struct EnemyColModelData {
    u8 pad_00[32];  /* 0x00 */
    u16 mesh_id;    /* 0x20 */
} EnemyColModelData;

/* Hierarchical model node carrying transform and collision mesh reference */
typedef struct EnemyColModelNode {
    s16 flags;                              /* 0x00 */
    u16 flags2;                             /* 0x02 */
    u8 pad_04[12];                          /* 0x04 */
    struct EnemyColModelNode *next_sibling; /* 0x10 */
    struct EnemyColModelNode *first_child;  /* 0x14 */
    u8 pad_18[56];                          /* 0x18 */
    Vec3f pos;                              /* 0x50 */
    Vec3s rot;                              /* 0x5C */
    s16 pad_62;                             /* 0x62 */
    u8 pad_64[16];                          /* 0x64 */
    EnemyColModelData *data;                /* 0x74 */
    f32 matrix[16];                         /* 0x78 */
} EnemyColModelNode;

/* Active world object header referencing a collision model hierarchy */
typedef struct EnemyColObjHeader {
    s16 kind_id;                    /* 0x00 */
    u8 pad_02[34];                  /* 0x02 */
    EnemyColModelNode *model_root;  /* 0x24 */
} EnemyColObjHeader;

/* Intrusive linked list node of active collision objects */
typedef struct EnemyColActiveNode {
    struct EnemyColActiveNode *next;    /* 0x00 */
    EnemyColObjHeader *obj;             /* 0x04 */
} EnemyColActiveNode;

#endif /* ENEMY_AI_CORE_ALPHA_H */
