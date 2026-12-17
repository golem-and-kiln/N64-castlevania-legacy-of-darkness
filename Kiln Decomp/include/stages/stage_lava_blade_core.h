#ifndef STAGE_LAVA_BLADE_CORE_H
#define STAGE_LAVA_BLADE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte slot on the hierarchical object state stack */
typedef struct StageLavaStateSlot {
    u8 timer;
    u8 state;
} StageLavaStateSlot;

/* Per-variant lava blade configuration entry (16 bytes) */
typedef struct StageLavaBladeConfig {
    u32 draw_list_offset;
    u16 initial_flags;
    s16 target_x;
    s16 reserved_08;
    s16 target_z;
    u16 wait_frames;
    u16 trigger_radius;
} StageLavaBladeConfig;

/* Spawn parameters attached at actor->params (0x70) */
typedef struct StageLavaSpawnParams {
    u32 header_flags;
    Vec3f spawn_pos;
    u16 reserved_10;
    u16 reserved_12;
    u16 reserved_14;
    u16 angle;
    u16 variant_id;
} StageLavaSpawnParams;

/* Renderable 3D figure node allocated via CoreObj_Math_0131 */
typedef struct StageLavaFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *reserved_0C;
    void *reserved_10;
    void *owner_link;
    u32 ambient_color;
    void *reserved_1C;
    void *reserved_20;
    u32 fog_color;
    u32 reserved_28[5];
    void *draw_list;
    s32 seg06_base;
    u32 reserved_44[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    Vec3f scale;
    void *extra_ptr;
    void *anim_state;
} StageLavaFigure;

/* Attached VFX descriptor allocated via GfxVfx_Step_0012 */
typedef struct StageLavaVfx {
    s16 flags;
    u16 kind;
    u16 reserved_04;
    u16 param;
    u16 reserved_08;
    u16 render_flags;
    u32 reserved_0C[16];
    s16 reserved_4C;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    f32 size;
    f32 scale;
} StageLavaVfx;

/* Dynamic light block allocated via CoreObj_Step_0054 */
typedef struct StageLavaLightBlock {
    u32 reserved_00[13];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s32 done_flag;
    u32 reserved_44[9];
    f32 range;
} StageLavaLightBlock;

/* Lava blade actor node */
typedef struct StageLavaBladeActor {
    s16 kind_flags;
    u16 flags;
    u32 attributes;
    StageLavaStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageLavaFigure *figure;
    u32 reserved_28[3];
    void (*saved_callback)(void *);
    StageLavaVfx *vfx;
    const StageLavaBladeConfig *cfg;
    StageLavaLightBlock *light_block;
    u16 frame_counter;
    u16 blade_flags;
    f32 speed_decay;
    u32 reserved_4C[9];
    StageLavaSpawnParams *params;
} StageLavaBladeActor;

/* Lava drop / projectile actor node */
typedef struct StageLavaDropActor {
    s16 kind_flags;
    u16 flags;
    u32 attributes;
    StageLavaStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageLavaFigure *figure;
    u32 reserved_28[3];
    u16 step_timer;
    u16 size_tier;
    f32 ground_y;
    u32 reserved_3C[11];
    void *model_handle;
    u32 reserved_6C;
    StageLavaSpawnParams *params;
} StageLavaDropActor;

/* Collision raycast result buffer passed to GfxRender_Math_0093 */
typedef struct StageLavaRayHit {
    u32 reserved_00[49];
    u32 hit_flags;
    u32 reserved_C8[15];
    Vec3f hit_pos;
    u32 reserved_110[30];
} StageLavaRayHit;

/* 2D XZ splash offset pair */
typedef struct StageLavaOffsetXZ {
    f32 x;
    f32 z;
} StageLavaOffsetXZ;

#endif /* STAGE_LAVA_BLADE_CORE_H */
