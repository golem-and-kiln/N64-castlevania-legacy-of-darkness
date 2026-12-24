#ifndef WORLD_DOORS_AND_GATES_IOTA_H
#define WORLD_DOORS_AND_GATES_IOTA_H

#include "common.h"
#include "types/cvl_math.h"

typedef void (*DoorStateFn)(void *);

enum {
    DOOR_CHAR_SLOT_0 = 0,
    DOOR_CHAR_SLOT_1 = 1,
    DOOR_CHAR_SLOT_2 = 2,
    DOOR_CHAR_SLOT_3 = 3,
    DOOR_STAGE_OVL_0 = 0,
    DOOR_STAGE_OVL_1 = 1,
    DOOR_STAGE_OVL_3 = 3,
    DOOR_STAGE_OVL_6 = 6,
    DOOR_STAGE_OVL_7 = 7,
    DOOR_STAGE_OVL_8 = 8,
    DOOR_STAGE_OVL_16 = 16,
    DOOR_STAGE_OVL_17 = 17,
    DOOR_STAGE_OVL_18 = 18,
    DOOR_STAGE_OVL_20 = 20,
    DOOR_STAGE_OVL_28 = 28,
    DOOR_STAGE_OVL_30 = 30,
    DOOR_STAGE_OVL_31 = 31,
    DOOR_STAGE_OVL_32 = 32,
    DOOR_STAGE_OVL_39 = 39,
    DOOR_STAGE_OVL_0X20 = 0x20,
    DOOR_STAGE_OVL_0X24 = 0x24,
    DOOR_STAGE_OVL_0X2A = 0x2A
};

typedef struct DoorsAndGatesDoorStateSlotV2 {
    u8 step;     /* 0x00 */
    u8 state_id; /* 0x01 */
} DoorsAndGatesDoorStateSlotV2;

typedef struct DoorEffectPacket {
    u32 words[6]; /* 0x00..0x17 */
    u16 val_18;   /* 0x18 */
    u16 val_1A;   /* 0x1A */
} DoorEffectPacket;

typedef struct DoorWaveScale {
    f32 x; /* 0x00 */
    f32 y; /* 0x04 */
} DoorWaveScale;

typedef struct DoorTargetState {
    u8 pad_00[0x54]; /* 0x00..0x53 */
    f32 target_pos;  /* 0x54 */
} DoorTargetState;

typedef struct DoorCheckParams {
    u8 pad_00[0x08]; /* 0x00..0x07 */
    f32 pos_a;       /* 0x08 */
    f32 pos_b;       /* 0x0C */
    s32 mode;        /* 0x10 */
} DoorCheckParams;

typedef struct DoorsAndGatesDoorSpawnParamsV2 {
    u8 pad_00[0x04]; /* 0x00..0x03 */
    Vec3f pos;       /* 0x04..0x0F */
    u8 pad_10[0x04]; /* 0x10..0x13 */
    u16 rot_x_init;  /* 0x14 */
    u16 rot_y_init;  /* 0x16 */
    u16 index;       /* 0x18 */
} DoorsAndGatesDoorSpawnParamsV2;

typedef struct DoorFigureNode {
    s16 type_id;     /* 0x00 */
    u16 flags;       /* 0x02 */
    u8 pad_04[0x14]; /* 0x04..0x17 */
    u32 matrix_word; /* 0x18 */
    u8 pad_1C[0x03]; /* 0x1C..0x1E */
    u8 alpha_1F;     /* 0x1F */
    u8 pad_20[0x04]; /* 0x20..0x23 */
    u32 color_word;  /* 0x24 */
    u8 pad_28[0x10]; /* 0x28..0x37 */
    s32 model_id;    /* 0x38 */
    void *asset_ptr; /* 0x3C */
    s32 asset_arg;   /* 0x40 */
    u8 pad_44[0x0C]; /* 0x44..0x4F */
    Vec3f pos;       /* 0x50..0x5B */
    s16 rot_x;       /* 0x5C */
    s16 rot_y;       /* 0x5E */
    u8 pad_60[0x14]; /* 0x60..0x73 */
    void *anim_ptr;  /* 0x74 */
} DoorFigureNode;

typedef struct DoorStageEntry {
    u32 packed_rgba; /* 0x00 */
    u16 flags;       /* 0x04 */
    u16 pad_06;      /* 0x06 */
    u32 mesh_desc;   /* 0x08 */
    void *asset_ptr; /* 0x0C */
    u8 pad_10[0x08]; /* 0x10..0x17 */
    f32 uv_u[2];     /* 0x18..0x1F */
    f32 uv_v[2];     /* 0x20..0x27 */
    u8 pad_28[0x08]; /* 0x28..0x2F */
} DoorStageEntry;

