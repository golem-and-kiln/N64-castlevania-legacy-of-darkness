#ifndef CHAR_CARRIE_CORE_H
#define CHAR_CARRIE_CORE_H

#include "common.h"
#include "types/cvl_math.h"

/* Figure hierarchy node layout used by Carrie's character model */
typedef struct CarrieFigNode {
    u16 type_id;                        /* 0x00 */
    u16 flags;                          /* 0x02 */
    u32 attr_flags;                     /* 0x04 */
    struct CarrieFigNode *parent;       /* 0x08 */
    void *owner_link;                   /* 0x0C */
    struct CarrieFigNode *next_sibling; /* 0x10 */
    struct CarrieFigNode *first_child;  /* 0x14 */
    u8 pad_18[0x1C];                    /* 0x18..0x33 */
    u32 dlist_offset;                   /* 0x34 */
    u32 seg_base;                       /* 0x38 */
    u32 flags_3C;                       /* 0x3C */
    u32 model_id;                       /* 0x40 */
    u8 pad_44[0x0C];                    /* 0x44..0x4F */
    Vec3f pos;                          /* 0x50..0x5B */
    u8 pad_5C[0x0C];                    /* 0x5C..0x67 */
    Vec3f scale;                        /* 0x68..0x73 */
} CarrieFigNode;

/* Packed joint entry in Carrie's model initialization table */
typedef struct CarrieModelJoint {
    u32 dlist; /* 0x00 */
    s16 flags; /* 0x04 */
    s16 x;     /* 0x06 */
    s16 y;     /* 0x08 */
    s16 z;     /* 0x0A */
} CarrieModelJoint;

/* Carrie model hierarchy descriptor (model ID + 16 packed joints) */
typedef struct CarrieModelDesc {
    u32 model_id;
    CarrieModelJoint joints[16];
} CarrieModelDesc;

/* Particle / VFX descriptor node attached to Carrie */
typedef struct CarrieVfxNode {
    u16 flags_00;    /* 0x00 */
    s16 hit_type;    /* 0x02 */
    u16 pad_04;      /* 0x04 */
    s16 damage;      /* 0x06 */
    u16 pad_08;      /* 0x08 */
    u16 flags_0A;    /* 0x0A */
    u8 pad_0C[0x0A]; /* 0x0C..0x15 */
    s16 angle_z;     /* 0x16 */
    f32 offset_x;    /* 0x18 */
    f32 offset_y;    /* 0x1C */
    f32 pad_20;      /* 0x20 */
    f32 half_width;  /* 0x24 */
    f32 half_length; /* 0x28 */
} CarrieVfxNode;

/* Dual-slot animation controller embedded in CarrieWork */
typedef struct CarrieAnimState {
    u8 flags;        /* 0x00 */
    u8 pad_01[0x13]; /* 0x01..0x13 */
    u32 slot0_val;   /* 0x14 */
    u8 pad_18[0x18]; /* 0x18..0x2F */
    u32 slot1_val;   /* 0x30 */
    u8 pad_34[0x0C]; /* 0x34..0x3F */
} CarrieAnimState;

