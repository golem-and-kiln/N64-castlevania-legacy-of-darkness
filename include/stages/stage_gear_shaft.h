#ifndef STAGES_STAGE_GEAR_SHAFT_H
#define STAGES_STAGE_GEAR_SHAFT_H

#include "common.h"
#include "types/cvl_math.h"

#define GEAR_FLAG_HAS_MODEL 0x0800U
#define GEAR_FLAG_HAS_COL   0x1000U

#define GEAR_FIG_FLAG_A     0x0100U
#define GEAR_FIG_FLAG_B     0x0800U

#define GEAR_DIFF_EASY_BIT  0x10U
#define GEAR_DIFF_NORM_BIT  0x20U
#define GEAR_DIFF_HARD_BIT  0x40U

#define GEAR_AXIS_Y         1U
#define GEAR_AXIS_Z         2U

#define GEAR_STATE_INIT     0U
#define GEAR_STATE_UPDATE   1U

/* Static configuration entry for each gear shaft variant */
typedef struct GearShaftConfig {
    u32 dlist_offset;
    u8 axis_mode;
    u8 pad_05;
    s16 rot_speed;
    u8 has_collision;
    u8 pad_09[3];
} GearShaftConfig;

/* Stage object state stack entry */
typedef struct GearShaftStateSlot {
    u8 step;
    u8 handler_id;
} GearShaftStateSlot;

/* Spawn descriptor read from the stage object spawn data pointer */
typedef struct GearShaftSpawnInfo {
    u8 pad_00[0x16];
    u16 base_angle;
    u16 variant_id;
} GearShaftSpawnInfo;

/* Renderable F3D figure instance allocated for a gear shaft */
typedef struct GearShaftFigure {
    u16 type_id;
    u16 flags;
    u8 pad_04[0x14];
    u8 color_18[4];
    u8 pad_1C[0x08];
    u8 color_24[4];
    u8 pad_28[0x14];
    void *dlist;
    s32 asset_bank;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    u8 pad_64[0x10];
    void *model_data;
} GearShaftFigure;

/* Gear shaft stage object instance */
typedef struct GearShaftObj {
    u16 flags;
    u16 kind_id;
    u32 attributes;
    GearShaftStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    GearShaftFigure *figure;
    u8 pad_28[0x0C];
    const GearShaftConfig *config;
    void (*saved_callback)(void *);
    u32 col_transform[5];
    u8 hit_flag;
    u8 pad_51[3];
    f32 speed_scale;
    u8 pad_58[8];
    s32 (*collision_cb)(void *, void *);
    u32 pad_64;
    void *collision_data;
    u32 pad_6C;
    GearShaftSpawnInfo *spawn_info;
} GearShaftObj;

#endif /* STAGES_STAGE_GEAR_SHAFT_H */
