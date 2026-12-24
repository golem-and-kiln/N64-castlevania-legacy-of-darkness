#ifndef GFX_RENDER_PIPELINE_ETA_H
#define GFX_RENDER_PIPELINE_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Particle trail RGBA colors */
#define GFX_RGBA_TRAIL_PRIMARY   ((s32)0xFF8000FFU)
#define GFX_RGBA_TRAIL_SECONDARY ((s32)(0x80000000U | 0xFFU))

/* Two-byte slot in the render object's state stack */
typedef struct GfxStateSlot {
    u8 step;
    u8 handler_id;
} GfxStateSlot;

typedef void (*GfxStateHandler)(void *node);

/* Lookup table entry cleared on render teardown */
typedef struct RenderPipelineEtaGfxLookupEntry {
    u8 pad_00[0x08];
    u16 flags;
    u8 pad_0A[0x12];
} RenderPipelineEtaGfxLookupEntry;

/* Global render work flags block */
typedef struct GfxWorkFlags {
    u8 pad_00[0x130];
    u16 flags;
} GfxWorkFlags;

/* Global camera/focus position block */
typedef struct GfxCamTarget {
    u8 pad_00[0x50];
    Vec3f pos;
} GfxCamTarget;

/* Trailing VFX descriptor attached to projectile state */
typedef struct GfxTrailVfx {
    u16 type;
    u16 active;
    u16 pad_04;
    s16 range_scaled;
    u16 pad_08;
    u16 flags;
    u8 pad_0C[0x54];
    f32 duration;
} GfxTrailVfx;

/* Secondary VFX controller attached to render node */
typedef struct GfxVfxState {
    u8 pad_00[0x60];
    u8 mode;
    u8 pad_61[0x02];
    u8 sub_state;
    u8 param_64;
    u8 param_65;
    u8 timer_66;
    u8 timer_67;
    u16 flags;
} GfxVfxState;

/* Dynamically allocated projectile model/VFX instance (0x210 bytes) */
typedef struct GfxProjModel {
    u8 pad_00[0x3C];
    u32 dlist_offset;
    s32 bank_data;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x1C];
    u8 vfx_slot[0x198];
} GfxProjModel;

/* Projectile physics and collision tracking body (0xB0 bytes) */
typedef struct GfxProjBody {
    u16 flags_00;
    u16 flags_02;
    s16 speed_scale_idx;
    s16 kind_06;
    s16 kind_08;
    u16 pad_0A;
    u32 resolve_flags;
    u32 resolve_data[8];
    u8 pad_30[0x08];
    s16 frames;
    s16 total_frames;
    Vec3f pos;
    Vec3f target_pos;
    Vec3f vel;
    u8 pad_60[0x04];
    f32 gravity;
    u8 pad_68[0x04];
    s16 spin_angle;
    u16 pad_6E;
    s16 step_count;
    s16 hit_surface;
    Vec3f trail_a;
    Vec3f trail_b;
    Vec3f trail_c;
    Vec3f hit_pos;
    Vec3f hit_normal;
} GfxProjBody;

/* Full projectile state block (0xB8 bytes) */
typedef struct GfxProjState {
    u32 header_00;
    GfxTrailVfx *vfx;
    GfxProjBody body;
} GfxProjState;

/* Render node context passed across projectile callbacks */
typedef struct RenderPipelineEtaGfxRenderNode {
    u16 type_id;
    u16 flags;
    u32 attributes;
    GfxStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *node);
    u8 pad_14[0x08];
    GfxVfxState *vfx_state;
    void *pad_20;
    GfxProjModel *model;
    u8 pad_28[0x0C];
    GfxProjState *proj_state;
    u8 pad_38[0x18];
    s32 init_param;
} RenderPipelineEtaGfxRenderNode;

/* Local transform matrix/euler scratch block (0x40 bytes) */
typedef struct GfxTransformWork {
    f32 data[8];
    Vec3f rot;
    f32 tail[5];
} GfxTransformWork;

/* Target actor hierarchy node used to find lock-on point */
typedef struct GfxHierarchyNode {
    u8 pad_00[0x10];
    struct GfxHierarchyNode *next_sibling;
    struct GfxHierarchyNode *first_child;
    u8 pad_18[0x38];
    Vec3f pos;
    u16 pad_5C;
    u16 yaw;
    u8 pad_60[0x48];
    Vec3f aim_pos;
} GfxHierarchyNode;

