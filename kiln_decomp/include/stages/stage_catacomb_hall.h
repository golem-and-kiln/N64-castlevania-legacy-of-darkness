#ifndef STAGE_CATACOMB_HALL_H
#define STAGE_CATACOMB_HALL_H

#include "common.h"
#include "types/cvl_math.h"

/* Object state-machine phase indices (proven by state_stack dispatchers) */
enum StageCatacombHallPhase {
    CATACOMB_PHASE_INIT = 0,
    CATACOMB_PHASE_UPDATE = 1
};

/* Sub-state indices within update dispatchers */
enum StageCatacombHallSubstate {
    CATACOMB_SUBSTATE_0 = 0,
    CATACOMB_SUBSTATE_1 = 1,
    CATACOMB_SUBSTATE_2 = 2,
    CATACOMB_SUBSTATE_3 = 3
};

/* gGameState.state_field_2BC8 values controlling orb ring Y height */
enum StageCatacombHallOrbHeightMode {
    CATACOMB_ORB_MODE_43 = 43,
    CATACOMB_ORB_MODE_44 = 44,
    CATACOMB_ORB_MODE_45 = 45
};

/* State stack entry inside a catacomb hall stage object */
typedef struct StageCatacombHallStateSlot {
    u8 counter;
    u8 state;
} StageCatacombHallStateSlot;

/* Spawn parameter descriptor referenced at offset 0x70 of stage objects */
typedef struct StageCatacombHallSpawnDesc {
    u8 pad_00[0x18];
    u16 variant_id;
} StageCatacombHallSpawnDesc;

/* Render/figure node allocated via CoreObj_Math_0131 */
typedef struct StageCatacombHallFig {
    u16 kind_id;
    u16 flags;
    u8 pad_04[0x14];
    s32 color_index;
    u8 pad_1C[3];
    u8 alpha;
    u32 pad_20;
    u32 tint_color;
    u8 pad_28[0x10];
    s32 vfx_result;
    void *dlist;
    u32 ctx_handle;
    u8 pad_44[0x0C];
    Vec3f pos;
    Vec3s rot;
    u16 pad_62;
    u32 pad_64;
    Vec3f scale;
} StageCatacombHallFig;

/* Texture-scroll VFX state returned by WorldGen_Step_0128 */
typedef struct StageCatacombHallVfx {
    u8 pad_00[0x12];
    u8 tile_w_shift;
    u8 tile_h_shift;
    u32 pad_14;
    f32 uv_u[2];
    f32 uv_v[2];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 blend_mode;
    s16 alpha_anim;
    s16 alpha;
} StageCatacombHallVfx;

/* Water-drop / drifting particle object payload (offset 0x34..0x4B) */
typedef struct StageCatacombHallDriftData {
    f32 base_x;
    f32 base_y;
    f32 base_z;
    f32 drop_offset;
    f32 drop_speed;
    s32 timer;
} StageCatacombHallDriftData;

/* Falling droplet object payload (offset 0x34..0x3B) */
typedef struct StageCatacombHallFallData {
    f32 anchor_y;
    f32 offset_y;
} StageCatacombHallFallData;

/* Scrolling VFX plane object payload (offset 0x34..0x4F) */
typedef struct StageCatacombHallVfxData {
    StageCatacombHallVfx *handle;
    u32 unused_38;
    f32 scroll_u[2];
    f32 scroll_v[2];
    u32 pulse_phase;
} StageCatacombHallVfxData;

/* Orbiting 12-orb ring object payload (offset 0x34..0x67) */
typedef struct StageCatacombHallRingData {
    StageCatacombHallFig *orbs[12];
    void (*saved_callback)(void *);
} StageCatacombHallRingData;

/* Stage object node used by all catacomb hall effect controllers */
typedef struct StageCatacombHallObj {
    u16 kind_id;
    u16 flags;
    u32 attributes;
    StageCatacombHallStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    void *parent;
    void *first_child;
    void *next_sibling;
    void *prev_sibling;
    StageCatacombHallFig *fig;
    u8 pad_28[0x0C];
    union {
        StageCatacombHallDriftData drift;
        StageCatacombHallFallData fall;
        StageCatacombHallVfxData vfx;
        StageCatacombHallRingData ring;
    } data;
    u8 pad_68[0x08];
    StageCatacombHallSpawnDesc *spawn_desc;
} StageCatacombHallObj;

/* Display-list and drop-speed pair for drifting particle variants */
typedef struct StageCatacombHallDlistEntry {
    u32 dlist_seg_addr;
    f32 drop_speed;
} StageCatacombHallDlistEntry;

/* Descriptor passed to WorldGen_Step_0128 for scrolling VFX planes */
typedef struct StageCatacombHallVfxDesc {
    u32 dlist_a;
    u32 dlist_b;
    u32 dlist_c;
    u32 dlist_d;
    f32 scroll_u[2];
    f32 scroll_v[2];
    u32 flags_20;
    u32 flags_24;
} StageCatacombHallVfxDesc;

/* Per-orb ring layout entry (scale, orbit radius, initial angle, angular speed) */
typedef struct StageCatacombHallOrbEntry {
    f32 scale;
    f32 radius;
    u16 initial_angle;
    u16 angle_speed;
} StageCatacombHallOrbEntry;

#endif /* STAGE_CATACOMB_HALL_H */
