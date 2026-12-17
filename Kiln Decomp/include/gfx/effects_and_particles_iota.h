#ifndef GFX_EFFECTS_AND_PARTICLES_IOTA_H
#define GFX_EFFECTS_AND_PARTICLES_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

/* Velocity update mode for GfxVfx_Math_0191 */
typedef enum CvlIotaMoveMode {
    CVL_IOTA_MOVE_NONE = 0,
    CVL_IOTA_MOVE_MODE_1 = 1,
    CVL_IOTA_MOVE_MODE_2 = 2,
    CVL_IOTA_MOVE_MODE_3 = 3
} CvlIotaMoveMode;

/* Collision ray hit payload (0xC0 bytes) */
typedef struct CvlIotaCollisionHit {
    u16 *surface_ptr;
    u8 reserved_04[0x0C];
    Vec3f normal;
    u8 reserved_1C[0x20];
    Vec3f hit_pos;
    u8 reserved_48[0x78];
} CvlIotaCollisionHit;

/* Collision raycast result slot (0xC4 bytes) */
typedef struct CvlIotaRayResult {
    u32 flags;
    CvlIotaCollisionHit hit;
} CvlIotaRayResult;

/* Splash template descriptor (0x28 bytes) */
typedef struct CvlIotaSplashDesc {
    u32 words[10];
} CvlIotaSplashDesc;

/* Visual / figure block (0x9C bytes) */
typedef struct CvlIotaVisualBlock {
    u16 state_flags;
    u16 model_id;
    u16 reserved_04;
    s16 scale_param;
    u16 reserved_08;
    u16 draw_flags;
    u8 reserved_0C[0x3E];
    u8 anim_done_a;
    u8 anim_done_b;
    s16 override_id;
    u8 reserved_4E[0x12];
    f32 scale;
    u8 reserved_64[0x14];
    u8 matrix_buf[0x24];
} CvlIotaVisualBlock;

typedef struct CvlIotaSpriteDataLink {
    u32 reserved_00;
    void *visual_ptr;
    u8 reserved_08[0x1C];
    Vec3f offset_pos;
} CvlIotaSpriteDataLink;

typedef struct CvlIotaSpriteChild {
    u8 reserved_00[0x34];
    CvlIotaSpriteDataLink *data_link;
} CvlIotaSpriteChild;

typedef struct CvlIotaSpriteNode {
    u32 reserved_00;
    u32 flags;
    u8 reserved_08[0x0C];
    CvlIotaSpriteChild *child;
    u32 reserved_18;
    void *attach_target;
} CvlIotaSpriteNode;

/* Particle / projectile physics effect state */
typedef struct CvlIotaEffectState {
    u32 reserved_00;
    u32 flags;
    Vec3f velocity;
    Vec3f probe_0;
    Vec3f probe_1;
    Vec3f probe_2;
    CvlIotaSpriteNode *sprite_obj;
    u32 hit_flags;
    CvlIotaVisualBlock *visual_block;
    f32 scale;
    f32 gravity;
    u16 model_id;
    s16 scale_param;
    s16 end_sfx_id;
    s16 override_id;
    u16 hit_sfx_id;
    u8 color_idx;
    u8 impact_vfx_id;
    u8 bounce_count;
    u8 probe_phase;
    u8 step_counter;
    u8 step_mask;
    u8 move_mode;
    u8 reserved_5D[3];
    f32 scale_step;
    u16 attach_mode;
    u8 reserved_66[2];
    s32 attach_param;
} CvlIotaEffectState;

/* Owning actor context */
typedef struct CvlIotaOwnerActor {
    u8 reserved_00[0x18];
    s32 anim_param_a;
    s32 anim_param_b;
    u8 reserved_20[0x30];
    Vec3f pos;
    u8 reserved_5C[0x10];
    f32 splash_scale_y;
    u8 reserved_70[0x38];
    Vec3f effect_pos;
} CvlIotaOwnerActor;

/* Linked part chain nodes */
typedef struct CvlIotaPartNode {
    u8 reserved_00[0x30];
    struct CvlIotaPartNode *next;
    void *parent_part;
} CvlIotaPartNode;

typedef struct CvlIotaPartOwner {
    u8 reserved_00[0x60];
    CvlIotaPartNode *chain_head;
    CvlIotaPartNode *primary_part;
} CvlIotaPartOwner;

typedef struct CvlIotaPartHandle {
    u32 reserved_00;
    CvlIotaPartOwner *owner;
} CvlIotaPartHandle;

/* Update sub-state structs */
typedef struct CvlIotaSubInner {
    u32 reserved_00;
    u8 status_flags;
    u8 reserved_05[0x7F];
    s32 mode;
    u8 reserved_88[0x0C];
    f32 timer_94;
    f32 param_98;
    f32 timer_9C;
    u8 reserved_A0[0x04];
    u8 state_byte;
    u8 reserved_A5[3];
    u32 flags;
    u8 reserved_AC[0x08];
    s16 render_id;
} CvlIotaSubInner;

typedef struct CvlIotaSubState {
    u8 reserved_00[0x08];
    CvlIotaSubInner inner;
} CvlIotaSubState;

typedef struct CvlIotaUpdateNode {
    u8 reserved_00[0x24];
    CvlIotaOwnerActor *owner;
    u8 reserved_28[0x0C];
    void *sub;
} CvlIotaUpdateNode;

typedef struct CvlIotaStepMid {
    u8 reserved_00[0x14];
    CvlIotaOwnerActor *target;
} CvlIotaStepMid;

typedef struct CvlIotaStepLink {
    u8 reserved_00[0x14];
    CvlIotaStepMid *mid;
} CvlIotaStepLink;

typedef struct CvlIotaStepNode {
    u8 reserved_00[0x24];
    CvlIotaStepLink *link;
} CvlIotaStepNode;

#endif /* GFX_EFFECTS_AND_PARTICLES_IOTA_H */
