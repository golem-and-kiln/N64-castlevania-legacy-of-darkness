#ifndef STAGE_DRACULA_COFFIN_CORE_H
#define STAGE_DRACULA_COFFIN_CORE_H

#include "common.h"
#include "types/cvl_math.h"

typedef enum CoffinStateIndex {
    COFFIN_STATE_COVER_INIT = 0,
    COFFIN_STATE_COVER_UPDATE = 1,
    COFFIN_STATE_COVER_DESTROY = 2,
    COFFIN_STATE_COVER_IDLE = 3,
    COFFIN_STATE_COVER_DROP = 4,
    COFFIN_STATE_COVER_WAIT = 5,
    COFFIN_STATE_COVER_SLIDE = 6,
    COFFIN_STATE_COVER_DONE = 7,
    COFFIN_STATE_BARRIER_WAIT_FLAG = 8,
    COFFIN_STATE_BARRIER_INIT = 9,
    COFFIN_STATE_BARRIER_ARM = 10,
    COFFIN_STATE_BARRIER_HIT_CHECK = 11,
    COFFIN_STATE_BARRIER_FADE_OUT = 12
} CoffinStateIndex;

typedef struct StageDraculaCoffinCoffinStateSlot {
    u8 step_count;
    u8 state_id;
} StageDraculaCoffinCoffinStateSlot;

typedef struct CoffinModelNode {
    u16 type_id;          /* 0x00 */
    u16 flags;            /* 0x02 */
    u8 pad_04[0x14];      /* 0x04 */
    u8 color_18[4];       /* 0x18 */
    u8 pad_1C[0x08];      /* 0x1C */
    u8 color_24[4];       /* 0x24 */
    u8 pad_28[0x10];      /* 0x28 */
    u32 phys_addr;        /* 0x38 */
    void *dlist_seg_addr; /* 0x3C */
    s32 param_40;         /* 0x40 */
    u8 pad_44[0x0C];      /* 0x44 */
    Vec3f pos;            /* 0x50 */
    u8 pad_5C[0x18];      /* 0x5C */
    void *col_data;       /* 0x74 */
} CoffinModelNode;

typedef struct CoffinVfxNode {
    u16 flags;            /* 0x00 */
    u8 pad_02[2];         /* 0x02 */
    s16 active;           /* 0x04 */
    u8 pad_06[2];         /* 0x06 */
    s16 hp;               /* 0x08 */
    u16 hit_flags;        /* 0x0A */
    u8 pad_0C;            /* 0x0C */
    u8 hit_state;         /* 0x0D */
    u8 pad_0E[0x38];      /* 0x0E */
    s16 damage;           /* 0x46 */
    u8 pad_48[2];         /* 0x48 */
    u8 hit_active;        /* 0x4A */
    u8 pad_4B[3];         /* 0x4B */
    s16 param_4E;         /* 0x4E */
    s16 param_50;         /* 0x50 */
    u8 pad_52[2];         /* 0x52 */
    f32 bounds_54;        /* 0x54 */
    f32 bounds_58;        /* 0x58 */
    f32 bounds_5C;        /* 0x5C */
    f32 bounds_60;        /* 0x60 */
    f32 bounds_64;        /* 0x64 */
} CoffinVfxNode;

typedef struct CoffinCoverActor {
    u16 flags;                    /* 0x00 */
    u8 pad_02[6];                 /* 0x02 */
    StageDraculaCoffinCoffinStateSlot state_stack[3]; /* 0x08 */
    s16 state_depth;              /* 0x0E */
    s32 (*callback)(void *);      /* 0x10 */
    u8 pad_14[0x10];              /* 0x14 */
    CoffinModelNode *model;       /* 0x24 */
    u8 pad_28[0x0C];              /* 0x28 */
    s32 (*saved_callback)(void *); /* 0x34 */
    f32 offset;                   /* 0x38 */
    f32 velocity;                 /* 0x3C */
    f32 base_y;                   /* 0x40 */
    f32 base_z;                   /* 0x44 */
    s32 timer;                    /* 0x48 */
    u8 pad_4C[0x18];              /* 0x4C */
    s32 phase_flag;               /* 0x64 */
    void *col_result;             /* 0x68 */
} CoffinCoverActor;

typedef struct CoffinBarrierWork {
    u8 pad_00[4];                 /* 0x00 */
    CoffinVfxNode *vfx_node;      /* 0x04 */
    s32 timer;                    /* 0x08 */
    s32 (*saved_callback)(void *); /* 0x0C */
} CoffinBarrierWork;

typedef struct CoffinBarrierActor {
    u16 flags;                    /* 0x00 */
    u8 pad_02[6];                 /* 0x02 */
    StageDraculaCoffinCoffinStateSlot state_stack[3]; /* 0x08 */
    s16 state_depth;              /* 0x0E */
    s32 (*callback)(void *);      /* 0x10 */
    u8 pad_14[0x10];              /* 0x14 */
    CoffinModelNode *model;       /* 0x24 */
    u8 pad_28[0x0C];              /* 0x28 */
    CoffinBarrierWork *work;      /* 0x34 */
    u8 pad_38[0x30];              /* 0x38 */
    void *col_result;             /* 0x68 */
} CoffinBarrierActor;

typedef struct CoffinCutsceneState {
    s16 event_id;                 /* 0x00 */
    s16 state;                    /* 0x02 */
    s16 target_id;                /* 0x04 */
    u8 pad_06[0x12];              /* 0x06 */
    s32 param_18;                 /* 0x18 */
    s32 param_1C;                 /* 0x1C */
} CoffinCutsceneState;

#endif /* STAGE_DRACULA_COFFIN_CORE_H */
