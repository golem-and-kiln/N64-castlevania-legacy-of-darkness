#ifndef GFX_EFFECTS_AND_PARTICLES_ETA_H
#define GFX_EFFECTS_AND_PARTICLES_ETA_H

#include "common.h"
#include "types/cvl_math.h"

/* Bitflags on VfxMotionState.flags_a4 (bytes 0xA4..0xA7, big-endian layout) */
#define VFX_FLAG_A4_PROBE_BIAS_MASK     0x01000000U
#define VFX_FLAG_A4_ALLOW_IDLE_STEP     0x02000000U
#define VFX_FLAG_A4_CEILING_HIT         0x04000000U
#define VFX_FLAG_A4_IDLE_FALLBACK       0x00080000U
#define VFX_FLAG_A4_SKIP_SPLASH_FX      0x00040000U
#define VFX_FLAG_A4_PROBE_HIGH          0x00100000U
#define VFX_FLAG_A4_SKIP_CEILING        0x00200000U
#define VFX_FLAG_A4_SKIP_FLOOR          0x00400000U
#define VFX_FLAG_A4_DISABLE_COLLISION   0x00800000U
#define VFX_FLAG_A4_CORNER_PUSH         0x40000000U

#define VFX_BOUNCE_SHIFT                15
#define VFX_BOUNCE_MASK                 0x7U

/* Bitflags on VfxMotionState.flags_a8 (bytes 0xA8..0xAB, big-endian layout) */
#define VFX_FLAG_A8_IN_WATER            0x00010000U
#define VFX_FLAG_A8_NO_SNAP_XZ          0x00020000U
#define VFX_FLAG_A8_ON_GROUND           0x00040000U
#define VFX_FLAG_A8_SNAP_GROUND_FLAG    0x00080000U
#define VFX_FLAG_A8_FORCE_AIRBORNE      0x00200000U
#define VFX_FLAG_A8_COLLISION_DISABLED  0x80000000U

#define VFX_FLAG_A8_STEP_CLIMB          0x00001000U
#define VFX_FLAG_A8_STEP_CLIMB_MASK     0x0000F000U
#define VFX_FLAG_A8_WALL_PROBE_A        0x00002000U
#define VFX_FLAG_A8_WALL_PROBE_B        0x00004000U
#define VFX_FLAG_A8_NO_STEP_UP          0x00008000U
#define VFX_FLAG_A8_CLEAR_RISE_MASK     0x0000C000U
#define VFX_FLAG_A8_FREE_MOTION         0x00000020U
#define VFX_FLAG_A8_WATER_ENABLE        0x00000100U

#define VFX_FLAG_A8_WALL_QUAD_2         0x04000000U
#define VFX_FLAG_A8_WALL_HIT            0x08000000U
#define VFX_FLAG_A8_WALL_OUT_OF_ARC     0x10000000U
#define VFX_FLAG_A8_WALL_CORNER         0x20000000U
#define VFX_FLAG_A8_WALL_PUSHED         0x40000000U
#define VFX_FLAG_A8_WALL_RESET_MASK     0x78000000U

#define VFX_FLAG_A8_CEILING_PROBE_DONE  0x00000002U
#define VFX_FLAG_A8_WALL_PROBE_DONE     0x00000004U
#define VFX_FLAG_A8_FLOOR_PROBE_DONE    0x00000008U
#define VFX_FLAG_A8_CEILING_STOP        0x00000020U
#define VFX_FLAG_A8_WALL_STUCK          0x00000080U
#define VFX_FLAG_A8_RESET_PROBE_MASK    0x000E002AU

#define VFX_RAY_HIT_FLOOR               0x20000000U
#define VFX_RAY_HIT_CEILING_MASK        0x30000000U
#define VFX_RAY_VALID_MASK              0x80000000U
#define VFX_RAY_WALL_HIT                0x00008000U
#define VFX_RAY_WALL_SECONDARY          0x00000800U
#define VFX_RAY_COLLIDER_PRIMARY        0x00002000U
#define VFX_RAY_COLLIDER_SECONDARY      0x00000200U

typedef struct VfxTransformState {
    u8 pad_00[0x50];
    Vec3f pos;
    u8 pad_5C[0x0C];
    Vec3f scale;
} VfxTransformState;

typedef struct VfxTreeNode {
    s16 kind;
    u8 pad_02[0x12];
    struct VfxTreeNode *first_child;
    u8 pad_18[0x28];
    Vec3f *override_pos;
    u8 pad_44[0x1C];
    s32 flags;
    u8 pad_64[0x44];
    Vec3f target_pos;
} VfxTreeNode;

typedef struct VfxActorContext {
    u8 pad_00[0x24];
    VfxTransformState *transform;
    u8 pad_28[0x0C];
    s32 *actor_flags;
} VfxActorContext;

typedef struct VfxTreeActorContext {
    u8 pad_00[0x24];
    VfxTreeNode *root_node;
} VfxTreeActorContext;

typedef struct VfxMotionState {
    u8 pad_00[0x94];
    Vec3f vel;
    u32 pad_A0;
    u32 flags_a4;
    u32 flags_a8;
    void *surface_ctrl;
    s16 wall_angle;
    s16 wall_angle_secondary;
    u16 floor_attr;
    s16 wall_contact_frames;
    f32 floor_normal_y;
    f32 water_height;
    f32 probe_dist;
    f32 slope_slide_scale;
    f32 radius;
    f32 height;
} VfxMotionState;

typedef struct VfxSurfaceEffect {
    u32 pad_00;
    u32 flags;
    u8 pad_08[0x28];
    f32 contact_y;
    Vec3f normal;
} VfxSurfaceEffect;

typedef struct VfxHitContact {
    u16 *surface_ptr;
    u32 pad_04;
    f32 dist;
    s16 *collider_ptr;
    Vec3f normal;
    u8 pad_1C[0x20];
    Vec3f contact_pos;
    u8 pad_48[0x18];
} VfxHitContact;

typedef struct VfxRaycastResult {
    u32 flags;
    VfxHitContact contacts[2];
} VfxRaycastResult;

typedef struct VfxSplashDescriptor {
    u32 flags;
    u32 words[9];
} VfxSplashDescriptor;

typedef enum VfxRayProbeMode {
    VFX_RAY_PROBE_MODE_STANDARD = 0,
    VFX_RAY_PROBE_MODE_BIASED = 1,
    VFX_RAY_PROBE_MODE_CEILING = 2
} VfxRayProbeMode;

#endif /* GFX_EFFECTS_AND_PARTICLES_ETA_H */
