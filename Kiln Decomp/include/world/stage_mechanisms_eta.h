#ifndef WORLD_STAGE_MECHANISMS_ETA_H
#define WORLD_STAGE_MECHANISMS_ETA_H

#include "types/cvl_math.h"

/* Axis-aligned 16-bit integer bounding box */
typedef struct StageMechAabb16 {
    s16 min[3]; /* 0x00 */
    s16 max[3]; /* 0x06 */
} StageMechAabb16;

/* Vertex index triple for triangle edge classification */
typedef struct StageMechEdgeLookup {
    s32 vert_a; /* 0x00 */
    s32 vert_b; /* 0x04 */
    s32 vert_c; /* 0x08 */
} StageMechEdgeLookup;

/* Quad-to-triangle vertex index mapping row */
typedef struct StageMechTriVertRow {
    s32 verts[4]; /* 0x00 */
} StageMechTriVertRow;

/* Transformed collision polygon record (64 bytes) */
typedef struct StageMechTri {
    Vec3f normal;        /* 0x00 */
    f32 plane_d;         /* 0x0C */
    Vec3s verts[4];      /* 0x10 */
    s16 vert_count;      /* 0x28 */
    u8 group_id;         /* 0x2A */
    u8 flags;            /* 0x2B */
    s16 min_y;           /* 0x2C */
    s16 max_y;           /* 0x2E */
    s16 min_x;           /* 0x30 */
    s16 max_x;           /* 0x32 */
    s16 min_z;           /* 0x34 */
    s16 max_z;           /* 0x36 */
    u8 edge_verts[2][4]; /* 0x38 */
} StageMechTri;

/* Collision polygon group partitioned by surface orientation (32 bytes) */
typedef struct StageMechGroup {
    Vec3f min;          /* 0x00 */
    Vec3f max;          /* 0x0C */
    StageMechTri *tris; /* 0x18 */
    s16 tri_count;      /* 0x1C */
    u8 group_id;        /* 0x1E */
    u8 pad_1f;          /* 0x1F */
} StageMechGroup;

/* Transformed dynamic collision mesh container */
typedef struct StageMechCollider {
    StageMechTri *group_tris[3];      /* 0x00 */
    StageMechGroup groups[3];         /* 0x0C */
    StageMechGroup *active_groups[3]; /* 0x6C */
    void *reserved_78[3];             /* 0x78 */
    Vec3f total_min;                  /* 0x84 */
    Vec3f total_max;                  /* 0x90 */
    s16 param_00;                     /* 0x9C */
    s16 param_02;                     /* 0x9E */
    s16 param_04;                     /* 0xA0 */
    s16 zero_a2;                      /* 0xA2 */
    s16 zero_a4;                      /* 0xA4 */
    s16 zero_a6;                      /* 0xA6 */
    u8 reserved_a8[0x18];             /* 0xA8 */
    s16 param_24;                     /* 0xC0 */
    s16 active_flag;                  /* 0xC2 */
} StageMechCollider;

/* Source transform and metadata descriptor for dynamic collision mesh */
typedef struct StageMechSourceDesc {
    s16 param_00;          /* 0x00 */
    s16 param_02;          /* 0x02 */
    s16 param_04;          /* 0x04 */
    u8 transform_data[30]; /* 0x06 */
    s16 param_24;          /* 0x24 */
} StageMechSourceDesc;

STATIC_ASSERT(sizeof(StageMechAabb16) == 0x0C, "StageMechAabb16 size");
STATIC_ASSERT(sizeof(StageMechEdgeLookup) == 0x0C, "StageMechEdgeLookup size");
STATIC_ASSERT(sizeof(StageMechTriVertRow) == 0x10, "StageMechTriVertRow size");
STATIC_ASSERT(sizeof(StageMechTri) == 0x40, "StageMechTri size");
STATIC_ASSERT(sizeof(StageMechSourceDesc) == 0x26, "StageMechSourceDesc size");

#endif /* WORLD_STAGE_MECHANISMS_ETA_H */
