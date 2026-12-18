#ifndef STAGE_CRUMBLING_WALL_H
#define STAGE_CRUMBLING_WALL_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte state machine stack entry embedded at offset 0x08 of stage objects */
typedef struct StageWallStateEntry {
    u8 step;
    u8 handler_idx;
} StageWallStateEntry;

/* Model / display-list work block attached to a crumbling wall object */
typedef struct StageWallModel {
    u16 kind_id;
    u16 flags;
    u8 data_04[0x14];
    u32 primary_color;
    u8 data_1C[0x08];
    u32 secondary_color;
    u8 data_28[0x14];
    void *dl_seg_addr;
    s32 instance_id;
    u8 data_44[0x30];
    void *extra_handle;
} StageWallModel;

typedef void (*StageWallStateFn)(void *obj);
typedef s32 (*StageWallStepFn)(void *obj);

/* Main crumbling wall stage actor object */
typedef struct StageWallObject {
    s16 flags;
    u8 data_02[0x06];
    StageWallStateEntry state_stack[3];
    s16 state_depth;
    StageWallStateFn callback;
    u8 data_14[0x10];
    StageWallModel *model;
    u8 data_28[0x0C];
    StageWallStateFn saved_callback;
    u8 data_38[0x30];
    void *bg_instance;
} StageWallObject;

/* Dust burst timer and region tracking state inside StageWallWorkData */
typedef struct StageWallDustWork {
    s16 burst_timer;
    s16 pair_index;
    s16 region_index;
    s16 cycle_timer;
    u8 phase_count;
    u8 pad_09[3];
} StageWallDustWork;

/* Shared work block referenced by the crumbling wall dust controller */
typedef struct StageWallWorkData {
    u8 header[8];
    StageWallDustWork dust;
} StageWallWorkData;

/* Sub-object used to drive periodic crumbling wall dust bursts */
typedef struct StageWallEffectObject {
    u8 data_00[0x08];
    StageWallStateEntry state_stack[3];
    s16 state_depth;
    StageWallStateFn callback;
    u8 data_14[0x20];
    StageWallWorkData *work;
} StageWallEffectObject;

/* Target entity layout (player / tracked actor) for reading X/Z position */
typedef struct StageWallTarget {
    u8 data_00[0x50];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} StageWallTarget;

/* XZ bounding rectangle for wall proximity checks */
typedef struct StageWallRegion {
    f32 min_x;
    f32 min_z;
    f32 max_x;
    f32 max_z;
} StageWallRegion;

/* Start/end position pair for spawning a crumbling wall dust particle */
typedef struct StageWallDustSpawn {
    Vec3f start;
    Vec3f end;
} StageWallDustSpawn;

/* Particle descriptor buffer initialized by CoreObj_Leaf_0010 */
typedef struct StageWallParticleParams {
    u16 header_00;
    s16 kind_flags;
    u16 reserved_04;
    s16 angle_step;
    s16 lifetime;
    u16 mode_flags;
    u8 data_0C[0x54];
    f32 radius;
    u8 data_64[0x38];
} StageWallParticleParams;

#endif /* STAGE_CRUMBLING_WALL_H */
