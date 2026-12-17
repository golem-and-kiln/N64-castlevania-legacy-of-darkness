#ifndef STAGE_TORCH_GENERATOR_ALPHA_H
#define STAGE_TORCH_GENERATOR_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* Neutral phase constants for the three state-machine dispatchers */
typedef enum TorchRootPhase {
    TORCH_ROOT_PHASE_0 = 0, /* runs WorldGen_Leaf_0039 and advances state */
    TORCH_ROOT_PHASE_1 = 1, /* updates gWorkMem_0431 bitset from child state_index */
    TORCH_ROOT_PHASE_2 = 2  /* invokes actor->callback */
} TorchRootPhase;

typedef enum TorchMainPhase {
    TORCH_MAIN_PHASE_0 = 0, /* tests bit 0x299; runs callback or advances state */
    TORCH_MAIN_PHASE_1 = 1, /* tests bits 0x286 and 0x287; sets 0x229 and advances */
    TORCH_MAIN_PHASE_2 = 2, /* dispatches nested sub-phase table */
    TORCH_MAIN_PHASE_3 = 3  /* invokes actor->callback */
} TorchMainPhase;

typedef enum TorchSubPhase {
    TORCH_SUB_PHASE_0 = 0, /* advances if WorldGen_Step_0024() == 0xA */
    TORCH_SUB_PHASE_1 = 1, /* advances if gWorkMem_0481 != 0 */
    TORCH_SUB_PHASE_2 = 2, /* advances if gWorkMem_0481 == 0 */
    TORCH_SUB_PHASE_3 = 3, /* advances if stage != 0xA or gWorkMem_0493 != 0x25 */
    TORCH_SUB_PHASE_4 = 4  /* clears bit 0x229 and rewinds outer state step */
} TorchSubPhase;

/* Torch generator state-machine slot (step counter + state index) */
typedef struct TorchStateSlot {
    u8 step;
    u8 state;
} TorchStateSlot;

/* Figure/transform node referenced by torch generator actors */
typedef struct TorchFigure {
    u8 pad_00[0x50];
    Vec3f pos;
} TorchFigure;

/* Attached VFX/light object returned by GfxVfx_Step_0012 */
typedef struct TorchVfxAttachment {
    u16 pad_00;
    u16 flags_02;
    u16 pad_04;
    s16 param_06;
    u16 pad_08;
    u16 flags_0A;
    u8 pad_0C[0x42];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 scale_x;
    f32 scale_y;
    f32 scale_z;
    f32 range_min;
    f32 range_max;
} TorchVfxAttachment;

/* Parameter sub-block inside TorchWork */
typedef struct TorchParams {
    u16 mode;
    u16 pad_02;
    u32 pad_04;
    f32 move_step;
    void (*cleanup_fn)(void *);
    u8 hitbox_cfg[12];
    TorchVfxAttachment *vfx;
    u8 hit_active;
    u8 pad_21;
    u8 hit_player;
    u8 pad_23;
    u32 pad_24;
    s32 archive_id;
} TorchParams;

/* Per-instance torch generator work state */
typedef struct TorchWork {
    u8 pad_00[8];
    TorchParams params;
} TorchWork;

/* Child state metadata referenced at offset 0x70 of TorchActor */
typedef struct TorchChildInfo {
    u8 pad_00[0x18];
    u16 state_index;
} TorchChildInfo;

/* Stage torch generator actor object */
typedef struct TorchActor {
    u16 flags;
    u8 pad_02[6];
    TorchStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[0x10];
    TorchFigure *figure;
    u8 pad_28[0x0C];
    TorchWork *work;
    u8 pad_38[0x28];
    s32 extra_60;
    u8 pad_64[0x0C];
    TorchChildInfo *child_info;
} TorchActor;

#endif /* STAGE_TORCH_GENERATOR_ALPHA_H */
