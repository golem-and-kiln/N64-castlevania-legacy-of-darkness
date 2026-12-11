#ifndef STAGE_SWING_FLOOR_CORE_H
#define STAGE_SWING_FLOOR_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Rotation axis selectors for swinging gates */
typedef enum SwingFloorGateAxis {
    SWING_GATE_AXIS_X = 1,
    SWING_GATE_AXIS_Y = 2,
    SWING_GATE_AXIS_Z = 3
} SwingFloorGateAxis;

/* Rotation axis selectors for dual-leaf swinging floors */
typedef enum SwingFloorDoubleAxis {
    SWING_DOUBLE_AXIS_X = 0,
    SWING_DOUBLE_AXIS_Z = 1
} SwingFloorDoubleAxis;

/* State indices for single-leaf gate dispatcher */
typedef enum SwingFloorGateState {
    SWING_GATE_STATE_INIT = 0,
    SWING_GATE_STATE_UPDATE = 1
} SwingFloorGateState;

/* State indices for dual-leaf floor dispatcher */
typedef enum SwingFloorDoubleState {
    SWING_DOUBLE_STATE_INIT = 0,
    SWING_DOUBLE_STATE_UPDATE = 1
} SwingFloorDoubleState;

/* State indices for oscillating bus platform dispatcher */
typedef enum SwingFloorBusState {
    SWING_BUS_STATE_INIT = 0,
    SWING_BUS_STATE_UPDATE = 1
} SwingFloorBusState;

/* Sub-state indices when oscillating bus platform is waiting/running */
typedef enum SwingFloorBusSubState {
    SWING_BUS_SUB_WAIT = 0,
    SWING_BUS_SUB_SWING = 1,
    SWING_BUS_SUB_FINISH = 2,
    SWING_BUS_SUB_DONE = 3
} SwingFloorBusSubState;

/* Sub-state indices when oscillating bus platform starts active */
typedef enum SwingFloorBusFastSubState {
    SWING_BUS_FAST_FINISH = 0,
    SWING_BUS_FAST_DONE = 1
} SwingFloorBusFastSubState;

/* State indices for moving platform dispatcher */
typedef enum SwingFloorPlatState {
    SWING_PLAT_STATE_INIT = 0,
    SWING_PLAT_STATE_UPDATE = 1,
    SWING_PLAT_STATE_WAIT = 2,
    SWING_PLAT_STATE_MOVE = 3,
    SWING_PLAT_STATE_DONE = 4
} SwingFloorPlatState;

/* Sub-state indices for moving platform update step */
typedef enum SwingFloorPlatSubState {
    SWING_PLAT_SUB_WAIT = 0,
    SWING_PLAT_SUB_MOVE = 1,
    SWING_PLAT_SUB_DONE = 2
} SwingFloorPlatSubState;

/* State indices for secondary swing-floor dispatcher */
typedef enum SwingFloorExtraState {
    SWING_EXTRA_STATE_INIT = 0,
    SWING_EXTRA_STATE_STEP = 1,
    SWING_EXTRA_STATE_STAGE_2 = 2,
    SWING_EXTRA_STATE_STAGE_3 = 3,
    SWING_EXTRA_STATE_STAGE_4 = 4,
    SWING_EXTRA_STATE_DONE_5 = 5,
    SWING_EXTRA_STATE_STAGE_6 = 6,
    SWING_EXTRA_STATE_DONE_7 = 7
} SwingFloorExtraState;

/* Sub-state stack slot for hierarchical stage object state machines */
typedef struct SwingFloorStateSlot {
    u8 step;
    u8 state;
} SwingFloorStateSlot;

/* Configuration entry for single-leaf swinging gates */
typedef struct SwingFloorGateConfig {
    u32 dlist_addr;
    u8 axis;
    u8 pad_05;
    s16 delta;
    u8 mode;
    u8 pad_09;
    s16 extra;
} SwingFloorGateConfig;

/* Configuration entry for dual-leaf swinging floor panels */
typedef struct SwingFloorDoubleConfig {
    u32 primary_dlist;
    u32 secondary_dlist;
    u8 axis;
    u8 pad_09;
    s16 phase_offset;
} SwingFloorDoubleConfig;

