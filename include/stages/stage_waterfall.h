#ifndef STAGE_WATERFALL_H
#define STAGE_WATERFALL_H

#include "common.h"
#include "types/cvl_math.h"

/* Waterfall state machine slot IDs */
typedef enum StageWaterfallStateId {
    WATERFALL_STATE_INIT = 0,
    WATERFALL_STATE_UPDATE = 1
} StageWaterfallStateId;

typedef void (*StageWaterfallObjectCallback)(void *obj);
typedef void *(*StageWaterfallSpriteCallback)(void *sprite);

/* Two-byte coroutine state slot used by waterfall stage objects */
typedef struct StageWaterfallStateSlot {
    u8 step;
    u8 func_id;
} StageWaterfallStateSlot;

/* Per-waterfall geometry, color, bounding volume, and splash configuration */
typedef struct StageWaterfallConfig {
    u32 model_head_seg_addr;
    u32 model_seg_addr;
    u32 anim_seg_addr;
    u32 reserved_0C;
    u32 reserved_10;
    u32 reserved_14;
    f32 uv_scroll_speed[2];
    u32 tex_params_20;
    u32 tex_params_24;
    u32 color_rgba;
    s32 flag_id;
    s16 x_min;
    s16 y_min;
    s16 z_min;
    s16 x_max;
    s16 y_max;
    s16 z_max;
    s16 splash_x;
    s16 splash_y;
    s16 splash_z;
    u16 yaw;
} StageWaterfallConfig;

/* Spawn descriptor attached to waterfall stage objects */
typedef struct StageWaterfallSpawnInfo {
    u8 header_pad[0x18];
    u16 variant_index;
} StageWaterfallSpawnInfo;

/* Render/model node allocated for a waterfall or stage actor */
typedef struct StageWaterfallRenderNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 pad_08[0x10];
    u32 color_rgba;
    s32 clip_flags;
    u8 pad_20[0x18];
    s32 mesh_state;
    u32 model_seg_addr;
    s32 palette_or_data;
    u8 pad_44[0x0C];
    Vec3f pos;
    u8 pad_5C[0x18];
    void *mesh_handle;
} StageWaterfallRenderNode;

/* Mesh/UV/alpha state block returned by world mesh builder */
typedef struct StageWaterfallMeshGroup {
    u8 pad_00[0x13];
    u8 uv_shift;
    u8 pad_14[0x0C];
    f32 uv_offset[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_pad;
    s16 alpha;
} StageWaterfallMeshGroup;

/* Waterfall stage object state (0x00..0x74) */
typedef struct StageWaterfallObject {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageWaterfallStateSlot state_slots[3];
    s16 state_depth;
    StageWaterfallObjectCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageWaterfallRenderNode *render_node;
    s16 state_index;
    s16 timer;
    void *figure;
    u32 work_30;
    StageWaterfallObjectCallback saved_callback;
    StageWaterfallMeshGroup *mesh_group;
    StageWaterfallConfig *config;
    u8 pad_40[0x08];
    u16 wave_angle;
    u16 yaw;
    u16 splash_step;
    u16 pad_4E;
    s32 archive_handle;
    u8 pad_54[0x1C];
    StageWaterfallSpawnInfo *spawn_info;
} StageWaterfallObject;

/* Player velocity/motion block updated when standing inside a waterfall */
typedef struct StageWaterfallPlayerMotion {
    u8 pad_00[0x30];
    f32 vel_y;
    f32 vel_z;
} StageWaterfallPlayerMotion;

/* Active actor slot inside the stage actor registry */
typedef struct StageWaterfallActorSlot {
    u32 words[6];
    StageWaterfallObject *actor;
} StageWaterfallActorSlot;

/* Stage actor registry table header and slot array */
typedef struct StageWaterfallActorRegistry {
    u16 reserved;
    u16 count;
    StageWaterfallActorSlot slots[1];
} StageWaterfallActorRegistry;

#endif /* STAGE_WATERFALL_H */