/* Secondary range sub-record on target actor state */
typedef struct GfxRangeSpec {
    u8 pad_00[0x08];
    f32 dist;
} GfxRangeSpec;

/* Target actor state referenced from game state */
typedef struct GfxTargetState {
    u8 pad_00[0x0E];
    u16 flags;
    u8 pad_10[0x1C];
    f32 vel_x;
    u8 pad_30[0x04];
    f32 vel_z;
    u8 pad_38[0x04];
    f32 gravity;
    u8 pad_40[0x110];
    GfxRangeSpec *range_spec;
    u8 pad_154[0x120];
    f32 height;
} GfxTargetState;

/* Partial mirror of global game state for typed pointer access */
typedef struct RenderPipelineEtaGfxGameStateView {
    u8 pad_0000[0x2876];
    s16 speed_tier;
    u8 pad_2878[0xE8];
    GfxHierarchyNode *target_node;
    u32 pad_2964;
    GfxTargetState *target_state;
    u8 pad_296C[0x1AC];
    s32 bank_data;
    u8 pad_2B1C[0x4A];
    s16 proj_kind;
} RenderPipelineEtaGfxGameStateView;

/* Raycast collision output buffer */
typedef struct GfxRayHitInfo {
    u32 flags;
    u16 *surface_ptr;
    u8 pad_08[0x0C];
    Vec3f normal_primary;
    Vec3f normal_alt;
    u8 pad_2C[0x14];
    Vec3f hit_pos;
    u8 pad_4C[0x78];
    u32 extra_flags;
    u16 *extra_surface_ptr;
    u8 pad_CC[0x38];
    u8 sprite_ctx[0x90];
} GfxRayHitInfo;

/* Sprite spawn template descriptor (0x28 bytes) */
typedef struct GfxSpriteSpawnDesc {
    u32 flags;
    u32 words[9];
} GfxSpriteSpawnDesc;

/* Surface owner descriptor referenced by collision planes */
typedef struct GfxPlaneOwner {
    u8 pad_00[0x2B];
    u8 tag_base;
} GfxPlaneOwner;

/* Input collision surface entry (0x64 bytes) */
typedef struct GfxSourcePlane {
    Vec3f pos;
    u8 pad_0C[0x0C];
    f32 dist;
    u8 pad_1C[0x28];
    GfxPlaneOwner *owner;
    Vec3f normal;
    u8 pad_54[0x04];
    void *payload;
    s16 rot_flag;
    u16 pad_5E;
    s16 active;
    u16 pad_62;
} GfxSourcePlane;

/* Paired collision surface group container */
typedef struct GfxMechCollider {
    u8 pad_000[0x230];
    GfxSourcePlane group_a[6];
    u8 pad_488[0x04];
    GfxSourcePlane group_b[6];
} GfxMechCollider;

/* Output collision plane entry (0x60 bytes) */
typedef struct GfxPlaneEntry {
    u16 *tag_ptr;
    u32 pad_04;
    f32 dist;
    void *payload;
    Vec3f normal;
    f32 plane_d;
    u8 copy_buf[0x10];
    u8 pad_30[0x0C];
    Vec3f point;
    u16 tag_id;
    u8 pad_4A[0x12];
    GfxPlaneOwner *owner;
} GfxPlaneEntry;

/* Half-buffer of 3 planes (0x12C bytes) */
typedef struct GfxMechPlaneSet {
    u32 flags[3];
    GfxPlaneEntry planes[3];
} GfxMechPlaneSet;

/* Full mech plane buffer (0x258 bytes) */
typedef struct GfxMechPlaneBuffer {
    GfxMechPlaneSet sets[2];
} GfxMechPlaneBuffer;

/* Half-buffer of 2 enemy collision planes (0xC4 bytes) */
typedef struct GfxEnemyPlaneSet {
    u32 flags;
    GfxPlaneEntry planes[2];
} GfxEnemyPlaneSet;

/* Full enemy plane buffer (0x188 bytes) */
typedef struct GfxEnemyPlaneBuffer {
    GfxEnemyPlaneSet sets[2];
} GfxEnemyPlaneBuffer;

#endif /* GFX_RENDER_PIPELINE_ETA_H */
