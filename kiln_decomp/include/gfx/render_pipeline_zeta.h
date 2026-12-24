#ifndef GFX_RENDER_PIPELINE_ZETA_H
#define GFX_RENDER_PIPELINE_ZETA_H

#include "common.h"
#include "types/cvl_math.h"

#define ZETA_COLOR_SPARK_PRIMARY   0xFF8000FF
#define ZETA_COLOR_SPARK_SECONDARY (CVL_FLAG_HIGH_BIT32 | 0xFFU)

typedef void (*ZetaStateHandler)(void *node);
typedef void (*ZetaLeaf39Fn)(void *state_stack, void *state_depth);
typedef void (*ZetaLeaf44Fn)(void *state_stack, void *state_depth, s16 step);
typedef void (*ZetaSfxPlayFn)(u16 sfx_id, void *pos);
typedef void (*ZetaMatRotateFn)(void *render_obj, s16 angle, f32 x, f32 y, f32 z);
typedef void *(*ZetaSpriteSpawnFn)(void *render_obj, s16 w, s16 h, void *tex, s32 arg4, s32 flags);
typedef void *(*ZetaVfxSpawnFn)(s16 a0, s16 a1, s16 a2, s16 a3, s16 a4, s16 a5, s32 c1, s32 c2, u8 a8, void *node, void *out_ptr);
typedef f32 (*ZetaSqrtFn)(f32 x);
typedef s16 (*ZetaTrigFn)(u16 angle);

typedef struct ZetaVfxColorPair {
    s32 primary;
    s32 secondary;
} ZetaVfxColorPair;

typedef struct ZetaStateSlot {
    u8 step;
    u8 handler_id;
} ZetaStateSlot;

typedef struct RenderPipelineZetaZetaRayHit {
    u32 flags;
    void *owner;
    void *target;
    u8 pad_0C[4];
    Vec3f hit_pos;
    f32 dist;
    u8 pad_20[4];
} RenderPipelineZetaZetaRayHit;

typedef struct ZetaSurfaceProbe {
    u32 flags;
    u8 pad_04[0x68];
    f32 dy;
} ZetaSurfaceProbe;

typedef struct ZetaTransformMat {
    f32 m[4][4];
} ZetaTransformMat;

typedef struct ZetaLookupEntry {
    u8 pad_00[0x08];
    u16 flags;
    u8 pad_0A[0x0E];
    void *target;
} ZetaLookupEntry;

typedef struct ZetaPhysicsConfig {
    u8 pad_00[0x3C];
    f32 gravity;
} ZetaPhysicsConfig;

typedef struct ZetaPlayerParam {
    u8 pad_00[0x08];
    f32 throw_range;
} ZetaPlayerParam;

typedef struct ZetaPlayerInfo {
    u8 pad_00[0x0E];
    u16 flags_0E;
    u8 pad_10[0x1C];
    f32 dir_x;
    u8 pad_30[0x04];
    f32 dir_z;
    u8 pad_38[0xF8];
    u16 active_mask;
    u8 pad_132[0x1E];
    ZetaPlayerParam *param_150;
    u8 pad_154[0x120];
    f32 height_274;
} ZetaPlayerInfo;

typedef struct ZetaSceneNode {
    u8 pad_00[0x10];
    struct ZetaSceneNode *prev_or_alt;
    struct ZetaSceneNode *child_14;
    u8 pad_18[0x38];
    Vec3f pos;
    u8 pad_5C[0x02];
    u16 yaw;
    u8 pad_60[0x48];
    Vec3f world_pos;
} ZetaSceneNode;

typedef struct ZetaGameStateView {
    u8 pad_00[0x08];
    f32 frame_scale;
    u8 pad_0C[0x286A];
    s16 speed_level;
    u8 pad_2878[0xE8];
    ZetaSceneNode *scene_root;
    u8 pad_2964[0x04];
    ZetaPlayerInfo *player_info;
    u8 pad_296C[0x1AC];
    s32 ctx_2B18;
    u8 pad_2B1C[0x4A];
    s16 variant_2B66;
} ZetaGameStateView;

typedef struct ZetaTrailCtrl {
    u8 pad_00[0x60];
    u8 mode_60;
    u8 pad_61[0x02];
    u8 val_63;
    u8 val_64;
    u8 val_65;
    u8 val_66;
    u8 val_67;
    u16 flags_68;
} ZetaTrailCtrl;

typedef struct ZetaVfxCtrl {
    u8 pad_00[0x02];
    s16 hit_type;
    u8 pad_04[0x02];
    s16 scale_06;
    u8 pad_08[0x02];
    u16 flags_0A;
    u8 pad_0C[0x10];
    s32 frame_1C;
    u8 pad_20[0x2B];
    u8 active_4B;
    u8 pad_4C[0x14];
    f32 param_60;
} ZetaVfxCtrl;

typedef struct ZetaRenderObj {
    u8 pad_00[0x3C];
    u32 draw_list_seg;
    s32 palette_or_ctx;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x1C];
    u8 extra_78[4];
} ZetaRenderObj;

typedef struct ZetaProjBody {
    u16 flags;
    u16 mask_bit;
    s16 kind;
    s16 proj_mode;
    s16 variant;
    u8 pad_0A[0x02];
    RenderPipelineZetaZetaRayHit ray;
    s32 vfx_state_30;
    void *saved_target;
    s16 step_count;
    s16 step_total;
    Vec3f base_pos;
    Vec3f lead_pos;
    Vec3f vel;
    Vec3f accel;
    s16 rot_x;
    s16 rot_y;
    s16 coll_tick;
    s16 hit_kind;
    Vec3f trail_pts[3];
    Vec3f impact_pos;
    Vec3f hit_normal;
} ZetaProjBody;

typedef struct ZetaProjHeader {
    u8 pad_00[0x04];
    ZetaVfxCtrl *vfx_ctrl;
    ZetaProjBody body;
} ZetaProjHeader;

typedef struct ZetaProjectileNode {
    u16 kind_id;
    u16 flags;
    s16 timer_04;
    s16 timer_06;
    ZetaStateSlot state_stack[3];
    s16 state_depth;
    void (*destroy_cb)(void *node);
    void *parent;
    void *first_child;
    ZetaTrailCtrl *trail_ctrl;
    void *prev_sibling;
    ZetaRenderObj *render_obj;
    u8 pad_28[0x0C];
    ZetaProjHeader *work;
    u8 pad_38[0x18];
    s32 work_param;
} ZetaProjectileNode;

#endif /* GFX_RENDER_PIPELINE_ZETA_H */
