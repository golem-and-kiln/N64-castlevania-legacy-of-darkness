#ifndef STAGES_STAGE_LAVA_PIT_H
#define STAGES_STAGE_LAVA_PIT_H

#include "common.h"
#include "types/cvl_math.h"

/* State indices for the lava pit platform state table */
typedef enum LavaPitState {
    LAVA_PIT_STATE_INIT = 0,
    LAVA_PIT_STATE_UPDATE = 1,
    LAVA_PIT_STATE_CLEANUP = 2,
    LAVA_PIT_STATE_IDLE_WAIT = 3,
    LAVA_PIT_STATE_SINK_START = 4,
    LAVA_PIT_STATE_DRIFT_FALL = 5,
    LAVA_PIT_STATE_SUBMERGE = 6,
    LAVA_PIT_STATE_RESET_WAIT = 7
} LavaPitState;

/* State stack entry for the lava pit platform controller */
typedef struct LavaPitStateSlot {
    u8 step;
    u8 state;
} LavaPitStateSlot;

/* Per-instance configuration entry for falling lava pit platforms */
typedef struct LavaPitConfig {
    u32 dlist_offset;
    u16 init_flags;
    s16 target_x;
    s16 unused_08;
    s16 target_z;
    u16 delay_frames;
    u16 trigger_radius;
} LavaPitConfig;

/* Stage placement descriptor attached at spawn_desc */
typedef struct LavaPitSpawnDesc {
    u32 header;
    Vec3f pos;
    u16 pad_10[3];
    u16 yaw;
    u16 config_index;
} LavaPitSpawnDesc;

/* Render figure node for a lava pit platform */
typedef struct LavaPitFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    void *child_ptr;
    u32 matrix_ref;
    u32 pad_1C;
    u32 pad_20;
    u32 draw_ref;
    u32 pad_28[5];
    u32 dlist_offset;
    s32 segment_base;
    u32 pad_44[3];
    Vec3f pos;
} LavaPitFigure;

/* Glow / heat VFX descriptor attached to a lava pit platform */
typedef struct LavaPitEffect {
    s16 flags;
    s16 kind;
    u16 pad_04;
    s16 param_06;
    u16 pad_08;
    u16 mode_flags;
    u8 pad_0C[0x42];
    Vec3s rot;
    Vec3f offset;
    f32 intensity;
    f32 scale;
} LavaPitEffect;

/* Spawned lava flame / splash child object */
typedef struct LavaPitFlameNode {
    u8 pad_00[0x34];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
    s32 destroy_flag;
    u8 pad_44[0x24];
    f32 lifetime;
} LavaPitFlameNode;

/* Player actor layout exposing world position at offset 0x50 */
typedef struct LavaPitPlayerActor {
    u8 pad_00[0x50];
    Vec3f pos;
} LavaPitPlayerActor;

/* Lava pit falling platform object node */
typedef struct LavaPitObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    LavaPitStateSlot state_slots[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    LavaPitFigure *figure;
    s16 state_index;
    s16 timer;
    void *base_figure;
    f32 reserved_30;
    void (*saved_callback)(void *);
    LavaPitEffect *effect;
    const LavaPitConfig *config;
    LavaPitFlameNode *flame;
    u16 timer_counter;
    u16 state_flags;
    f32 fall_accum;
    u8 pad_4C[0x24];
    LavaPitSpawnDesc *spawn_desc;
} LavaPitObject;

#endif /* STAGES_STAGE_LAVA_PIT_H */