/* Sub-block of CarrieWork starting at offset 0x08 */
typedef struct CarrieSubWork {
    u32 flags_00;       /* +0x00 (work +0x08) */
    s32 flags_04;       /* +0x04 (work +0x0C) */
    u16 flags_08;       /* +0x08 (work +0x10) */
    s16 flags_0A;       /* +0x0A (work +0x12) */
    u16 flags_0C;       /* +0x0C (work +0x14) */
    u16 flags_0E;       /* +0x0E (work +0x16) */
    u8 pad_10[0x04];    /* +0x10..+0x13 */
    Vec3f pos;          /* +0x14..+0x1F (work +0x1C) */
    u8 pad_20[0x0C];    /* +0x20..+0x2B */
    Vec3f vel;          /* +0x2C..+0x37 (work +0x34) */
    u8 pad_38[0x04];    /* +0x38..+0x3B */
    f32 gravity;        /* +0x3C (work +0x44) */
    u8 pad_40[0x0C];    /* +0x40..+0x4B */
    void *archive_4C;   /* +0x4C (work +0x54) */
    CarrieAnimState anim_0; /* +0x50..+0x8F (work +0x58) */
    u16 flags_90;       /* +0x90 (work +0x98) */
    s16 pad_92;         /* +0x92 (work +0x9A) */
    s16 anim_slot_count_94; /* +0x94 (work +0x9C) */
    s16 pad_96;         /* +0x96 (work +0x9E) */
    CarrieAnimState anim_1; /* +0x98..+0xD7 (work +0xA0) */
    u8 pad_D8[0x0A];    /* +0xD8..+0xE1 */
    s16 anim_id_E2;     /* +0xE2 (work +0xEA) */
    u8 pad_E4[0x08];    /* +0xE4..+0xEB */
    s16 timer_EC;       /* +0xEC (work +0xF4) */
    s16 timer_EE;       /* +0xEE (work +0xF6) */
    s16 timer_F0;       /* +0xF0 (work +0xF8) */
    u8 pad_F2[0x02];    /* +0xF2..+0xF3 */
    s16 timer_F4;       /* +0xF4 (work +0xFC) */
    s16 timer_F6;       /* +0xF6 (work +0xFE) */
    u8 pad_F8[0x17C];   /* +0xF8..+0x273 */
    f32 param_274;      /* +0x274 */
    f32 param_278;      /* +0x278 */
    f32 param_27C;      /* +0x27C */
    f32 param_280;      /* +0x280 */
    f32 param_284;      /* +0x284 */
    f32 param_288;      /* +0x288 */
    f32 param_28C;      /* +0x28C */
    f32 param_290;      /* +0x290 */
    f32 param_294;      /* +0x294 */
    f32 param_298;      /* +0x298 */
    f32 param_29C;      /* +0x29C */
    f32 param_2A0;      /* +0x2A0 */
    f32 param_2A4;      /* +0x2A4 */
    f32 param_2A8;      /* +0x2A8 */
    f32 param_2AC;      /* +0x2AC */
    f32 param_2B0;      /* +0x2B0 */
    f32 param_2B4;      /* +0x2B4 */
    f32 param_2B8;      /* +0x2B8 */
    f32 param_2BC;      /* +0x2BC */
    f32 param_2C0;      /* +0x2C0 */
    f32 param_2C4;      /* +0x2C4 */
    u8 pad_2C8[0x08];   /* +0x2C8..+0x2CF */
} CarrieSubWork;

/* Main Carrie character work block (0x2D8 bytes) */
typedef struct CarrieWork {
    u32 flags_00;               /* 0x00 */
    void *vfx_04;               /* 0x04 */
    CarrieSubWork sub;          /* 0x08..0x2D7 */
} CarrieWork;

/* Carrie character object node */
typedef struct CarrieObj {
    u16 kind_id;                /* 0x00 */
    u16 flags;                  /* 0x02 */
    u32 attributes;             /* 0x04 */
    u8 state_stack[6];          /* 0x08..0x0D */
    s16 state_depth;            /* 0x0E */
    void (*callback)(void *);   /* 0x10 */
    u8 pad_14[0x10];            /* 0x14..0x23 */
    CarrieFigNode *root_fig;    /* 0x24 */
    u8 pad_28[0x0C];            /* 0x28..0x33 */
    CarrieWork *work;           /* 0x34 */
} CarrieObj;

/* Archive handle returned during character initialization */
typedef struct CarrieArchiveObj {
    u8 pad_00[0x24];            /* 0x00..0x23 */
    void *data_ptr;             /* 0x24 */
} CarrieArchiveObj;

/* Collision descriptor returned by UiSprite_Step_0162 */
typedef struct CarrieColNode {
    u32 pad_00;                 /* 0x00 */
    s32 flags_04;               /* 0x04 */
} CarrieColNode;

/* Input status block overlaid on gWorkMem_0110 */
typedef struct CarrieInputStatus {
    u32 pad_00;                 /* 0x00 */
    u16 active_04;              /* 0x04 */
    u16 flags_06;               /* 0x06 */
} CarrieInputStatus;

/* Segment ROM/offset range entry for asset size calculation */
typedef struct CarrieSegRange {
    u32 start;
    u32 end;
} CarrieSegRange;

/* Root state indices dispatched by Carrie's top-level state machine */
enum CarrieRootState {
    CARRIE_ROOT_STATE_LOAD = 0,
    CARRIE_ROOT_STATE_WAIT_MODEL = 1,
    CARRIE_ROOT_STATE_WAIT_LOAD = 2,
    CARRIE_ROOT_STATE_INIT = 3,
    CARRIE_ROOT_STATE_ACTIVE = 4
};

/* Locomotion sub-state indices dispatched by Carrie's action state machine */
enum CarrieSubState {
    CARRIE_SUB_STATE_0 = 0,
    CARRIE_SUB_STATE_1 = 1,
    CARRIE_SUB_STATE_2 = 2,
    CARRIE_SUB_STATE_3 = 3,
    CARRIE_SUB_STATE_4 = 4,
    CARRIE_SUB_STATE_5 = 5,
    CARRIE_SUB_STATE_6 = 6
};

#endif /* CHAR_CARRIE_CORE_H */