typedef struct DoorMeshState {
    u8 pad_00[0x12]; /* 0x00..0x11 */
    u8 shift_x;      /* 0x12 */
    u8 shift_y;      /* 0x13 */
    u8 pad_14[0x04]; /* 0x14..0x17 */
    f32 u[2];        /* 0x18..0x1F */
    f32 v[2];        /* 0x20..0x27 */
    u8 r;            /* 0x28 */
    u8 g;            /* 0x29 */
    u8 b;            /* 0x2A */
    u8 pad_2B;       /* 0x2B */
    s16 alpha;       /* 0x2C */
    s16 attr;        /* 0x2E */
} DoorMeshState;

typedef struct DoorScrollSubState {
    void (*saved_callback)(void *);    /* 0x00 */
    void *data_ptr;                    /* 0x04 */
    DoorStageEntry *stage_entry;       /* 0x08 */
    s32 phase;                         /* 0x0C */
    s16 state_10;                      /* 0x10 */
    s16 alpha_12;                      /* 0x12 */
    u16 flags_14;                      /* 0x14 */
    u16 pad_16;                        /* 0x16 */
    s16 counter_18;                    /* 0x18 */
    u16 flags_1A;                      /* 0x1A */
} DoorScrollSubState;

typedef struct DoorScrollNode {
    s16 flags_00;                 /* 0x00 */
    u16 flags_02;                 /* 0x02 */
    u32 pad_04;                   /* 0x04 */
    DoorsAndGatesDoorStateSlotV2 state_stack[3]; /* 0x08..0x0D */
    s16 state_depth;              /* 0x0E */
    void (*callback)(void *);     /* 0x10 */
    u8 pad_14[0x10];              /* 0x14..0x23 */
    DoorFigureNode *fig;          /* 0x24 */
    u8 pad_28[0x0C];              /* 0x28..0x33 */
    DoorScrollSubState emb;       /* 0x34..0x4F */
    u8 pad_50[0x18];              /* 0x50..0x67 */
    void *col_ctx;                /* 0x68 */
    u32 pad_6C;                   /* 0x6C */
    DoorsAndGatesDoorSpawnParamsV2 *params;      /* 0x70 */
} DoorScrollNode;

typedef struct DoorRouteEntry {
    void *model_ref;  /* 0x00 */
    Vec3f pos_a;      /* 0x04..0x0F */
    Vec3f pos_b;      /* 0x10..0x1B */
    f32 speed;        /* 0x1C */
    u8 duration_a;    /* 0x20 */
    u8 duration_b;    /* 0x21 */
    u8 link_ids[2];   /* 0x22..0x23 */
    u16 random_delay; /* 0x24 */
    u16 flags;        /* 0x26 */
} DoorRouteEntry;

typedef struct DoorMoveSubContext {
    u8 pad_00[0x08]; /* 0x00..0x07 */
    s16 state_08;    /* 0x08 */
    u16 pad_0A;      /* 0x0A */
    s32 type_0C;     /* 0x0C */
    void *fig;       /* 0x10 */
    u8 pad_14[0x0C]; /* 0x14..0x1F */
} DoorMoveSubContext;

typedef struct DoorMoveWorkBody {
    void (*saved_callback)(void *); /* 0x00 */
    u16 *flags_ptr;                 /* 0x04 */
    DoorRouteEntry *route;          /* 0x08 */
    Vec3f pos;                      /* 0x0C..0x17 */
    DoorMoveSubContext sub;         /* 0x18..0x37 */
    void *linked[2];                /* 0x38..0x3F */
    f32 timer;                      /* 0x40 */
    f32 duration;                   /* 0x44 */
    u16 flags;                      /* 0x48 */
    u16 pad_4A;                     /* 0x4A */
    u32 pad_4C;                     /* 0x4C */
} DoorMoveWorkBody;

typedef struct DoorMoveWorkBlock {
    u8 header[0x08];       /* 0x00..0x07 */
    DoorMoveWorkBody body; /* 0x08..0x57 */
} DoorMoveWorkBlock;

typedef struct DoorMoveNode {
    s16 flags_00;                       /* 0x00 */
    u16 flags_02;                       /* 0x02 */
    u32 pad_04;                         /* 0x04 */
    DoorsAndGatesDoorStateSlotV2 state_stack[3];       /* 0x08..0x0D */
    s16 state_depth;                    /* 0x0E */
    void (*callback)(void *);           /* 0x10 */
    u8 pad_14[0x10];                    /* 0x14..0x23 */
    DoorFigureNode *fig;                /* 0x24 */
    u8 pad_28[0x0C];                    /* 0x28..0x33 */
    DoorMoveWorkBlock *work;            /* 0x34 */
    u8 pad_38[0x28];                    /* 0x38..0x5F */
    s32 (*callback_60)(void *, void *); /* 0x60 */
    u32 pad_64;                         /* 0x64 */
    void *col_ctx;                      /* 0x68 */
    u32 pad_6C;                         /* 0x6C */
    DoorsAndGatesDoorSpawnParamsV2 *params;            /* 0x70 */
} DoorMoveNode;

#endif /* WORLD_DOORS_AND_GATES_IOTA_H */
