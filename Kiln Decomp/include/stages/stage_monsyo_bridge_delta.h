#ifndef STAGE_MONSYO_BRIDGE_DELTA_H
#define STAGE_MONSYO_BRIDGE_DELTA_H

#include "common.h"
#include "types/cvl_math.h"

/* UI fade controller state returned by sprite timer helper */
typedef struct StageMonsyoFadeCtrl {
    u8 pad_00[0x14];
    s16 step_count;
    s16 pad_16;
    f32 alpha;
} StageMonsyoFadeCtrl;

/* Target flag record attached to fade node */
typedef struct StageMonsyoFlagEntry {
    s16 flags;
} StageMonsyoFlagEntry;

/* Fade task node */
typedef struct StageMonsyoFadeNode {
    u8 pad_00[0x1C];
    StageMonsyoFlagEntry *target;
} StageMonsyoFadeNode;

/* Hierarchical figure part with world position and height offset */
typedef struct StageMonsyoFigPart {
    u8 pad_00[0x14];
    struct StageMonsyoFigPart *child;
    u8 pad_18[0x38];
    Vec3f pos;
    u8 pad_5C[0x50];
    f32 y_offset;
} StageMonsyoFigPart;

/* Camera eye and focus vectors attached to bridge camera object */
typedef struct StageMonsyoCamData {
    u8 pad_00[0x18];
    Vec3f eye_pos;
    Vec3f focus_pos;
} StageMonsyoCamData;

/* Boss camera distance and state flags */
typedef struct StageMonsyoBossWork {
    u8 pad_00[0x128];
    f32 dist;
    u8 pad_12C[0x4C];
    f32 prev_dist;
    u8 pad_17C[4];
    u32 cam_flags;
} StageMonsyoBossWork;

/* Stage object node used by bridge camera and boss tracking */
typedef struct StageMonsyoBridgeObj {
    s16 kind_id;
    u16 flags;
    u8 pad_04[4];
    u8 state_stack[6];
    s16 state_depth;
    u8 pad_10[0x14];
    StageMonsyoFigPart *body;
    u8 pad_28[0x0C];
    void *extra_data;
} StageMonsyoBridgeObj;

#endif /* STAGE_MONSYO_BRIDGE_DELTA_H */
