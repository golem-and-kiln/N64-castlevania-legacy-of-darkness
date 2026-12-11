#ifndef STAGE_CASTLE_KEEP_CORE_H
#define STAGE_CASTLE_KEEP_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Two-byte nested state slot stored in stage actor headers */
typedef struct StageKeepStateSlot {
    u8 tick_count;
    u8 func_index;
} StageKeepStateSlot;

/* Four-byte RGBA color block synced from master game state */
typedef struct StageKeepRgba {
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} StageKeepRgba;

/* Static prop display-list descriptor table entry */
typedef struct StageKeepPropDesc {
    u32 dl_offset;
    s16 variant_param;
    s16 pad_06;
} StageKeepPropDesc;

/* Floating/bobbing platform configuration table entry */
typedef struct StageKeepPlatformDesc {
    s16 is_fixed;
    s16 pad_02;
    f32 base_y_offset;
    s16 phase_offset;
    s16 active_duration;
    s16 cycle_period;
    s16 pad_0E;
} StageKeepPlatformDesc;

/* Scrolling texture material initialization descriptor */
typedef struct StageKeepTexDesc {
    u32 words[10];
} StageKeepTexDesc;

/* Stage map placement / spawn record attached to actors */
typedef struct StageKeepSpawnData {
    u32 header_flags;
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    s16 yaw_angle;
    u16 variant_index;
    u16 pad_1A;
} StageKeepSpawnData;

/* Runtime scrolling texture state returned by texture setup */
typedef struct StageKeepTexScroll {
    u8 header_data[0x13];
    u8 wrap_shift;
    u8 pad_14[0x0C];
    f32 uv_offsets[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    s16 alpha_level;
    s16 pad_2E;
} StageKeepTexScroll;

/* Scene model / figure node used by Castle Keep stage actors */
typedef struct StageKeepModel {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    void *next_sibling;
    struct StageKeepModel *child;
    StageKeepRgba fog_color;
    u32 field_1C;
    u32 field_20;
    StageKeepRgba env_color;
    s16 variant_param;
    s16 pad_2A;
    u32 field_2C;
    u32 field_30;
    u32 field_34;
    s32 tex_scroll_dl;
    u32 dl_offset;
    s32 segment_table;
    u32 field_44;
    u32 field_48;
    u32 field_4C;
    Vec3f pos;
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    s16 rot_pad;
    u32 field_64;
    u32 field_68;
    u32 field_6C;
    u32 field_70;
    void *material_data;
} StageKeepModel;

/* Auxiliary flame/hazard child actor attached to floating platforms */
typedef struct StageKeepPlatformChild {
    u8 header_data[0x4C];
    StageKeepModel *host_model;
    u8 mid_data[0x06];
    s16 param_56;
    u8 pad_58[0x08];
    f32 scale_param;
    s16 range_param;
    s16 pad_66;
} StageKeepPlatformChild;

/* Proximity flag target toggled by floating platforms */
typedef struct StageKeepFlagTarget {
    s16 flags;
    s16 pad_02;
} StageKeepFlagTarget;

/* Player status flags record referenced via master game state */
typedef struct StageKeepPlayerStatus {
    u32 flags;
} StageKeepPlayerStatus;

/* Player motion record pushed by conveyor belts */
typedef struct StageKeepPlayerMotion {
    u8 header_data[0x2C];
    f32 vel_x;
    f32 vel_y;
    f32 vel_z;
} StageKeepPlayerMotion;

/* Per-class work state for static props */
typedef struct StageKeepPropWork {
    const StageKeepPropDesc *desc;
} StageKeepPropWork;

/* Per-class work state for oscillating pendulum/hanging props */
typedef struct StageKeepBobPropWork {
    void (*saved_destroy_fn)(void *);
    u16 phase_angle;
    u16 pad_06;
} StageKeepBobPropWork;

/* Per-class work state for scrolling water/surface actors */
typedef struct StageKeepWaterWork {
    StageKeepTexScroll *tex_scroll;
    u32 pad_04;
    const f32 *scroll_speed_ptr;
} StageKeepWaterWork;

/* Per-class work state for rotating gears */
typedef struct StageKeepGearWork {
    const s16 *direction_ptr;
    u16 angle;
    u16 pad_06;
} StageKeepGearWork;

/* Per-class work state for floating/bobbing platforms */
typedef struct StageKeepPlatformWork {
    StageKeepFlagTarget *flag_target;
    u32 pad_04;
    StageKeepPlatformChild *child_obj;
    const StageKeepPlatformDesc *desc;
    s16 bob_timer;
    s16 sub_counter;
    s16 cycle_timer;
    s16 active_duration;
    f32 bob_vel;
    f32 bob_target_vel;
    s32 sound_handle;
} StageKeepPlatformWork;

/* Standard stage actor object with void destroy callback */
typedef struct StageKeepActor {
    u16 flags;
    u16 field_02;
    u32 field_04;
    StageKeepStateSlot state_slots[3];
    s16 state_depth;
    void (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageKeepModel *model;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
    union {
        StageKeepPropWork prop;
        StageKeepBobPropWork bob_prop;
        StageKeepWaterWork water;
        StageKeepGearWork gear;
        StageKeepPlatformWork platform;
    } work;
    void *callback_60;
    u32 field_64;
    void *collision_data;
    u32 field_6C;
    StageKeepSpawnData *spawn_data;
} StageKeepActor;

/* Conveyor belt stage actor with s32 destroy hook */
typedef struct StageKeepConveyorActor {
    u16 flags;
    u16 field_02;
    u32 field_04;
    StageKeepStateSlot state_slots[3];
    s16 state_depth;
    s32 (*destroy_fn)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageKeepModel *model;
    u32 field_28;
    u32 field_2C;
    u32 field_30;
    StageKeepTexScroll *tex_scroll;
    u32 work_pad_04;
    s32 (*saved_destroy_fn)(void *);
    const f32 *base_speed_ptr;
    s16 player_riding;
    s16 prev_player_riding;
    f32 scroll_speed;
    u32 work_pad_18[5];
    s32 (*ride_callback)(void *, void *);
    u32 field_64;
    void *collision_data;
    u32 field_6C;
    StageKeepSpawnData *spawn_data;
} StageKeepConveyorActor;

#endif /* STAGE_CASTLE_KEEP_CORE_H */
