/* Gondola stage actor structs for platforms, water scroll surfaces, and falling traps. */
#ifndef STAGES_STAGE_GONDOLA_CORE_H
#define STAGES_STAGE_GONDOLA_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef s32 (*GondolaDestroyFn)(void *);
typedef s32 (*GondolaCollisionFn)(void *, void *);

typedef struct GondolaStateSlot {
    u8 timer;
    u8 step;
} GondolaStateSlot;

typedef struct GondolaSpawnInfo {
    u32 header_flags;
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    s16 initial_yaw;
    u16 variant;
    u16 pad_1a;
} GondolaSpawnInfo;

typedef struct GondolaConfig {
    u8 mode;
    u8 pad_01[3];
    u32 model_asset;
    u8 sub_mesh_a;
    u8 sub_mesh_b;
    u8 pad_0a[2];
    u32 path_asset;
    u8 speed;
    u8 trigger_flag;
    u8 pad_12[2];
} GondolaConfig;

typedef struct GondolaHitboxSpec {
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    u16 pad_06;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_width;
    f32 half_height;
} GondolaHitboxSpec;

typedef struct GondolaScrollDesc {
    u32 tex_asset_a;
    u32 model_asset;
    u32 tex_asset_b;
    u32 tex_asset_c;
    f32 scale_u;
    f32 scale_v;
    f32 offset_u;
    f32 offset_v;
    u32 scroll_flags;
    u32 reserved_24;
} GondolaScrollDesc;

typedef struct GondolaTrapVariant {
    u32 model_asset;
    u16 wait_frames;
    u16 pad_06;
} GondolaTrapVariant;

typedef struct GondolaFigure {
    u16 type_flags;
    u16 render_flags;
    u8 pad_04[0x14];
    u8 color_a[4];
    u8 color_b[3];
    u8 alpha;
    u8 pad_20[4];
    u8 color_c[4];
    s16 mesh_index_a;
    s16 mesh_index_b;
    u8 pad_2c[0x0C];
    s32 dlist_override;
    u32 asset_offset;
    s32 segment_base;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 rot_pad;
    u8 pad_64[0x10];
    void *col_data;
} GondolaFigure;

typedef struct GondolaPlayerMover {
    u8 pad_00[0x2C];
    f32 pos_x;
    f32 pos_y;
    f32 pos_z;
} GondolaPlayerMover;

typedef struct GondolaHitboxGroup {
    u8 pad_00[6];
    u16 damage;
    u16 pad_08;
    u16 flags;
} GondolaHitboxGroup;

typedef struct GondolaHitboxBox {
    u16 status_flags;
    u16 flags;
    u8 pad_04[0x0E];
    u16 rot_x;
    u16 rot_y;
    u16 rot_z;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 half_width;
    f32 half_height;
} GondolaHitboxBox;

typedef struct GondolaTrapHitbox {
    u16 status_flags;
    u16 mode;
    u16 pad_04;
    u16 damage;
    u16 pad_08;
    u16 flags;
    u8 pad_0c[0x42];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 param_a;
    f32 param_b;
    f32 param_c;
    f32 param_d;
    f32 param_e;
} GondolaTrapHitbox;

typedef struct GondolaPathState {
    u8 flags;
    u8 pad_01[0x17];
} GondolaPathState;

typedef struct GondolaWorkBlock {
    u32 header[2];
    const GondolaConfig *config;
    GondolaPathState path;
    Vec3f prev_pos;
    Vec3f saved_pos;
    u32 saved_extra[2];
    GondolaHitboxGroup *hitbox_group;
    GondolaDestroyFn prev_destroy;
    u8 trigger_state;
    u8 contact_curr;
    u8 contact_prev;
    u8 player_on_curr;
    u8 player_on_prev;
    u8 pad_51[3];
    s32 sound_handle;
    u16 prev_player_flags;
    u16 pad_5a;
    u32 leave_timer;
    u8 event_active;
    u8 pad_61[7];
} GondolaWorkBlock;

typedef struct GondolaScrollState {
    u8 pad_00[0x20];
    f32 scroll_u;
    f32 scroll_v;
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 pad_2b;
    s16 alpha_min;
    s16 alpha_max;
} GondolaScrollState;

typedef struct GondolaPlatformActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    GondolaStateSlot state_stack[3];
    s16 state_depth;
    GondolaDestroyFn destroy_cb;
    u8 pad_14[0x10];
    GondolaFigure *figure;
    u8 pad_28[0x0C];
    GondolaWorkBlock *work;
    u8 pad_38[0x28];
    GondolaCollisionFn collision_cb;
    u32 pad_64;
    void *col_handle;
    u32 pad_6c;
    GondolaSpawnInfo *spawn_info;
} GondolaPlatformActor;

typedef struct GondolaScrollActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    GondolaStateSlot state_stack[3];
    s16 state_depth;
    GondolaDestroyFn destroy_cb;
    u8 pad_14[0x10];
    GondolaFigure *figure;
    u8 pad_28[0x0C];
    GondolaScrollState *scroll_state;
    f32 scroll_speed;
    GondolaDestroyFn prev_destroy;
    u8 pad_40[0x20];
    GondolaCollisionFn collision_cb;
    u32 pad_64;
    void *col_handle;
    u32 pad_6c;
    GondolaSpawnInfo *spawn_info;
} GondolaScrollActor;

typedef struct GondolaTrapActor {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    GondolaStateSlot state_stack[3];
    s16 state_depth;
    GondolaDestroyFn destroy_cb;
    u8 pad_14[0x10];
    GondolaFigure *figure;
    u8 pad_28[0x0C];
    f32 fall_speed;
    f32 base_y;
    f32 y_offset;
    s32 timer;
    GondolaTrapHitbox *hitbox;
    GondolaDestroyFn prev_destroy;
    u8 pad_4c[0x1C];
    void *col_handle;
    u32 pad_6c;
    GondolaSpawnInfo *spawn_info;
} GondolaTrapActor;

#endif /* STAGES_STAGE_GONDOLA_CORE_H */