/* Configuration entry for oscillating bus-style platforms */
typedef struct SwingFloorBusConfig {
    u32 dlist_addr;
    s16 limit;
    s16 step_dir;
} SwingFloorBusConfig;

/* Scene-graph figure instance used by swinging floor objects */
typedef struct SwingFloorFigure {
    u16 type_id;
    u16 flags;
    u32 attr_flags;
    void *parent;
    void *owner_link;
    struct SwingFloorFigure *next_sibling;
    struct SwingFloorFigure *first_child;
    u32 render_ctx;
    void *draw_list;
    u32 pad_20;
    u32 frame_ctx;
    u8 pad_28[20];
    u32 dlist_addr;
    u32 seg_base;
    u8 pad_44[12];
    Vec3f pos;
    Vec3s rot;
    s16 pad_62;
    u8 pad_64[16];
    void *model_handle;
    u8 pad_78[48];
    Vec3f world_pos;
} SwingFloorFigure;

/* Attached VFX/light entity for dual-leaf swinging floor */
typedef struct SwingFloorVfx {
    u8 pad_00[10];
    u16 flags;
    u8 pad_0C[66];
    s16 rot_x;
    s16 rot_y;
    s16 rot_z;
    f32 scale_x;
    f32 offset_x;
    f32 offset_y;
    f32 offset_z;
    f32 radius;
} SwingFloorVfx;

/* Collision scratch work block with trailing world position */
typedef struct SwingFloorColWork {
    u8 data[0x50];
    Vec3f world_pos;
} SwingFloorColWork;

/* Spawn descriptor referenced by stage objects */
typedef struct SwingFloorSpawnInfo {
    u32 pad_00;
    u8 params[20];
    u16 variant_index;
} SwingFloorSpawnInfo;

/* Player position block referenced from global game state */
typedef struct SwingFloorPlayerPos {
    u8 pad_00[0x2C];
    Vec3f pos;
} SwingFloorPlayerPos;

/* Callback slot accommodating both void- and s32-returning handlers */
typedef union SwingFloorCallback {
    void (*as_void)(void *);
    s32 (*as_s32)(void *);
} SwingFloorCallback;

/* Variant data layouts overlaid at offset 0x34 of SwingFloorObject */
typedef struct SwingFloorGateData {
    const SwingFloorGateConfig *cfg;
    void (*prev_callback)(void *);
    u32 work_buf[5];
    f32 speed_scale;
    u32 pad_20[3];
} SwingFloorGateData;

typedef struct SwingFloorDoubleData {
    const SwingFloorDoubleConfig *cfg;
    s16 swing_delta;
    u16 phase_angle;
    SwingFloorCallback prev_callback;
    Vec3f prev_pos;
    u8 hit_flag;
    u8 prev_hit_flag;
    u8 special_hit;
    u8 prev_special_hit;
    SwingFloorVfx *vfx;
    u16 player_flags;
    u16 pad_22;
    u32 pad_24[2];
} SwingFloorDoubleData;

typedef struct SwingFloorBusData {
    const SwingFloorBusConfig *cfg;
    u32 phase_counter;
    u16 angle_accum;
    u8 bus_active;
    u8 pad_0B;
} SwingFloorBusData;

typedef struct SwingFloorPlatData {
    u8 locked_flag;
    u8 pad_01[3];
    SwingFloorCallback prev_callback;
} SwingFloorPlatData;

/* Stage swing floor actor object (0x00..0x74) */
typedef struct SwingFloorObject {
    u16 flags;
    u16 pad_02;
    u32 attributes;
    SwingFloorStateSlot state_slots[3];
    s16 state_depth;
    SwingFloorCallback callback;
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    SwingFloorFigure *fig;
    u8 pad_28[12];
    union {
        SwingFloorGateData gate;
        SwingFloorDoubleData dbl;
        SwingFloorBusData bus;
        SwingFloorPlatData plat;
    } data;
    s32 (*hit_callback)(void *, void *);
    u32 pad_64;
    void *col_handle;
    u32 pad_6C;
    SwingFloorSpawnInfo *spawn_info;
} SwingFloorObject;

#endif /* STAGE_SWING_FLOOR_CORE_H */
