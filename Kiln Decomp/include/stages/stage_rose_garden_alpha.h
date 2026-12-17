#ifndef STAGE_ROSE_GARDEN_ALPHA_H
#define STAGE_ROSE_GARDEN_ALPHA_H

#include "common.h"
#include "types/cvl_math.h"

/* State machine phases for the rose garden alpha controller */
typedef enum StageRoseGardenState {
    ROSE_GARDEN_STATE_FADE_IN = 0,
    ROSE_GARDEN_STATE_HOLD_VISIBLE = 1,
    ROSE_GARDEN_STATE_FADE_OUT = 2,
    ROSE_GARDEN_STATE_WAIT_REACTIVATE = 3,
    ROSE_GARDEN_STATE_DESTROY = 4
} StageRoseGardenState;

/* Hierarchical object state slot (2 bytes) */
typedef struct StageRoseGardenStateSlot {
    u8 counter;
    u8 state_id;
} StageRoseGardenStateSlot;

/* Spawn parameters referenced by the rose garden alpha controller */
typedef struct StageRoseGardenParams {
    u8 pad_00[4];
    Vec3f pos;
} StageRoseGardenParams;

/* Visual model/draw instance controlled by the rose garden alpha object */
typedef struct StageRoseGardenVisual {
    u16 flags;
    u16 render_flags;
    u8 pad_04[20];
    u8 color_r;
    u8 color_g;
    u8 color_b;
    u8 color_a;
    u8 pad_1C[12];
    s16 collision_result;
    u8 pad_2A[18];
    u32 display_list;
    u32 work_mem;
    u8 pad_44[12];
    Vec3f pos;
    u8 pad_5C[12];
    Vec3f scale;
} StageRoseGardenVisual;

/* Rose garden alpha-fade controller object */
typedef struct StageRoseGardenObject {
    u8 pad_00[8];
    StageRoseGardenStateSlot state_stack[3];
    s16 state_depth;
    void (*callback)(void *);
    u8 pad_14[16];
    StageRoseGardenVisual *visual;
    u8 pad_28[20];
    f32 alpha;
    u8 pad_40[48];
    StageRoseGardenParams *params;
} StageRoseGardenObject;

#endif /* STAGE_ROSE_GARDEN_ALPHA_H */
