#ifndef STAGE_CLOCK_GEAR_H
#define STAGE_CLOCK_GEAR_H

#include "common.h"
#include "types/cvl_math.h"

/* Rotation axis selectors used by Clock Tower gear descriptors. */
typedef enum StageClockGearAxis {
    STAGE_CLOCK_AXIS_Y = 1,
    STAGE_CLOCK_AXIS_Z = 2
} StageClockGearAxis;

/* Object state-machine indices for Clock Tower gears, spears, platforms, and ambient audio. */
typedef enum StageClockObjectState {
    STAGE_CLOCK_STATE_INIT = 0,
    STAGE_CLOCK_STATE_UPDATE = 1,
    STAGE_CLOCK_ENVSND_STATE_MONITOR = 2
} StageClockObjectState;

/* Vertical motion cycle phases for moving Clock Tower platforms. */
typedef enum StageClockPlatformPhase {
    STAGE_CLOCK_PLATFORM_PHASE_WAIT_TOP = 0,
    STAGE_CLOCK_PLATFORM_PHASE_LOWER = 1,
    STAGE_CLOCK_PLATFORM_PHASE_WAIT_BOTTOM = 2,
    STAGE_CLOCK_PLATFORM_PHASE_RAISE = 3
} StageClockPlatformPhase;

/* Static descriptor entry for a rotating gear object in the Clock Tower. */
typedef struct StageClockGearSpec {
    u32 model_seg_addr;
    u8 move_axis;
    u8 axis_pad;
    s16 speed_step;
    u8 has_collider;
    u8 collider_pad[3];
} StageClockGearSpec;

/* Stage room environment audio descriptor entry (stride 0x16 bytes). */
typedef struct StageClockRoomEnvEntry {
    u16 sound_id;
    u16 entry_words[10];
} StageClockRoomEnvEntry;

/* Parameter block attached to gear and moving platform nodes. */
typedef struct StageClockGearParams {
    u32 header_words[2];
    f32 base_y;
    u32 mid_words[3];
    u16 gear_index;
    u16 trailing_half;
} StageClockGearParams;

/* Render figure node allocated for Clock Tower gears, spears, and platforms. */
typedef struct StageClockGearFigure {
    u16 type_id;
    u16 flags;
    u32 header_words[5];
    u32 env_color_primary;
    u32 mid_words_a[2];
    u32 env_color_secondary;
    u32 mid_words_b[5];
    void *model_data;
    s32 anim_bank;
    u32 pre_pos_words[3];
    Vec3f pos;
    Vec3s rot;
    s16 rot_align;
    u32 post_rot_words[4];
    void *draw_list;
} StageClockGearFigure;

/* VFX hitbox descriptor allocated for Clock Tower wall spears. */
typedef struct StageClockSpearVfx {
    u16 type_id;
    u16 active_flag;
    u16 slot_pad;
    u16 speed_param;
    u16 attr_pad;
    u16 flags;
    u32 body_words[16];
    u16 pre_angle_pad;
    s16 angle_x;
    s16 angle_y;
    s16 angle_z;
    f32 bounds_min_x;
    f32 bounds_min_y;
    f32 bounds_min_z;
    f32 bounds_max_x;
    f32 bounds_max_y;
} StageClockSpearVfx;

/* Rotating gear object node. */
typedef struct StageClockGearNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockGearFigure *figure;
    u32 node_words[3];
    const StageClockGearSpec *spec;
    void (*saved_destroy_cb)(void *);
    Vec3f work_vec;
    u32 work_tail_words[2];
    f32 speed_scale;
    u32 post_speed_words[3];
    s32 (*collider_cb)(void *, void *);
    u32 pre_collider_word;
    void *collider;
    u32 pre_params_word;
    StageClockGearParams *params;
} StageClockGearNode;

/* Spear hazard object node. */
typedef struct StageClockSpearNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockGearFigure *figure;
    u32 node_words[3];
    StageClockSpearVfx *vfx_desc;
    void (*saved_destroy_cb)(void *);
} StageClockSpearNode;

/* Vertical moving gear platform object node. */
typedef struct StageClockPlatformNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    s32 (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockGearFigure *figure;
    u32 node_words[3];
    f32 offset_y;
    u32 wait_timer;
    s32 (*saved_destroy_cb)(void *);
    Vec3f work_vec;
    u32 post_vec_words[5];
    s32 (*collider_cb)(void *, void *);
    u32 pre_collider_word;
    void *collider;
    u32 pre_params_word;
    StageClockGearParams *params;
} StageClockPlatformNode;

/* Environment sound manager object node. */
typedef struct StageClockEnvSndNode {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    u8 state_stack[6];
    s16 state_depth;
    void (*destroy_cb)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageClockGearFigure *figure;
    u32 node_words[3];
    u16 sound_id;
    u16 sound_pad;
} StageClockEnvSndNode;

#endif /* STAGE_CLOCK_GEAR_H */
