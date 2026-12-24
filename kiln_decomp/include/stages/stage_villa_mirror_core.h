#ifndef STAGE_VILLA_MIRROR_CORE_H
#define STAGE_VILLA_MIRROR_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*VillaMirrorCallback)(void *arg);
typedef s32 (*VillaMirrorStepCallback)(void *arg);

typedef enum VillaMirrorRoseRootState {
    VILLA_ROSE_ROOT_INIT = 0,
    VILLA_ROSE_ROOT_UPDATE = 1
} VillaMirrorRoseRootState;

typedef enum VillaMirrorRosePhaseState {
    VILLA_ROSE_PHASE_WAIT = 0,
    VILLA_ROSE_PHASE_TIPPING = 1,
    VILLA_ROSE_PHASE_FALLING = 2,
    VILLA_ROSE_PHASE_SETTLED = 3
} VillaMirrorRosePhaseState;

typedef enum VillaMirrorPropState {
    VILLA_PROP_INIT = 0,
    VILLA_PROP_IDLE = 1
} VillaMirrorPropState;

typedef enum VillaMirrorDoorState {
    VILLA_DOOR_INIT = 0,
    VILLA_DOOR_SHOW = 1,
    VILLA_DOOR_UPDATE = 2
} VillaMirrorDoorState;

typedef enum VillaMirrorRootState {
    VILLA_MIRROR_ROOT_ALLOC = 0,
    VILLA_MIRROR_ROOT_INIT = 1,
    VILLA_MIRROR_ROOT_UPDATE = 2
} VillaMirrorRootState;

typedef enum VillaMirrorActiveState {
    VILLA_MIRROR_ACTIVE_SHOW = 0,
    VILLA_MIRROR_ACTIVE_SHATTER = 1,
    VILLA_MIRROR_ACTIVE_IDLE = 2
} VillaMirrorActiveState;

typedef enum VillaMirrorShardState {
    VILLA_SHARD_INIT = 0,
    VILLA_SHARD_FALL = 1
} VillaMirrorShardState;

/* Stage descriptor header attached at offset 0x70 of mirror/vase objects */
typedef struct VillaMirrorStageDesc {
    u8 pad_00[0x18];
    u16 model_index;
    u16 pad_1A;
} VillaMirrorStageDesc;

/* Render/animation figure node returned by CoreObj_Math_0131 */
typedef struct StageVillaMirrorVillaMirrorFigure {
    u16 flags;
    u16 flags2;
    u8 pad_04[0x14];
    u32 color_18;
    u8 pad_1C[0x08];
    u32 color_24;
    s16 state_28;
    s16 state_2A;
    u8 pad_2C[0x10];
    u32 dl_offset;
    s32 param_40;
    u8 pad_44[0x0C];
    Vec3f pos;
    u16 rot_x;
    s16 rot_y;
    s16 rot_z;
    u8 pad_62[0x06];
    f32 scale_x;
    f32 scale_z;
    u8 pad_70[0x04];
    void *anim_handle;
} StageVillaMirrorVillaMirrorFigure;

/* VFX group node returned by GfxVfx_Step_0008 */
typedef struct VillaMirrorVfxGroup {
    u8 pad_00[0x04];
    s16 state;
    u8 pad_06[0x02];
    s16 scale_factor;
    u16 flags;
    u8 pad_0C;
    u8 mode;
    u8 pad_0E[0x3E];
    s32 active;
} VillaMirrorVfxGroup;

/* VFX box element returned by GfxVfx_Step_0010 */
typedef struct VillaMirrorVfxBox {
    u8 pad_00[0x08];
    s16 scale_factor;
    u8 pad_0A[0x08];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_w;
    f32 half_h;
} VillaMirrorVfxBox;

/* Mirror shatter VFX work block referenced via offset 0x34 */
typedef struct VillaMirrorEffectWork {
    u32 reserved_00;
    void *vfx_group;
    VillaMirrorCallback saved_callback;
} VillaMirrorEffectWork;

/* Embedded payload (0x34..0x4F) for the falling rose vase object */
typedef struct VillaMirrorRoseData {
    s32 state;
    Vec3f vel;
    s32 step_accum;
    s32 step_vel;
    f32 base_y;
} VillaMirrorRoseData;

/* Embedded payload (0x34..0x5B) for shattered mirror shard particles */
typedef struct VillaMirrorShardData {
    Vec3f pos;
    f32 scale_x;
    f32 scale_z;
    u16 rot_x;
    s16 rot_y;
    f32 base_y;
    Vec3f vel;
} VillaMirrorShardData;

/* Overlay object node for villa mirror, rose vase, and shard entities */
typedef struct VillaMirrorObject {
    u16 kind_flags;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    VillaMirrorCallback callback;
    u8 pad_14[0x10];
    StageVillaMirrorVillaMirrorFigure *figure;
    u8 pad_28[0x0C];
    union {
        VillaMirrorRoseData rose;
        VillaMirrorShardData shard;
        VillaMirrorEffectWork *effect;
        VillaMirrorCallback saved_callback;
    } payload;
    u8 pad_5C[0x08];
    s32 phase;
    void *anim_handle;
    u8 pad_6C[0x04];
    VillaMirrorStageDesc *stage_desc;
} VillaMirrorObject;

/* Static model descriptor entry for mirror variants */
typedef struct VillaMirrorModelEntry {
    u32 dl_offset;
    s16 state_28;
    s16 state_2A;
    u32 flags;
} VillaMirrorModelEntry;

#endif /* STAGE_VILLA_MIRROR_CORE_H */
