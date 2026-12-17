#ifndef GFX_RENDER_PIPELINE_THETA_H
#define GFX_RENDER_PIPELINE_THETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Collision query flag bits */
#define GFX_COL_FLAG_FLOOR_HIT       0x00000800U
#define GFX_COL_FLAG_HAS_OBJ         0x00002000U
#define GFX_COL_FLAG_WALL_HIT        0x00008000U
#define GFX_COL_FLAG_FLOOR_MODE      0x02000000U
#define GFX_COL_FLAG_RAY_MODE        0x04000000U
#define GFX_COL_FLAG_EXTRA_MODE      0x10000000U
#define GFX_COL_FLAG_VALID           0x20000000U
#define GFX_COL_FLAG_BLOCKED         0x80000000U

/* Surface sound & friction table bounds */
#define GFX_SURFACE_CODE_MIN         0x0F
#define GFX_SURFACE_CODE_MAX         0x21
#define GFX_SURFACE_TABLE_COLS       19
#define GFX_SURFACE_FOOTSTEP_ALT_A   0x28E
#define GFX_SURFACE_FOOTSTEP_ALT_B   0x28F

/* Surface material descriptor attached to collision hits */
typedef struct GfxCollisionSurface {
    u8 reserved_00[0x2B];
    u8 surface_type;
} GfxCollisionSurface;

/* Single collision hit entry produced by world/enemy ray & sphere queries */
typedef struct GfxCollisionHitEntry {
    Vec3f pos;
    u8 reserved_0C[0x0C];
    f32 distance;
    u32 reserved_1C;
    Vec3f tangent_dir;
    u8 reserved_2C[0x18];
    GfxCollisionSurface *surface;
    Vec3f normal;
    u32 reserved_54;
    void *hit_obj;
    s16 transform_id;
    s16 extra_flag;
    s16 active;
    s16 pad_62;
} GfxCollisionHitEntry;

/* One side of a broadphase collision result (6 entries per side) */
typedef struct GfxCollisionResultSide {
    GfxCollisionHitEntry entries[6];
    u32 reserved_tail;
} GfxCollisionResultSide;

/* Broadphase collision result container returned by spatial query helpers */
typedef struct GfxCollisionQueryResult {
    u8 header[0x230];
    GfxCollisionResultSide sides[2];
} GfxCollisionQueryResult;

/* Output plane/surface record for a single collision hit slot */
typedef struct GfxCollisionSlot {
    u16 *surface_id_ptr;
    u32 reserved_04;
    f32 distance;
    void *hit_obj;
    Vec4f plane_a;
    Vec4f plane_b;
    u8 reserved_30[0x0C];
    Vec3f hit_pos;
    u16 surface_id;
    u8 reserved_4A[0x12];
    GfxCollisionSurface *surface;
} GfxCollisionSlot;

/* Two-slot collision half (primary and secondary hits) */
typedef struct GfxCollisionHalf {
    u32 flags;
    GfxCollisionSlot slots[2];
} GfxCollisionHalf;

/* Full 0x188-byte collision query output structure */
typedef struct GfxCollisionQuery {
    GfxCollisionHalf halves[2];
} GfxCollisionQuery;

/* Compact 0x1C-byte ground/surface probe summary */
typedef struct GfxCollisionSummary {
    u32 flags;
    u16 *primary_surface_id_ptr;
    void *primary_hit_obj;
    f32 primary_distance;
    u16 *secondary_surface_id_ptr;
    void *secondary_hit_obj;
    f32 secondary_distance;
} GfxCollisionSummary;

/* Stage-indexed fallback surface entry (stride 4 bytes) */
typedef struct GfxSurfaceFallbackEntry {
    s16 surface_code;
    s16 pad_02;
} GfxSurfaceFallbackEntry;

/* Row of 3x19 sound IDs per movement mode and normalized surface index */
typedef struct GfxSurfaceSoundRow {
    s16 primary[GFX_SURFACE_TABLE_COLS];
    s16 secondary[GFX_SURFACE_TABLE_COLS];
    s16 tertiary[GFX_SURFACE_TABLE_COLS];
} GfxSurfaceSoundRow;

typedef void (*GfxNodeStateHandler)(void *node);

STATIC_ASSERT(sizeof(GfxSurfaceFallbackEntry) == 4, "GfxSurfaceFallbackEntry must be 4 bytes");
STATIC_ASSERT(sizeof(GfxSurfaceSoundRow) == 0x72, "GfxSurfaceSoundRow must be 0x72 bytes");

#endif /* GFX_RENDER_PIPELINE_THETA_H */
